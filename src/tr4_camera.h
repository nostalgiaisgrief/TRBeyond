/* Render interpolation around the native fixed-tick chase camera.
   Camera simulation never depends on render frame rate. */
static int camera_reset=1;
static Tr4GCamera chase;
static Tr4GCameraPoint previous_camera,previous_target;
static uint32_t camera_tick;
static int cinematic,fly_view;
static Tr4GCamera saved_chase;
static float camera_fov=65,saved_fov=65;
static int tutorial_fade,tutorial_letterbox;
static void follow_lara(float dt){
 (void)dt;
 if(world.cut&&world.cut->phase>=2){cut_visible=1;view_clip=&world.cut->clip;set_cut_view();return;}
 if(cut_visible&&view_clip!=&preview_clip){cut_visible=0;view_clip=&preview_clip;camera_reset=1;}
 if((world.fly.active&&!world.fly.track_look)||world.fly.restored){
  fly_view=world.fly.active;
  tr4g_camera_scene_tick(&world,&player,&chase,0);camera_tick=player.ticks;camera_reset=0;
  previous_camera=chase.position;previous_target=chase.target;
  camera[0]=chase.position.x/1024.f;camera[1]=-chase.position.y/1024.f;camera[2]=chase.position.z/1024.f;
  float dx=(float)(chase.target.x-chase.position.x),dy=(float)(chase.position.y-chase.target.y),dz=(float)(chase.target.z-chase.position.z);
  yaw=atan2f(dx,dz);pitch=atan2f(dy,sqrtf(dx*dx+dz*dz));current=chase.position.room;
  int half=world.fly.fov/2,cs=tr4g_cos(&world,half),sn=tr4g_sin(&world,half);
  camera_fov=world.fly.active&&cs>0?atanf((float)sn/(cs*(4.f/3.f)))*(360.f/(float)PI):65;
  return;
 }
 if(fly_view){camera_fov=65;fly_view=0;}
 int reset=camera_reset||!chase.initialized||player.ticks<camera_tick;
 if(reset){cinematic=0;camera_fov=65;tutorial_fade=tutorial_letterbox=0;}
 if(reset||player.ticks!=camera_tick){
  previous_camera=chase.position;previous_target=chase.target;
  int fixed_cut=(world.camera_script.type==1||world.camera_script.type==5)&&world.camera_script.number!=world.camera_script.last;
  if(!cinematic)tr4g_camera_scene_tick(&world,&player,&chase,reset);
  if(world.script_level==38&&player.animation==443&&player.health<=0){
   const int32_t *point=world.camera_script.forced_position;
   chase.position=(Tr4GCameraPoint){point[0],point[1],point[2],point[3]};previous_camera=chase.position;
  }
  if(!cinematic&&fixed_cut){previous_camera=chase.position;previous_target=chase.target;}
  camera_tick=player.ticks;camera_reset=0;
  Tr4GTutorial *t=&world.tutorial;
  if(t->fade==255)tutorial_fade=255;else if(tutorial_fade>0){tutorial_fade-=16;if(tutorial_fade<0)tutorial_fade=0;}
  if(tutorial_letterbox<t->letterbox)tutorial_letterbox++;else if(tutorial_letterbox>t->letterbox)tutorial_letterbox--;
  if(t->camera_event==1){
   saved_chase=chase;saved_fov=camera_fov;int seq=t->speech_progress;
   if(seq<61&&world.guide_camera_index[seq]<15){
    const int32_t *v=world.guide_camera_presets[world.guide_camera_index[seq]];int flags=v[6];
    if(flags&65535)camera_fov=(float)(flags&65535);
    if(flags&0x40000){chase.position.x=v[0];chase.position.y=v[1];chase.position.z=v[2];}
    else {chase.position.x+=v[0];chase.position.y+=v[1];chase.position.z+=v[2];}
    if(flags&0x80000){chase.target.x=v[3];chase.target.y=v[4];chase.target.z=v[5];}
    else {chase.target.x+=v[3];chase.target.y+=v[4];chase.target.z+=v[5];}
    if(flags&0x20000)for(uint32_t j=0;j<world.nitems;j++)if(world.items[j].object==39){Tr4GPlayer *g=&world.items[j].pose;chase.target=(Tr4GCameraPoint){g->x,g->y-256,g->z,g->room};break;}
    int found=0;for(uint32_t j=0;j<world.nr;j++){Tr4GRoom *r=&world.rooms[j];Tr4GCameraPoint c=chase.position;
     if(c.y<r->top||c.y>r->bottom||c.x<r->x+1024||c.x>r->x+(r->nx-1)*1024||c.z<r->z+1024||c.z>r->z+(r->nz-1)*1024)continue;
     Tr4GQuery q=tr4g_query(&world,(int)j,c.x,c.y,c.z);if(q.valid&&c.y<=q.floor&&c.y>=q.ceiling){chase.position.room=(int)j;found=1;}break;
    }if(!found)chase.position=saved_chase.position;
   }
   cinematic=1;previous_camera=chase.position;previous_target=chase.target;t->camera_event=0;
  }else if(t->camera_event==-1){chase=saved_chase;camera_fov=saved_fov;cinematic=0;previous_camera=chase.position;previous_target=chase.target;t->camera_event=0;}
  if(reset){previous_camera=chase.position;previous_target=chase.target;}
 }
 float alpha=capture?1.f:(float)fmax(0,fmin(1,simulation_time*30));
 float target[3];
 camera[0]=(previous_camera.x+(chase.position.x-previous_camera.x)*alpha)/1024.f;
 camera[1]=-(previous_camera.y+(chase.position.y-previous_camera.y)*alpha)/1024.f;
 camera[2]=(previous_camera.z+(chase.position.z-previous_camera.z)*alpha)/1024.f;
 target[0]=(previous_target.x+(chase.target.x-previous_target.x)*alpha)/1024.f;
 target[1]=-(previous_target.y+(chase.target.y-previous_target.y)*alpha)/1024.f;
 target[2]=(previous_target.z+(chase.target.z-previous_target.z)*alpha)/1024.f;
 float dx=target[0]-camera[0],dy=target[1]-camera[1],dz=target[2]-camera[2];
 if(dx*dx+dz*dz>.000001f){yaw=atan2f(dx,dz);pitch=atan2f(dy,sqrtf(dx*dx+dz*dz));}
 Tr4GQuery q=tr4g_query(&world,chase.position.room,(int)(camera[0]*1024),(int)(-camera[1]*1024),(int)(camera[2]*1024));current=q.valid?q.room:player.room;
}
