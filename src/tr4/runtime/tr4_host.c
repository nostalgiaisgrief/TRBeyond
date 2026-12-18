#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <digitalv.h>
#define COBJMACROS
#include <dsound.h>
#include <GL/gl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "tr4_runtime.h"
#include "../input/tr4_input.h"
#include "../../platform/input/gamepad.h"
#include "../settings/tr4_options.h"
#include "../startup/tr4_startup.h"
#include "tr4_angkor.h"
#include <setjmp.h>

typedef struct { int32_t room; float p[12]; } Portal;
typedef struct { uint32_t page,attr; float v[36]; } Triangle;
typedef struct {uint32_t texture;uint8_t corner[3],pad;} TextureBinding;
typedef struct {float min[3],max[3];int32_t alternate;uint32_t np,nt;Portal *portals;GLuint list;Triangle *tri;TextureBinding *texture_bindings;int animated;} Room;
typedef struct {uint32_t bone,center;float p[3],uv[2],normal[3];} JointVertex;
typedef struct {uint32_t page,attr;JointVertex v[3];} JointTriangle;
static JointTriangle *joints[15];static uint32_t joint_count[15];
typedef struct {int32_t object,room;float p[3];} Item;
static Room *rooms;static Item *items;static GLuint *textures;
static uint32_t nr,ni,np;static int current,start_room,width=1280,height=800,alive=1;
static int menu_active=1,current_level_script=1;
static const char *current_level_name="Angkor Wat";
static void draw_menu(void);
static int inventory_active,inventory_selection;
static void draw_inventory(void);
static int show_items=0,fullbright=0,all_rooms=0,wire=0,capture=0;
static float camera[3],initial[3],yaw,pitch,initial_yaw;
static HWND window;static HDC dc;static GLuint font;
static WNDPROC host_proc;static char asset_root[2048];static jmp_buf failure;static int host_failed;
static char save_root[2048];
static char project_root[2048];
static const char *test_route;static int test_inventory;
static int test_level=1,test_secrets;
static int requested_start_level;
void tr4_angkor_start_level(int level){requested_start_level=level>0?level:1;}
void tr4_angkor_test_start(int level,int secrets){test_level=level;test_secrets=secrets;}
void tr4_angkor_test_options(const char *route,int inventory){test_route=route;test_inventory=inventory;}
static unsigned char keys[256],game_keys[256];static int visible_count;
static Tr4GWorld world;static Tr4GPlayer player;static GLuint skin[15];
static Tr4GCutClip preview_clip;static Tr4GCutClip *view_clip=&preview_clip;static int cut_visible;
static void set_cut_view(void);
static void bind_level_cutscenes(void);
static uint8_t *cut_archive;static size_t cut_archive_bytes;
static GLuint cut_hand_mesh(int joint);
static GLuint pistol_mesh(int joint);
static int free_camera=0,show_skeleton=0;static double simulation_time;
#define PI 3.14159265358979323846
static void fail(const char *message){fprintf(stderr,"TR4: %s\n",message);host_failed=1;longjmp(failure,1);}
static const char *asset_path(const char *name){
 static char path[4096];
 if(!strncmp(name,"../assets/",10))snprintf(path,sizeof path,"%s/../%s",asset_root,name+10);
 else snprintf(path,sizeof path,"%s/%s",asset_root,name);
 return path;
}
static const char *level_asset_path(const char *name){
 char relative[128];if(current_level_script==1)return asset_path(name);
 snprintf(relative,sizeof relative,"levels/%d/%s",current_level_script,name);return asset_path(relative);
}
static void read_exact(FILE *f,void *p,size_t n){if(fread(p,1,n,f)!=n)fail("Truncated viewer cache. Run build.ps1 again.");}
#include "../audio/tr4_tutorial_audio.h"
static void *allocate(size_t n){void *p=calloc(1,n?n:1);if(!p)fail("Out of memory");return p;}
#include "../render/tr4_texture_animation_view.h"
static void sound_load(void),sound_unload(void),sound_begin(void),sound_end(void),sound_silence(void);
static void load_game_lighting(void),close_game_lighting(void),tick_game_lighting(void),use_game_lighting(unsigned index,int object);
static void load_inventory_models(void);
static void load_braids(void),close_braids(void),tick_braids(void),draw_braids(const float head[16]);
static void load(void){
 FILE *f=fopen(level_asset_path("angkor.bv4"),"rb");if(!f)fail("Cannot open angkor.bv4 beside the executable. Run build.ps1.");
 char magic[4];read_exact(f,magic,4);if(memcmp(magic,"BV42",4))fail("Invalid viewer cache");
 read_exact(f,&np,4);read_exact(f,&nr,4);read_exact(f,&ni,4);read_exact(f,&start_room,4);
 if(np>256||nr>1024||ni>100000||start_room<0||(uint32_t)start_room>=nr)fail("Invalid cache counts");
 read_exact(f,initial,12);read_exact(f,&initial_yaw,4);memcpy(camera,initial,12);yaw=initial_yaw;current=start_room;
 textures=allocate(np*sizeof *textures);glGenTextures((GLsizei)np,textures);
 unsigned char *pixels=allocate(262144);
 for(uint32_t t=0;t<np;t++){
  read_exact(f,pixels,262144);for(int i=0;i<262144;i+=4){unsigned char b=pixels[i];pixels[i]=pixels[i+2];pixels[i+2]=b;}
  glBindTexture(GL_TEXTURE_2D,textures[t]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,256,256,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
 }free(pixels);rooms=allocate(nr*sizeof *rooms);
 for(uint32_t n=0;n<nr;n++){
  Room *r=&rooms[n];read_exact(f,r->min,12);read_exact(f,r->max,12);read_exact(f,&r->alternate,4);read_exact(f,&r->np,4);read_exact(f,&r->nt,4);
  if(r->np>1024||r->nt>1000000)fail("Invalid room counts");
  r->portals=allocate(r->np*sizeof *r->portals);read_exact(f,r->portals,r->np*sizeof *r->portals);
  for(uint32_t i=0;i<r->np;i++)if(r->portals[i].room<0||(uint32_t)r->portals[i].room>=nr)fail("Invalid portal destination");
  Triangle *tri=allocate(r->nt*sizeof *tri);read_exact(f,tri,r->nt*sizeof *tri);
  r->list=glGenLists(4);
  for(int bright=0;bright<2;bright++){for(int additive=0;additive<2;additive++){
   glNewList(r->list+(GLuint)(bright+additive*2),GL_COMPILE);
   for(uint32_t j=0;j<r->nt;j++){
    Triangle *t=&tri[j];if((t->attr==2)!=additive)continue;if(t->page>=np)fail("Invalid texture index");
    glBindTexture(GL_TEXTURE_2D,textures[t->page]);glBegin(GL_TRIANGLES);
    for(int v=0;v<3;v++){float *p=t->v+v*12;glColor3f(bright?1:p[5],bright?1:p[6],bright?1:p[7]);glNormal3fv(p+8);glTexCoord3f(p[3],p[4],p[11]);glVertex3fv(p);}
    glEnd();
   }glEndList();
  }}r->tri=tri;
 }items=allocate(ni*sizeof *items);read_exact(f,items,ni*sizeof *items);if(fgetc(f)!=EOF)fail("Unexpected cache trailing data");fclose(f);load_texture_animation();
}
typedef struct {float l,b,r,t;int active;} Rect;
static void load_lara(void){
 if(!tr4g_load(&world,level_asset_path("runtime.bv4")))fail("Invalid runtime cache. Run build.ps1.");tr4g_reset(&world,&player);bind_level_cutscenes();
 FILE *f=fopen(level_asset_path("lara.bv4"),"rb");if(!f)fail("Missing Lara cache");char magic[4];read_exact(f,magic,4);if(memcmp(magic,"LR43",4))fail("Invalid Lara cache");
 for(int i=0;i<15;i++){
  uint32_t n;read_exact(f,&n,4);if(n>100000)fail("Invalid skin mesh");Triangle *tri=allocate(n*sizeof *tri);read_exact(f,tri,n*sizeof *tri);skin[i]=glGenLists(1);glNewList(skin[i],GL_COMPILE);
  for(uint32_t j=0;j<n;j++){Triangle *t=tri+j;if(t->page>=np)fail("Invalid skin texture");glBindTexture(GL_TEXTURE_2D,textures[t->page]);glBegin(GL_TRIANGLES);for(int v=0;v<3;v++){float *p=t->v+12*v;glNormal3fv(p+8);glTexCoord3f(p[3],p[4],p[11]);glVertex3fv(p);}glEnd();}glEndList();free(tri);
 }
 for(int i=1;i<15;i++){read_exact(f,&joint_count[i],4);if(joint_count[i]>10000)fail("Invalid joint mesh");joints[i]=allocate(joint_count[i]*sizeof(JointTriangle));read_exact(f,joints[i],joint_count[i]*sizeof(JointTriangle));for(uint32_t j=0;j<joint_count[i];j++){if(joints[i][j].page>=np)fail("Invalid joint texture");for(int k=0;k<3;k++)if(joints[i][j].v[k].bone>=15)fail("Invalid joint binding");}}
 if(fgetc(f)!=EOF)fail("Unexpected skin trailing data");fclose(f);
 sound_load();load_braids();load_game_lighting();
}
static Room *visual_room(int room){return &rooms[world.rooms[room].variant];}
#include "../camera/tr4_camera.h"
#include "../audio/tr4_sound_output.h"
#include "../render/tr4_lighting_view.h"
#include "../render/tr4_hair_view.h"
static void draw_lara(void){
 Tr4GMatrix pose[15];
 if(cut_visible){if(!tr4g_cut_pose(&world,&view_clip->actors[0],&world.bones[0][0],15,pose))return;}
 else if(!tr4g_lara_pose(&world,&player,pose))return;
 use_game_lighting(world.nitems,0);
 glPushMatrix();
 if(cut_visible)glTranslatef(view_clip->origin[0]/1024.f,-view_clip->origin[1]/1024.f,view_clip->origin[2]/1024.f);
 else glTranslatef(player.x/1024.f,-player.y/1024.f,player.z/1024.f);
 glScalef(1/1024.f,-1/1024.f,1/1024.f);
 if(!cut_visible){glRotatef(player.yaw*(360.f/65536),0,1,0);glRotatef(player.pitch*(360.f/65536),1,0,0);glRotatef(player.roll*(360.f/65536),0,0,1);}
 glColor3f(1,1,1);
 for(int i=0;i<15;i++){if(cut_visible&&view_clip->id==27&&i==9&&view_clip->frame<283)continue;glPushMatrix();glMultMatrixf(pose[i].m);glCallList(cut_visible?cut_hand_mesh(i):pistol_mesh(i));glPopMatrix();}
 /* Original seam copying (0x47d760): shared vertices use the exact skin
    transform. Remaining knee/elbow vertices bend by half the joint angle
    (0x41d571), evaluated in floating point for this renderer. */
 float root_view[16];glGetFloatv(GL_MODELVIEW_MATRIX,root_view);tr4_uniform_int(tr4_seam_mode,1);
 for(int i=1;i<15;i++)for(uint32_t j=0;j<joint_count[i];j++){
  JointTriangle *t=&joints[i][j];glBindTexture(GL_TEXTURE_2D,textures[t->page]);glBegin(GL_TRIANGLES);
  for(int k=0;k<3;k++){JointVertex *v=&t->v[k];float x=v->p[0],y=v->p[1],z=v->p[2];const float *m=pose[v->bone].m;
   if(v->center&&(i==2||i==5||i==9||i==12)){const float *a=pose[i-1].m;float dot=a[4]*m[4]+a[5]*m[5]+a[6]*m[6];float angle=acosf(fmaxf(-1,fminf(1,dot)))*((i==2||i==5)?.5f:-.5f),sn=sinf(angle),cs=cosf(angle);float yy=cs*y-sn*z;z=sn*y+cs*z;y=yy;}
   float p[3],normal[3],offset[3];for(int r=0;r<3;r++){p[r]=m[r]*x+m[4+r]*y+m[8+r]*z+m[12+r];normal[r]=m[r]*v->normal[0]+m[4+r]*v->normal[1]+m[8+r]*v->normal[2];offset[r]=root_view[r]*m[12]+root_view[r+4]*m[13]+root_view[r+8]*m[14]+root_view[r+12];}tr4_vertex_attribute((GLuint)tr4_mesh_offset,offset);glNormal3fv(normal);glTexCoord3f(v->uv[0],v->uv[1],0);glVertex3fv(p);
  }glEnd();
 }
 if(show_skeleton){glDisable(GL_TEXTURE_2D);glDisable(GL_DEPTH_TEST);glColor3f(0,1,.3f);glPointSize(6);glBegin(GL_POINTS);for(int i=0;i<15;i++)glVertex3fv(pose[i].m+12);glEnd();glEnable(GL_DEPTH_TEST);glEnable(GL_TEXTURE_2D);}
 float head[16];glPushMatrix();glMultMatrixf(pose[14].m);glGetFloatv(GL_MODELVIEW_MATRIX,head);glPopMatrix();
 glPopMatrix();draw_braids(head);tr4_use_program(0);
}
static void draw_actor_shadow(const Tr4GPlayer *p,int size,int lara){
 if(capture&&(test_inventory&32))return;
 int32_t vertices[16][3];if(!tr4g_actor_shadow(&world,p,size,lara,vertices))return;
 /* Original 4b3d74 topology omits the four corners of the 4x4 grid. */
 static const unsigned char faces[14][3]={{4,1,5},{5,1,6},{6,1,2},{6,2,7},{8,4,9},{9,4,5},{9,5,10},{10,5,6},{10,6,11},{11,6,7},{13,8,9},{13,9,14},{14,9,10},{14,10,11}};
 tr4_use_program(0);glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT);
 glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);glColor4ub(0,0,0,79);
 glBegin(GL_TRIANGLES);for(int i=0;i<14;i++)for(int j=0;j<3;j++){const int32_t *v=vertices[faces[i][j]];glVertex3f(v[0]/1024.f,-v[1]/1024.f,v[2]/1024.f);}glEnd();glPopAttrib();
}
static void draw_lara_shadow(void){
 if(!cut_visible&&world.rope_control.rope<0)draw_actor_shadow(&player,160,1);
}
static Rect bounds[1024];


