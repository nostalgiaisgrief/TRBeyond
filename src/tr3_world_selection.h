static int globe_row,globe_aligned,globe_departing,globe_half;
static int16_t globe_rotation[3];
static uint8_t globe_unavailable[6];
static const int globe_levels[]={1,5,13,1,9,16};
static const char *const globe_names[]={"London","South Pacific Islands","Nevada","India","London","Antarctica"};
static void globe_enter(void){
 clear_home_sound();free(texture_map);texture_map=NULL;tr3_title_close(NULL);memset(&home,0,sizeof home);
 TombLauncherStyle style={0};if(!tr3_title_style(&style)){home_phase=HOME_FAILED;return;}init_meshes();
 globe_row=tr3_globe_worlds(ending_regions,globe_unavailable);if(globe_row<0){home_phase=HOME_FAILED;return;}
 memset(globe_rotation,0,sizeof globe_rotation);globe_phase=globe_aligned=globe_departing=globe_half=0;home_phase=HOME_GLOBE;c_block_all();loading_clock_reset=1;
}
static void globe_tick(unsigned buttons){
 if(!globe_departing){
  if(buttons&TOMB_RING_SELECT){globe_departing=1;globe_aligned=0;c_block_all();}
  else if(globe_aligned && (buttons&(TOMB_RING_LEFT|TOMB_RING_RIGHT))){int step=(buttons&TOMB_RING_LEFT)?5:1;do{globe_row=(globe_row+step)%6;}while(globe_unavailable[globe_row]);globe_aligned=0;}
 }
 if(!(globe_half^=1))return;globe_phase=(globe_phase+16)&255;
 globe_aligned=tr3_globe_turn(globe_departing?6:globe_row,globe_rotation);
 if(globe_departing && globe_aligned){
  start_level=globe_levels[globe_row];carry_pending=1;char path[MAX_PATH];glDeleteTextures(1,&loading_picture);loading_picture=0;
  if(asset_path(path,campaign_levels[start_level].picture))loading_picture=load_picture_texture(path);
  loading_clock=loading_presented=0;loading_clock_reset=1;home_phase=loading_picture?HOME_LOAD_FADE_IN:HOME_FAILED;c_block_all();
  if(start_level==16 && home_phase!=HOME_FAILED && startup_open_movie(START_ANTARCTICA))home_phase=HOME_LEVEL_MOVIE;
 }
}
static void globe_mesh_light(unsigned mesh){
 const uint8_t *m=tr3_model(level,184);int part=m?(int)mesh-tr3_u16(m+6):0;
 memset(&visual_light,0,sizeof visual_light);const int directions[]={4096,-4096,3072,-4096,-4096,3072,0,2048,3072};memcpy(visual_light.direction,directions,sizeof directions);
 int r=256,g=1024,b=256;
 if(!part){r=0;g=256;b=3840;}else if(part<=6){static const unsigned flag[]={0,128,32,1024,256,64,512};int strength=tr3_visual_trig[(globe_phase&255)*32];r=(ending_regions&flag[part])?strength:0;g=(ending_regions&flag[part])?0:strength;b=0;}
 for(int i=0;i<3;i++){visual_light.colour[i][0]=r;visual_light.colour[i][1]=g;visual_light.colour[i][2]=b;visual_light.ambient[i]=32;}
}
static void globe_draw(int w,int h){
 glViewport(0,0,w,h);glDisable(GL_SCISSOR_TEST);glDepthMask(GL_TRUE);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 int cw=w*3>h*4?h*4/3:w,ch=cw*3/4;if(!ch)return;glViewport((w-cw)/2,(h-ch)/2,cw,ch);
 glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);glEnable(GL_TEXTURE_2D);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 if(loading_picture){glBindTexture(GL_TEXTURE_2D,loading_picture);glColor3ub(125,125,125);glBegin(GL_QUADS);glTexCoord2i(0,1);glVertex2i(0,0);glTexCoord2i(1,1);glVertex2i(640,0);glTexCoord2i(1,0);glVertex2i(640,480);glTexCoord2i(0,0);glVertex2i(0,480);glEnd();}
 glEnable(GL_DEPTH_TEST);glMatrixMode(GL_PROJECTION);glLoadIdentity();double top=16*tan(80*PI/360)*.75;glFrustum(-top*4/3,top*4/3,-top,top,16,4096);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();glRotated((atan2(160.,598.)-1024*2*PI/65536)*180/PI,1,0,0);glScaled(-1,-1,1);glTranslated(0,80,-342);
 double saved[16];memcpy(saved,visual_view,sizeof saved);glGetDoublev(GL_MODELVIEW_MATRIX,visual_view);
 glRotated(globe_rotation[1]*360./65536,0,1,0);glRotated(globe_rotation[0]*360./65536,1,0,0);glRotated(globe_rotation[2]*360./65536,0,0,1);
 unsigned mask=0xfff;if(globe_unavailable[3]==255)mask&=~8u;if(globe_unavailable[5]==255)mask&=~64u;
 visual_mesh=1;visual_water=0;draw_pose(184,184,-1,-1,globe_departing?0xf81:mask);visual_mesh=0;memcpy(visual_view,saved,sizeof saved);
 glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);glEnable(GL_TEXTURE_2D);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 if(globe_aligned && !globe_departing){home_menu_text(globe_names[globe_row],464,0);c_text_at(200,464,"\x11",0);c_text_at(440,464,"\x12",0);}
 glViewport(0,0,w,h);
}
