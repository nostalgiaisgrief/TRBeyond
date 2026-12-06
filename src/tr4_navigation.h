/* LOT navigation: root 4557b0, 43ff70, 43fff0, 440a40. */
static int guide_box(const Tr4GWorld *w,int room,int x,int z){
 int index;Tr4GSector *s=sector_at(w,room,x,z,0,&index);return s?(s->box>>4)&2047:2047;
}
static int guide_zone(const Tr4GWorld *w,int box,int type,int flipped){
 if(box<0||(uint32_t)box>=w->nboxes||type<0||type>=5)return -1;
 return w->zones[w->nboxes*(type+5*(flipped!=0))+box];
}
int tr4g_guide_ai_marker(Tr4GWorld *w,Tr4GItem *item,int object,int flipped){
 Tr4GGuide *g=&item->guide;Tr4GPlayer *p=&item->pose;
 int zone=guide_zone(w,guide_box(w,p->room,p->x,p->z),g->nav.type,flipped);
 for(uint32_t j=0;j<w->nai_markers;j++){
  Tr4GAiMarker *m=&w->ai_markers[j];if(m->object!=object||m->sequence!=g->sequence||m->room==255)continue;
  m->box=(int16_t)guide_box(w,m->room,m->x,m->z);
  if(guide_zone(w,m->box,g->nav.type,flipped)!=zone)continue;
  g->marker=*m;g->has_marker=1;
  if(!(m->flags&32)){g->marker.x+=mul_shift(tr4g_sin(w,m->yaw),256,14);g->marker.z+=mul_shift(tr4g_cos(w,m->yaw),256,14);}return 1;
 }return 0;
}
Tr4GAiInfo tr4g_guide_ai(const Tr4GWorld *w,const Tr4GItem *item,const Tr4GPlayer *enemy,int lara,int flipped){
 Tr4GAiInfo info={0};const Tr4GPlayer *p=&item->pose;const Tr4GNav *n=&item->guide.nav;
 info.box=(int16_t)guide_box(w,p->room,p->x,p->z);info.enemy_box=(int16_t)guide_box(w,enemy->room,enemy->x,enemy->z);
 info.zone=(int16_t)guide_zone(w,info.box,n->type,flipped);info.enemy_zone=(int16_t)guide_zone(w,info.enemy_box,n->type,flipped);
 if((info.enemy_box>=0&&(uint32_t)info.enemy_box<w->nboxes&&(w->boxes[info.enemy_box].overlap&n->block))||(n->nodes&&info.box>=0&&(uint32_t)info.box<w->nboxes&&(uint16_t)n->nodes[info.box].search==((uint16_t)n->search|0x8000)))info.enemy_zone|=0x4000;
 int yaw=lara?enemy->move_angle:enemy->yaw;
 /* Guide object pivot is zero (45c414); velocity prediction is 14 ticks. */
 int pivot=item->object==73||item->object==47||item->object==45||item->object==41||item->object==43?50:item->object==106?20:item->object==102||item->object==91?300:item->object==90?10:0;
 int dx=enemy->x-p->x+mul_shift(tr4g_sin(w,yaw),enemy->speed*14,14)-mul_shift(tr4g_sin(w,p->yaw),pivot,14),dz=enemy->z-p->z+mul_shift(tr4g_cos(w,yaw),enemy->speed*14,14)-mul_shift(tr4g_cos(w,p->yaw),pivot,14);
 int angle=-target_angle(w,dz,dx);info.angle=(int16_t)(angle-p->yaw);info.enemy_facing=(int16_t)(angle-enemy->yaw-32768);
 info.distance=abs(dx)>32000||abs(dz)>32000?INT_MAX:dx*dx+dz*dz;
 int dy=p->y-enemy->y,state=enemy->state;
 if(lara&&(state==71||state==72||state==80||state==81||state==84||state==85))dy-=384;
 int ax=abs(dx),az=abs(dz),distance=ax>az?ax+az/2:az+ax/2;
 info.xangle=(int16_t)-target_angle(w,distance,dy);info.ahead=info.angle> -16384&&info.angle<16384;
 info.bite=info.ahead&&enemy->health>0&&abs(p->y-enemy->y)<=512;return info;
}
void tr4g_nav_reset(const Tr4GWorld *w,Tr4GNav *n){
 n->head=n->tail=n->target=n->required=2047;n->search=0;
 if(n->nodes)for(uint32_t j=0;j<w->nboxes;j++){n->nodes[j].exit=n->nodes[j].next=2047;n->nodes[j].search=0;}
}
int tr4g_nav_search(const Tr4GWorld *w,Tr4GNav *n,int expansion,int flipped){
 if(!n->nodes||n->type<0||n->type>=5)return 0;
 if(n->required!=2047&&n->required!=n->target){
  if(n->required<0||(uint32_t)n->required>=w->nboxes)return 0;
  n->target=n->required;Tr4GNavNode *node=&n->nodes[n->target];
  if(node->next==2047&&n->tail!=n->target){node->next=n->head;if(n->head==2047)n->tail=n->target;n->head=n->target;}
  n->search=(int16_t)(n->search+1);node->search=n->search;node->exit=2047;
 }
 const int16_t *zones=w->zones+w->nboxes*(n->type+5*(flipped!=0));
 int zone=n->head>=0&&(uint32_t)n->head<w->nboxes?zones[n->head]:0;
 for(int count=0;count<expansion;count++){
  if(n->head==2047){n->tail=2047;return 0;}
  if(n->head<0||(uint32_t)n->head>=w->nboxes)return 0;
  Tr4GNavNode *head=&n->nodes[n->head];const Tr4GBox *b=&w->boxes[n->head];
  for(uint32_t j=b->overlap&0x3fff;j<w->noverlaps;j++){
   unsigned entry=w->overlaps[j],id=entry&2047;
   if(id<w->nboxes){
    const Tr4GBox *other=&w->boxes[id];int height=other->height-b->height;Tr4GNavNode *node=&n->nodes[id];
    if((n->fly||zones[id]==zone)&&((height<=n->step&&height>=n->drop)||((entry&0x2000)&&(n->flags&2)))&&(!(entry&0x800)||(n->flags&1))){
     unsigned search=(uint16_t)head->search,old=(uint16_t)node->search;
     if((search&0x7fff)>=(old&0x7fff)){
      int add=0;
      if(search&0x8000){if((search^old)&0x7fff){node->search=(int16_t)search;add=1;}}
      else if(((search^old)&0x7fff)||(old&0x8000)){
       node->search=(int16_t)(search|((other->overlap&n->block)?0x8000:0));
       if(!(other->overlap&n->block))node->exit=n->head;add=1;
      }
      if(add&&node->next==2047&&(int)id!=n->tail&&n->tail>=0&&(uint32_t)n->tail<w->nboxes){n->nodes[n->tail].next=(int16_t)id;n->tail=(int16_t)id;}
     }
    }
   }
   if(entry&0x8000)break;
  }
  n->head=head->next;head->next=2047;
 }return 1;
}
int tr4g_nav_target(const Tr4GWorld *w,Tr4GItem *item,int box,int flipped){
 Tr4GNav *n=&item->guide.nav;Tr4GPlayer *p=&item->pose;int32_t *out=item->guide.target;
 tr4g_nav_search(w,n,5,flipped);out[0]=p->x;out[1]=p->y;out[2]=p->z;
 if(box<0||(uint32_t)box>=w->nboxes||!n->nodes)return 0;
 const Tr4GBox *b=&w->boxes[box];int zmin=b->zmin*1024,zmax=b->zmax*1024-1,xmin=b->xmin*1024,xmax=b->xmax*1024-1;
 int direction=15;
 for(uint32_t count=0;count<w->nboxes;count++){
  b=&w->boxes[box];int height=b->height-(n->fly?1024:0);if(out[1]>height)out[1]=height;
  int loz=b->zmin*1024,hiz=b->zmax*1024-1,lox=b->xmin*1024,hix=b->xmax*1024-1;
  if(p->z>=loz&&p->z<=hiz&&p->x>=lox&&p->x<=hix){zmin=loz;zmax=hiz;xmin=lox;xmax=hix;}
  else {
   if(p->z<loz&&direction!=2){
    if((direction&1)&&p->x>=lox&&p->x<=hix){
     if(out[2]<loz+512)out[2]=loz+512;if(direction&16)return 2;
     if(lox>xmin)xmin=lox;if(hix<xmax)xmax=hix;direction=1;
    }else if(direction!=1){out[2]=zmax-512;if(direction!=15)return 2;direction=31;}
   }else if(p->z>hiz&&direction!=1){
    if((direction&2)&&p->x>=lox&&p->x<=hix){
     if(out[2]>hiz-512)out[2]=hiz-512;if(direction&16)return 2;
     if(lox>xmin)xmin=lox;if(hix<xmax)xmax=hix;direction=2;
    }else if(direction!=2){out[2]=zmin+512;if(direction!=15)return 2;direction=31;}
   }
   if(p->x<lox&&direction!=8){
    if((direction&4)&&p->z>=loz&&p->z<=hiz){
     if(out[0]<lox+512)out[0]=lox+512;if(direction&16)return 2;
     if(loz>zmin)zmin=loz;if(hiz<zmax)zmax=hiz;direction=4;
    }else if(direction!=4){out[0]=xmax-512;if(direction!=15)return 2;direction=31;}
   }else if(p->x>hix&&direction!=4){
    if((direction&8)&&p->z>=loz&&p->z<=hiz){
     if(out[0]>hix-512)out[0]=hix-512;if(direction&16)return 2;
     if(loz>zmin)zmin=loz;if(hiz<zmax)zmax=hiz;direction=8;
    }else if(direction!=8){out[0]=xmin+512;if(direction!=15)return 2;direction=31;}
   }
  }
  if(box==n->target){
   if(direction&3)out[2]=n->position[2];else if(!(direction&16))out[2]=clamp(out[2],loz+512,hiz-512);
   if(direction&12)out[0]=n->position[0];else if(!(direction&16))out[0]=clamp(out[0],lox+512,hix-512);
   out[1]=n->position[1];return 1;
  }
  int next=n->nodes[box].exit;
  if(next<0||(uint32_t)next>=w->nboxes||(w->boxes[next].overlap&n->block)){
   if(!(direction&16)){out[2]=clamp(out[2],loz+512,hiz-512);out[0]=clamp(out[0],lox+512,hix-512);}
   out[1]=b->height-(n->fly?320:0);return 0;
  }
  box=next;
 }return 0;
}
static void guide_zone_list(const Tr4GWorld *w,Tr4GItem *item,int box){
 Tr4GNav *n=&item->guide.nav;n->count=0;int zone=guide_zone(w,box,n->type,0),alt=guide_zone(w,box,n->type,1);
 for(uint32_t j=0;j<w->nboxes;j++)if(n->fly||guide_zone(w,(int)j,n->type,0)==zone||guide_zone(w,(int)j,n->type,1)==alt)n->nodes[n->count++].box=(int16_t)j;
}
static int guide_valid_box(const Tr4GWorld *w,const Tr4GItem *item,int zone,int box,int flipped){
 const Tr4GNav *n=&item->guide.nav;const Tr4GPlayer *p=&item->pose;if(box<0||(uint32_t)box>=w->nboxes)return 0;
 const Tr4GBox *b=&w->boxes[box];if((!n->fly&&guide_zone(w,box,n->type,flipped)!=zone)||(b->overlap&n->block))return 0;
 return !(p->z>b->zmin*1024&&p->z<b->zmax*1024&&p->x>b->xmin*1024&&p->x<b->xmax*1024);
}
static void guide_target_box(Tr4GWorld *w,Tr4GNav *n,int box){
 box&=2047;if((uint32_t)box>=w->nboxes)return;const Tr4GBox *b=&w->boxes[box];
 n->position[2]=b->zmin*1024+512+guide_random(w)*((b->zmax-b->zmin-1)>>5);
 n->position[0]=b->xmin*1024+512+guide_random(w)*((b->xmax-b->xmin-1)>>5);
 n->required=(int16_t)box;n->position[1]=b->height-(n->fly?384:0);
}
static int guide_stalk_box(const Tr4GWorld *w,const Tr4GPlayer *p,const Tr4GPlayer *enemy,int box){
 if(box<0||(uint32_t)box>=w->nboxes)return 0;const Tr4GBox *b=&w->boxes[box];
 int dz=(b->zmin+b->zmax)*512-enemy->z,dx=(b->xmin+b->xmax)*512-enemy->x;
 if(abs(dx)>(b->xmax-b->xmin+3)*1024||abs(dz)>(b->zmax-b->zmin+3)*1024)return 0;
 int facing=(enemy->yaw>>14)+2,side=dz>0?(dx>0?2:1):(dx>0?3:0);
 if(facing==side)return 0;int current=p->z>enemy->z?(p->x>enemy->x?2:1):(p->x>enemy->x?3:0);
 return facing!=current||abs(facing-side)!=2;
}
static int guide_escape_box(const Tr4GWorld *w,const Tr4GPlayer *p,const Tr4GPlayer *enemy,int box){
 if(box<0||(uint32_t)box>=w->nboxes)return 0;const Tr4GBox *b=&w->boxes[box];
 int dz=(b->zmin+b->zmax)*512-enemy->z,dx=(b->xmin+b->xmax)*512-enemy->x;
 if(dx> -5120&&dx<5120&&dz> -5120&&dz<5120)return 0;
 return ((p->z>enemy->z)==(dz>0))||((p->x>enemy->x)==(dx>0));
}
static void creature_mood(Tr4GWorld *w,Tr4GItem *item,const Tr4GPlayer *enemy,Tr4GAiInfo info,int flipped,int force_escape,int dead_lara){
 Tr4GGuide *g=&item->guide;Tr4GNav *n=&g->nav;Tr4GPlayer *p=&item->pose;
 /* 440500/440820 still update mood, RNG and target while a demonstration
    animation briefly carries the actor outside its recorded room. Guard only
    array reads; returning here freezes the guide after the shimmy speech. */
 int valid_box=info.box>=0&&(uint32_t)info.box<w->nboxes;
 if(valid_box&&(uint16_t)n->nodes[info.box].search==((uint16_t)n->search|0x8000))n->required=2047;
 if(g->mood!=1&&n->required!=2047&&!guide_valid_box(w,item,info.zone,n->target,flipped)){if(info.zone==info.enemy_zone)g->mood=0;n->required=2047;}
 int old=g->mood;
 if(dead_lara)g->mood=0;
 else if(item->object==90){
  if(old==1){
   if(item->hit&&(guide_random(w)<2048||info.zone!=info.enemy_zone))g->mood=3;
   else if(info.zone!=info.enemy_zone&&info.distance>6144)g->mood=0;
  }else if(old==2){if(info.zone==info.enemy_zone&&guide_random(w)<256)g->mood=3;}
  else if((g->flags&1)&&info.zone!=info.enemy_zone)g->mood=info.distance<=3072?0:3;
  else if(info.zone==info.enemy_zone)g->mood=(info.distance<0x900000||(old==3&&n->required==2047))?1:3;
 }
 else if(g->mood==1){if(info.zone!=info.enemy_zone)g->mood=0;}
 else if(g->mood==0||g->mood==2||g->mood==3){if(info.zone==info.enemy_zone)g->mood=1;else if(g->mood!=2&&item->hit)g->mood=2;}
 if(old!=g->mood){if(old==1)guide_target_box(w,n,n->target);n->required=2047;}
 if(force_escape)g->mood=2;
 if(g->mood==1){n->position[0]=enemy->x;n->position[1]=enemy->y;n->position[2]=enemy->z;n->required=info.enemy_box;if(n->fly&&!enemy->water_status)n->position[1]+=frame_bound(w,enemy,2);}
 else if(n->count>0){
  int candidate=n->nodes[(guide_random(w)*n->count)>>15].box;
  if(guide_valid_box(w,item,info.zone,candidate,flipped)){
   if(g->mood==0){if(guide_stalk_box(w,p,enemy,candidate)&&enemy->health>0){guide_target_box(w,n,candidate);g->mood=0;}else if(n->required==2047)guide_target_box(w,n,candidate);}
   else if(g->mood==3){if(guide_stalk_box(w,p,enemy,candidate))guide_target_box(w,n,candidate);else if(n->required==2047){guide_target_box(w,n,candidate);if(info.zone!=info.enemy_zone)g->mood=0;}}
   else if(g->mood==2&&n->required==2047){
    if(guide_escape_box(w,p,enemy,candidate))guide_target_box(w,n,candidate);
    else if(item->object==90&&info.zone==info.enemy_zone&&guide_stalk_box(w,p,enemy,candidate)){
     guide_target_box(w,n,candidate);g->mood=3;
    }
   }
  }
 }
 if(n->target==2047)guide_target_box(w,n,info.box);
 tr4g_nav_target(w,item,info.box,flipped);g->flags&=~0xc0;
 int next=valid_box?n->nodes[info.box].exit:2047;if(next!=2047){
  for(uint32_t j=w->boxes[info.box].overlap&0x3fff;j<w->noverlaps;j++){
   unsigned entry=w->overlaps[j];if((int)(entry&2047)==next){if(entry&0x800)g->flags|=0x40;if(entry&0x2000)g->flags|=0x80;break;}if((entry&2047)==2047||(entry&0x8000))break;
  }
 }
}
static void guide_mood(Tr4GWorld *w,Tr4GItem *item,const Tr4GPlayer *enemy,Tr4GAiInfo info,int flipped){creature_mood(w,item,enemy,info,flipped,0,0);}
