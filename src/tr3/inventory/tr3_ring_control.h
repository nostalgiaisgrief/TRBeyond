enum { RING_IDLE, RING_COLLAPSE, RING_EXPAND, RING_SELECT_ITEM,
       RING_RETRACT, RING_INSPECT, RING_CANCEL_ITEM, RING_CONFIRM_ITEM };
/* TR3 PC inventory updates in 60 Hz motion units, separate from gameplay. */
static void inventory_sound(unsigned id){
    if(level && level->sound_map)play_home_effect_flags(id,-1,0,0,0,2);
}
static void inventory_music(int open){
    /* 435503 sends zero to 475280 (-2400 hundredths of a dB). */
    if(music)SDL_SetAudioStreamGain(music,!sound_options.music?0.f:
        open?.063095734f:tr3_music_volume(sound_options.music)/255.f);
}
static int inventory_ring_id(int phase){
    return phase==HOME_KEYS?2:phase==HOME_OPTIONS || phase==HOME_PASSPORT?1:0;
}
static void inventory_enter(void){
    inventory_captured=0;
    inventory_return=inventory_delay=0;
    for(unsigned i=0;i<32;i++)home_voice_stop(home_voices+i);
    inventory_music(1);
    inventory_sound(111);
}
static void home_inventory_open(int phase){
    if(home_phase==HOME_PLAY)inventory_enter();
    tr3_home_clock_reset();
    inventory_motion=inventory_motion_tick=inventory_use=menu_return_age=0;
    home_phase=phase;
    inventory_age=inventory_turn=inventory_selected=inventory_select_age=0;
    memset(inventory_spin,0,sizeof inventory_spin);
    int entries[32],id=inventory_ring_id(phase);
    int count=id==1?4:home_inventory_list(id==2,entries);
    option_index=inventory_cursor[id]<count?inventory_cursor[id]:0;
}
static void home_ring_to(int phase){
    inventory_cursor[inventory_ring_id(home_phase)]=option_index;
    inventory_motion=RING_COLLAPSE;
    inventory_motion_tick=0;
    inventory_destination=phase;
    inventory_switch_direction=(phase==HOME_OPTIONS || home_phase==HOME_KEYS)?1:-1;
    if(phase==HOME_PLAY && !inventory_use)inventory_sound(112);
}
static int inventory_align(int i,int target){
    int delta=target-inventory_spin[i];
    if(delta)inventory_spin[i]=(int16_t)((inventory_spin[i]+(delta>0 && delta<32768?1024:-1024))&0xfc00);
    return inventory_spin[i]==target;
}
static void inventory_spin_tick(int count){
    for(int i=0;i<count;i++){
        int angle=inventory_spin[i];
        if(i==option_index && !inventory_turn){
            if(!inventory_selected)inventory_spin[i]=(int16_t)(angle+256);
        }else{
            int step=i==option_index?512:256;
            inventory_spin[i]=(int16_t)(angle>step?angle-step:angle< -step?angle+step:0);
        }
    }
}
/* 436a50: advance one frame, then wait for the descriptor's delay. */
static int inventory_animate(int *frame,int goal){
    if(*frame==goal)return 1;
    if(inventory_delay)inventory_delay--;
    else{*frame+=*frame<goal?1:-1;inventory_delay=1;}
    return 0;
}
static void inventory_motion_step(unsigned buttons){
    if(inventory_motion==RING_SELECT_ITEM){
        int entries[32],count=home_inventory_list(home_phase==HOME_KEYS,entries);
        if(option_index>=count){inventory_use=0;home_ring_to(HOME_PLAY);return;}
        const Tr3TitleItem *item=home_inventory_items+entries[option_index];
        int aligned=inventory_align(option_index,item->y_select);
        if(inventory_select_age<16){inventory_select_age++;return;}
        if(!aligned || !inventory_animate(&inventory_item_frame,inventory_frame_goal(inventory_use)))return;
        /* 487750: weapons, medipacks and keys confirm automatically. */
        inventory_motion=((inventory_use>=194 && inventory_use<=200) ||
                          inventory_use==203 || inventory_use>=238)?RING_INSPECT:RING_RETRACT;
        return;
    }
    if(inventory_motion==RING_INSPECT){
        if(!(buttons&(TOMB_RING_BACK|TOMB_RING_SELECT)))return;
        inventory_motion=(buttons&TOMB_RING_BACK)?RING_CANCEL_ITEM:RING_CONFIRM_ITEM;
        inventory_delay=0;
        return;
    }
    if(inventory_motion==RING_CANCEL_ITEM || inventory_motion==RING_CONFIRM_ITEM){
        if(!inventory_animate(&inventory_item_frame,0))return;
        if(inventory_motion==RING_CONFIRM_ITEM)inventory_motion=RING_RETRACT;
        else if(--inventory_select_age==0){
            inventory_sound(112);
            inventory_motion=inventory_use=inventory_selected=0;
        }
        return;
    }
    if(inventory_motion==RING_RETRACT){
        if(--inventory_select_age==0){
            inventory_selected=inventory_item_frame=0;
            home_ring_to(HOME_PLAY);
        }
        return;
    }
    int duration=inventory_destination==HOME_PLAY?32:24;
    int tick=++inventory_motion_tick;
    inventory_age=inventory_motion==RING_COLLAPSE?32-32*tick/duration:32*tick/duration;
    if(tick!=duration)return;
    if(inventory_motion==RING_COLLAPSE && inventory_destination==HOME_PLAY){
        inventory_motion=0;home_phase=HOME_PLAY;
        inventory_music(0);inventory_captured=0;
        if(inventory_use)tr3_home_inventory_select(&home,inventory_use);
        else tr3_home_inventory_cancel(&home);
        inventory_use=0;c_block_all();
    }else if(inventory_motion==RING_COLLAPSE){
        home_inventory_open(inventory_destination);
        inventory_motion=RING_EXPAND;
    }else{inventory_motion=0;inventory_age=32;}
}
