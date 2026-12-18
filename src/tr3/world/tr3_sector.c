#include "tr3_sector.h"
#include "../player/tr3_death.h"
#include <stdlib.h>

int tr3_decode_sector(const Tr3Level *l,const uint8_t *s,int room,int x,int z,
                      int horizontal,int base_floor,int death_height,Tr3Sector *out){
    int floor=base_floor,ceiling=(int8_t)s[7]*256,next=-1;
    /* GetHeight 420ea1 substitutes a deep floor for the authored void. */
    floor=tr3_death_floor(floor,death_height);
    int tx=0,tz=0,climb=0,monkey=0,pit_split=0,sky_split=0,type=0;
    unsigned index=tr3_u16(s);
    while(index && index<l->floors.count){
        unsigned cmd=tr3_u16(l->floors.data+2*index++),kind=cmd&31;
        if(kind==6 || kind==19){if(kind==6)climb=(cmd>>8)&15;else monkey=1;if(cmd&32768)break;continue;}
        if(index>=l->floors.count)break;
        int arg=tr3_u16(l->floors.data+2*index);
        if(kind==1){if(horizontal){next=arg;break;}index++;}
        if(kind==2 || kind==3 || (kind>=7 && kind<=18)){
            index++;
            if(kind==2){
                tx=(int8_t)arg;tz=(int8_t)(arg>>8);
                type=floor==-32512?0:(abs(tx)>2 || abs(tz)>2?2:1);
                if(floor!=-32512){
                    floor+=tx<0?-(tx*(x&1023)>>2):(tx*(1023-(x&1023))>>2);
                    floor+=tz<0?-(tz*(z&1023)>>2):(tz*(1023-(z&1023))>>2);
                }
            }else if(kind==3){
                int cx=(int8_t)arg,cz=(int8_t)(arg>>8);
                if(ceiling!=-32512){
                    ceiling+=cz<0?(cz*(z&1023)>>2):-(cz*(1023-(z&1023))>>2);
                    ceiling+=cx<0?(cx*(1023-(x&1023))>>2):-(cx*(x&1023)>>2);
                }
            }else{
                /* Original 420f25 / 421f37: two planes, signed five-bit
                   height offsets and four corner nibbles. */
                int is_floor=kind==7 || kind==8 || (kind>=11 && kind<=14);
                int diagonal=kind==7 || kind==9 || kind==11 || kind==12 || kind==15 || kind==16;
                int first=diagonal?(x&1023)<=1024-(z&1023):(x&1023)<=(z&1023);
                int offset=(cmd>>(first?10:5))&31;if(offset&16)offset-=32;
                int a=arg&15,b=(arg>>4)&15,c=(arg>>8)&15,d=(arg>>12)&15,cx,cz;
                if(is_floor){
                    if(diagonal){cz=first?c-b:d-a;cx=first?a-b:d-c;}
                    else{cz=first?c-b:d-a;cx=first?d-c:a-b;}
                    tx=cx;tz=cz;
                    type=floor==-32512?0:(abs(tx)>2 || abs(tz)>2?3:4);
                    if(floor!=-32512){
                        floor+=offset*256;
                        floor+=cx<0?-(cx*(x&1023)>>2):(cx*(1023-(x&1023))>>2);
                        floor+=cz<0?-(cz*(z&1023)>>2):(cz*(1023-(z&1023))>>2);
                    }
                    if(kind>=11)pit_split=(first==(kind==11 || kind==13))?-1:1;
                }else{
                    a=-a;b=-b;c=-c;d=-d;
                    if(diagonal){cz=first?c-b:d-a;cx=first?d-c:a-b;}
                    else{cz=first?c-b:d-a;cx=first?a-b:d-c;}
                    if(ceiling!=-32512){
                        ceiling+=offset*256;
                        ceiling+=cz<0?(cz*(z&1023)>>2):-(cz*(1023-(z&1023))>>2);
                        ceiling+=cx<0?(cx*(1023-(x&1023))>>2):-(cx*(x&1023)>>2);
                    }
                    if(kind>=15)sky_split=(first==(kind==15 || kind==17))?-1:1;
                }
            }
        }else if(kind==4){
            index++;
            if(((cmd>>8)&63)==2 || ((cmd>>8)&63)==3 || ((cmd>>8)&63)==4)index++;
            while(index<l->floors.count){
                unsigned action=tr3_u16(l->floors.data+2*index++);
                if(((action>>10)&31)==1 && index<l->floors.count)action=tr3_u16(l->floors.data+2*index++);
                if(action&32768)break;
            }
        }
        if(cmd&32768)break;
    }
    if(next<0)*out=(Tr3Sector){room,floor,ceiling,s[4],s[6],tx,tz,climb,monkey,base_floor,(int8_t)s[7]*256,pit_split,sky_split,type};
    return next;
}
