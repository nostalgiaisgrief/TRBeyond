/* TR1 styling adapter: TITLE supplies the font and bevel palette only.
   No player, level simulation, settings write or sound output is created. */
typedef struct Tr1LauncherStyle {
    TombLevel *data;
    TombVisual *view;
    GLuint *font;
} Tr1LauncherStyle;
int tr1_launcher_available(void){
    source_available=0;source_legacy=0;
    for(int i=0;i<3;i++)if(source_valid(i))source_available|=1u<<i;
    if(!(source_available&2)){source_legacy=1;if(source_valid(1))source_available|=2;else source_legacy=0;}
    return source_available!=0;
}
static void tr1_launcher_glyph(void *context,const TombTextGlyph *g){
    Tr1LauncherStyle *s=context;int sprite=tomb_hazard_sprite(s->view,190,g->glyph,NULL);if(sprite<0)return;
    const unsigned char *p=s->view->sprite_textures+16*sprite;unsigned tile=u16(p);
    if(tile>=s->view->tile_count)return;
    float x0=(float)(g->x+((int64_t)s16(p+8)*g->scale_x>>16)),y0=(float)(g->y+((int64_t)s16(p+10)*g->scale_y>>16));
    float x1=(float)(g->x+((int64_t)s16(p+12)*g->scale_x>>16)),y1=(float)(g->y+((int64_t)s16(p+14)*g->scale_y>>16));
    float u=p[2]/256.f,v=p[3]/256.f,du=(u16(p+4)+1)/65536.f,dv=(u16(p+6)+1)/65536.f;
    glBindTexture(GL_TEXTURE_2D,s->font[tile]);glBegin(GL_QUADS);
    glTexCoord2f(u,v);glVertex2f(x0,y0);glTexCoord2f(u+du,v);glVertex2f(x1,y0);
    glTexCoord2f(u+du,v+dv);glVertex2f(x1,y1);glTexCoord2f(u,v+dv);glVertex2f(x0,y1);glEnd();
}
void tr1_launcher_style_free(TombLauncherStyle *style){
    Tr1LauncherStyle *s=style->context;if(!s)return;
    if(s->font){glDeleteTextures((GLsizei)s->view->tile_count,s->font);free(s->font);}
    tomb_visual_free(s->view);tomb_level_free(s->data);free(s);memset(style,0,sizeof *style);
}
int tr1_launcher_style_open(TombLauncherStyle *style){
    Tr1LauncherStyle *s=calloc(1,sizeof *s);if(!s)return 0;style->context=s;
    char path[MAX_PATH],relative[64],error[256],settings[MAX_PATH];
    snprintf(settings,sizeof settings,"%s/Config/TR1/settings.ini",install_root);
    int deadzone=(int)GetPrivateProfileIntA("VR","deadzone",18,settings);
    if(deadzone<0 || deadzone>50)deadzone=18;
    style->vr_menu_threshold=.6+.4*deadzone/100.0;
    int source=source_choose(source_available,source_preference(settings,"level_source",""));
    snprintf(relative,sizeof relative,"DATA/TITLE.%s",source_legacy && source==1?"PHD":"TBL");
    source_path_for(path,relative,source);
    s->data=tomb_level_load(path,error,sizeof error);if(!s->data)goto fail;
    s->view=tomb_visual_load(s->data,error,sizeof error);if(!s->view)goto fail;
    s->font=calloc(s->view->tile_count,sizeof *s->font);if(!s->font)goto fail;
    unsigned char *rgba=malloc(65536*4);if(!rgba)goto fail;
    const unsigned char *light=s->data->file_data+s->data->item_parsed_bytes+4096;
    for(int glyph=0;glyph<110;glyph++){
        int sprite=tomb_hazard_sprite(s->view,190,glyph,NULL);if(sprite<0)continue;
        unsigned tile=u16(s->view->sprite_textures+16*sprite);
        if(tile>=s->view->tile_count || s->font[tile])continue;
        for(size_t j=0;j<65536;j++){
            if(s->view->rgba_tiles){memcpy(rgba+j*4,s->view->rgba_tiles+((size_t)tile*65536+j)*4,4);continue;}
            unsigned index=s->view->tiles[tile*65536+j],mapped=light[index];
            for(int c=0;c<3;c++)rgba[j*4+c]=(unsigned char)(s->view->palette[mapped*3+c]*255/63);
            rgba[j*4+3]=index?255:0;
        }
        glGenTextures(1,s->font+tile);glBindTexture(GL_TEXTURE_2D,s->font[tile]);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,256,256,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    }
    free(rgba);style->glyph=tr1_launcher_glyph;style->palette=s->view->palette;return 1;
fail:tr1_launcher_style_free(style);return 0;
}

