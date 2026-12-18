/* Use keypad scan codes so Num Lock does not change the movement bindings.
   Extended navigation keys remain distinct from their keypad equivalents. */
static unsigned input_key(WPARAM key,LPARAM flags) {
    if(!(flags&(1L<<24))) {
        switch((flags>>16)&255) {
        case 0x52:return VK_NUMPAD0;case 0x48:return VK_NUMPAD8;case 0x50:return VK_NUMPAD2;
        case 0x4b:return VK_NUMPAD4;case 0x4d:return VK_NUMPAD6;
        case 0x47:return VK_NUMPAD7;case 0x49:return VK_NUMPAD9;
        }
    }
    return (unsigned)key;
}
#include "../../platform/input/menu_keys.h"
static unsigned tr1_menu_key(unsigned key){
    const unsigned *b=play.shooter.mode?active_mode_bindings():bindings;
    return menu_key_action(key,b[0],b[1],b[2],b[3],b[play.shooter.mode?6:8],
        b[!play.shooter.mode?12:play.shooter.mode==TOMB_MODE_FPS?9:8]);
}
#include "preview_gamepad_runtime.h"
static unsigned keyboard_game_input(void) {
 if(play.shooter.mode==TOMB_MODE_FPS){static const unsigned f[10]={1,2,4,8,128,16,64,TOMB_INPUT_SHOOT,TOMB_INPUT_AIM,0};unsigned in=0;for(int j=0;j<10;j++)if(held_keys[fps_bindings[j]])in|=f[j];return in;}
 if(play.shooter.mode){static const unsigned f[9]={1,2,4,8,128,16,64,TOMB_INPUT_AIM,0};unsigned in=0;for(int j=0;j<9;j++)if(held_keys[shooter_bindings[j]])in|=f[j];return in;}
 static const unsigned flags[13]={1,2,4,8,1024,2048,128,16,64,0,4096,512,0};unsigned input=held_keys[VK_RETURN]?64u:0;
 for(int i=0;i<13;i++)if(held_keys[bindings[i]])input|=flags[i];return input;
}
static unsigned game_input(void){
 unsigned keys=keyboard_game_input(),pad=play.shooter.mode<3?pad_game_input():0;
 if(play.shooter.mode==TOMB_MODE_SHOOTER){
  if(keys&TOMB_INPUT_AIM)tps_aim_device=0;else if(pad&TOMB_INPUT_AIM)tps_aim_device=1;
  tomb_shooter_set_lock_on(&play,tps_aim_methods[tps_aim_device]);
 }
 tomb_shooter_stick(&play,0,0);
 int digital=pad_action(pad_buttons,PAD_FORWARD) || pad_action(pad_buttons,PAD_BACK) || pad_action(pad_buttons,PAD_LEFT) || pad_action(pad_buttons,PAD_RIGHT);
 /* Explicit digital movement takes precedence over a resting/deflected stick. */
 if(keys&15)pad&=~15u;
 else if(play.shooter.mode && play.shooter.mode<3 && !digital && (pad_move_x || pad_move_z))tomb_shooter_stick(&play,pad_move_x,pad_move_z);
 return keys|pad;
}
static int mouse_captured,mouse_camera_active;
static void mouse_release(void){if(mouse_captured){ClipCursor(NULL);ReleaseCapture();ShowCursor(TRUE);mouse_captured=0;}}
static void mouse_inventory_begin(void){
    mouse_camera_active=0;
    /* Quest rings can open after this frame's mouse_update. Fullscreen keeps
       capture throughout menus, so do not expose the cursor between frames. */
    if(!launcher_window.fullscreen)mouse_release();
}
static void mouse_update(HWND window,int suspended){
    if(xr.instance){mouse_release();mouse_camera_active=0;return;}
    mouse_camera_active=play.shooter.mode && !suspended && play.lara.health>0 && !media_busy;
    if(GetActiveWindow()!=window || (!launcher_window.fullscreen && (!play.shooter.mode || suspended || play.lara.health<=0 || media_busy))){mouse_release();return;}
    if(!mouse_captured){SetCapture(window);ShowCursor(FALSE);mouse_captured=1;}
    RECT rect;GetClientRect(window,&rect);POINT corner={rect.left,rect.top},end={rect.right,rect.bottom};ClientToScreen(window,&corner);ClientToScreen(window,&end);
    rect=(RECT){corner.x,corner.y,end.x,end.y};ClipCursor(&rect);
}
static int fullscreen_enter_held;
static LRESULT CALLBACK window_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    /* Handle system close before media/menu input can consume the chord.
       The main loop performs the same orderly cleanup as WM_CLOSE. */
    if(msg==WM_SYSKEYDOWN && wp==VK_F4 && (lp&(1L<<29))){running=0;return 0;}
    if(msg==WM_SETCURSOR && media_busy && LOWORD(lp)==HTCLIENT){SetCursor(NULL);return TRUE;}
    /* Consume the chord before Enter can select a menu item or fire. */
    if(msg==WM_SYSKEYDOWN && wp==VK_RETURN && (lp&(1L<<29))) {
        if(!(lp&(1L<<30)))toggle_fullscreen(w);
        fullscreen_enter_held=1;held_keys[VK_RETURN]=0;return 0;
    }
    if(fullscreen_enter_held && wp==VK_RETURN && (msg==WM_KEYUP || msg==WM_SYSKEYUP)) {
        fullscreen_enter_held=0;held_keys[VK_RETURN]=0;return 0;
    }

    if(msg==WM_INPUT){
        POINT delta;
        if(raw_mouse_delta(lp,&delta) && mouse_captured && mouse_camera_active)tomb_shooter_mouse(&play,delta.x,delta.y);
    }
    if(msg==WM_KILLFOCUS){memset(held_keys,0,sizeof held_keys);memset(stats_consumed_keys,0,sizeof stats_consumed_keys);mouse_release();}
    if(msg==WM_LBUTTONDOWN || msg==WM_LBUTTONUP || msg==WM_RBUTTONDOWN || msg==WM_RBUTTONUP || msg==WM_MBUTTONDOWN || msg==WM_MBUTTONUP){
        unsigned key=(msg==WM_LBUTTONDOWN || msg==WM_LBUTTONUP)?VK_LBUTTON:(msg==WM_RBUTTONDOWN || msg==WM_RBUTTONUP)?VK_RBUTTON:VK_MBUTTON;
        int down=msg==WM_LBUTTONDOWN || msg==WM_RBUTTONDOWN || msg==WM_MBUTTONDOWN;wp=key;lp=0;msg=down?WM_KEYDOWN:WM_KEYUP;
    }
    if(msg==WM_KEYDOWN || msg==WM_KEYUP || msg==WM_SYSKEYDOWN || msg==WM_SYSKEYUP) {
        wp=input_key(wp,lp);
        if(wp<256 && (msg==WM_KEYUP || msg==WM_SYSKEYUP || !(lp&(1L<<30))))menu_blocked_keys[wp]=0;
        if(wp<256 && stats_consumed_keys[wp]){
            held_keys[wp]=0;
            if(msg==WM_KEYUP || msg==WM_SYSKEYUP)stats_consumed_keys[wp]=0;
            return 0;
        }
        if(wp<256)held_keys[wp]=(msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN);
    }
    if(msg==WM_ENTERMENULOOP) { ++menu_entries; return 0; }
    /* Alt is a gameplay key. Do not enter Windows' modal keyboard menu. */
    if(msg==WM_SYSCOMMAND && (wp&0xfff0)==SC_KEYMENU) return 0;
    if((msg==WM_SYSKEYDOWN || msg==WM_SYSKEYUP) && wp==VK_MENU && !inventory_open)return 0;
    /* Keep bare F10 out of the Windows modal menu; retain Alt+F4. */
    if(wp==VK_F10 && msg==WM_SYSKEYUP)return 0;
    if(wp==VK_F10 && msg==WM_SYSKEYDOWN)msg=WM_KEYDOWN;
    if(msg==WM_CLOSE) { running=0; return 0; }
    if(msg==WM_SIZE) { display_size(w); return 0; }
    if(media_busy && (msg==WM_KEYDOWN || msg==WM_KEYUP || msg==WM_SYSKEYDOWN || msg==WM_SYSKEYUP)){if(msg==WM_KEYDOWN && wp==VK_ESCAPE && !(lp&(1L<<30)))media_skip=1;return 0;}
    if(title_mode && new_game_menu==COOP_ADDRESS_PAGE && msg==WM_CHAR){
        size_t n=strlen(host_address);
        if(wp==8){if(address_selected)host_address[0]=0;else if(n)host_address[n-1]=0;address_selected=0;}
        else if((wp>='0' && wp<='9') || wp=='.'){
            if(address_selected){n=0;address_selected=0;}
            if(n+1<sizeof host_address){host_address[n]=(char)wp;host_address[n+1]=0;}
        }
        return 0;
    }
    if(inventory_open && !binding_wait && (msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN)){
        if(wp<256 && menu_blocked_keys[wp])return 0;
        unsigned action=tr1_menu_key(wp==VK_DELETE && !(lp&(1L<<24)) && ((lp>>16)&255)==0x53?VK_DECIMAL:(unsigned)wp);
        if(action){
            if(!(lp&(1L<<30)) || (!coop_mode && inventory_ring.motion.status!=1 && (action&TOMB_MENU_DIRECTIONS)))inventory_input|=action;
            return 0;
        }
    }
    if(coop_mode && msg==WM_KEYDOWN){
        if(menu_session && wp==VK_F10){menu_coop_leave(w,NULL);return 0;}
        if(objects.pickup_claims && coop_connected && play.lara.health>0){
            if(inventory_open)return 0;
            if(wp==bindings[12] && !(lp&(1L<<30))){inventory_begin();return 0;}
            if((wp=='8' || wp=='9') && !(lp&(1L<<30))){coop_pack_request=wp=='8'?COOP_SMALL_PACK:COOP_LARGE_PACK;return 0;}
        }
        if(wp==VK_ESCAPE)running=0;
        if(wp==bindings[9] && !(lp&(1L<<30)))draw_requested=1;
        return 0;
    }
    if(msg==WM_KEYDOWN) {
        if(binding_wait && !(lp&(1L<<30))){
            if(pad_wait){if(wp==VK_ESCAPE)binding_wait=pad_wait=0;return 0;}
            if(wp!=VK_ESCAPE && wp>0 && wp<256){control_bindings()[controls_key_index()]=(unsigned)wp;settings_write();}binding_wait=0;return 0;
        }
        int detail_row=wp==VK_F1?1:wp==VK_F2?2:wp==VK_F3?3:wp==VK_F4?4:wp==VK_F7?5:wp==VK_F8?6:wp==VK_F9?7:0;
        if(detail_row){if(wp<256)held_keys[wp]=0;if(!(lp&(1L<<30))){frontend_detail_cycle(detail_row,1);if(!title_mode){frontend_detail_notice(detail_row);detail_notice_time=3.0;}settings_write();}return 0;}
        if(wp==VK_F5 || wp==VK_F6){
            if(wp==VK_F5 && (play.gameplay_options&TOMB_SAVE_CRYSTALS))return 0;
            if(!(lp&(1L<<30)) && !title_mode && !cinema_mode && !paused && !inventory_open &&
               play.lara.health>0 && !objects.progress->complete){
                inventory_begin();inventory_keys=inventory_key_only=0;options_ring=1;
                tomb_ring_init_options(&inventory_ring,2);ring_previous=inventory_ring;
                passport_shortcut=wp==VK_F5?2:1;passport_save=wp==VK_F5;
            }
            return 0;
        }
        if(caves && objects.progress->complete && !title_mode) {
            if(tr1_menu_key((unsigned)wp)==TOMB_RING_SELECT){if(!(lp&(1L<<30))){if(wp<256){stats_consumed_keys[wp]=1;held_keys[wp]=0;}load_next_level();}return 0;}
            if(wp!='R')return 0;
        }
        if(wp==(play.shooter.mode?active_mode_bindings()[play.shooter.mode==TOMB_MODE_FPS?9:8]:bindings[12]) || wp==VK_ESCAPE) {
            if(!(lp&(1L<<30)) && (play.lara.health>0 || play.dead_ticks>60 || title_mode)){if(inventory_open)inventory_input|=TOMB_RING_BACK;else {death_menu=play.lara.health<=0;inventory_begin();}}
            return 0;
        }
        if(inventory_open)return 0;
        if(wp>='1' && wp<='4'){
            static const int weapons[4]={1,4,2,3};int slot=(int)(wp-'1');
            if(!(lp&(1L<<30)) && !paused && !title_mode && play.lara.health>0 && play.inventory.counts[slot]){
                play.requested_weapon=weapons[slot];
                if(play.pistols.status==0 && !play.shooter.mode)draw_requested=1;
            }
            return 0;
        }
        if(wp==VK_ESCAPE) running=0;
        if(wp=='P' && !(lp&(1L<<30)))toggle_game_pause();
        if(!play.shooter.mode && wp==bindings[9] && !(lp&(1L<<30)))draw_requested=1;
        if(wp=='R') { xr.reset=1;int mode=play.shooter.mode;uint32_t custom_options=play.gameplay_options;cutscene_seen=0;water_particles_reset();tomb_objects_reset(&objects); audio_stop();tomb_sound_output_reset(sound_output);paused=0;camera_hold=0;camera.ready=0;render_reset(); orbit=0; distance=1536; elapsed=0; accumulator=0; pose_mode=0; tomb_playtest_init(&play,level,sine_table,visual); play.movement_only=caves;play.objects=caves?&objects:NULL;if(level_number==0){play.inventory.counts[0]=0;play.inventory.ammo[0]=0;}tomb_gameplay_start(&play,custom_options);tomb_shooter_start(&play,mode);level_inventory=play.inventory; }
        if(wp=='R'){objects.progress->music.current_track=music_source()==0?0:tomb_music_level_track(level_number);draw_requested=0;inventory_open=death_menu=slot_menu=0;play.inventory=level_inventory;}
        return 0;
    }
    return DefWindowProcA(w,msg,wp,lp);
}
