#include "tr3_hud.h"
#include "../world/tr3_course.h"
static int home_health_time,home_last_health;
static void home_records_load(void){
    memset(tr3_saved_records,0,sizeof tr3_saved_records);
    if(play_audio)for(int kind=0;kind<2;kind++)for(int i=0;i<10;i++){
        char key[32];snprintf(key,sizeof key,"%s%d",kind?"Quadbike":"Assault",i);
        unsigned ticks=GetPrivateProfileIntA("Best Times",key,0,tr3_config_path);
        if(ticks<=107997)tr3_saved_records[kind][i]=ticks;
    }
    tr3_home_set_records(&home,tr3_saved_records);
}
static void home_records_save(void){
    Tr3Course c;if(!play_audio || !tr3_home_course(&home,&c) || !memcmp(c.records,tr3_saved_records,sizeof c.records))return;
    char dir[MAX_PATH];snprintf(dir,sizeof dir,"%s",tr3_config_path);char *slash=strrchr(dir,'/');if(!slash)return;*slash=0;
    char *parent=strrchr(dir,'/');if(!parent)return;*parent=0;CreateDirectoryA(dir,NULL);*parent='/';CreateDirectoryA(dir,NULL);
    int ok=1;for(int kind=0;kind<2;kind++)for(int i=0;i<10;i++){
        char key[32],value[24];snprintf(key,sizeof key,"%s%d",kind?"Quadbike":"Assault",i);snprintf(value,sizeof value,"%u",c.records[kind][i]);
        if(!WritePrivateProfileStringA("Best Times",key,value,tr3_config_path))ok=0;
    }
    if(ok)memcpy(tr3_saved_records,c.records,sizeof c.records);
}
static void home_text_colour(int index,int bottom){
    static const unsigned top[14]={0xffffff,0xb0b0,0xa0a0a0,0x6060ff,0xff8080,0x4080c0,0x64d1b6,0xc0ffc0,0xffffff,0xff00ff,0xff00ff,0xff00ff,0xff00ff,0};
    static const unsigned low[14]={0x808080,0x5050,0x181818,0x18,0x180000,0x1040,0x1320b6,0xc0ffc0,0xffffff,0x3f003f,0x3f003f,0x3f003f,0x3f003f,0};
    unsigned c=(bottom?low:top)[index<14?index:0];glColor3ub(tr3_gamma[c&248],tr3_gamma[(c>>8)&248],tr3_gamma[(c>>16)&248]);
}
static void home_course_draw(int w){
    Tr3Course c;if(!tr3_home_course(&home,&c))return;
    int base=-1;for(unsigned i=0;i<level->sequences.count;i++){const uint8_t *p=level->sequences.data+8*i;if(tr3_u32(p)==362)base=tr3_i16(p+6);}if(base<0)return;
    Tr3CourseGlyph glyphs[64];int n=tr3_course_layout(&c,w-1,glyphs);
    glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);
    for(int i=0;i<n;i++){
        Tr3CourseGlyph g=glyphs[i];if((unsigned)(base+g.glyph)>=level->sprites.count)continue;
        const uint8_t *sp=level->sprites.data+(base+g.glyph)*16;
        double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
        glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);
        for(int shadow=1;shadow>=0;shadow--){
            glBegin(GL_QUADS);for(int k=0;k<4;k++){
                int right=k==1||k==2,bottom=k>=2;
                if(shadow)glColor3f(0,0,0);else home_text_colour(g.colour,bottom);
                glTexCoord2d(u+right*du,v+bottom*dv);glVertex2i(g.x+shadow+tr3_i16(sp+8+4*right),g.y+shadow+tr3_i16(sp+10+4*bottom));
            }glEnd();
        }
    }
}
static void home_hud_tick(void){
    home_records_save();
    if(home_health_time>0)home_health_time--;
    if(home.health!=home_last_health){home_last_health=home.health;home_health_time=40;}
}
static void home_hud_bar_draw(int kind,int percent,int w){
    Tr3HudLine lines[16];int n=tr3_hud_bar(kind,percent,w,100,home.poison!=0,lines);
    for(int i=0;i<n;i++){
        Tr3HudLine p=lines[i];glColor3ub((p.colour>>16)&255,(p.colour>>8)&255,p.colour&255);
        int x1=p.x1<p.x2?p.x1:p.x2,x2=p.x1>p.x2?p.x1:p.x2,y1=p.y1<p.y2?p.y1:p.y2,y2=p.y1>p.y2?p.y1:p.y2;
        glBegin(GL_QUADS);glVertex2i(x1,y1);glVertex2i(x2+1,y1);glVertex2i(x2+1,y2+1);glVertex2i(x1,y2+1);glEnd();
    }
}
/* Uniform glyph scale, anchored to the gameplay viewport's right edge. */
static void home_ammo_text(const char *text,int w){
        Tr3MenuGlyph glyphs[128];int n=tr3_menu_text_layout(text,630-tr3_menu_text_width(text),50,glyphs);
        glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);glPushMatrix();
        glTranslated(w-640,0,0);
        for(int i=0;i<n;i++){
            Tr3MenuGlyph g=glyphs[i];if(g.glyph<0 || g.glyph>=110)continue;const uint8_t *sp=level->sprites.data+16*(font_base+g.glyph);
            double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);
            for(int shadow=1;shadow>=0;shadow--){glBegin(GL_QUADS);for(int k=0;k<4;k++){int right=k==1||k==2,bottom=k>=2;if(shadow)glColor3f(0,0,0);else home_text_colour(0,bottom);glTexCoord2d(u+right*du,v+bottom*dv);glVertex2i(g.x+shadow+tr3_i16(sp+8+4*right),g.y+shadow+tr3_i16(sp+10+4*bottom));}glEnd();}
        }
        glPopMatrix();
}
static void home_hud_draw(int w,int h){
    if(w<=0 || h<=0)return;
    int height=menu_hud_height(h,detail_resolution==4?240:480);
    w=(int)lround((double)w*height/h);h=height;
    glDisable(GL_DEPTH_TEST);glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,w,h,0,-1,1);glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    int flash=(visual_tick/6)&1;
    if(home_health_time || home.health<=250 || home.poison)home_hud_bar_draw(1,home.health<=250 && !flash?0:(home.health>0?home.health/10:0),w);
    Tr3CourseSnapshot vehicle;const Tr3HomeItem *ridden=tr3_home_course(&home,&vehicle) && vehicle.vehicle>=0?tr3_home_item(&home,vehicle.vehicle):NULL;
    if(home.water==1 || home.water==2 || (ridden && ridden->object==19))home_hud_bar_draw(2,home.air<=450 && !flash?0:(home.air>0?home.air*100/1800:0),w);
    if(home.sprint_energy<120)home_hud_bar_draw(0,home.sprint_energy*100/120,w);
    int exposure=tr3_home_exposure(&home);if(exposure<600 && (exposure<0 || exposure>=150 || !flash))home_hud_bar_draw(3,exposure<0?0:exposure/6,w);
    home_course_draw(w);
    int ammo=tr3_home_weapon_ammo(&home),pose[9];
    if(ammo>=0 && tr3_home_gun_pose(&home,0,pose)==4 && font_base>=0){
        char text[24];snprintf(text,sizeof text,"%5d",tr3_home_gun_type(&home)==4?ammo/6:ammo);
        home_ammo_text(text,w);
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
}
