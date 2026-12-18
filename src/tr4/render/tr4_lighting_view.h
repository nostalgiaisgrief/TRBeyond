/* Shared original room/object lighting; state advances at simulation rate. */
#include "../ui/tr4_title_lighting.h"
#include "tr4_object_lighting.h"
#include "tr4_fog.h"
typedef struct {uint32_t ambient,count;Tr4RoomLight lights[32];} LightRoom;
typedef struct {int room,count,old_count;int32_t sample[3];Tr4Ambient ambient;Tr4ObjectLight lights[32],old[32];} ObjectLighting;
static LightRoom *light_rooms;static ObjectLighting *object_lights;static float lighting_view[16];
typedef struct {float position[3],radius;int density;} FogBulb;
static FogBulb fog_bulbs[20];static unsigned fog_count;
static GLfloat water_tables[21][64][4],water_wibble[32];static unsigned char *water_rooms;
static void load_water(void){
 FILE *f=fopen(level_asset_path("water.bv4"),"rb");if(!f)fail("Missing original water tables");char magic[4];unsigned count;unsigned char data[21*256];read_exact(f,magic,4);read_exact(f,data,sizeof data);read_exact(f,water_wibble,sizeof water_wibble);read_exact(f,&count,4);if(memcmp(magic,"T4W1",4)||count!=nr)fail("Invalid water cache");
 free(water_rooms);water_rooms=allocate(nr);read_exact(f,water_rooms,nr);if(fgetc(f)!=EOF)fail("Unexpected water cache data");fclose(f);
 for(unsigned j=0;j<nr;j++)if(water_rooms[j]>=21)fail("Invalid water table index");
 for(int t=0;t<21;t++)for(int i=0;i<64;i++)for(int c=0;c<4;c++)water_tables[t][i][c]=c<2?(float)(int8_t)data[t*256+i*4+c]:(float)data[t*256+i*4+c];
}
static void submit_water(unsigned room){
 static const GLfloat zero[64][4]={{0}};
 GLfloat view[4]={(float)width,(float)height,(float)((player.ticks*4)&255),current>=0&&(unsigned)current<nr&&(world.rooms[current].flags&1)?1.f:0.f};
 if(capture&&(test_inventory&256)){view[3]=0;tr4_uniform_vector(tr4_water_view,1,view);tr4_uniform_vector(tr4_water_table,64,&zero[0][0]);return;}
 tr4_uniform_vector(tr4_water_view,1,view);tr4_uniform_vector(tr4_water_wibble,8,water_wibble);tr4_uniform_vector(tr4_water_table,64,&water_tables[water_rooms[room]][0][0]);
}
static void submit_fog(void){
 unsigned order[20];float distance[20],positions[20][4];
 int32_t matrix[12]={0};for(int r=0;r<3;r++)for(int c=0;c<3;c++)matrix[r*4+c]=(int32_t)lrintf(lighting_view[c*4+r]*16384.f*(r?-1:1)*(c==1?-1:1));
 int clip[4]={0,width-1,0,height-1},focal=(int)(height/(2*tanf(camera_fov*(float)(PI/360))));
 for(unsigned i=0;i<fog_count;i++){
  const FogBulb *b=fog_bulbs+i;float p[3]={b->position[0]/1024.f,-b->position[1]/1024.f,b->position[2]/1024.f};
  for(int j=0;j<3;j++)positions[i][j]=(lighting_view[j]*p[0]+lighting_view[j+4]*p[1]+lighting_view[j+8]*p[2]+lighting_view[j+12])*1024.f*(j?-1:1);
  positions[i][3]=b->radius;distance[i]=0;for(int j=0;j<3;j++){float d=b->position[j]-camera[j]*1024.f*(j==1?-1:1);distance[i]+=d*d;}
  unsigned at=i;while(at&&distance[order[at-1]]>distance[i]){order[at]=order[at-1];at--;}order[at]=i;
 }
 GLfloat bulbs[5][4],density[5][4];int count=0;
 for(unsigned i=0;i<fog_count&&count<5;i++){
  unsigned n=order[i];const float *p=positions[n];float radius=p[3];
  int16_t box[6];for(int j=0;j<3;j++){float d=fog_bulbs[n].position[j]-camera[j]*1024.f*(j==1?-1:1);box[j*2]=(int16_t)(int)(d+radius);box[j*2+1]=(int16_t)(int)(d-radius);}
  if(distance[n]>419430400.f||!tr4g_fog_bounds(box,matrix,32*16384,20480*16384,focal,width,height,clip))continue;
  memcpy(bulbs[count],p,16);density[count][0]=(float)fog_bulbs[n].density;density[count][1]=density[count][2]=density[count][3]=0;count++;
 }
 if(capture&&(test_inventory&16))count=0;
 tr4_use_program(tr4_light_program);tr4_uniform_int(tr4_fog_count,count);
 if(count){tr4_uniform_vector(tr4_fog_bulbs,count,&bulbs[0][0]);tr4_uniform_vector(tr4_fog_density,count,&density[0][0]);}
}
static void close_game_lighting(void){free(light_rooms);light_rooms=NULL;free(object_lights);object_lights=NULL;free(water_rooms);water_rooms=NULL;}
static void load_game_lighting(void){
 close_game_lighting();fog_count=0;FILE *f=fopen(level_asset_path("lighting.bv4"),"rb");if(!f)fail("Missing gameplay lighting");
 load_water();
 char magic[4];uint32_t count;read_exact(f,magic,4);read_exact(f,&count,4);if(memcmp(magic,"T4L2",4)||count!=nr)fail("Invalid gameplay lighting");
 light_rooms=allocate(nr*sizeof *light_rooms);object_lights=allocate((world.nitems+1)*sizeof *object_lights);
 for(unsigned i=0;i<nr;i++){
  LightRoom *r=light_rooms+i;uint32_t fog;read_exact(f,r,8);read_exact(f,&fog,4);if(r->count>32||fog>32)fail("Invalid room light count");
  read_exact(f,r->lights,r->count*sizeof *r->lights);
  unsigned char record[46];for(unsigned j=0;j<fog;j++){
   read_exact(f,record,sizeof record);if(fog_count<20){FogBulb *b=fog_bulbs+fog_count++;int32_t xyz[3];memcpy(xyz,record,12);for(int k=0;k<3;k++)b->position[k]=(float)xyz[k];memcpy(&b->radius,record+22,4);b->density=record[12];}
  }
 }
 if(fgetc(f)!=EOF)fail("Unexpected gameplay lighting data");fclose(f);
 for(unsigned i=0;i<=world.nitems;i++){object_lights[i].room=-1;object_lights[i].ambient.remaining=-1;}
}
static void tick_game_lighting(void){
 for(unsigned i=0;i<=world.nitems;i++){
  ObjectLighting *s=object_lights+i;const Tr4GPlayer *p=i==world.nitems?&player:&world.items[i].pose;
  int room=p->room;if(room<0||(unsigned)room>=nr)continue;
  if(!tr4g_light_sample(&world,p,i==world.nitems,s->sample)){s->sample[0]=p->x;s->sample[1]=p->y;s->sample[2]=p->z;}
  room=world.rooms[room].variant;
  if(s->room!=room){memcpy(s->old,s->lights,sizeof s->old);s->old_count=s->count;tr4_object_light_leave(s->old,s->old_count);s->room=room;s->count=(int)light_rooms[room].count;for(int j=0;j<s->count;j++)tr4_object_light_init(s->lights+j,light_rooms[room].lights+j);}
  Tr4GQuery q=tr4g_query(&world,p->room,s->sample[0],s->sample[1],s->sample[2]);int ambient_room=q.valid?world.rooms[q.room].variant:room;
  tr4_ambient_update(&s->ambient,light_rooms[ambient_room].ambient);
  tr4_object_light_update(s->lights,s->count,s->sample);tr4_object_light_fade(s->old,s->old_count);
 }
}
static void use_game_lighting(unsigned index,int object){
 const ObjectLighting *s=object_lights+index;
 GLfloat positions[64][4],colors[64][4],directions[64][4];int count=0;uint32_t ambient=s->ambient.color;
 for(int group=0;group<2;group++){
  const Tr4ObjectLight *list=group?s->old:s->lights;int n=group?s->old_count:s->count;
  for(int i=0;i<n;i++){
   const Tr4ObjectLight *l=list+i;if(!l->active)continue;
   ambient=tr4_object_light_ambient(ambient,l,object);if(l->kind==3)continue;
   float p[3]={l->relative[0]/1024.f,-l->relative[1]/1024.f,l->relative[2]/1024.f};
   float d[3]={l->axis[0]/16384.f,-l->axis[1]/16384.f,l->axis[2]/16384.f};
   for(int j=0;j<3;j++){positions[count][j]=lighting_view[j]*p[0]+lighting_view[j+4]*p[1]+lighting_view[j+8]*p[2];directions[count][j]=lighting_view[j]*d[0]+lighting_view[j+4]*d[1]+lighting_view[j+8]*d[2];colors[count][j]=l->color[j];}
   positions[count][3]=(l->kind==2?l->cutoff:l->outer)/1024.f;colors[count][3]=(float)l->kind;directions[count][3]=cosf(l->phi*.5f);count++;
  }
 }
 GLfloat color[4]={((ambient>>16)&255)/255.f,((ambient>>8)&255)/255.f,(ambient&255)/255.f,1};
 tr4_use_program(tr4_light_program);tr4_uniform_int(tr4_object_mode,1);tr4_uniform_int(tr4_object_count,count);tr4_uniform_int(tr4_lara_mode,object==0);tr4_uniform_int(tr4_seam_mode,0);tr4_uniform_vector(tr4_object_ambient,1,color);
 GLfloat sample[4];for(int j=0;j<3;j++)sample[j]=(lighting_view[j]*s->sample[0]-lighting_view[j+4]*s->sample[1]+lighting_view[j+8]*s->sample[2])/1024.f+lighting_view[j+12];sample[3]=1;tr4_uniform_vector(tr4_object_sample,1,sample);
 if(count){tr4_uniform_vector(tr4_object_positions,count,&positions[0][0]);tr4_uniform_vector(tr4_object_colors,count,&colors[0][0]);tr4_uniform_vector(tr4_object_directions,count,&directions[0][0]);}
}
