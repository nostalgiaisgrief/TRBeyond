#include "tr4_texture_animation.h"
typedef struct {uint32_t page,attr;float uv[8];} AnimatedTexture;
static AnimatedTexture *animated_textures;
static uint16_t *texture_animation_words;
static int *texture_groups,*texture_positions;
static unsigned *texture_group_offsets,texture_uv_groups,texture_count;
static int texture_uv_speed;
static void close_texture_animation(void){
 free(animated_textures);animated_textures=NULL;free(texture_animation_words);texture_animation_words=NULL;
 free(texture_groups);texture_groups=NULL;free(texture_positions);texture_positions=NULL;free(texture_group_offsets);texture_group_offsets=NULL;
}
static void load_texture_animation(void){
 close_texture_animation();FILE *f=fopen(level_asset_path("angkor.bv4.animation"),"rb");if(!f)fail("Missing original animated texture cache");
 char magic[4];unsigned words,room_count;read_exact(f,magic,4);read_exact(f,&words,4);read_exact(f,&texture_uv_groups,4);read_exact(f,&texture_count,4);read_exact(f,&texture_uv_speed,4);
 if(memcmp(magic,"T4A1",4)||words<1||words>65536||texture_count>32768||texture_uv_speed< -128||texture_uv_speed>127)fail("Invalid animated texture cache");
 texture_animation_words=allocate(words*2);read_exact(f,texture_animation_words,words*2);
 animated_textures=allocate(texture_count*sizeof *animated_textures);read_exact(f,animated_textures,texture_count*sizeof *animated_textures);
 texture_groups=allocate(texture_count*sizeof *texture_groups);texture_positions=allocate(texture_count*sizeof *texture_positions);for(unsigned j=0;j<texture_count;j++){texture_groups[j]=-1;if(animated_textures[j].page>=np)fail("Invalid animated texture page");}
 unsigned groups=texture_animation_words[0],at=1;if(groups>words||texture_uv_groups>groups)fail("Invalid animation group count");texture_group_offsets=allocate(groups*sizeof *texture_group_offsets);
 for(unsigned group=0;group<groups;group++){
  if(at>=words)fail("Truncated animation group");unsigned count=texture_animation_words[at++]+1;texture_group_offsets[group]=at;
  if(count>words-at)fail("Truncated animation frames");
  for(unsigned j=0;j<count;j++){unsigned id=texture_animation_words[at+j];if(id>=texture_count||texture_groups[id]>=0)fail("Invalid animated texture ID");texture_groups[id]=(int)group;texture_positions[id]=(int)j;}at+=count;
 }
 if(at!=words)fail("Unexpected animation words");read_exact(f,&room_count,4);if(room_count!=nr)fail("Invalid animated room count");
 for(unsigned j=0;j<nr;j++){
  Room *r=rooms+j;unsigned count;read_exact(f,&count,4);if(count!=r->nt)fail("Invalid animated triangle count");r->texture_bindings=allocate(count*sizeof *r->texture_bindings);read_exact(f,r->texture_bindings,count*sizeof *r->texture_bindings);
  for(unsigned k=0;k<count;k++){TextureBinding *b=r->texture_bindings+k;if(b->texture>=texture_count||b->corner[0]>3||b->corner[1]>3||b->corner[2]>3)fail("Invalid animated triangle binding");if(texture_groups[b->texture]>=0)r->animated=1;}
 }
 if(fgetc(f)!=EOF)fail("Unexpected animation cache data");fclose(f);
}
static unsigned animated_texture_source(unsigned id){
 int group=texture_groups[id];if((capture&&(test_inventory&128))||group<0||((unsigned)group<texture_uv_groups&&texture_uv_speed))return id;
 unsigned at=texture_group_offsets[group],count=texture_animation_words[at-1]+1;
 return texture_animation_words[at+((unsigned)texture_positions[id]+tr4g_texture_rotation(player.ticks,count))%count];
}
