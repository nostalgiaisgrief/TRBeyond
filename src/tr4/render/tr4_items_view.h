typedef struct {uint32_t count;int32_t bones[31*4];GLuint mesh[32];} ItemModel;
static ItemModel item_models[465];
static GLuint pistol_mesh(int joint){
 if(joint==13&&world.torch.held&&(world.torch.phase!=1||world.torch.frame<12)&&item_models[29].count>13)return item_models[29].mesh[13];
 if((joint==10||joint==13)&&world.pistols.drawn[joint==13]&&item_models[1].count>(unsigned)joint)return item_models[1].mesh[joint];
 return skin[joint];
}
typedef struct {uint32_t page;float uv[4];} EffectSprite;
static EffectSprite *effect_sprites;static uint32_t effect_sprite_count;static int32_t fire_sprite_base;
static void load_effect_sprites(void){
 free(effect_sprites);effect_sprites=NULL;FILE *f=fopen(level_asset_path("sprites.bv4"),"rb");if(!f)fail("Missing sprite cache");char magic[4];read_exact(f,magic,4);read_exact(f,&effect_sprite_count,4);read_exact(f,&fire_sprite_base,4);if(memcmp(magic,"SP41",4)||effect_sprite_count>65536)fail("Invalid sprite cache");effect_sprites=allocate(effect_sprite_count*sizeof *effect_sprites);read_exact(f,effect_sprites,effect_sprite_count*sizeof *effect_sprites);fclose(f);
 for(uint32_t j=0;j<effect_sprite_count;j++)if(effect_sprites[j].page>=np)fail("Invalid sprite page");
}
static void load_model_bank(const char *path,ItemModel *models,const GLuint *pages,unsigned page_count){
 FILE *f=fopen(path,"rb");if(!f)fail("Missing item cache");char magic[4];uint32_t count;
 read_exact(f,magic,4);read_exact(f,&count,4);if(memcmp(magic,"IT42",4)||count>465)fail("Invalid item cache");
 for(uint32_t j=0;j<count;j++){
  uint32_t id,n;read_exact(f,&id,4);read_exact(f,&n,4);if(id>=465||n<1||n>32)fail("Invalid item model");ItemModel *m=&models[id];m->count=n;read_exact(f,m->bones,(n-1)*16);
  for(uint32_t k=0;k<n;k++){
   uint32_t nt;read_exact(f,&nt,4);if(nt>100000)fail("Invalid item mesh");Triangle *tri=allocate(nt*sizeof *tri);read_exact(f,tri,nt*sizeof *tri);m->mesh[k]=glGenLists(1);glNewList(m->mesh[k],GL_COMPILE);
   for(uint32_t t=0;t<nt;t++){if(tri[t].page>=page_count)fail("Invalid item texture");if(tri[t].attr==2){glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glDepthMask(GL_FALSE);}glBindTexture(GL_TEXTURE_2D,pages[tri[t].page]);glBegin(GL_TRIANGLES);for(int v=0;v<3;v++){float *p=tri[t].v+12*v;glNormal3fv(p+8);glTexCoord3f(p[3],p[4],p[11]);glVertex3fv(p);}glEnd();if(tri[t].attr==2)glPopAttrib();}glEndList();free(tri);
  }
 }if(fgetc(f)!=EOF)fail("Unexpected item data");fclose(f);
}
static void load_items(void){
 load_effect_sprites();load_model_bank(level_asset_path("items.bv4"),item_models,textures,np);
 load_inventory_models();
}
static void draw_fire(void){ /* Shared template and DrawFireSparks 486dd0. */
 if(fire_sprite_base<0)return;float view[16];glGetFloatv(GL_MODELVIEW_MATRIX,view);float focal=height/(2*tanf((float)(camera_fov*PI/360)));
 glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT);glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);glPushMatrix();glLoadIdentity();
 for(uint32_t j=0;j<world.nflames;j++){
  Tr4GFlame *f=&world.flames[j];if(!f->size||f->room<0||(uint32_t)f->room>=nr||!bounds[f->room].active)continue;int shift=2-f->type;if(shift<0||shift>2)continue;
  for(int k=0;k<20;k++){
   Tr4GFireParticle *p=&world.fire_particles[k];int sprite=fire_sprite_base+p->sprite;if(!p->active||sprite<0||(uint32_t)sprite>=effect_sprite_count)continue;EffectSprite *s=&effect_sprites[sprite];
   float pos[3]={(f->x+(p->position[0]>>shift))/1024.f,-(f->y+(p->position[1]>>shift))/1024.f,(f->z+(p->position[2]>>shift))/1024.f},v[3];
   for(int a=0;a<3;a++)v[a]=view[a]*pos[0]+view[4+a]*pos[1]+view[8+a]*pos[2]+view[12+a];float depth=-v[2]*1024;if(depth<=0||depth>=20480)continue;
   int pixels=(int)(p->size*focal*4/depth)>>shift;if(pixels>p->size*4)pixels=p->size*4;else if(pixels<4)pixels=4;
   float half=pixels*.5f*(-v[2])/focal,cs=1,sn=0;if(p->flags&16){cs=tr4g_cos(&world,p->rotation<<4)/16384.f;sn=tr4g_sin(&world,p->rotation<<4)/16384.f;}
   int scale=f->size==1?255:f->size;int color[3];for(int a=0;a<3;a++)color[a]=tr4g_fire_fade(p->color[a],(int)depth,scale);glColor3ub((GLubyte)color[0],(GLubyte)color[1],(GLubyte)color[2]);glBindTexture(GL_TEXTURE_2D,textures[s->page]);
   for(int pass=0;pass<2;pass++){glBegin(GL_QUADS);for(int corner=0;corner<4;corner++){int right=corner==1||corner==2,bottom=corner>=2;float x=right?half:-half,y=bottom?-half:half;glTexCoord2f(s->uv[right?2:0],s->uv[bottom?3:1]);glVertex3f(v[0]+x*cs+y*sn,v[1]-x*sn+y*cs,v[2]);}glEnd();}
  }
 }
 for(int j=0;j<288;j++){
  Tr4GFireSpark impact={0};const Tr4GFireSpark *p;
  if(j<256)p=&world.fire_sparks[j];else{const struct Tr4Blood *b=&world.blood[j-256];if(!b->active)continue;memcpy(impact.position,b->position,sizeof impact.position);impact.active=1;impact.color[0]=b->color;impact.size=b->size;impact.rotation=b->rotation;impact.flags=0x18;impact.sprite=15;impact.scalar=3;p=&impact;}
  if(!p->active)continue;
  float pos[3]={p->position[0]/1024.f,-p->position[1]/1024.f,p->position[2]/1024.f},v[3];
  for(int a=0;a<3;a++)v[a]=view[a]*pos[0]+view[4+a]*pos[1]+view[8+a]*pos[2]+view[12+a];float depth=-v[2]*1024;if(depth<=0||depth>=20480)continue;
  glColor3ub((GLubyte)tr4g_fire_fade(p->color[0],(int)depth,255),(GLubyte)tr4g_fire_fade(p->color[1],(int)depth,255),(GLubyte)tr4g_fire_fade(p->color[2],(int)depth,255));
  if(!(p->flags&8)){
   glDisable(GL_TEXTURE_2D);glBegin(GL_LINES);glVertex3fv(v);float tail[3]={p->velocity[0]/32768.f,-p->velocity[1]/32768.f,p->velocity[2]/32768.f};
   glColor3ub(0,0,0);glVertex3f(v[0]-view[0]*tail[0]-view[4]*tail[1]-view[8]*tail[2],v[1]-view[1]*tail[0]-view[5]*tail[1]-view[9]*tail[2],v[2]-view[2]*tail[0]-view[6]*tail[1]-view[10]*tail[2]);glEnd();glEnable(GL_TEXTURE_2D);continue;
  }
  int sprite=fire_sprite_base+p->sprite;if(sprite<0||(unsigned)sprite>=effect_sprite_count)continue;EffectSprite *s=&effect_sprites[sprite];
  float half=(p->size<<p->scalar)/2048.f,cs=1,sn=0;if(p->flags&16){cs=tr4g_cos(&world,p->rotation<<4)/16384.f;sn=tr4g_sin(&world,p->rotation<<4)/16384.f;}
  glBindTexture(GL_TEXTURE_2D,textures[s->page]);glBegin(GL_QUADS);for(int corner=0;corner<4;corner++){int right=corner==1||corner==2,bottom=corner>=2;float x=right?half:-half,y=bottom?-half:half;glTexCoord2f(s->uv[right?2:0],s->uv[bottom?3:1]);glVertex3f(v[0]+x*cs+y*sn,v[1]-x*sn+y*cs,v[2]);}glEnd();
 }glPopMatrix();glPopAttrib();
}
static void draw_items(void){
 for(uint32_t j=0;j<world.nitems;j++){
  Tr4GItem *i=&world.items[j];Tr4GPlayer *p=&i->pose;if(i->hidden||i->object<0||i->object>=465||p->room<0||(uint32_t)p->room>=nr||!bounds[p->room].active)continue;
  if(i->object==132&&!i->aux[1])continue;
  /* Coastal Ruins' linked crossbow has its mesh bits cleared by 453f09. */
  if(i->object==356&&(i->trigger&0x100))continue;
  ItemModel *m=&item_models[i->object];Tr4GMatrix pose[32];int block=i->object==151||i->object==152;
  if(!m->count||(!block&&!tr4g_model_pose_joints(&world,p,m->bones,(int)m->count,(i->object==47||i->object==37||i->object==39||i->object==73||i->object==41||i->object==43||i->object==91)?i->guide.joints:NULL,pose)))continue;
  /* Original object setup 45c432 / 45d54f: guide and boar shadow size 128. */
  if(i->object==47||i->object==37||i->object==39||i->object==73)draw_actor_shadow(p,128,0);
  use_game_lighting(j,i->object);
  glPushMatrix();glTranslatef(p->x/1024.f,-p->y/1024.f,p->z/1024.f);glScalef(1/1024.f,-1/1024.f,1/1024.f);glRotatef(p->yaw*(360.f/65536),0,1,0);glRotatef(p->pitch*(360.f/65536),1,0,0);glRotatef(p->roll*(360.f/65536),0,0,1);glColor3f(1,1,1);
  if(i->object==132||block)glScalef(1,i->aux[1]/4096.f,1);
  if(block){glCallList(m->mesh[0]);glPopMatrix();continue;} /* 415a81 draws the first mesh directly. */
  unsigned mask=i->object>=427&&i->object<=455&&i->aux[2]==-3?~2u:~0u;
  if(i->object==41)mask=0xff81ffffu;
  if(i->object==344)mask=i->aux[0]?3:5; /* 45449c / 46bf59 */
  if(i->object==118||(i->object==348&&!i->trigger&&!i->aux[0]))mask=1;
  if(i->object==345){
   mask=0x647; /* InitializeItem 4544aa, followed by cut 23 at 46c630. */
   if(cut_visible&&view_clip->id==23){
    int frame=view_clip->frame;
    if(frame>=194)mask=(mask&~512u)|32;
    if(frame>=251)mask=(mask&~1024u)|16;
    if(frame>=350)mask=(mask&~64u)|8;
    if(frame>=440)mask=(mask&~4u)|128;
    if(frame>=514)mask=(mask&~2u)|256;
    if(frame>=556)mask|=2048;
   }
  }
  for(uint32_t k=0;k<m->count;k++){if(!(mask&(1u<<k)))continue;GLuint mesh=m->mesh[k];if(i->object==37&&(k==15||k==18||k==21)&&(i->guide.mesh_swap&(1u<<k))&&item_models[418].count>k)mesh=item_models[418].mesh[k];if(i->object==39&&(k==7||k==15||k==18)&&(i->guide.mesh_swap&(1u<<k)))mesh=item_models[417].mesh[k];if((i->object==41||i->object==43)&&(i->guide.mesh_swap&(1u<<k))&&item_models[i->object+1].count>k)mesh=item_models[i->object+1].mesh[k];glPushMatrix();glMultMatrixf(pose[k].m);glCallList(mesh);glPopMatrix();}glPopMatrix();
 }
}
static void draw_seth_effects(void){
 if(world.script_level!=38)return;
 glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_CURRENT_BIT|GL_DEPTH_BUFFER_BIT);
 for(int j=0;j<24;j++){
  const Tr4GSethBolt *b=&world.horus_effects.bolts[j];
  if(!b->active||!bounds[b->room].active||b->type>=item_models[384].count)continue;
  glPushMatrix();glTranslatef(b->x/1024.f,-b->y/1024.f,b->z/1024.f);glScalef(1/1024.f,-1/1024.f,1/1024.f);
  glRotatef(b->yaw*(360.f/65536),0,1,0);glRotatef(b->pitch*(360.f/65536),1,0,0);glRotatef(b->roll*(360.f/65536),0,0,1);
  glColor3f(1,1,1);glCallList(item_models[384].mesh[b->type]);glPopMatrix();
 }
 glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDisable(GL_CULL_FACE);glDisable(GL_TEXTURE_2D);glDepthMask(GL_FALSE);
 for(int j=0;j<16;j++){
  const Tr4GHorusWave *a=&world.horus_effects.waves[j];if(!a->life||!bounds[a->room].active)continue;
  float intensity=(float)a->life/(a->type?24.f:16.f);glBegin(GL_TRIANGLE_STRIP);
  for(int k=0;k<=32;k++){int sn=tr4g_sin(&world,k*2048),cs=tr4g_cos(&world,k*2048);
   glColor3f(0,0,0);glVertex3f((a->x+(sn*a->inner>>14))/1024.f,-a->y/1024.f,(a->z+(cs*a->inner>>14))/1024.f);
   glColor3f(.25f*intensity,.5f*intensity,0);glVertex3f((a->x+(sn*a->outer>>14))/1024.f,-a->y/1024.f,(a->z+(cs*a->outer>>14))/1024.f);
  }glEnd();
 }
 glPopAttrib();
}
static void draw_platform_debris(void){
 for(int at=world.debris.head,guard=0;at!=-1&&guard<24;guard++){
  Tr4GDebris *d=&world.debris.pieces[at];int mesh=(world.debris.mesh[at]-world.crumble_mesh_base)/2;at=world.debris.next[at];if(mesh<1||mesh>=5||d->room<0||(uint32_t)d->room>=nr||!bounds[d->room].active)continue;
  glPushMatrix();glTranslatef(d->x/1024.f,-d->y/1024.f,d->z/1024.f);glScalef(1/1024.f,-1/1024.f,1/1024.f);glRotatef(d->yaw*(360.f/65536),0,1,0);glRotatef(d->pitch*(360.f/65536),1,0,0);glColor3f(1,1,1);glCallList(item_models[118].mesh[mesh]);glPopMatrix();
 }
 /* DrawDebris 489b90 uses the stored relative triangle vertices directly. */
 for(int j=0;j<256;j++){
  Tr4GShard *s=&world.shards.shards[j];if(!s->active||s->room<0||(uint32_t)s->room>=nr||!bounds[s->room].active)continue;unsigned mesh=s->texture>>16,face=s->texture&65535;if(mesh>=4||face>=world.crumble_meshes[mesh].faces)continue;Tr4GCrumbleFace *f=&world.crumble_meshes[mesh].surface[face];if(f->page>=np)continue;
  const int16_t *v[3]={s->v0,s->v1,s->v2};glBindTexture(GL_TEXTURE_2D,textures[f->page]);glColor3ub(s->r,s->g,s->b);glBegin(GL_TRIANGLES);for(int k=0;k<3;k++){glTexCoord2f(f->uv[k*2],f->uv[k*2+1]);glVertex3f((s->x+v[k][0])/1024.f,-(s->y+v[k][1])/1024.f,(s->z+v[k][2])/1024.f);}glEnd();
 }
 glColor3f(1,1,1);
}
static void draw_darts(void){ /* Original DrawDart 48d160: 96-unit gradient line. */
 glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glBegin(GL_LINES);
 for(int at=world.dart_head,guard=0;at!=-1&&guard<256;guard++){
  if(at<0||at>=256)break;Tr4GDart *d=&world.darts[at];at=d->next;if(d->room<0||(uint32_t)d->room>=nr||!bounds[d->room].active)continue;
  int horizontal=(-tr4g_cos(&world,d->pitch)*96)>>14,dx=tr4g_sin(&world,d->yaw)*horizontal>>14,dz=tr4g_cos(&world,d->yaw)*horizontal>>14,dy=tr4g_sin(&world,d->pitch)*96>>14;
  glColor3ub(0,0,0);glVertex3f(d->x/1024.f,-d->y/1024.f,d->z/1024.f);glColor3ub(120,60,20);glVertex3f((d->x+dx)/1024.f,-(d->y+dy)/1024.f,(d->z+dz)/1024.f);
 }glEnd();
}
static void draw_ropes(void){ /* Original rope sprite: DEFAULT_SPRITES +16, 489540. */
 int sprite=fire_sprite_base+16;if(fire_sprite_base<0||sprite<0||(uint32_t)sprite>=effect_sprite_count)return;EffectSprite *s=&effect_sprites[sprite];float view[16];glGetFloatv(GL_MODELVIEW_MATRIX,view);float focal=height/(2*tanf((float)(camera_fov*PI/360)));
 glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_CURRENT_BIT);glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.5f);glDisable(GL_BLEND);glBindTexture(GL_TEXTURE_2D,textures[s->page]);glPushMatrix();glLoadIdentity();
 for(uint32_t item=0;item<world.nitems;item++){
  Tr4GItem *i=&world.items[item];if(i->object!=146||i->trigger<0||i->trigger>=world.nropes||i->pose.room<0||(uint32_t)i->pose.room>=nr||!bounds[i->pose.room].active)continue;Tr4GRope *r=&world.ropes[i->trigger];if(!r->active)continue;float v[24][3];
  for(int j=0;j<24;j++){float pos[3]={(r->anchor[0]+(r->mesh[j][0]>>16))/1024.f,-(r->anchor[1]+(r->mesh[j][1]>>16))/1024.f,(r->anchor[2]+(r->mesh[j][2]>>16))/1024.f};for(int a=0;a<3;a++)v[j][a]=view[a]*pos[0]+view[4+a]*pos[1]+view[8+a]*pos[2]+view[12+a];}
  for(int j=0;j<23;j++){float za=-v[j][2],zb=-v[j+1][2];if(za<=.03f||zb<=.03f||za>=20||zb>=20)continue;
   float dx=v[j+1][0]/zb-v[j][0]/za,dy=v[j+1][1]/zb-v[j][1]/za,n=sqrtf(dx*dx+dy*dy);if(n<=0)continue;float nx=-dy/n,ny=dx/n;
   float wa=fmaxf(j?3:1,6*focal/(za*1024))*za/focal,wb=fmaxf(3,6*focal/(zb*1024))*zb/focal;float shade=127.f/255;if(za>12)shade*=fmaxf(0,(20-za)/8);glColor3f(shade,shade,shade);
   glBegin(GL_QUADS);for(int corner=0;corner<4;corner++){int bottom=corner==1||corner==2,right=corner>=2;float *p=v[j+bottom],extent=bottom?wb:wa,sign=right?1.f:-1.f;glTexCoord2f(s->uv[right?2:0],s->uv[bottom?3:1]);glVertex3f(p[0]+sign*nx*extent,p[1]+sign*ny*extent,p[2]);}glEnd();
  }
 }glPopMatrix();glPopAttrib();
}
