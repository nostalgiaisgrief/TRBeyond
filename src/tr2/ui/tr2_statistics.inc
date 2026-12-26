/* Requester (4257a0) and text background (440b60), in 640x480 coordinates. */
static void statistics_frame(const Tr2Level *font,const GLuint *pages){
 menu_frame(font,pages,166,267,308,166,1);
 menu_frame(font,pages,168,269,304,16,1);
}
static void show_statistics(void){
 const Tr2World *w=tr2_level_world();Tr2Inventory saved;Tr2Combat combat;const Tr2Inventory *v=w->inventory;const Tr2Combat *g=w->combat;
 if(campaign_screen==RESULTS){tr2_level_completed_stats(&saved,&combat);v=&saved;g=&combat;}
 int final=campaign_screen==FINAL_RESULTS;
 Tr2CampaignTotals totals=final?tr2_campaign_totals():(Tr2CampaignTotals){
  .ticks=v->ticks,.distance=v->distance,.kills=v->kills,.shots=g->shots,.hits=g->hits,.medipacks=v->medipacks
 };
 char values[7][64];unsigned ticks=totals.ticks,metres=totals.distance/445;
 snprintf(values[0],sizeof values[0],"%02u:%02u:%02u",ticks/108000,ticks/1800%60,ticks/30%60);
 /* Final statistics 426a39..426a80: demo levels are already excluded by
    flow_read; exclude training and the final two secret-free levels too. */
 unsigned secret_total=combined()?60:gold_only()?12:level_count>3?3*(level_count-3):0;
 if(final)snprintf(values[1],sizeof values[1],"%u %.40s %u",totals.secrets,game_strings[76],secret_total);
 else if(v->secrets&7){
  char *out=values[1];
  for(int i=0;i<3;i++)if(v->secrets&(1<<i))*out++=(char)(127+i);else{memset(out,' ',3);out+=3;}
  *out=0;
 }else snprintf(values[1],sizeof values[1],"%.63s",game_strings[69]);
 snprintf(values[2],sizeof values[2],"%u",totals.kills);
 snprintf(values[3],sizeof values[3],"%u",totals.shots);
 snprintf(values[4],sizeof values[4],"%u",totals.hits);
 snprintf(values[5],sizeof values[5],"%u.%u",totals.medipacks/2,totals.medipacks&1?5:0);
 if(metres<1000)snprintf(values[6],sizeof values[6],"%um",metres);
 else snprintf(values[6],sizeof values[6],"%u.%02ukm",metres/1000,metres%100);
 statistics_frame(title_level,title_textures);
 title_text(284,campaign_screen==FINAL_RESULTS?game_strings[75]:level_names[current_level],0);
 static const int labels[]={59,60,62,63,64,67,66};
 for(int row=0;row<7;row++){
  int y=312+row*18;menu_text_at(176,y,game_strings[labels[row]],0,0);
  menu_text_at(464,y,values[row],0,-1);
 }
}
static void open_level_results(void){
 campaign_screen=RESULTS;home_playing=0;menu_reset();
 /* 41fa60 sets the completion cue; 44c827 plays it once. */
 tr2_audio_cut_music(41);
}
static void show_best_times(void){
  /* 426320 / requester 4257a0: seven 18-pixel rows, width 304,
     bottom anchor -32. Original game strings 70, 71, 72. */
  const Tr2AssaultScores *scores=tr2_home_scores();int y=312;
  statistics_frame(level,textures);
  title_text(284,"BEST TIMES",0);
  if(!scores->times[0])title_text((float)y,"No Times Set",0);
  for(int i=title_choice;i<10 && i<title_choice+7 && scores->times[i];i++,y+=18){
   char label[64],time[32];unsigned ticks=scores->times[i];
   snprintf(label,sizeof label,"%2d: Finish %u",i+1,scores->finishes[i]);
   snprintf(time,sizeof time,"%02u:%02u.%-2u",ticks/1800,(ticks/30)%60,(ticks%30)/3);
   menu_text_at(176,(float)y,label,0,0);menu_text_at(464,(float)y,time,0,-1);
  }
}
static int row_slot(int row,int with_auto){
 if(restart_visible()){
  if(!row)return RESTART_SLOT;
  row--;
 }
 return with_auto?(row?row-1:TOMB_MANUAL_SLOTS):row;
}
