/* Default-scale text width 46af60 and glyph placement 46b340. The original
   width routine tests the remapped glyph, while drawing tests the character. */
typedef struct {int glyph,x,y;} Tr3MenuGlyph;
static int tr3_menu_text_width(const char *text){
    int width=0;
    for(const unsigned char *p=(const unsigned char *)text;*p;p++){
        int c=*p;
        if(c==17 || c==18){width+=14;continue;}
        if(c>129 || (c>10 && c<32) || c=='(' || c==')' || c=='$' || c=='~')continue;
        if(c==32){width+=6;continue;}
        if(c>=127){width+=16;continue;}
        int glyph=c<11?c+81:T_remapASCII[c-32];
        width+=glyph>=48 && glyph<=57?12:T_textSpacing[glyph];
    }
    return width&65534;
}
static int tr3_menu_text_layout(const char *text,int x,int y,Tr3MenuGlyph out[128]){
    int n=0;
    for(const unsigned char *p=(const unsigned char *)text;*p && n<128;p++){
        int c=*p;if(c>18 && c<32)continue;
        if(c==32){x+=6;continue;}
        if(c>=127){if(c<=129)x+=16;continue;}
        int glyph=c<11?c+81:c<=18?c+91:T_remapASCII[c-32];
        int inset=c>='0' && c<='9'?(12-T_textSpacing[glyph])/2:0;
        out[n++]=(Tr3MenuGlyph){glyph,x+inset,y};
        if(c=='(' || c==')' || c=='$' || c=='~')continue;
        x+=c>='0' && c<='9'?12:glyph==108 || glyph==109?14:T_textSpacing[glyph];
    }
    return n;
}
