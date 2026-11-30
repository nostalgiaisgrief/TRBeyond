/* FlipMap 422f40. Items retain their room numbers when room geometry swaps. */
static void world_flip(Tr3Home *h){
 Tr3Level *l=h->level;HomeWorld *w=l->home_world;
 for(unsigned r=0;r<l->room_count;r++){
  int alternate=l->rooms[r].alternate;if((unsigned)alternate>=l->room_count)continue;
  for(unsigned i=0;i<w->count;i++){
   Tr3HomeItem *p=w->items+i;if(p->room!=(int)r)continue;
   if(p->object>=97 && p->object<=100)world_block_floor_set(h,p,0);
   else if((p->object==70 || p->object==69 || p->object==28 || p->object==71) && (p->flags&0x100) && p->health<=0){p->status=3;p->flags|=0x8000;world_deactivate(w,p);}
  }
  Tr3Room original=l->rooms[r];l->rooms[r]=l->rooms[alternate];l->rooms[alternate]=original;
  l->rooms[r].alternate=(int16_t)alternate;l->rooms[alternate].alternate=-1;
  for(unsigned i=0;i<w->count;i++){Tr3HomeItem *p=w->items+i;if(p->room==(int)r && p->object>=97 && p->object<=100)world_block_floor_set(h,p,1);}
 }
 w->flipped=!w->flipped;
}
