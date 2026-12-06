/* FlipMap 422f40. Items retain their room numbers when room geometry swaps. */
static void world_flip(Tr3Home *h){
 Tr3Level *l=h->level;HomeWorld *w=l->home_world;
 for(unsigned r=0;r<l->room_count;r++){
  int alternate=l->rooms[r].alternate;if((unsigned)alternate>=l->room_count)continue;
  for(unsigned i=0;i<w->count;i++){
   Tr3HomeItem *p=w->items+i;if(p->room!=(int)r)continue;
   if(p->object>=97 && p->object<=100)world_block_floor_set(h,p,0);
   else if((p->object==42 || p->object==49 || p->object==40 || p->object==44 || p->object==45 || p->object==46 || p->object==50 || p->object==53 || (p->object==22 || p->object==41) || p->object==23 || p->object==27 || (p->object==51 || p->object==63) || (p->object==56 || p->object==39) || p->object==20 || p->object==21 || p->object==32 || p->object==35 || p->object==34 || p->object==288 || p->object==37 || p->object==287 || p->object==29 || p->object==70 || p->object==69 || p->object==28 || p->object==71) && (p->flags&0x100) && p->health<=0){p->status=3;p->flags|=0x8000;world_deactivate(w,p);}
  }
  Tr3Room original=l->rooms[r];l->rooms[r]=l->rooms[alternate];l->rooms[alternate]=original;
  l->rooms[r].alternate=(int16_t)alternate;l->rooms[alternate].alternate=-1;
  for(unsigned i=0;i<w->count;i++){Tr3HomeItem *p=w->items+i;if(p->room==(int)r && p->object>=97 && p->object<=100)world_block_floor_set(h,p,1);}
 }
 w->flipped=!w->flipped;
}
