/* Root tomb4.exe 44b0fe..44b1dc and RefreshCamera 44aa20.
   Script state is separate from geometric camera movement. */
void tr4g_camera_trigger(Tr4GCameraScript *c,Tr4GSink *cameras,unsigned count,int id,unsigned setup,int trigger_type,int trigger_timer,int switch_off,int heavy,int key_gate){
 if(key_gate==1||id<0||(unsigned)id>=count)return;
 Tr4GSink *fixed=&cameras[id];if(fixed->flags&0x100)return;
 c->number=id;
 if((c->type==2||c->type==3)&&!(fixed->flags&1))return;
 if(trigger_type==7||(trigger_type==2&&(trigger_timer&255)&&switch_off))return;
 if(id==c->last&&trigger_type!=2)return;
 c->timer=(int16_t)((setup&255)*30);
 if(setup&0x100)fixed->flags|=0x100;
 c->speed=((setup>>6)&0xf8)+1;c->type=heavy?5:1;
}
void tr4g_camera_refresh(Tr4GCameraScript *c,const Tr4GSink *cameras,unsigned count,const uint16_t *actions,unsigned words,const uint8_t *looked,unsigned items){
 int type=c->type,target_valid=2;
 for(unsigned at=0;at<words;){unsigned action=actions[at++],kind=(action>>10)&15,id=action&1023;
  if(kind==1){
   if(at>=words)break;at++;
   if(id==(unsigned)c->last&&id<count){
    c->number=(int)id;
    if(c->timer<0||((type==2||type==3)&&!(cameras[id].flags&1)))c->timer=-1;
    else {type=c->type=1;target_valid=1;}
    if(c->timer<0)target_valid=0;
   }else target_valid=0;
  }else if(kind==6&&id<items){
   if(!((type==2||type==3)&&c->number!=-1&&(unsigned)c->number<count&&!(cameras[c->number].flags&1)))c->item=(int)id;
  }
  if(action&0x8000)break;
 }
 if(c->item>=0&&(unsigned)c->item<items&&(!target_valid||(target_valid==2&&looked&&looked[c->item]&&c->item!=c->last_item)))c->item=-1;
 if(c->number==-1&&c->timer>0)c->timer=-1;
}
/* FixedCamera 4447f0 and the fixed-target branch of CalculateCamera.
   Manual look, automatic look-at targets and flybys remain separate work. */
void tr4g_camera_scene_tick(Tr4GWorld *w,const Tr4GPlayer *p,Tr4GCamera *camera,int reset){
 Tr4GCameraScript *c=&w->camera_script;
 Tr4GFlyby *fly=&w->fly;
 if((fly->active&&!fly->track_look)||fly->restored){
  camera->position=(Tr4GCameraPoint){fly->eye[0],fly->eye[1],fly->eye[2],fly->eye[3]};
  camera->target=(Tr4GCameraPoint){fly->target[0],fly->target[1],fly->target[2],p->room};camera->initialized=1;
  fly->restored=0;return;
 }
 if((c->type==1||c->type==5)&&c->number>=0&&(unsigned)c->number<w->nsinks){
  const Tr4GPlayer *target=p;int fixed=c->item>=0&&(unsigned)c->item<w->nitems;
  if(fixed)target=&w->items[c->item].pose;
  int low=frame_bound(w,target,2),high=frame_bound(w,target,3);
  Tr4GCameraPoint aim={target->x,target->y+(fixed?(low+high)/2:high+((3*(low-high))>>2)),target->z,target->room};
  if(c->previous_fixed!=fixed)c->speed=1;
  if(!reset&&camera->initialized&&c->previous_fixed==fixed&&c->speed!=1){aim.x=camera->target.x+((aim.x-camera->target.x)>>2);aim.y=camera->target.y+((aim.y-camera->target.y)>>2);aim.z=camera->target.z+((aim.z-camera->target.z)>>2);}
  Tr4GQuery q=tr4g_query(w,aim.room,aim.x,aim.y,aim.z);aim.room=q.room;
  const Tr4GSink *s=&w->sinks[c->number];Tr4GCameraPoint ideal={s->x,s->y,s->z,s->strength};
  camera->target=aim;tr4g_camera_move(w,&camera->position,&aim,&ideal,1,&c->blocked);camera->initialized=1;
  if(c->timer){c->timer=(int16_t)(c->timer-1);if(!c->timer)c->timer=-1;}
  c->previous_fixed=fixed;
 }else {tr4g_camera_tick(w,p,camera,reset||c->previous_fixed);c->previous_fixed=0;}
 /* MoveCamera 4431bc..443240. A negative bounce consumes three control
    random samples. The final positive remainder shifts the eye and target. */
 if(c->bounce<0){
  int strength=-c->bounce;
  camera->target.x+=guide_random(w)%strength-strength/2;
  camera->target.y+=guide_random(w)%strength-strength/2;
  camera->target.z+=guide_random(w)%strength-strength/2;
  c->bounce+=5;
 }else if(c->bounce>0){camera->position.y+=c->bounce;camera->target.y+=c->bounce;c->bounce=0;}
 c->last=c->number;
 fly->eye[0]=camera->position.x;fly->eye[1]=camera->position.y;fly->eye[2]=camera->position.z;fly->eye[3]=camera->position.room;
 fly->target[0]=camera->target.x;fly->target[1]=camera->target.y;fly->target[2]=camera->target.z;
 if(c->type!=5||c->timer==-1){c->type=0;c->speed=10;c->number=-1;c->last_item=c->item;c->item=-1;}
}
