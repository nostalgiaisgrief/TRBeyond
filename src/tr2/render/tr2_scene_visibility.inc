static void visible_rooms(uint8_t visible[1024]){
    double (*rectangles)[4]=room_rectangles;
    for(int i=0;i<1024;i++){rectangles[i][0]=rectangles[i][1]=-1;rectangles[i][2]=rectangles[i][3]=1;}
    if(render_camera_room<0 || (uint32_t)render_camera_room>=level->room_count){memset(visible,1,1024);return;}
    unsigned queue[8192],head=0,tail=0;
    int room=render_camera_room;visible[room]=1;rectangles[room][0]=rectangles[room][1]=-1;rectangles[room][2]=rectangles[room][3]=1;queue[tail++]=(unsigned)room;
    GLdouble projection[16];glGetDoublev(GL_PROJECTION_MATRIX,projection);
    while(head<tail && tail<8192){room=(int)queue[head++];const Tr2Room *rm=level->rooms+room;
        for(uint32_t i=0;i<rm->portals.count;i++){
            const uint8_t *p=rm->portals.data+i*32;unsigned next=tr2_u16(p);if(next>=level->room_count || next>=1024)continue;
            /* Root 418d86..418dd7 only follows portals facing the eye.
               A screen overlap alone can admit rooms behind a closed side. */
            double facing=(rm->x+tr2_i16(p+8)-eye[0])*tr2_i16(p+2)+
                (tr2_i16(p+10)-eye[1])*tr2_i16(p+4)+
                (rm->z+tr2_i16(p+12)-eye[2])*tr2_i16(p+6);
            if(facing>=0)continue;
            double bounds[4]={1,1,-1,-1},view[4][3];int behind=0,beyond=0;
            for(int v=0;v<4;v++){
                double xw=rm->x+tr2_i16(p+8+v*6),yw=tr2_i16(p+10+v*6),zw=rm->z+tr2_i16(p+12+v*6);
                for(int axis=0;axis<3;axis++)
                    view[v][axis]=render_view[axis]*xw+render_view[4+axis]*yw+render_view[8+axis]*zw+render_view[12+axis];
                view[v][2]=-view[v][2];
                double z=view[v][2];
                if(z<=0){behind++;continue;}if(z>render_far_distance())beyond++;
                double x=view[v][0]*projection[0]/z,y=view[v][1]*projection[5]/z;
                if(x-2.0/width<bounds[0])bounds[0]=x-2.0/width;if(y-2.0/height<bounds[1])bounds[1]=y-2.0/height;
                if(x+2.0/width>bounds[2])bounds[2]=x+2.0/width;if(y+2.0/height>bounds[3])bounds[3]=y+2.0/height;
            }
            /* 418f27 / 418fe5: stop traversal when ALL portal vertices are
               beyond the far plane, even though outdoor room silhouettes
               already reached by the traversal may survive that plane. */
            if(behind==4 || beyond==4)continue;
            /* 418ff7..41908c: a crossing of the eye plane expands only
               the affected screen edges, not the whole portal rectangle. */
            if(behind)for(int v=0;v<4;v++){int prev=(v+3)%4;if((view[v][2]<0)==(view[prev][2]<0))continue;
                for(int axis=0;axis<2;axis++){
                    if(view[v][axis]<0 && view[prev][axis]<0)bounds[axis]=-1;
                    else if(view[v][axis]>0 && view[prev][axis]>0)bounds[axis+2]=1;
                    else{bounds[axis]=-1;bounds[axis+2]=1;}
                }
            }
            for(int k=0;k<2;k++){if(bounds[k]<rectangles[room][k])bounds[k]=rectangles[room][k];if(bounds[k+2]>rectangles[room][k+2])bounds[k+2]=rectangles[room][k+2];}
            if(bounds[0]>=bounds[2] || bounds[1]>=bounds[3])continue;
            int changed=!visible[next];
            if(!visible[next])memcpy(rectangles[next],bounds,sizeof bounds);
            else for(int k=0;k<4;k++)if(k<2?bounds[k]<rectangles[next][k]-0.0001:bounds[k]>rectangles[next][k]+0.0001){rectangles[next][k]=bounds[k];changed=1;}
            if(changed && tail<8192){visible[next]=1;queue[tail++]=next;}
        }
    }
}
static void room_scissor(unsigned room){
    /* 4195d4..4195f9 / 4196a2..4196c6: each room and its statics
       inherit the portal-accumulated screen bounds, not the entire viewport. */
    const double *b=room_rectangles[room];
    int x=(int)floor((b[0]+1)*width*.5),y=(int)floor((b[1]+1)*height*.5);
    int right=(int)ceil((b[2]+1)*width*.5),top=(int)ceil((b[3]+1)*height*.5);
    glScissor(x,y,right-x,top-y);
}
static void draw_sky(void){
    /* 418aec..418b47: zero camera translation, rotate the first animation
       frame at +18, draw only the first mesh. Frame position is NOT applied.
       401bd0 supplies uniform 4095 vertex shade, regardless of mesh lighting. */
    const uint8_t *m=tr2_model(level,254);if(!m)return;
    unsigned animation=tr2_u16(m+16);if(animation>=level->animations.count)return;
    unsigned offset=tr2_u32(level->animations.data+animation*32);
    if(offset+20>level->frames.count*2)return;
    const uint8_t *rotation=level->frames.data+offset+18;
    glPushMatrix();glTranslated(eye[0],eye[1],eye[2]);
    rotate_frame(&rotation,level->frames.data+level->frames.count*2);
    sky_mesh=1;mesh_geometry(level,textures,tr2_u16(m+6),0,NULL);sky_mesh=0;glPopMatrix();
}
/* Tomb2.exe 4191a0 intersects the room's interior box with the far plane
   and fills its projected bounding rectangle within the room portal bounds. */

