/* Reconstructed from root tomb4.exe. See analysis/GAMEPLAY.md for evidence and scope.
   Coordinates are original integer units, Y down, 65536 angle units per turn. */
#include "tr4_runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>
_Static_assert(sizeof(Tr4GAnimation)==40,"animation layout");
_Static_assert(sizeof(Tr4GSector)==8,"sector layout");
_Static_assert(sizeof(Tr4GFlyCamera)==40,"flyby record layout");
static int read_bytes(FILE *f,void *v,size_t n){return fread(v,1,n,f)==n;}
static void *array(FILE *f,uint32_t *count,unsigned stride){
 uint32_t n;if(!read_bytes(f,&n,4)||n>32000000||n%stride)return NULL;
 void *p=calloc(n?n:1,1);if(!p)return NULL;
 if(!read_bytes(f,p,n)){free(p);return NULL;}*count=n/stride;return p;
}
void tr4g_free(Tr4GWorld *w){
 free(w->hub);
 free(w->cut);
 free(w->fly_cameras);
 free(w->collision_models);
 for(int j=0;j<4;j++){free(w->crumble_meshes[j].positions);free(w->crumble_meshes[j].surface);}
 if(w->items)for(uint32_t j=0;j<w->nitems;j++)free(w->items[j].guide.nav.nodes);
 free(w->boxes);free(w->overlaps);free(w->zones);
 free(w->ai_rooms);
 free(w->animations);free(w->states);free(w->dispatches);free(w->commands);free(w->frames);free(w->trig);
 if(w->rooms)for(uint32_t i=0;i<w->nr;i++){free(w->rooms[i].sectors);free(w->rooms[i].neighbors);free(w->rooms[i].original_floors);}
 free(w->rooms);free(w->floor);free(w->floor_initial);free(w->statics);free(w->seeds);free(w->items);free(w->sinks);free(w->sinks_initial);free(w->ai_markers);memset(w,0,sizeof *w);
}
static int load_collision_models(FILE *f,Tr4GWorld *w){
 uint32_t solids;if(!read_bytes(f,&solids,4)||solids>465)return 0;
 for(uint32_t j=0;j<solids;j++){
  uint32_t id,count;if(!read_bytes(f,&id,4)||!read_bytes(f,&count,4)||id>=465||!count||count>32||w->collision_models[id].count)return 0;
  Tr4GCollisionModel *m=&w->collision_models[id];m->count=(int)count;
  if(!read_bytes(f,m->bones,(count-1)*16)||!read_bytes(f,m->spheres,count*8))return 0;
 }
 return 1;
}
int tr4g_load(Tr4GWorld *w,const char *path){
 memset(w,0,sizeof *w);FILE *f=fopen(path,"rb");if(!f)return 0;char magic[4];
 if(!read_bytes(f,magic,4)||memcmp(magic,"RT58",4))goto bad;
 w->animations=array(f,&w->na,40);w->states=array(f,&w->ns,6);w->dispatches=array(f,&w->nd,8);
 w->commands=array(f,&w->nc,2);w->frames=array(f,&w->nf,2);w->trig=malloc(16384);
 if(!w->animations||!w->states||!w->dispatches||!w->commands||!w->frames||!w->trig)goto bad;
 if(!read_bytes(f,w->trig,16384)||!read_bytes(f,w->angle_base,32)||!read_bytes(f,w->atan_table,4098)||!read_bytes(f,w->bones,224)||!read_bytes(f,w->lara_spheres,120)||!read_bytes(f,w->dart_sphere,8)||!read_bytes(f,&w->dart_animation,4)||!read_bytes(f,w->start,20))goto bad;
 if(!read_bytes(f,&w->nr,4)||w->nr>1024)goto bad;
 w->rooms=calloc(w->nr,sizeof *w->rooms);if(!w->rooms)goto bad;
 for(uint32_t i=0;i<w->nr;i++){
  Tr4GRoom *r=&w->rooms[i];if(!read_bytes(f,r,24)||r->nx<3||r->nz<3||r->nx>256||r->nz>256)goto bad;
  size_t n=(size_t)r->nx*r->nz*8;r->sectors=malloc(n);if(!r->sectors||!read_bytes(f,r->sectors,n))goto bad;
  r->original_floors=malloc(n/8);if(!r->original_floors)goto bad;
  for(size_t j=0;j<n/8;j++)r->original_floors[j]=r->sectors[j].floor;
  if(!read_bytes(f,&r->alternate,8)||r->alternate< -1||r->alternate>=(int)w->nr||r->group<0||r->group>=32)goto bad;r->variant=(int32_t)i;
  if(r->alternate>=0)w->alternate_room[r->alternate]=1;
  if(!read_bytes(f,&r->flags,4))goto bad;
  r->neighbors=array(f,&r->nneighbors,4);if(!r->neighbors||r->nneighbors>w->nr)goto bad;
  for(uint32_t j=0;j<r->nneighbors;j++)if(r->neighbors[j]<0||(uint32_t)r->neighbors[j]>=w->nr)goto bad;
 }
 w->floor=array(f,&w->nfloor,2);if(!w->floor)goto bad;
 w->floor_initial=malloc((w->nfloor?w->nfloor:1)*2);if(!w->floor_initial)goto bad;memcpy(w->floor_initial,w->floor,w->nfloor*2);
 if(!read_bytes(f,&w->nstatic,4)||w->nstatic>100000)goto bad;
 w->statics=calloc(w->nstatic?w->nstatic:1,sizeof *w->statics);
 if(!w->statics||!read_bytes(f,w->statics,w->nstatic*sizeof *w->statics))goto bad;
 if(!read_bytes(f,&w->nitems,4)||w->nitems>1024)goto bad;
 w->seeds=calloc(w->nitems?w->nitems:1,sizeof *w->seeds);w->items=calloc(w->nitems?w->nitems:1,sizeof *w->items);
 if(!w->seeds||!w->items||!read_bytes(f,w->seeds,w->nitems*sizeof *w->seeds))goto bad;
 w->sinks=array(f,&w->nsinks,16);if(!w->sinks)goto bad;
 w->sinks_initial=malloc((w->nsinks?w->nsinks:1)*sizeof *w->sinks);if(!w->sinks_initial)goto bad;memcpy(w->sinks_initial,w->sinks,w->nsinks*sizeof *w->sinks);
 w->camera_script=(Tr4GCameraScript){.number=-1,.last=-1,.speed=10,.item=-1,.last_item=-1};
 w->ai_markers=array(f,&w->nai_markers,24);if(!w->ai_markers||!read_bytes(f,w->guide_tracks,sizeof w->guide_tracks))goto bad;
 w->boxes=array(f,&w->nboxes,8);w->overlaps=array(f,&w->noverlaps,2);w->zones=array(f,&w->nzones,2);
 if(!w->boxes||!w->overlaps||!w->zones||w->nboxes>2047||w->nzones!=w->nboxes*10)goto bad;
 if(!read_bytes(f,&w->ambient_track,4)||w->ambient_track<0||w->ambient_track>=112)goto bad;
 if(!read_bytes(f,w->guide_camera_index,61)||!read_bytes(f,w->guide_camera_presets,sizeof w->guide_camera_presets)||!read_bytes(f,&w->crumble_mesh_base,4)||!read_bytes(f,w->crumble_bones,64))goto bad;
 for(int j=0;j<4;j++){Tr4GCrumbleMesh *m=&w->crumble_meshes[j];if(!read_bytes(f,&m->vertices,4)||m->vertices>65535)goto bad;m->positions=calloc(m->vertices?m->vertices:1,6);if(!m->positions||!read_bytes(f,m->positions,m->vertices*6))goto bad;if(!read_bytes(f,&m->faces,4)||m->faces>65535)goto bad;m->surface=calloc(m->faces?m->faces:1,sizeof *m->surface);if(!m->surface||!read_bytes(f,m->surface,m->faces*sizeof *m->surface))goto bad;for(uint32_t k=0;k<m->faces;k++)for(int a=0;a<3;a++)if(m->surface[k].indices[a]>=m->vertices)goto bad;}
 w->collision_models=calloc(465,sizeof *w->collision_models);if(!w->collision_models)goto bad;
 if(!load_collision_models(f,w))goto bad;
 if(!read_bytes(f,w->object_animation,sizeof w->object_animation))goto bad;
 for(int j=0;j<465;j++)if(w->object_animation[j]<-1||(w->object_animation[j]>=0&&(unsigned)w->object_animation[j]>=w->na))goto bad;
 w->fly_cameras=array(f,&w->nfly_cameras,sizeof(Tr4GFlyCamera));if(!w->fly_cameras||w->nfly_cameras>256)goto bad;
 if(!read_bytes(f,w->audio_files,sizeof w->audio_files)||!read_bytes(f,&w->random_seed,4)||!read_bytes(f,&w->script_level,4)||!read_bytes(f,&w->level_flags,4)||!read_bytes(f,&w->guide_wait_for_lara,4)||fgetc(f)!=EOF)goto bad;
 if(w->script_level<1||w->script_level>=40||w->level_flags<0||w->level_flags>65535||(w->guide_wait_for_lara!=0&&w->guide_wait_for_lara!=1))goto bad;
 if(w->script_level==36||w->script_level==37||w->script_level==38){
  char extra[32768];size_t prefix=strlen(path);while(prefix&&path[prefix-1]!='/'&&path[prefix-1]!='\\')prefix--;
  if(prefix+sizeof "horus-solids.bv4">sizeof extra)goto bad;
  memcpy(extra,path,prefix);memcpy(extra+prefix,"horus-solids.bv4",sizeof "horus-solids.bv4");
  FILE *bank=fopen(extra,"rb");if(!bank)goto bad;
  int ok=load_collision_models(bank,w)&&fgetc(bank)==EOF;fclose(bank);if(!ok)goto bad;
 }
 for(uint32_t j=0;j<w->nboxes;j++)if(w->boxes[j].overlap&0x8000)w->boxes[j].overlap|=0x4000; /* 475c3a */
 w->ai_rooms=calloc(w->nai_markers?w->nai_markers:1,sizeof *w->ai_rooms);if(!w->ai_rooms)goto bad;
 for(uint32_t j=0;j<w->nai_markers;j++)w->ai_rooms[j]=w->ai_markers[j].room;
 fclose(f);w->effects_enabled=1;w->fire_cursor=1;w->rope_control.rope=-1;w->pendulum.rope=w->pendulum.node=-1;return 1;
bad:fclose(f);tr4g_free(w);return 0;
}
int tr4g_sin(const Tr4GWorld *w,int a){return w->trig[((uint16_t)a>>3)&0x1ffe]*4;}
int tr4g_cos(const Tr4GWorld *w,int a){return w->trig[(((uint16_t)a>>3)&0x1ffe)+1]*4;}
static int mul_shift(int a,int b,int shift){return (int32_t)((uint32_t)a*(uint32_t)b)>>shift;}
static int clamp(int a,int lo,int hi){return a<lo?lo:a>hi?hi:a;}
static int floor_shape(int t){return t==2||t==7||t==8||(t>=11&&t<=14);}
static int ceiling_shape(int t){return t==3||t==9||t==10||(t>=15&&t<=18);}
static uint16_t word(const Tr4GWorld *w,unsigned i){return i<w->nfloor?w->floor[i]:0x8000;}
static unsigned ceiling_index(const Tr4GWorld *w,const Tr4GSector *s){
 unsigned i=s->data;if(!i)return 0;uint16_t h=word(w,i);
 if(floor_shape(h&31)){if(h&0x8000)return 0;i+=2;}return i;
}
/* GetDoor 0x44bb20; floor/ceiling shape records precede horizontal portals. */
static int door(const Tr4GWorld *w,const Tr4GSector *s){
 unsigned i=ceiling_index(w,s);if(!i)return 255;uint16_t h=word(w,i);
 if(ceiling_shape(h&31)){if(h&0x8000)return 255;i+=2;h=word(w,i);}
 return (h&31)==1?word(w,i+1):255;
}
/* No-collision triangle tests 0x44c820, 0x44c8d0. */
static int triangle_portal(const Tr4GWorld *w,const Tr4GSector *s,int x,int z,int ceiling){
 unsigned i=ceiling?ceiling_index(w,s):s->data;if(!i)return 0;
 int t=(word(w,i)&31)-(ceiling?4:0);x&=1023;z&=1023;
 if(t<11||t>14)return 0;
 int open=t==11?x<=1024-z:t==12?x>1024-z:t==13?x<=z:x>z;
 return open?-1:1;
}
static Tr4GSector *sector_at(const Tr4GWorld *w,int room,int x,int z,int edge,int *index){
 if(room<0||(uint32_t)room>=w->nr)return NULL;
 Tr4GRoom *r=&w->rooms[room];int xi=(x-r->x)>>10,zi=(z-r->z)>>10;
 if(edge){if(zi<=0){zi=0;xi=clamp(xi,1,r->nx-2);}else if(zi>=r->nz-1){zi=r->nz-1;xi=clamp(xi,1,r->nx-2);}else xi=clamp(xi,0,r->nx-1);}
 if(xi<0||xi>=r->nx||zi<0||zi>=r->nz)return NULL;
 *index=xi*r->nz+zi;return &r->sectors[*index];
}
static int sign5(int v){v&=31;return (v&16)?v-32:v;}
static int height_at(const Tr4GWorld *w,Tr4GSector *s,int x,int z,int ceiling,int *tx,int *tz,int *type){
 for(uint32_t guard=0;guard<w->nr;guard++){
  int dest=ceiling?s->sky:s->pit;
  if(dest==255||triangle_portal(w,s,x,z,ceiling)==1)break;
  int index;Tr4GSector *next=sector_at(w,dest,x,z,0,&index);if(!next)return TR_NO_HEIGHT;s=next;
 }
 int h=(ceiling?s->ceiling:s->floor)*256;if(h==TR_NO_HEIGHT)return h;
 unsigned i=ceiling?ceiling_index(w,s):s->data;if(!i)return h;
 uint16_t header=word(w,i);int t=header&31,v=word(w,i+1),a=0,b=0,kind=0;
 if(!ceiling){
  if(t==2){a=(int8_t)(v>>8);b=(int8_t)v;kind=abs(a)>2||abs(b)>2?2:1;}
  else if(floor_shape(t)){
   int c0=v&15,c1=(v>>4)&15,c2=(v>>8)&15,c3=(v>>12)&15;
   int first=(t==7||t==11||t==12)?(x&1023)<=1024-(z&1023):(x&1023)<=(z&1023);
   h+=sign5(header>>(first?10:5))*256;
   if(t==7||t==11||t==12){if(first){a=c2-c1;b=c0-c1;}else{a=c3-c0;b=c3-c2;}}
   else {if(first){a=c2-c1;b=c3-c2;}else{a=c3-c0;b=c0-c1;}}
   kind=abs(a)>2||abs(b)>2?3:4;
  }
  h+=a<0?-((a*(z&1023))>>2):((a*((~z)&1023))>>2);
  h+=b<0?-((b*(x&1023))>>2):((b*((~x)&1023))>>2);
 }else{
  if(t==3){a=(int8_t)(v>>8);b=(int8_t)v;}
  else if(ceiling_shape(t)){
   int c0=-(v&15),c1=-((v>>4)&15),c2=-((v>>8)&15),c3=-((v>>12)&15);
   int first=(t==9||t==15||t==16)?(x&1023)<=1024-(z&1023):(x&1023)<=(z&1023);
   h+=sign5(header>>(first?10:5))*256;
   if(t==9||t==15||t==16){if(first){a=c2-c1;b=c3-c2;}else{a=c3-c0;b=c0-c1;}}
   else {if(first){a=c2-c1;b=c0-c1;}else{a=c3-c0;b=c3-c2;}}
  }
  h+=a<0?((a*(z&1023))>>2):-((a*((~z)&1023))>>2);
  h+=b>=0?-((b*(x&1023))>>2):((b*((~x)&1023))>>2);
 }
 if(tx)*tx=b;if(tz)*tz=a;if(type)*type=kind;return h;
}
/* 415b60, the four sector footprints used by the two-block platform. */
static int platform_covers(const Tr4GItem *i,int x,int z){
 int dx=(x>>10)-(i->pose.x>>10),dz=(z>>10)-(i->pose.z>>10);
 switch(i->pose.yaw){
 case 0:return dx>=-1&&dx<=0&&dz>=0&&dz<=1;
 case 16384:case -32768:return dx>=0&&dx<=1&&dz>=-1&&dz<=0;
 case -16384:return dx>=-1&&dx<=0&&dz>=-1&&dz<=0;
 default:return 0;
 }
}
/* Flat bridge object 336 callbacks 455ea0/455ed0, dispatched by the
   floor-data item actions in GetHeight/GetCeiling, not proximity checks. */
