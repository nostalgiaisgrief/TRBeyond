#ifndef TR3_NAVIGATION_H
#define TR3_NAVIGATION_H
#include "../data/tr3_level.h"
#include <stdint.h>
#include "../math/tr3_angle.h"
typedef struct {int16_t exit;uint16_t search;int16_t next,zone_box;} Tr3NavNode;
typedef struct {int16_t head,tail;uint16_t search,block;int16_t step,drop,fly,zone_count,target,required;int32_t x,y,z;} Tr3Lot;
/* UpdateLOT/SearchLOT 414780..414a07. Node links use 2047, not TR1's -1. */
static int tr3_lot_update(const Tr3Level *l,Tr3Lot *lot,Tr3NavNode *nodes,int count,int flip){
    if(lot->required!=2047 && lot->required!=lot->target){
        int target=lot->target=lot->required;if((unsigned)target>=l->boxes.count)return 0;
        Tr3NavNode *n=nodes+target;
        if(n->next==2047 && lot->tail!=target){n->next=lot->head;if(lot->head==2047)lot->tail=(int16_t)target;lot->head=(int16_t)target;}
        lot->search++;n->search=lot->search;n->exit=2047;
    }
    const uint8_t *zones=l->zones.data+2*l->boxes.count*(lot->fly?4:flip*5+(lot->step>>8)-1);
    int zone=(unsigned)lot->head<l->boxes.count?tr3_i16(zones+2*lot->head):0;
    for(int k=0;k<count;k++){
        if(lot->head==2047){lot->tail=2047;return 0;}
        if((unsigned)lot->head>=l->boxes.count)return 0;
        Tr3NavNode *head=nodes+lot->head;const uint8_t *box=l->boxes.data+8*lot->head;
        unsigned at=tr3_u16(box+6)&0x3fff;
        for(;;){
            if(at>=l->overlaps.count)return 0;
            unsigned word=tr3_u16(l->overlaps.data+2*at++),id=word&0x8000?word&2047:word;
            if(id>=l->boxes.count)return 0;
            const uint8_t *other=l->boxes.data+8*id;Tr3NavNode *n=nodes+id;
            int dy=tr3_i16(other+4)-tr3_i16(box+4);
            if((lot->fly || tr3_i16(zones+2*id)==zone) && dy<=lot->step && dy>=lot->drop && (head->search&32767)>=(n->search&32767)){
                int visit=0;
                if(head->search&32768){if((head->search^n->search)&32767){n->search=head->search;visit=1;}}
                else if(((head->search^n->search)&32767) || (n->search&32768)){
                    n->search=head->search;
                    if(tr3_u16(other+6)&lot->block)n->search|=32768;else n->exit=lot->head;
                    visit=1;
                }
                if(visit && n->next==2047 && lot->tail!=(int)id){nodes[lot->tail].next=(int16_t)id;lot->tail=(int16_t)id;}
            }
            if(word&32768)break;
        }
        lot->head=head->next;head->next=2047;
    }
    return 1;
}
/* CreatureTurn 416400. */
static int tr3_creature_turn(int x,int z,int *yaw,int speed,int tx,int tz,int maximum){
    if(!maximum)return 0;
    int dx=tx-x,dz=tz-z,angle=(int16_t)(tr3_angle(dz,dx)-*yaw),radius=(speed*16384)/maximum;
    if((angle>16384 || angle< -16384) && (int32_t)((uint32_t)dx*dx+(uint32_t)dz*dz)<(int32_t)((uint32_t)radius*radius))maximum>>=1;
    if(angle>maximum)angle=maximum;else if(angle< -maximum)angle=-maximum;
    *yaw=(int16_t)(*yaw+angle);return angle;
}
/* CalculateTarget 4151c0..415643: clip the route through successive boxes. */
static int tr3_nav_random(uint32_t *seed){*seed=*seed*0x41c64e6du+12345;return (*seed>>10)&32767;}
static int tr3_nav_limit(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
static int tr3_nav_target(const Tr3Level *l,Tr3Lot *lot,Tr3NavNode *nodes,int flip,int box,int x,int y,int z,uint32_t *seed,int out[3]){
    tr3_lot_update(l,lot,nodes,5,flip);out[0]=x;out[1]=y;out[2]=z;if(box==2047 || (unsigned)box>=l->boxes.count)return 0;
    const uint8_t *b=l->boxes.data+8*box;
    int minz=b[0]*1024,maxz=b[1]*1024-1,minx=b[2]*1024,maxx=b[3]*1024-1,mask=15;
    int loz=0,hiz=0,lox=0,hix=0;
    for(unsigned guard=0;guard<l->boxes.count;guard++){
        b=l->boxes.data+8*box;int height=tr3_i16(b+4)-(lot->fly?1024:0);if(out[1]>height)out[1]=height;
        loz=b[0]*1024;hiz=b[1]*1024-1;lox=b[2]*1024;hix=b[3]*1024-1;
        if(z>=loz && z<=hiz && x>=lox && x<=hix){minz=loz;maxz=hiz;minx=lox;maxx=hix;}
        else{
            if(z<loz){
                if((mask&1) && x>=lox && x<=hix){
                    if(out[2]<loz+512)out[2]=loz+512;if(mask&16)return 2;
                    if(minx<lox)minx=lox;if(maxx>hix)maxx=hix;mask=1;
                }else if(mask!=1){out[2]=maxz-512;if(mask!=15)return 2;mask=31;}
            }else if(z>hiz){
                if((mask&2) && x>=lox && x<=hix){
                    if(out[2]>hiz-512)out[2]=hiz-512;if(mask&16)return 2;
                    if(minx<lox)minx=lox;if(maxx>hix)maxx=hix;mask=2;
                }else if(mask!=2){out[2]=minz+512;if(mask!=15)return 2;mask=31;}
            }
            if(x<lox){
                if((mask&4) && z>=loz && z<=hiz){
                    if(out[0]<lox+512)out[0]=lox+512;if(mask&16)return 2;
                    if(minz<loz)minz=loz;if(maxz>hiz)maxz=hiz;mask=4;
                }else if(mask!=4){out[0]=maxx-512;if(mask!=15)return 2;mask=31;}
            }else if(x>hix){
                if((mask&8) && z>=loz && z<=hiz){
                    if(out[0]>hix-512)out[0]=hix-512;if(mask&16)return 2;
                    if(minz<loz)minz=loz;if(maxz>hiz)maxz=hiz;mask=8;
                }else if(mask!=8){out[0]=minx+512;if(mask!=15)return 2;mask=31;}
            }
        }
        if(box==lot->target){
            if(mask&3)out[2]=lot->z;else if(!(mask&16))out[2]=tr3_nav_limit(out[2],loz+512,hiz-512);
            if(mask&12)out[0]=lot->x;else if(!(mask&16))out[0]=tr3_nav_limit(out[0],lox+512,hix-512);
            out[1]=lot->y;return 1;
        }
        int next=nodes[box].exit;
        if(next==2047 || (unsigned)next>=l->boxes.count || (tr3_u16(l->boxes.data+8*next+6)&lot->block))break;
        box=next;
    }
    if(mask&3)out[2]=loz+512+((tr3_nav_random(seed)*(hiz-loz-1024))>>15);else if(!(mask&16))out[2]=tr3_nav_limit(out[2],loz+512,hiz-512);
    if(mask&12)out[0]=lox+512+((tr3_nav_random(seed)*(hix-lox-1024))>>15);else if(!(mask&16))out[0]=tr3_nav_limit(out[0],lox+512,hix-512);
    out[1]=tr3_i16(b+4)-(lot->fly?384:0);return 0;
}
#endif
