#ifndef TR2_WATER_STYLE_H
#define TR2_WATER_STYLE_H
#include <stdint.h>
#include <string.h>
enum {TR2_WATER_PC,TR2_WATER_PS1,TR2_WATER_HYBRID,TR2_WATER_STYLE_COUNT};
/* RGB modulation bytes from the original PSX files, following their CLUTs.
   128 is neutral. Keep these available without a PS1 installation.
   SLUS_004.37: 6b048 reads the colour; 6b124 builds the alternate CLUTs.
   6d1f4/6d210 select water state, 617b0/62f1c select room/mesh CLUTs.
   Sprite path 66180 and sky path 6759c do not select the water CLUTs. */
static void tr2_water_campaign_tint(const char *filename,uint8_t rgb[3]){
    const char *name=filename;
    for(const char *p=filename;*p;p++)if(*p=='/' || *p=='\\')name=p+1;
    rgb[0]=64;rgb[1]=128;rgb[2]=128;
    if(!_stricmp(name,"BOAT.TR2") || !_stricmp(name,"VENICE.TR2") || !_stricmp(name,"OPERA.TR2")){rgb[0]=102;rgb[2]=64;}
    else if(!_stricmp(name,"WALL.TR2") || !_stricmp(name,"SKIDOO.TR2") || !_stricmp(name,"CUT1.TR2")){rgb[0]=89;rgb[1]=115;rgb[2]=115;}
    else if(!_stricmp(name,"EMPRTOMB.TR2")){rgb[0]=102;rgb[2]=76;}
    else if(!_stricmp(name,"FLOATING.TR2") || !_stricmp(name,"XIAN.TR2")){rgb[0]=102;rgb[2]=102;}
}
static unsigned char tr2_water_channel(unsigned channel,unsigned tint){
    unsigned value=(channel*tint)>>7;
    return (unsigned char)((value>31?31:value)*255/31);
}
#endif