static void launcher_edge(const TombLauncherStyle *style,double x,double y,double w,double h,int index,double scale){
    const unsigned char *c=style->palette+index*3;glColor3f(c[0]/63.f,c[1]/63.f,c[2]/63.f);
    glBegin(GL_QUADS);glVertex2d(x,y);glVertex2d(x+w*scale,y);glVertex2d(x+w*scale,y+h*scale);glVertex2d(x,y+h*scale);glEnd();
}
static void launcher_entry(const TombLauncherStyle *style,const TombDialogEntry *entry,const char *text,float brightness,int w,int h,double scale){
    TombTextStyle font={0,0,65536,65536,1,6,0};
    if(entry->panel_width){
        int bounds[4];tomb_dialog_bounds(entry,tomb_text_width(text,&font),bounds);
        double x=(w-640*scale)/2+bounds[0]*scale,y=(h-480*scale)/2+bounds[1]*scale;
        int bw=bounds[2],bh=bounds[3];glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
        launcher_edge(style,x,y-scale,bw+1,1,15,scale);launcher_edge(style,x,y,bw,1,31,scale);
        launcher_edge(style,x+bw*scale,y,1,bh+1,15,scale);launcher_edge(style,x+(bw+1)*scale,y,1,bh+2,31,scale);
        launcher_edge(style,x,y+bh*scale,bw+1,1,15,scale);launcher_edge(style,x-scale,y+(bh+1)*scale,bw+2,1,31,scale);
        launcher_edge(style,x-scale,y-scale,1,bh+2,15,scale);launcher_edge(style,x,y,1,bh+1,31,scale);
    }
    font=(TombTextStyle){(int)(entry->x*scale),(int)(entry->y*scale),(int32_t)(scale*65536),(int32_t)(scale*65536),1,6,(uint16_t)entry->flags};
    glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glColor3f(brightness,brightness,brightness);
    tomb_text_layout(text,&font,w,h,style->glyph,style->context);
    glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
}
void tr1_selector_draw(const TombLauncherGame *games,int count,const TombLauncherSelection *selection,const TombLauncherStyle *style,int w,int h){
    glViewport(0,0,w,h);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);glDisable(GL_SCISSOR_TEST);glDisable(GL_BLEND);glAlphaFunc(GL_GREATER,.5f);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,w,h,0,-4096,4096);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    double scale=fmax(.5,fmin(w/640.0,h/480.0));
    int selected_row=selection->current==count?count+1:selection->current;
    TombDialogEntry entries[32];tomb_dialog_layout(71,selected_row,1,entries);
    for(int i=0;i<count+4;i++){
        entries[i].flags=TOMB_TEXT_CENTRE|TOMB_TEXT_MIDDLE;entries[i].y+=250;
        if(entries[i].panel_width)entries[i].panel_width=i==0?390:i==1?386:378;
    }
    entries[0].panel_height=40+18*(count+2);
    launcher_entry(style,entries," ",1,w,h,scale);launcher_entry(style,entries+1,"Select Game",1,w,h,scale);
    for(int i=0;i<count;i++)launcher_entry(style,entries+i+2,games[i].name,selection->available&(1u<<i)?1:.35f,w,h,scale);
    launcher_entry(style,entries+count+3,"Quit",1,w,h,scale);
}

#ifdef TOMB_BUILD_TESTS
int tr1_launcher_idle(void){return !level && !visual && !sound_output && !ring_sound_output;}
#endif
