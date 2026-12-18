/* Main title menu from root 45229d..45260c: Up/Down clamp, Confirm enters
   New Game/Load/Options/Exit. The user-requested Beyond mode/level flow is
   a frontend extension; only Original is enabled; every listed level can launch. */
#ifndef TR4_MENU_STATE_H
#define TR4_MENU_STATE_H
#include <stdint.h>
enum {MENU_TITLE, MENU_LOAD, MENU_OPTIONS, MENU_CONTROLS, MENU_GAME_MODE, MENU_LEVEL_SELECT};
enum {MENU_NONE, MENU_NEW_GAME, MENU_EXIT};
typedef struct {int page,selection,root_selection,music_volume,sound_volume;} Tr4GMenu;
static int tr4g_menu_step(Tr4GMenu *m,unsigned input,int level_count){
 int count=(m->page==MENU_TITLE||m->page==MENU_GAME_MODE)?4:m->page==MENU_LEVEL_SELECT?level_count:m->page==MENU_OPTIONS?5:1;
 if((input&1)&&m->selection>0)m->selection--;
 if((input&2)&&m->selection<count-1)m->selection++;
 if(input&0x200000){if(m->page==MENU_LEVEL_SELECT){m->page=MENU_GAME_MODE;m->selection=0;}else if(m->page==MENU_GAME_MODE){m->page=MENU_TITLE;m->selection=0;}else if(m->page==MENU_CONTROLS){m->page=MENU_OPTIONS;m->selection=0;}else if(m->page){m->page=MENU_TITLE;m->selection=m->root_selection;}return MENU_NONE;}
 if(m->page==MENU_OPTIONS&&m->selection==1){if((input&4)&&m->music_volume>0)m->music_volume--;if((input&8)&&m->music_volume<100)m->music_volume++;}
 if(m->page==MENU_OPTIONS&&m->selection==2){if((input&4)&&m->sound_volume>0)m->sound_volume--;if((input&8)&&m->sound_volume<100)m->sound_volume++;}
 if(input&0x100000){
  if(m->page==MENU_TITLE){
   if(m->selection==0){m->page=MENU_GAME_MODE;m->selection=0;return MENU_NONE;}
   if(m->selection==3)return MENU_EXIT;
   m->root_selection=m->selection;m->page=m->selection==1?MENU_LOAD:MENU_OPTIONS;m->selection=0;
  }else if(m->page==MENU_GAME_MODE&&!m->selection){m->page=MENU_LEVEL_SELECT;m->selection=0;}
  else if(m->page==MENU_LEVEL_SELECT)return MENU_NEW_GAME;
  else if(m->page==MENU_OPTIONS&&!m->selection){m->page=MENU_CONTROLS;m->selection=0;}
 }
 return MENU_NONE;
}
#endif
