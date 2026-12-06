#ifndef TR3_KAYAK_WAKE_H
#define TR3_KAYAK_WAKE_H
typedef struct {int x[2],y,z[2];int16_t vx[2],vz[2];uint8_t life,pad[3];} Tr3KayakWake;
typedef struct {Tr3KayakWake points[32][2];unsigned cursor,shade;} Tr3KayakWakes;
/* Owned 43bac0 and 43bca0: two widening edges, 64-tick lifetime. */
static inline void tr3_kayak_wake_create(Tr3KayakWakes *w,int x,int y,int z,int yaw,int speed,int side,int (*sinfn)(int)){
 Tr3KayakWake *p=&w->points[w->cursor][side];if(p->life)return;
 int direction=side?1:-1,a=yaw+direction*(speed<0?1820:30940),b=yaw+direction*(speed<0?5460:27300);
 p->x[0]=p->x[1]=x;p->z[0]=p->z[1]=z;p->y=y+32;p->life=64;
 p->vx[0]=(4*sinfn(a))>>14;p->vx[1]=(6*sinfn(b))>>14;p->vz[0]=(4*sinfn(a+16384))>>14;p->vz[1]=(6*sinfn(b+16384))>>14;
 if(side)w->cursor=(w->cursor+1)&31;
}
static inline void tr3_kayak_wake_tick(Tr3KayakWakes *w,int moving){
 if(moving){if(w->shade<16)w->shade++;}else if(w->shade)w->shade--;
 for(int side=0;side<2;side++)for(int i=0;i<32;i++){Tr3KayakWake *p=&w->points[i][side];if(p->life){p->life--;for(int j=0;j<2;j++){p->x[j]+=p->vx[j];p->z[j]+=p->vz[j];}}}
}
#endif
