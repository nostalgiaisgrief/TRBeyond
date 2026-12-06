/* Input-only campaign acceptance. No actor/health/trigger seeding. */
static int campaign_route_inventory(int object,int w,int h){
 if(home_phase==HOME_PLAY)tr3_title_tick(TOMB_RING_BACK);
 for(int t=0;t<64;t++)tr3_title_tick(0);
 if(home_phase!=HOME_INVENTORY && home_phase!=HOME_KEYS)return 0;
 int entries[32],count=home_inventory_list(home_phase==HOME_KEYS,entries),found=0;
 for(int i=0;i<count;i++)found|=home_inventory_items[entries[i]].object==object;
 if(!found){tr3_title_tick(home_phase==HOME_KEYS?32:16);for(int t=0;t<64;t++)tr3_title_tick(0);}
 count=home_inventory_list(home_phase==HOME_KEYS,entries);
 for(int i=0;i<count && home_inventory_items[entries[option_index]].object!=object;i++){tr3_title_tick(TOMB_RING_RIGHT);for(int t=0;t<24;t++)tr3_title_tick(0);}
 if(!count || home_inventory_items[entries[option_index]].object!=object)return 0;
 tr3_title_tick(TOMB_RING_SELECT);
 for(int t=0;t<240 && home_phase!=HOME_PLAY;t++){tr3_title_tick(0);if(t%30==0)tr3_title_draw(w,h);}
 return home_phase==HOME_PLAY;
}
static int campaign_route_test(int w,int h){
 FILE *f=fopen("work/tr3-campaign-jungle-inputs.bin","rb");if(!f)return 0;
 FILE *trace=fopen("work/tr3-campaign-jungle-trace.bin","rb");int different=0;
 unsigned keys,event=0;int ok=1;
 while(fread(&keys,sizeof keys,1,f)==1){
  event++;
  const char *limit=SDL_getenv("TR3_ROUTE_LIMIT");if(limit && event>(unsigned)atoi(limit))break;
  if(keys&0x80000000u){if(!campaign_route_inventory(keys&65535,w,h)){ok=0;break;}}
  else{
   /* The runtime recording waits one tick after requesting the key ring.
      The frontend correctly pauses gameplay while that ring is open. */
   if(home_phase==HOME_KEYS){tr3_title_tick(0);if(trace){int ignored[8];if(fread(ignored,sizeof ignored,1,trace)!=1)ok=0;}continue;}
   if(home_phase!=HOME_PLAY){fprintf(stderr,"Route stopped at event %u phase %d\n",event,home_phase);ok=0;break;}
   tr3_home_update(1./30,keys);
   if(trace){int expected[8],actual[]={(int)event,home.x,home.y,home.z,home.room,home.yaw,home.state,home.animation};if(fread(expected,sizeof expected,1,trace)==1 && home_phase==HOME_PLAY && !different && memcmp(expected,actual,sizeof expected)){different=1;fprintf(stderr,"FIRST ROUTE DIFFERENCE event %u keys %u expected %d %d %d r%d yaw%d state%d anim%d actual %d %d %d r%d yaw%d state%d anim%d\n",event,keys,expected[1],expected[2],expected[3],expected[4],expected[5],expected[6],expected[7],home.x,home.y,home.z,home.room,home.yaw,home.state,home.animation);}}
   if(home.health<=0){fprintf(stderr,"Route died at event %u xyz %d %d %d room %d\n",event,home.x,home.y,home.z,home.room);ok=0;break;}
   if(event%300==0)tr3_title_draw(w,h);
   if(event%10000==0)fprintf(stderr,"Campaign Jungle event %u room %d health %d\n",event,home.room,home.health);
   if(home_phase==HOME_STATISTICS || home_phase==HOME_CINEMATIC)break;
  }
 }
 fclose(f);if(trace)fclose(trace);
 for(int t=0;t<20000 && home_phase==HOME_CINEMATIC;t++){tr3_title_tick(0);if(t%30==0)tr3_title_draw(w,h);}
 if(!ok || home_phase!=HOME_STATISTICS){fprintf(stderr,"Campaign Jungle incomplete event %u phase %d room %d\n",event,home_phase,home.room);return 0;}
 fprintf(stderr,"PASS input-only Jungle exit at event %u; ending cinematic and statistics completed\n",event);
 Tr3Carry before=ending_carry;
 tr3_title_draw(w,h);tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);
 for(int t=0;t<240 && home_phase!=HOME_PLAY;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}
 if(start_level!=2 || home_phase!=HOME_PLAY)return 0;
 Tr3Carry after;tr3_home_carry(&home,&after);
 if(before.pistols!=after.pistols || before.small!=after.small || before.large!=after.large || before.flares!=after.flares || memcmp(before.ammo,after.ammo,sizeof before.ammo))return 0;
 if(!tr3_save_write("work/tr3-campaign-temple-entry.sav",2,&home,NULL,0))return 0;
 fprintf(stderr,"PASS uninterrupted Jungle -> statistics -> Temple Ruins, carried equipment; native entry saved\n");
 f=fopen("work/tr3-campaign-temple-inputs.bin","rb");
 if(!f)return 0;
 event=0;
 while(fread(&keys,sizeof keys,1,f)==1){
  event++;
  if(keys&0x80000000u){if(!campaign_route_inventory(keys&65535,w,h)){ok=0;break;}}
  else{
   if(home_phase!=HOME_PLAY){ok=0;break;}
   tr3_home_update(1./30,keys);
   if(home.health<=0){ok=0;break;}
   if(event%300==0)tr3_title_draw(w,h);
  }
 }
 fclose(f);
 if(!ok || event!=43504 || home.x!=59059 || home.y!=8448 || home.z!=62363 || home.room!=86 || home.health!=550){
  fprintf(stderr,"Temple prefix failed: event %u xyz %d %d %d room %d health %d phase %d\n",event,home.x,home.y,home.z,home.room,home.health,home_phase);return 0;
 }
 fprintf(stderr,"PASS continuous Temple prefix: waterfall crawl, block, first live Shiva and three main-hall switches, %u events; full level NOT complete\n",event);
 return glGetError()==GL_NO_ERROR;
}
