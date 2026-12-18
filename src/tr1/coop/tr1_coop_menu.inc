/* Setup runs on the menu loop, so the passport keeps drawing and Cancel
   remains available while the other PC is choosing its preferences. */
static int verify_coop_build(void){
    if(!build_signature){
        char path[MAX_PATH];if(!GetModuleFileNameA(NULL,path,sizeof path))return 0;
        FILE *f=fopen(path,"rb");if(!f)return 0;
        unsigned char bytes[16384];size_t n;uint32_t hash=2166136261u;
        while((n=fread(bytes,1,sizeof bytes,f)))hash=caves_hash(hash,bytes,n);
        int failed=ferror(f);fclose(f);if(failed)return 0;
        build_signature=caves_hash(hash,sine_table,sizeof sine_table);
    }
    return 1;
}
static void menu_coop_wait(void){
    if(!verify_coop_build()){strcpy(menu_error,"Could not verify this build");return;}
    if(!coop_lan_open(menu_role==2?host_address:NULL)){
        snprintf(menu_error,sizeof menu_error,"%s",coop_lan_error());coop_lan_close();return;
    }
    menu_error[0]=0;menu_session=1;setup_stage=0;new_game_menu=COOP_WAIT_PAGE;
    session_offer[0]=menu_role==1?(unsigned)new_game_level|((unsigned)(new_game_custom_id?0:campaign_selected)<<8):0;
    session_offer[1]=new_game_options;session_offer[2]=menu_role==1?(unsigned)new_game_custom_id:0;
}
static void menu_coop_leave(HWND window,const char *reason){
    int in_setup=title_mode;
    coop_lan_close();menu_session=coop_mode=coop_connected=coop_pack_request=0;
    draw_requested=0;memset(held_keys,0,sizeof held_keys);
    if(in_setup){
        new_game_menu=menu_role==2?COOP_ADDRESS_PAGE:new_game_custom_id?2:5;
        if(new_game_menu==2)new_game_row=new_game_preference;
        snprintf(menu_error,sizeof menu_error,"%s",reason?reason:"");
    }else{
        objects.progress->complete=0;menu_role=0;frontend_title();
        if(reason)MessageBoxA(window,reason,"Multiplayer",MB_OK);
    }
    SetWindowTextA(window,"Tomb Raider Beyond");
}
static int menu_coop_poll(HWND window){
    int r=coop_lan_setup(build_signature,(unsigned)setup_stage,session_offer[setup_stage],peer_offer+setup_stage);
    if(r<0){menu_coop_leave(window,coop_lan_error());return 0;}
    if(!r || ++setup_stage<3)return 0;
    int me=menu_role-1;
    uint32_t *host=me?peer_offer:session_offer,*client=me?session_offer:peer_offer;
    unsigned number=host[0]&255,campaign=host[0]>>8;
    if(!number || number>=LEVEL_CHOICE_COUNT || campaign>CAMPAIGN_COMBINED || host[2]>INT_MAX ||
       (host[2] && (number!=1 || campaign!=CAMPAIGN_TR)) || (client[1]&~(uint32_t)COOP_VISUAL_OPTIONS)){
        menu_coop_leave(window,"Invalid multiplayer level or preferences");return 0;
    }
    campaign_selected=(int)campaign;custom_campaign_id=(int)host[2];
    if(!load_game_level((int)number,0,NULL)){
        custom_campaign_id=0;menu_coop_leave(window,"Could not load the host's level");return 0;
    }
    if(!tomb_playtest_init(&partner,level,sine_table,visual)){menu_coop_leave(window,"Could not initialise the second player");return 0;}
    partner.movement_only=1;partner.objects=&objects;
    coop.players[me]=&play;coop.players[1-me]=&partner;
    for(int i=0;i<2;i++){
        uint32_t options=i?(host[1]&~(uint32_t)COOP_VISUAL_OPTIONS)|(client[1]&COOP_VISUAL_OPTIONS):host[1];
        tomb_gameplay_start(coop.players[i],options);
        coop.cameras[i]=objects.camera;coop.last_targets[i]=objects.last_target;
    }
    if(!caves_coop_enable_pickups(&coop) || !tomb_enemies_coop_init(&objects,coop.players[0],coop.players[1])){
        menu_coop_leave(window,"Could not initialise shared pickups and enemies");return 0;
    }
    coop_signature=caves_hash(build_signature,level->file_data,level->file_size);
    coop_mode=menu_role;coop_pack_request=draw_requested=0;coop_camera_random=1;
    memset(held_keys,0,sizeof held_keys);
    return 1;
}
