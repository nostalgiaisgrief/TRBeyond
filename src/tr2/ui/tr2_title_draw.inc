static int preview_campaign(void){
 if(new_game_page==CAMPAIGN)return campaign_cursor;
 if(new_game_page>=MODE || (combined() && campaign_screen==LOAD_SLOTS))return campaign_selected;
 return CAMPAIGN_BASE;
}
static GLuint campaign_picture(int gold){
 if(gold==gold_only())return title_background;
 if(!title_alternate_background)
  picture_load_from(campaign_root(gold),!gold && source_selected[0]==1,"DATA/TITLE.PCX",&title_alternate_background);
 return title_alternate_background?title_alternate_background:title_background;
}
static GLuint title_backdrop(void){return campaign_picture(preview_campaign()==CAMPAIGN_GOLD);}
static void backdrop_strip(GLuint texture,int top,int bottom,float v){
 glBindTexture(GL_TEXTURE_2D,texture);
 glBegin(GL_QUADS);
 glTexCoord2f(0,0);glVertex2i(0,top);glTexCoord2f(1,0);glVertex2i(640,top);
 glTexCoord2f(1,v);glVertex2i(640,bottom);glTexCoord2f(0,v);glVertex2i(0,bottom);
 glEnd();
}
static void title_scene(int full_w,int full_h){
 reflection_ready=0;
 glViewport(0,0,width,height);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 if(home_session)inventory_background();
 int vw=full_w,vh=full_w*3/4;if(vh>full_h){vh=full_h;vw=full_h*4/3;}
 vw=(int)((int64_t)vw*width/full_w);vh=(int)((int64_t)vh*height/full_h);glViewport((width-vw)/2,(height-vh)/2,vw,vh);
 if(!home_session){menu_flat();glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glEnable(GL_TEXTURE_2D);glColor3f(1,1,1);
  if(preview_campaign()==CAMPAIGN_COMBINED){
   backdrop_strip(campaign_picture(0),0,240,.5f);
   backdrop_strip(campaign_picture(1),240,480,.5f);
  }else backdrop_strip(title_backdrop(),0,480,1);
 }
 if(new_game_page || (campaign_screen!=PLAY && campaign_screen!=LOAD_SLOTS && campaign_screen!=SAVE_SLOTS))return;
 menu_projection();
 if(title_texture_effects)for(int i=0;i<ring_count() && !reflection_ready;i++){
  int id=ring_id(i);const Tr2Level *assets=home_session && game_ring!=OPTION_RING?tr2_ring_assets(id,NULL):level;
  const uint8_t *m=tr2_model(assets,id);
  if(m)for(unsigned j=0;j<tr2_u16(m+4);j++)if(tr2_reflective_face(assets,tr2_u16(m+6)+j,0,-1)){reflection_capture();break;}
 }
 for(int i=0;i<ring_count();i++){
  int id=ring_id(i);
  if(home_session && game_ring!=OPTION_RING)level=tr2_ring_assets(id,textures);
  draw_ring_item(id,i*2*PI/ring_count()-title_angle);
 }
 level=title_level;memcpy(textures,title_textures,sizeof textures);
}
static void title_ui(void){
 int vw=width,vh=width*3/4;if(vh>height){vh=height;vw=height*4/3;}glViewport((width-vw)/2,(height-vh)/2,vw,vh);menu_flat();
 if(campaign_screen!=PLAY){campaign_overlay();glViewport(0,0,width,height);return;}
 if(new_game_page){new_game_draw();glViewport(0,0,width,height);return;}
 if(home_session && ring_open==1 && !turning && !return_item && !ring_exit && !title_page){
  if(game_ring!=OPTION_RING){int quantity=item_quantity(ring_pickup(title_selection));if(quantity>=0){char text[32];snprintf(text,sizeof text,"%d",quantity);menu_text_at(384,424,text,0,1);}}
  title_text(26,game_strings[game_ring==KEY_RING?2:game_ring==OPTION_RING?1:0],0);
  if(!lock_ring && (game_ring==OPTION_RING || (game_ring==MAIN_RING && owned_count[1]))){menu_text_at(20,28,"[",0,0);menu_text_at(620,28,"[",0,-1);}
  if(!lock_ring && game_ring!=OPTION_RING){menu_text_at(20,465,"]",0,0);menu_text_at(620,465,"]",0,-1);}
 }
 /* The photograph retains its caption while lifting and while inspected.
    Confirmation clears title_page as the item returns and the ring closes. */
 if(title_page==5 && !ring_exit){title_text(464,ring_name(title_selection),0);glViewport(0,0,width,height);return;}
 if(title_page && !page_ready())return;
 if(!title_page){if(ring_open==1 && !turning && !return_item && !ring_exit)title_text(464,ring_name(title_selection),title_disabled(ring_id(title_selection))?-1:0);}
 else if(title_page==1)title_text(464,title_choice==0?"Load Game":title_choice==1?(home_session?"Save Game":"New Game"):(home_session?"Exit to Title":"Exit Game"),(title_choice==0 && !slots_available && (home_session || !expansion_available)) || (title_choice==1 && (home_session?!current_level:(default_level()<0)))?-1:0);
 else if(title_page==CHEATS_PAGE){
  int rows=ingame_cheats==2?FUN_COUNT:ingame_cheats==1?CHEAT_COUNT+8:ENHANCEMENT_COUNT,top=(480-42-18*rows)/2,can_skip=current_level || tr2_home_campaign_exit();
  menu_frame(level,textures,ingame_cheats==1?30:130,top,ingame_cheats==1?580:380,42+18*rows,1);
  if(title_choice<0)menu_frame(level,textures,ingame_cheats==1?40:140,top+4,ingame_cheats==1?560:360,16,1);
  title_text(top+18,custom_headings[ingame_cheats],0);
  for(int row=0;row<rows;row++){
   char label[64];int y=top+39+18*row,enabled=ingame_cheats!=1 || row || can_skip;
   if(ingame_cheats==2)snprintf(label,sizeof label,"%s: %s",fun_names[row],tr2_level_world()->level->custom.options&fun_bits[row]?"On":"Off");
   else if(!ingame_cheats)snprintf(label,sizeof label,"%s: %s",enhancement_names[row],
       tr2_level_world()->level->custom.options&enhancement_bits[row]?"On":"Off");
   else if(row>=1 && row<=CHEAT_COUNT)snprintf(label,sizeof label,"%s: %s",cheat_names[row-1],cheat_value(tr2_level_world()->level->custom.options,row-1));
   else if(row>CHEAT_COUNT)snprintf(label,sizeof label,"Give %s",gun_names[row-CHEAT_COUNT-1]);
   else snprintf(label,sizeof label,"Skip Level");
   if(row==title_choice && enabled)menu_frame(level,textures,ingame_cheats==1?40:140,y-14,ingame_cheats==1?560:360,16,1);
   title_text(y,label,enabled?0:-1);
  }
 }
 else if(title_page==8 && current_level){show_statistics();}
 else if(title_page==8){
  show_best_times();
 }else if(title_page==3){
  char text[32];menu_frame(level,textures,248,193,144,85,1);menu_frame(level,textures,250,195,140,16,1);title_text(210,"Set Volumes",0);
  menu_frame(level,textures,254,225+25*title_choice,132,16,1);snprintf(text,sizeof text,"| %2d",title_music);title_text(240,text,0);snprintf(text,sizeof text,"} %2d",title_effects);title_text(265,text,0);
 }else if(title_page==7){
  /* TR2B has no Colour Depth option; keep TR1B's shared label indices. */
  static const int settings[]={0,1,2,3,4,6,7,8,12,13,14,9,10,11};
  int rows=home_session?10:14,first=home_session?1:0,top=(480-menu_detail_height(rows))/2;
  menu_frame(level,textures,90,(float)top,460,(float)(42+26*rows),1);
  menu_frame(level,textures,92,(float)(top+2),456,22,1);
  title_text((float)(top+18),"Detail Levels",0);
  for(int row=0;row<rows;row++){
   int setting=settings[first+row];float y=(float)(top+46+26*row);
   char line[128];const char *value;
   if(title_choice==row)menu_frame(level,textures,96,y-14,448,20,1);
   if(setting<2){int preset=setting?visual_preset:source_preset;value=preset<0?"Custom":tr2_preset_names[preset];}
   else if(setting==14)value=title_texture_effects?"On":"Off";
   else if(setting==13)value=title_gun_flare_style?"PS1":"PC";
   else if(setting==12)value=title_inventory_background?"PS1":"PC";
   else if(setting>=9)value=setting==9 && gold_only()?"PC (Golden Mask)":source_names[source_selected[setting-9]];
   else value=setting==7?draw_distance_names[title_draw_distance]:setting==8?(title_water_style==2?"PC+PS1":title_water_style==1?"PS1":"PC"):setting==2?resolution_labels[title_resolution]:setting==3?(title_force43?"On":"Off"):setting==6?(title_filtering?"On":"Off"):title_framerate==0?"Off":title_framerate==1?"60":"30";
   snprintf(line,sizeof line,"%s: %s",setting==14?DETAIL_PS1_EXTRA_EFFECTS:setting==13?"Gun / Flare Style":setting==12?"Inventory Background":detail_option_labels[setting],value);menu_text_at(110,y,line,0,0);
  }
 }else if(title_page==4 && controls_mode){
  static int first;first=menu_scroll(first,title_choice,tps_rows(),MENU_CONTROL_ROWS);
  menu_frame(level,textures,110,95,420,290,1);title_text(118,"Third Person Shooter",title_choice<0?1:0);
  for(int row=first;row<tps_rows() && row<first+11;row++){
   char value[48];const char *name;
   if(row==tps_rows()-1){title_text(146+19*(row-first),"Restore Defaults",title_choice==row);continue;}
   else if(!row){name="Controller";snprintf(value,sizeof value,"%s",tps_layout?"Gamepad":"Keyboard and Mouse");}
   else if(row==1){name="Aim Method";snprintf(value,sizeof value,"%s",tps_aim[tps_layout]?"Lock On":"Free Aim");}
   else if(row<(tps_layout?14:12)){
    int action=(tps_layout?tps_pad_rows:tps_key_rows)[row-2];
    name=action==0?"Forward":tps_layout?(action==11?"Action Alt":control_pad_names[action]):control_names[action];
    if(control_capture==action)snprintf(value,sizeof value,"...");
    else if(tps_layout)control_pad_label(tps_pad_keys[action],value);
    else if(tps_keys[action]==VK_LBUTTON || tps_keys[action]==VK_RBUTTON || tps_keys[action]==VK_MBUTTON)snprintf(value,sizeof value,"%s Click",tps_keys[action]==VK_LBUTTON?"Left":tps_keys[action]==VK_RBUTTON?"Right":"Middle");
    else control_key_name(tps_keys[action],value);
   }else{
    const char *names[]={"Vibration","Look Sensitivity","Invert Vertical Look","Movement Deadzone","Look Deadzone"};int values[]={tps_vibration,tps_sensitivity,tps_invert,tps_move_deadzone,tps_look_deadzone},n=row-14;name=names[n];
    if(n==0 || n==2)snprintf(value,sizeof value,"%s",values[n]?"On":"Off");else snprintf(value,sizeof value,"%d",values[n]);
   }
   menu_text_at(135,146+19*(row-first),name,0,0);menu_text_at(330,146+19*(row-first),value,title_choice==row,0);
  }
  if(first)title_text(92,"[",0);if(first+11<tps_rows())title_text(399,"]",0);
 }else if(title_page==4){
  static int first;first=menu_scroll(first,title_choice,control_rows(),MENU_CONTROL_ROWS);
  menu_frame(level,textures,110,95,420,290,1);
  title_text(118,"Original",title_choice<0?1:0);
  for(int row=first;row<control_rows() && row<first+11;row++){
   char value[48];const char *name;int selected=title_choice==row;
   if(row==control_rows()-1){title_text(146+19*(row-first),"Restore Defaults",title_choice==row);continue;}
   else if(!row){name="Controller";snprintf(value,sizeof value,"%s",control_layout?"Gamepad":"Keyboard");}
   else if(control_layout && row==15){name="Vibration";snprintf(value,sizeof value,"%s",control_vibration?"On":"Off");}
   else{name=control_layout?control_pad_names[row-1]:control_names[row-1];
    if(control_capture==row-1)snprintf(value,sizeof value,"...");
    else if(control_layout)control_pad_label(control_pad_keys[row-1],value);
    else control_key_name(control_keys[row-1],value);
   }
   menu_text_at(145,146+19*(row-first),name,0,0);
   menu_text_at(365,146+19*(row-first),value,selected?1:0,0);
  }
  if(first>0)title_text(92,"[",0);
  if(first+11<control_rows())title_text(399,"]",0);
 }
 glViewport(0,0,width,height);
}
static void title_render(void){
 int window_w=width,window_h=height;
 if(width<1 || height<1)return;
 if(title_force43)tomb_render_fit43(&width,&height);
 int full_w=width,full_h=height;
 tr2_resolution_extent(title_resolution,full_w,full_h,&width,&height);
 title_scene(full_w,full_h);
 if(width!=full_w || height!=full_h)tomb_render_enlarge(&title_surface,width,height,full_w,full_h);
 width=full_w;height=full_h;title_ui();glViewport(0,0,width,height);
 /* Original 422495/4240ff: medipack highlight/selection displays health,
    but ring rotation and opening/closing do not. Use the gameplay HUD scale. */
 if(inventory_health_visible())tr2_home_inventory_health(width,height,inventory_health_ticks<6);
 tomb_render_center(&title_aspect_surface,width,height,window_w,window_h);
 width=window_w;height=window_h;
}
