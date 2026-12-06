/* Shared Beyond setup labels; level names/files/pictures come from owned TR3 script. */
#include "new_game_options.h"
#include "tr3_inventory_labels.h"
typedef struct {char name[80],file[80],picture[80],ending_file[80];int music,ending_music,ending_angle,remove_weapons,remove_ammo;} Tr3CampaignLevel;
static Tr3CampaignLevel campaign_levels[32];
static int campaign_count,start_level,ng_page,ng_age,ng_row[6],title_quit;
static int ng_passport_pose=19;
enum {NG_CLOSED,NG_PASSPORT,NG_CAMPAIGN,NG_MODE,NG_GAMEPLAY,NG_LEVEL};
static int campaign_catalog(void){
 char path[MAX_PATH];if(!asset_path(path,"data/tombpc.dat"))return 0;
 FILE *f=fopen(path,"rb");if(!f)return 0;
 unsigned char header[390];int ok=fread(header,1,sizeof header,f)==sizeof header && tr3_u32(header)==3;
 campaign_count=ok?tr3_u16(header+326):0;
 if(campaign_count<2 || campaign_count>32){fclose(f);return 0;}
 const int counts[]={326,328,330,332,326,334};
 memset(campaign_levels,0,sizeof campaign_levels);
 char cuts[256][80]={{0}};unsigned cut_count=0;
 for(int group=0;ok && group<6;group++){
  unsigned count=tr3_u16(header+counts[group]);unsigned char offsets[512],length[2];
  if(count>256 || fread(offsets,2,count,f)!=count || fread(length,1,2,f)!=2){ok=0;break;}
  unsigned bytes=tr3_u16(length);unsigned char *data=malloc(bytes?bytes:1);
  if(!data || fread(data,1,bytes,f)!=bytes){free(data);ok=0;break;}
  for(unsigned j=0;j<bytes;j++)data[j]^=166;
  if(group==0 || group==1 || group==4 || group==5){
   if(group!=5 && count!=(unsigned)campaign_count)ok=0;
   if(group==5)cut_count=count;
   for(unsigned i=0;ok && i<count;i++){
    unsigned offset=tr3_u16(offsets+2*i);if(offset>=bytes){ok=0;break;}
    const unsigned char *end=memchr(data+offset,0,bytes-offset);
    if(!end || end-(data+offset)>=80){ok=0;break;}
    char *out=group==5?cuts[i]:group==0?campaign_levels[i].name:group==1?campaign_levels[i].picture:campaign_levels[i].file;
    strcpy(out,(char *)data+offset);
   }
  }
  free(data);
 }
 /* Each authored sequence begins with MUSIC (10), before loading the level. */
 if(ok){
  unsigned char offsets[66],length[2];unsigned count=(unsigned)campaign_count+1;
  if(fread(offsets,2,count,f)!=count || fread(length,1,2,f)!=2)ok=0;
  else{unsigned bytes=tr3_u16(length);unsigned char *data=malloc(bytes?bytes:1);
   if(!data || fread(data,1,bytes,f)!=bytes)ok=0;
   for(int i=0;ok && i<campaign_count;i++){
    unsigned at=tr3_u16(offsets+2*(i+1)),end=i+1<campaign_count?tr3_u16(offsets+2*(i+2)):bytes;
    if(at+4>bytes || end>bytes || end<at){ok=0;break;}
    if(tr3_u16(data+at)==10)campaign_levels[i].music=tr3_u16(data+at+2);
    /* Gameflow opcodes 14/22 are one-shot inventory removal flags consumed
       by InitialiseLaraInventory 44dc16..44dc72 before item conversion. */
    for(unsigned pos=at;pos+2<=end;){unsigned op=tr3_u16(data+pos);pos+=2;if(op==4)break;if(op==14)campaign_levels[i].remove_weapons=1;else if(op==22)campaign_levels[i].remove_ammo=1;else if(op==10 || op==12 || op==16 || op==17)pos+=2;else break;}
    /* Authored ending suffix: MUSIC, angle, CUT, statistics, END. CUT's
       operand indexes the filename table; it is not a filename number. */
    if(end-at>=16){const uint8_t *tail=data+end-16;unsigned cut=tr3_u16(tail+10);
     if(tr3_u16(tail)==10 && tr3_u16(tail+4)==16 && tr3_u16(tail+8)==5 && tr3_u16(tail+12)==6 && tr3_u16(tail+14)==9 && cut<cut_count){
      strcpy(campaign_levels[i].ending_file,cuts[cut]);campaign_levels[i].ending_music=tr3_u16(tail+2);campaign_levels[i].ending_angle=tr3_u16(tail+6);
     }
    }
   }
   free(data);
  }
 }
 if(ok)ok=inventory_labels_read(f,(unsigned)campaign_count,tr3_u16(header+336));
 fclose(f);return ok;
}
int tr3_title_quit_requested(void){return title_quit;}
static void ng_open(void){ng_page=NG_PASSPORT;ng_age=0;ng_passport_pose=19;memset(ng_row,0,sizeof ng_row);ng_row[NG_PASSPORT]=1;ng_row[NG_LEVEL]=1;c_block_all();}
static void ng_tick(unsigned buttons){
 if(ng_age<16){ng_age++;return;}
 int *row=ng_row+ng_page;
 if(buttons&TOMB_RING_BACK){ng_page--;if(ng_page==NG_CLOSED){ng_age=0;menu_return(0,HOME_TITLE);}c_block_all();play_home_effect_flags(112,-1,0,0,0,2);return;}
 if(ng_page==NG_PASSPORT){
  int goal=14+5*ng_row[NG_PASSPORT];ng_passport_pose+=ng_passport_pose<goal?1:ng_passport_pose>goal?-1:0;
  if((buttons&TOMB_RING_LEFT) && *row>0)--*row;
  if((buttons&TOMB_RING_RIGHT) && *row<2)++*row;
  if(buttons&TOMB_RING_SELECT){if(*row==1){ng_page=NG_CAMPAIGN;c_block_all();}else if(*row==0 && save_available)save_open(0);else if(*row==2)title_quit=1;}
  return;
 }
 if(ng_page==NG_LEVEL){
  if((buttons&16) && *row>0)--*row;
  if((buttons&32) && *row+1<campaign_count)++*row;
 }
 /* The other pages retain focus on their only available option. */
 if(!(buttons&TOMB_RING_SELECT))return;
 play_home_effect_flags(111,-1,0,0,0,2);
 if(ng_page==NG_LEVEL){
  start_level=*row;ng_page=NG_CLOSED;selection_ticks=16;
  title_confirmed=1;title_action=TITLE_RETURNING;title_clock=0;c_block_all();
 }else{ng_page++;c_block_all();}
}
static void ng_draw(void){
 if(ng_age<16)return;
 glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);
 if(ng_page==NG_PASSPORT){
  static const char *const names[]={"Load Game","New Game","Exit Game"};
  home_menu_text(names[ng_row[NG_PASSPORT]],432,ng_row[NG_PASSPORT]==0 && !save_available?2:0);return;
 }
 static const char *const campaigns[]={"Tomb Raider III","The Lost Artifact","Combined","Custom"};
 const char *heading=ng_page==NG_CAMPAIGN?"Select Campaign":ng_page==NG_MODE?"Select Mode":ng_page==NG_GAMEPLAY?"Select Gameplay":"Choose Starting Level";
 int count=ng_page==NG_LEVEL?campaign_count:ng_page==NG_GAMEPLAY?3:4;
 int visible=count>10?10:count,role=ng_page==NG_CAMPAIGN;
 int first=ng_row[ng_page]>=visible?ng_row[ng_page]-visible+1:0;
 int height=40+18*(visible+role),top=(480-height)/2;
 home_menu_panel(380,height,top+15);home_menu_panel(376,20,top+17);home_menu_text(heading,top+18,0);
 if(role)home_menu_text("Singleplayer",top+38,0);
 for(int j=0;j<visible;j++){
  int row=first+j,y=top+38+18*(j+role),enabled=ng_page==NG_LEVEL || row==0;
  const char *name=ng_page==NG_CAMPAIGN?campaigns[row]:ng_page==NG_MODE?new_game_modes[row]:ng_page==NG_GAMEPLAY?new_game_gameplay[row]:campaign_levels[row].name;
  if(row==ng_row[ng_page] && enabled)home_menu_panel(360,16,y);
  home_menu_text(name,y,enabled?0:2);
 }
 if(first>0)home_menu_text("[",top-5,0);
 if(first+visible<count)home_menu_text("]",top+height+16,0);
}
