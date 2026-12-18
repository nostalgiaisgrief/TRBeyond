#include "../../shared/ui/menu_layout.h"
static void hud_sprite(int index,int x,int y,int scale){
    if((unsigned)index>=level->sprites.count)return;
    const uint8_t *s=level->sprites.data+index*16;
    unsigned tile=tr2_u16(s);if(tile>=level->tile_count)return;
    float u=(s[2]+.5f)/256.f,v=(s[3]+.5f)/256.f;
    float ue=(s[2]+tr2_u16(s+4)/256.f-.5f)/256.f,ve=(s[3]+tr2_u16(s+6)/256.f-.5f)/256.f;
    int x0=x+tr2_asr(scale*tr2_i16(s+8),16),x1=x+tr2_asr(scale*tr2_i16(s+12),16),y0=y+tr2_asr(scale*tr2_i16(s+10),16),y1=y+tr2_asr(scale*tr2_i16(s+14),16);
    glBindTexture(GL_TEXTURE_2D,textures[tile]);glBegin(GL_QUADS);
    glTexCoord2f(u,v);glVertex2i(x0,y0);glTexCoord2f(ue,v);glVertex2i(x1,y0);
    glTexCoord2f(ue,ve);glVertex2i(x1,y1);glTexCoord2f(u,ve);glVertex2i(x0,y1);glEnd();
}

enum { HUD_BASE_WIDTH = 640 };

static void sprite_hud(int hud_width,int hud_height){
    int active=world.assault_visible;
    for(int i=0;i<12;i++)active|=pickup_icons[i].ticks;
    if(!active)return;
    glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT);glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);glDisable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.5f);glColor3f(1,1,1);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,hud_width,hud_height,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    if(world.assault_visible){
        Tr2TimerGlyph glyphs[32];int first=sprite_index(261);
        int count=tr2_assault_glyphs((unsigned)world.assault_ticks,hud_width,glyphs);
        if(first>=0)for(int i=0;i<count;i++)hud_sprite(first+glyphs[i].sprite,glyphs[i].x,glyphs[i].y,65536);
    }
    int step=HUD_BASE_WIDTH/10,x=hud_width-step,y=hud_height-step,drawn=0;
    for(int i=0;i<12;i++,x-=step)if(pickup_icons[i].ticks){
        if(drawn==4 || drawn==8){x=hud_width-step;y-=2*step/3;}
        hud_sprite(pickup_icons[i].sprite,x,y,12288);
        drawn++;
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();
}
static void bar_line(int x0,int y0,int x1,int y1,int red,int green,int blue){
    /* 423b10 chooses the closest level-palette entry for each UI colour. */
    int best=0,distance=INT_MAX;
    for(int i=0;i<256;i++){const uint8_t *p=level->palette+i*3;int r=p[0]*4-red,g=p[1]*4-green,b=p[2]*4-blue,d=r*r+g*g+b*b;if(d<distance){distance=d;best=i;}}
    const uint8_t *p=level->palette+best*3;glColor3ub((uint8_t)(p[0]*4),(uint8_t)(p[1]*4),(uint8_t)(p[2]*4));
    int left=x0<x1?x0:x1,top=y0<y1?y0:y1,right=x0>x1?x0:x1,bottom=y0>y1?y0:y1;
    glBegin(GL_QUADS);glVertex2i(left,top);glVertex2i(right+1,top);glVertex2i(right+1,bottom+1);glVertex2i(left,bottom+1);glEnd();
}
static void status_bar(int amount,int air,int hud_width){
    if(amount<0)return;int x=air?hud_width-110:8;
    for(int y=7;y<=13;y++)bar_line(x-2,y,x+101,y,0,0,0);
    bar_line(x-2,14,x+102,14,64,64,64);bar_line(x+102,6,x+102,14,64,64,64);
    bar_line(x-2,6,x+102,6,255,255,255);bar_line(x-2,6,x-2,14,255,255,255);
    if(amount>0)for(int y=8;y<=12;y++)bar_line(x,y,x+amount,y,air?(y==9?255:0):255,air?(y==9?255:0):(y==9?128:0),air?255:0);
}
static void status_bars(int hud_width,int hud_height,int flash,int health_only){
    glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT);glDisable(GL_DEPTH_TEST);glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,hud_width,hud_height,0,-1,1);glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    status_bar(tr2_health_bar(actor.control.health,health_timer,actor.gun_status,flash),0,hud_width);
    if(!health_only)status_bar(tr2_air_bar(water.air,actor.control.water_status,flash),1,hud_width);
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();
}
void tr2_home_inventory_health(int w,int h,int flash){
    if(!level || w<1 || h<1)return;
    /* Inventory item display 4240ff refreshes the same timer used in play. */
    health_timer=40;
    int hud_height=menu_hud_height(h,resolution_setting==3?240:480);
    int hud_width=(int)lround((double)w*hud_height/h);
    status_bars(hud_width>0?hud_width:1,hud_height,flash,1);
}
void tr2_home_render(int w,int h){
    if(w<1 || h<1)return;
    int full_w=w,full_h=h;if(force43)tomb_render_fit43(&w,&h);
    width=w;height=h;if(!level)return;
    tr2_resolution_extent(resolution_setting,w,h,&width,&height);
    render_pixel_scale=(double)width*h/(height*(double)w);
    render();
    if(width!=w || height!=h)tomb_render_enlarge(&resolution_surface,width,height,w,h);
    width=w;height=h;render_pixel_scale=1;glViewport(0,0,w,h);if(!cutscene){
        int hud_height=menu_hud_height(h,resolution_setting==3?240:480);
        int hud_width=(int)lround((double)w*hud_height/h);
        if(hud_width<1)hud_width=1;
        sprite_hud(hud_width,hud_height);status_bars(hud_width,hud_height,(simulation_ticks/6)%2==0,0);
        if(tr2_tps_active(level) && !tr2_tps_lock_on() && !world.finished && world.vehicle<0 && actor.gun_status==4){
            tomb_shooter_crosshair(w,h);
        }
        int weapon=world.combat->weapon;
        if(actor.gun_status==4 && weapon>=2 && weapon<=7)
            tr2_draw_ammo(level,textures,hud_width,hud_height,world.combat->ammo[weapon]/(weapon==4?6:1));
        if(level_name_seconds>0 && !world.finished && !world.cinematic_active &&
           (level->custom.options&TR2_SHOW_LEVEL_NAME))
            tr2_draw_hud_text(level,textures,hud_width,hud_height,hud_width*.5f,hud_height-24,
                              level_name_caption,1);
    }
    tomb_render_center(&aspect_surface,w,h,full_w,full_h);
}
