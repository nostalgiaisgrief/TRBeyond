/* Dual pistols, object 1. Arm frame boundaries and weapon properties
   are the first handgun rows at 4ad826 and 4ad86e. */
static int pistol_target(Tr4GWorld *w,Tr4GPlayer *p,int y,int16_t *az,int16_t *el){
 int selected=-1,best_angle=32767,best_distance=INT_MAX;
 for(unsigned j=0;j<w->nitems;j++){
  Tr4GItem *i=&w->items[j];Tr4GPlayer *s=&i->pose;
  if(!i->active||i->hidden||!i->guide.nav.nodes||s->health<=0)continue;
  int dx=s->x-p->x,dy=s->y-y,dz=s->z-p->z;
  if(abs(dx)>8192||abs(dy)>8192||abs(dz)>8192)continue;
  int d=dx*dx+dy*dy+dz*dz;if(d>=8192*8192)continue;
  int center_x=(frame_bound(w,s,0)+frame_bound(w,s,1))/2,center_z=(frame_bound(w,s,4)+frame_bound(w,s,5))/2;
  int cs=tr4g_cos(w,s->yaw),sn=tr4g_sin(w,s->yaw);
  dx+=(center_x*cs+center_z*sn)>>14;dz+=(center_z*cs-center_x*sn)>>14;
  dy+=frame_bound(w,s,2)+(frame_bound(w,s,3)-frame_bound(w,s,2))/3;
  int16_t yaw,pitch;bolt_angles(w,dx,dy,dz,&yaw,&pitch);yaw=(int16_t)(yaw-p->yaw);pitch=(int16_t)(pitch-p->pitch);
  if(abs(yaw)>10920||abs(pitch)>10920)continue;
  Tr4GCameraPoint a={p->x,y,p->z,p->room},b={p->x+dx,y+dy,p->z+dz,s->room};int room=p->room,zfirst=abs(dz)<=abs(dx);
  if(!los_axis(w,&a,&b,zfirst,&room)||!los_axis(w,&a,&b,!zfirst,&room))continue;
  Tr4GQuery q=tr4g_query(w,room,b.x,b.y,b.z);if(b.y<q.ceiling||b.y>q.floor)continue;
  if((int)j!=w->pistols.target&&(abs(yaw)>=best_angle+2730||d>=best_distance))continue;
  selected=(int)j;*az=yaw;*el=pitch;best_angle=abs(yaw);best_distance=d;
  if(selected==w->pistols.target)break;
 }
 return selected;
}
static void pistol_fire(Tr4GWorld *w,Tr4GPlayer *p,int hand,int y){
 if(!w->inventory[350])return;
 if(w->inventory[350]!=-1)w->inventory[350]--;
 Tr4GPistols *g=&w->pistols;
 int pitch=g->pitch[hand]+((guide_random(w)-16384)*1456)/65536;
 int yaw=p->yaw+g->yaw[hand]+((guide_random(w)-16384)*1456)/65536;
 if(g->target>=0){
  Tr4GItem *enemy=&w->items[g->target];int32_t spheres[32][4];int count=tr4g_object_spheres(w,enemy,spheres);
  int sn=tr4g_sin(w,yaw),cs=tr4g_cos(w,yaw),sp=tr4g_sin(w,pitch),cp=tr4g_cos(w,pitch);
  for(int k=0;k<count;k++){
   int x=spheres[k][0]-p->x,z=spheres[k][2]-p->z,dy=spheres[k][1]-y,r=spheres[k][3];
   int across=(x*cs-z*sn)>>14,forward=(x*sn+z*cs)>>14,up=(forward*sp+dy*cp)>>14,dist=(forward*cp-dy*sp)>>14;
   if(r<=0||abs(across)>=r||abs(up)>=r||dist<=r||across*across+up*up>r*r)continue;
   enemy->hit=1;enemy->guide.flags|=16;
   if(enemy->object!=45&&enemy->object!=47)enemy->pose.health--; /* HitTarget 42ea37 tests the undead registration bit. */
   break;
  }
 }
 tr4g_sound_emit(w,105,p,0x2000004);if(hand==0)tr4g_sound_emit(w,8,p,0);
}
void tr4g_pistols_tick(Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 Tr4GPistols *g=&w->pistols;
 if(p->health<=0){p->gun_status=p->animation==443;memset(g,0,sizeof *g);g->target=-1;return;}
 int water=p->water_status==1||p->water_status==2;
 if(!p->gun_status&&(input&32)&&!water&&(w->inventory[349]&1)){
  p->gun_status=2;memset(g,0,sizeof *g);g->target=-1;
 }else if(p->gun_status==4&&((input&32)||water))p->gun_status=3;
 if(p->gun_status==2){
  int frame=g->frame[0]+1;if(frame<5||frame>23)frame=5;
  if(frame==13){g->drawn[0]=g->drawn[1]=1;tr4g_sound_emit(w,6,p,0);}
  if(frame==23){p->gun_status=4;frame=0;}
  g->frame[0]=g->frame[1]=(int16_t)frame;return;
 }
 if(p->gun_status==3){
  for(int k=0;k<2;k++){
   int f=g->frame[k];
   if(f>=24)f=4;else if(f>0&&f<5){g->yaw[k]-=g->yaw[k]/f;g->pitch[k]-=g->pitch[k]/f;f--;}
   else if(!f){g->yaw[k]=g->pitch[k]=0;f=23;}else if(f>5){if(--f==12){g->drawn[k]=0;tr4g_sound_emit(w,7,p,0);}}
   g->frame[k]=(int16_t)f;
  }
  if(g->frame[0]==5&&g->frame[1]==5){p->gun_status=0;memset(g,0,sizeof *g);g->target=-1;}
  return;
 }
 if(p->gun_status!=4)return;
 int32_t joints[12][3];int y=p->y;
 if(tr4g_mesh_origins(w,p,&w->bones[0][0],12,joints)==12)y=joints[11][1];
 int16_t yaw=0,pitch=0;g->target=(int16_t)pistol_target(w,p,y,&yaw,&pitch);
 for(int k=0;k<2;k++){
  g->locked[k]=g->target>=0;g->yaw[k]+=(int16_t)clamp(yaw-g->yaw[k],-1820,1820);g->pitch[k]+=(int16_t)clamp(pitch-g->pitch[k],-1820,1820);
  int f=g->frame[k];
  if(g->locked[k]||(input&TR_ACTION)){
   if(f<4)f++;else if(f==4){if(input&TR_ACTION){pistol_fire(w,p,k,y);f=24;}}
   else if(f>=24&&++f==33)f=4;
  }else if(f>=24)f=4;else if(f>0&&f<=4)f--;
  g->frame[k]=(int16_t)f;
 }
}
