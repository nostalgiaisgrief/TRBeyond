#include <windows.h>
#include <mmsystem.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "tr5_title.h"
#include "tr5_title_sequence.h"
#include "../render/tr5_scene.h"
#include "../../shared/ui/menu_actions.h"
#define PI 3.14159265358979323846
#include "tr5_font.h"
typedef struct {unsigned count;int32_t bones[31][4];GLuint meshes[32];} Model;
typedef struct {int32_t object,room,x,y,z,yaw,flags,count,frames,loop,trigger;int frame,active;uint32_t mesh_bits;int16_t *poses;int32_t *motion;} TitleItem;
static char root[MAX_PATH],labels[4][32],music[8][64];
static Tr5Font font;
static GLuint logo;
static Tr5Scene scene;
static unsigned item_count,menu_ticks;
static Model models[465];
static TitleItem items[64];
static Tr4FlyRecord records[256];
static uint32_t events[256];
static uint64_t activations[256];
static Tr5TitleSequence sequence;
static uint8_t *archive;
static int loaded,quit_requested,audio_enabled,audio_open,audio_track;
static FILE *open_asset(const char *name){char path[MAX_PATH];snprintf(path,sizeof path,"%s/Source/TR5/PC/%s",root,name);return fopen(path,"rb");}
static int read_data(FILE *f,void *p,size_t n){return fread(p,1,n,f)==n;}
int tr5_title_available(const char *base){
 snprintf(root,sizeof root,"%s",base);
 const char *required[]={"CACHE/menu.bin","CACHE/scene.bin","CACHE/models.bin","CACHE/items.bin","CACHE/motion.bin","CACHE/flybys.bin","CACHE/events.bin","CACHE/activations.bin","DATA/CUTSEQ.BIN"};
 for(unsigned i=0;i<sizeof required/sizeof *required;i++){FILE *f=open_asset(required[i]);if(!f)return 0;fclose(f);}return 1;
}
static int load_menu(void){
 FILE *f=open_asset("CACHE/menu.bin");if(!f)return 0;char magic[4];int ok=0;uint8_t *p=malloc(512*256*4);
 if(!p||!read_data(f,magic,4)||memcmp(magic,"T5U1",4))goto done;
 if(!read_data(f,p,512*256*4))goto done;logo=tr5_texture(p,512,256,0);
 if(!tr5_font_read(&font,f)||!read_data(f,labels,sizeof labels)||!read_data(f,music,sizeof music))goto done;
 for(int i=0;i<4;i++)if(!memchr(labels[i],0,32))goto done;
 for(int i=0;i<8;i++)if(!memchr(music[i],0,64)||strpbrk(music[i],"/\\\":"))goto done;
 ok=fgetc(f)==EOF;
done:free(p);fclose(f);return ok;
}
static void text_draw(float x,float y,const char *s,int selected,int enabled){
 tr5_text_draw(&font,menu_ticks,x,y,s,selected,enabled);
}
static void overlay(int w,int h){
 float scale=fminf(w/640.f,h/480.f);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,w,h,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glTranslatef((w-640*scale)*.5f,(h-480*scale)*.5f,0);glScalef(scale,scale,1);
}
static void draw_selector(int current,unsigned available,int w,int h){
 const char *names[]={"Tomb Raider","Tomb Raider II","Tomb Raider III","Tomb Raider: The Last Revelation","Tomb Raider Chronicles","Quit"};
 glViewport(0,0,w,h);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glDisable(GL_DEPTH_TEST);glDisable(GL_ALPHA_TEST);overlay(w,h);
 text_draw(320,145,"Select Game",0,1);for(int i=0;i<6;i++)text_draw(320,205+i*26,names[i],0,i==5||(available&(1u<<i)));
 /* The startup selector is app UI; keep its selection visible while no game ticks. */
 text_draw(80,205+current*26,">",0,1);
}
int tr5_title_style(TombLauncherStyle *style){if(!load_menu()){tr5_title_end();return 0;}memset(style,0,sizeof *style);style->draw_selector=draw_selector;style->vr_menu_threshold=.672;return 1;}
void tr5_title_close(TombLauncherStyle *style){tr5_title_end();memset(style,0,sizeof *style);}
static int load_scene(void){
 FILE *f=open_asset("CACHE/scene.bin");if(!f)return 0;
 int ok=tr5_scene_load(&scene,f);fclose(f);return ok;
}
static int load_models(void){
 FILE *f=open_asset("CACHE/models.bin");if(!f)return 0;char magic[4];unsigned count;int ok=0;
 if(!read_data(f,magic,4)||memcmp(magic,"T5M1",4)||!read_data(f,&count,4)||count>465)goto done;
 for(unsigned i=0;i<count;i++){
  unsigned id,n;if(!read_data(f,&id,4)||id>=465||!read_data(f,&n,4)||!n||n>32||models[id].count)goto done;
  Model *m=models+id;m->count=n;if(!read_data(f,m->bones,(n-1)*16))goto done;
  for(unsigned j=0;j<n;j++){unsigned nt;if(!read_data(f,&nt,4))goto done;m->meshes[j]=glGenLists(1);if(!m->meshes[j])goto done;glNewList(m->meshes[j],GL_COMPILE);if(!tr5_triangles(&scene,f,nt)){glEndList();goto done;}glEndList();}
 }ok=fgetc(f)==EOF;
done:fclose(f);return ok;
}
static int load_items(void){
 FILE *f=open_asset("CACHE/items.bin");if(!f)return 0;int ok=0;
 if(!read_data(f,&item_count,4)||item_count>64)goto done;
 for(unsigned i=0;i<item_count;i++){
  TitleItem *t=items+i;if(!read_data(f,t,11*4)||t->object<0||t->object>=465||t->count<0||t->count>32||t->frames<0||t->frames>10000)goto done;
  t->mesh_bits=UINT32_MAX;t->active=(t->flags&0x3e00)==0x3e00;if(!t->count)continue;
  if(!t->frames||t->loop<0||t->loop>=t->frames||models[t->object].count!=(unsigned)t->count)goto done;
  size_t n=(size_t)t->frames*(t->count+1)*6;t->poses=malloc(n);if(!t->poses||!read_data(f,t->poses,n))goto done;
 }ok=fgetc(f)==EOF;
done:fclose(f);return ok;
}
static int load_motion(void){
 FILE *f=open_asset("CACHE/motion.bin");if(!f)return 0;int ok=0;
 for(unsigned i=0;i<item_count;i++){
  TitleItem *t=items+i;if(!t->frames)continue;size_t n=(size_t)t->frames*12;
  t->motion=malloc(n);if(!t->motion||!read_data(f,t->motion,n))goto done;
 }
 ok=fgetc(f)==EOF;
done:fclose(f);return ok;
}
static int load_sequence(void){
 FILE *f=open_asset("CACHE/flybys.bin");if(!f)return 0;uint32_t n;
 int ok=read_data(f,&n,4)&&n>=3&&n<=256&&read_data(f,records,n*sizeof *records)&&fgetc(f)==EOF;fclose(f);if(!ok)return 0;
 for(unsigned i=0;i<n;i++)if(records[i].speed<=0||records[i].speed>6553||(records[i].flags&~0x4001))return 0;
 f=open_asset("CACHE/events.bin");if(!f)return 0;ok=read_data(f,events,n*4)&&fgetc(f)==EOF;fclose(f);if(!ok)return 0;
 f=open_asset("CACHE/activations.bin");if(!f)return 0;ok=read_data(f,activations,n*8)&&fgetc(f)==EOF;fclose(f);if(!ok)return 0;
 for(unsigned i=0;i<n;i++)if(events[i]&&(events[i]<28||events[i]>31))return 0;
 f=open_asset("DATA/CUTSEQ.BIN");if(!f)return 0;if(fseek(f,0,SEEK_END)){fclose(f);return 0;}long bytes=ftell(f);rewind(f);
 if(bytes<=0||bytes>16000000){fclose(f);return 0;}archive=malloc((size_t)bytes);ok=archive&&read_data(f,archive,(size_t)bytes);fclose(f);if(!ok)return 0;
 memset(&sequence,0,sizeof sequence);sequence.records=records;sequence.events=events;sequence.count=(int)n;sequence.archive=archive;sequence.archive_bytes=(size_t)bytes;
 if(!tr4_camera_start(&sequence.camera,records,(int)n,1))return 0;tr5_sequence_tick(&sequence);return !sequence.failed;
}
static int play_track(int track){
 if(!audio_enabled||track==audio_track)return 1;
 if(audio_open)mciSendStringA("close tr5title",NULL,0,NULL);audio_open=0;
 char cmd[MAX_PATH+100];snprintf(cmd,sizeof cmd,"open \"%s/Source/TR5/PC/AUDIO/%s\" type mpegvideo alias tr5title",root,music[track]);
 if(mciSendStringA(cmd,NULL,0,NULL))return 0;audio_open=1;audio_track=track;
 return !mciSendStringA("play tr5title",NULL,0,NULL);
}
static TitleItem *find_item(int object){
 for(unsigned i=0;i<item_count;i++)if(items[i].object==object)return items+i;return NULL;
}
static TitleItem *reset_item(int object,int active){
 TitleItem *t=find_item(object);if(t){t->frame=0;t->active=active;}return t;
}
static void start_flyby_items(int number){
 /* 4284a0 resets only the first matching item, via 423470/428650. */
 if(number==1){
  for(int object=434;object<=436;object+=2){TitleItem *t=reset_item(object,0);if(t){t->x=59904;t->y=0;t->z=42496;t->room=0;}}
 }else if(number==4){
  const int objects[]={422,428,430,432,438,440,442,444};
  for(unsigned i=0;i<sizeof objects/sizeof *objects;i++)reset_item(objects[i],0);
  TitleItem *t=find_item(428);if(t){t->x=32256;t->y=0;t->z=90624;t->room=104;}
  t=find_item(432);if(t){t->x=31232;t->y=0;t->z=91648;t->room=61;}
 }
}
static void cut_item_events(int frame){
 if(sequence.clip.id==29){
  if(frame==0){
   for(int o=417;o<=429;o+=2){TitleItem *t=find_item(o);if(t)t->mesh_bits=UINT32_MAX;}
   for(int o=50;o<=60;o+=2){TitleItem *t=find_item(o);if(t)t->mesh_bits=1;}
   reset_item(446,0);reset_item(424,0);
  }
  /* 41be90: mesh-zero breakage and subsequent alternate mesh selection. */
  const int break_frames[]={197,200,207,221,261,280,282};
  const int swap_frames[]={201,209,224,245,269,291};
  for(int i=0;i<7;i++)if(frame==break_frames[i]){TitleItem *t=find_item(417+i*2);if(t)t->mesh_bits&=~1u;}
  for(int i=0;i<6;i++)if(frame==swap_frames[i]){TitleItem *t=find_item(50+i*2);if(t)t->mesh_bits=2;}
  if(frame==229)reset_item(446,1);if(frame==284)reset_item(424,1);
 }else if(sequence.clip.id==31&&frame==390)reset_item(375,1);
}
int tr5_title_begin(int audio){
 tr5_title_end();quit_requested=0;menu_ticks=0;audio_enabled=audio;audio_track=-1;
 if(!load_menu()||!load_scene()||!load_models()||!load_items()||!load_motion()||!load_sequence()||!play_track(0)||glGetError()!=GL_NO_ERROR){tr5_title_end();return 0;}
 start_flyby_items(1);loaded=1;return 1;
}
void tr5_title_tick(unsigned buttons){
 if(!loaded)return;
 if(buttons&TOMB_RING_SELECT)quit_requested=1;
 for(unsigned i=0;i<item_count;i++)if(items[i].active&&items[i].frames){
  TitleItem *t=items+i;if(++t->frame>=t->frames)t->frame=t->loop;
  const int32_t *d=t->motion+t->frame*3;t->x+=d[0];t->y+=d[1];t->z+=d[2];
 }
 if(sequence.camera.pending){int index=sequence.camera.knots[1];if(index>=0)for(unsigned i=0;i<item_count;i++)if(activations[index]&(UINT64_C(1)<<i))items[i].active=1;}
 int old_phase=sequence.phase,old_sequence=sequence.camera.sequence;
 tr5_sequence_tick(&sequence);
 if(sequence.phase>=2)cut_item_events(sequence.next_frame-1);
 if(old_sequence!=sequence.camera.sequence){
  if(old_phase>=2&&sequence.clip.id==31)reset_item(375,0);
  start_flyby_items(sequence.camera.sequence);
 }
 int track=sequence.phase>=2?sequence.clip.id-24:sequence.camera.sequence-1;
 if(!play_track(track))sequence.failed=1;menu_ticks++;
}
int tr5_title_quit(void){return quit_requested||sequence.failed;}
int tr5_title_failed(void){return sequence.failed;}
static void pose_draw(const Model *m,const int16_t *pose,float angle_scale,uint32_t mesh_bits){
 glTranslatef(pose[0],pose[1],pose[2]);int stack=0;
 for(unsigned j=0;j<m->count;j++){
  if(j){const int32_t *b=m->bones[j-1];if((b[0]&1)&&stack){glPopMatrix();stack--;}if(b[0]&2){glPushMatrix();stack++;}glTranslatef((float)b[1],(float)b[2],(float)b[3]);}
  const int16_t *r=pose+3*(j+1);glRotatef(r[1]*angle_scale,0,1,0);glRotatef(r[0]*angle_scale,1,0,0);glRotatef(r[2]*angle_scale,0,0,1);if(mesh_bits&(1u<<j))glCallList(m->meshes[j]);
 }while(stack-- >0)glPopMatrix();
}
static void draw_items(void){
 for(unsigned i=0;i<item_count;i++){
  const TitleItem *t=items+i;if(!t->poses||t->object==0||t->object==375||t->object==376)continue;
  const int16_t *pose=t->poses+(size_t)t->frame*(t->count+1)*3;
  glPushMatrix();glTranslatef(t->x/1024.f,-t->y/1024.f,t->z/1024.f);glScalef(1/1024.f,-1/1024.f,1/1024.f);glRotatef(t->yaw*360.f/65536,0,1,0);
  pose_draw(models+t->object,pose,360.f/65536,t->mesh_bits);glPopMatrix();
 }
}
static void draw_actors(void){
 if(sequence.phase<2)return;const TrCutClip *c=&sequence.clip;
 for(int i=0;i<c->actor_count;i++){
  const TrCutTrack *t=c->actors+i;int object=t->object==0?8:t->object;if(object<0||object>=465)continue;const Model *m=models+object;
  if(!m->count||t->count!=(int)m->count+1)continue;int16_t pose[99];
  for(int k=0;k<t->count;k++)for(int j=0;j<3;j++)pose[k*3+j]=k?t->nodes[k].value[j]:(int16_t)(3*t->nodes[0].value[j]);
  glPushMatrix();glTranslatef(c->origin[0]/1024.f,-c->origin[1]/1024.f,c->origin[2]/1024.f);glScalef(1/1024.f,-1/1024.f,1/1024.f);
  if(c->id==31)glRotatef(90,0,1,0); /* 421e90: x=z, z=-x, root yaw += 256. */
  pose_draw(m,pose,360.f/1024,UINT32_MAX);glPopMatrix();
 }
}
void tr5_title_draw(int w,int h){
 if(w<1||h<1||!loaded)return;glViewport(0,0,w,h);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);glDisable(GL_LIGHTING);glDisable(GL_FOG);
 const int32_t *v=sequence.view;double dx=v[3]-v[0],dy=v[1]-v[4],dz=v[5]-v[2];double top=.03*tan(v[6]*PI/65536.)*.75;
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glFrustum(-top*w/h,top*w/h,-top,top,.03,300);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();glRotatef(v[7]*360.f/65536,0,0,1);glScalef(-1,1,1);
 glRotatef((float)(-atan2(dy,sqrt(dx*dx+dz*dz))*180/PI),1,0,0);glRotatef((float)(180-atan2(dx,dz)*180/PI),0,1,0);glTranslated(-v[0]/1024.,v[1]/1024.,-v[2]/1024.);
 glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.01f);
 /* 41bcf0 flips group 0 at frame 300; 41bd40 restores it on return. */
 int flipped=sequence.phase>=2&&sequence.clip.id==28&&sequence.next_frame>300;
 tr5_scene_draw(&scene,flipped);
 draw_items();draw_actors();glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);overlay(w,h);
 if(sequence.fade){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(0,0,0,sequence.fade/255.f);glBegin(GL_QUADS);glVertex2i(0,0);glVertex2i(640,0);glVertex2i(640,480);glVertex2i(0,480);glEnd();glDisable(GL_BLEND);}
 glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,logo);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(1,1,1,1);glBegin(GL_QUADS);
 glTexCoord2f(0,0);glVertex2i(64,0);glTexCoord2f(1,0);glVertex2i(576,0);glTexCoord2f(1,1);glVertex2i(576,256);glTexCoord2f(0,1);glVertex2i(64,256);glEnd();glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);
 for(int i=0;i<4;i++)text_draw(320,336+i*36,labels[i],i==3,i==3);
}
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/tr5/tr5_title_test.inc"
#endif
void tr5_title_end(void){
 if(audio_open)mciSendStringA("close tr5title",NULL,0,NULL);audio_open=audio_enabled=0;audio_track=-1;
 if(logo)glDeleteTextures(1,&logo);tr5_font_free(&font);logo=0;
 tr5_scene_free(&scene);
 for(int i=0;i<465;i++){for(unsigned j=0;j<models[i].count;j++)if(models[i].meshes[j])glDeleteLists(models[i].meshes[j],1);memset(models+i,0,sizeof models[i]);}
 for(unsigned i=0;i<64;i++){free(items[i].poses);free(items[i].motion);memset(items+i,0,sizeof items[i]);}item_count=0;
 free(archive);archive=NULL;memset(&sequence,0,sizeof sequence);loaded=0;
}
