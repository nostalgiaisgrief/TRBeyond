#ifndef TOMB_MENU_LAYOUT_H
#define TOMB_MENU_LAYOUT_H

/* Coordinates in the centred 640 x 480 menu viewport. */
enum { MENU_LIST_WIDTH=380, MENU_LIST_ROWS=10, MENU_ROW_STEP=18,
       MENU_CONTROL_ROWS=11, MENU_CONTROL_WIDTH=420, MENU_CONTROL_HEIGHT=290,
       MENU_DETAIL_ROWS=14, MENU_DETAIL_WIDTH=460, MENU_DETAIL_STEP=26 };
typedef struct MenuList { int top,height,first,visible; } MenuList;

static inline int menu_scroll(int first,int selected,int count,int limit){
    if(first>count-limit)first=count-limit;
    if(first<0)first=0;
    if(selected<0)return 0;
    if(selected<first)return selected;
    if(selected>=first+limit)return selected-limit+1;
    return first;
}
static inline MenuList menu_list_frame(int visible,int first){
    int height=40+MENU_ROW_STEP*visible;
    return (MenuList){(480-height)/2,height,first,visible};
}
static inline MenuList menu_list(int count,int selected,int *offset){
    int visible=count>MENU_LIST_ROWS?MENU_LIST_ROWS:count;
    int first=menu_scroll(offset?*offset:0,selected,count,MENU_LIST_ROWS);
    if(offset)*offset=first;
    return menu_list_frame(visible,first);
}
/* Centre the row highlights below the 22-unit heading. Text uses baselines. */
static inline int menu_row(MenuList list,int row){return list.top+48+row*MENU_ROW_STEP;}
static inline int menu_arrow_up(MenuList list){return list.top-7;}
static inline int menu_arrow_down(MenuList list){return list.top+list.height+23;}
static inline int menu_detail_height(int count){
    return 42+MENU_DETAIL_STEP*(count>MENU_DETAIL_ROWS?MENU_DETAIL_ROWS:count);
}
/* Scale by vertical resolution, extending the horizontal space on wide
   displays. A smaller native window must not shrink glyphs below 1:1. */
static inline int menu_hud_height(int output,int selected){
    int logical=selected>0 && selected<480?selected:480;
    return output<1?1:output<logical?output:logical;
}
#endif
