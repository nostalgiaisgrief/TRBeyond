#ifndef TR4_TITLE_LIGHTING_H
#define TR4_TITLE_LIGHTING_H
/* Original room normals (472f50), Direct3D 3 point-light falloff, and
   saturated prelight + diffuse/specular split (4724c0 / 484a20).
   Object mode adds the original ambient, room lights and shadow adjustment. */
typedef GLuint (APIENTRY *Tr4CreateShader)(GLenum);
typedef void (APIENTRY *Tr4ShaderSource)(GLuint,GLsizei,const char *const *,const GLint *);
typedef void (APIENTRY *Tr4ShaderCall)(GLuint);
typedef void (APIENTRY *Tr4GetShader)(GLuint,GLenum,GLint *);
typedef GLuint (APIENTRY *Tr4CreateProgram)(void);
typedef void (APIENTRY *Tr4AttachShader)(GLuint,GLuint);
static Tr4ShaderCall tr4_use_program,tr4_delete_program;
static GLuint tr4_light_program;
typedef GLint (APIENTRY *Tr4UniformLocation)(GLuint,const char *);
typedef void (APIENTRY *Tr4UniformInt)(GLint,GLint);
typedef void (APIENTRY *Tr4UniformVector)(GLint,GLsizei,const GLfloat *);
typedef void (APIENTRY *Tr4VertexAttribute)(GLuint,const GLfloat *);
static Tr4UniformInt tr4_uniform_int;
static Tr4UniformVector tr4_uniform_vector;
static Tr4VertexAttribute tr4_vertex_attribute;
static GLint tr4_seam_mode,tr4_mesh_offset,tr4_lara_mode;
static GLint tr4_object_mode,tr4_object_count,tr4_object_ambient,tr4_object_positions,tr4_object_colors,tr4_object_directions,tr4_object_sample;
static GLint tr4_fog_count,tr4_fog_bulbs,tr4_fog_density;
static GLint tr4_water_table,tr4_water_view,tr4_water_wibble;
static void tr4_gl_proc(void *target,size_t bytes,const char *name){
 PROC address=wglGetProcAddress(name);uintptr_t value=0;
 _Static_assert(sizeof address==sizeof value,"Windows GL procedure pointer");
 memcpy(&value,&address,sizeof value);if(value<=3||value==UINTPTR_MAX)address=NULL;
 if(bytes==sizeof address)memcpy(target,&address,bytes);
}
#define TR4_GL_LOAD(variable,name) tr4_gl_proc(&(variable),sizeof(variable),name)
static int tr4_lighting_open(void){
 Tr4CreateShader create=NULL;TR4_GL_LOAD(create,"glCreateShader");
 Tr4ShaderSource source=NULL;TR4_GL_LOAD(source,"glShaderSource");
 Tr4ShaderCall compile=NULL,destroy=NULL;TR4_GL_LOAD(compile,"glCompileShader");TR4_GL_LOAD(destroy,"glDeleteShader");
 Tr4GetShader shader_status=NULL,program_status=NULL;TR4_GL_LOAD(shader_status,"glGetShaderiv");TR4_GL_LOAD(program_status,"glGetProgramiv");
 Tr4CreateProgram program=NULL;TR4_GL_LOAD(program,"glCreateProgram");
 Tr4AttachShader attach=NULL;TR4_GL_LOAD(attach,"glAttachShader");
 Tr4ShaderCall link=NULL;TR4_GL_LOAD(link,"glLinkProgram");
 TR4_GL_LOAD(tr4_use_program,"glUseProgram");TR4_GL_LOAD(tr4_delete_program,"glDeleteProgram");
 Tr4UniformLocation location=NULL;TR4_GL_LOAD(location,"glGetUniformLocation");
 Tr4UniformLocation attribute=NULL;TR4_GL_LOAD(attribute,"glGetAttribLocation");TR4_GL_LOAD(tr4_vertex_attribute,"glVertexAttrib3fv");
 TR4_GL_LOAD(tr4_uniform_int,"glUniform1i");TR4_GL_LOAD(tr4_uniform_vector,"glUniform4fv");
 if(!location||!attribute||!tr4_vertex_attribute||!tr4_uniform_int||!tr4_uniform_vector)return 0;
 if(!create||!source||!compile||!destroy||!shader_status||!program_status||!program||!attach||!link||!tr4_use_program||!tr4_delete_program)return 0;
 const char *vertex=
  "#version 120\n"
  "varying vec3 diffuseColor;varying vec3 specularColor;varying vec2 uv;\n"
  "uniform int objectMode;uniform int objectCount;uniform vec4 objectAmbient;uniform vec4 objectSample;"
  "uniform int seamMode;uniform int laraMode;attribute vec3 meshOffset;"
  "uniform int fogCount;uniform vec4 fogBulbs[5];uniform vec4 fogDensity[5];varying float fogAlpha;"
  "uniform vec4 waterTable[64];uniform vec4 waterView;uniform vec4 waterWibble[8];"
  "uniform vec4 objectPositions[64];uniform vec4 objectColors[64];uniform vec4 objectDirections[64];"
  "float fogRound(float x){float n=floor(x);float f=x-n;return n+(f>0.5||(f==0.5&&mod(n,2.0)!=0.0)?1.0:0.0);}"
  "float trunc0(float x){return x<0.0?ceil(x):floor(x);}"
  "float wibble(float x){int i=int(mod(floor((trunc0(x)+waterView.z)/8.0),32.0));return waterWibble[i/4][i-4*(i/4)];}"
  "void main(){vec4 p=gl_ModelViewMatrix*gl_Vertex;vec3 n=gl_NormalMatrix*gl_Normal;"
  "float waterKind=objectMode==0?gl_MultiTexCoord0.z:0.0;vec4 wave=vec4(0.0);"
  "if(waterKind>0.5){vec3 world=gl_Vertex.xyz*vec3(1024.0,-1024.0,1024.0);float seed=mod(floor(trunc0((world.x+world.y)/64.0+world.z/128.0)/4.0)*4.0,64.0);"
  "int i=int(mod(waterTable[int(seed)].z+floor(waterView.z/4.0),64.0));wave=waterTable[i];if(waterKind<1.5)p.y-=wave.y/1024.0;}"
  "float nl=length(n);if(nl>0.0)n/=nl;vec3 lit=vec3(0.0);"
  "vec3 lightVertex=objectMode!=0?p.xyz-(seamMode!=0?meshOffset:gl_ModelViewMatrix[3].xyz):p.xyz;"
  "for(int i=0;i<8;i++){vec3 delta=gl_LightSource[i].position.xyz-lightVertex-(objectMode!=0?objectSample.xyz:vec3(0.0));float d=length(delta);"
  "float range=gl_LightSource[i].constantAttenuation;"
  "if(range>0.0&&d>0.0&&d<range)lit+=gl_LightSource[i].diffuse.rgb*max(dot(n,delta/d),0.0)*(1.0-d/range);}"
  "if(objectMode!=0){lit+=objectAmbient.rgb;"
  "for(int i=0;i<64;i++){if(i>=objectCount)break;vec4 lp=objectPositions[i];vec4 lc=objectColors[i];vec4 ld=objectDirections[i];"
  "vec3 delta=lp.xyz-lightVertex;float d=length(delta);float gain=0.0;"
  "if(lc.w==0.0){gain=max(dot(n,-normalize(ld.xyz)),0.0);}"
  "else if(d>0.0&&d<lp.w){gain=max(dot(n,delta/d),0.0)*(1.0-d/lp.w)*(laraMode!=0&&lc.w==2.0?1.0:2.0);"
  "if(lc.w==2.0&&dot(-delta/d,normalize(ld.xyz))<=ld.w)gain=0.0;}"
  "lit+=lc.rgb*gain;}}"
  "vec3 c=min(vec3(255.0),floor(max(lit,vec3(0.0))*255.0+0.5)+(objectMode==0?floor(gl_Color.rgb*255.0+0.5):vec3(0.0)));"
  "if(gl_MultiTexCoord0.z>0.5&&(objectMode!=0||waterKind<1.5)){diffuseColor=c/255.0;specularColor=vec3(0.0);}"
  "else{diffuseColor=min(vec3(255.0),c*2.0)/255.0;specularColor=floor(max(vec3(0.0),c-128.0)*0.5)/255.0;}"
  "if(waterKind>0.5)diffuseColor=clamp(diffuseColor+(waterKind<1.5?-wave.y:8.0*(wave.x+wave.w))/255.0,0.0,1.0);"
  "fogAlpha=255.0;vec3 fv=vec3(p.x,-p.y,-p.z)*1024.0;"
  "for(int i=0;i<5;i++){if(i>=fogCount)break;vec3 center=fogBulbs[i].xyz;float radius=fogBulbs[i].w;float dist=length(center);"
  "if(fv.z>0.0&&dist>0.0&&radius>0.0){vec3 delta=fv*(center.z<fv.z?dist/fv.z:1.0)-center;vec3 axis=center*(radius/dist);"
  "float t=dot(delta,axis)/(radius*radius);if(t>=-1.0){vec3 d=delta-(t<0.0?vec3(0.0):t*axis);float q=dot(d,d);"
  "if(q>0.0&&q<radius*radius)fogAlpha=max(0.0,fogAlpha-fogDensity[i].x+fogRound(fogDensity[i].x*q/(radius*radius)));}}}"
  "fogAlpha/=255.0;uv=gl_MultiTexCoord0.xy;vec4 clip=gl_ProjectionMatrix*p;"
  "if(waterView.w>0.5&&(waterKind<0.5||waterKind>1.5)&&clip.w>0.0){vec2 screen=vec2((clip.x/clip.w+1.0)*waterView.x*0.5,(1.0-clip.y/clip.w)*waterView.y*0.5);clip.xy+=vec2(2.0*wibble(screen.y)/waterView.x,-2.0*wibble(screen.x)/waterView.y)*clip.w;}gl_Position=clip;}\n";
 const char *fragment=
  "#version 120\n"
  "uniform sampler2D tex;varying vec3 diffuseColor;varying vec3 specularColor;varying vec2 uv;varying float fogAlpha;"
  "void main(){vec4 t=texture2D(tex,uv);gl_FragColor=vec4((t.rgb*diffuseColor+specularColor)*fogAlpha,t.a);}\n";
 GLuint vs=create(0x8b31),fs=create(0x8b30);GLint ok=0;
 source(vs,1,&vertex,NULL);compile(vs);shader_status(vs,0x8b81,&ok);if(!ok){destroy(vs);destroy(fs);return 0;}
 source(fs,1,&fragment,NULL);compile(fs);shader_status(fs,0x8b81,&ok);if(!ok){destroy(vs);destroy(fs);return 0;}
 tr4_light_program=program();attach(tr4_light_program,vs);attach(tr4_light_program,fs);link(tr4_light_program);
 tr4_object_mode=location(tr4_light_program,"objectMode");tr4_object_count=location(tr4_light_program,"objectCount");tr4_object_ambient=location(tr4_light_program,"objectAmbient");
 tr4_object_positions=location(tr4_light_program,"objectPositions");tr4_object_colors=location(tr4_light_program,"objectColors");tr4_object_directions=location(tr4_light_program,"objectDirections");
 tr4_object_sample=location(tr4_light_program,"objectSample");
 tr4_fog_count=location(tr4_light_program,"fogCount");tr4_fog_bulbs=location(tr4_light_program,"fogBulbs");tr4_fog_density=location(tr4_light_program,"fogDensity");
 tr4_water_table=location(tr4_light_program,"waterTable");tr4_water_view=location(tr4_light_program,"waterView");tr4_water_wibble=location(tr4_light_program,"waterWibble");
 tr4_seam_mode=location(tr4_light_program,"seamMode");tr4_lara_mode=location(tr4_light_program,"laraMode");tr4_mesh_offset=attribute(tr4_light_program,"meshOffset");
 program_status(tr4_light_program,0x8b82,&ok);destroy(vs);destroy(fs);return ok!=0;
}
static void tr4_lighting_close(void){
 if(tr4_light_program){tr4_use_program(0);tr4_delete_program(tr4_light_program);tr4_light_program=0;}
}
#undef TR4_GL_LOAD
#endif
