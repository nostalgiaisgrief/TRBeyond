/* Read-only 30 Hz presentation snapshots, using the TR1B/TR2B hierarchy sampler. */
#include "../../shared/render/render_interpolation.h"
typedef struct {TombRenderTrack pose;float previous_origin[3];int previous_yaw,current_yaw,object;} Tr3RenderEntry;
static Tr3RenderEntry *home_render_entries,*home_render_entry;
static unsigned home_render_count;
static uint64_t home_render_tick;
static int home_render_enabled,home_render_camera_room;
static double home_render_alpha=1,home_render_eye[3],home_render_target[3];
static double home_render_camera[2][6];
static int home_render_shot;
static TombRenderTrack home_render_braid;
static void home_render_reset(void){
 if(home_render_tick && home_render_entries)memset(home_render_entries,0,home_render_count*sizeof *home_render_entries);
 memset(&home_render_braid,0,sizeof home_render_braid);home_render_tick=0;home_render_enabled=0;home_render_entry=NULL;home_render_alpha=1;
}
static void home_render_free(void){free(home_render_entries);home_render_entries=NULL;home_render_count=0;home_render_reset();}
static void home_render_item_pose(unsigned index,const Tr3HomeItem *item,int object,int snapshot){
            if(object==73)tr3_home_tony_pose(&home,index,tony_pose);
            if(object==70){if(snapshot){shiva_pose[0]=item->visual_active;memcpy(shiva_pose+1,item->item_flags,4*sizeof *shiva_pose);}else tr3_home_shiva_pose(&home,index,shiva_pose);}
            monkey_pose[0]=0;monkey_pose[1]=123;monkey_pose[2]=-1;
            if(object==44 || object==45 || object==46 || object==42 || object==50 || object==57 || ((object==56 || object==39) || object==61) || (object==51 || object==63) || (object==53 || (object==65 || object==60 || object==62)) || (object==22 || object==41) || object==23 || object==27 || object==20 || object==21 || object==26 || object==32 || object==35 || object==36 || object==34 || object==288 || object==40 || object==37)tr3_home_coastal_pose(&home,index,coastal_pose);
            if(object==64 && item){coastal_pose[0]=item->item_flags[1];coastal_pose[1]=item->item_flags[2];coastal_pose[2]=0;}
            if(object==15 && item)coastal_pose[0]=item->required;
            if(object==19 && item){coastal_pose[0]=(item->item_flags[2]>>13)+item->roll;coastal_pose[1]=(item->item_flags[2]>>13)-item->roll;coastal_pose[2]=item->age;}
            if(object==71 || object==28)tr3_home_monkey_pose(&home,index,monkey_pose);
}
static void home_render_record(TombRenderTrack *track,int node,int parent,int mesh){
 float matrix[16];glGetFloatv(GL_MODELVIEW_MATRIX,matrix);
 /* Original keyframe matrix blends can contain scale. Rebuild a rigid
    basis before storing parent-relative rotations, exactly as TR2B does. */
 double length=0;for(int i=0;i<3;i++)length+=matrix[i]*matrix[i];length=sqrt(length);
 if(length>0)for(int i=0;i<3;i++)matrix[i]/=(float)length;
 double dot=0;for(int i=0;i<3;i++)dot+=matrix[i]*matrix[4+i];length=0;
 for(int i=0;i<3;i++){matrix[4+i]-=(float)(dot*matrix[i]);length+=matrix[4+i]*matrix[4+i];}length=sqrt(length);
 if(length>0)for(int i=0;i<3;i++)matrix[4+i]/=(float)length;
 for(int i=0;i<3;i++)matrix[8+i]=matrix[(i+1)%3]*matrix[4+(i+2)%3]-matrix[(i+2)%3]*matrix[4+(i+1)%3];
 tomb_render_record(track,home_render_tick,node,parent,mesh,matrix);
}
static void home_render_parents(const uint8_t *model,int parents[64]){
 int stack[64],depth=0,parent=0;parents[0]=-1;
 for(unsigned i=1;i<tr3_u16(model+4) && i<64;i++){
  const uint8_t *bone=level->trees.data+4*(tr3_u32(model+8)+(i-1)*4);unsigned flags=tr3_u32(bone);
  if((flags&1) && depth)parent=stack[--depth];
  if((flags&2) && depth<64)stack[depth++]=parent;
  parents[i]=parent;parent=(int)i;
 }
}
static void home_render_native_matrix(const int joint[12],float matrix[16]){
 memset(matrix,0,16*sizeof *matrix);matrix[15]=1;
 for(int row=0;row<3;row++)for(int col=0;col<4;col++)matrix[col*4+row]=joint[row*4+col]/16384.f;
}
static int home_render_lara_mesh(int i){
 int gun[9],flare[4];tr3_home_gun_pose(&home,0,gun);int flaring=tr3_home_flare_pose(&home,flare),type=tr3_home_gun_type(&home),rifle=type>=4;
 int weapon=gun[8] && ((i==10 && (gun[7]&2)) || (i==13 && (gun[7]&1)) || (i==1 && !(gun[7]&1)) || (i==4 && !(gun[7]&2)));
 if(type==2)weapon=gun[8] && ((i==10 && (gun[7]&2)) || (i==4 && !(gun[7]&2)));
 if(rifle)weapon=gun[8] && (i==1 || i==4);
 int object=(tr3_home_kayak_paddle(&home) || tr3_home_minecart_pick(&home)) && i==10?11:rifle && i==10 && gun[7]?(type==5?6:type==8?9:type==6?7:type==7?8:3):flaring && flare[3] && i==13?10:weapon?(type==2?4:type==3?5:1):315;
 const uint8_t *m=tr3_model(level,object);return m?tr3_u16(m+6)+i:-1;
}
static void home_render_capture(void){
 if(!home_render_enabled || !level || !home.level)return;
 unsigned count=tr3_home_item_count(&home)+1;
 if(count>home_render_count){Tr3RenderEntry *entries=calloc(count,sizeof *entries);if(!entries)return;free(home_render_entries);home_render_entries=entries;home_render_count=count;home_render_tick=0;}
 home_render_tick++;glMatrixMode(GL_MODELVIEW);glPushMatrix();
 for(unsigned entry=0;entry<count;entry++){
  const Tr3HomeItem *item=entry?tr3_home_item(&home,entry-1):NULL;int object=entry?item->object:0;
  if(entry && ((int)entry-1==level->lara || item->status==3 || !tr3_object_draws_mesh(object)))continue;
  const uint8_t *m=tr3_model(level,object),*skin=tr3_model(level,entry?object:315);
  if(!m || !skin || tr3_u16(m+4)>64)continue;
  int x=entry?item->x:home.x,y=entry?item->y:home.y,z=entry?item->z:home.z,yaw=entry?item->yaw:home.yaw;
  int pitch=entry?item->pitch:home.pitch,roll=entry?item->roll:home.roll,room=entry?item->room:home.room;
  Tr3RenderEntry *e=home_render_entries+entry;float origin[3]={(float)x,(float)y,(float)z};
  memcpy(e->previous_origin,e->pose.origin,sizeof origin);e->previous_yaw=e->current_yaw;e->current_yaw=yaw;
  tomb_render_begin(&e->pose,home_render_tick,origin,room);if(e->object!=object)e->pose.reset=1;e->object=object;
  if(e->pose.reset){memcpy(e->previous_origin,origin,sizeof origin);e->previous_yaw=yaw;}
  if(entry)home_render_item_pose(entry-1,item,object,1);
  int animation=entry?item->animation:home.animation,frame=entry?item->frame:home.frame;
  if(!entry)tr3_home_hit_pose(&home,&animation,&frame);
  JointMatrix joints[64];int nodes=render_pose_joints(object,animation,frame,joints);if(!nodes)continue;
  int parents[64];home_render_parents(m,parents);
  int gun[9],flare[4];tr3_home_gun_pose(&home,0,gun);
  int native=!entry && (gun[8] || tr3_home_flare_pose(&home,flare) || tr3_home_kayak_paddle(&home) || tr3_home_minecart_pick(&home));
  for(int node=0;node<nodes;node++){
   glLoadIdentity();
   if(native){int joint[12];float matrix[16];tr3_home_visual_joint(&home,node,0,joint);home_render_native_matrix(joint,matrix);glMultMatrixf(matrix);}
   else{glTranslated(x,y+(object==14?32:object==19?128:0),z);glRotated(yaw*360./65536,0,1,0);glRotated(pitch*360./65536,1,0,0);glRotated(roll*360./65536,0,0,1);glMultMatrixf(joints[node]);}
   home_render_record(&e->pose,node,parents[node],entry?(int)pose_mesh(m,skin,node):home_render_lara_mesh(node));
  }
  if(!entry){int joint[12],mesh=tr3_home_back_gun(&home,joint);if(mesh){float matrix[16];home_render_native_matrix(joint,matrix);glLoadMatrixf(matrix);home_render_record(&e->pose,15,7,mesh);}}
 }
 const uint8_t *hair=tr3_model(level,2);
 if(hair && home_hair.ready && home_render_entries[0].pose.tick==home_render_tick){
  float origin[3]={(float)home.x,(float)home.y,(float)home.z};tomb_render_begin(&home_render_braid,home_render_tick,origin,home.room);
  if(home_render_entries[0].pose.reset)home_render_braid.reset=1;
  glLoadMatrixf(home_render_entries[0].pose.nodes[14].world);home_render_record(&home_render_braid,0,-1,0);
  for(int i=0;i<6;i++){glLoadIdentity();glTranslated(home_hair.p[i][0],home_hair.p[i][1],home_hair.p[i][2]);glRotated(home_hair.yaw[i]*360./65536,0,1,0);glRotated(home_hair.pitch[i]*360./65536,1,0,0);home_render_record(&home_render_braid,i+1,i,tr3_u16(hair+6)+i);}
 }
 glPopMatrix();
 memcpy(home_render_camera[0],home_render_camera[1],sizeof home_render_camera[0]);
 int shot=tr3_home_camera_shot(&home),cut=home_render_tick==1 || home_render_entries[0].pose.reset || shot!=home_render_shot;
 for(int i=0;i<3;i++){home_render_camera[1][i]=home.eye[i];home_render_camera[1][i+3]=home.target[i];if(fabs(home_render_camera[1][i]-home_render_camera[0][i])>2048)cut=1;}
 if(cut)memcpy(home_render_camera[0],home_render_camera[1],sizeof home_render_camera[0]);home_render_shot=shot;
}
static Tr3RenderEntry *home_render_item_entry(int item){
 return home_render_enabled && home_render_tick && home_render_alpha<1 && (unsigned)(item+1)<home_render_count?home_render_entries+item+1:NULL;
}
static void home_render_prepare(void){
 home_render_entry=NULL;home_render_alpha=home_render_enabled && home_render_tick && !c_paused && !save_screen && (home_phase==HOME_PLAY || home_phase==HOME_LOAD_FADE_OUT)?fmax(0,fmin(1,home_simulation_accumulator*30)):1;
 for(int i=0;i<3;i++){home_render_eye[i]=home.eye[i];home_render_target[i]=home.target[i];if(home_render_alpha<1){home_render_eye[i]=home_render_camera[0][i]+home_render_alpha*(home_render_camera[1][i]-home_render_camera[0][i]);home_render_target[i]=home_render_camera[0][i+3]+home_render_alpha*(home_render_camera[1][i+3]-home_render_camera[0][i+3]);}}
 Tr3Home at=home;at.room=home.camera_room;home_render_camera_room=tr3_home_visual_room(&at,(int)home_render_eye[0],(int)home_render_eye[1],(int)home_render_eye[2]);if(home_render_camera_room<0)home_render_camera_room=home.camera_room;
}
static int home_render_lara_matrix(int node,int mesh,float out[16]){
 Tr3RenderEntry *e=home_render_item_entry(-1);if(!e)return 0;
 if(mesh<0)mesh=e->pose.nodes[node].identity;
 return tomb_render_sample(&e->pose,home_render_tick,node,mesh,home_render_alpha,out);
}
static int home_render_pose(int id,int skin,unsigned mask){
 Tr3RenderEntry *e=home_render_entry;if(!e || e->object!=id || e->pose.tick!=home_render_tick)return 0;
 const uint8_t *m=tr3_model(level,id),*meshes=tr3_model(level,skin);if(!m || !meshes)return 0;
 float matrices[64][16];uint64_t valid=tomb_render_sample_all(&e->pose,home_render_tick,home_render_alpha,matrices);
 for(unsigned i=0;i<tr3_u16(m+4);i++){
  unsigned mesh=pose_mesh(m,meshes,i);if(!(valid&(UINT64_C(1)<<i)) || e->pose.nodes[i].identity!=(int)mesh)return 0;
 }
 for(unsigned i=0;i<tr3_u16(m+4);i++){
  glPushMatrix();glLoadMatrixd(visual_view);glMultMatrixf(matrices[i]);if(i>=32 || (mask&(1u<<i)))draw_mesh(pose_mesh(m,meshes,i));
  if(pose_flash_item && (id==40 || id==37 || id==51 || id==63 || id==39))home_enemy_flash(i);glPopMatrix();
 }
 return 1;
}
static int home_render_hair(int segment){
 if(!home_render_enabled || home_render_alpha>=1)return 0;const uint8_t *m=tr3_model(level,2);if(!m)return 0;
 float matrix[16];int mesh=tr3_u16(m+6)+segment;
 if(!tomb_render_sample(&home_render_braid,home_render_tick,segment+1,mesh,home_render_alpha,matrix))return 0;
 glPushMatrix();glMultMatrixf(matrix);draw_mesh(mesh);glPopMatrix();return 1;
}

static void home_render_origin(int item,int point[3],int *yaw){
 Tr3RenderEntry *e=home_render_item_entry(item);if(!e || e->pose.tick!=home_render_tick)return;
 for(int i=0;i<3;i++)point[i]=(int)lround(e->previous_origin[i]+home_render_alpha*(e->pose.origin[i]-e->previous_origin[i]));
 if(yaw)*yaw=(int16_t)(e->previous_yaw+(int)lround(home_render_alpha*(int16_t)(e->current_yaw-e->previous_yaw)));
}
