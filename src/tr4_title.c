#include <windows.h>
#include <mmsystem.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "tr4_title.h"
#include "tr4_angkor.h"
#include "tr4_runtime.h"
#include "tr4_fog.h"
#include "tr4_options.h"
#include "tr4_input.h"
#include "tr4_title_sequence.h"
#include "tr4_fire.h"
#include "tr4_blood.h"
#include "tr4_object_lighting.h"
#include "tr4_title_pose.h"
#include "tr4_hair.h"
#include "ring.h"
#include "new_game_options.h"
#define TR4_PI 3.14159265358979323846
#include "tr4_title_lighting.h"
typedef struct {float u,v;int16_t w,h,y;uint8_t top,bottom;} Glyph;
typedef struct {uint32_t page,attr;float v[36];} Triangle;
typedef struct {unsigned count;int32_t bones[31][4];GLuint meshes[32];} Model;
static char root[MAX_PATH];
static GLuint logo,font,scene,*pages;
static unsigned page_count;
static Glyph glyphs[94];
static char labels[4][128];
static Tr4FlyRecord records[256];
static uint32_t events[256];
static Tr4TitleSequence sequence;
static Tr4Geometry geometry;
static Model models[465];
typedef struct {int32_t object,x,y,z,yaw,flags,count,frames,loop;int frame,active;int16_t *poses;} TitleItem;
static TitleItem items[32];
static uint32_t item_count,activations[256];
static uint8_t *archive;
static int audio_open,quit_requested,loaded;
static int menu_selection,new_game_requested,gameplay_available;
static int menu_page,menu_slot,load_requested=-1;
enum {TR4_CAMPAIGN=4,TR4_MODE,TR4_GAMEPLAY,TR4_LEVEL};
static int new_game_level_row;
static int option_row,control_row,control_wait;
static unsigned char title_keys[256],title_key_age[6];
int tr4_title_control_key(unsigned scan){if(!control_wait)return 0;control_wait=0;if(scan!=1)tr4_options_bind(control_row,scan);return 1;}
void tr4_title_key(unsigned scan,int down){
 if(scan>=256){memset(title_keys,0,sizeof title_keys);memset(title_key_age,0,sizeof title_key_age);return;}
 if(down&&!title_keys[scan]&&tr4_title_control_key(scan)){tr4_title_key(256,0);return;}title_keys[scan]=(unsigned char)down;
}
static unsigned title_keyboard(void){
 unsigned input=tr4g_bound_input(title_keys,tr4_options.scan),buttons=0;
 const unsigned bits[]={1,2,4,8,0x100000,256},output[]={16,32,TOMB_RING_LEFT,TOMB_RING_RIGHT,TOMB_RING_SELECT,TOMB_RING_BACK};
 for(int i=0;i<6;i++){if(!(input&bits[i]))title_key_age[i]=0;else{if(!title_key_age[i]||(i<4&&title_key_age[i]>=9))buttons|=output[i];if(title_key_age[i]<9)title_key_age[i]++;}}
 return buttons;
}
static int test_save_paths;
static char *game_strings[358];
static uint16_t game_levels[64][3];static uint32_t game_level_count;
static void title_save_path(char path[MAX_PATH],int slot){if(test_save_paths)snprintf(path,MAX_PATH,"%s/build/tr4-title-test-%d.sav",root,slot);else snprintf(path,MAX_PATH,"%s/saves/TR4/savegame.%d",root,slot);}
static int title_saved_level(int slot){char path[MAX_PATH];title_save_path(path,slot);return tr4g_saved_level(path);}
static unsigned volume,menu_ticks;
typedef struct {uint32_t page;float uv[4];} EffectSprite;
typedef struct {int32_t index,object,room,x,y,z,yaw,trigger;int red,green,radius;} Emitter;
static EffectSprite *sprites;
static uint32_t sprite_count,emitter_count;
static int32_t fire_sprite;
static int16_t fire_trig[8192];
static Emitter emitters[32];
static Tr4Fire fire;
static Tr4Blood blood;
static uint32_t draw_random;
typedef struct {uint32_t ambient,count;Tr4RoomLight lights[32];} LightRoom;
typedef struct {int room,count,old_count;int32_t sample[3];Tr4Ambient ambient;Tr4ObjectLight lights[32],old[32];} ObjectLighting;
static LightRoom *light_rooms;
static uint32_t light_room_count;
static ObjectLighting item_lighting[32],actor_lighting[465];
static int32_t *item_centers[32],item_rooms[32];
static float lighting_view[16];
typedef struct {uint32_t bone,center;float position[3],uv[2],normal[3];} LaraSeamVertex;
typedef struct {uint32_t page,attr;LaraSeamVertex vertices[3];} LaraSeamTriangle;
static LaraSeamTriangle *lara_seams[15];
static uint32_t lara_seam_count[15];
static unsigned lara_drawn_mask;
typedef struct {uint32_t page,attr,index[3];float uv[6];} HairTriangle;
typedef struct {uint32_t count,triangles;float vertices[13][6];HairTriangle *faces;} HairMesh;
static Tr4Hair hair;
static Tr4HairData hair_data;
static HairMesh hair_meshes[6];
static float hair_head[4][6];
static uint8_t hair_root_map[4],hair_rotation_maps[48];
static unsigned hair_drawn_mask;
static FILE *open_asset(const char *name){char path[MAX_PATH];snprintf(path,sizeof path,"%s/Source/TR4/PC/%s",root,name);return fopen(path,"rb");}
static int read_data(FILE *f,void *p,size_t n){return fread(p,1,n,f)==n;}
static GLuint texture(uint8_t *p,int w,int h,int bgra){
 if(bgra)for(int i=0;i<w*h*4;i+=4){uint8_t t=p[i];p[i]=p[i+2];p[i+2]=t;}
 GLuint id=0;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,p);return id;
}
int tr4_title_available(const char *base){
 snprintf(root,sizeof root,"%s",base);
 const char *required[]={"CACHE/menu.bin","CACHE/title.bin","CACHE/flybys.bin","CACHE/events.bin","CACHE/cutscenes.bin","CACHE/models.bin","CACHE/items.bin","CACHE/activations.bin","CACHE/effects.bin","CACHE/geometry.bin","CACHE/lighting.bin","CACHE/lara.bin","CACHE/hair.bin","AUDIO/039_TR~1.WAV"};
 for(unsigned i=0;i<sizeof required/sizeof *required;i++){FILE *f=open_asset(required[i]);if(!f)return 0;fclose(f);}return 1;
}
static int load_menu(void){
 FILE *f=open_asset("CACHE/menu.bin");if(!f)return 0;
 uint8_t *pixels=malloc(512*256*4);char magic[4];float unused[8];int ok=0;
 if(!pixels || !read_data(f,magic,4) || memcmp(magic,"T4M2",4) || !read_data(f,unused,sizeof unused) || !read_data(f,&volume,4) || volume>100)goto done;
 if(!read_data(f,pixels,512*256*4))goto done;logo=texture(pixels,512,256,0);
 if(!read_data(f,pixels,262144))goto done;font=texture(pixels,256,256,1);
 if(!read_data(f,glyphs,sizeof glyphs))goto done;
 for(int i=0;i<94;i++)if(!isfinite(glyphs[i].u)||!isfinite(glyphs[i].v)||glyphs[i].w<0||glyphs[i].w>64||glyphs[i].h<0||glyphs[i].h>64)goto done;
 for(int i=0;i<4;i++){uint16_t n;if(!read_data(f,&n,2)||n>=sizeof labels[i]||!read_data(f,labels[i],n))goto done;labels[i][n]=0;}
 ok=fgetc(f)==EOF && glGetError()==GL_NO_ERROR;
done:free(pixels);fclose(f);return ok;
}
static int load_game_labels(void){
 FILE *f=open_asset("LEVELS/ANGKOR1/NATIVE/menu.bv4");if(!f)return !gameplay_available;
 char magic[4];int ok=0;if(!read_data(f,magic,4)||memcmp(magic,"MN44",4)||fseek(f,32+8+512*256*4+262144+sizeof glyphs,SEEK_CUR))goto done;
 for(int j=0;j<358;j++){uint16_t n;if(!read_data(f,&n,2)||n>4096)goto done;game_strings[j]=calloc((size_t)n+1,1);if(!game_strings[j]||!read_data(f,game_strings[j],n))goto done;}
 if(!read_data(f,&game_level_count,4)||game_level_count>64||!read_data(f,game_levels,game_level_count*6))goto done;
 for(unsigned j=0;j<game_level_count;j++)if(game_levels[j][1]>=358)goto done;
 ok=1;
done:fclose(f);return ok;
}
static float text_width(const char *s){float w=0;for(;*s;s++){unsigned c=(uint8_t)*s;w+=c>=33&&c<=126?glyphs[c-33].w*1.25f:8;}return w;}
static void text_draw(float x,float y,const char *s,int selected,int enabled){
 x-=text_width(s)*.5f;glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,font);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 unsigned phase=(menu_ticks+1)&31;float pulse=(phase<16?phase:32-phase)/16.f;
 float brightness=enabled?(selected?pulse:1.f):.35f;
 for(;*s;s++){
  unsigned c=(uint8_t)*s;if(c<33||c>126){x+=8;continue;}Glyph g=glyphs[c-33];float y0=y+g.y*2.f,gw=g.w*1.25f,gh=g.h*2.f;
  glBegin(GL_QUADS);glColor3f(brightness,brightness,brightness);
  glTexCoord2f(g.u,g.v);glVertex2f(x,y0);glTexCoord2f(g.u+g.w/256.f,g.v);glVertex2f(x+gw,y0);
  glColor3f(brightness,brightness,brightness);
  glTexCoord2f(g.u+g.w/256.f,g.v+g.h/256.f);glVertex2f(x+gw,y0+gh);glTexCoord2f(g.u,g.v+g.h/256.f);glVertex2f(x,y0+gh);glEnd();x+=gw;
 }
 glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);
}
static void overlay(int w,int h){
 float scale=fminf(w/640.f,h/480.f);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,w,h,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glTranslatef((w-640*scale)*.5f,(h-480*scale)*.5f,0);glScalef(scale,scale,1);
}
static void draw_selector(int current,unsigned available,int w,int h){
 const char *names[]={"Tomb Raider","Tomb Raider II","Tomb Raider III","Tomb Raider: The Last Revelation","Tomb Raider Chronicles","Quit"};
 glViewport(0,0,w,h);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glDisable(GL_DEPTH_TEST);glDisable(GL_ALPHA_TEST);overlay(w,h);
 text_draw(320,145,"Select Game",1,1);
 for(int i=0;i<6;i++)text_draw(320,205+i*26,names[i],i==current,i==5||(available&(1u<<i)));
}
int tr4_title_style(TombLauncherStyle *style){
 if(!load_menu()){tr4_title_end();return 0;}memset(style,0,sizeof *style);style->draw_selector=draw_selector;style->vr_menu_threshold=.672;return 1;
}
void tr4_title_close(TombLauncherStyle *style){tr4_title_end();memset(style,0,sizeof *style);}
static int triangles(FILE *f,unsigned count){
 if(count>1000000)return 0;
 for(unsigned k=0;k<count;k++){
  Triangle t;if(!read_data(f,&t,sizeof t)||t.page>=page_count||t.attr>3)return 0;
  for(unsigned j=0;j<36;j++)if(!isfinite(t.v[j]))return 0;
  glBindTexture(GL_TEXTURE_2D,pages[t.page]);
  if(t.attr){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,t.attr==2?GL_ONE:GL_ONE_MINUS_SRC_ALPHA);}else glDisable(GL_BLEND);
  glBegin(GL_TRIANGLES);for(int v=0;v<3;v++){float *p=t.v+v*12;glColor3f(p[5],p[6],p[7]);glNormal3fv(p+8);glTexCoord3f(p[3],p[4],p[11]);glVertex3fv(p);}glEnd();
 }return 1;
}
static int load_scene(void){
 FILE *f=open_asset("CACHE/title.bin");if(!f)return 0;
 char magic[4];uint32_t header[4];float start[4];uint8_t *pixels=NULL;int ok=0;
 if(!read_data(f,magic,4)||memcmp(magic,"BV41",4)||!read_data(f,header,sizeof header)||!read_data(f,start,sizeof start)||!header[0]||header[0]>256||header[1]>1024||header[2])goto done;
 page_count=header[0];pages=calloc(page_count,sizeof *pages);pixels=malloc(262144);if(!pages||!pixels)goto done;
 for(unsigned i=0;i<page_count;i++){if(!read_data(f,pixels,262144))goto done;pages[i]=texture(pixels,256,256,1);}
 scene=glGenLists(1);if(!scene)goto done;glNewList(scene,GL_COMPILE);
 for(unsigned i=0;i<header[1];i++){
  float bounds[6];int32_t alt;uint32_t portals,count;
  if(!read_data(f,bounds,sizeof bounds)||!read_data(f,&alt,4)||!read_data(f,&portals,4)||!read_data(f,&count,4)||portals||!triangles(f,count)){glEndList();goto done;}
 }
 glEndList();ok=fgetc(f)==EOF;
done:free(pixels);fclose(f);return ok;
}
static int load_models(void){
 FILE *f=open_asset("CACHE/models.bin");if(!f)return 0;char magic[4];uint32_t count;int ok=0;
 if(!read_data(f,magic,4)||memcmp(magic,"IT42",4)||!read_data(f,&count,4)||count>465)goto done;
 for(unsigned i=0;i<count;i++){
  uint32_t id,n;if(!read_data(f,&id,4)||id>=465||!read_data(f,&n,4)||!n||n>32||models[id].count)goto done;
  Model *m=models+id;m->count=n;if(!read_data(f,m->bones,(n-1)*16))goto done;
  for(unsigned j=0;j<n;j++){
   uint32_t nt;if(!read_data(f,&nt,4))goto done;
   m->meshes[j]=glGenLists(1);if(!m->meshes[j])goto done;glNewList(m->meshes[j],GL_COMPILE);
   if(!triangles(f,nt)){glEndList();goto done;}glEndList();
  }
 }ok=fgetc(f)==EOF;
done:fclose(f);return ok;
}
static int load_sequence(void){
 FILE *f=open_asset("CACHE/flybys.bin");if(!f)return 0;uint32_t count;
 int ok=read_data(f,&count,4)&&count>=3&&count<=256&&read_data(f,records,count*sizeof *records)&&fgetc(f)==EOF;fclose(f);if(!ok)return 0;
 for(unsigned i=0;i<count;i++)if(records[i].speed<=0||records[i].speed>6553||(records[i].flags&~0x4001))return 0;
 f=open_asset("CACHE/events.bin");if(!f)return 0;ok=read_data(f,events,count*4)&&fgetc(f)==EOF;fclose(f);if(!ok)return 0;
 f=open_asset("CACHE/activations.bin");if(!f)return 0;ok=read_data(f,activations,count*4)&&fgetc(f)==EOF;fclose(f);if(!ok)return 0;
 for(unsigned i=0;i<count;i++)if(events[i]&&(events[i]<28||events[i]>30))return 0;
 f=open_asset("CACHE/cutscenes.bin");if(!f)return 0;
 if(fseek(f,0,SEEK_END)){fclose(f);return 0;}long bytes=ftell(f);rewind(f);
 if(bytes<=0||bytes>8000000){fclose(f);return 0;}archive=malloc((size_t)bytes);
 ok=archive&&read_data(f,archive,(size_t)bytes);fclose(f);if(!ok)return 0;
 memset(&sequence,0,sizeof sequence);sequence.records=records;sequence.events=events;sequence.count=(int)count;sequence.archive=archive;sequence.archive_bytes=(size_t)bytes;
 f=open_asset("CACHE/geometry.bin");if(!f)return 0;ok=tr4_geo_load(&geometry,f);fclose(f);if(!ok)return 0;
 sequence.geometry=&geometry;sequence.anchor=(Tr4CameraPoint){geometry.start[0],geometry.start[1],geometry.start[2],geometry.start[3]};sequence.anchor_yaw=geometry.start[4];
 if(!tr4_camera_start(&sequence.camera,records,(int)count,1))return 0;
 tr4_sequence_tick(&sequence);return !sequence.failed;
}
static int load_lara(void){
 FILE *f=open_asset("CACHE/lara.bin");if(!f)return 0;int ok=0;char magic[4];
 if(models[0].count!=15||!read_data(f,magic,4)||memcmp(magic,"T4J1",4))goto done;
 for(unsigned i=1;i<15;i++){
  uint32_t count;if(!read_data(f,&count,4)||count>10000)goto done;
  lara_seam_count[i]=count;lara_seams[i]=calloc(count,sizeof **lara_seams);
  if(count&&(!lara_seams[i]||!read_data(f,lara_seams[i],count*sizeof **lara_seams)))goto done;
  for(unsigned j=0;j<count;j++){
   LaraSeamTriangle *t=lara_seams[i]+j;if(t->page>=page_count||t->attr>3)goto done;
   for(int k=0;k<3;k++){LaraSeamVertex *v=t->vertices+k;if(v->bone>=15||v->center>1)goto done;for(int a=0;a<3;a++)if(!isfinite(v->position[a])||!isfinite(v->normal[a]))goto done;for(int a=0;a<2;a++)if(!isfinite(v->uv[a]))goto done;}
  }
 }ok=fgetc(f)==EOF;
done:fclose(f);return ok;
}
static int load_hair(void){
 FILE *f=open_asset("CACHE/hair.bin");if(!f)return 0;int ok=0;char magic[4];
 if(!read_data(f,magic,4)||memcmp(magic,"T4H1",4)||!read_data(f,&hair_data,196)||!read_data(f,hair_data.atan,4098)||!read_data(f,hair_head,sizeof hair_head)||!read_data(f,hair_root_map,4)||!read_data(f,hair_rotation_maps,48))goto done;
 for(int i=0;i<4;i++){if(hair_root_map[i]>3)goto done;for(int j=0;j<6;j++)if(!isfinite(hair_head[i][j]))goto done;for(int j=0;j<4;j++)if(hair_rotation_maps[i*12+j]<4||hair_rotation_maps[i*12+j]>7)goto done;}
 for(int i=0;i<6;i++){
  HairMesh *m=hair_meshes+i;if(!read_data(f,&m->count,4)||m->count!=(i==5?13:8)||!read_data(f,m->vertices,m->count*24)||!read_data(f,&m->triangles,4)||m->triangles>1000)goto done;
  for(unsigned j=0;j<m->count;j++)for(int k=0;k<6;k++)if(!isfinite(m->vertices[j][k]))goto done;
  m->faces=calloc(m->triangles,sizeof *m->faces);if(!m->faces||!read_data(f,m->faces,m->triangles*sizeof *m->faces))goto done;
  for(unsigned j=0;j<m->triangles;j++){HairTriangle *t=m->faces+j;if(t->page>=page_count||t->attr>3)goto done;for(int k=0;k<3;k++)if(t->index[k]>=m->count||!isfinite(t->uv[k*2])||!isfinite(t->uv[k*2+1]))goto done;}
 }ok=fgetc(f)==EOF;
done:fclose(f);return ok;
}
static int load_items(void){
 FILE *f=open_asset("CACHE/items.bin");if(!f)return 0;int ok=0;
 if(!read_data(f,&item_count,4)||item_count>32)goto done;
 for(unsigned i=0;i<item_count;i++){
  TitleItem *it=items+i;if(!read_data(f,it,9*4)||it->object<0||it->object>=465||it->count<0||it->count>32||it->frames<0||it->frames>10000)goto done;
  it->active=(it->flags&0x3e00)==0x3e00;
  if(!it->count)continue;
  if(!it->frames||it->loop<0||it->loop>=it->frames||models[it->object].count!=(unsigned)it->count)goto done;
  size_t bytes=(size_t)it->frames*(it->count+1)*6;it->poses=malloc(bytes);if(!it->poses||!read_data(f,it->poses,bytes))goto done;
  it->active=(it->flags&0x3e00)==0x3e00;
 }ok=fgetc(f)==EOF;
done:fclose(f);return ok;
}
static int load_effects(void){
 FILE *f=open_asset("CACHE/effects.bin");if(!f)return 0;char magic[4];int ok=0;
 if(!read_data(f,magic,4)||memcmp(magic,"T4E1",4)||!read_data(f,&sprite_count,4)||sprite_count>65536||!read_data(f,&fire_sprite,4)||fire_sprite<0||(unsigned)fire_sprite+2>=sprite_count)goto done;
 sprites=calloc(sprite_count,sizeof *sprites);if(!sprites||!read_data(f,sprites,sprite_count*sizeof *sprites))goto done;
 for(unsigned i=0;i<sprite_count;i++){if(sprites[i].page>=page_count)goto done;for(int k=0;k<4;k++)if(!isfinite(sprites[i].uv[k]))goto done;}
 memset(&fire,0,sizeof fire);fire.fire_cursor=1;
 if(!read_data(f,fire_trig,sizeof fire_trig)||!read_data(f,&fire.random,4)||!read_data(f,&emitter_count,4)||emitter_count>32)goto done;
 for(unsigned i=0;i<emitter_count;i++){
  Emitter *e=emitters+i;if(!read_data(f,e,8*4)||e->index<0||(unsigned)e->index>=item_count||(e->object!=143&&e->object!=144)||e->trigger)goto done;
  /* InitializeFlameEmitter2 453170, original trigger-zero variant. */
  if(e->object==144){e->y-=64;if(e->yaw==0)e->z+=256;else if(e->yaw==-32768)e->z-=256;else if(e->yaw==16384)e->x+=256;else if(e->yaw==-16384)e->x-=256;}
 }ok=fgetc(f)==EOF;
done:fclose(f);return ok;
}
static void effects_tick(void){
 /* Initial active-item list is in reverse level order (4540c0).
    Both title emitter variants are active from load and remain so. */
 for(int i=(int)emitter_count-1;i>=0;i--){Emitter *e=emitters+i;if(!items[e->index].active)continue;
  tr4_fire_light(&fire,e->object,&e->red,&e->green,&e->radius);
 }
}
static int load_object_lighting(void){
 FILE *f=open_asset("CACHE/lighting.bin");if(!f)return 0;int ok=0;char magic[4];uint32_t count;
 if(!read_data(f,magic,4)||memcmp(magic,"T4L1",4)||!read_data(f,&light_room_count,4)||light_room_count!=geometry.nr)goto done;
 light_rooms=calloc(light_room_count,sizeof *light_rooms);if(!light_rooms)goto done;
 for(unsigned i=0;i<light_room_count;i++){
  LightRoom *r=light_rooms+i;if(!read_data(f,r,8)||r->count>32||!read_data(f,r->lights,r->count*sizeof *r->lights))goto done;
  for(unsigned j=0;j<r->count;j++)if(r->lights[j].kind>3)goto done;
 }
 if(!read_data(f,&count,4)||count!=item_count)goto done;
 for(unsigned i=0;i<count;i++){
  int32_t header[3];if(!read_data(f,header,12)||header[0]<0||(unsigned)header[0]>=light_room_count||header[2]!=items[i].frames||(items[i].frames&&header[1]!=-1))goto done;
  item_rooms[i]=header[0];size_t bytes=(size_t)header[2]*12;
  if(bytes){item_centers[i]=malloc(bytes);if(!item_centers[i]||!read_data(f,item_centers[i],bytes))goto done;}
 }
 for(unsigned i=0;i<32;i++){item_lighting[i].room=-1;item_lighting[i].ambient.remaining=-1;}
 for(unsigned i=0;i<465;i++){actor_lighting[i].room=-1;actor_lighting[i].ambient.remaining=-1;}
 ok=fgetc(f)==EOF;
done:fclose(f);return ok;
}
static void update_object_light(ObjectLighting *s,int room,const int32_t position[3],int cutscene){
 memcpy(s->sample,position,sizeof s->sample);
 if(room<0||(unsigned)room>=light_room_count){sequence.failed=1;return;}
 if(s->room!=room){
  memcpy(s->old,s->lights,sizeof s->old);s->old_count=s->count;tr4_object_light_leave(s->old,s->old_count);
  s->room=room;s->count=(int)light_rooms[room].count;
  for(int i=0;i<s->count;i++)tr4_object_light_init(s->lights+i,light_rooms[room].lights+i);
 }
 Tr4GeoQuery q=tr4_geo_query(&geometry,room,position[0],position[1],position[2]);
 int ambient_room=q.valid?q.room:room;
 if(cutscene)s->ambient.remaining=-1;
 tr4_ambient_update(&s->ambient,light_rooms[ambient_room].ambient);
 tr4_object_light_update(s->lights,s->count,position);tr4_object_light_fade(s->old,s->old_count);
}
static void object_lighting_tick(void){
 for(unsigned i=0;i<item_count;i++){
  const TitleItem *it=items+i;if(!it->poses)continue;
  const int32_t *center=item_centers[i]+it->frame*3;
  int sine=tr4_geo_sin(&geometry,it->yaw),cosine=tr4_geo_cos(&geometry,it->yaw);
  int32_t p[3]={it->x+(int)(((int64_t)cosine*center[0]+(int64_t)sine*center[2])>>14),it->y+center[1],it->z+(int)(((int64_t)cosine*center[2]-(int64_t)sine*center[0])>>14)};
  update_object_light(item_lighting+i,item_rooms[i],p,0);
 }
 if(sequence.phase<2)return;
 const TrCutClip *c=&sequence.clip;
 for(int i=0;i<c->actor_count;i++){
  const TrCutTrack *t=c->actors+i;if(t->object<0||t->object>=465)continue;
  int32_t p[3];for(int j=0;j<3;j++)p[j]=c->origin[j]+(int16_t)(3*t->nodes[0].value[j]);
  if(t->object==0){
   Tr4PoseMatrix poses[32];if(!tr4_cut_pose(&geometry,t,models[0].bones,15,poses)){sequence.failed=1;return;}
   /* Lara's cutscene light is sampled at torso joint 7 (46b600). */
   for(int j=0;j<3;j++)p[j]=c->origin[j]+(poses[7].m[j*4+3]>>14);
  }
  int room=tr4_geo_find_room(&geometry,p[0],p[1],p[2]);
  if(room<0)room=actor_lighting[t->object].room;
  if(room<0)room=sequence.anchor.room;
  update_object_light(actor_lighting+t->object,room,p,t->object!=0);
 }
}
static void use_object_lighting(const ObjectLighting *s,int object){
 GLfloat positions[64][4],colors[64][4],directions[64][4];int count=0;uint32_t ambient=s->ambient.color;
 for(int group=0;group<2;group++){
  const Tr4ObjectLight *list=group?s->old:s->lights;int n=group?s->old_count:s->count;
  for(int i=0;i<n;i++){
   const Tr4ObjectLight *l=list+i;if(!l->active)continue;
   ambient=tr4_object_light_ambient(ambient,l,object);if(l->kind==3)continue;
   /* The original submits light positions relative to the object's lighting
      sample, then transforms them into each mesh's local basis. */
   float p[3]={l->relative[0]/1024.f,-l->relative[1]/1024.f,l->relative[2]/1024.f};
   float d[3]={l->axis[0]/16384.f,-l->axis[1]/16384.f,l->axis[2]/16384.f};
   for(int j=0;j<3;j++){
    positions[count][j]=lighting_view[j]*p[0]+lighting_view[j+4]*p[1]+lighting_view[j+8]*p[2];
    directions[count][j]=lighting_view[j]*d[0]+lighting_view[j+4]*d[1]+lighting_view[j+8]*d[2];
    colors[count][j]=l->color[j];
   }
   positions[count][3]=(l->kind==2?l->cutoff:l->outer)/1024.f;colors[count][3]=(float)l->kind;
   directions[count][3]=cosf(l->phi*.5f);count++;
  }
 }
 GLfloat color[4]={((ambient>>16)&255)/255.f,((ambient>>8)&255)/255.f,(ambient&255)/255.f,1};
 tr4_use_program(tr4_light_program);tr4_uniform_int(tr4_object_mode,1);tr4_uniform_int(tr4_object_count,count);
 tr4_uniform_int(tr4_lara_mode,object==0);tr4_uniform_int(tr4_seam_mode,0);
 tr4_uniform_vector(tr4_object_ambient,1,color);
 GLfloat sample[4];for(int j=0;j<3;j++)sample[j]=(lighting_view[j]*s->sample[0]-lighting_view[j+4]*s->sample[1]+lighting_view[j+8]*s->sample[2])/1024.f+lighting_view[j+12];sample[3]=1;
 tr4_uniform_vector(tr4_object_sample,1,sample);
 if(count){tr4_uniform_vector(tr4_object_positions,count,&positions[0][0]);tr4_uniform_vector(tr4_object_colors,count,&colors[0][0]);tr4_uniform_vector(tr4_object_directions,count,&directions[0][0]);}
}
int tr4_title_begin(int audio){
 tr4_title_end();quit_requested=0;menu_ticks=0;
 new_game_requested=0;new_game_level_row=0;load_requested=-1;menu_page=menu_slot=option_row=control_row=control_wait=0;tr4_options_load(root,!audio);gameplay_available=tr4_angkor_available(root);menu_selection=gameplay_available?0:3;
 /* Initial draw RNG state at 4b96a8 in the authoritative executable. */
 draw_random=3547461959u;
 if(!load_menu()||!load_game_labels()||!tr4_lighting_open()||!load_scene()||!load_models()||!load_lara()||!load_hair()||!load_items()||!load_effects()||!load_sequence()||!load_object_lighting()||glGetError()!=GL_NO_ERROR){tr4_title_end();return 0;}
 object_lighting_tick();
 if(audio){
  char cmd[MAX_PATH+100];snprintf(cmd,sizeof cmd,"open \"%s/Source/TR4/PC/AUDIO/039_TR~1.WAV\" type mpegvideo alias tr4title",root);
  if(mciSendStringA(cmd,NULL,0,NULL)){tr4_title_end();return 0;}audio_open=1;
  snprintf(cmd,sizeof cmd,"setaudio tr4title volume to %d",tr4_options.music*10);mciSendStringA(cmd,NULL,0,NULL);
  if(mciSendStringA("play tr4title repeat",NULL,0,NULL)){tr4_title_end();return 0;}
 }
 loaded=1;return 1;
}
void tr4_title_tick(unsigned buttons){
 if(!loaded)return;
 buttons|=title_keyboard();
 if(menu_page>=TR4_CAMPAIGN){
  if(buttons&TOMB_RING_BACK)menu_page=menu_page==TR4_CAMPAIGN?0:menu_page-1;
  else{
   if(menu_page==TR4_LEVEL){
    if((buttons&(TOMB_RING_LEFT|16))&&new_game_level_row>0)new_game_level_row--;
    if((buttons&(TOMB_RING_RIGHT|32))&&new_game_level_row+1<(int)game_level_count)new_game_level_row++;
   }
   if(buttons&TOMB_RING_SELECT){
    if(menu_page==TR4_LEVEL){if(game_level_count)new_game_requested=game_levels[new_game_level_row][0];}
    else menu_page++;
   }
  }
 }else if(menu_page==2||menu_page==3){
  if(!control_wait){
   int *row=menu_page==2?&option_row:&control_row,count=menu_page==2?5:18;
   if((buttons&16)&&*row>0)(*row)--;if((buttons&32)&&*row<count-1)(*row)++;
   if(buttons&TOMB_RING_BACK)menu_page=menu_page==3?2:0;
   else if(menu_page==3&&(buttons&TOMB_RING_SELECT))control_wait=1;
   else if(menu_page==2){if(buttons&(TOMB_RING_LEFT|TOMB_RING_RIGHT)){tr4_options_adjust(option_row,(buttons&TOMB_RING_RIGHT)?1:-1);if(audio_open){char cmd[80];snprintf(cmd,sizeof cmd,"setaudio tr4title volume to %d",tr4_options.music*10);mciSendStringA(cmd,NULL,0,NULL);}}if(!option_row&&(buttons&TOMB_RING_SELECT))menu_page=3;}
  }
 }else if(menu_page==1){
  if(buttons&TOMB_RING_BACK)menu_page=0;
  else {if((buttons&(TOMB_RING_LEFT|16))&&menu_slot>0)menu_slot--;if((buttons&(TOMB_RING_RIGHT|32))&&menu_slot<14)menu_slot++;
   if((buttons&TOMB_RING_SELECT)&&title_saved_level(menu_slot))load_requested=menu_slot;}
 }else{
  if((buttons&(TOMB_RING_LEFT|16))&&menu_selection>0)menu_selection--;
  if((buttons&(TOMB_RING_RIGHT|32))&&menu_selection<3)menu_selection++;
  if(buttons&TOMB_RING_SELECT){if(menu_selection==3)quit_requested=1;else if(menu_selection==0&&gameplay_available){menu_page=TR4_CAMPAIGN;new_game_level_row=0;}else if(menu_selection==1&&gameplay_available){menu_page=1;menu_slot=0;}else if(menu_selection==2&&gameplay_available){menu_page=2;option_row=0;}}
 }
 /* 46d560 runs before active-item controls when cutscene 28 starts.
    Clearing the trigger bits makes 456050 stop advancing object 437. */
 if(sequence.phase==1&&sequence.fade_done&&sequence.request==28){
  for(unsigned i=0;i<item_count;i++)if(items[i].object==437){items[i].frame=0;items[i].flags&=~0x3e00;items[i].active=0;}
 }
 {
  for(unsigned i=0;i<item_count;i++)if(items[i].active&&items[i].frames){if(++items[i].frame>=items[i].frames)items[i].frame=items[i].loop;}
  if(sequence.camera.pending){int index=sequence.camera.knots[1];if(index>=0)for(unsigned i=0;i<item_count;i++)if(activations[index]&(1u<<i))items[i].active=1;}
 }
 effects_tick();tr4_sequence_tick(&sequence);
 if(sequence.phase>=2)tr4_blood_title_event(&blood,&fire.random,&draw_random,fire_trig,sequence.clip.id,sequence.next_frame-1);
 tr4_fire_tick(&fire,((menu_ticks+1)*4)&255);tr4_blood_tick(&blood);object_lighting_tick();menu_ticks++;
 if(sequence.phase>=2){
  Tr4PoseMatrix pose[32];if(!tr4_cut_pose(&geometry,sequence.clip.actors,models[0].bones,15,pose)){sequence.failed=1;return;}
  if(sequence.next_frame==1)tr4_hair_reset(&hair,&hair_data);
  /* 44eba0 prepares cutscene Lara/hair after the simulation effects. */
  tr4_hair_tick(&hair,&hair_data,&geometry,pose,sequence.clip.origin,sequence.anchor.room,&fire.random);
 }
}
int tr4_title_quit(void){return quit_requested||new_game_requested||load_requested>=0||sequence.failed;}
int tr4_title_new_game(void){return new_game_requested;}
int tr4_title_level_row(int script_level){for(unsigned i=0;i<game_level_count;i++)if(game_levels[i][0]==script_level)return (int)i;return -1;}
int tr4_title_load_slot(void){return load_requested;}
int tr4_title_failed(void){return sequence.failed;}
typedef struct {float p[3],normal[3],offset[3];} HairDrawVertex;
static HairDrawVertex hair_vertex(const float matrix[16],const float vertex[6]){
 HairDrawVertex out;for(int a=0;a<3;a++){out.p[a]=matrix[a]*vertex[0]+matrix[4+a]*vertex[1]+matrix[8+a]*vertex[2]+matrix[12+a];out.normal[a]=matrix[a]*vertex[3]+matrix[4+a]*vertex[4]+matrix[8+a]*vertex[5];out.offset[a]=matrix[12+a];}return out;
}
static void draw_hair(const float head[16]){
 HairDrawVertex vertices[6][13],root_vertices[4];
 for(int j=0;j<4;j++)root_vertices[j]=hair_vertex(head,hair_head[j]);
 for(int i=1;i<6;i+=2){
  Tr4PoseMatrix fixed={{16384,0,0,0,0,16384,0,0,0,0,16384,0}};float matrix[16],eye[16];
  tr4_pose_rotate(&geometry,&fixed,hair.points[i].yaw,1);tr4_pose_rotate(&geometry,&fixed,hair.points[i].pitch,0);tr4_pose_float(&fixed,matrix);
  for(int a=0;a<3;a++)matrix[12+a]=(float)hair.points[i].p[a];
  glPushMatrix();glLoadMatrixf(lighting_view);glScalef(1/1024.f,-1/1024.f,1/1024.f);glMultMatrixf(matrix);glGetFloatv(GL_MODELVIEW_MATRIX,eye);glPopMatrix();
  for(unsigned j=0;j<hair_meshes[i].count;j++)vertices[i][j]=hair_vertex(eye,hair_meshes[i].vertices[j]);
 }
 /* 420870 connects the already transformed rings, including their normals
    and lighting origins. The root uses the camera's quantized yaw. */
 const int32_t *view=sequence.view;
 int camera=(-tr4_hair_angle(&hair_data,view[5]-view[2],view[3]-view[0]))&65520;
 for(int i=0;i<6;i+=2){
  for(int j=0;j<4;j++)vertices[i][i?j:hair_root_map[j]]=i?vertices[i-1][4+j]:root_vertices[j];
  int rotation=tr4_hair_ring_rotation(&hair,i,camera);
  for(int j=0;j<4;j++)vertices[i][hair_rotation_maps[(rotation&3)*12+j]]=vertices[i+1][j];
 }
 glPushMatrix();glLoadIdentity();tr4_uniform_int(tr4_seam_mode,1);
 for(int pass=0;pass<6;pass++){
  int mesh=pass<3?pass*2+1:(pass-3)*2;const HairMesh *m=hair_meshes+mesh;
  for(unsigned j=0;j<m->triangles;j++){
   const HairTriangle *t=m->faces+j;glBindTexture(GL_TEXTURE_2D,pages[t->page]);if(t->attr){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,t->attr==2?GL_ONE:GL_ONE_MINUS_SRC_ALPHA);}else glDisable(GL_BLEND);
   glBegin(GL_TRIANGLES);for(int k=0;k<3;k++){const HairDrawVertex *v=vertices[mesh]+t->index[k];tr4_vertex_attribute((GLuint)tr4_mesh_offset,v->offset);glNormal3fv(v->normal);glTexCoord3f(t->uv[k*2],t->uv[k*2+1],0);glVertex3fv(v->p);}glEnd();
  }
 }
 tr4_uniform_int(tr4_seam_mode,0);glPopMatrix();
 if(sequence.clip.id>=28&&sequence.clip.id<=30)hair_drawn_mask|=1u<<(sequence.clip.id-28);
}
static void draw_actors(void){
 if(sequence.phase<2)return;const TrCutClip *c=&sequence.clip;
 for(int i=0;i<c->actor_count;i++){
  const TrCutTrack *t=c->actors+i;if(t->object<0||t->object>=465)continue;const Model *m=models+t->object;
  if(!m->count || t->count!=(int)m->count+1)continue;
  float pose[15][16];
  Tr4PoseMatrix fixed_pose[32];if(!tr4_cut_pose(&geometry,t,m->bones,m->count,fixed_pose)){sequence.failed=1;return;}
  use_object_lighting(actor_lighting+t->object,t->object);
  glPushMatrix();glTranslatef(c->origin[0]/1024.f,-c->origin[1]/1024.f,c->origin[2]/1024.f);glScalef(1/1024.f,-1/1024.f,1/1024.f);
  for(unsigned j=0;j<m->count;j++){
   float matrix[16];tr4_pose_float(fixed_pose+j,matrix);glPushMatrix();glMultMatrixf(matrix);glCallList(m->meshes[j]);
   if(t->object==0&&j<15)glGetFloatv(GL_MODELVIEW_MATRIX,pose[j]);
   glPopMatrix();
  }
  glPopMatrix();
  if(t->object==0){
   glPushMatrix();glLoadIdentity();tr4_uniform_int(tr4_seam_mode,1);
   for(int joint=1;joint<15;joint++)for(unsigned triangle=0;triangle<lara_seam_count[joint];triangle++){
    const LaraSeamTriangle *seam=lara_seams[joint]+triangle;
    glBindTexture(GL_TEXTURE_2D,pages[seam->page]);if(seam->attr){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,seam->attr==2?GL_ONE:GL_ONE_MINUS_SRC_ALPHA);}else glDisable(GL_BLEND);
    glBegin(GL_TRIANGLES);
    for(int k=0;k<3;k++){
     const LaraSeamVertex *v=seam->vertices+k;const float *matrix=pose[v->bone];
     float local[3],normal[3],position[3],rotated_normal[3];memcpy(local,v->position,sizeof local);memcpy(normal,v->normal,sizeof normal);
     if(v->center&&(joint==2||joint==5||joint==9||joint==12)){
      const float *parent=pose[joint-1];float dot=(parent[4]*matrix[4]+parent[5]*matrix[5]+parent[6]*matrix[6])*1048576.f;
      float angle=acosf(fmaxf(-1,fminf(1,dot)))*((joint==2||joint==5)?.5f:-.5f),sn=sinf(angle),cs=cosf(angle);
      float y=cs*local[1]-sn*local[2];local[2]=sn*local[1]+cs*local[2];local[1]=y;
      y=cs*normal[1]-sn*normal[2];normal[2]=sn*normal[1]+cs*normal[2];normal[1]=y;
     }
     for(int a=0;a<3;a++){position[a]=matrix[a]*local[0]+matrix[4+a]*local[1]+matrix[8+a]*local[2]+matrix[12+a];rotated_normal[a]=matrix[a]*normal[0]+matrix[4+a]*normal[1]+matrix[8+a]*normal[2];}
     tr4_vertex_attribute((GLuint)tr4_mesh_offset,matrix+12);glNormal3fv(rotated_normal);glTexCoord3f(v->uv[0],v->uv[1],0);glVertex3fv(position);
    }glEnd();
   }
   tr4_uniform_int(tr4_seam_mode,0);glPopMatrix();
   draw_hair(pose[14]);
   if(c->id>=28&&c->id<=30)lara_drawn_mask|=1u<<(c->id-28);
  }
 }
}
static void draw_items(void){
 for(unsigned i=0;i<item_count;i++){
  const TitleItem *it=items+i;if(!it->poses)continue;const Model *m=models+it->object;
  const int16_t *pose=it->poses+(size_t)it->frame*(it->count+1)*3;
  use_object_lighting(item_lighting+i,it->object);
  glPushMatrix();glTranslatef(it->x/1024.f,-it->y/1024.f,it->z/1024.f);glScalef(1/1024.f,-1/1024.f,1/1024.f);glRotatef(it->yaw*360.f/65536,0,1,0);
  glTranslatef(pose[0],pose[1],pose[2]);int stack=0;
  for(unsigned j=0;j<m->count;j++){
   if(j){const int32_t *b=m->bones[j-1];if((b[0]&1)&&stack){glPopMatrix();stack--;}if(b[0]&2){glPushMatrix();stack++;}glTranslatef((float)b[1],(float)b[2],(float)b[3]);}
   const int16_t *r=pose+3*(j+1);glRotatef(r[1]*360.f/65536,0,1,0);glRotatef(r[0]*360.f/65536,1,0,0);glRotatef(r[2]*360.f/65536,0,0,1);glCallList(m->meshes[j]);
  }
  while(stack-- >0)glPopMatrix();glPopMatrix();
 }
}
static void draw_blood(int height){
 unsigned sprite=(unsigned)fire_sprite+15;if(sprite>=sprite_count)return;
 const EffectSprite *s=sprites+sprite;float view[16];glGetFloatv(GL_MODELVIEW_MATRIX,view);
 float focal=(float)(height/(1.5*tan(sequence.view[6]*TR4_PI/65536.)));
 glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT);
 glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);
 glBindTexture(GL_TEXTURE_2D,pages[s->page]);glPushMatrix();glLoadIdentity();
 for(int k=0;k<32;k++){
  const Tr4BloodParticle *p=blood.particles+k;if(!p->active)continue;
  float pos[3]={p->position[0]/1024.f,-p->position[1]/1024.f,p->position[2]/1024.f},v[3];
  for(int a=0;a<3;a++)v[a]=view[a]*pos[0]+view[4+a]*pos[1]+view[8+a]*pos[2]+view[12+a];
  float depth=-v[2]*1024;if(depth<=0||depth>=20480)continue;
  /* 48a25b: projected size is capped at twice particle size, then doubled
     for the rotated corner offsets at 48a289. */
  int pixels=(int)(p->size*focal*2/depth);if(pixels>p->size*2)pixels=p->size*2;else if(pixels<4)pixels=4;
  float half=pixels*2.f*(-v[2])/focal;
  float sn=fire_trig[p->rotation*2]/4096.f,cs=fire_trig[p->rotation*2+1]/4096.f;
  int red=p->color;if(depth>12288)red=red*(20480-(int)depth)>>13;
  glColor3ub((GLubyte)red,0,0);glBegin(GL_QUADS);
  for(int corner=0;corner<4;corner++){
   int right=corner==1||corner==2,bottom=corner>=2;float x=right?half:-half,y=bottom?-half:half;
   glTexCoord2f(s->uv[right?2:0],s->uv[bottom?3:1]);glVertex3f(v[0]+x*cs+y*sn,v[1]-x*sn+y*cs,v[2]);
  }glEnd();
 }glPopMatrix();glPopAttrib();
}
static void draw_fire(int height){
 float view[16];glGetFloatv(GL_MODELVIEW_MATRIX,view);
 float focal=(float)(height/(1.5*tan(sequence.view[6]*TR4_PI/65536.)));
 glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT);
 glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);
 glPushMatrix();glLoadIdentity();
 for(unsigned j=0;j<emitter_count;j++){
  const Emitter *e=emitters+j;if(!items[e->index].active)continue;
  int shift=e->object==143?0:1;
  for(int k=0;k<20;k++){
   const Tr4FireParticle *p=fire.fire_particles+k;if(!p->active)continue;
   unsigned sprite=(unsigned)fire_sprite+p->sprite;if(sprite>=sprite_count)continue;const EffectSprite *s=sprites+sprite;
   float pos[3]={(e->x+(p->position[0]>>shift))/1024.f,-(e->y+(p->position[1]>>shift))/1024.f,(e->z+(p->position[2]>>shift))/1024.f},v[3];
   for(int a=0;a<3;a++)v[a]=view[a]*pos[0]+view[4+a]*pos[1]+view[8+a]*pos[2]+view[12+a];
   float depth=-v[2]*1024;if(depth<=0||depth>=20480)continue;
   int pixels=(int)(p->size*focal*4/depth)>>shift;if(pixels>p->size*4)pixels=p->size*4;else if(pixels<4)pixels=4;
   float half=pixels*.5f*(-v[2])/focal,cs=1,sn=0;
   if(p->flags&16){unsigned index=((uint16_t)(p->rotation<<4)>>3)&0x1ffe;cs=fire_trig[index+1]/4096.f;sn=fire_trig[index]/4096.f;}
   int color[3];for(int a=0;a<3;a++)color[a]=tr4g_fire_fade(p->color[a],(int)depth,255);
   glColor3ub((GLubyte)color[0],(GLubyte)color[1],(GLubyte)color[2]);glBindTexture(GL_TEXTURE_2D,pages[s->page]);
   /* 486dd0 submits the additive sprite twice. */
   for(int pass=0;pass<2;pass++){glBegin(GL_QUADS);for(int corner=0;corner<4;corner++){
    int right=corner==1||corner==2,bottom=corner>=2;float x=right?half:-half,y=bottom?-half:half;
    glTexCoord2f(s->uv[right?2:0],s->uv[bottom?3:1]);glVertex3f(v[0]+x*cs+y*sn,v[1]-x*sn+y*cs,v[2]);
   }glEnd();}
  }
 }
 glPopMatrix();glPopAttrib();
}
void tr4_title_draw(int w,int h){
 if(w<1||h<1||!loaded)return;
 glViewport(0,0,w,h);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);glDisable(GL_LIGHTING);glDisable(GL_FOG);
 const int32_t *v=sequence.view;double eye[3]={v[0]/1024.,-v[1]/1024.,v[2]/1024.};
 double dx=(v[3]-v[0])/1024.,dy=(v[1]-v[4])/1024.,dz=(v[5]-v[2])/1024.;
 /* Original FOV is horizontal at 4:3 (48f9d0 / 49008a). */
 double top=.03*tan(v[6]*TR4_PI/65536.)*.75;
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glFrustum(-top*w/h,top*w/h,-top,top,.03,300);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();glRotatef(v[7]*360.f/65536,0,0,1);glScalef(-1,1,1);
 glRotatef((float)(-atan2(dy,sqrt(dx*dx+dz*dz))*180/TR4_PI),1,0,0);glRotatef((float)(180-atan2(dx,dz)*180/TR4_PI),0,1,0);glTranslated(-eye[0],-eye[1],-eye[2]);
 for(unsigned i=0;i<8;i++){
  GLfloat p[4]={0,0,0,1},color[4]={0,0,0,1};float range=0;
  if(i<emitter_count && items[emitters[i].index].active){const Emitter *e=emitters+i;p[0]=e->x/1024.f;p[1]=-e->y/1024.f;p[2]=e->z/1024.f;color[0]=e->red/255.f;color[1]=e->green/255.f;range=e->radius*160/1024.f;}
  glLightfv(GL_LIGHT0+i,GL_POSITION,p);glLightfv(GL_LIGHT0+i,GL_DIFFUSE,color);glLightf(GL_LIGHT0+i,GL_CONSTANT_ATTENUATION,range);
 }
 glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.01f);
 glGetFloatv(GL_MODELVIEW_MATRIX,lighting_view);
 tr4_use_program(tr4_light_program);tr4_uniform_int(tr4_object_mode,0);glCallList(scene);
 draw_items();draw_actors();tr4_use_program(0);draw_fire(h);draw_blood(h);
 glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);overlay(w,h);
 if(sequence.fade){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(0,0,0,sequence.fade/255.f);glBegin(GL_QUADS);glVertex2i(0,0);glVertex2i(640,0);glVertex2i(640,480);glVertex2i(0,480);glEnd();glDisable(GL_BLEND);}
 if(menu_page>=TR4_CAMPAIGN){
  static const char *const campaigns[]={"The Last Revelation","The Times Exclusive","Combined","Custom"};
  const char *heading=menu_page==TR4_CAMPAIGN?"Select Campaign":menu_page==TR4_MODE?"Select Mode":menu_page==TR4_GAMEPLAY?"Select Gameplay":"Choose Starting Level";
  int count=menu_page==TR4_LEVEL?(int)game_level_count:menu_page==TR4_GAMEPLAY?3:4;
  int visible=count>10?10:count,selected=menu_page==TR4_LEVEL?new_game_level_row:0;
  int first=selected>=visible?selected-visible+1:0,top=(480-(visible*28+90))/2;
  glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(0,0,0,.78f);
  glBegin(GL_QUADS);glVertex2i(45,top-12);glVertex2i(595,top-12);glVertex2i(595,top+visible*28+80);glVertex2i(45,top+visible*28+80);glEnd();glDisable(GL_BLEND);
  text_draw(320,(float)top,heading,0,1);
  for(int j=0;j<visible;j++){
   int row=first+j,enabled=menu_page==TR4_LEVEL||row==0;
   const char *name=menu_page==TR4_CAMPAIGN?campaigns[row]:menu_page==TR4_MODE?new_game_modes[row]:menu_page==TR4_GAMEPLAY?new_game_gameplay[row]:game_strings[game_levels[row][1]];
   text_draw(320,(float)(top+45+j*28),name,row==selected,enabled);
  }
  if(first)text_draw(570,(float)(top+45),"Up",0,1);
  if(first+visible<count)text_draw(570,(float)(top+45+(visible-1)*28),"Down",0,1);
  text_draw(320,(float)(top+visible*28+55),"Esc to return",0,1);return;
 }
 if(menu_page==2||menu_page==3){
  text_draw(320,30,game_strings[menu_page==2?304:337],0,1);
  if(menu_page==2){const int ids[]={337,306,307,308,312};for(int i=0;i<5;i++){char line[256];const char *value="";char number[16];if(i==1||i==2){snprintf(number,sizeof number,"%d",i==1?tr4_options.music:tr4_options.sfx);value=number;}if(i==3)value=game_strings[309+tr4_options.quality];if(i==4)value=game_strings[313+tr4_options.targeting];snprintf(line,sizeof line,"%s  %s",game_strings[ids[i]],value);text_draw(320,150+i*45,line,i==option_row,1);}}
  else for(int i=0;i<18;i++){char key[64],line[160];tr4_options_key_name(i,key,sizeof key);snprintf(line,sizeof line,"%s: %s",tr4_control_names[i],control_wait&&i==control_row?"...":key);text_draw(320,65+i*22,line,i==control_row,1);}
  return;
 }
 if(menu_page==1){
  text_draw(320,30,labels[1],0,1);
  for(int slot=0;slot<15;slot++){int level=title_saved_level(slot);const char *name=game_strings[305];for(unsigned j=0;j<game_level_count;j++)if(level&&game_levels[j][0]==level)name=game_strings[game_levels[j][1]];char path[MAX_PATH],line[180];uint32_t seconds=0;title_save_path(path,slot);if(tr4g_saved_time(path,&seconds)){snprintf(line,sizeof line,"%03u  %s  %02u:%02u:%02u",tr4g_saved_number(path),name,seconds/3600,(seconds/60)%60,seconds%60);name=line;}text_draw(320,76+slot*26,name,slot==menu_slot,1);}
  return;
 }
 glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,logo);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(1,1,1,1);glBegin(GL_QUADS);
 glTexCoord2f(0,0);glVertex2i(64,0);glTexCoord2f(1,0);glVertex2i(576,0);glTexCoord2f(1,1);glVertex2i(576,256);glTexCoord2f(0,1);glVertex2i(64,256);glEnd();glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);
 for(int i=0;i<4;i++)text_draw(320,336+i*36,labels[i],i==menu_selection,i==3||gameplay_available);
}
int tr4_title_test(void){
 if(!loaded)return 0;
 unsigned seen=0;int reset_seen=0,blood_seen=0;
 for(int i=0;i<7200;i++){
  tr4_title_tick(0);if(sequence.failed)return 0;seen|=1u<<sequence.camera.sequence;
  if(sequence.phase==2&&sequence.next_frame==201){tr4_title_draw(960,720);if(glGetError()!=GL_NO_ERROR)return 0;}
  if(sequence.phase==2&&sequence.clip.id==28&&sequence.next_frame==1){
   for(unsigned j=0;j<item_count;j++)if(items[j].object==437){
    if(items[j].frame||items[j].active||(items[j].flags&0x3e00))return 0;reset_seen=1;
   }
  }
  if(sequence.phase==2&&sequence.clip.id==30&&sequence.next_frame==350){
   int active=0;for(int j=0;j<32;j++)active+=blood.particles[j].active!=0;
   if(active!=7)return 0;blood_seen=1;
  }
 }
 if(seen!=14 || lara_drawn_mask!=7 || hair_drawn_mask!=7 || quit_requested || !reset_seen || !blood_seen)return 0;
 menu_selection=1;tr4_title_tick(TOMB_RING_SELECT);
 if(tr4_title_quit()||(gameplay_available&&menu_page!=1))return 0;
 if(gameplay_available){
  test_save_paths=1;Tr4GWorld w={0};Tr4GPlayer p;char cache[MAX_PATH],path[MAX_PATH];snprintf(cache,sizeof cache,"%s/Source/TR4/PC/LEVELS/ANGKOR1/NATIVE/runtime.bv4",root);
  if(!tr4g_load(&w,cache))return 0;tr4g_scene_start(&w,&p);p.health=345;title_save_path(path,14);
  int saved=tr4g_save_game(&w,&p,path,cache,1);tr4g_free(&w);if(!saved)return 0;
  for(int j=0;j<14;j++)tr4_title_tick(32);
  tr4_title_draw(960,720);int valid=glGetError()==GL_NO_ERROR;tr4_title_tick(TOMB_RING_SELECT);valid=valid&&load_requested==14&&tr4_title_quit();
  load_requested=-1;DeleteFileA(path);test_save_paths=0;
  tr4_title_tick(TOMB_RING_BACK);if(!valid||menu_page)return 0;
 }
 if(gameplay_available){
  Tr4Options saved_options=tr4_options;menu_selection=2;tr4_title_tick(TOMB_RING_SELECT);
  if(menu_page!=2)return 0;tr4_title_key(208,1);tr4_title_tick(0);tr4_title_key(208,0);tr4_title_tick(2);
  if(tr4_options.music!=saved_options.music+1)return 0;
  tr4_title_tick(16);tr4_title_tick(TOMB_RING_SELECT);tr4_title_tick(TOMB_RING_SELECT);
  if(menu_page!=3||!control_wait||!tr4_title_control_key(17)||tr4_options.scan[0]!=17)return 0;
  tr4_title_draw(960,720);if(glGetError()!=GL_NO_ERROR)return 0;
  tr4_title_tick(TOMB_RING_BACK);tr4_title_tick(TOMB_RING_BACK);
  if(menu_page)return 0;tr4_options=saved_options;
 }
 if(gameplay_available){
  menu_selection=0;tr4_title_tick(TOMB_RING_SELECT);if(menu_page!=TR4_CAMPAIGN||new_game_requested)return 0;
  for(int page=TR4_CAMPAIGN;page<=TR4_GAMEPLAY;page++){
   tr4_title_tick(32|TOMB_RING_RIGHT);tr4_title_draw(960,720);
   if(menu_page!=page||new_game_requested||glGetError()!=GL_NO_ERROR)return 0;
   tr4_title_tick(TOMB_RING_SELECT);if(menu_page!=page+1)return 0;
   tr4_title_tick(TOMB_RING_BACK);if(menu_page!=page)return 0;
   tr4_title_tick(TOMB_RING_SELECT);
  }
  if(game_level_count!=36||menu_page!=TR4_LEVEL)return 0;
  tr4_title_tick(16);if(new_game_level_row)return 0;
  for(unsigned j=0;j<game_level_count;j++){
   if(new_game_level_row!=(int)j||!game_strings[game_levels[j][1]][0])return 0;
   tr4_title_tick(TOMB_RING_SELECT);if(new_game_requested!=game_levels[j][0])return 0;
   new_game_requested=0;tr4_title_tick(32);
  }
  if(new_game_level_row!=(int)game_level_count-1)return 0;
  tr4_title_draw(960,720);if(glGetError()!=GL_NO_ERROR)return 0;
  for(int page=TR4_LEVEL;page>=TR4_CAMPAIGN;page--)tr4_title_tick(TOMB_RING_BACK);
  if(menu_page||new_game_requested)return 0;
  tr4_title_tick(TOMB_RING_SELECT);if(new_game_level_row)return 0;tr4_title_tick(TOMB_RING_BACK);
  printf("TR4 New Game campaign/mode/defaults gating, back navigation and all %u level selections passed\n",game_level_count);
 }
 menu_selection=3;
 tr4_title_tick(TOMB_RING_SELECT);
 return quit_requested && !sequence.failed;
}
void tr4_title_end(void){
 tr4_title_key(256,0);
 for(int j=0;j<358;j++){free(game_strings[j]);game_strings[j]=NULL;}game_level_count=0;
 tr4_lighting_close();
 if(audio_open)mciSendStringA("close tr4title",NULL,0,NULL);audio_open=0;
 if(logo)glDeleteTextures(1,&logo);if(font)glDeleteTextures(1,&font);logo=font=0;
 if(scene)glDeleteLists(scene,1);scene=0;
 if(pages){glDeleteTextures((GLsizei)page_count,pages);free(pages);}pages=NULL;page_count=0;
 for(int i=0;i<465;i++){for(unsigned j=0;j<models[i].count;j++)if(models[i].meshes[j])glDeleteLists(models[i].meshes[j],1);memset(models+i,0,sizeof models[i]);}
 free(archive);archive=NULL;memset(&sequence,0,sizeof sequence);loaded=0;
 tr4_geo_close(&geometry);
 free(light_rooms);light_rooms=NULL;light_room_count=0;
 for(unsigned i=0;i<32;i++){free(item_centers[i]);item_centers[i]=NULL;}
 memset(item_lighting,0,sizeof item_lighting);memset(actor_lighting,0,sizeof actor_lighting);
 for(unsigned i=0;i<15;i++){free(lara_seams[i]);lara_seams[i]=NULL;lara_seam_count[i]=0;}lara_drawn_mask=0;
 for(unsigned i=0;i<32;i++){free(items[i].poses);memset(items+i,0,sizeof items[i]);}item_count=0;
 free(sprites);sprites=NULL;sprite_count=emitter_count=0;memset(&fire,0,sizeof fire);
 memset(&blood,0,sizeof blood);
 for(int i=0;i<6;i++){free(hair_meshes[i].faces);memset(hair_meshes+i,0,sizeof hair_meshes[i]);}memset(&hair,0,sizeof hair);hair_drawn_mask=0;
}
