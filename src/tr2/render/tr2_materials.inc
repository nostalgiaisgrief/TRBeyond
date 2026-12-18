static int texture_index(const Tr2Level *assets,int index){
    index&=0x7fff;const Tr2Span *span=&assets->animated_textures;if(!span->count)return index;
    unsigned at=1;int groups=tr2_u16(span->data);
    for(int g=0;g<groups && at<span->count;g++){
        unsigned count=tr2_u16(span->data+at++*2)+1;if(count>span->count-at)break;
        for(unsigned j=0;j<count;j++)if(tr2_u16(span->data+(at+j)*2)==index)return tr2_u16(span->data+(at+(j+(unsigned)texture_phase)%count)*2);
        at+=count;
    }return index;
}
static int placement_shade(const Tr2Room *room,const uint8_t *shades){
    int first=tr2_i16(shades);
    if(!room->light_mode)return first;
    return first+(tr2_i16(shades+2)-first)*tr2_room_light_phase(level,room,light_phase)/31;
}
static void object_light_at_depth(int room,int x,int y,int z,int shade,int depth){
    for(int k=0;k<8;k++)glDisable(GL_LIGHT0+k);
    const Tr2Room *r=room>=0 && (uint32_t)room<level->room_count?level->rooms+room:NULL;
    Tr2Light light={0,0,{0,0,0}};
    if(draw_distance_setting==DRAW_SMOOTH_FOG && world_fog){
        depth=0; /* Fog follows each transformed mesh vertex. */
        object_fog_depth=0;
    }else if(draw_distance_setting==DRAW_MAX_FOG && world_fog){
        object_fog_depth=room>=0?depth:0;
        if(room<0){GLdouble matrix[16];glGetDoublev(GL_MODELVIEW_MATRIX,matrix);object_fog_depth=(int)floor(-matrix[14]);}
        depth=0; /* Apply capped fog after the vertex's own lighting. */
    }else object_fog_depth=0;
    if(world_fog && !draw_distance_setting && room<0){GLdouble matrix[16];glGetDoublev(GL_MODELVIEW_MATRIX,matrix);depth=(int)floor(-matrix[14]);}
    if(shade>=0)light.shade=fog_shade(tr2_dynamic_shade(&render_light_world,x,y,z,shade),depth);else if(r)tr2_room_light(&render_light_level,room,x,y,z,light_phase,depth,&light);
    object_shade=shade>=0?tr2_static_light(&render_light_world,x,y,z,shade,shade,0,0,depth):light.shade;
    object_base_light=light;
    float base=(8191-light.shade)/4096.f;
    int wet=camera_water || (r && (r->flags&1));object_water=wet;wet=wet && water_style==TR2_WATER_PC;
    GLfloat ambient[4]={base*(wet?.5f:1.f),base*(wet?.875f:1.f),base,1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT,ambient);glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,GL_FALSE);
    if(light.divider){
        /* Two opposed signed diffuse terms preserve the original signed dot
           product; GL's single-light Lambert term would clip its dark side. */
        float amount=(float)(0x4000000/light.divider)/4096.f;
        for(int k=0;k<2;k++){
            float sign=k?1.f:-1.f;
            GLfloat diffuse[4]={sign*amount*(wet?.5f:1.f),sign*amount*(wet?.875f:1.f),sign*amount,1};
            GLfloat direction[4]={light.direction[0]*-sign,light.direction[1]*-sign,light.direction[2]*-sign,0};
            glEnable(GL_LIGHT0+k);glLightfv(GL_LIGHT0+k,GL_DIFFUSE,diffuse);glLightfv(GL_LIGHT0+k,GL_POSITION,direction);
        }
    }
}
static void object_light(int room,int x,int y,int z,int shade){
    object_light_at_depth(room,x,y,z,shade,fog_depth(x,y,z));
}
static void set_texture(const Tr2Level *assets,const GLuint *pages,uint16_t index){
    const uint8_t *p=assets->textures.data+texture_index(assets,index)*20;
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,pages[tr2_u16(p+2)&0x7fff]);
    if(tr2_texture_cutout(assets,p)){glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0.5f);}else glDisable(GL_ALPHA_TEST);
}
static void texcoord(const Tr2Level *assets,uint16_t index,int vertex){
    const uint8_t *p=assets->textures.data+texture_index(assets,index)*20+4+vertex*4;
    glTexCoord2f(tr2_texture_coord(p),tr2_texture_coord(p+2));
}