/* 48fdc0 rotates the screen axes by the sampled table angle
   (4096 directions). In OpenGL's Y-up space positive roll is CCW. */
static float view_roll(void){
 return fly_view&&!free_camera?(float)((int16_t)world.fly.roll&~15)*(float)(2*PI/65536):0;
}
static Rect project_portal(Portal *p,Rect parent){
 Rect b={1,1,-1,-1,1};float sy=sinf(yaw),cy=cosf(yaw),sp=sinf(pitch),cp=cosf(pitch);
 float f=1/tanf((float)(camera_fov*PI/360)),aspect=(cut_visible||fly_view)?4.f/3.f:(float)width/height;
 float roll=view_roll(),sr=sinf(roll),cr=cosf(roll);
 float points[8][3],clipped[8][3];int count=4,out=0;
 for(int i=0;i<4;i++){float dx=p->p[i*3]-camera[0],dy=p->p[i*3+1]-camera[1],dz=p->p[i*3+2]-camera[2];float z=sy*dx+cy*dz;
  float x=cy*dx-sy*dz,y=cp*dy-sp*z;
  points[i][0]=cr*x-sr*y;points[i][1]=sr*x+cr*y;points[i][2]=sp*dy+cp*z;}
 for(int i=0;i<count;i++){float *a=points[i],*c=points[(i+1)%count];int ai=a[2]>=.02f,ci=c[2]>=.02f;
  if(ai)memcpy(clipped[out++],a,12);
  if(ai!=ci){float q=(.02f-a[2])/(c[2]-a[2]);for(int j=0;j<3;j++)clipped[out][j]=a[j]+q*(c[j]-a[j]);out++;}}
 if(out<3){b.active=0;return b;}
 for(int i=0;i<out;i++){float x=f*clipped[i][0]/(aspect*clipped[i][2]),y=f*clipped[i][1]/clipped[i][2];b.l=fminf(b.l,x);b.r=fmaxf(b.r,x);b.b=fminf(b.b,y);b.t=fmaxf(b.t,y);}
 b.l=fmaxf(b.l,parent.l);b.r=fminf(b.r,parent.r);b.b=fmaxf(b.b,parent.b);b.t=fminf(b.t,parent.t);b.active=b.l<b.r&&b.b<b.t;return b;
}
static void visibility(void){
 memset(bounds,0,sizeof bounds);bounds[current]=(Rect){-1,-1,1,1,1};
 if(all_rooms){for(uint32_t i=0;i<nr;i++)bounds[i]=(Rect){-1,-1,1,1,1};return;}
 for(uint32_t pass=0;pass<nr;pass++){int changed=0;
  for(uint32_t i=0;i<nr;i++) { if(!bounds[i].active)continue; for(uint32_t j=0;j<visual_room((int)i)->np;j++){
   Portal *p=&visual_room((int)i)->portals[j];Rect b=project_portal(p,bounds[i]);if(!b.active)continue;Rect *old=&bounds[p->room];
   if(!old->active){*old=b;changed=1;}else if(b.l<old->l-.0001f||b.b<old->b-.0001f||b.r>old->r+.0001f||b.t>old->t+.0001f){old->l=fminf(old->l,b.l);old->b=fminf(old->b,b.b);old->r=fmaxf(old->r,b.r);old->t=fmaxf(old->t,b.t);changed=1;}
  }}
  if(!changed)break;
 }
}
#include "../render/tr4_items_view.h"
#include "../media/tr4_cutscene_view.h"

