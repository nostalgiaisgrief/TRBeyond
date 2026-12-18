#include "tr3_security_laser.h"
/* LaserControl 44f830 updates blockable navigation boxes along the beam. */
static void world_security_laser_control(Tr3Home *h,Tr3HomeItem *p){
 Tr3Level *l=h->level;int room=p->room,x=p->x,z=p->z;creature_sector(h,&room,x,p->y,z);const uint8_t *s=world_sector(l,room,x,z);unsigned box=s?(tr3_u16(s+2)>>4)&2047:2047;
 if(box>=l->boxes.count || !(tr3_u16(l->boxes.data+8*box+6)&0x8000))return;
 int active=world_active(p);if(active==((tr3_u16(l->boxes.data+8*box+6)&0x4000)!=0))return;
 int dx=p->yaw==16384?-1024:p->yaw==-16384?1024:0,dz=p->yaw==0?-1024:p->yaw==-32768?1024:0;
 for(unsigned i=0;i<l->boxes.count+1;i++){
  if(box>=l->boxes.count || !(tr3_u16(l->boxes.data+8*box+6)&0x8000))break;
  uint8_t *flags=(uint8_t *)l->boxes.data+8*box+6;unsigned value=tr3_u16(flags);value=active?value|0x4000:value&~0x4000u;flags[0]=(uint8_t)value;flags[1]=(uint8_t)(value>>8);
  x+=dx;z+=dz;creature_sector(h,&room,x,p->y,z);s=world_sector(l,room,x,z);box=s?(tr3_u16(s+2)>>4)&2047:2047;
 }
}
/* DrawLaser 44f980: called only for a visible room item, including side effects. */
int tr3_home_security_laser(Tr3Home *h,unsigned index,Tr3LaserVertex out[231]){
 HomeWorld *w=h->level->home_world;if(!w || index>=w->count)return 0;Tr3HomeItem *p=w->items+index;
 if(p->object<66 || p->object>68 || !world_active(p) || p->health<=0)return 0;
 int dx=p->yaw==16384?511:p->yaw==-16384?-511:0,dz=p->yaw==0?511:p->yaw==-32768?-511:0,n=0;
 Tr3HomeItem lara=creature_lara_item(h);const uint8_t *frame=world_item_frame(h->level,&lara);int bounds[6];for(int i=0;i<6;i++)bounds[i]=tr3_i16(frame+2*i);int position[]={h->x,h->y,h->z};
 /* GetBoundsAccurate interpolates the frame bounds, not the actor's world pose. */
 const uint8_t *anim=h->level->animations.data+32*h->animation;int rate=anim[4]?anim[4]:1,fraction=(h->frame-tr3_i16(anim+16))%rate;
 if(fraction){int remaining=tr3_i16(anim+18)-(h->frame-fraction);if(remaining<rate)rate=remaining;if(rate>0)for(int i=0;i<6;i++)bounds[i]+=(tr3_i16(frame+anim[5]*2+2*i)-bounds[i])*fraction/rate;}
 for(int beam=0;beam<p->health && beam<7;beam++){
  int from[]={p->x+dx,p->y-256*beam,p->z+dz,p->room},to[]={p->x-32*dx,p->y-256*beam,p->z-32*dz,p->room};gun_clip(h,from,to);
  if(tr3_laser_hit(from,to,position,h->yaw,bounds)){
   if(p->object!=66){h->health=p->object==68?0:(int16_t)(h->health-10);int angle=tr3_nav_random(&w->draw_random)*2;tr3_nav_random(&w->draw_random);/* 42e460 scatters X/Z using draw RNG; 42e330 ignores speed. */
    int point[3];point[2]=h->z+256-((tr3_nav_random(&w->draw_random)*512)>>15);point[1]=from[1];point[0]=h->x+256-((tr3_nav_random(&w->draw_random)*512)>>15);
    if(h->level->rooms[h->room].flags&1){Tr3Home at=*h;at.x=point[0];at.y=point[1];at.z=point[2];if(h->water_sink)h->water_sink(h->sound_user,&at,2,&w->draw_random);}
    else{Tr3Spark sparks[13];int count=(tr3_nav_random(&w->draw_random)&7)+6;winston_blood_count(sparks,&w->draw_random,point,angle,count,0);for(int i=0;i<count;i++)gun_spark(h,sparks+i);}}
   if(dx)to[0]=h->x;else to[2]=h->z;
   for(unsigned i=0;i<w->count;i++){Tr3HomeItem *q=w->items+i;if((q->object==318 || q->object==64) && world_active(q))q->item_flags[3]|=0x4000;}
  }
  tr3_laser_colours(w->laser_colours,&w->draw_random);int x=to[0]-from[0],z=to[2]-from[2],steps=(int)sqrt((double)x*x+(double)z*z)>>9;steps=bounded(steps,8,32);
  int delta[3];for(int j=0;j<3;j++)delta[j]=(to[j]-from[j])/steps;
  for(int i=0;i<=steps;i++){Tr3LaserVertex *v=out+n++;for(int j=0;j<3;j++)v->position[j]=from[j]+i*delta[j];int c=i && i<steps?w->laser_colours[i]:0;v->colour[0]=(uint8_t)(p->object==66?0:c);v->colour[1]=(uint8_t)(p->object==68?c>>2:c);v->colour[2]=0;v->start=i==0;}
 }
 return n;
}
