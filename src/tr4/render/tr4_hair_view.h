#include "../player/tr4_game_hair.h"
typedef struct {uint32_t page,attr,index[3];float uv[6];} HairFace;
typedef struct {uint32_t count,triangles;float vertices[13][6];HairFace *faces;} HairMesh;
static Tr4Hair braid[2];static Tr4HairData braid_data;static HairMesh braid_meshes[6];
static float braid_head[2][4][6];static uint8_t braid_root_map[2][4],braid_rotation_maps[48];
static uint32_t braid_tick;static int braid_clip;
static int braid_count=2;
static void close_braids(void){for(int i=0;i<6;i++){free(braid_meshes[i].faces);memset(braid_meshes+i,0,sizeof braid_meshes[i]);}memset(braid,0,sizeof braid);braid_tick=0;braid_clip=0;}
static void load_braids(void){
 close_braids();FILE *f=fopen(level_asset_path("hair.bv4"),"rb");if(!f)fail("Missing Lara hair");char magic[4];read_exact(f,magic,4);if(memcmp(magic,"T4H2",4)&&memcmp(magic,"T4H1",4))fail("Invalid Lara hair");braid_count=magic[3]=='2'?2:1;
 read_exact(f,&braid_data,196);read_exact(f,braid_data.atan,4098);read_exact(f,braid_head,(size_t)braid_count*sizeof braid_head[0]);read_exact(f,braid_root_map,(size_t)braid_count*sizeof braid_root_map[0]);read_exact(f,braid_rotation_maps,48);
 for(int i=0;i<6;i++){HairMesh *m=braid_meshes+i;read_exact(f,&m->count,4);if(m->count!=(i==5?13u:8u))fail("Invalid braid mesh");read_exact(f,m->vertices,m->count*24);read_exact(f,&m->triangles,4);if(m->triangles>1000)fail("Invalid braid faces");m->faces=allocate(m->triangles*sizeof *m->faces);read_exact(f,m->faces,m->triangles*sizeof *m->faces);for(unsigned j=0;j<m->triangles;j++){HairFace *t=m->faces+j;if(t->page>=np||t->attr>3)fail("Invalid braid texture");for(int k=0;k<3;k++)if(t->index[k]>=m->count)fail("Invalid braid vertex");}}
 if(fgetc(f)!=EOF)fail("Unexpected braid data");fclose(f);
 for(int tail=0;tail<2;tail++)tr4_hair_reset(braid+tail,&braid_data);
}
static void tick_braids(void){
 int clip=world.cut&&world.cut->phase>=2?world.cut->clip.id:0;
 /* Original 46d023 resets hair when opening each clip; 46b2a0 on exit. */
 if(player.ticks<braid_tick||!player.ticks||clip!=braid_clip)for(int tail=0;tail<2;tail++)tr4_hair_reset(braid+tail,&braid_data);
 braid_clip=clip;
 for(int tail=0;tail<braid_count;tail++)if(!tr4g_hair_step(&world,&player,&braid_data,braid,tail))fail("Cannot update Lara braid");
 braid_tick=player.ticks;
}
static void braid_vertex(float out[3],const float matrix[16],const float vertex[3]){for(int a=0;a<3;a++)out[a]=matrix[a]*vertex[0]+matrix[4+a]*vertex[1]+matrix[8+a]*vertex[2]+matrix[12+a];}
static void braid_normal(float out[3],const float matrix[16],const float normal[3]){float length=0;for(int a=0;a<3;a++){out[a]=matrix[a]*normal[0]+matrix[4+a]*normal[1]+matrix[8+a]*normal[2];length+=out[a]*out[a];}if(length>0){length=sqrtf(length);for(int a=0;a<3;a++)out[a]/=length;}}
static void draw_braids(const float head[16]){
 float view[16];glGetFloatv(GL_MODELVIEW_MATRIX,view);Tr4Geometry trig={0};memcpy(trig.trig,world.trig,sizeof trig.trig);
 for(int tail=0;tail<braid_count;tail++){
  float vertices[6][13][3],normals[6][13][3],origins[6][13][3],head_vertices[4][3],head_normals[4][3];
  for(int j=0;j<4;j++){braid_vertex(head_vertices[j],head,braid_head[tail][j]);braid_normal(head_normals[j],head,braid_head[tail][j]+3);}
  for(int i=1;i<6;i+=2){Tr4PoseMatrix fixed={{16384,0,0,0,0,16384,0,0,0,0,16384,0}};float matrix[16],eye[16];tr4_pose_rotate(&trig,&fixed,braid[tail].points[i].yaw,1);tr4_pose_rotate(&trig,&fixed,braid[tail].points[i].pitch,0);tr4_pose_float(&fixed,matrix);for(int a=0;a<3;a++)matrix[12+a]=(float)braid[tail].points[i].p[a];
   glPushMatrix();glLoadMatrixf(view);glScalef(1/1024.f,-1/1024.f,1/1024.f);glMultMatrixf(matrix);glGetFloatv(GL_MODELVIEW_MATRIX,eye);glPopMatrix();for(unsigned j=0;j<braid_meshes[i].count;j++){braid_vertex(vertices[i][j],eye,braid_meshes[i].vertices[j]);braid_normal(normals[i][j],eye,braid_meshes[i].vertices[j]+3);memcpy(origins[i][j],eye+12,12);}
  }
  int angle=(-tr4_hair_angle(&braid_data,chase.target.z-chase.position.z,chase.target.x-chase.position.x))&65520;
  for(int i=0;i<6;i+=2){for(int j=0;j<4;j++){int k=i?j:braid_root_map[tail][j];memcpy(vertices[i][k],i?vertices[i-1][4+j]:head_vertices[j],12);memcpy(normals[i][k],i?normals[i-1][4+j]:head_normals[j],12);memcpy(origins[i][k],i?origins[i-1][4+j]:head+12,12);}int rotation=tr4_hair_ring_rotation(braid+tail,i,angle);for(int j=0;j<4;j++){int k=braid_rotation_maps[rotation*12+j];memcpy(vertices[i][k],vertices[i+1][j],12);memcpy(normals[i][k],normals[i+1][j],12);memcpy(origins[i][k],origins[i+1][j],12);}}
  glPushMatrix();glLoadIdentity();
  for(int pass=0;pass<6;pass++){int mesh=pass<3?pass*2+1:(pass-3)*2;const HairMesh *m=braid_meshes+mesh;for(unsigned j=0;j<m->triangles;j++){const HairFace *t=m->faces+j;glBindTexture(GL_TEXTURE_2D,textures[t->page]);if(t->attr){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,t->attr==2?GL_ONE:GL_ONE_MINUS_SRC_ALPHA);}else glDisable(GL_BLEND);glBegin(GL_TRIANGLES);for(int k=0;k<3;k++){unsigned v=t->index[k];tr4_vertex_attribute((GLuint)tr4_mesh_offset,origins[mesh][v]);glNormal3fv(normals[mesh][v]);glTexCoord3f(t->uv[k*2],t->uv[k*2+1],0);glVertex3fv(vertices[mesh][v]);}glEnd();}}
  glPopMatrix();
 }
}
