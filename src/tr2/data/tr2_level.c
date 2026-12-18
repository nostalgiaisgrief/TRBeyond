#include "tr2_level.h"
#include "../render/tr2_transparency.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {int mesh,room,vertices,face,texture,coloured;} Tr2TransparencyRule;
typedef struct {const char *name;unsigned textures,start,count,rule_start,rule_count;} Tr2TransparencyProfile;
#include "../render/tables/tr2_transparency_data.h"
typedef struct {unsigned short mesh,vertices,pc_face,ps1_face;} Tr2ReflectionFace;
typedef struct {const char *name;unsigned pc_textures,ps1_textures,meshes,start,count;} Tr2ReflectionProfile;
#include "../render/tables/tr2_reflection_data.h"
int tr2_reflective_face(const Tr2Level *l,unsigned mesh,int vertices,int face){
    if(l->reflection_profile<0)return 0;
    const Tr2ReflectionProfile *p=tr2_reflection_profiles+l->reflection_profile;
    for(unsigned i=0;i<p->count;i++){
        const Tr2ReflectionFace *f=tr2_reflection_faces+p->start+i;
        if(f->mesh==mesh && (face<0 || (f->vertices==vertices && (l->water_tint_authored?f->ps1_face:f->pc_face)==face)))return 1;
    }
    return 0;
}
static void transparency_profile(Tr2Level *l,const char *path){
    l->transparency_profile=l->reflection_profile=-1;
    const char *name=path;for(const char *p=path;*p;p++)if(*p=='/' || *p=='\\')name=p+1;
    for(unsigned i=0;i<sizeof tr2_reflection_profiles/sizeof *tr2_reflection_profiles;i++){
        const Tr2ReflectionProfile *p=tr2_reflection_profiles+i;
        if(!_stricmp(name,p->name) && l->mesh_offsets.count==p->meshes && l->textures.count==(l->water_tint_authored?p->ps1_textures:p->pc_textures)){l->reflection_profile=(int)i;break;}
    }
    for(unsigned i=0;i<sizeof tr2_transparency_profiles/sizeof *tr2_transparency_profiles;i++)
        if(!_stricmp(name,tr2_transparency_profiles[i].name) && l->textures.count==tr2_transparency_profiles[i].textures){l->transparency_profile=(int)i;break;}
}
int tr2_transparent_face(const Tr2Level *l,unsigned texture,int mesh,int room,int vertices,int face,int coloured){
    if(l->water_tint_authored)return !coloured && texture<l->textures.count && tr2_u16(l->textures.data+texture*20)==2;
    if(l->transparency_profile<0)return 0;
    const Tr2TransparencyProfile *p=tr2_transparency_profiles+l->transparency_profile;
    if(!coloured)for(unsigned i=0;i<p->count;i++)if(tr2_transparency_ids[p->start+i]==texture)return 1;
    for(unsigned i=0;i<p->rule_count;i++){
        const Tr2TransparencyRule *r=tr2_transparency_rules+p->rule_start+i;
        if(r->texture==(int)texture && r->coloured==coloured &&
           ((mesh>=0 && r->mesh==mesh) || (room>=0 && r->room==room && r->vertices==vertices && r->face==face)))return 1;
    }
    return 0;
}
int tr2_transparent_sprite(const Tr2Level *l,unsigned sprite){
    /* SLUS_004.37 55eb4..55fd8; generic sprite draw 25594/2573c. */
    for(unsigned i=0;i<l->sequences.count;i++){
        const uint8_t *s=l->sequences.data+i*8;int id=tr2_i32(s),count=-tr2_i16(s+4),base=tr2_u16(s+6);
        if((id==234 || id==250 || id==252) && (int)sprite>=base && (int)sprite<base+count)return 1;
    }
    return 0;
}

