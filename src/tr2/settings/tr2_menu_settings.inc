static void filtering_apply(void){
 if(title_level)for(uint32_t i=0;i<title_level->tile_count;i++)tr2_texture_filter(title_textures[i],title_filtering);
 tr2_home_texture_filtering(title_filtering);
}
/* Resolution, aspect lock, frame cap, filtering, distance, water, background, gun/flare, transparency. */
static const int visual_presets[3][9]={
 {0,0,0,1,DRAW_SMOOTH_FOG,2,1,1,1},
 {2,1,2,1,DRAW_ORIGINAL,0,0,0,0},
 {3,1,2,0,DRAW_ORIGINAL,1,1,1,1}
};
static int visual_preset_matches(int preset){
 const int *p=visual_presets[preset];
 return title_resolution==p[0] && title_force43==p[1] && title_framerate==p[2] && title_filtering==p[3] && title_draw_distance==p[4] && title_water_style==p[5] && title_inventory_background==p[6] && title_gun_flare_style==p[7] && title_texture_effects==p[8];
}
static void visual_preset_apply(int preset){
 const int *p=visual_presets[preset];visual_preset=preset;
 title_resolution=p[0];title_force43=p[1];title_framerate=p[2];title_filtering=p[3];title_draw_distance=p[4];title_water_style=p[5];title_inventory_background=p[6];title_gun_flare_style=p[7];title_texture_effects=p[8];
 tr2_home_texture_effects(title_texture_effects);
 tr2_home_gun_flare_style(title_gun_flare_style);
 tr2_home_resolution(title_resolution);tr2_home_force43(title_force43);filtering_apply();tr2_home_draw_distance(title_draw_distance);tr2_home_water_style(title_water_style);
}
static void settings_save(void){
 if(!config_path[0])return;
 sources_save();
 char value[32];snprintf(value,sizeof value,"%d",visual_preset);WritePrivateProfileStringA("Display","VisualPreset",value,config_path);
 snprintf(value,sizeof value,"%d",title_music);WritePrivateProfileStringA("Sound","Music",value,config_path);
 snprintf(value,sizeof value,"%d",title_effects);WritePrivateProfileStringA("Sound","Effects",value,config_path);
 snprintf(value,sizeof value,"%d",title_framerate);WritePrivateProfileStringA("Display","FramerateLimit",value,config_path);
 snprintf(value,sizeof value,"%d",title_resolution);WritePrivateProfileStringA("Display","Resolution",value,config_path);
 snprintf(value,sizeof value,"%d",title_force43);WritePrivateProfileStringA("Display","Force43",value,config_path);
 snprintf(value,sizeof value,"%d",title_draw_distance);WritePrivateProfileStringA("Display","DrawDistance",value,config_path);
 snprintf(value,sizeof value,"%d",title_water_style);WritePrivateProfileStringA("Display","WaterStyle",value,config_path);
 snprintf(value,sizeof value,"%d",title_texture_effects);WritePrivateProfileStringA("Display","TextureEffects",value,config_path);
 snprintf(value,sizeof value,"%d",title_gun_flare_style);WritePrivateProfileStringA("Display","GunFlareStyle",value,config_path);
 snprintf(value,sizeof value,"%d",title_inventory_background);WritePrivateProfileStringA("Display","InventoryBackground",value,config_path);
 snprintf(value,sizeof value,"%d",title_filtering);WritePrivateProfileStringA("Display","TextureFiltering",value,config_path);
 control_settings(1);tps_settings(1);
}
static void settings_load(void){
 sources_load();
 title_music=clamp(GetPrivateProfileIntA("Sound","Music",10,config_path),0,10);
 title_effects=clamp(GetPrivateProfileIntA("Sound","Effects",10,config_path),0,10);
 title_framerate=GetPrivateProfileIntA("Display","FramerateLimit",0,config_path);if(title_framerate<0 || title_framerate>2)title_framerate=0;
 title_resolution=GetPrivateProfileIntA("Display","Resolution",0,config_path);if(title_resolution<0 || title_resolution>3)title_resolution=0;
 tr2_home_resolution(title_resolution);
 title_force43=GetPrivateProfileIntA("Display","Force43",0,config_path);if(title_force43<0 || title_force43>1)title_force43=0;
 tr2_home_force43(title_force43);
 title_filtering=GetPrivateProfileIntA("Display","TextureFiltering",1,config_path);if(title_filtering<0 || title_filtering>1)title_filtering=1;
 filtering_apply();
 title_water_style=GetPrivateProfileIntA("Display","WaterStyle",2,config_path);if(title_water_style<0 || title_water_style>2)title_water_style=0;
 tr2_home_water_style(title_water_style);
 title_texture_effects=GetPrivateProfileIntA("Display","TextureEffects",GetPrivateProfileIntA("Display","TransparencyStyle",title_water_style!=0,config_path),config_path)==1;
 tr2_home_texture_effects(title_texture_effects);
 title_gun_flare_style=GetPrivateProfileIntA("Display","GunFlareStyle",1,config_path)==1;
 tr2_home_gun_flare_style(title_gun_flare_style);
 title_inventory_background=GetPrivateProfileIntA("Display","InventoryBackground",1,config_path);
 if(title_inventory_background<0 || title_inventory_background>1)title_inventory_background=0;
 title_draw_distance=GetPrivateProfileIntA("Display","DrawDistance",DRAW_SMOOTH_FOG,config_path);if(title_draw_distance<0 || title_draw_distance>=DRAW_DISTANCE_COUNT)title_draw_distance=DRAW_SMOOTH_FOG;
 tr2_home_draw_distance(title_draw_distance);
 visual_preset=GetPrivateProfileIntA("Display","VisualPreset",0,config_path);
 if(visual_preset<0 || visual_preset>2 || !visual_preset_matches(visual_preset))visual_preset=-1;
 control_settings(0);tps_settings(0);
}