static void verify_view_handedness(void){
 /* Check the actual OpenGL matrix, independently of portal projection. The
    original controller increases yaw for right and decreases it for left. */
 GLfloat m[16];glGetFloatv(GL_MODELVIEW_MATRIX,m);
 float sr=sinf(view_roll()),cr=cosf(view_roll());
 float x=cr*m[0]+sr*m[1],z=cr*m[8]+sr*m[9];
 float left=x*sinf(yaw-.1f)+z*cosf(yaw-.1f);
 float right=x*sinf(yaw+.1f)+z*cosf(yaw+.1f);
 if(left>=-.09f||right<=.09f)fail("View handedness regression: turn directions are reversed");
}
static void draw_room(Room *r,int additive){
 submit_water((unsigned)(r-rooms));
 unsigned nearby[32],count=0;
 const float range=18.f/4; /* 4361a0 stores the falloff as 18 << 8 game units. */
 float center[32][3];
 for(unsigned n=0;!fullbright&&n<world.temple_light_count;n++){
  center[n][0]=world.temple_lights[n].x/1024.f;center[n][1]=-world.temple_lights[n].y/1024.f;center[n][2]=world.temple_lights[n].z/1024.f;
  int axis=0;for(;axis<3;axis++)if(center[n][axis]+range<r->min[axis]||center[n][axis]-range>r->max[axis])break;
  if(axis==3)nearby[count++]=n;
 }
 if(!count&&!r->animated){glCallList(r->list+(GLuint)(fullbright+additive*2));return;}
 for(unsigned j=0;j<r->nt;j++){
  Triangle *tri=&r->tri[j];const TextureBinding *binding=r->texture_bindings+j;unsigned source=animated_texture_source(binding->texture);const AnimatedTexture *tex=animated_textures+source;
  if((tri->attr==2)!=additive)continue;glBindTexture(GL_TEXTURE_2D,textures[texture_groups[binding->texture]>=0?tex->page:tri->page]);glBegin(GL_TRIANGLES);
  for(int v=0;v<3;v++){
   const float *p=&tri->v[v*12];float red=0,cyan=0;
   for(unsigned i=0;i<count;i++){
    unsigned n=nearby[i];float x=p[0]-center[n][0],y=p[1]-center[n][1],z=p[2]-center[n][2];
    float dist2=x*x+y*y+z*z;if(dist2>=range*range)continue;
    float strength=(1-sqrtf(dist2)/range)/255;
    red+=strength*world.temple_lights[n].red;cyan+=strength*world.temple_lights[n].cyan;
   }
   float u=p[3],tv=p[4];if(texture_groups[binding->texture]>=0){unsigned corner=binding->corner[v];u=tex->uv[corner*2];tv=tex->uv[corner*2+1];if(texture_groups[binding->texture]<(int)texture_uv_groups&&texture_uv_speed&&!(capture&&(test_inventory&128)))tv=tr4g_texture_v(tex->uv[1],player.ticks,texture_uv_speed,(int)corner);}
   glColor3f(fullbright?1:p[5]+red,fullbright?1:p[6]+cyan,fullbright?1:p[7]+cyan);glNormal3fv(p+8);glTexCoord3f(u,tv,p[11]);glVertex3fv(p);
  }
  glEnd();
 }
}
static void draw(void){
 if(menu_active){draw_menu();return;}
 glViewport(0,0,width,height);glClearColor(.06f,.08f,.11f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();double top=.03*tan(camera_fov*PI/360);double aspect=(cut_visible||fly_view)?4./3.:(double)width/height;glFrustum(-top*aspect,top*aspect,-top,top,.03,300);
 /* Cache coordinates flip original Y but retain original +Z forward. Reflect
    view X to preserve the game's handedness: positive yaw turns screen-right.
    Portal projection above must use the same right vector (cos yaw, -sin yaw). */
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();glRotatef(view_roll()*(float)(180/PI),0,0,1);glScalef(-1,1,1);glRotatef(-pitch*(float)(180/PI),1,0,0);glRotatef(180-yaw*(float)(180/PI),0,1,0);glTranslatef(-camera[0],-camera[1],-camera[2]);
 glGetFloatv(GL_MODELVIEW_MATRIX,lighting_view);
 submit_fog();
 for(unsigned i=0;i<8;i++){
  GLfloat p[4]={0,0,0,1},color[4]={0,0,0,1};float range=0;
  if(i<world.nflames){const Tr4GFlame *f=world.flames+i;p[0]=f->x/1024.f;p[1]=-f->y/1024.f;p[2]=f->z/1024.f;color[0]=f->red/255.f;color[1]=f->green/255.f;color[2]=f->blue/255.f;range=f->radius*160/1024.f;}
  glLightfv(GL_LIGHT0+i,GL_POSITION,p);glLightfv(GL_LIGHT0+i,GL_DIFFUSE,color);glLightf(GL_LIGHT0+i,GL_CONSTANT_ATTENUATION,range);
 }
 if(capture)verify_view_handedness();
 tr4_use_program(tr4_light_program);tr4_uniform_int(tr4_object_mode,0);
 glEnable(GL_DEPTH_TEST);glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.5f);glDisable(GL_CULL_FACE);
 glPolygonMode(GL_FRONT_AND_BACK,wire?GL_LINE:GL_FILL);visibility();visible_count=0;glEnable(GL_SCISSOR_TEST);
 for(int additive=0;additive<2;additive++){if(additive){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glDepthMask(GL_FALSE);}else{glDisable(GL_BLEND);glDepthMask(GL_TRUE);}
 for(uint32_t i=0;i<nr;i++)if(bounds[i].active){Rect b=bounds[i];int x=(int)((b.l+1)*width*.5f),y=(int)((b.b+1)*height*.5f);int right=(int)ceilf((b.r+1)*width*.5f),topi=(int)ceilf((b.t+1)*height*.5f);
  glScissor(x,y,right-x,topi-y);draw_room(visual_room((int)i),additive);if(!additive)visible_count++;}}
 glDepthMask(GL_TRUE);glDisable(GL_BLEND);
 glDisable(GL_SCISSOR_TEST);draw_items();tr4_use_program(0);draw_platform_debris();draw_lara_shadow();draw_lara();if(cut_visible)draw_clip_actors(view_clip,item_models);draw_darts();draw_seth_effects();draw_ropes();draw_fire();glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
 if(show_items){glColor3f(1,.6f,.1f);glBegin(GL_LINES);for(uint32_t i=0;i<ni;i++)if(items[i].room>=0&&(uint32_t)items[i].room<nr&&bounds[items[i].room].active){float *p=items[i].p;glVertex3f(p[0]-.15f,p[1],p[2]);glVertex3f(p[0]+.15f,p[1],p[2]);glVertex3f(p[0],p[1],p[2]);glVertex3f(p[0],p[1]+.75f,p[2]);}glEnd();}
 glDisable(GL_DEPTH_TEST);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,width,height,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 int bars=world.cut&&world.cut->bars?world.cut->bars:tutorial_letterbox;
 if(world.temple_flash==2||(world.temple_flash&&(world.rooms[current].flags&32))){
  glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);
  if(world.temple_flash==2)glColor4ub(128,255,255,32);else glColor4ub(64,128,128,32);glBegin(GL_QUADS);glVertex2i(0,0);glVertex2i(width,0);glVertex2i(width,height);glVertex2i(0,height);glEnd();glDisable(GL_BLEND);
 }
 if(world.fly.bars>bars)bars=world.fly.bars;
 if(bars){int bar=bars*height/480;glColor3f(0,0,0);glBegin(GL_QUADS);glVertex2i(0,0);glVertex2i(width,0);glVertex2i(width,bar);glVertex2i(0,bar);glVertex2i(0,height-bar);glVertex2i(width,height-bar);glVertex2i(width,height);glVertex2i(0,height);glEnd();}
 int fade=world.cut&&world.cut->fade?world.cut->fade:tutorial_fade;
 if(fade){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(0,0,0,fade/255.f);glBegin(GL_QUADS);glVertex2i(0,0);glVertex2i(width,0);glVertex2i(width,height);glVertex2i(0,height);glEnd();glDisable(GL_BLEND);}
 if(cut_visible){glFlush();return;}
 if(inventory_active)draw_inventory();glFlush();
}
static void select_room(int delta){current=(current+delta+(int)nr)%(int)nr;Room *r=visual_room(current);for(int i=0;i<3;i++)camera[i]=(r->min[i]+r->max[i])*.5f;pitch=0;}
static void unload_game(void){
 close_game_lighting();close_braids();
 cut_visible=0;view_clip=&preview_clip;
 sound_unload();
 for(uint32_t j=0;j<nr;j++){glDeleteLists(rooms[j].list,4);free(rooms[j].portals);free(rooms[j].tri);free(rooms[j].texture_bindings);}
 close_texture_animation();
 free(rooms);rooms=NULL;free(items);items=NULL;glDeleteTextures((GLsizei)np,textures);free(textures);textures=NULL;
 for(int j=0;j<15;j++){glDeleteLists(skin[j],1);skin[j]=0;free(joints[j]);joints[j]=NULL;joint_count[j]=0;}
 for(int j=0;j<465;j++)for(uint32_t k=0;k<item_models[j].count;k++)glDeleteLists(item_models[j].mesh[k],1);
 memset(item_models,0,sizeof item_models);free(effect_sprites);effect_sprites=NULL;effect_sprite_count=0;tr4g_free(&world);nr=ni=np=0;memset(bounds,0,sizeof bounds);
}
#include "../ui/tr4_menu.h"
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(movie_playing&&(m==WM_KEYDOWN||m==WM_KEYUP))return 0;
 switch(m){case WM_CLOSE:alive=0;return 0;case WM_SIZE:width=LOWORD(l);height=HIWORD(l);if(height<1)height=1;if(width<1)width=1;return 0;
 case WM_KILLFOCUS:memset(keys,0,sizeof keys);memset(game_keys,0,sizeof game_keys);memset(inventory_down,0,sizeof inventory_down);memset(inventory_held,0,sizeof inventory_held);return 0;
 case WM_SYSKEYDOWN:if(w==VK_F4){SendMessageA(h,WM_CLOSE,0,0);return 0;} /* Stop this loop, not only the launcher. */
 /* fall through: Alt is the original jump key, including key-up events. */
 case WM_KEYDOWN:if(world.cut&&world.cut->phase){if(w==VK_F10)alive=0;return 0;}if(menu_active){
  unsigned nav=tr4_menu_scan(((l>>16)&127)|((l&(1L<<24))?128:0),tr4_options.scan);
  if(nav && !(l&(1L<<30)))menu_key(nav==1?VK_UP:nav==2?VK_DOWN:nav==4?VK_LEFT:nav==8?VK_RIGHT:nav==256?VK_ESCAPE:nav==0x100000?VK_RETURN:w);
  return 0;
 }if(inventory_active){if(l&(1L<<30))return 0;if(inventory_bind_key(((l>>16)&127)|((l&(1L<<24))?128:0)))return 0;inventory_scan_input(((l>>16)&127)|((l&(1L<<24))?128:0),1);return 0;}game_keys[((l>>16)&127)|((l&(1L<<24))?128:0)]=1;if(w<256){keys[w]=1;if(capture&&!(l&(1L<<30))){if(w==VK_F10)alive=0;if(w=='I')show_items^=1;if(w=='L')fullbright^=1;if(w==VK_F8)all_rooms^=1;if(w=='F')wire^=1;
 if(w=='B')show_skeleton^=1;if(w==VK_TAB){free_camera^=1;simulation_time=0;camera_reset=1;}if(free_camera&&w==VK_PRIOR)select_room(-1);if(free_camera&&w==VK_NEXT)select_room(1);if(w==VK_HOME){tutorial_audio_stop();sound_reset();tr4g_scene_start(&world,&player);camera_reset=1;current=start_room;memcpy(camera,initial,12);yaw=initial_yaw;pitch=0;simulation_time=0;}}}return 0;
 case WM_SYSKEYUP:case WM_KEYUP:if(inventory_active){inventory_scan_input(((l>>16)&127)|((l&(1L<<24))?128:0),0);return 0;}game_keys[((l>>16)&127)|((l&(1L<<24))?128:0)]=0;if(w<256)keys[w]=0;return 0;
 case WM_SYSCHAR:return 0;
 default:return CallWindowProcA(host_proc,h,m,w,l);}
}

