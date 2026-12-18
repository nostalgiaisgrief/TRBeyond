static int extra_ground_collision(const Tr4GWorld *w,Tr4GPlayer *p,const Tr4GPlayer *old,unsigned input){
 int state=p->state;
 if(state==5||state==16||state==21||state==22||state==23||state==45){
  int side=state==21||state==22,roll=state==23||state==45;
  p->move_angle=(int16_t)(p->yaw+(side?(state==21?16384:-16384):state==45?0:32768));p->gravity=0;p->fall=0;
  Tr4GContact c=tr4g_contact(w,p,old,762,side?128:state==16?384:32512,side?-128:-384,0,roll?1:state==5?4:5);
  if(ceiling_stop(w,p,old,&c))return 1;
  if(roll){if(slide(w,p,&c))return 1;if(c.mid.floor>(state==23?200:384)){set_animation(w,p,state==23?93:34);p->gravity=1;return 1;}shift_player(p,&c);}
  else {if(state==5&&c.mid.floor>200){set_animation(w,p,93);p->gravity=1;return 1;}if(state==5&&slide(w,p,&c))return 1;if(edge_deflect(p,&c))collide_stop(w,p,old,input);if(state!=5&&fallen(w,p,&c,384))return 1;
   if(state==16&&c.mid.floor>128&&c.mid.floor<384)animation_only(w,p,p->frame>=964&&p->frame<=993?62:61);
   if(state!=5&&slide(w,p,&c))return 1;
  }
  if(c.mid.floor!=TR_NO_HEIGHT)p->y+=c.mid.floor;return 1;
 }
 if(state==71||state==72||state==80||state==81||state==84||state==85||state==86||state==105||state==106){
  int crouch=state==71||state==72||state==105||state==106,turn=state==84||state==85;
  p->gravity=0;p->fall=0;if(!turn)p->move_angle=(int16_t)(p->yaw+(state==86?32768:0));
  Tr4GContact c=contact_radius(w,p,old,400,crouch?384:255,crouch?-384:-255,crouch?0:400,crouch?1:5,crouch?100:state==86?250:200);
  if(state==81||state==86){
   if(c.type==1||c.type==16){shift_player(p,&c);p->speed=0;p->state=p->goal=80;if(p->animation!=263)animation_only(w,p,263);return 1;}
   if(c.type==2||c.type==4){shift_player(p,&c);p->yaw=(int16_t)(p->yaw+(c.type==2?364:-364));}
  }
  if(!turn&&fallen(w,p,&c,384)){p->gun_status=0;return 1;}if(slide(w,p,&c))return 1;
  if(!turn){if(crouch||state==80)p->low_clearance=c.mid.ceiling>=-362;shift_player(p,&c);}
  if(c.mid.floor!=TR_NO_HEIGHT&&(crouch||c.mid.floor> -256))p->y+=c.mid.floor;
  if(state==71||state==72){if(!(input&TR_CROUCH)&&!p->low_clearance&&p->animation==222)p->goal=2;else if(input&TR_LEFT)p->goal=105;else if(input&TR_RIGHT)p->goal=106;}
  if(state==80){
   if(!(input&TR_CROUCH)&&!p->low_clearance)p->goal=71;
   else if(p->animation==263||p->animation==264){
    if(input&TR_FORWARD){Tr4GQuery q=ahead_query(w,p,p->yaw,256,762);if(q.floor-p->y> -255&&q.floor-p->y<255&&q.type!=2)p->goal=81;}
    else if(input&TR_BACK){
     Tr4GQuery q=ahead_query(w,p,p->yaw,-300,762);
     if(q.ceiling<=p->y+128&&q.ceiling!=TR_NO_HEIGHT){
      if(q.floor-p->y> -255&&q.floor-p->y<255&&q.type!=2)p->goal=86;
      else if((input&TR_ACTION)&&q.floor-p->y>768){
       Tr4GSample left,right;secondary_sides(w,p,400,200,&left,&right);
       Tr4GPlayer rear=*p;rear.x-=mul_shift(tr4g_sin(w,p->yaw),100,14);rear.z-=mul_shift(tr4g_cos(w,p->yaw),100,14);
       if(abs(left.floor-right.floor)<120&&!traversal_static_blocked(w,&rear)){
        int quad=(uint16_t)(p->yaw+8192)>>14;p->yaw=(int16_t)(quad*16384);p->goal=88;
        p->z=rear.z;
        if(quad&1)p->x=quad==1?(p->x&~1023)+225:(p->x|1023)-225;
        else p->z=quad==0?(p->z&~1023)+225:(p->z|1023)-225;
       }
      }
     }
    }
    else if(input&TR_LEFT)set_animation(w,p,269);else if(input&TR_RIGHT)set_animation(w,p,270);
   }
  }
  if(state==86)p->move_angle=p->yaw;return 1;
 }return 0;
}