static void draw_room_far_fill(const Tr2Room *room,double far_depth){
    double corners[8][3];
    unsigned beyond=0;
    for(unsigned i=0;i<8;i++){
        double x=room->x+1024*((i&1)?room->nx-1:1);
        double y=(i&2)?room->bottom:room->top;
        double z=room->z+1024*((i&4)?room->nz-1:1);
        for(int axis=0;axis<3;axis++)
            corners[i][axis]=render_view[axis]*x+render_view[4+axis]*y+render_view[8+axis]*z+render_view[12+axis];
        if(corners[i][2]<-far_depth)beyond|=1u<<i;
    }
    if(!beyond || beyond==255)return;
    double left=HUGE_VAL,right=-HUGE_VAL,bottom=HUGE_VAL,top=-HUGE_VAL;
    for(unsigned i=0;i<8;i++)for(unsigned bit=1;bit<=4;bit<<=1){
        if(i&bit)continue;
        unsigned j=i|bit;
        if(((beyond>>i)^(beyond>>j))&1u){
            const double *a=corners[i],*b=corners[j];
            double t=(-far_depth-a[2])/(b[2]-a[2]);
            double x=a[0]+t*(b[0]-a[0]),y=a[1]+t*(b[1]-a[1]);
            left=fmin(left,x);right=fmax(right,x);bottom=fmin(bottom,y);top=fmax(top,y);
        }
    }
    glBegin(GL_QUADS);
    glVertex3d(left,bottom,-far_depth);glVertex3d(right,bottom,-far_depth);
    glVertex3d(right,top,-far_depth);glVertex3d(left,top,-far_depth);
    glEnd();
}
static void ground_shadow(const Tr2Actor *a,int id){
    int size=shadow_size(id);if(!size)return;
    int bounds[6],points[8][2];Tr2Height h;
    if(!tr2_best_bounds(level,a,bounds) || !tr2_query(level,a->x,a->y,a->z,a->room,&h,NULL) || h.floor==TR2_NO_HEIGHT)return;
    if(render_entry && render_entry->root.tick==render_tick)for(int i=0;i<6;i++)bounds[i]=(int)lround(render_entry->bounds[0][i]+render_alpha*(render_entry->bounds[1][i]-render_entry->bounds[0][i]));
    tr2_shadow_points(bounds,size,points);
    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT|GL_POLYGON_BIT);
    glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glDisable(GL_ALPHA_TEST);
    /* TR2 rejects the underside by projected winding (40bd10, 40808a). */
    glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glFrontFace(GL_CW);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
    /* Hardware polygon type 13 carries alpha 0x80 (40b1d0). */
    glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-1,-1);glColor4f(0,0,0,128.f/255.f);
    glPushMatrix();load_view_origin(a->x,h.floor,a->z);glRotated(a->yaw*(360.0/65536),0,1,0);
    if(render_entry)render_sample(&render_entry->root,1,id);
    MaskedFace *shadow=collecting_masks?queue_face(8,-1,0,BLENDED_SHADOW):NULL;
    if(shadow){
        double matrix[16];glGetDoublev(GL_MODELVIEW_MATRIX,matrix);
        for(int i=0;i<8;i++)queue_vertex(shadow,i,matrix,points[i][0],0,points[i][1],0,NULL);
    }else{glBegin(GL_POLYGON);for(int i=0;i<8;i++)glVertex3i(points[i][0],0,points[i][1]);glEnd();}
    glPopMatrix();glPopAttrib();
}
static void bias_room_overlap(void){
    /* Coplanar room and mesh faces have different projected triangle edges.
       A constant depth offset alone misses ties as the camera turns. Include
       a quarter pixel of depth slope so the later surface wins at those angles. */
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-0.25f,-32.f);
}
