/* Monkey swing: 422de0, 422e50, 422eb0, 423660..423d52. */
static void monkey_drop(const Tr4GWorld *w,Tr4GPlayer *p){set_animation(w,p,28);p->frame+=9;p->y+=256;p->gravity=1;p->speed=2;p->fall=1;p->gun_status=0;}
static int monkey_control(const Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 int s=p->state;if(s!=75&&s!=76&&s!=77&&s!=78&&s!=79&&s!=82&&s!=83)return 0;
 if(s==75){if(p->health<=0)p->goal=2;else if(p->monkey&&!(input&TR_ACTION))monkey_drop(w,p);}
 else if(s==76){p->goal=(input&TR_FORWARD)&&p->health>0?76:75;if(p->health>0)turn_control(p,input,546);}
 else if(s==77||s==78)p->goal=(input&(s==77?TR_STEP_LEFT:TR_STEP_RIGHT))&&p->health>0?(int16_t)s:75;
 else if(s==82||s==83){if(p->health>0)p->yaw=(int16_t)(p->yaw+(s==82?-273:273));if(p->health<=0||!(input&(s==82?TR_LEFT:TR_RIGHT)))p->goal=75;}
 else p->goal=75;return 1;
}
static int monkey_side(const Tr4GWorld *w,Tr4GPlayer *p,const Tr4GPlayer *old,int left){
 p->move_angle=(int16_t)(p->yaw+(left?-16384:16384));Tr4GContact c=tr4g_contact(w,p,old,600,32512,left?-32512:-384,0,0);
 if(abs(c.mid.ceiling-c.front.ceiling)>50)return 0;
 int across=abs(p->yaw)>=8192&&abs(p->yaw)<=24576;
 if(left)return across?(c.type!=2&&c.type!=4):(c.type!=1&&c.type!=2);
 return across?(c.type!=1&&c.type!=2&&c.type!=4):c.type!=1;
}
static int monkey_collision(const Tr4GWorld *w,Tr4GPlayer *p,const Tr4GPlayer *old,unsigned input){
 int s=p->state;if(s!=75&&s!=76&&s!=77&&s!=78&&s!=79&&s!=82&&s!=83)return 0;
 if(!(input&TR_ACTION)||!p->monkey){monkey_drop(w,p);return 1;}
 p->gravity=0;p->fall=0;p->move_angle=p->yaw;Tr4GContact c=tr4g_contact(w,p,old,600,32512,-32512,0,0);
 if(s==75){if((input&TR_FORWARD)&&c.type!=1&&abs(c.mid.ceiling-c.front.ceiling)<50)p->goal=76;
  else if((input&TR_STEP_LEFT)&&monkey_side(w,p,old,1))p->goal=77;
  else if((input&TR_STEP_RIGHT)&&monkey_side(w,p,old,0))p->goal=78;
  else if(input&TR_LEFT)p->goal=82;else if(input&TR_RIGHT)p->goal=83;
 }else if((s==76||s==79)&&(c.type==1||abs(c.mid.ceiling-c.front.ceiling)>50))set_animation(w,p,234);
 else if((s==77||s==78)&&!monkey_side(w,p,old,s==77))set_animation(w,p,234);
 Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);if(q.valid)p->y=q.ceiling+704;
 return 1;
}
