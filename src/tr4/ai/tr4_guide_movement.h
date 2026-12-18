/* CreatureAnimation / CreatureVault: root 441230 / 4421d0. */
static int creature_radius(int object){return object==47?170:object==73||object==90||object==41||object==43?102:object==102||object==45||object==91?341:128;}
int tr4g_creature_avoidance(const Tr4GWorld *w,const Tr4GItem *item){
 if(!item->room_order)return 0;
 const Tr4GItem *nearest=NULL;uint32_t order=0;const Tr4GPlayer *p=&item->pose;
 for(uint32_t j=0;j<w->nitems;j++){
  const Tr4GItem *other=&w->items[j];const Tr4GPlayer *q=&other->pose;
  if(q->room!=p->room||other->room_order<=item->room_order||other->room_order<=order||other->status!=1||q->health<=0)continue;
  int dx=abs(q->x-p->x),dz=abs(q->z-p->z),distance=dx>dz?dx+dz/2:dz+dx/2;
  int radius=creature_radius(item->object)+creature_radius(other->object);
  if(distance<radius){nearest=other;order=other->room_order;}
 }
 return nearest?(int16_t)(-target_angle(w,nearest->pose.z-p->z,nearest->pose.x-p->x)-p->yaw):0; /* 440e90 */
}
static void creature_room(const Tr4GWorld *w,Tr4GItem *item,int room){
 if(room<0||room==item->pose.room)return;
 if(item->room_order){uint32_t order=0;for(uint32_t j=0;j<w->nitems;j++)if(w->items[j].room_order>order)order=w->items[j].room_order;item->room_order=order+1;}
 item->pose.room=(int16_t)room;
}
static int guide_query_box(const Tr4GWorld *w,Tr4GQuery q){
 if(q.room<0||(uint32_t)q.room>=w->nr||q.sector<0)return 2047;
 return (w->rooms[q.room].sectors[q.sector].box>>4)&2047;
}
static int guide_bad_floor(const Tr4GWorld *w,const Tr4GNav *n,int room,int x,int y,int z,int height,int next_height){
 Tr4GQuery q=tr4g_query(w,room,x,y,z);int box=guide_query_box(w,q);
 if(box<0||(uint32_t)box>=w->nboxes)return 1;if(n->flags&8)return 0;
 const Tr4GBox *b=&w->boxes[box];int diff=height-b->height;
 return (b->overlap&n->block)||diff>n->step||diff<n->drop||(diff< -n->step&&b->height>next_height)||(n->fly&&y>b->height+n->fly);
}
int tr4g_guide_move(const Tr4GWorld *w,Tr4GItem *item,int box,int turn,int flipped){
 Tr4GPlayer *p=&item->pose;Tr4GNav *n=&item->guide.nav;
 /* 441230 animates even when the pre-animation AI box is unavailable. */
 if(!n->nodes)return 0;
 int ox=p->x,oy=p->y,oz=p->z,height=box>=0&&(uint32_t)box<w->nboxes?w->boxes[box].height:TR_NO_HEIGHT;
 tr4g_item_animate(w,item);if(item->status==2)return 0;
 int top=frame_bound(w,p,2),y=p->y+top;
 Tr4GQuery old=tr4g_query(w,p->room,ox,y,oz),q=tr4g_query(w,old.room,p->x,y,p->z);int room=q.room;
 int newbox=guide_query_box(w,q),newheight=newbox>=0&&(uint32_t)newbox<w->nboxes?w->boxes[newbox].height:TR_NO_HEIGHT;
 int next=newbox>=0&&(uint32_t)newbox<w->nboxes?n->nodes[newbox].exit:2047;
 int next_height=next>=0&&(uint32_t)next<w->nboxes?w->boxes[next].height:newheight;
 if(newbox==2047||(!(n->flags&8)&&(guide_zone(w,box,n->type,flipped)!=guide_zone(w,newbox,n->type,flipped)||height-newheight>n->step||height-newheight<n->drop))){
  if((p->x>>10)<(ox>>10))p->x=ox&~1023;else if((p->x>>10)>(ox>>10))p->x=ox|1023;
  if((p->z>>10)<(oz>>10))p->z=oz&~1023;else if((p->z>>10)>(oz>>10))p->z=oz|1023;
  q=tr4g_query(w,room,p->x,y,p->z);room=q.room;newbox=guide_query_box(w,q);
  newheight=newbox>=0&&(uint32_t)newbox<w->nboxes?w->boxes[newbox].height:TR_NO_HEIGHT;
  next=newbox>=0&&(uint32_t)newbox<w->nboxes?n->nodes[newbox].exit:2047;
  next_height=next>=0&&(uint32_t)next<w->nboxes?w->boxes[next].height:newheight;
 }
 const int radius=creature_radius(item->object);int fx=p->x&1023,fz=p->z&1023,sx=0,sz=0;
 #define BAD(dx,dz) guide_bad_floor(w,n,room,p->x+(dx),y,p->z+(dz),newheight,next_height)
 if(fz<radius){
  if(BAD(0,-radius))sz=radius-fz;
  if(fx<radius){
   if(BAD(-radius,0))sx=radius-fx;
   else if(!sz&&BAD(-radius,-radius)){if(p->yaw> -24576&&p->yaw<8192)sz=radius-fz;else sx=radius-fx;}
  }else if(fx>1024-radius){
   if(BAD(radius,0))sx=1024-radius-fx;
   else if(!sz&&BAD(radius,-radius)){if(p->yaw> -8192&&p->yaw<24576)sz=radius-fz;else sx=1024-radius-fx;}
  }
 }else if(fz>1024-radius){
  if(BAD(0,radius))sz=1024-radius-fz;
  if(fx<radius){
   if(BAD(-radius,0))sx=radius-fx;
   else if(!sz&&BAD(-radius,radius)){if(p->yaw> -8192&&p->yaw<24576)sx=radius-fx;else sz=1024-radius-fz;}
  }else if(fx>1024-radius){
   if(BAD(radius,0))sx=1024-radius-fx;
   else if(!sz&&BAD(radius,radius)){if(p->yaw> -24576&&p->yaw<8192)sx=1024-radius-fx;else sz=1024-radius-fz;}
  }
 }else if(fx<radius){if(BAD(-radius,0))sx=radius-fx;}
 else if(fx>1024-radius){if(BAD(radius,0))sx=1024-radius-fx;}
 #undef BAD
 p->x+=sx;p->z+=sz;if(sx||sz){q=tr4g_query(w,room,p->x,y,p->z);room=q.room;p->yaw=(int16_t)(p->yaw+turn);}
 if(p->speed&&p->health>0){int angle=tr4g_creature_avoidance(w,item);if(angle){p->yaw=(int16_t)(p->yaw-clamp(angle,-2048,2048));return 1;}} /* 4418a8 */
 if(n->fly&&p->health>0){
  int dy=clamp(item->guide.target[1]-p->y,-n->fly,n->fly);
  if(p->y+dy>q.floor){
   if(p->y>q.floor){p->x=ox;p->z=oz;dy=-n->fly;}else{p->y=q.floor;dy=0;}
  }else{
   Tr4GQuery below=tr4g_query(w,room,p->x,y+256,p->z);
   if((unsigned)below.room<w->nr&&(w->rooms[below.room].flags&1))dy=-n->fly;
  }
  p->y+=dy;q=tr4g_query(w,room,p->x,y,p->z);item->guide.floor=q.floor;room=q.room;
  int pitch=p->speed?clamp((int16_t)-target_angle(w,p->speed,-dy),-3640,3640):0;
  p->pitch=(int16_t)(p->pitch+clamp(pitch-p->pitch,-182,182));
 }else if(!(n->flags&8)){
  q=tr4g_query(w,room,p->x,y,p->z);room=q.room;
  if(p->y+top<q.ceiling){p->x=ox;p->y=oy;p->z=oz;}
  q=tr4g_query(w,room,p->x,p->y,p->z);room=q.room;item->guide.floor=q.floor;
  if(p->y>q.floor)p->y=q.floor;else if(q.floor-p->y>64)p->y+=64;else if(p->y<q.floor)p->y=q.floor;
 }else {
  q=tr4g_query(w,room,p->x,p->y,p->z);room=q.room;item->guide.floor=q.floor;
  if(n->flags&16){q=tr4g_query(w,room,p->x,y,p->z);p->y=q.ceiling-top;}
  else if(p->y>q.floor){if(p->y<=q.floor+256)p->y=q.floor;else {p->x=ox;p->y=oy;p->z=oz;}}
 }
 q=tr4g_query(w,p->room,p->x,p->y-32,p->z);creature_room(w,item,q.room);return 1;
}
int tr4g_guide_vault(const Tr4GWorld *w,Tr4GItem *item,int box,int turn,int flipped){
 Tr4GPlayer *p=&item->pose;int ox=p->x>>10,oz=p->z>>10,oy=p->y,room=p->room;
 tr4g_guide_move(w,item,box,turn,flipped);int floor=item->guide.floor,result=2;
 if(floor>oy+1152)result=0;else if(floor>oy+896)result=-4;else if(floor>oy+640)result=-3;else if(floor>oy+384)result=-2;
 else if(p->y>oy-384)return 0;else if(p->y>oy-640)result=2;else if(p->y>oy-896)result=3;else if(p->y>oy-1152)result=4;
 int x=p->x>>10,z=p->z>>10;
 if(oz==z){if(ox==x)return 0;if(ox<x){p->yaw=16384;p->x=x*1024-260;}else {p->yaw=-16384;p->x=ox*1024+260;}}
 else if(ox==x){if(oz<z){p->yaw=0;p->z=z*1024-260;}else {p->yaw=-32768;p->z=oz*1024+260;}}
 item->guide.floor=p->y=oy;if(result)creature_room(w,item,room);return result;
}

