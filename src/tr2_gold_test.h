/* Integration smoke: real loader, renderer, audio, campaign script and saves.
   Uses build-only slots and disables settings writes in the caller. */
static int gold_campaign_test(void){
#define GOLD_CHECK(x) do{if(!(x)){fprintf(stderr,"Gold check failed, line %d: %s\n",__LINE__,#x);return 0;}}while(0)
 GOLD_CHECK(gold_available());
 /* Optional read-only regression using the reported Vegas corner save.
    Eight-tick turns followed by pauses reproduce the three-frame sky flash. */
 if(getenv("TR2_CORNER_REVIEW")){
  GOLD_CHECK(campaign_change(1));
  const char *slot="dist/TRBeyond-playtest-2026-11-06/Source/TR2/GM/SAVES/slot01.sav";
  GOLD_CHECK(tr2_level_restore(asset_root,level_files[5],5,slot));
  tr2_home_update(1.0/30,32);
  for(int settle=0;settle<45;settle++)tr2_home_update(1.0/30,0);
  width=960;height=540;
  unsigned char *pixels=malloc((size_t)width*height*3);GOLD_CHECK(pixels);
  int best=0;
  for(int i=0;i<3040;i++){
   int turn=(i/4)%38<8;tr2_home_update(1.0/120,turn?TR2_RIGHT:0);tr2_home_render(width,height);
   glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,pixels);
   int gold=0;for(int k=0;k<width*height*3;k+=12)gold+=pixels[k]>150 && pixels[k+1]>110 && pixels[k+2]<100;
   if(gold>best)best=gold;
   GOLD_CHECK(gold<1000); /* Previously 13,757 sampled pixels of exposed sky. */
   if(i==369)GOLD_CHECK(capture_image("build/tr2-corner-fixed.ppm"));
  }
  fprintf(stderr,"Corner interpolation: 3040 frames, peak exposed-sky sample %d: PASS\n",best);
  free(pixels);return 1;
 }

 /* First acquisition, existing back weapon, and duplicate pickups. */
 for(int id=136;id<=141;id++)for(int back=0;back<=7;back++)for(int owned=0;owned<=1;owned++){
  Tr2Inventory inventory={0};Tr2Combat combat={0};Tr2World pickup={0};
  pickup.inventory=&inventory;pickup.combat=&combat;
  inventory.count[id]=owned;combat.back_weapon=back;
  tr2_inventory_add(&pickup,id);
  GOLD_CHECK(combat.back_weapon==(!owned && id==136 && !back?4:back));
 }
 if(source_test_override==1){
  for(int i=0;i<3;i++){GOLD_CHECK(source_mask[i]&2);source_mask[i]=2;source_selected[i]=1;}
  tr2_audio_music_root(source_roots[1]);
 }
 GOLD_CHECK(campaign_change(0));char base_save[MAX_PATH];slot_path(base_save,0);
 campaign_cursor=1;campaign_load=0;new_game_page=CAMPAIGN;
 GOLD_CHECK(title_backdrop()!=title_background && campaign_selected==0);
 title_render();GOLD_CHECK(capture_image("build/tr2-gold-campaign-preview.ppm"));
 campaign_cursor=0;GOLD_CHECK(title_backdrop()==title_background);campaign_cursor=1;
 audio_pump();
 HWAVEOUT music_device=audio_device;unsigned char *music_data=audio_music;
 Tr2Voice music_voice=audio_voices[TR2_VOICES-1];
 GOLD_CHECK(music_device && music_data && music_voice.position>0);
 new_game_input(0,0,0,0,1);GOLD_CHECK(campaign_selected==1 && new_game_page==MODE);
 GOLD_CHECK(audio_device==music_device && audio_music==music_data);
 GOLD_CHECK(audio_voices[TR2_VOICES-1].sample.data==music_voice.sample.data && audio_voices[TR2_VOICES-1].position==music_voice.position);
 GOLD_CHECK(campaign_change(0) && campaign_change(1));
 GOLD_CHECK(audio_device==music_device && audio_music==music_data && audio_voices[TR2_VOICES-1].position==music_voice.position);
 GOLD_CHECK(title_backdrop()==title_background);
 new_game_page=PASSPORT;GOLD_CHECK(title_backdrop()!=title_background);
 title_render();GOLD_CHECK(capture_image("build/tr2-gold-back-to-title.ppm"));new_game_page=MODE;
 GOLD_CHECK(level_count==6 && !level_enabled(0));
 for(int i=1;i<=5;i++)GOLD_CHECK(level_enabled(i));
 GOLD_CHECK(!campaign_ps1());
 new_game_page=STARTING_LEVEL;selected_level=1;title_render();GOLD_CHECK(capture_image("build/tr2-gold-level-select.ppm"));new_game_page=PASSPORT;
 for(int n=1;n<=5;n++){
  GOLD_CHECK(start_campaign_level(n,n>1 && n<5,0));
  const Tr2World *w=tr2_level_world();GOLD_CHECK(w->level->golden_mask);
  if(n==4)GOLD_CHECK(w->inventory->count[174]);
  if(n==5)GOLD_CHECK(w->inventory->count[135] && !w->inventory->count[136] && !w->inventory->count[149] && !w->inventory->count[150] && !w->inventory->count[151]);
  for(int tick=0;tick<60;tick++)tr2_home_update(1.0/30,0);
  tr2_home_render(width,height);GOLD_CHECK(glGetError()==GL_NO_ERROR);
  char image[96];snprintf(image,sizeof image,"build/tr2-gold-level-%d.ppm",n);GOLD_CHECK(capture_image(image));
  char save[MAX_PATH];slot_path(save,0);GOLD_CHECK(strcmp(base_save,save));GOLD_CHECK(write_slot(0));
  GOLD_CHECK(tr2_level_restore(asset_root,level_files[n],n,save));GOLD_CHECK(tr2_level_world()->level->golden_mask);DeleteFileA(save);
  tr2_level_world()->inventory->secrets=7;tr2_level_remember();
  if(n==4){GOLD_CHECK(tr2_campaign_totals().secrets==12);GOLD_CHECK(resume_level_flow());GOLD_CHECK(campaign_screen==FINAL_RESULTS);GOLD_CHECK(resume_level_flow());GOLD_CHECK(!home_session && current_level==0);}
  fprintf(stderr,"Gold level %d: entry, render, sound bank and save/restore PASS\n",n);
 }
 GOLD_CHECK(return_to_title());
 launch_options=TR2_SKIP_STATS;GOLD_CHECK(start_campaign_level(4,0,0));tr2_level_remember();GOLD_CHECK(resume_level_flow());GOLD_CHECK(!home_session && current_level==0);
 GOLD_CHECK(campaign_change(0) && level_count>6);GOLD_CHECK(campaign_change(1) && level_count==6);
 fprintf(stderr,"Gold campaign selection, 12-secret finale, no automatic Vegas, Skip Stats and save isolation PASS\n");
#undef GOLD_CHECK
 return 1;
}