int tr4_angkor_available(const char *base){char path[2048];snprintf(path,sizeof path,"%s/Source/TR4/PC/LEVELS/ANGKOR1/NATIVE/runtime.bv4",base);FILE *f=fopen(path,"rb");if(!f)return 0;fclose(f);return 1;}
static int start_from_slot=-1;
void tr4_angkor_start_from_slot(int slot){start_from_slot=slot>=0&&slot<TOMB_MANUAL_SLOTS?slot:-1;}
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/tr4_route_test.h"
#include "../../../tests/tr4_effects_test.h"
#else
static void route_commands(void){fail("TR4 route tests require a build made with -BuildOnly -RunTests");}
static void route_observe(FILE *out){(void)out;fail("TR4 route tracing requires a build made with -BuildOnly -RunTests");}
static void seth_effect_fixture(const char *name){(void)name;fail("TR4 visual fixtures require a build made with -BuildOnly -RunTests");}
#endif
int tr4_angkor_run(HWND host,HDC display,const char *base,int hidden,int ticks,unsigned input,const char *shot){
 tr4_options_load(base,hidden);
 window=host;dc=display;capture=hidden;alive=1;host_failed=0;menu_active=0;current_level_script=1;inventory_active=0;inventory_page=0;inventory_selection=0;free_camera=0;camera_reset=1;cinematic=fly_view=cut_visible=0;simulation_time=0;memset(keys,0,sizeof keys);memset(game_keys,0,sizeof game_keys);memset(failed_tracks,0,sizeof failed_tracks);
 snprintf(asset_root,sizeof asset_root,"%s/Source/TR4/PC/LEVELS/ANGKOR1/NATIVE",base);
 snprintf(project_root,sizeof project_root,"%s",base);
 snprintf(save_root,sizeof save_root,"%s/%s",base,hidden?"build":"saves");CreateDirectoryA(save_root,NULL);
 if(!hidden){snprintf(save_root,sizeof save_root,"%s/saves/TR4",base);CreateDirectoryA(save_root,NULL);}
 inventory_combine=-1;tutorial_fade=tutorial_letterbox=0;credits_active=0;
 show_items=fullbright=all_rooms=wire=show_skeleton=0;
 host_proc=(WNDPROC)GetWindowLongPtrA(window,GWLP_WNDPROC);
 if(!setjmp(failure)){
  HFONT face=CreateFontA(-16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,ANSI_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,FF_DONTCARE,"Consolas");HGDIOBJ old=SelectObject(dc,face);font=glGenLists(256);wglUseFontBitmapsA(dc,0,256,font);SelectObject(dc,old);DeleteObject(face);
  if(!tr4_lighting_open())fail("Cannot initialize TR4 lighting");
  for(int i=0;i<8;i++)glLightf(GL_LIGHT0+(GLenum)i,GL_CONSTANT_ATTENUATION,0);
  load();load_lara();load_items();load_menu();world.tutorial.enabled=1;tr4g_scene_start(&world,&player);tick_braids();tick_game_lighting();follow_lara(1.f/30);
  int report_start=requested_start_level!=0;
  int initial_level=requested_start_level?requested_start_level:hidden?test_level:1;requested_start_level=0;
  if(initial_level>=2){if(!launch_script_level(initial_level))fail("Selected starting level unavailable");world.secrets=hidden?(uint8_t)test_secrets:0;tr4g_level_arrival(&world,&player,hidden&&initial_level==2&&test_secrets==8?1:0);tick_braids();tick_game_lighting();follow_lara(1.f/30);}
  if(start_from_slot>=0){inventory_slot=start_from_slot;start_from_slot=-1;if(!load_slot())fail(inventory_message);tick_braids();tick_game_lighting();follow_lara(1.f/30);}
  if(hidden&&report_start)printf("TR4 loaded script level %d: %s\n",current_level_script,current_level_name);
  SetWindowLongPtrA(window,GWLP_WNDPROC,(LONG_PTR)proc);
  if(hidden){
   const char *effect_fixture=getenv("TR4_EFFECT_FIXTURE");if(effect_fixture&&*effect_fixture)seth_effect_fixture(effect_fixture);
   int commands=test_route&&!strcmp(test_route,"-");if(commands){route_commands();if(current_level_script==4&&effect_fixture&&!strcmp(effect_fixture,"mummy")){cut_visible=cinematic=fly_view=0;free_camera=1;current=3;camera[0]=43000.f/1024;camera[1]=6300.f/1024;camera[2]=82100.f/1024;yaw=(float)atan2(-504.,1356.);pitch=-.28f;camera_fov=60;}if(current_level_script==3&&effect_fixture&&strcmp(effect_fixture,"burn")){cut_visible=cinematic=fly_view=0;free_camera=1;current=106;camera[0]=40448.f/1024;camera[1]=1056.f/1024;camera[2]=38200.f/1024;yaw=(float)atan2(-1024.,1224.);pitch=0;camera_fov=60;}}
   FILE *route=test_route&&!commands?fopen(test_route,"r"):NULL;if(test_route&&!commands&&!route)fail("Cannot open hidden input route");
   const char *trace_path=getenv("TR4_ROUTE_TRACE");FILE *trace=trace_path?fopen(trace_path,"w"):NULL;
   for(int i=0;!commands&&(i<ticks||route);i++){
    if(route&&fscanf(route,"%u",&input)!=1)break;
    tutorial_audio_silent_frame();tutorial_audio_tick();tr4g_scene_tick(&world,&player,input);tutorial_audio_tick();
    if(route&&player.health<=0)fail("Lara died during hidden input route");
    if(world.next_level){printf("Hidden natural exit %d -> %d: ticks %u skulls %u health %d\n",current_level_script,world.next_level,player.ticks,world.secrets,player.health);if(!follow_level_exit())fail("Unsupported hidden level exit");}
    tick_braids();tick_game_lighting();follow_lara(1.f/30);if(trace)route_observe(trace);
   }
   if(trace)fclose(trace);
   if(route)fclose(route);
   if(test_level==3&&test_route&&!commands&&current_level_script==3){
    if(world.items[23].pose.health>0||world.items[28].pose.health>0||player.health<=0)fail("Tomb of Seth opening combat failed");
    if(braid_count!=1||world.tutorial.enabled||!item_models[1].count||!item_models[37].count)fail("Tomb of Seth adult/actor setup failed");
    puts("Tomb of Seth opening passed: two scorpions defeated, adult Lara and guide models loaded");
   }
   if(test_inventory&4){
    static const int waypoints[4][2]={{10752,86600},{7168,86600},{7168,80000},{7168,75000}};int target=0;
    for(int i=0;i<12000&&target<4;i++){
     int dx=waypoints[target][0]-player.x,dz=waypoints[target][1]-player.z;
     if((int64_t)dx*dx+(int64_t)dz*dz<200*200){printf("Opening waypoint %d room %d tick %u\n",target,player.room,player.ticks);target++;continue;}
     int wanted=(int)lrint(atan2((double)dx,(double)dz)*65536/(2*PI));int delta=(int16_t)(wanted-player.yaw),steer=delta-player.turn*2;
     unsigned controls=steer< -500?4:steer>500?8:0;if(abs(delta)<2500)controls|=1;
     tutorial_audio_silent_frame();tutorial_audio_tick();tr4g_scene_tick(&world,&player,controls);tutorial_audio_tick();tick_braids();tick_game_lighting();follow_lara(1.f/30);
    }
    if(target!=4){fprintf(stderr,"Opening stalled: target %d room %d xyz %d %d %d guide %d lock %d track %d\n",target,player.room,player.x,player.y,player.z,world.items[4].guide.sequence,world.tutorial.locked,world.tutorial.active_track);fail("Opening route failed");}
    puts("Opening route passed with guide, collision, triggers and timed dialogue enabled");
   }
   if(test_inventory&1){
    Tr4Options before=tr4_options;Tr4GPlayer paused_player=player;
    inventory_begin(1);inventory_test_press(VK_DOWN);inventory_test_press(VK_RETURN);
    if(inventory_dialog!=4)fail("Pause options navigation failed");
    inventory_test_press(VK_DOWN);inventory_test_press(VK_RIGHT);
    if(tr4_options.music!=before.music+1)fail("Music control failed");
    inventory_test_press(VK_DOWN);inventory_test_press(VK_LEFT);
    if(tr4_options.sfx!=before.sfx-1||sound_setting!=tr4_options.sfx)fail("SFX control failed");
    inventory_test_press(VK_DOWN);inventory_test_press(VK_RIGHT);
    if(tr4_options.quality!=2)fail("Sound quality control failed");
    inventory_test_press(VK_DOWN);inventory_test_press(VK_LEFT);
    if(tr4_options.targeting)fail("Targeting control failed");
    for(int i=0;i<4;i++)inventory_test_press(VK_UP);
    inventory_test_press(VK_RETURN);inventory_test_press(VK_RETURN);
    if(inventory_dialog!=5||!inventory_binding||!inventory_bind_key(17)||tr4_options.scan[0]!=17)fail("Control remap failed");
    unsigned char test_keys[256]={0};test_keys[17]=1;
    if(!(tr4g_bound_input(test_keys,tr4_options.scan)&1))fail("Remapped forward failed");
    for(int i=0;i<90;i++)inventory_tick();
    if(memcmp(&paused_player,&player,sizeof player))fail("Pause advanced player state");
    inventory_test_press(VK_ESCAPE);inventory_test_press(VK_ESCAPE);inventory_test_press(VK_ESCAPE);
    if(inventory_active)fail("Pause resume failed");tr4_options=before;sound_setting=before.sfx;
    puts("Pause freeze/resume, all option controls and physical key rebinding passed");
    player.health=400;world.inventory[369]=2;inventory_begin(0);inventory_test_select(21);inventory_test_press(VK_RETURN);
    if(player.health!=900||world.inventory[369]!=1||inventory_active)fail("Inventory medipack test failed");
    Tr4GPlayer saved=player;
    for(int slot=0;slot<TOMB_MANUAL_SLOTS;slot++){
     inventory_begin(0);inventory_test_select(26);inventory_test_press(VK_RETURN);
     for(int n=inventory_slot;n<slot;n++)inventory_test_press(VK_DOWN);
     player.health=(int16_t)(800+slot);inventory_test_press(VK_RETURN);
     if(inventory_active||strcmp(inventory_message,"Game saved"))fail("Inventory save test failed");
     uint32_t seconds=0;if(tr4g_saved_number(save_slot_path())!=(unsigned)slot+1||!tr4g_saved_time(save_slot_path(),&seconds)||seconds!=player.ticks/30)fail("Save presentation metadata failed");
    }
    for(int slot=TOMB_MANUAL_SLOTS-1;slot>=0;slot--){
     player.x=saved.x+1024;player.health=1;world.inventory[369]=0;
     inventory_begin(0);inventory_test_select(25);inventory_test_press(VK_RETURN);
     for(int n=inventory_slot;n>slot;n--)inventory_test_press(VK_UP);
     inventory_test_press(VK_RETURN);
     if(inventory_active||player.x!=saved.x||player.y!=saved.y||player.z!=saved.z||player.health!=800+slot||world.inventory[369]!=1)fail("Inventory load test failed");
     if(!DeleteFileA(save_slot_path()))fail("Cannot remove hidden test save");
    }
    inventory_begin(0);inventory_test_select(26);inventory_test_press(VK_RETURN);inventory_test_press(VK_ESCAPE);
    if(!inventory_active||inventory_dialog)fail("Inventory save cancel test failed");
    inventory_test_press(VK_ESCAPE);if(inventory_active)fail("Inventory close test failed");
    tick_braids();tick_game_lighting();follow_lara(1.f/30);
    printf("Angkor 3D inventory navigation, medipack, 16 independent save/load slots and cancel passed\n");
   }
   if(test_inventory&64){cut_visible=cinematic=fly_view=0;free_camera=1;current=20;camera[0]=7168.f/1024;camera[1]=0;camera[2]=86552.f/1024;yaw=-(float)PI/2;pitch=0;camera_fov=80;}
   if(test_inventory&(8|512|1024)){inventory_begin((test_inventory&(512|1024))!=0);if(test_inventory&1024){inventory_test_press(VK_DOWN);inventory_test_press(VK_RETURN);}for(int i=0;i<8;i++)inventory_tick();}
   RECT client;GetClientRect(window,&client);width=client.right;height=client.bottom;draw();glFinish();
   if(glGetError()!=GL_NO_ERROR)fail("Angkor hidden rendering failed");
   if(shot){unsigned char *pixels=allocate((size_t)width*height*3);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,pixels);FILE *f=fopen(shot,"wb");if(!f)fail("Cannot write Angkor capture");fprintf(f,"P6\n%d %d\n255\n",width,height);for(int row=height-1;row>=0;row--)fwrite(pixels+(size_t)row*width*3,3,(size_t)width,f);fclose(f);free(pixels);}
   int guide_item=current_level_script==3?31:current_level_script==2?(world.items[27].active?27:16):4;
   printf("%s ticks %u room %d position %d %d %d animation %d guide %d health %d\n",current_level_script==3?"Tomb of Seth":current_level_script==2?"Race":"Angkor",player.ticks,player.room,player.x,player.y,player.z,player.animation,world.items[guide_item].guide.sequence,player.health);
   if(test_inventory&2){
    int destination=current_level_script==2?3:2;
    uint8_t secrets=world.secrets;world.next_level=destination;world.next_level_timer=0;
    if(!follow_level_exit()||current_level_script!=destination||world.script_level!=destination||world.secrets!=secrets)fail("Level exit handoff failed");
    for(int i=0;i<120;i++){tutorial_audio_silent_frame();tutorial_audio_tick();tr4g_scene_tick(&world,&player,0);tutorial_audio_tick();tick_braids();tick_game_lighting();follow_lara(1.f/30);}
    draw();glFinish();if(glGetError()!=GL_NO_ERROR)fail("Level handoff rendering failed");
    if(destination==3&&((world.level_flags&1)||braid_count!=1||world.tutorial.enabled))fail("Tomb of Seth arrival state failed");
    printf("Exit handoff reached script level %d with %d braid(s), health %d\n",destination,braid_count,player.health);
    inventory_begin(1);inventory_test_press(VK_DOWN);inventory_test_press(VK_DOWN);inventory_test_press(VK_RETURN);
    if(!menu_active||inventory_active)fail("Return to title failed");
    puts("Level exit and return to title passed");
   }
   if(getenv("TR4_CLOSE_TEST")){
    Tr4GCutFlow *saved_cut=world.cut,close_cut={0};close_cut.phase=1;
    for(int state=0;state<5;state++){
     alive=1;menu_active=state==1;inventory_active=state==2;movie_playing=state==4;world.cut=state==3?&close_cut:saved_cut;
     SendMessageA(window,WM_SYSKEYDOWN,VK_F4,(LPARAM)((1u<<29)|(0x3eu<<16)|1u));
     world.cut=saved_cut;
     if(alive)fail("Alt+F4 did not stop the active TR4 loop");
    }
    menu_active=inventory_active=movie_playing=0;
    alive=1;SendMessageA(window,WM_CLOSE,0,0);if(alive)fail("Close button did not stop TR4");
    puts("PASS TR4 Alt+F4 in gameplay, menus, inventory, cutscene and movie state; normal close cleanup");
   }
  }else{
   LARGE_INTEGER freq,last,now;QueryPerformanceFrequency(&freq);QueryPerformanceCounter(&last);
   pad_init();
   unsigned last_pad=launcher_pad();
   int was_open=0;
   while(alive&&!menu_active){
    MSG msg;while(PeekMessageA(&msg,NULL,0,0,PM_REMOVE)){if(msg.message==WM_QUIT){alive=0;break;}TranslateMessage(&msg);DispatchMessageA(&msg);}if(!alive)break;
    QueryPerformanceCounter(&now);double dt=fmin(.1,(double)(now.QuadPart-last.QuadPart)/freq.QuadPart);last=now;
    unsigned pad=launcher_pad();
    if(GetActiveWindow()!=window){last_pad=pad;was_open=0;simulation_time=0;MsgWaitForMultipleObjectsEx(0,NULL,30,QS_ALLINPUT,MWMO_INPUTAVAILABLE);continue;}
    if(inventory_active && was_open){
     const unsigned bits[]={TOMB_MENU_UP,TOMB_MENU_DOWN,TOMB_RING_LEFT,TOMB_RING_RIGHT,TOMB_RING_SELECT,TOMB_RING_BACK};
     const int vk[]={VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT,VK_RETURN,VK_ESCAPE};
     for(int i=0;i<6 && inventory_active;i++)if((last_pad^pad)&bits[i])inventory_input(vk[i],(pad&bits[i])!=0);
    }
    was_open=inventory_active;
    last_pad=pad;
    if(inventory_active){simulation_time=0;inventory_time+=dt;while(inventory_time>=1./30){inventory_tick();inventory_time-=1./30;}}else{
     simulation_time+=dt;unsigned controls=tr4g_bound_input(game_keys,tr4_options.scan);
     if(controls&(256|8192)){inventory_begin((controls&8192)!=0);continue;}
     while(simulation_time>=1./30){tutorial_audio_tick();sound_begin();tr4g_scene_tick(&world,&player,controls);if(inventory_request()){sound_end();break;}if(world.next_level){if(!follow_level_exit())fail("Unsupported level exit");break;}tutorial_audio_tick();tick_braids();tick_game_lighting();follow_lara(1.f/30);sound_end();simulation_time-=1./30;}
     follow_lara((float)dt);
    }
    RECT client;GetClientRect(window,&client);width=client.right;height=client.bottom;draw();SwapBuffers(dc);Sleep(1);
   }
  }
 }
 if(!hidden)pad_close();
 SetWindowLongPtrA(window,GWLP_WNDPROC,(LONG_PTR)host_proc);
 if(inventory_background)glDeleteTextures(1,&inventory_background);inventory_background=0;
 tutorial_audio_stop();free_menu();unload_game();tr4_lighting_close();free(cut_archive);cut_archive=NULL;cut_archive_bytes=0;
 if(font)glDeleteLists(font,256);font=0;
 memset(menu_strings,0,sizeof menu_strings);menu_logo=menu_font=menu_scene=0;menu_textures=NULL;menu_np=0;
 glDisable(GL_SCISSOR_TEST);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);glDisable(GL_DEPTH_TEST);glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
 return host_failed?1:alive?0:2;
}
