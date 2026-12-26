#include "tr2_room_priority.h"
#include <stdlib.h>

typedef struct {
    int v[4][3],min[3],max[3],count,axis;
    int64_t normal[3];
} Face;

static int64_t side(const int *a,const int *b,const int *p,int axis){
    int x=(axis+1)%3,y=(axis+2)%3;
    return (int64_t)(b[x]-a[x])*(p[y]-a[y])-(int64_t)(b[y]-a[y])*(p[x]-a[x]);
}

static int on_plane(const Face *a,const int *p){
    int64_t distance=0;
    for(int k=0;k<3;k++)distance+=a->normal[k]*(p[k]-a->v[0][k]);
    return distance==0;
}

static void read_face(Face *a,const Tr2Room *room,const uint8_t *indices,int n){
    for(int i=0;i<n;i++){
        unsigned index=tr2_u16(indices+i*2);
        if(index>=room->vertices.count)return;
        const uint8_t *v=room->vertices.data+index*12;
        for(int k=0;k<3;k++){
            int value=a->v[i][k]=tr2_i16(v+2*k);
            if(!i || value<a->min[k])a->min[k]=value;
            if(!i || value>a->max[k])a->max[k]=value;
        }
    }
    /* Drop the dominant normal component for an exact 2D overlap test. */
    for(int k=0;k<3;k++){
        a->normal[k]=side(a->v[0],a->v[1],a->v[2],k);
        if(llabs(a->normal[k])>llabs(a->normal[a->axis]))a->axis=k;
    }
    if(!a->normal[a->axis] || (n==4 && !on_plane(a,a->v[3])))return;
    for(int i=1;i<n;i++){
        int64_t turn=side(a->v[i],a->v[(i+1)%n],a->v[(i+2)%n],a->axis);
        if(!turn || (turn<0)!=(a->normal[a->axis]<0))return;
    }
    a->count=n;
}

/* A shared edge or corner has zero area and needs no priority. */
static int separated(const Face *a,const Face *b){
    for(int i=0;i<a->count;i++){
        int j=0;
        for(;j<b->count;j++){
            int64_t d=side(a->v[i],a->v[(i+1)%a->count],b->v[j],a->axis);
            if(d && (d<0)==(a->normal[a->axis]<0))break;
        }
        if(j==b->count)return 1;
    }
    return 0;
}

static int overlap(const Face *a,const Face *b){
    if(a->axis!=b->axis || (a->normal[a->axis]<0)!=(b->normal[b->axis]<0))return 0;
    for(int k=0;k<3;k++){
        if(a->max[k]<b->min[k] || b->max[k]<a->min[k])return 0;
        if(k!=a->axis && (a->max[k]==b->min[k] || b->max[k]==a->min[k]))return 0;
    }
    for(int i=0;i<b->count;i++)if(!on_plane(a,b->v[i]))return 0;
    return !separated(a,b) && !separated(b,a);
}

uint8_t *tr2_room_priorities(const Tr2Room *room){
    size_t quads=room->quads.count,count=quads+room->triangles.count;
    if(count<2)return NULL;
    Face *faces=calloc(count,sizeof *faces);
    uint8_t *priority=calloc(count,1);
    if(!faces || !priority){free(faces);free(priority);return NULL;}
    /* Tomb2.exe 401B9C/401BAF submits quads then triangles. 44D18B
       accepts equal depth, so the last overlapping opaque face wins. */
    for(size_t i=0;i<count;i++){
        if(i<quads)read_face(faces+i,room,room->quads.data+i*10,4);
        else read_face(faces+i,room,room->triangles.data+(i-quads)*8,3);
        if(!faces[i].count)continue;
        for(size_t j=0;j<i;j++){
            if(!faces[j].count || priority[j]<priority[i])continue;
            if(overlap(faces+i,faces+j) && priority[j]<UINT8_MAX)priority[i]=priority[j]+1;
        }
    }
    free(faces);
    return priority;
}
