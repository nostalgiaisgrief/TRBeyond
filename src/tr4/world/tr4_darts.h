/* Dart flight and impact: 414150. Smoke RNG: 435e30. */
static void dart_smoke_random(Tr4GWorld *w,const Tr4GPlayer *p,int x,int z,int xv,int zv,int impact){
 if(abs(p->x-x)>16384||abs(p->z-z)>16384)return;
 for(int j=0;j<4;j++)guide_random(w);
 if(impact||!xv)guide_random(w);guide_random(w);if(impact||!zv)guide_random(w);
 if(guide_random(w)&1)for(int j=0;j<3;j++)guide_random(w);
 guide_random(w);if(!impact){guide_random(w);guide_random(w);}
}
void tr4g_dart_control(Tr4GWorld *w,Tr4GDart *d,Tr4GPlayer *p){
 if(!d->active)return;
 if(d->touch){p->health=(int16_t)(p->health-25);p->poison=(int16_t)(p->poison+160);guide_random(w);d->active=0;return;}
 int ox=d->x,oz=d->z,speed=mul_shift(d->speed,tr4g_cos(w,d->pitch),14);
 d->x+=mul_shift(speed,tr4g_sin(w,d->yaw),14);d->z+=mul_shift(speed,tr4g_cos(w,d->yaw),14);d->y-=mul_shift(d->speed,tr4g_sin(w,d->pitch),14);
 Tr4GQuery q=tr4g_query(w,d->room,d->x,d->y,d->z);d->room=(int16_t)q.room;d->floor=q.floor;
 if(d->y>=q.floor){for(int j=0;j<4;j++)dart_smoke_random(w,p,ox,oz,0,0,1);d->active=0;}
}
void tr4g_darts_reset(Tr4GWorld *w){
 memset(w->darts,0,sizeof w->darts);w->dart_head=-1;w->dart_free=w->nitems<256?(int)w->nitems:-1;
 for(int j=(int)w->nitems;j<256;j++)w->darts[j].next=j==255?-1:j+1;
}
int tr4g_dart_emit(Tr4GWorld *w,Tr4GItem *i,const Tr4GPlayer *p){ /* 413f90 */
 if(i->active){if(i->timer>0){i->timer--;return -1;}i->timer=24;}
 int id=w->dart_free;if(id<0||id>=256)return -1;Tr4GDart *d=&w->darts[id];w->dart_free=d->next;
 int xoff=0,zoff=0;switch(i->pose.yaw){case 0:zoff=512;break;case -32768:zoff=-512;break;case 16384:xoff=512;break;case -16384:xoff=-512;break;}
 memset(d,0,sizeof *d);d->x=i->pose.x+xoff;d->y=i->pose.y-512;d->z=i->pose.z+zoff;d->room=i->pose.room;d->yaw=(int16_t)(i->pose.yaw+32768);d->speed=256;
 for(int j=0;j<5;j++){int random=-guide_random(w),xv=0,zv=0;if(xoff)xv=random&(abs(xoff*2)-1);else zv=random&(abs(zoff*2)-1);if(xoff<0)xv=-xv;if(zoff<0)zv=-zv;dart_smoke_random(w,p,d->x,d->z,xv,zv,0);}
 d->active=1;d->next=w->dart_head;w->dart_head=id;Tr4GPlayer sound={0};sound.x=d->x;sound.y=d->y;sound.z=d->z;tr4g_sound_emit(w,325,&sound,0);return id;
}
void tr4g_darts_tick(Tr4GWorld *w,Tr4GPlayer *p){
 int *link=&w->dart_head;
 for(int guard=0;*link!=-1&&guard<256;guard++){
  int id=*link;if(id<0||id>=256)break;Tr4GDart *d=&w->darts[id];tr4g_dart_control(w,d,p);
  if(!d->active){*link=d->next;d->next=w->dart_free;w->dart_free=id;}else link=&d->next;
 }
 for(uint32_t j=0;j<w->nitems;j++)if(w->items[j].object==115&&w->items[j].active)tr4g_dart_emit(w,&w->items[j],p);
}
void tr4g_darts_contact(Tr4GWorld *w,Tr4GPlayer *p,Tr4GPlayer *old,int radius){
 for(int at=w->dart_head,guard=0;at!=-1&&guard<256;guard++){
  if(at<0||at>=256)break;Tr4GDart *d=&w->darts[at];at=d->next;d->touch=0;
  int near=d->room==p->room;if(!near&&p->room>=0&&(uint32_t)p->room<w->nr){Tr4GRoom *r=&w->rooms[p->room];for(uint32_t j=0;j<r->nneighbors;j++)if(r->neighbors[j]==d->room)near=1;}
  if(near&&tr4g_dart_touch(w,d,p,radius)){d->touch=1;tr4g_dart_push(w,d,p,old,radius,0);}
 }
}