static void bridge_heights(const Tr4GWorld *w,Tr4GSector *s,int x,int y,int z,Tr4GQuery *q){
 for(uint32_t guard=0;guard<w->nr&&s->pit!=255&&triangle_portal(w,s,x,z,0)!=1;guard++){int index;Tr4GSector *next=sector_at(w,s->pit,x,z,0,&index);if(!next)break;s=next;}
 unsigned at=s->data;if(!at)return;
 for(unsigned guard=0;guard<64&&at<w->nfloor;guard++){
  unsigned h=word(w,at++),type=h&31;
  if(type==4){at++;for(unsigned n=0;n<1024&&at<w->nfloor;n++){
   unsigned action=word(w,at++),kind=(action>>10)&15,id=action&1023;
   if(kind==0&&id<w->nitems){const Tr4GItem *i=&w->items[id];if((i->object==336||(i->object==118&&(x>>10)==(i->pose.x>>10)&&(z>>10)==(i->pose.z>>10)))&&!(i->flags&0x8000)){
    if(y<=i->pose.y){q->floor=i->pose.y;q->type=0;}else q->ceiling=i->pose.y+256;
   }else if(i->object==150&&!(i->flags&0x8000)&&platform_covers(i,x,z)){
    if(y<=i->pose.y+32){if(i->pose.y<q->floor){q->floor=i->pose.y;q->type=0;}}
    else if(i->pose.y>q->ceiling)q->ceiling=i->pose.y+256;
   }}else if((kind==1||kind==12)&&at<w->nfloor)action=word(w,at++);
   if(action&0x8000)break;
  }}else if(type==1||floor_shape(type)||ceiling_shape(type))at++;
  if(h&0x8000)break;
 }
}
Tr4GQuery tr4g_query(const Tr4GWorld *w,int room,int x,int y,int z){
 Tr4GQuery q={room,-1,TR_NO_HEIGHT,TR_NO_HEIGHT,0,0,0,0};Tr4GSector *s=NULL;
 for(uint32_t guard=0;guard<w->nr;guard++){
  s=sector_at(w,room,x,z,1,&q.sector);if(!s)return q;
  int next=door(w,s);if(next==255)break;room=next;if(guard+1==w->nr)return q;
 }
 if(!s)return q;
 int down=y>=s->floor*256;
 for(uint32_t guard=0;guard<w->nr;guard++){
  int next=down?s->pit:s->sky;
  if(next==255||(!down&&y>=s->ceiling*256)||(down&&y<s->floor*256))break;
  int t=triangle_portal(w,s,x,z,!down);if(t==1)break;
  if(t==-1&&(down?y<w->rooms[room].bottom:y>=w->rooms[room].top))break;
  Tr4GSector *ns=sector_at(w,next,x,z,0,&q.sector);if(!ns)return q;room=next;s=ns;
 }
 q.room=room;q.floor=height_at(w,s,x,z,0,&q.tilt_x,&q.tilt_z,&q.type);
 q.ceiling=height_at(w,s,x,z,1,NULL,NULL,NULL);bridge_heights(w,s,x,y,z,&q);q.valid=q.floor!=TR_NO_HEIGHT&&q.ceiling!=TR_NO_HEIGHT;
 return q;
}
/* GetHeight 44a530 finds the floor record below open pit portals even
   when GetFloor places the observer in an upper room. */
