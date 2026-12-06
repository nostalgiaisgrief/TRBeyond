/* InitialiseRaptorEmitter 461010; RaptorEmitterControl 460da0.
   The three shared reusable actors are the AI_MODIFY raptors. Keep their
   cached indices in the first emitter's saved, otherwise-unused item flags. */
static void world_raptor_emitter(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;if(!p->active || p->timer<=0)return;
 Tr3HomeItem *cache=NULL;for(unsigned i=0;i<w->count;i++)if(w->items[i].object==48){cache=w->items+i;break;}if(!cache)return;
 if(!cache->item_flags[1]){
  int found=0;for(unsigned i=0;i<w->count && found<3;i++)if(w->items[i].object==288){HomeCreature *c=monkey_creature(w,(int)i);if(c && c->ai==8)cache->item_flags[++found]=(int)i+1;}
  return;
 }
 int slot=-1;for(int i=1;i<=3;i++){int n=cache->item_flags[i]-1;if(n<0 || (unsigned)n>=w->count)return;HomeCreature *c=monkey_creature(w,n);if(c && !c->enabled){slot=n;break;}}
 if(slot<0)return;
 int dx=h->x-p->x,dz=h->z-p->z;if((int32_t)((uint32_t)dx*dx+(uint32_t)dz*dz)<0x1000000)return;
 if(p->item_flags[0]>0){p->item_flags[0]--;return;}
 p->item_flags[0]=255;p->timer=(int16_t)(p->timer-30);
 Tr3HomeItem *q=w->items+slot;const uint8_t *model=tr3_model(h->level,288);if(!model)return;
 q->x=p->x;q->y=p->y;q->z=p->z;q->pitch=p->pitch;q->yaw=p->yaw;q->roll=p->roll;
 q->animation=tr3_u16(model+16);const uint8_t *a=h->level->animations.data+32*q->animation;q->frame=tr3_i16(a+16);q->state=q->goal=tr3_i16(a+6);q->required=0;
 q->flags&=0x7efc;q->status=1;q->health=90;q->touch=0;q->room=p->room;
 HomeCreature *c=monkey_creature(w,slot);c->enabled=0;world_deactivate(w,q);world_activate(w,q);world_link_room(w,q);creature_enable_jungle(h,c,1);
}
