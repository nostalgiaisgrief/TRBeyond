/* AddInventory 437a05, 437d1e..437ead. Shotgun ammunition is stored in
   pellet units (six per shell); a pickup supplies twelve units. */
typedef struct {int owned[7],ammo[7],boxes[7];} Tr3Arsenal;
static int tr3_ammo_pickup(Tr3Arsenal *a,int object){
 static const int amount[7]={12,10,40,3,60,1,2};
 if(object==161){
  if(a->owned[0])return 0;
  a->ammo[0]+=12*(a->boxes[0]+1);a->boxes[0]=0;a->owned[0]=1;return 1;
 }
 int n=object-169;if((unsigned)n>=7)return 0;
 if(n==3){a->ammo[n]+=3;if(!a->owned[n])a->boxes[n]=1;}
 else if(a->owned[n])a->ammo[n]+=amount[n];else a->boxes[n]++;
 return 1;
}