static unsigned floor_record_at(const Tr4GWorld *w,int room,int x,int y,int z){
 Tr4GQuery q=tr4g_query(w,room,x,y,z);if(q.room<0||(uint32_t)q.room>=w->nr||q.sector<0)return 0;
 Tr4GSector *s=&w->rooms[q.room].sectors[q.sector];
 for(uint32_t n=0;n<w->nr&&s->pit!=255&&triangle_portal(w,s,x,z,0)!=1;n++){int i;Tr4GSector *next=sector_at(w,s->pit,x,z,0,&i);if(!next)break;s=next;}
 return s->data;
}
/* Surface records consumed by TestTriggers 44ab50 after floor shapes. */
unsigned tr4g_surface_flags(const Tr4GWorld *w,int room,int x,int y,int z){
 unsigned at=floor_record_at(w,room,x,y,z),result=0;if(!at)return 0;
 for(unsigned n=0;n<64&&at<w->nfloor;n++){unsigned h=word(w,at++),t=h&31;
  if(t==6)result|=h&0xf00;else if(t==19)result|=0x10000;
  if(t==1||floor_shape(t)||ceiling_shape(t))at++;else if(t==4)break;
  if(h&0x8000)break;
 }return result;
}
static void set_animation(const Tr4GWorld *w,Tr4GPlayer *p,int a){
 if(a<0||(uint32_t)a>=w->na)return;p->animation=(int16_t)a;p->frame=w->animations[a].base;p->state=w->animations[a].state;p->goal=p->state;
}
void tr4g_reset(const Tr4GWorld *w,Tr4GPlayer *p){
 memset(p,0,sizeof *p);p->interaction=-1;p->chosen_item=p->requested_item=-1;p->x=w->start[0];p->y=w->start[1];p->z=w->start[2];p->yaw=p->move_angle=(int16_t)w->start[3];p->health=1000;p->room=(int16_t)w->start[4];set_animation(w,p,11);
}
static int anim_speed(const Tr4GAnimation *a,int frame){return (int32_t)((uint32_t)a->velocity+(uint32_t)a->acceleration*(uint32_t)(frame-a->base))>>16;}
/* AnimateLara 0x430b60 and GetChange 0x449fc0. */
void tr4g_animate(const Tr4GWorld *w,Tr4GPlayer *p){
 if(p->animation<0||(uint32_t)p->animation>=w->na)return;
 int surface=w->sound_event?tr4g_water_height(w,p->room,p->x,p->z):TR_NO_HEIGHT;
 int sound_distance=surface==TR_NO_HEIGHT?-TR_NO_HEIGHT:surface-p->y;
 const Tr4GAnimation *a=&w->animations[p->animation];p->frame=(int16_t)(p->frame+1);
 if(p->state!=p->goal)for(int j=0;j<a->num_states;j++){
  int si=a->states+j;if(si<0||(uint32_t)si>=w->ns)break;const int16_t *s=w->states+si*3;
  if(s[0]!=p->goal)continue;
  for(int k=0;k<s[1];k++){
   int di=s[2]+k;if(di<0||(uint32_t)di>=w->nd)break;const int16_t *d=w->dispatches+di*4;
   if(p->frame<d[0]||p->frame>d[1])continue;
   if(d[2]<0||(uint32_t)d[2]>=w->na)return;
   p->animation=d[2];p->frame=d[3];a=&w->animations[p->animation];p->state=a->state;goto changed;
  }break;
 }
changed:
 if(p->frame>a->end){
  unsigned ci=(uint16_t)a->commands;
  for(int j=0;j<a->num_commands&&ci<w->nc;j++){
   int command=w->commands[ci++],n=command==1?3:command==2||command==5||command==6?2:0;
   if(ci+(unsigned)n>w->nc)return;
   if(command==1){int x=w->commands[ci],y=w->commands[ci+1],z=w->commands[ci+2];
    int sn=tr4g_sin(w,p->yaw),cs=tr4g_cos(w,p->yaw);
    p->x+=(int32_t)((uint32_t)(x*cs)+(uint32_t)(z*sn))>>14;
    p->z+=(int32_t)((uint32_t)(z*cs)-(uint32_t)(x*sn))>>14;p->y+=y;
   }else if(command==2){p->fall=p->fall_override?p->fall_override:w->commands[ci];p->fall_override=0;p->speed=w->commands[ci+1];p->gravity=1;}else if(command==3)p->gun_status=0;
   ci+=(unsigned)n;
  }
  if(a->next<0||(uint32_t)a->next>=w->na)return;
  p->animation=a->next;p->frame=a->next_frame;a=&w->animations[p->animation];p->state=a->state;
 }
 {unsigned ci=(uint16_t)a->commands;
  for(int j=0;j<a->num_commands&&ci<w->nc;j++){int cmd=w->commands[ci++],n=cmd==1?3:cmd==2||cmd==5||cmd==6?2:0;if(ci+(unsigned)n>w->nc)break;
   if(cmd==5&&w->sound_event&&w->commands[ci]==p->frame){unsigned code=(uint16_t)w->commands[ci+1],kind=code&0xc000;
    if(!kind||(kind==0x4000&&(sound_distance>=0||sound_distance==TR_NO_HEIGHT))||(kind==0x8000&&sound_distance<0&&sound_distance!=TR_NO_HEIGHT))tr4g_sound_emit(w,code&0x3fff,p,2);
   }else if(cmd==6&&w->commands[ci]==p->frame){unsigned effect=(uint16_t)w->commands[ci+1]&0x3fff;
    /* Effect table 4ade8c: 4377d0 / 4377e0. */
    if(effect==5)p->key_trigger=2;else if(effect==6)p->key_trigger=1;
   }ci+=(unsigned)n;
  }
 }
 if(p->gravity){p->speed=(int16_t)(p->speed-anim_speed(a,p->frame-1)+anim_speed(a,p->frame));p->fall=(int16_t)(p->fall+(p->fall>=128?1:6));p->y+=p->fall;}
 else p->speed=(int16_t)anim_speed(a,p->frame);
 if(w->rope_control.rope>=0&&w->rope_control.rope<w->nropes)tr4g_rope_align(w,&w->ropes[w->rope_control.rope],p,w->rope_control.segment,w->rope_control.yaw,w->rope_control.yoffset);
 if(!p->moving){p->x+=mul_shift(tr4g_sin(w,p->move_angle),p->speed,14);p->z+=mul_shift(tr4g_cos(w,p->move_angle),p->speed,14);}
 unsigned effect_ci=(uint16_t)a->commands;
 for(int j=0;j<a->num_commands&&effect_ci<w->nc;j++){int cmd=w->commands[effect_ci++],n=cmd==1?3:cmd==2||cmd==5||cmd==6?2:0;if(effect_ci+(unsigned)n>w->nc)break;
  if(cmd==6&&w->commands[effect_ci]==p->frame){
   int effect=w->commands[effect_ci+1]&0x3fff;
   if(effect==0)p->yaw=(int16_t)(p->yaw+32768);
   /* FreeHands, root EXE 0x4379e0: climbing releases its action lock at
      this animation event, allowing another grab, vault or interaction. */
   else if(effect==12)p->gun_status=0;
  }
  effect_ci+=(unsigned)n;
 }
}
static int vault_control(const Tr4GWorld *w,Tr4GPlayer *p,unsigned input);
static int ladder_control(const Tr4GWorld *w,Tr4GPlayer *p,unsigned input);
static int monkey_control(const Tr4GWorld *w,Tr4GPlayer *p,unsigned input);
#include "../player/tr4_ground_controls.h"
/* Ground run/walk turning constants from 0x425ac0/0x425b60. Stop/jump
   selection and collision response currently cover the opening-area subset. */
