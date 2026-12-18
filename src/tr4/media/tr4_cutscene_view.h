static int load_cut_archive(void){
 if(!cut_archive){
  FILE *f=fopen(asset_path("cutscenes.bv4"),"rb");if(!f)return 0;
  if(fseek(f,0,SEEK_END)){fclose(f);return 0;}
  long length=ftell(f);if(length<=0||length>8000000){fclose(f);return 0;}
  rewind(f);uint8_t *data=malloc((size_t)length);
  if(!data||fread(data,1,(size_t)length,f)!=(size_t)length){free(data);fclose(f);return 0;}
  fclose(f);cut_archive=data;cut_archive_bytes=(size_t)length;
 }
 return 1;
}

static void bind_level_cutscenes(void){
 if(world.script_level!=4&&world.script_level!=2&&world.script_level!=15&&world.script_level!=28&&world.script_level!=37&&world.script_level!=38)return;
 if(!load_cut_archive()||!tr4g_cut_bind(&world,cut_archive,cut_archive_bytes))fail("Cannot load the original cutscene archive. Run build.ps1.");
}
static GLuint cut_hand_mesh(int joint){
 if(joint==14&&world.cut&&world.cut->lara_mouth){const ItemModel *model=&item_models[world.cut->lara_mouth];if(model->count>14)return model->mesh[14];}
 int swap=((view_clip->id==1||view_clip->id==2)&&joint==13)||(view_clip->id==21&&joint==10);
 return swap&&(unsigned)joint<item_models[417].count?item_models[417].mesh[joint]:skin[joint];
}
static void set_cut_view(void){
 const Tr4GCutNode *target=&view_clip->camera.nodes[0],*eye=&view_clip->camera.nodes[1];
 int x=view_clip->origin[0]+2*eye->value[0];int y=view_clip->origin[1]+2*eye->value[1];int z=view_clip->origin[2]+2*eye->value[2];
 camera[0]=x/1024.f;camera[1]=-y/1024.f;camera[2]=z/1024.f;
 float dx=target->value[0]-eye->value[0],dy=eye->value[1]-target->value[1],dz=target->value[2]-eye->value[2];
 yaw=atan2f(dx,dz);pitch=atan2f(dy,sqrtf(dx*dx+dz*dz));
 /* 48f9d0 derives the focal length from the window width. The view
    matrix scales its vertical row by (4/3)/(width/height) at 49008a. */
 int half_angle=0x2ce0/2;
 int focal=(width/2)*tr4g_cos(&world,half_angle)/tr4g_sin(&world,half_angle);
 if(focal>0)camera_fov=atanf((float)width/(2.f*focal*(4.f/3.f)))*(360.f/(float)PI);
 current=world.cut&&world.cut->phase>=2?world.cut->camera_room:tr4g_cut_room(&world,x,y,z,current);
}
static void draw_clip_actors(const Tr4GCutClip *clip,const ItemModel *models){
 for(int i=1;i<clip->actor_count;i++){
  if(clip->id==9&&((i>=3&&i<=7&&clip->frame<3000)||(i==1&&((clip->frame>=1300&&clip->frame<1677)||clip->frame>=3000))))continue;
  const Tr4GCutTrack *track=&clip->actors[i];if(track->object<0||track->object>=465)continue;
  const ItemModel *model=&models[track->object];Tr4GMatrix pose[32];
  if(!tr4g_cut_pose(&world,track,model->bones,(int)model->count,pose))continue;
  glPushMatrix();glTranslatef(clip->origin[0]/1024.f,-clip->origin[1]/1024.f,clip->origin[2]/1024.f);
  glScalef(1/1024.f,-1/1024.f,1/1024.f);glColor3f(1,1,1);
  for(unsigned j=0;j<model->count;j++){
   GLuint mesh=model->mesh[j];
   /* 45c4c4 installs MESH_SWAP_1; 46d030 enables joints 7 and 18. */
   if(i==1&&clip->id>=7&&clip->id<=9&&(j==7||j==18)&&models[417].count>j)mesh=models[417].mesh[j];
   if(i==1&&j==21&&world.cut&&world.cut->guide_mouth){const ItemModel *mouth=&models[world.cut->guide_mouth];if(mouth->count>j)mesh=mouth->mesh[j];}
   glPushMatrix();glMultMatrixf(pose[j].m);glCallList(mesh);glPopMatrix();
  }
  glPopMatrix();
 }
}
