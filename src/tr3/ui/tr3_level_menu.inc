static void home_menu_text(const char *text,int y,int colour){
    Tr3MenuGlyph glyphs[128];int n=tr3_menu_text_layout(text,320-tr3_menu_text_width(text)/2,y,glyphs);
    for(int i=0;i<n;i++){
        Tr3MenuGlyph g=glyphs[i];if(g.glyph<0 || g.glyph>=110)continue;
        const uint8_t *sp=level->sprites.data+(font_base+g.glyph)*16;
        double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
        glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);
        for(int shadow=1;shadow>=0;shadow--){
            glBegin(GL_QUADS);for(int k=0;k<4;k++){
                int right=k==1||k==2,bottom=k>=2;
                if(shadow)glColor3f(0,0,0);else home_text_colour(colour,bottom);
                glTexCoord2d(u+right*du,v+bottom*dv);glVertex2i(g.x+shadow+tr3_i16(sp+8+4*right),g.y+shadow+tr3_i16(sp+10+4*bottom));
            }glEnd();
        }
    }
}
/* Text backing 46b340 and twelve-line bevel 46b120, in 640x480 units. */
static void home_menu_line(int x,int y,int x2,int y2,unsigned colour){
    glColor3ub((colour>>16)&255,(colour>>8)&255,colour&255);
    glBegin(GL_QUADS);
    if(y==y2){glVertex2i(x,y);glVertex2i(x2+1,y);glVertex2i(x2+1,y+1);glVertex2i(x,y+1);}
    else{glVertex2i(x,y);glVertex2i(x+1,y);glVertex2i(x+1,y2+1);glVertex2i(x,y2+1);}
    glEnd();
}
static void home_menu_panel(int width,int height,int baseline){
    int x=318-width/2,y=baseline-15,w=width+4,h=height?height-2:16;
    glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_QUADS);glColor4ub(0,63,255,80);glVertex2i(x,y);glVertex2i(x+w+1,y);
    glColor4ub(0,63,31,80);glVertex2i(x+w+1,y+h+1);glVertex2i(x,y+h+1);glEnd();
    glDisable(GL_BLEND);
    int lines[60];tr3_menu_border(x,y,w,h,lines);
    for(int i=0;i<12;i++){int *p=lines+5*i;home_menu_line(p[0],p[1],p[2],p[3],p[4]);}
    glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);
}
static void sound_options_draw(void){
    home_menu_panel(140,87,208);
    home_menu_panel(136,0,210);
    home_menu_panel(128,0,240+25*sound_options.row);
    home_menu_text("Set Volumes",210,0);
    char value[16];snprintf(value,sizeof value,"| %2d",sound_options.music);home_menu_text(value,240,0);
    snprintf(value,sizeof value,"} %2d",sound_options.effects);home_menu_text(value,265,0);
}
static void detail_draw(void){
 int rows=detail_rows(),top=(480-42-26*rows)/2;
 home_menu_panel(460,42+26*rows,top+15);home_menu_panel(456,22,top+17);home_menu_text("Detail Levels",top+18,0);
 for(int row=0;row<rows;row++){
  int setting=detail_setting(row),y=top+46+26*row;const char *value="PC";char line[128];
  static const char *const resolutions[]={"Full","1024x768","800x600","640x480","512x240"};
  if(setting==0 && (tr3_sources[0] || tr3_sources[1] || tr3_sources[2] || tr3_sources[3]))value="Custom";
  if(setting==1)value=detail_resolution || detail_force43 || detail_framerate || !detail_filtering || detail_particles || detail_water || detail_ps1_effects?"Custom":"PC";
  else if(setting==2)value=resolutions[detail_resolution];
  else if(setting==3)value=detail_force43?"On":"Off";
  else if(setting==4)value=detail_framerate==1?"60":detail_framerate==2?"30":"Off";
  else if(setting==6)value=detail_filtering?"On":"Off";
  else if(setting==8)value=detail_water?"PS1":"PC";
  else if(setting==7)value="Original";
  else if(setting==12)value=detail_particles?"Scaled":"Native";
  else if(setting==14)value=detail_ps1_effects?"On":"Off";
  int source=detail_source_index(setting);if(source>=0)value=tr3_sources[source]?"PS1":"PC";
  if(row==detail_row)home_menu_panel(448,20,y);
  snprintf(line,sizeof line,"%s: %s",source>=0?tr3_source_labels[source]:setting==14?DETAIL_PS1_EXTRA_EFFECTS:setting==12?"Particle Size":detail_option_labels[setting],value);c_text_at(110,y,line,detail_editable(setting)?0:2);
 }
}
static void home_records_draw(void){
    Tr3Course c;if(!tr3_home_course(&home,&c))return;
    /* Stopwatch requester 439ec0/439370: 18-pixel rows, seven-row view,
       bottom-relative heading -196 and first row -168 at 640x480. */
    home_menu_panel(296,166,282);home_menu_panel(292,0,284);
    home_menu_text("BEST TIMES",284,0);
    Tr3RecordRow rows[24];int count=tr3_course_records(&c,rows);
    for(int i=0;i<7 && record_scroll+i<count;i++)home_menu_text(rows[record_scroll+i].text,312+i*18,rows[record_scroll+i].colour);
}
static const char *home_inventory_name(int object){return inventory_label(start_level,object);}