void tr4g_control_ground(const Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 int mode=p->state;
 if(mode>=99&&mode<=103){
  if(mode==102||mode==103){
   unsigned held=TR_ACTION|(mode==102?TR_LEFT:TR_RIGHT);
   if((input&held)==held&&!(input&(TR_FORWARD|TR_BACK))&&p->health>0)p->yaw+=(int16_t)(mode==102?256:-256);
   else p->goal=99;
  }
  return;
 }
 if(mode==71||mode==72)p->ducked=1; /* 421050 */
 if(ladder_control(w,p,input)||monkey_control(w,p,input))return;
 if(extra_control(w,p,input))return;
 if(mode==24){if((input&TR_JUMP)&&!(input&TR_BACK))p->goal=3;return;}
 if(mode==32){if((input&TR_JUMP)&&!(input&TR_FORWARD))p->goal=25;return;}
 /* Root 427210/4272e0: backward jump and backward fall after a slide. */
 if(mode==25){if(p->fall>131)p->goal=9;else if(p->goal==1)p->goal=2;else if((input&(TR_FORWARD|TR_ROLL))&&p->goal!=2)p->goal=68;return;}
 if(mode==29){if(p->fall>131)p->goal=9;if((input&TR_ACTION)&&!p->gun_status)p->goal=11;return;}
 if(mode==3){
  if(p->goal==52||p->goal==11)p->goal=3;
  if(p->goal!=8&&p->goal!=2&&p->goal!=1){
   if((input&TR_ACTION)&&!p->gun_status)p->goal=11;
   if(input&(TR_BACK|TR_ROLL))p->goal=68;
   if((input&TR_WALK)&&!p->gun_status)p->goal=52;
   if(p->fall>131)p->goal=9;
  }
  if(input&TR_LEFT){p->turn=(int16_t)(p->turn-409);if(p->turn< -546)p->turn=-546;}
  else if(input&TR_RIGHT){p->turn=(int16_t)(p->turn+409);if(p->turn>546)p->turn=546;}
  return;
 }
 if(mode==52){if(p->fall>131&&p->goal!=35)p->goal=53;return;}
 if(mode==53){if((input&TR_ROLL)&&p->goal==53)p->goal=68;p->speed=(int16_t)(p->speed*95/100);return;}
 if(mode==28){if(p->fall>131)p->goal=9;return;}
 if(mode==9){p->speed=(int16_t)(p->speed*95/100);return;}
 if(mode==6||mode==7){
  int direction=mode==6?1:-1;p->turn=(int16_t)(p->turn+direction*409);
  if(direction*p->turn>728){if(input&TR_WALK)p->turn=(int16_t)(direction*728);else p->goal=20;}
  if(input&TR_FORWARD)p->goal=(input&TR_WALK)?0:1;else if(!(input&(direction==1?TR_RIGHT:TR_LEFT)))p->goal=2;
  return;
 }
 if(mode==20){int left=p->turn<0;p->turn=(int16_t)(left?-1456:1456);if(!(input&(left?TR_LEFT:TR_RIGHT)))p->goal=2;return;}
 if(mode==2){
  p->goal=(input&TR_LEFT)?7:(input&TR_RIGHT)?6:2;
  if(input&TR_JUMP){p->goal=15;return;}
  if(!(input&TR_FORWARD))return;
  int x=p->x+mul_shift(tr4g_sin(w,p->yaw),104,14),z=p->z+mul_shift(tr4g_cos(w,p->yaw),104,14);
  Tr4GQuery ahead=tr4g_query(w,p->room,x,p->y-762,z);
  if(!ahead.valid||ahead.ceiling>p->y-762||ahead.floor<p->y-256||((ahead.type==2||ahead.type==3)&&ahead.floor<p->y)){p->goal=2;return;}
  mode=(input&TR_WALK)?0:1;
 }
 if(mode==15){if(input&TR_FORWARD){Tr4GQuery q=tr4g_query(w,p->room,p->x+mul_shift(tr4g_sin(w,p->yaw),256,14),p->y-762,p->z+mul_shift(tr4g_cos(w,p->yaw),256,14));if(q.floor-p->y>=-384){p->goal=3;p->move_angle=p->yaw;}}if(p->fall>131)p->goal=9;return;}
 if(mode!=0&&mode!=1)return;
 int limit=mode==1?1456:728;
 if(input&TR_LEFT){p->turn=(int16_t)(p->turn-409);if(p->turn< -limit)p->turn=(int16_t)-limit;if(mode==1){p->roll=(int16_t)(p->roll-273);if(p->roll< -2002)p->roll=-2002;}}
 else if(input&TR_RIGHT){p->turn=(int16_t)(p->turn+409);if(p->turn>limit)p->turn=(int16_t)limit;if(mode==1){p->roll=(int16_t)(p->roll+273);if(p->roll>2002)p->roll=2002;}}
 if(mode==1){if(p->animation==6)p->run_jump=0;else if(p->animation!=0||p->frame==4)p->run_jump=1;}
 {
  p->goal=(input&TR_FORWARD)?((mode==1&&p->water_status==4)?65:(input&TR_WALK)?0:1):2;
  if((input&TR_JUMP)&&!p->gravity&&mode==1&&p->run_jump)p->goal=3;
 }
}
static int static_blocked(const Tr4GWorld *w,const Tr4GPlayer *p,int room){
 for(uint32_t i=0;i<w->nstatic;i++){
  const Tr4GStatic *s=&w->statics[i];if(room<0||(uint32_t)room>=w->nr||s->room!=w->rooms[room].variant)continue;
  int sn=tr4g_sin(w,s->yaw),cs=tr4g_cos(w,s->yaw),dx=p->x-s->x,dz=p->z-s->z;
  int x=(int)(((int64_t)dx*cs-(int64_t)dz*sn)>>14),z=(int)(((int64_t)dx*sn+(int64_t)dz*cs)>>14),y=p->y-s->y;
  if(x>s->bounds[0]-100&&x<s->bounds[1]+100&&z>s->bounds[4]-100&&z<s->bounds[5]+100&&y>s->bounds[2]&&y-762<s->bounds[3])return 1;
 }return 0;
}
#include "../player/tr4_collision.h"
static void tr4g_tick_internal(const Tr4GWorld *w,Tr4GWorld *scene,Tr4GPlayer *p,unsigned input);
static void static_contact(const Tr4GWorld *w,Tr4GPlayer *p,Tr4GPlayer *old,int radius);
static const int16_t *collision_frame(const Tr4GWorld *w,const Tr4GPlayer *p);
static void scenery_joint_sound(const Tr4GWorld *w,const Tr4GPlayer *pose);
#include "../world/tr4_interactions.h"
#include "../ai/tr4_guide.h"
#include "../ai/tr4_navigation.h"
#include "../ai/tr4_guide_movement.h"
#include "../ai/tr4_guide_controller.h"
#include "../ai/tr4_guide_race.h"
#include "../ai/tr4_boar.h"
#include "../effects/tr4_fire_sparks.h"
#include "../effects/tr4_runtime_blood.h"
#include "../ai/tr4_cave_guide.h"
#include "../ai/tr4_seth_creature.h"
#include "../ai/tr4_ahmet.h"
#include "../ai/tr4_pyramid_creatures.h"
#include "../ai/tr4_mummy.h"
#include "../world/tr4_traps.h"
#include "../world/tr4_darts.h"
#include "../effects/tr4_runtime_fire.h"
#include "../camera/tr4_camera_runtime.h"
#include "../player/tr4_water.h"
static void tr4g_tick_internal(const Tr4GWorld *w,Tr4GWorld *scene,Tr4GPlayer *p,unsigned input){
 p->ducked=0; /* LaraControl 430302 */
 unsigned surfaces=tr4g_surface_flags(w,p->room,p->x,p->y,p->z);
 p->climb=!!(surfaces&(256u<<((uint16_t)(p->yaw+8192)>>14)));p->monkey=!!(surfaces&0x10000);
 water_enter(w,p);
 if(p->water_status==1||p->water_status==2){
  if(p->water_status==1){if(p->health>=0&&--p->air<0){p->air=-1;p->health-=5;}}else p->air=(int16_t)clamp(p->air+10,0,1800);
  water_tick(w,scene,p,input);return;
 }p->air=1800;
 Tr4GPlayer old=*p;p->blocked=0;
 if(scene&&scene->rope_control.rope>=0&&scene->rope_control.rope<scene->nropes){
  if(p->state==111||p->state==114){if(!(input&TR_ACTION))tr4g_rope_release(w,p,&scene->rope_control,&scene->pendulum);}
  else tr4g_rope_control(w,p,&scene->rope_control,&scene->pendulum,&scene->ropes[scene->rope_control.rope],input);
 }else if(scene&&p->state==104)tr4g_pulley_control(scene,p,input);
 else if(!scene||!use_selected_skin(scene,p))tr4g_control_ground(w,p,input);
 if(old.state>=107&&old.state<=110&&p->state!=old.state){old.x=p->x;old.z=p->z;}
 p->roll=(int16_t)(p->roll>182?p->roll-182:p->roll< -182?p->roll+182:0);
 p->turn=(int16_t)(p->turn>364?p->turn-364:p->turn< -364?p->turn+364:0);p->yaw=(int16_t)(p->yaw+p->turn);
 tr4g_animate(w,p);static_contact(w,p,&old,100);if(scene){tr4g_darts_contact(scene,p,&old,100);tr4g_solid_contact(scene,p,&old,100,input);tr4g_ropes_contact(scene,p,input);}
 if(scene&&scene->rope_control.rope>=0&&scene->rope_control.rope<scene->nropes){if(p->state==111||p->state==114)tr4g_rope_control(w,p,&scene->rope_control,&scene->pendulum,&scene->ropes[scene->rope_control.rope],input);}
 else if(p->state>=99&&p->state<=103){
  /* Pole collision states 423d60, 423f60, 423ff0. The original uses
     Lara's item_flags[2] as an 8.8 fixed-point descent speed. */
  Tr4GQuery surface=tr4g_query(w,p->room,p->x,p->y-762,p->z);
  int above_floor=surface.floor-p->y;
  int16_t *rate=NULL;if(scene)for(unsigned j=0;j<w->nitems;j++)if(w->items[j].object==0){rate=&w->items[j].aux[2];break;}
  if(p->state==99){
   if(p->health<=0)p->goal=9;
   else if(p->animation==328){
    p->move_angle=p->yaw;
    if(!(input&TR_ACTION)){
     p->goal=(int16_t)(above_floor>0?9:2);
     if(above_floor>0){p->x-=tr4g_sin(w,p->yaw)>>8;p->z-=tr4g_cos(w,p->yaw)>>8;}
    }else{
     p->goal=(input&TR_LEFT)?102:(input&TR_RIGHT)?103:99;
     if(input&TR_FORWARD){if(p->y-surface.ceiling>1024)p->goal=100;}
     else if((input&TR_BACK)&&above_floor>0){p->goal=101;if(rate)*rate=0;}
     if(input&TR_JUMP)p->goal=25;
    }
   }
  }else if(p->state==100){
   if((input&(TR_ACTION|TR_FORWARD))!=(TR_ACTION|TR_FORWARD)||p->health<=0||p->y-surface.ceiling<1024)p->goal=99;
  }else if(p->state==101){
   if((input&(TR_ACTION|TR_BACK))!=(TR_ACTION|TR_BACK)||p->health<=0)p->goal=99;
   if(above_floor<0){p->y=surface.floor;p->goal=99;if(rate)*rate=0;}
   if(input&TR_LEFT)p->yaw+=256;else if(input&TR_RIGHT)p->yaw-=256;
   if(rate){*rate=(int16_t)clamp(*rate+(p->animation==336?-1024:256),0,16384);p->y+=*rate>>8;}
   tr4g_sound_emit(w,340,p,0);
  }
 }else player_collision(w,p,&old,input);
 Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y-381,p->z);if(q.valid)p->room=(int16_t)q.room;p->ticks++;
 if(scene)tr4g_interact(scene,p,input);
}
void tr4g_tick(const Tr4GWorld *w,Tr4GPlayer *p,unsigned input){tr4g_tick_internal(w,NULL,p,input);}
int tr4g_decode_rotation(const int16_t **words,const int16_t *end,int angles[3]){
 const int16_t *p=*words;if(p>=end)return 0;uint16_t a=(uint16_t)*p++;angles[0]=angles[1]=angles[2]=0;
 /* 0x450760 shifts single-axis values by FOUR, leaving twelve angle bits. */
 if(a>>14)angles[(a>>14)-1]=(a&4095)<<4;
 else{if(p>=end)return 0;uint32_t packed=((uint32_t)a<<16)|(uint16_t)*p++;angles[0]=(int)((packed>>20)&1023)<<6;angles[1]=(int)((packed>>10)&1023)<<6;angles[2]=(int)(packed&1023)<<6;}
 *words=p;return 1;
}
typedef struct {int32_t m[12];} FixedMatrix;
static FixedMatrix identity(void){FixedMatrix m={{16384,0,0,0,0,16384,0,0,0,0,16384,0}};return m;}
static void translate(FixedMatrix *m,int x,int y,int z){for(int r=0;r<3;r++){int32_t *p=m->m+r*4;p[3]=(int32_t)((uint32_t)p[3]+(uint32_t)p[0]*(uint32_t)x+(uint32_t)p[1]*(uint32_t)y+(uint32_t)p[2]*(uint32_t)z);}}
static void rotate(const Tr4GWorld *w,FixedMatrix *m,int angle,int axis){
 if(!(uint16_t)angle)return;int s=tr4g_sin(w,angle),c=tr4g_cos(w,angle),i=(axis+1)%3,j=(axis+2)%3;
 for(int r=0;r<3;r++){int32_t *p=m->m+4*r;uint32_t x=(uint32_t)p[i],y=(uint32_t)p[j];p[i]=(int32_t)(x*(uint32_t)c+y*(uint32_t)s)>>14;p[j]=(int32_t)(y*(uint32_t)c-x*(uint32_t)s)>>14;}
}
#include "../ai/tr4_horus_seth.h"
#include "../ai/tr4_pyramid_guards.h"
#include "../combat/tr4_pistols.h"
/* Trigger 666 in TRAIN uses joint zero with local offset (0,0,0). Both
   original animations store every frame, so there is no subframe blend. */
