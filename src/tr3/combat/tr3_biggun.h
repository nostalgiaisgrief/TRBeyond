#ifndef TR3_BIGGUN_H
#define TR3_BIGGUN_H
/* Owned BigGunControl 411124..4112ae. Turn is in 45-angle-unit steps;
   elevation is a pose frame, not an Euler angle. */
typedef struct {int elevation,turn,velocity,flags,cooldown,health;unsigned keys;int fire,sound,dismount;} Tr3BigGun;
static void tr3_biggun_input(Tr3BigGun *g,int phase){
 g->fire=g->sound=g->dismount=0;
 if(g->flags&1){
  if(g->health<=0 || (g->keys&4096))g->flags=2;
  else if((g->keys&64) && !g->cooldown){g->fire=1;g->cooldown=26;}
  else{
   if(g->keys&4){if(g->velocity>0)g->velocity>>=1;g->velocity-=8;if(g->velocity< -64)g->velocity=-64;g->sound=!(phase&7) && abs(g->turn)<544;}
   else if(g->keys&8){if(g->velocity<0)g->velocity>>=1;g->velocity+=8;if(g->velocity>64)g->velocity=64;g->sound=!(phase&7) && abs(g->turn)<544;}
   else{g->velocity-=g->velocity>>2;if(abs(g->velocity)<8)g->velocity=0;}
   g->turn=(int16_t)(g->turn+(g->velocity>>2));
   if(g->turn< -544){g->turn=-544;g->velocity=0;}else if(g->turn>544){g->turn=544;g->velocity=0;}
   if((g->keys&1) && g->elevation<59)g->elevation++;
   else if((g->keys&2) && g->elevation)g->elevation--;
  }
 }
 if(g->flags&2){if(g->elevation<30)g->elevation++;else if(g->elevation>30)g->elevation--;else g->dismount=1;}
}
#endif
