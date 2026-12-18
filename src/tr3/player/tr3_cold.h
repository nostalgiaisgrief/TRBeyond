/* LaraControl 44ce31..44cf48; exposure is signed, exhausted value -1. */
static int tr3_cold_step(int exposure,int water,int *health){
 if(water==0){if(++exposure>600)exposure=600;}
 else if(water==4 || water==2)exposure--;
 else if(water==1)exposure-=2;
 if(exposure<0){exposure=-1;*health=(int16_t)(*health-10);}return exposure;
}
