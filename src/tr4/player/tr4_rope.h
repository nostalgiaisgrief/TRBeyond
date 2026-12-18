/* Rope fixed-point primitives and attached Lara pendulum, reconstructed from
   root 453f60, 459450..459de8 and the 4241a0..424950 controls. */
_Static_assert(sizeof(Tr4GRope)==0x5b4,"rope layout");
int tr4g_rope_contact(const Tr4GRope *r,int x,int y,int z,int radius){ /* 4592e0 */
 for(int j=0;j<22;j++){
  if(y<=(r->mesh[j][1]>>16)+r->anchor[1]||y>=(r->mesh[j+1][1]>>16)+r->anchor[1])continue;
  int32_t d[3];int point[3]={x,y,z};uint32_t sum=0;
  for(int k=0;k<3;k++){d[k]=point[k]-((int32_t)((uint32_t)r->mesh[j][k]+r->mesh[j+1][k])>>17)-r->anchor[k];sum+=(uint32_t)d[k]*(uint32_t)d[k];}
  if((int32_t)sum<(radius+64)*(radius+64))return j;
 }return -1;
}
void tr4g_rope_point(const Tr4GRope *r,int distance,int32_t out[3]){ /* 459060 */
 int j=distance>>7,fraction=distance&127;if(j<0||j>=24){memcpy(out,r->anchor,12);return;}
 for(int k=0;k<3;k++)out[k]=((int32_t)((uint32_t)r->normal[j][k]*fraction)>>16)+(r->mesh[j][k]>>16)+r->anchor[k];
}
static int32_t rope_sqrt(int32_t n){
 int32_t result=0;for(int32_t bit=0x40000000;bit;bit>>=2){int32_t trial=result+bit;result>>=1;if(trial<=n){n-=trial;result|=bit;}}return result;
}
static int32_t rope_distance(const int32_t v[3]){
 uint32_t sum=0;for(int k=0;k<3;k++){int32_t n=v[k]>>16;sum+=(uint32_t)n*(uint32_t)n;}if((int32_t)sum<0)sum=0-sum;return rope_sqrt((int32_t)sum);
}
void tr4g_rope_normalize(int32_t v[3]){ /* 459450 */
 if(!(v[0]>>16)&&!(v[1]>>16)&&!(v[2]>>16))return;
 int32_t divisor=(int32_t)((uint32_t)rope_distance(v)<<16)>>8;
 if(!divisor)return;int32_t scale=(int32_t)((uint32_t)(0x1000000/divisor)<<8)>>8;
 for(int k=0;k<3;k++)v[k]=(int32_t)(((int64_t)v[k]*scale)>>16);
}
void tr4g_rope_init(Tr4GRope *r,const int32_t anchor[3],int32_t direction[3],int length){
 memcpy(r->anchor,anchor,sizeof r->anchor);r->length=(int32_t)((uint32_t)length<<16);
 for(int k=0;k<3;k++)direction[k]=(int32_t)((uint32_t)direction[k]<<16);tr4g_rope_normalize(direction);
 for(int j=0;j<24;j++)for(int k=0;k<3;k++){r->position[j][k]=(int32_t)(((int64_t)direction[k]*(int32_t)((uint32_t)r->length*j))>>16);r->velocity[j][k]=0;}r->active=0;
}
static void rope_constraint(int32_t a[3],int32_t b[3],int32_t va[3],int32_t vb[3],int32_t length){ /* 459510 */
 int32_t d[3];for(int k=0;k<3;k++)d[k]=(int32_t)((uint32_t)b[k]+vb[k]-a[k]-va[k]);
 int32_t correction=(int32_t)(((uint32_t)rope_distance(d)<<16)-length)>>1;tr4g_rope_normalize(d);
 for(int k=0;k<3;k++){int32_t c=(int32_t)(((int64_t)d[k]*correction)>>16);va[k]=(int32_t)((uint32_t)va[k]+c);vb[k]=(int32_t)((uint32_t)vb[k]-c);}
}
void tr4g_rope_free_tick(Tr4GRope *r){ /* 459890, unattached + no pending release */
 for(int j=0;j<23;j++)rope_constraint(r->position[j],r->position[j+1],r->velocity[j],r->velocity[j+1],r->length);
 for(int j=0;j<24;j++)for(int k=0;k<3;k++)r->position[j][k]=(int32_t)((uint32_t)r->position[j][k]+r->velocity[j][k]);
 for(int j=0;j<24;j++){r->velocity[j][1]+=0x30000;r->velocity[j][0]-=r->velocity[j][0]>>7;r->velocity[j][2]-=r->velocity[j][2]>>7;}
 memset(r->position[0],0,12);memset(r->velocity[0],0,12);
 for(int j=0;j<23;j++){for(int k=0;k<3;k++)r->normal[j][k]=r->position[j+1][k]-r->position[j][k];tr4g_rope_normalize(r->normal[j]);}
 memcpy(r->mesh[0],r->position[0],12);for(int j=1;j<24;j++)for(int k=0;k<3;k++)r->mesh[j][k]=r->mesh[j-1][k]+(int32_t)(((int64_t)r->normal[j-1][k]*r->length)>>16);
}
void tr4g_rope_simulate(Tr4GRope *ropes,int id,Tr4GPendulum *p,Tr4GPendulum *idle,int held,int segment){ /* 459890 */
 Tr4GRope *r=&ropes[id];Tr4GPendulum *d=idle;int changed=0;
 if(id==held){
  d=p;if(p->node!=segment+1){int n=segment+1;memcpy(p->position,r->position[n],12);if(p->node==-1)for(int k=0;k<3;k++)p->velocity[k]+=r->velocity[n][k];p->node=n;p->rope=id;changed=1;}
 }else if(held==-1&&p->rope!=-1){
  Tr4GRope *old=&ropes[p->rope];for(int j=0;j<p->node;j++)memcpy(old->velocity[j],old->velocity[p->node],12);memset(p,0,sizeof *p);p->node=p->rope=-1;
 }
 if(held!=-1){
  int32_t direction[3];for(int k=0;k<3;k++)direction[k]=d->position[k]-r->position[0][k];tr4g_rope_normalize(direction);
  for(int j=d->node;j>=0;j--)for(int k=0;k<3;k++){int32_t previous=j?r->mesh[j-1][k]:r->normal[23][k];r->position[j][k]=previous+(int32_t)(((int64_t)direction[k]*r->length)>>16);r->velocity[j][k]=0;}
  if(changed){int32_t delta[3];for(int k=0;k<3;k++){delta[k]=d->position[k]-r->position[d->node][k];r->position[d->node][k]=d->position[k];}for(int j=d->node;j<24;j++)for(int k=0;k<3;k++){r->position[j][k]-=delta[k];r->velocity[j][k]=0;}}
  int32_t delta[3];for(int k=0;k<3;k++)delta[k]=d->position[k]+d->velocity[k]-r->position[0][k];int32_t correction=(int32_t)((uint32_t)rope_distance(delta)<<16)-r->length*d->node;tr4g_rope_normalize(delta);
  for(int k=0;k<3;k++)d->velocity[k]-=(int32_t)(((int64_t)delta[k]*correction)>>16);
  d->velocity[1]+=0x60000;for(int k=0;k<3;k++)d->position[k]+=d->velocity[k];d->velocity[0]-=d->velocity[0]>>8;d->velocity[2]-=d->velocity[2]>>8;
 }
 for(int j=d->node;j<23;j++)rope_constraint(r->position[j],r->position[j+1],r->velocity[j],r->velocity[j+1],r->length);
 for(int j=0;j<24;j++)for(int k=0;k<3;k++)r->position[j][k]+=r->velocity[j][k];
 for(int j=d->node;j<24;j++){r->velocity[j][1]+=0x30000;int shift=d->rope!=-1?4:7;r->velocity[j][0]-=r->velocity[j][0]>>shift;r->velocity[j][2]-=r->velocity[j][2]>>shift;}
 memset(r->position[0],0,12);memset(r->velocity[0],0,12);
 for(int j=0;j<23;j++){for(int k=0;k<3;k++)r->normal[j][k]=r->position[j+1][k]-r->position[j][k];tr4g_rope_normalize(r->normal[j]);}
 int start=id==held?d->node:0;memcpy(r->mesh[start],r->position[start],12);
 for(int j=start+1;j<24;j++)for(int k=0;k<3;k++)r->mesh[j][k]=r->mesh[j-1][k]+(int32_t)(((int64_t)r->normal[j-1][k]*r->length)>>16);
 for(int j=0;j<start;j++)memcpy(r->mesh[j],r->position[j],12);
}
static int32_t rope_dot(const int32_t a[3],const int32_t b[3]){uint32_t sum=0;for(int k=0;k<3;k++)sum+=(uint32_t)a[k]*b[k];return (int32_t)sum>>14;}
static void rope_scale(const int32_t a[3],int32_t scale,int32_t out[3]){for(int k=0;k<3;k++)out[k]=(int32_t)((uint32_t)a[k]*scale)>>14;}
static void rope_cross(const int32_t a[3],const int32_t b[3],int32_t out[3]){int32_t v[3];for(int k=0;k<3;k++){int n=(k+1)%3,m=(k+2)%3;v[k]=(int32_t)((uint32_t)a[n]*b[m]-(uint32_t)a[m]*b[n])>>14;}memcpy(out,v,12);}
static void rope_unit14(int32_t v[3]){for(int k=0;k<3;k++)v[k]=(int32_t)((uint32_t)v[k]<<16);tr4g_rope_normalize(v);for(int k=0;k<3;k++)v[k]>>=2;}
void tr4g_rope_align(const Tr4GWorld *w,const Tr4GRope *r,Tr4GPlayer *p,int segment,int yaw,int yoffset){ /* 458b90 */
 const int16_t *frame=collision_frame(w,p);if(!frame||segment<1||segment>22)return;
 int32_t a[3],b[3],up[3],perp[3],projection[3],axis[3]={4096,0,0},parallel[3],cross[3],forward[3],side[3];
 int distance=(segment-1)*128+frame[7];tr4g_rope_point(r,distance,a);tr4g_rope_point(r,distance-192,b);for(int k=0;k<3;k++)up[k]=a[k]-b[k];rope_unit14(up);
 rope_scale(up,rope_dot(axis,up),projection);for(int k=0;k<3;k++)perp[k]=axis[k]-projection[k];int angle=(int16_t)(yaw-16380),cs=tr4g_cos(w,angle),sn=tr4g_sin(w,angle);
 rope_scale(perp,cs,forward);rope_scale(up,rope_dot(up,perp),parallel);rope_scale(parallel,4096-cs,parallel);rope_cross(up,perp,cross);rope_scale(cross,sn,cross);
 for(int k=0;k<3;k++)forward[k]+=parallel[k]+cross[k];rope_unit14(forward);rope_cross(up,forward,side);rope_unit14(side);
 p->yaw=(int16_t)-target_angle(w,forward[2],forward[0]);int horiz=rope_sqrt(forward[2]*forward[2]+forward[0]*forward[0]);p->pitch=(int16_t)target_angle(w,horiz,forward[1]);
 if((forward[1]>=0&&p->pitch>0)||(forward[1]<0&&p->pitch<0))p->pitch=(int16_t)-p->pitch;
 int sin_y=tr4g_sin(w,p->yaw),cos_y=tr4g_cos(w,p->yaw);p->roll=(int16_t)-target_angle(w,side[0]*cos_y-side[2]*sin_y,up[2]*sin_y-up[0]*cos_y);
 FixedMatrix m=identity();rotate(w,&m,p->yaw,1);rotate(w,&m,p->pitch,0);rotate(w,&m,p->roll,2);
 p->x=(r->mesh[segment][0]>>16)+r->anchor[0]+((-112*m.m[2])>>14);p->y=(r->mesh[segment][1]>>16)+r->anchor[1]+yoffset+((-112*m.m[6])>>14);p->z=(r->mesh[segment][2]>>16)+r->anchor[2]+((-112*m.m[10])>>14);
}
static void rope_swing_frame(const Tr4GWorld *w,Tr4GPlayer *p,Tr4GRopeControl *c){ /* 424320 */
 int base=w->animations[394].base;c->front=(int16_t)(c->front>9000?9000:c->front);c->back=(int16_t)(c->back>9000?9000:c->back);
 if(c->phase){
  if(p->pitch>0&&p->pitch-c->last_pitch< -100){c->peak_front=c->last_pitch;c->phase=0;c->back=0;int target=(base+47+c->front*15/18000)*256;c->boost=(uint8_t)(target>c->target_frame);if(c->boost)c->target_frame=target;tr4g_sound_emit(w,351,p,0);}
  else if(c->last_pitch<0&&c->frame==c->target_frame){c->boost=0;c->target_frame=(base+47+c->back*15/18000)*256;c->frame_speed=(uint16_t)(c->back*15/9000+1);}
  else if(c->frame_speed<512)c->frame_speed=(uint16_t)(c->frame_speed+c->back*(c->boost?31:7)/9000+1);
 }else{
  if(p->pitch<0&&p->pitch-c->last_pitch>100){c->peak_back=c->last_pitch;c->phase=1;c->front=0;int target=(base+17-c->back*15/18000)*256;c->boost=(uint8_t)(target<c->target_frame);if(c->boost)c->target_frame=target;tr4g_sound_emit(w,351,p,0);}
  else if(c->last_pitch>0&&c->frame==c->target_frame){c->boost=0;c->target_frame=(base+17-c->front*15/18000)*256;c->frame_speed=(uint16_t)(c->front*15/9000+1);}
  else if(c->frame_speed<512)c->frame_speed=(uint16_t)(c->frame_speed+c->front*(c->boost?31:7)/9000+1);
 }
 c->last_pitch=p->pitch;if(c->phase){if(p->pitch>c->front)c->front=p->pitch;}else if(p->pitch< -c->back)c->back=(int16_t)abs(p->pitch);
}
void tr4g_rope_release(const Tr4GWorld *w,Tr4GPlayer *p,Tr4GRopeControl *c,const Tr4GPendulum *d){ /* 4241d0 */
 p->speed=(int16_t)((abs(d->velocity[0]>>16)+abs(d->velocity[2]>>16))>>1);p->pitch=0;p->y+=320;set_animation(w,p,34);p->fall=0;p->state=p->goal=3;p->gravity=1;p->gun_status=0;c->rope=-1;
}
static void rope_impulse(const Tr4GWorld *w,Tr4GPendulum *d,int yaw,int amount){ /* 424150,4597d0 */
 int32_t impulse[3]={(tr4g_sin(w,yaw)*(uint16_t)amount)>>2,0,(tr4g_cos(w,yaw)*(uint16_t)amount)>>2};
 if((d->node&~1)<24){int divisor=(12-(d->node>>1))*2;int scale=(4096/divisor)*256;for(int k=0;k<3;k++)impulse[k]=(int32_t)(((int64_t)impulse[k]*scale)>>16);}
 for(int k=0;k<3;k++)d->velocity[k]+=impulse[k];
}
int tr4g_rope_grab(const Tr4GWorld *w,const Tr4GRope *r,Tr4GPlayer *p,Tr4GRopeControl *c,Tr4GPendulum *d,int id,unsigned input){ /* 459100 */
 if(!(input&TR_ACTION)||p->gun_status||(p->state!=11&&p->state!=28)||!p->gravity||p->fall<=0||!r->active)return 0;
 int segment=tr4g_rope_contact(r,p->x,p->y+frame_bound(w,p,2)+512,p->z+((tr4g_cos(w,p->yaw)*frame_bound(w,p,5))>>14),p->state==11?128:64);if(segment<0)return 0;
 int goal=p->goal;if(p->state==11){set_animation(w,p,379);p->state=114;c->frame=(w->animations[394].base+32)*256;c->target_frame=(w->animations[394].base+60)*256;}else{set_animation(w,p,371);p->state=111;}p->goal=(int16_t)goal;p->gravity=0;p->fall=0;p->gun_status=1;c->rope=id;c->segment=(uint8_t)segment;c->yaw=p->yaw;
 tr4g_rope_align(w,r,p,segment,c->yaw,c->yoffset);memset(d->velocity,0,12);rope_impulse(w,d,p->yaw,(uint16_t)(p->speed*16));return 1;
}
void tr4g_ropes_start(Tr4GWorld *w){
 memset(w->ropes,0,sizeof w->ropes);w->nropes=0;memset(&w->pendulum,0,sizeof w->pendulum);w->pendulum.node=w->pendulum.rope=-1;memset(&w->rope_idle,0,sizeof w->rope_idle);w->rope_idle.rope=-1;memset(&w->rope_control,0,sizeof w->rope_control);w->rope_control.rope=-1;
 for(uint32_t j=0;j<w->nitems;j++){Tr4GItem *i=&w->items[j];if(i->object!=146)continue;if(w->nropes>=5)continue;
  Tr4GQuery q=tr4g_query(w,i->pose.room,i->pose.x,i->pose.y,i->pose.z);int32_t anchor[3]={i->pose.x,q.ceiling,i->pose.z},direction[3]={0,16384,0};i->trigger=w->nropes;tr4g_rope_init(&w->ropes[w->nropes++],anchor,direction,128);i->active=1;
 }
}
void tr4g_ropes_tick(Tr4GWorld *w){
 for(uint32_t j=0;j<w->nitems;j++){Tr4GItem *i=&w->items[j];if(i->object!=146||!i->active||i->trigger<0||i->trigger>=w->nropes)continue;Tr4GRope *r=&w->ropes[i->trigger];r->active=tr4g_trigger_active(i);if(r->active)tr4g_rope_simulate(w->ropes,i->trigger,&w->pendulum,&w->rope_idle,w->rope_control.rope,w->rope_control.segment);}
}
void tr4g_ropes_contact(Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 if(w->rope_control.rope!=-1)return;
 for(uint32_t j=0;j<w->nitems;j++){Tr4GItem *i=&w->items[j];if(i->object!=146||i->trigger<0||i->trigger>=w->nropes)continue;int neighbor=i->pose.room==p->room;
  if(!neighbor&&p->room>=0&&(uint32_t)p->room<w->nr)for(uint32_t k=0;k<w->rooms[p->room].nneighbors;k++)if(w->rooms[p->room].neighbors[k]==i->pose.room)neighbor=1;
  if(neighbor&&tr4g_rope_grab(w,&w->ropes[i->trigger],p,&w->rope_control,&w->pendulum,i->trigger,input))return;
 }
}
void tr4g_rope_control(const Tr4GWorld *w,Tr4GPlayer *p,Tr4GRopeControl *c,Tr4GPendulum *d,const Tr4GRope *r,unsigned input){
 int mode=p->state;
 if(mode==90||mode==91){if(!(input&TR_ACTION)){tr4g_rope_release(w,p,c,d);return;}if(input&(mode==90?TR_LEFT:TR_RIGHT))c->yaw=(int16_t)(c->yaw+(mode==90?256:-256));else p->goal=111;return;}
 if(mode==111){
  if(!(input&TR_ACTION)){tr4g_rope_release(w,p,c,d);return;}rope_swing_frame(w,p,c);
  if(input&0x40000000){c->frame=c->target_frame=(w->animations[394].base+32)*256;p->goal=114;}
  else if((input&TR_FORWARD)&&c->segment>4)p->goal=112;
  else if((input&TR_BACK)&&c->segment<21){p->goal=113;c->down_flag=0;c->down_count=0;}
  else if(input&TR_LEFT)p->goal=90;else if(input&TR_RIGHT)p->goal=91;return;
 }
 if(mode==112){if(input&TR_ROLL){tr4g_rope_release(w,p,c,d);return;}c->camera_elevation=5460;const Tr4GAnimation *a=&w->animations[p->animation];if(p->frame==a->end){p->frame=a->base;c->segment-=2;}if(!(input&TR_FORWARD)||c->segment<=4)p->goal=111;return;}
 if(mode==113){
  if(!(input&TR_ACTION)){tr4g_rope_release(w,p,c,d);return;}c->camera_elevation=5460;
  if(!c->down_flag){if(!c->down_count){c->yoffset=0;c->down_step=(int32_t)((uint32_t)(r->mesh[c->segment+1][1]-r->mesh[c->segment][1])>>17);c->down_count=1;}c->yoffset+=c->down_step;if(!--c->down_count)c->down_flag=1;return;}
  if(p->animation==384&&p->frame==w->animations[384].end){p->frame=w->animations[384].base;c->segment++;c->down_flag=0;c->yoffset=0;}
  if(!(input&TR_BACK)||c->segment>=21)p->goal=111;return;
 }
 if(mode!=114)return;c->camera_distance=2048;rope_swing_frame(w,p,c);
 if(p->animation!=394){if(p->frame==w->animations[387].base+15)rope_impulse(w,d,p->yaw,256);return;}
 if(input&0x40000000){int amount=abs(c->last_pitch)>=9000?0:((9000-abs(c->last_pitch))*192/9000)>>5;rope_impulse(w,d,p->yaw+(c->phase?0:32760),amount);}
 if(c->frame<c->target_frame){c->frame+=c->frame_speed;if(c->frame>c->target_frame)c->frame=c->target_frame;}else if(c->frame>c->target_frame){c->frame-=c->frame_speed;if(c->frame<c->target_frame)c->frame=c->target_frame;}p->frame=(int16_t)(c->frame>>8);
 if(!(input&0x40000000)&&p->frame==w->animations[394].base+32&&c->back<6750&&c->front<6750){set_animation(w,p,373);p->state=p->goal=111;}
 if((input&TR_JUMP)&&c->rope!=-1){
  if(p->pitch<0){p->speed=0;p->fall=-20;}else{p->speed=(int16_t)(p->pitch/128);p->fall=-112;}p->pitch=0;p->gravity=1;p->gun_status=0;int offset=p->frame-w->animations[394].base;set_animation(w,p,offset<=21?386:offset<=42?407:406);p->state=p->goal=11;c->rope=-1;
 }
}
