/* Original PC bar submissions: 475a00, 475c70 and 475f60. */
typedef struct {int x1,y1,x2,y2,depth,colour;} Tr3HudLine;
static int tr3_hud_bar(int kind,int percent,int width,int bar_width,int poisoned,Tr3HudLine out[16]){
    int x=(kind==1 || kind==3)?8:width-bar_width-10,y=(kind==0 || kind==3)?18:6,n=0;
    for(int row=1;row<=7;row++)out[n++]=(Tr3HudLine){x-2,y+row,x+bar_width+1,y+row,50,0};
    out[n++]=(Tr3HudLine){x-2,y+8,x+bar_width+3,y+8,40,0x7f7f7f};
    out[n++]=(Tr3HudLine){x+bar_width+2,y,x+bar_width+2,y+8,40,0x7f7f7f};
    out[n++]=(Tr3HudLine){x-2,y,x+bar_width+2,y,30,0xffffff};
    out[n++]=(Tr3HudLine){x-2,y+8,x-2,y,30,0xffffff};
    int filled=percent*bar_width/100;
    if(kind==2?percent>0:filled>0){
        const int row[5]={3,2,4,5,6},shade[5]={255,79,127,127,79};
        for(int i=0;i<5;i++){int c=kind==0?shade[i]<<8:kind==1?(shade[i]<<16)|(poisoned?shade[i]<<8:0):kind==3?shade[i]*257:shade[i];out[n++]=(Tr3HudLine){x,y+row[i],x+filled,y+row[i],20,c};}
    }
    return n;
}