static void scenery_joint_sound(const Tr4GWorld *w,const Tr4GPlayer *pose){
 const int16_t *frame=collision_frame(w,pose);
 if(!frame)return;
 FixedMatrix matrix=identity();
 rotate(w,&matrix,pose->yaw,1);rotate(w,&matrix,pose->pitch,0);rotate(w,&matrix,pose->roll,2);
 translate(&matrix,frame[6],frame[7],frame[8]);
 Tr4GPlayer point=*pose;
 point.x+=matrix.m[3]>>14;point.y+=matrix.m[7]>>14;point.z+=matrix.m[11]>>14;
 tr4g_sound_emit(w,65,&point,0);
}
static int pose_words(const Tr4GWorld *w,const int16_t *f,const int16_t *end,const int32_t *bones,int count,const int16_t *joints,Tr4GMatrix *out){
 const int16_t *p=f+9;
 FixedMatrix m=identity(),stack[32];int depth=0,joint=0;translate(&m,f[6],f[7],f[8]);
 for(int i=0;i<count;i++){
  if(i){const int32_t *b=bones+(i-1)*4;if(b[0]&1){if(!depth)return 0;m=stack[--depth];}if(b[0]&2){if(depth>=32)return 0;stack[depth++]=m;}translate(&m,b[1],b[2],b[3]);}
  int angles[3];if(!tr4g_decode_rotation(&p,end,angles))return 0;rotate(w,&m,angles[1],1);rotate(w,&m,angles[0],0);rotate(w,&m,angles[2],2);
  if(i&&joints){int flags=bones[(i-1)*4];const int masks[]={8,4,16},axes[]={1,0,2};for(int k=0;k<3;k++)if(flags&masks[k]){if(joint>=4)return 0;rotate(w,&m,joints[joint++],axes[k]);}}
  memset(&out[i],0,sizeof out[i]);for(int r=0;r<3;r++)for(int c=0;c<4;c++)out[i].m[c*4+r]=m.m[r*4+c]/16384.f;out[i].m[15]=1;
 }return 1;
}
static int pose_frame(const Tr4GWorld *w,const Tr4GAnimation *a,unsigned offset,const int32_t *bones,int count,const int16_t *joints,Tr4GMatrix *out){
 if(offset+a->size>w->nf||a->size<10)return 0;
 return pose_words(w,w->frames+offset,w->frames+w->nf,bones,count,joints,out);
}
int tr4g_cut_pose(const Tr4GWorld *w,const Tr4GCutTrack *track,const int32_t *bones,int count,Tr4GMatrix *out){
 if(count<1||count>=32||track->count!=count+1)return 0;
 int16_t frame[9+32*2]={0};
 /* 46b220 packs a regular game frame from the camera-sequence nodes. */
 for(int k=0;k<3;k++)frame[6+k]=(int16_t)(3*track->nodes[0].value[k]);
 for(int j=0;j<count;j++){
  const int16_t *v=track->nodes[j+1].value;
  uint32_t packed=((((uint32_t)v[0]<<10)|(uint32_t)v[1])<<10)|(uint32_t)v[2];
  frame[9+j*2]=(int16_t)(packed>>16);frame[10+j*2]=(int16_t)packed;
 }
 return pose_words(w,frame,frame+9+count*2,bones,count,NULL,out);
}
int tr4g_model_pose_joints(const Tr4GWorld *w,const Tr4GPlayer *p,const int32_t *bones,int count,const int16_t *joints,Tr4GMatrix *matrices){
 if(count<1||count>32)return 0;
 if(p->animation<0||(uint32_t)p->animation>=w->na)return 0;const Tr4GAnimation *a=&w->animations[p->animation];if(!a->rate)return 0;
 /* GetFrames 450dc0 uses a zero stride as a fixed shared frame pointer.
    Angkor's ladder turns share the terminal frame instead of storing a
    separate animated sequence. Use its declared length for safe decoding. */
 if(!a->size){
  for(uint32_t i=0;i<w->na;i++)if(w->animations[i].offset==a->offset&&w->animations[i].size>=10)return pose_frame(w,&w->animations[i],a->offset/2,bones,count,joints,matrices);
  return 0;
 }
 int frame=clamp(p->frame,a->base,a->end)-a->base,index=frame/a->rate,rem=frame%a->rate;
 unsigned offset=a->offset/2+(unsigned)index*a->size;if(!pose_frame(w,a,offset,bones,count,joints,matrices))return 0;
 int span=a->rate;if((index+1)*span>a->end)span=a->end-index*a->rate;
 if(rem&&span>0){Tr4GMatrix next[32];if(!pose_frame(w,a,offset+a->size,bones,count,joints,next))return 0;float t=(float)rem/span;for(int i=0;i<count;i++)for(int j=0;j<16;j++)matrices[i].m[j]+=(next[i].m[j]-matrices[i].m[j])*t;}
 return 1;
}
/* GetJointAbsPosition 45ff80: rotate in world space before translating the
   skeleton, and interpolate fixed-point translations before the final shift. */
