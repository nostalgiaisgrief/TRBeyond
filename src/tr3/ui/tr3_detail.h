/* Beyond display requester: shared labels and layout, TR3 PC assets. */
#include "../../shared/ui/detail_options.h"
#include "../../shared/render/render_resolution.h"
static int detail_screen,detail_age,detail_row;
static int detail_resolution,detail_force43,detail_framerate,detail_filtering=1,detail_particles,detail_water,detail_ps1_effects;
static void home_ps1_effects_clear(void);
static TombRenderSurface detail_surface,detail_aspect_surface;
static const char *const detail_keys[]={"Resolution","Force43","Framerate","Filtering","ParticleSize","WaterStyle","PS1ExtraEffects"};
static int *const detail_values[]={&detail_resolution,&detail_force43,&detail_framerate,&detail_filtering,&detail_particles,&detail_water,&detail_ps1_effects};
static const int detail_limits[]={5,2,3,2,2,2,2};
static void detail_load(void){
 for(int i=0;i<7;i++){int v=(int)GetPrivateProfileIntA("Display",detail_keys[i],i==3,tr3_config_path);*detail_values[i]=v>=0 && v<detail_limits[i]?v:i==3;}
 detail_screen=detail_age=detail_row=0;
 if(!tr3_source_ready[TR3_SOURCE_LEVEL])detail_water=0;
}
static void detail_filter(void){
 hybrid_water_filter();
 if(!level)return;
 for(int bank=0;bank<2;bank++)for(unsigned i=0;i<level->tile_count;i++){glBindTexture(GL_TEXTURE_2D,bank?water_textures[i]:textures[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,detail_filtering?GL_LINEAR:GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,detail_filtering?GL_LINEAR:GL_NEAREST);}
}
static void detail_save(void){
 char dir[MAX_PATH];strcpy(dir,tr3_config_path);
 for(char *p=dir;*p;p++)if((*p=='/' || *p=='\\') && p>dir+2){char c=*p;*p=0;CreateDirectoryA(dir,NULL);*p=c;}
 for(int i=0;i<7;i++){char value[16];snprintf(value,sizeof value,"%d",*detail_values[i]);WritePrivateProfileStringA("Display",detail_keys[i],value,tr3_config_path);}
}
static void detail_extent(int full_w,int full_h,int *w,int *h){
 static const int widths[]={0,1024,800,640,512},heights[]={0,768,600,480,240};
 tomb_render_extent(full_w,full_h,widths[detail_resolution],heights[detail_resolution],w,h);
}
static void detail_present(int w,int h,int full_w,int full_h){
 if(w!=full_w || h!=full_h)tomb_render_enlarge(&detail_surface,w,h,full_w,full_h);
 glViewport(0,0,full_w,full_h);
}
/* Keep requesters in a centred 4:3 canvas, as in TR2B's title_ui. */
static void detail_ui_viewport(int w,int h){
 int cw=w,ch=h;tomb_render_fit43(&cw,&ch);glViewport((w-cw)/2,(h-ch)/2,cw,ch);
}
int tr3_title_framerate(void){return detail_framerate==1?60:detail_framerate==2?30:0;}
static int detail_rows(void){return home_phase>=HOME_PLAY?9:10+TR3_SOURCE_COUNT;}
static int detail_setting(int row){static const int settings[]={0,1,2,3,4,6,7,8,12,14,9,10,11};return settings[row+(home_phase>=HOME_PLAY)];}
static int detail_source_index(int setting){return setting>=9 && setting<=11?setting-9:-1;}
static int detail_editable(int setting){int source=detail_source_index(setting);return source>=0?tr3_source_ready[source]:setting==8?tr3_source_ready[TR3_SOURCE_LEVEL]:setting==1 || setting==2 || setting==3 || setting==4 || setting==6 || setting==12 || setting==14;}
static void detail_open(void){detail_screen=1;detail_age=0;detail_row=home_phase>=HOME_PLAY?0:1;}
static void detail_tick(unsigned buttons){
 if(detail_age<16){detail_age++;if(home_phase>=HOME_PLAY)inventory_select_age=detail_age;return;}
 if(buttons&TOMB_RING_BACK){detail_screen=0;menu_return(3,HOME_OPTIONS);return;}
 int rows=detail_rows();
 if(buttons&(16|32)){
  int step=buttons&16?-1:1;
  for(int next=detail_row+step;next>=0 && next<rows;next+=step)
   if(detail_editable(detail_setting(next))){detail_row=next;break;}
 }
 if(!(buttons&(TOMB_RING_LEFT|TOMB_RING_RIGHT|TOMB_RING_SELECT)))return;
 int setting=detail_setting(detail_row),step=buttons&TOMB_RING_LEFT?-1:1;
 if(!detail_editable(setting))return;
 int source=detail_source_index(setting);
 if(source>=0){if(tr3_source_ready[source] && tr3_source_change(source)){detail_save();tr3_sources_save();}return;}
 if(setting==1){detail_resolution=detail_force43=detail_framerate=detail_particles=detail_water=detail_ps1_effects=0;detail_filtering=1;home_ps1_effects_clear();}
 else{int i=setting==14?6:setting==8?5:setting==12?4:setting==6?3:setting-2;if(i<0 || i>=7)return;*detail_values[i]=(*detail_values[i]+step+detail_limits[i])%detail_limits[i];if(setting==14)home_ps1_effects_clear();}
 detail_filter();detail_save();
}
static void detail_draw(void);

/* Scale pixel-sized effects against a 480-line reference, preserving aspect. */
static double detail_particle_scale(int height){return detail_particles && height>480?height/480.0:1.0;}
