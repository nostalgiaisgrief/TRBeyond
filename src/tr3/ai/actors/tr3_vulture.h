/* BirdControl 41160c..4116dc, owned PC executable. */
typedef struct {int state,goal,required,flags,mood,ahead,distance,touch,y,floor,damage;} Tr3Vulture;
static void tr3_vulture_decide(Tr3Vulture *v){
 v->damage=0;
 switch(v->state){
 case 2:case 7:v->y=v->floor;if(v->mood)v->goal=1;break;
 case 1:v->flags=0;if(v->required)v->goal=v->required;v->goal=!v->mood?2:v->ahead && v->distance<262144?6:3;break;
 case 3:if(!v->mood){v->required=2;v->goal=1;}else if(v->ahead && v->distance<262144)v->goal=6;break;
 case 6:if(!v->flags && v->touch){v->damage=20;v->flags=1;}break;
 }
}