int tr4g_joint_point(const Tr4GWorld *w,const Tr4GPlayer *p,const int32_t *bones,const int16_t *joints,int joint,int32_t point[3]){
 if(joint<0||joint>=32||p->animation<0||(unsigned)p->animation>=w->na)return 0;
 const Tr4GAnimation *a=&w->animations[p->animation];if(!a->rate)return 0;
 int frame=clamp(p->frame,a->base,a->end)-a->base,index=frame/a->rate,rem=frame%a->rate,span=a->rate;
 if((index+1)*span>a->end)span=a->end-index*a->rate; /* Original compares the absolute end frame. */
 int32_t result[2][3];
 for(int pass=0;pass<(rem&&span>0?2:1);pass++){
  unsigned offset=a->offset/2+(index+pass)*a->size;if(offset+9>=w->nf)return 0;
  const int16_t *f=w->frames+offset,*words=f+9;FixedMatrix m=identity(),stack[32];int depth=0,j=0;
  rotate(w,&m,p->yaw,1);rotate(w,&m,p->pitch,0);rotate(w,&m,p->roll,2);translate(&m,f[6],f[7],f[8]);
  for(int k=0;k<=joint;k++){
   int flags=0;if(k){const int32_t *b=bones+(k-1)*4;flags=b[0];if(flags&1){if(!depth)return 0;m=stack[--depth];}if(flags&2)stack[depth++]=m;translate(&m,b[1],b[2],b[3]);}
   int angles[3];if(!tr4g_decode_rotation(&words,w->frames+w->nf,angles))return 0;rotate(w,&m,angles[1],1);rotate(w,&m,angles[0],0);rotate(w,&m,angles[2],2);
   const int masks[]={8,4,16},axes[]={1,0,2};for(int q=0;q<3;q++)if(flags&masks[q]){if(j>=4)return 0;rotate(w,&m,joints?joints[j]:0,axes[q]);j++;}
  }
  translate(&m,point[0],point[1],point[2]);for(int q=0;q<3;q++)result[pass][q]=m.m[q*4+3];
 }
 for(int q=0;q<3;q++){int v=result[0][q];if(rem&&span>0){int next=result[1][q];/* 450840 supports halves and quarters, including the original rate-5 behavior. */
   if(span==2||(span==4&&rem==2))v=(v+next)>>1;else if(rem==1)v+=(next-v)>>2;else v=next-((next-v)>>2);
  }point[q]=(q==0?p->x:q==1?p->y:p->z)+(v>>14);}return 1;
}
int tr4g_model_pose(const Tr4GWorld *w,const Tr4GPlayer *p,const int32_t *bones,int count,Tr4GMatrix *matrices){return tr4g_model_pose_joints(w,p,bones,count,NULL,matrices);}
int tr4g_pose(const Tr4GWorld *w,const Tr4GPlayer *p,Tr4GMatrix matrices[15]){return tr4g_model_pose(w,p,&w->bones[0][0],15,matrices);}
int tr4g_torch_pose(const Tr4GWorld *w,const Tr4GPlayer *p,Tr4GMatrix matrices[15]){
 if(!tr4g_pose(w,p,matrices))return 0;
 if(!w->torch.held||w->torch.phase==3)return 1;
 /* 41deac..41dfa0: retain Lara's torso and substitute only the three
    left-arm rotations. EXE joint 14 is raw mesh 13, not raw head mesh 14. */
 Tr4GPlayer arm=*p;arm.animation=(int16_t)w->torch.animation;arm.frame=(int16_t)w->torch.frame;
 const int16_t *f=collision_frame(w,&arm);if(!f)return 0;
 const int16_t *words=f+9;int angles[3];
 for(int j=0;j<11;j++)if(!tr4g_decode_rotation(&words,w->frames+w->nf,angles))return 0;
 FixedMatrix m;
 for(int r=0;r<3;r++)for(int c=0;c<4;c++)m.m[r*4+c]=(int32_t)(matrices[7].m[c*4+r]*16384.f);
 for(int j=11;j<14;j++){
  const int32_t *b=w->bones[j-1];translate(&m,b[1],b[2],b[3]);
  if(!tr4g_decode_rotation(&words,w->frames+w->nf,angles))return 0;
  rotate(w,&m,angles[1],1);rotate(w,&m,angles[0],0);rotate(w,&m,angles[2],2);
  for(int r=0;r<3;r++)for(int c=0;c<4;c++)matrices[j].m[c*4+r]=m.m[r*4+c]/16384.f;
 }
 return 1;
}
int tr4g_lara_pose(const Tr4GWorld *w,const Tr4GPlayer *p,Tr4GMatrix pose[15]){
 if(!tr4g_torch_pose(w,p,pose))return 0;
 if(!w->torch.held&&p->gun_status>=2&&p->gun_status<=4&&(w->script_level==3||w->script_level==4||w->script_level==36||w->script_level==37||w->script_level==38)){
  for(int hand=0;hand<2;hand++){
   int frame=w->pistols.frame[hand],first=hand?11:8;
   Tr4GPlayer arm=*p;arm.animation=(int16_t)(w->object_animation[1]+(frame<5?0:frame<13?1:frame<24?2:3));arm.frame=(int16_t)frame;
   Tr4GMatrix weapon[15];if(!tr4g_pose(w,&arm,weapon))continue;
   float sn=tr4g_sin(w,w->pistols.yaw[hand])/16384.f,cs=tr4g_cos(w,w->pistols.yaw[hand])/16384.f;
   float sp=tr4g_sin(w,w->pistols.pitch[hand])/16384.f,cp=tr4g_cos(w,w->pistols.pitch[hand])/16384.f;
   float origin[3];memcpy(origin,pose[first].m+12,sizeof origin);
   for(int j=first;j<first+3;j++)for(int col=0;col<4;col++){
    const float *v=weapon[j].m+4*col;float x=v[0],y=v[1],z=v[2];
    if(col==3){x-=weapon[first].m[12];y-=weapon[first].m[13];z-=weapon[first].m[14];}
    float forward=y*sp+z*cp;float *out=pose[j].m+4*col;
    out[0]=x*cs+forward*sn;out[1]=y*cp-z*sp;out[2]=forward*cs-x*sn;
    if(col==3)for(int k=0;k<3;k++)out[k]+=origin[k];
   }
  }
 }
 return 1;
}
void tr4g_lara_fire(Tr4GWorld *w,const Tr4GPlayer *p){ /* FlameControl 414d80. */
 if(!w->effects_enabled)return;
 if(!(p->ticks&3)){
  Tr4GMatrix pose[15];if(tr4g_lara_pose(w,p,pose)){
   FixedMatrix rotation=identity();rotate(w,&rotation,p->yaw,1);rotate(w,&rotation,p->pitch,0);rotate(w,&rotation,p->roll,2);
   static const int mesh[15]={0,1,2,3,4,5,6,7,14,8,9,10,11,12,13};
   for(int j=14;j>=0;j--){int32_t point[3];const float *m=pose[mesh[j]].m;
    for(int axis=0;axis<3;axis++){int64_t value=0;for(int k=0;k<3;k++)value+=(int64_t)rotation.m[axis*4+k]*(int32_t)(m[12+k]*16384.f);point[axis]=(axis==0?p->x:axis==1?p->y:p->z)+(int)(value>>28);}
    tr4g_fire_spark(w,p,point[0],point[1],point[2],255);
   }
  }
 }
 int red=(guide_random(w)&63)+192,green=(guide_random(w)&31)+96;
 if(w->nflames<32){Tr4GFlame *f=&w->flames[w->nflames++];memset(f,0,sizeof *f);f->x=p->x;f->y=p->y;f->z=p->z;f->room=p->room;f->radius=13;f->red=red;f->green=green;}
}
int tr4g_collision_spheres(const Tr4GWorld *w,const Tr4GPlayer *p,int dart,int32_t spheres[15][4]){
 if(p->animation<0||(uint32_t)p->animation>=w->na)return 0;const Tr4GAnimation *a=&w->animations[p->animation];if(!a->rate)return 0;
 int frame=p->frame-a->base;if(frame<0)return 0;int index=frame/a->rate,rem=frame%a->rate,span=a->rate;if((index+1)*span>a->end)span=a->end-index*a->rate;if(rem>span/2)index++;
 unsigned offset=a->offset/2+(unsigned)index*a->size;if(offset+9>=w->nf)return 0;
 const int16_t *f=w->frames+offset,*words=f+9;FixedMatrix m=identity(),stack[32];int depth=0,count=dart?1:15;
 rotate(w,&m,p->yaw,1);rotate(w,&m,p->pitch,0);rotate(w,&m,p->roll,2);translate(&m,f[6],f[7],f[8]);
 for(int j=0;j<count;j++){
  if(j){const int32_t *b=w->bones[j-1];if(b[0]&1){if(!depth)return 0;m=stack[--depth];}if(b[0]&2){if(depth>=32)return 0;stack[depth++]=m;}translate(&m,b[1],b[2],b[3]);}
  int angles[3];if(!tr4g_decode_rotation(&words,w->frames+w->nf,angles))return 0;rotate(w,&m,angles[1],1);rotate(w,&m,angles[0],0);rotate(w,&m,angles[2],2);
  const int16_t *s=dart?w->dart_sphere:w->lara_spheres[j];FixedMatrix center=m;translate(&center,s[0],s[1],s[2]);spheres[j][0]=p->x+(center.m[3]>>14);spheres[j][1]=p->y+(center.m[7]>>14);spheres[j][2]=p->z+(center.m[11]>>14);spheres[j][3]=s[3];
 }return count;
}
static const int16_t *collision_frame(const Tr4GWorld *w,const Tr4GPlayer *p){
 if(p->animation<0||(uint32_t)p->animation>=w->na)return NULL;const Tr4GAnimation *a=&w->animations[p->animation];if(!a->rate)return NULL;
 int frame=p->frame-a->base;if(frame<0)return NULL;int index=frame/a->rate,rem=frame%a->rate,span=a->rate;if((index+1)*span>a->end)span=a->end-index*a->rate;if(rem>span/2)index++;
 unsigned offset=a->offset/2+(unsigned)index*a->size;return offset+9<w->nf?w->frames+offset:NULL;
}
int tr4g_light_sample(const Tr4GWorld *w,const Tr4GPlayer *p,int lara,int32_t out[3]){
 if(lara){int32_t positions[15][3];if(!tr4g_mesh_origins(w,p,&w->bones[0][0],15,positions))return 0;memcpy(out,positions[7],12);return 1;}
 const int16_t *f=collision_frame(w,p);if(!f)return 0;
 int x=(f[0]+f[1])/2,y=(f[2]+f[3])/2,z=(f[4]+f[5])/2;
 int sn=tr4g_sin(w,p->yaw),cs=tr4g_cos(w,p->yaw);
 out[0]=p->x+(int)(((int64_t)cs*x+(int64_t)sn*z)>>14);out[1]=p->y+y;out[2]=p->z+(int)(((int64_t)cs*z-(int64_t)sn*x)>>14);return 1;
}
int tr4g_actor_shadow(const Tr4GWorld *w,const Tr4GPlayer *p,int size,int lara,int32_t vertices[16][3]){
 /* 4876c0: Lara uses joint 7; other actors use their root X/Z and floor. */
 const int16_t *f=collision_frame(w,p);int32_t center[3]={p->x,p->y,p->z};if(!f||(lara&&!tr4g_light_sample(w,p,1,center)))return 0;
 Tr4GQuery floor=tr4g_query(w,p->room,p->x,p->y,p->z),middle=tr4g_query(w,p->room,center[0],center[1],center[2]);
 if(!floor.valid||floor.floor==TR_NO_HEIGHT)return 0;
 int base=lara&&middle.valid&&middle.floor!=TR_NO_HEIGHT?middle.floor:floor.floor;
 int sx=((f[1]-f[0])*size/192)/4,sz=((f[5]-f[4])*size/192)/4;
 int sn=tr4g_sin(w,p->yaw),cs=tr4g_cos(w,p->yaw);
 for(int row=0;row<4;row++)for(int col=0;col<4;col++){
  int x=-sx-(sx>>1)+col*sx,z=sz+(sz>>1)-row*sz;int32_t *v=vertices[row*4+col];
  v[0]=center[0]+(int)(((int64_t)cs*x+(int64_t)sn*z)>>14);v[2]=center[2]+(int)(((int64_t)cs*z-(int64_t)sn*x)>>14);
  Tr4GQuery q=tr4g_query(w,p->room,v[0],floor.floor,v[2]);int height=q.valid?q.floor:floor.floor;
  if(abs(height-floor.floor)>196)height=floor.floor;
  v[1]=base-16+height-floor.floor;
 }
 return 1;
}
int tr4g_shadow(const Tr4GWorld *w,const Tr4GPlayer *p,int32_t vertices[16][3]){
 return tr4g_actor_shadow(w,p,160,1,vertices);
}
/* ExplodingDeath 43a690 uses the closest stored frame and integer matrices. */
int tr4g_mesh_origins(const Tr4GWorld *w,const Tr4GPlayer *p,const int32_t *bones,int count,int32_t (*positions)[3]){
 if(count<1||count>32)return 0;const int16_t *f=collision_frame(w,p);if(!f)return 0;
 const int16_t *words=f+9;FixedMatrix m=identity(),stack[32];int depth=0;
 rotate(w,&m,p->yaw,1);rotate(w,&m,p->pitch,0);rotate(w,&m,p->roll,2);translate(&m,f[6],f[7],f[8]);
 for(int j=0;j<count;j++){
  if(j){const int32_t *b=bones+(j-1)*4;if(b[0]&1){if(!depth)return 0;m=stack[--depth];}if(b[0]&2){if(depth>=32)return 0;stack[depth++]=m;}if(b[0]&28)return 0;translate(&m,b[1],b[2],b[3]);}
  int angles[3];if(!tr4g_decode_rotation(&words,w->frames+w->nf,angles))return 0;rotate(w,&m,angles[1],1);rotate(w,&m,angles[0],0);rotate(w,&m,angles[2],2);
  positions[j][0]=p->x+(m.m[3]>>14);positions[j][1]=p->y+(m.m[7]>>14);positions[j][2]=p->z+(m.m[11]>>14);
 }return count;
}
int tr4g_dart_touch(const Tr4GWorld *w,const Tr4GDart *dart,const Tr4GPlayer *p,int radius){
 if(w->dart_animation<0||(uint32_t)w->dart_animation>=w->na)return 0;
 Tr4GPlayer d={0};d.x=dart->x;d.y=dart->y;d.z=dart->z;d.yaw=dart->yaw;d.pitch=dart->pitch;d.animation=(int16_t)w->dart_animation;d.frame=w->animations[d.animation].base;
 const int16_t *a=collision_frame(w,&d),*b=collision_frame(w,p);if(!a||!b||d.y+a[3]<=p->y+b[2]||d.y+a[2]>=p->y+b[3])return 0;
 int dx=p->x-d.x,dz=p->z-d.z,sn=tr4g_sin(w,d.yaw),cs=tr4g_cos(w,d.yaw);
 int x=(int32_t)((uint32_t)dx*cs-(uint32_t)dz*sn)>>14,z=(int32_t)((uint32_t)dx*sn+(uint32_t)dz*cs)>>14;
 if(x<a[0]-radius||x>a[1]+radius||z<a[4]-radius||z>a[5]+radius)return 0;
 int32_t ds[15][4],ls[15][4];if(tr4g_collision_spheres(w,&d,1,ds)!=1)return 0;int count=tr4g_collision_spheres(w,p,0,ls);
 if(ds[0][3]<=0)return 0;for(int j=0;j<count;j++)if(ls[j][3]>0){int64_t sx=ls[j][0]-ds[0][0],sy=ls[j][1]-ds[0][1],sz=ls[j][2]-ds[0][2],r=ls[j][3]+ds[0][3];if(sx*sx+sy*sy+sz*sz<r*r)return 1;}
 return 0;
}
int tr4g_object_bounds(const Tr4GWorld *w,const Tr4GPlayer *item,const Tr4GPlayer *p,int radius){ /* 447b00 */
 const int16_t *a=collision_frame(w,item),*b=collision_frame(w,p);if(!a||!b||item->y+a[3]<=p->y+b[2]||item->y+a[2]>=p->y+b[3])return 0;
 int dx=p->x-item->x,dz=p->z-item->z,sn=tr4g_sin(w,item->yaw),cs=tr4g_cos(w,item->yaw);
 int x=(int32_t)((uint32_t)dx*cs-(uint32_t)dz*sn)>>14,z=(int32_t)((uint32_t)dx*sn+(uint32_t)dz*cs)>>14;
 return x>=a[0]-radius&&x<=a[1]+radius&&z>=a[4]-radius&&z<=a[5]+radius;
}
int tr4g_object_spheres(const Tr4GWorld *w,const Tr4GItem *item,int32_t spheres[32][4]){
 if(!w->collision_models||item->object<0||item->object>=465)return 0;const Tr4GCollisionModel *model=&w->collision_models[item->object];int count=model->count;if(count<1||count>32)return 0;
 const Tr4GPlayer *p=&item->pose;const int16_t *f=collision_frame(w,p);if(!f)return 0;
 const int16_t *words=f+9;FixedMatrix m=identity(),stack[32];int depth=0;
 rotate(w,&m,p->yaw,1);rotate(w,&m,p->pitch,0);rotate(w,&m,p->roll,2);translate(&m,f[6],f[7],f[8]);
 for(int j=0;j<count;j++){
  if(j){const int32_t *b=model->bones[j-1];if(b[0]&1){if(!depth)return 0;m=stack[--depth];}if(b[0]&2){if(depth>=32)return 0;stack[depth++]=m;}if(b[0]&28)return 0;translate(&m,b[1],b[2],b[3]);}
  int angles[3];if(!tr4g_decode_rotation(&words,w->frames+w->nf,angles))return 0;rotate(w,&m,angles[1],1);rotate(w,&m,angles[0],0);rotate(w,&m,angles[2],2);
  const int16_t *s=model->spheres[j];FixedMatrix center=m;translate(&center,s[0],s[1],s[2]);spheres[j][0]=p->x+(center.m[3]>>14);spheres[j][1]=p->y+(center.m[7]>>14);spheres[j][2]=p->z+(center.m[11]>>14);spheres[j][3]=s[3];
 }return count;
}
uint32_t tr4g_object_touch(const Tr4GWorld *w,const Tr4GItem *item,const Tr4GPlayer *p){ /* 45fb10 */
 int32_t a[32][4],b[15][4];int na=tr4g_object_spheres(w,item,a),nb=tr4g_collision_spheres(w,p,0,b);uint32_t mask=0;
 for(int j=0;j<na;j++)if(a[j][3]>0)for(int k=0;k<nb;k++)if(b[k][3]>0){int64_t x=a[j][0]-b[k][0],y=a[j][1]-b[k][1],z=a[j][2]-b[k][2],r=a[j][3]+b[k][3];if(x*x+y*y+z*z<r*r){mask|=1u<<j;break;}}
 return mask;
}
static int object_push_bounds(const Tr4GWorld *w,const Tr4GPlayer *item,Tr4GPlayer *p,Tr4GPlayer *old,int radius,int flags,int expand,const int16_t *b){ /* 447750 */
 if(!b)return 0;
 int dx=p->x-item->x,dz=p->z-item->z;if(abs(dx)>4608||abs(dz)>4608)return 0;int sn=tr4g_sin(w,item->yaw),cs=tr4g_cos(w,item->yaw);
 int x=(int32_t)((uint32_t)dx*cs-(uint32_t)dz*sn)>>14,z=(int32_t)((uint32_t)dx*sn+(uint32_t)dz*cs)>>14;
 int margin=expand?radius:0,xmin=b[0]-margin,xmax=b[1]+margin,zmin=b[4]-margin,zmax=b[5]+margin;if(x<=xmin||x>=xmax||z<=zmin||z>=zmax)return 0;
 int left=x-xmin,right=xmax-x,back=z-zmin,front=zmax-z;
 if(left<=right&&left<=front&&left<=back)x=xmin;
 else if(right<=left&&right<=front&&right<=back)x=xmax;
 else if(front<=left&&front<=right&&front<=back)z=zmax;else z=zmin;
 p->x=item->x+((int32_t)((uint32_t)x*cs+(uint32_t)z*sn)>>14);p->z=item->z+((int32_t)((uint32_t)z*cs-(uint32_t)x*sn)>>14);
 int16_t saved=p->move_angle;p->move_angle=(int16_t)-target_angle(w,p->z-old->z,p->x-old->x);Tr4GContact c=contact_radius(w,p,old,762,32512,-384,0,flags,radius);p->move_angle=saved;
 if(c.type){p->x=old->x;p->z=old->z;}else {old->x=p->x;old->y=p->y;old->z=p->z;Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y-10,p->z);if(q.room>=0)p->room=(int16_t)q.room;}
 return 1;
}
int tr4g_object_push(const Tr4GWorld *w,const Tr4GPlayer *item,Tr4GPlayer *p,Tr4GPlayer *old,int radius,int flags,int expand){
 return object_push_bounds(w,item,p,old,radius,flags,expand,collision_frame(w,item));
}
int tr4g_dart_push(const Tr4GWorld *w,const Tr4GDart *dart,Tr4GPlayer *p,Tr4GPlayer *old,int radius,int flags){
 if(w->dart_animation<0||(uint32_t)w->dart_animation>=w->na)return 0;
 Tr4GPlayer d={.x=dart->x,.y=dart->y,.z=dart->z,.yaw=dart->yaw,.animation=(int16_t)w->dart_animation,.frame=w->animations[w->dart_animation].base};return tr4g_object_push(w,&d,p,old,radius,flags,1);
}
static int static_push_enabled(const Tr4GPlayer *old){
 int push_enabled=1;
 switch(old->state){case 8:case 10:case 19:case 30:case 31:case 36:case 37:case 38:case 39:case 40:case 41:case 42:case 43:case 54:case 55:case 56:case 57:case 58:case 59:case 60:case 61:case 67:case 75:case 76:case 77:case 78:case 79:case 89:case 92:case 93:case 94:case 95:case 96:case 97:case 98:case 99:case 100:case 101:case 102:case 103:case 104:case 117:push_enabled=0;break;}
 return push_enabled;
}
/* Original StaticBounds 447be0 / StaticPush 447ce0, before state collision.
   Climbing control states disable pushing; their animation bounds move over
   the lip without the former unconditional whole-body rejection. */