uint16_t tr2_u16(const uint8_t *p){return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
int16_t tr2_i16(const uint8_t *p){uint16_t n=tr2_u16(p);return (int16_t)(n<32768?n:(int)n-65536);}
uint32_t tr2_u32(const uint8_t *p){return tr2_u16(p)|(uint32_t)tr2_u16(p+2)<<16;}
int32_t tr2_i32(const uint8_t *p){uint32_t n=tr2_u32(p);return (int32_t)(n<=INT32_MAX?n:(int64_t)n-4294967296LL);}
typedef struct {const uint8_t *bytes;size_t size,pos;int bad;} Reader;
static const uint8_t zero[32]={0};
static const uint8_t *take(Reader *r,size_t count,size_t width){
    if(r->bad || !width || count>(r->size-r->pos)/width){r->bad=1;return zero;}
    const uint8_t *p=r->bytes+r->pos;r->pos+=count*width;return p;
}
static uint32_t count(Reader *r,int width){const uint8_t *p=take(r,1,(size_t)width);return width==2?tr2_u16(p):tr2_u32(p);}
static Tr2Span span(Reader *r,int prefix,int width){uint32_t n=count(r,prefix);const uint8_t *p=take(r,n,(size_t)width);return (Tr2Span){p,r->bad?0:n};}
void tr2_free(Tr2Level *l){if(l){free(l->texture_cutout_bounds);free(l->rooms);free(l->bytes);free(l);}}
const uint8_t *tr2_model(const Tr2Level *l,uint32_t id){for(uint32_t i=0;i<l->models.count;i++){const uint8_t *p=l->models.data+i*18;if(tr2_u32(p)==id)return p;}return NULL;}

/* A model's stored pose is independent of its optional animation entry. */
const uint8_t *tr2_model_static_frame(const Tr2Level *l,uint32_t id){
    const uint8_t *m=tr2_model(l,id);if(!m)return NULL;
    unsigned meshes=tr2_u16(m+4),start=tr2_u16(m+6),tree=tr2_u32(m+8);
    size_t offset=tr2_u32(m+12),size=(size_t)l->frames.count*2;
    if(!meshes || meshes>64 || start+meshes>l->mesh_offsets.count ||
       offset>size || size-offset<18)return NULL;
    if(meshes>1 && (tree>l->trees.count || (meshes-1)*4>l->trees.count-tree))return NULL;
    const uint8_t *frame=l->frames.data+offset;
    for(int i=0;i<6;i+=2)if(tr2_i16(frame+i*2)>tr2_i16(frame+(i+1)*2))return NULL;
    size_t cursor=offset+18;
    for(unsigned i=0;i<meshes;i++){
        if(size-cursor<2)return NULL;
        unsigned bytes=(tr2_u16(l->frames.data+cursor)>>14)?2:4;
        if(size-cursor<bytes)return NULL;
        cursor+=bytes;
    }
    return frame;
}

Tr2Level *tr2_load(const char *path,char *error,size_t cap){
    Tr2Level *l=NULL;FILE *f=fopen(path,"rb");const char *why="Cannot read level";
    if(!f)goto fail;
    if(fseek(f,0,SEEK_END))goto fail;
    long size=ftell(f);if(size<1800 || size>256*1024*1024 || fseek(f,0,SEEK_SET))goto fail;
    l=calloc(1,sizeof *l);if(!l)goto fail;l->lara=-1;l->size=(size_t)size;l->bytes=malloc(l->size);
    if(!l->bytes || fread(l->bytes,1,l->size,f)!=l->size)goto fail;
    fclose(f);f=NULL;Reader r={l->bytes,l->size,0,0};
    why="Invalid or truncated TR2 version 45 level";
    if(count(&r,4)!=45)goto fail;
    l->palette=take(&r,256,3);l->palette16=take(&r,256,4);l->tile_count=count(&r,4);
    if(!l->tile_count || l->tile_count>256)goto fail;
    take(&r,l->tile_count,65536);l->tiles16=take(&r,l->tile_count,131072);take(&r,1,4);
    l->room_count=count(&r,2);if(r.bad || !l->room_count || l->room_count>1024)goto fail;
    l->rooms=calloc(l->room_count,sizeof *l->rooms);if(!l->rooms)goto fail;
    for(uint32_t i=0;i<l->room_count;i++){
        Tr2Room *room=l->rooms+i;const uint8_t *p=take(&r,1,16);
        room->x=tr2_i32(p);room->z=tr2_i32(p+4);room->bottom=tr2_i32(p+8);room->top=tr2_i32(p+12);
        uint32_t words=count(&r,4);const uint8_t *geometry=take(&r,words,2);if(r.bad)goto fail;
        Reader g={geometry,(size_t)words*2,0,0};
        room->vertices=span(&g,2,12);room->quads=span(&g,2,10);room->triangles=span(&g,2,8);room->sprites=span(&g,2,4);
        if(g.bad || g.pos!=g.size)goto fail;
        room->portals=span(&r,2,32);room->nz=(uint16_t)count(&r,2);room->nx=(uint16_t)count(&r,2);
        room->sectors.count=(uint32_t)room->nz*room->nx;room->sectors.data=take(&r,room->sectors.count,8);
        p=take(&r,1,6);room->ambient=tr2_i16(p);room->ambient2=tr2_i16(p+2);room->light_mode=tr2_i16(p+4);
        room->lights=span(&r,2,24);room->statics=span(&r,2,20);
        p=take(&r,1,4);room->alternate=tr2_i16(p);room->flags=tr2_u16(p+2);
        if(r.bad)goto fail;
    }
    l->floors=span(&r,4,2);l->mesh_data=span(&r,4,2);l->mesh_offsets=span(&r,4,4);
    l->animations=span(&r,4,32);l->changes=span(&r,4,6);l->ranges=span(&r,4,8);l->commands=span(&r,4,2);
    l->trees=span(&r,4,4);l->frames=span(&r,4,2);l->models=span(&r,4,18);l->statics=span(&r,4,32);
    l->textures=span(&r,4,20);l->sprites=span(&r,4,16);l->sequences=span(&r,4,8);
    l->cameras=span(&r,4,16);l->sounds=span(&r,4,16);l->boxes=span(&r,4,8);l->overlaps=span(&r,4,2);
    l->zones.count=l->boxes.count*10;l->zones.data=take(&r,l->zones.count,2);
    l->animated_textures=span(&r,4,2);l->items=span(&r,4,24);
    take(&r,8192,1);l->cinematic=span(&r,2,16);span(&r,2,1);
    l->sound_map=take(&r,370,2);l->sound_details=span(&r,4,8);l->sample_indices=span(&r,4,4);
    l->water_tint[0]=64;l->water_tint[1]=l->water_tint[2]=128;
    /* Optional normalized PS1 cache metadata; never reinterpret PC bytes. */
    if(!r.bad && r.size-r.pos==12 && !memcmp(r.bytes+r.pos,"TR2WATR1",8)){
        const uint8_t *p=take(&r,12,1);
        if(p[11])goto fail;
        memcpy(l->water_tint,p+8,3);l->water_tint_authored=1;
    }
    if(!r.bad && r.size-r.pos==8 && !memcmp(r.bytes+r.pos,"TR2GOLD1",8)){
        take(&r,8,1);l->golden_mask=1;
    }
    if(r.bad || r.pos!=r.size)goto fail;
    l->parsed=r.pos;
    for(uint32_t i=0;i<l->items.count;i++)if(tr2_u16(l->items.data+i*24)==0){l->lara=(int)i;break;}
    transparency_profile(l,path);
    if(!tr2_validate(l,error,cap)){tr2_free(l);return NULL;}
    if(l->water_tint_authored){
        l->texture_cutout_bounds=calloc(l->textures.count,1);
        if(!l->texture_cutout_bounds)goto fail;
        for(unsigned i=0;i<l->textures.count;i++){
            const uint8_t *t=l->textures.data+i*20;
            if(tr2_u16(t)!=1)continue;
            const uint8_t *page=l->tiles16+(tr2_u16(t+2)&0x7fff)*131072;
            for(int n=3;n<=4;n++){
                int x0=255,y0=255,x1=0,y1=0;
                for(int j=0;j<n;j++){
                    int x=t[5+j*4],y=t[7+j*4];
                    if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y;
                }
                /* Conservative bounds: unused transparent corners retain the
                   sorted path. Never convert a real cutout to opaque alpha. */
                int cutout=0;
                for(int y=y0;y<=y1 && !cutout;y++)for(int x=x0;x<=x1;x++)
                    if(!(tr2_u16(page+(y*256+x)*2)&0x8000)){cutout=1;break;}
                if(cutout)l->texture_cutout_bounds[i]|=(uint8_t)(n==3?1:2);
            }
        }
    }
    return l;
fail:
    if(f)fclose(f);tr2_free(l);if(error && cap)snprintf(error,cap,"%s: %s",why,path);return NULL;
}

static int faces_valid(Tr2Span faces,int n,uint32_t vertices,uint32_t textures){
    for(uint32_t i=0;i<faces.count;i++){const uint8_t *p=faces.data+i*(n+1)*2;
        for(int v=0;v<n;v++)if(tr2_u16(p+v*2)>=vertices)return 0;
        if((tr2_u16(p+n*2)&0x7fff)>=textures)return 0;
    }return 1;
}
int tr2_validate(const Tr2Level *l,char *error,size_t cap){
    const char *why="Invalid level reference";
    for(uint32_t i=0;i<l->textures.count;i++)if((tr2_u16(l->textures.data+i*20+2)&0x7fff)>=l->tile_count)goto fail;
    for(uint32_t i=0;i<l->room_count;i++){
        const Tr2Room *r=l->rooms+i;
        if(!faces_valid(r->quads,4,r->vertices.count,l->textures.count) || !faces_valid(r->triangles,3,r->vertices.count,l->textures.count))goto fail;
        if(r->alternate < -1 || r->alternate >= (int)l->room_count)goto fail;
        for(uint32_t j=0;j<r->portals.count;j++)if(tr2_u16(r->portals.data+j*32)>=l->room_count)goto fail;
        for(uint32_t j=0;j<r->sectors.count;j++){
            const uint8_t *p=r->sectors.data+j*8;
            if(tr2_u16(p)>=l->floors.count || (p[4]!=255 && p[4]>=l->room_count) || (p[6]!=255 && p[6]>=l->room_count))goto fail;
        }
    }
    for(uint32_t i=0;i<l->mesh_offsets.count;i++){
        uint32_t offset=tr2_u32(l->mesh_offsets.data+i*4);
        if(offset>=l->mesh_data.count*2)goto fail;
        Reader r={l->mesh_data.data,l->mesh_data.count*2,offset,0};
        take(&r,1,10);Tr2Span vertices=span(&r,2,6);
        int normals=tr2_i16(take(&r,1,2));take(&r,(size_t)(normals<0?-normals:normals),normals<0?2:6);
        Tr2Span q=span(&r,2,10),t=span(&r,2,8);span(&r,2,10);span(&r,2,8);
        if(r.bad || !faces_valid(q,4,vertices.count,l->textures.count) || !faces_valid(t,3,vertices.count,l->textures.count))goto fail;
    }
    for(uint32_t i=0;i<l->models.count;i++){
        const uint8_t *p=l->models.data+i*18;uint32_t n=tr2_u16(p+4),start=tr2_u16(p+6);
        if(start>l->mesh_offsets.count || n>l->mesh_offsets.count-start)goto fail;
        if(n>1 && (uint64_t)tr2_u32(p+8)+(n-1)*4>l->trees.count)goto fail;
    }
    for(uint32_t i=0;i<l->items.count;i++)if(tr2_u16(l->items.data+i*24+2)>=l->room_count)goto fail;
    return 1;
fail:if(error && cap)snprintf(error,cap,"%s",why);return 0;
}
