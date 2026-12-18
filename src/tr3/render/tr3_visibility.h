/* TR3 PC portal projection (425590). Unlike the DOS helper, projected
   vertices receive a one-pixel margin before propagation to the next room.
   Coordinates here use OpenGL's bottom-left viewport origin. */
#include "../../shared/render/screen_rect.h"
static TombScreenRect tr3_portal_rect(const double p[4][3],int w,int h,double focal,TombScreenRect parent){
    int left=parent.right,right=parent.left,bottom=parent.top,top=parent.bottom,behind=0;
    for(int i=0;i<4;i++){
        if(p[i][2]>=0){behind++;continue;}
        /* Original divides fixed-point depth by perspective first. */
        int divisor=(int)(-p[i][2]*16384/focal);
        int x=divisor?w/2+(int)(p[i][0]*16384/divisor):(p[i][0]<0?0:w);
        int y=divisor?h/2+(int)(p[i][1]*16384/divisor):(p[i][1]<0?0:h);
        if(x-1<left)left=x-1;if(x+1>right)right=x+1;
        if(y-1<bottom)bottom=y-1;if(y+1>top)top=y+1;
    }
    if(behind==4)return (TombScreenRect){0,0,0,0};
    if(behind)for(int i=0;i<4;i++){
        const double *a=p[i],*b=p[(i+1)%4];
        if((a[2]>=0)==(b[2]>=0))continue;
        if(a[0]<0 && b[0]<0)left=0;
        else if(a[0]>0 && b[0]>0)right=w;
        else{left=0;right=w;}
        if(a[1]<0 && b[1]<0)bottom=0;
        else if(a[1]>0 && b[1]>0)top=h;
        else{bottom=0;top=h;}
    }
    if(left<parent.left)left=parent.left;if(right>parent.right)right=parent.right;
    if(bottom<parent.bottom)bottom=parent.bottom;if(top>parent.top)top=parent.top;
    return (TombScreenRect){left,bottom,right,top};
}
static int tr3_room_visibility(const Tr3Level *l,int room,const double eye[3],const double view[16],int w,int h,double focal,TombScreenRect *out){
    memset(out,0,l->room_count*sizeof *out);
    if((unsigned)room>=l->room_count || w<1 || h<1 || focal<=0)return 0;
    out[room]=(TombScreenRect){0,0,w,h};
    int changed=1;
    while(changed){
        changed=0;
        for(unsigned id=0;id<l->room_count;id++){
            if(out[id].left>=out[id].right || out[id].bottom>=out[id].top)continue;
            const Tr3Room *r=l->rooms+id;
            for(unsigned j=0;j<r->portals.count;j++){
                const uint8_t *p=r->portals.data+32*j;unsigned next=tr3_u16(p);
                if(next>=l->room_count)continue;
                double facing=(eye[0]-r->x-tr3_i16(p+8))*tr3_i16(p+2)+
                    (eye[1]-tr3_i16(p+10))*tr3_i16(p+4)+(eye[2]-r->z-tr3_i16(p+12))*tr3_i16(p+6);
                if(facing<=0)continue;
                double polygon[4][3];
                for(int k=0;k<4;k++){
                    double x=r->x+tr3_i16(p+8+6*k),y=tr3_i16(p+10+6*k),z=r->z+tr3_i16(p+12+6*k);
                    for(int a=0;a<3;a++)polygon[k][a]=view[a]*x+view[4+a]*y+view[8+a]*z+view[12+a];
                }
                TombScreenRect aperture=tr3_portal_rect((const double (*)[3])polygon,w,h,focal,out[id]);
                if(aperture.left>=aperture.right || aperture.bottom>=aperture.top)continue;
                TombScreenRect old=out[next];
                if(old.left<old.right && old.bottom<old.top){
                    if(old.left<aperture.left)aperture.left=old.left;if(old.right>aperture.right)aperture.right=old.right;
                    if(old.bottom<aperture.bottom)aperture.bottom=old.bottom;if(old.top>aperture.top)aperture.top=old.top;
                }
                if(memcmp(&old,&aperture,sizeof old)){out[next]=aperture;changed=1;}
            }
        }
    }
    return 1;
}
