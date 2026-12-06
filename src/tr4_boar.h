/* Angkor object 73: root 41bf00/41bf60, setup 45d503.
   No original instructions execute in the native runtime. */
static int boar_scan(Tr4GWorld *w,Tr4GItem *item){
 int random=guide_random(w);Tr4GGuide *g=&item->guide;
 if(random<256)g->flags|=6;else if(random<384)g->flags=(g->flags&~4)|2;else if(random<512)g->flags=(g->flags&~2)|4;
 return (g->flags&2)?((g->flags&4)?0:-16384):((g->flags&4)?16384:0);
}
void tr4g_ground_creature_start(Tr4GWorld *w,Tr4GItem *item){
 Tr4GGuide *g=&item->guide;Tr4GNav *n=&g->nav;Tr4GPlayer *p=&item->pose;
 if(!n->nodes){n->nodes=calloc(w->nboxes,sizeof *n->nodes);if(!n->nodes)return;n->type=item->object==45?0:1;n->flags=item->object==45?1:0;n->step=256;n->drop=-512;n->block=0x4000;
  if(item->object==90){n->type=4;n->step=20480;n->drop=-20480;n->fly=16;}
  if(item->object==41||item->object==43){n->type=3;n->flags=3;n->step=1024;n->drop=-1024;}
  g->max_turn=182;tr4g_nav_reset(w,n);guide_zone_list(w,item,guide_box(w,p->room,p->x,p->z));}
}
void tr4g_boar_tick(Tr4GWorld *w,Tr4GItem *item,Tr4GPlayer *lara){
 Tr4GGuide *g=&item->guide;Tr4GNav *n=&g->nav;Tr4GPlayer *p=&item->pose;if(!item->active||item->hidden||(item->flags&0x8000))return;
 tr4g_ground_creature_start(w,item);if(!n->nodes)return;
 int base=0;for(uint32_t j=0;j<w->nitems;j++)if(w->seeds[j].object==73){base=w->seeds[j].animation;break;}
 int flipped=w->flip_status;
 int head=0,body=0,turn=0,box=guide_box(w,p->room,p->x,p->z);
 if(p->health<=0){p->health=0;if(p->state!=5)guide_animation(w,p,base,5,5);}
 else {
  Tr4GPlayer *enemy=lara;int32_t dx=lara->x-p->x,dz=lara->z-p->z;int32_t nearest=(int32_t)((uint32_t)dx*dx+(uint32_t)dz*dz);
  for(uint32_t j=0;j<w->nitems;j++){Tr4GItem *other=&w->items[j];if(other==item||other->object==73||!other->guide.nav.nodes)continue;dx=other->pose.x-p->x;dz=other->pose.z-p->z;int32_t distance=(int32_t)((uint32_t)dx*dx+(uint32_t)dz*dz);if(distance<nearest){nearest=distance;enemy=&other->pose;}}
  Tr4GAiInfo info=tr4g_guide_ai(w,item,enemy,enemy==lara,flipped);box=info.box;creature_mood(w,item,enemy,info,flipped,item->flags!=0,enemy==lara&&lara->health<=0);turn=tr4g_creature_turn(w,item,g->max_turn);
  int movedx=abs((int)g->local-(int16_t)p->x),movedz=abs((int)g->sequence-(int16_t)p->z);if(info.ahead)head=info.angle>>1;
  switch(p->state){
   case 1:g->max_turn=0;if((info.ahead&&info.distance)||item->flags)p->goal=2;else if(!(guide_random(w)&127))p->goal=3;else head=boar_scan(w,item)>>1;break;
   case 2:
    if(info.distance<0x400000){g->max_turn=546;body=(int16_t)-info.distance;}else {g->max_turn=1092;item->flags=0;}
    if(!item->flags&&((movedx<50&&movedz<50)||(info.distance<65536&&info.bite))){p->goal=4;if(enemy==lara)lara->health=(int16_t)(lara->health-30);item->flags=1;}break;
   case 3:g->max_turn=0;if((info.ahead&&info.distance)||!(guide_random(w)&127))p->goal=1;break;
   case 4:g->max_turn=0;break;
  }
 }
 tr4g_creature_joint(item,0,body);tr4g_creature_joint(item,1,head);tr4g_creature_joint(item,2,body);tr4g_creature_joint(item,3,head);tr4g_guide_move(w,item,box,turn,flipped);
 if(item->status==2){p->health=-16384;item->active=0;item->flags|=0x8100;free(n->nodes);n->nodes=NULL;} /* 441080 */
}
