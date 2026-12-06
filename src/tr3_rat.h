/* RatControl 461802..461911, owned PC executable. */
typedef struct {int state,goal,required,max_turn,mood,ahead,distance,touch,damage;unsigned random;} Tr3Rat;
static void tr3_rat_decide(Tr3Rat *r){
 r->damage=0;
 switch(r->state){
 case 1:r->max_turn=1092;if(r->mood && r->mood!=3){if(r->ahead && r->distance<116281)r->goal=2;}
  else{int v=tr3_nav_random(&r->random);if(v<1280){r->required=3;r->goal=2;}else if(v<2560)r->goal=2;}break;
 case 2:r->max_turn=0;if(r->required)r->goal=r->required;break;
 case 3:if(tr3_nav_random(&r->random)<1280)r->goal=2;break;
 case 4:if(r->mood && r->mood!=3)r->required=r->distance<116281?5:1;
  else{int v=tr3_nav_random(&r->random);if(v<1280)r->required=3;else if(v>2560)r->required=1;}
  if(r->required)r->goal=2;break;
 case 5:if(!r->required && (r->touch&127)){r->damage=20;r->required=2;}break;
 }
}
