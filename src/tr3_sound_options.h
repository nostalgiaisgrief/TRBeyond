/* Sound requester 488f30 in the owned PC executable. Inputs use the original
   input bits; repeat timing is handled by the inventory caller. */
typedef struct {int music,effects,row;} Tr3SoundOptions;
static int tr3_sound_options_step(Tr3SoundOptions *s,unsigned edge,unsigned held){
    if(s->music>10)s->music=10;
    if(s->effects>10)s->effects=10;
    if((edge&1) && s->row>0)s->row--;
    if((edge&2) && s->row<1)s->row++;
    int *value=s->row?&s->effects:&s->music,previous=*value;
    if((held&4) && *value>0)--*value;
    else if((held&8) && *value<10)++*value;
    return previous!=*value;
}
static int tr3_music_volume(int v){return v?25*v+5:0;}
static int tr3_effects_volume(int v){return v?6*v+4:0;}

/* Border primitive coordinates submitted by 46b120. */
static void tr3_menu_border(int x,int y,int w,int h,int out[60]){
    int left=x-2,top=y-2,right=left+w+4,bottom=top+h+4;
    {int line[5]={left-1,top-1,right+2,top-1,0x1040};memcpy(out+0,line,sizeof line);}
    {int line[5]={left,top,right,top,0x4080c0};memcpy(out+5,line,sizeof line);}
    {int line[5]={left+1,top+1,right,top+1,0x1040};memcpy(out+10,line,sizeof line);}
    {int line[5]={left-1,top,left-1,bottom+2,0x1040};memcpy(out+15,line,sizeof line);}
    {int line[5]={left,top,left,bottom,0x4080c0};memcpy(out+20,line,sizeof line);}
    {int line[5]={left+1,top,left+1,bottom-1,0x1040};memcpy(out+25,line,sizeof line);}
    {int line[5]={right-1,top,right-1,bottom,0x1040};memcpy(out+30,line,sizeof line);}
    {int line[5]={right,top,right,bottom+1,0x4080c0};memcpy(out+35,line,sizeof line);}
    {int line[5]={right+1,top,right+1,bottom+2,0x1040};memcpy(out+40,line,sizeof line);}
    {int line[5]={left-1,bottom-1,right+1,bottom-1,0x1040};memcpy(out+45,line,sizeof line);}
    {int line[5]={left,bottom,right+1,bottom,0x4080c0};memcpy(out+50,line,sizeof line);}
    {int line[5]={left,bottom+1,right+2,bottom+1,0x1040};memcpy(out+55,line,sizeof line);}
}
