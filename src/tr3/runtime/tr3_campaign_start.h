/* Owned tomb3.exe 461a60 (fresh Jungle start) and 44dc00 (inventory install).
   This is intentionally scoped to a new Jungle game, not later-level carry. */
static void tr3_jungle_start_info(unsigned char out[51]){
 memset(out,0,51);out[0]=0xe8;out[1]=3; /* Pistol ammunition sentinel: 1000. */
 out[16]=1;out[17]=1;out[19]=2;out[20]=1;out[22]=1;out[23]=3;
}
/* UseItem 44d722 / 44d78e. A poisoned dead Lara follows the original branch. */
static int tr3_medipack_use(int *health,int *poison,int large){
 if(!((*health>0 && *health<1000) || *poison))return 0;
 *poison=0;*health=(int16_t)(*health+(large?1000:500));if(*health>1000)*health=1000;return 1;
}