static void static_contact(const Tr4GWorld *w,Tr4GPlayer *p,Tr4GPlayer *old,int radius){
 if(p->health<=0||p->room<0||(uint32_t)p->room>=w->nr||!static_push_enabled(old))return;
 const int16_t *frame=collision_frame(w,p);if(!frame)return;
 int start=p->room;const Tr4GRoom *room=&w->rooms[start];
 for(unsigned r=0;r<=room->nneighbors;r++){
  int id=r?room->neighbors[r-1]:start;if(r&&id==start)continue;
  for(unsigned j=0;j<w->nstatic;j++){
   const Tr4GStatic *a=w->statics+j;if(a->room!=w->rooms[id].variant)continue;
   if(abs(p->x-a->x)>=3072||abs(p->y-a->y)>=3072||abs(p->z-a->z)>=3072)continue;
   if(a->y+a->bounds[3]<=p->y+frame[2]||a->y+a->bounds[2]>=p->y+frame[3])continue;
   int16_t bounds[6];int nonzero=0;for(int k=0;k<6;k++){bounds[k]=(int16_t)a->bounds[k];nonzero|=bounds[k];}if(!nonzero)continue;
   Tr4GPlayer item={.x=a->x,.y=a->y,.z=a->z,.yaw=(int16_t)a->yaw};
   object_push_bounds(w,&item,p,old,radius,0,1,bounds);
  }
 }
}
void tr4g_solid_contact(Tr4GWorld *w,Tr4GPlayer *p,Tr4GPlayer *old,int radius,unsigned input){
 if(p->health<=0||p->room<0||(uint32_t)p->room>=w->nr)return;
 /* Control-state flags before AnimateLara, from the 4ad9c8 dispatch table.
    These actions clear enable_baddie_push before LaraBaddieCollision. */
 int push_enabled=static_push_enabled(old);
 if(!push_enabled&&w->script_level!=3&&w->script_level!=4&&w->script_level!=36&&w->script_level!=37&&w->script_level!=38)return;
 int start_room=p->room;Tr4GRoom *room=&w->rooms[start_room];
 for(uint32_t r=0;r<=room->nneighbors;r++){
  int id=r?room->neighbors[r-1]:start_room;if(r&&id==start_room)continue;
  /* Original room lists prepend placed items, hence descending placement order. */
  for(uint32_t j=w->nitems;j>0;j--){Tr4GItem *i=&w->items[j-1];
   int creature=(w->script_level==3&&(i->object==106||i->object==91))||(w->script_level==4&&(i->object==91||i->object==47))||(w->script_level==36&&(i->object==41||i->object==43||i->object==90||i->object==91))||(w->script_level==37&&(i->object==102||i->object==90))||(w->script_level==38&&i->object==45);
   int scenery=i->object>=427&&i->object<=449;
   int receptacle=i->object>=260&&i->object<=283;
   int lift_switch=i->object==317&&(w->script_level==12||w->script_level==24);
   int lock=i->object>=284&&i->object<=289;
   int scales=i->object==113;
   int pendulum_trap=w->script_level==3&&i->object==134;
   int horus_trap=pendulum_trap||(w->script_level==4&&i->object==136)||(w->script_level==3&&i->object==172)||(w->script_level==36&&i->object==154)||(w->script_level==38&&(i->object==154||i->object==155))||(w->script_level==37&&i->object==135);
   int horus_solid=(w->script_level==36||w->script_level==37||w->script_level==38)&&(i->object==306||i->object==345||i->object==348);
   if(!creature&&!scenery&&!receptacle&&!lift_switch&&!lock&&!scales&&!horus_trap&&!horus_solid&&!(w->script_level==2&&i->object==306))continue;
   if(i->pose.room!=id||i->hidden||i->status==3||(i->flags&0x8000)||abs(p->x-i->pose.x)>=3072||abs(p->y-i->pose.y)>=3072||abs(p->z-i->pose.z)>=3072)continue;
   if(scales){
    if(!tr4g_object_bounds(w,&i->pose,p,radius))continue;
    if((p->animation==400||p->animation==402)&&i->pose.state==1)scale_pour(w,i,p);
    else{
     static const int16_t parts[3][6]={{640,1280,-1280,0,-256,384},{-256,256,-1280,0,-256,384},{-1280,-640,-1280,0,-256,384}};
     for(int k=0;k<3;k++)object_push_bounds(w,&i->pose,p,old,radius,0,0,parts[k]);
    }
    continue;
   }
   if(!push_enabled&&!creature&&!horus_trap)continue;
   if(i->object==348&&((input&TR_ACTION)||p->chosen_item==179||p->animation==424))continue;
   if(i->object==306){int ready=(input&TR_ACTION)&&p->state==2&&p->animation==103&&!p->gun_status&&!i->status&&!(i->flags&0x100)&&i->trigger>=0;if(ready||(p->moving&&p->interaction==(int)j-1)||p->state==40||p->state==41)continue;}
   if(lift_switch&&(i->status||(lift_switch_ready(i,p,(int)j-1,input)&&lift_switch_bounds(w,i,p))))continue;
   if(lock&&keyhole_ready(p,(int)j-1,input))continue;
   if(receptacle){
    if(i->object>=272){if(i->trigger==999)continue;} /* Filled, 458260. */
    else{
     int ready=((input&TR_ACTION)||p->chosen_item!=-1)&&!p->gun_status&&p->state==2&&p->animation==103;
     if(ready||(p->moving&&p->interaction==(int)j-1)||p->state==89||i->trigger>1024)continue;
     if(p->interaction==(int)j-1&&p->state==43&&p->frame==w->animations[134].base+80&&i->aux[0])continue;
    }
   }
   if(!tr4g_object_bounds(w,&i->pose,p,radius))continue;
   if(pendulum_trap){ /* 448840: bounding-box push, not mesh-sphere contact. */
    if(i->aux[3]){int x=p->x,y=p->y,z=p->z;if(tr4g_object_push(w,&i->pose,p,old,radius,0,1)){
     p->health-=i->aux[3];if((x!=p->x||y!=p->y||z!=p->z)&&tr4g_trigger_active(i))for(int k=0;k<5;k++)guide_random(w);
    }if(!push_enabled){p->x=x;p->y=y;p->z=z;}}continue;
   }
   uint32_t touch=tr4g_object_touch(w,i,p);
   if(horus_trap){
    i->touch_bits|=touch;
    if(touch&&(i->object==135||i->object==136||i->object==172)){
     if(i->aux[2])touch&=~1u; /* 448629: delay disables the root contact sphere. */
     int32_t spheres[32][4];Tr4GPlayer pose=i->pose;i->pose.yaw=0;
     int count=tr4g_object_spheres(w,i,spheres);i->pose.yaw=pose.yaw;
     for(int k=0;k<count;k++)if(touch&(1u<<k)){
      int x=spheres[k][0]-pose.x,z=spheres[k][2]-pose.z,r=spheres[k][3];
      int16_t face[6]={(int16_t)(x-r),(int16_t)(x+r),0,0,(int16_t)(z-r),(int16_t)(z+r)};
      int px=p->x,py=p->y,pz=p->z;
      int harmful=!!(((uint16_t)i->aux[0]|((uint32_t)(uint16_t)i->aux[1]<<16))&(1u<<k));
      if(object_push_bounds(w,&pose,p,old,radius,0,1,face)&&harmful){
       p->health-=i->aux[3];
       if((p->x!=px||p->y!=py||p->z!=pz)&&tr4g_trigger_active(i))for(int n=0;n<5;n++)guide_random(w);
      }
      if(!push_enabled&&harmful){p->x=px;p->y=py;p->z=pz;}
     }
    }else if(touch&&i->object==155&&i->pose.frame-w->animations[i->pose.animation].base<=8){
     i->pose.frame+=2;p->health=0;p->state=p->goal=8;p->animation=138;p->frame=w->animations[138].base+50;p->speed=p->fall=0;
     for(int k=0;k<12;k++)guide_random(w);
    }else if(touch&&(i->object==155||push_enabled))tr4g_object_push(w,&i->pose,p,old,radius,0,1);
    continue;
   }
   if(creature)i->touch_bits=touch;
   if(touch&&push_enabled&&(!creature||p->water_status!=1))tr4g_object_push(w,&i->pose,p,old,radius,0,!creature);
  }
 }
}
#include "../player/tr4_rope.h"
#include "../effects/tr4_debris.h"
#include "../audio/tr4_sound.h"
#include "../camera/tr4_camera_script.h"
#include "tr4_hub.h"
#include "../save/tr4_save.h"
#include "../media/tr4_runtime_cutscene.h"
#include "../camera/tr4_flyby.h"



#include "../player/tr4_runtime_hair.h"
