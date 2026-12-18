#ifndef TR4_LIST_H
#define TR4_LIST_H
#include "../../shared/ui/menu_layout.h"
#include "../../shared/ui/save_slots.h"
#include "../settings/tr4_options.h"

/* Both TR4 fonts use a centred baseline, with different palette handling. */
typedef struct Tr4ListFont {
 float (*width)(const char *);
 void (*draw)(float,float,const char *,int,int);
} Tr4ListFont;
static void tr4_list_text(Tr4ListFont font,int x,int y,int align,int available,const char *s,int selected,int enabled){
 float width=font.width(s),scale=.68f;
 if(width*scale>available)scale=available/width;
 glPushMatrix();glTranslatef(x-align*width*scale*.5f,y,0);glScalef(scale,.68f,1);
 font.draw(0,0,s,selected,enabled);glPopMatrix();
}
static void tr4_panel(int x,int y,int w,int h,float opacity){
 glDisable(GL_TEXTURE_2D);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 glColor4f(0,0,0,opacity);glRecti(x,y,x+w,y+h);glDisable(GL_BLEND);
}
static void tr4_scroll_arrow(int y,int direction){
 glDisable(GL_TEXTURE_2D);glColor3f(1,1,1);glBegin(GL_TRIANGLES);
 glVertex2i(314,y-3*direction);glVertex2i(326,y-3*direction);glVertex2i(320,y+4*direction);glEnd();
}
static MenuList tr4_list_begin(Tr4ListFont font,const char *heading,int count,int selected,int *first){
 MenuList list=menu_list(count,selected,first);
 tr4_panel(130,list.top,380,list.height,.78f);
 tr4_panel(132,list.top+2,376,20,.55f);
 if(count)tr4_panel(140,menu_row(list,selected-list.first)-14,360,16,.65f);
 tr4_list_text(font,320,list.top+18,0,360,heading,0,1);
 if(list.first)tr4_scroll_arrow(list.top-8,-1);
 if(list.first+list.visible<count)tr4_scroll_arrow(list.top+list.height+8,1);
 return list;
}
static void tr4_slot_draw(Tr4ListFont font,int y,int slot,const char *name,int selected){
 if(!name){
  char empty[40];snprintf(empty,sizeof empty,"- EMPTY SLOT %d -",slot+1);
  tr4_list_text(font,320,y,0,340,empty,selected,1);
 }else{
  tr4_list_text(font,150,y,-1,295,name,selected,1);
  tr4_list_text(font,490,y,1,35,"OG",selected,1);
 }
}
enum { TR4_RESET_KEYS=18 };
static void tr4_controls_draw(Tr4ListFont font,int row,int waiting){
 static int first;
 first=menu_scroll(first,row,TR4_RESET_KEYS+1,MENU_CONTROL_ROWS);
 tr4_panel(110,95,MENU_CONTROL_WIDTH,MENU_CONTROL_HEIGHT,.78f);
 tr4_list_text(font,320,118,0,400,"Original",0,1);
 if(first)tr4_scroll_arrow(87,-1);
 if(first+MENU_CONTROL_ROWS<=TR4_RESET_KEYS)tr4_scroll_arrow(393,1);
 for(int j=0;j<MENU_CONTROL_ROWS;j++){
  int i=first+j,y=146+j*19;
  if(i==TR4_RESET_KEYS){tr4_list_text(font,320,y,0,380,"Restore Defaults",i==row,1);break;}
  char key[64];tr4_options_key_name(i,key,sizeof key);
  tr4_list_text(font,135,y,-1,190,tr4_control_names[i],0,1);
  tr4_list_text(font,340,y,-1,170,waiting && i==row?"...":key,i==row,1);
 }
}
#endif
