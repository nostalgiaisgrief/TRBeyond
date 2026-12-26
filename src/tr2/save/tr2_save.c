#include "../modes/tr2_shooter.h"
#include "../world/tr2_world.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* Versioned native snapshots. Process addresses are never written. Geometry
   is included because doors and movable objects alter collision sectors. */
typedef struct {uint32_t magic,version,size,checksum,level,objects,rooms,boxes,index;} Header;
enum { SAVE_VERSION=10 };
typedef struct {Tr2World world;Tr2Actor actor;Tr2Water water;Tr2Inventory inventory;Tr2Hazards hazards;Tr2Combat combat,start_combat;Tr2Inventory start_inventory;} State;
static uint32_t hash(const void *data,size_t n){const unsigned char *p=data;uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
static uint32_t identity(const Tr2Level *l){return hash(l->items.data,l->items.count*24)^hash(l->frames.data,l->frames.count*2);}
static size_t length(const Tr2Level *l,const Tr2World *w){
    size_t n=sizeof(State)+w->count*(sizeof(Tr2Object)+sizeof(Tr2Creature))+sizeof(Tr2Fragment)*TR2_MAX_FRAGMENTS+l->boxes.count*8;
    for(uint32_t i=0;i<l->room_count;i++)n+=l->rooms[i].sectors.count*8;
    /* Reserve LOT storage for every item so load size does not depend on the
       currently active creatures. A saved presence flag controls allocation. */
    return n+w->count*(1+l->boxes.count*sizeof(Tr2LotNode));
}
static void transfer(unsigned char **p,void *data,size_t n,int load){if(load)memcpy(data,*p,n);else memcpy(*p,data,n);*p+=n;}
int tr2_slot_write(const char *path,int index,const Tr2Level *l,const Tr2World *w,const Tr2Actor *a,const Tr2Water *water,const Tr2CampaignTotals *totals){
    if(!l->ai || l->ai->count!=w->count)return 0;
    size_t n=length(l,w)+sizeof tr2_shooter+sizeof *totals+sizeof l->custom+(1+3*w->count)*sizeof(int);if(n>UINT32_MAX)return 0;unsigned char *data=calloc(1,n),*p=data;if(!data)return 0;
    State s={0};s.world=*w;s.actor=*a;s.water=*water;s.inventory=*w->inventory;s.hazards=*w->hazards;s.combat=*w->combat;s.start_combat=*w->start_combat;s.start_inventory=*w->start_inventory;
    s.combat.flare_throw_pending=s.start_combat.flare_throw_pending=0;
    s.world.lara=NULL;s.world.objects=NULL;s.world.level=NULL;s.world.fragments=NULL;s.world.creatures=NULL;s.world.inventory=NULL;s.world.hazards=NULL;s.world.combat=NULL;s.world.start_inventory=NULL;s.world.start_combat=NULL;
    transfer(&p,&s,sizeof s,0);
    for(uint32_t i=0;i<w->count;i++){Tr2Object o=w->objects[i];for(int j=0;j<4;j++)o.door[j].sector=NULL;transfer(&p,&o,sizeof o,0);}
    for(uint32_t i=0;i<w->count;i++){Tr2Creature c=w->creatures[i];c.lot.nodes=NULL;transfer(&p,&c,sizeof c,0);}
    for(uint32_t i=0;i<w->count;i++){*p++=w->creatures[i].lot.nodes!=NULL;size_t bytes=l->boxes.count*sizeof(Tr2LotNode);if(w->creatures[i].lot.nodes)memcpy(p,w->creatures[i].lot.nodes,bytes);p+=bytes;}
    transfer(&p,w->fragments,sizeof(Tr2Fragment)*TR2_MAX_FRAGMENTS,0);
    for(uint32_t i=0;i<l->room_count;i++)transfer(&p,(void *)l->rooms[i].sectors.data,l->rooms[i].sectors.count*8,0);
    transfer(&p,(void *)l->boxes.data,l->boxes.count*8,0);
    memcpy(p,totals,sizeof *totals);
    memcpy(p+sizeof *totals,&l->custom,sizeof l->custom);
    p+=sizeof *totals+sizeof l->custom;
    memcpy(p,&l->ai->head,sizeof(int));memcpy(p+sizeof(int),l->ai->data,3*w->count*sizeof(int));
    memcpy(data+n-sizeof tr2_shooter,&tr2_shooter,sizeof tr2_shooter);
    Header h={0x32534254,SAVE_VERSION,(uint32_t)n,hash(data,n),identity(l),w->count,l->room_count,l->boxes.count,(unsigned)index};
    char tmp[MAX_PATH];char directory[MAX_PATH];snprintf(directory,sizeof directory,"%s",path);
    char *slash=strrchr(directory,'/'),*backslash=strrchr(directory,'\\');
    if(backslash && (!slash || backslash>slash))slash=backslash;
    if(slash)*slash=0;else strcpy(directory,".");
    if(!GetTempFileNameA(directory,"tr2",0,tmp)){free(data);return 0;}
    FILE *f=fopen(tmp,"wb");int ok=0;if(f){ok=fwrite(&h,sizeof h,1,f)==1 && fwrite(data,n,1,f)==1;if(fclose(f))ok=0;}
    free(data);if(ok && MoveFileExA(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return 1;
    DeleteFileA(tmp);return 0;
}
int tr2_load_save(const char *path,Tr2Level *l,Tr2World *w,Tr2Actor *a,Tr2Water *water,Tr2CampaignTotals *totals){
    FILE *f=fopen(path,"rb");if(!f)return 0;Header h;size_t n=length(l,w);
    if(fread(&h,sizeof h,1,f)!=1 || h.magic!=0x32534254 || (h.version<1 || h.version>SAVE_VERSION) || h.size!=n+(h.version>=10?sizeof tr2_shooter:0)+(h.version>=2?sizeof *totals:0)+(h.version>=7?sizeof l->custom:h.version>=5?offsetof(Tr2Customisation,swim_override):0)+(h.version>=8?(1+3*w->count)*sizeof(int):0) || h.level!=identity(l) || h.objects!=w->count || h.rooms!=l->room_count || h.boxes!=l->boxes.count){fclose(f);return 0;}
    unsigned char *data=malloc(h.size),*p=data;if(!data){fclose(f);return 0;}
    int ok=fread(data,h.size,1,f)==1 && fgetc(f)==EOF && hash(data,h.size)==h.checksum;fclose(f);if(!ok){free(data);return 0;}
    Tr2Shooter shooter={0};if(h.version>=10)memcpy(&shooter,data+h.size-sizeof shooter,sizeof shooter);
    if(shooter.mode<0 || shooter.mode>1 || shooter.pitch< -14560 || shooter.pitch>14560){free(data);return 0;}
    State s;transfer(&p,&s,sizeof s,1);
    if(s.world.count!=w->count || (s.world.flip_status!=0 && s.world.flip_status!=1) || s.world.vehicle< -1 || (s.world.vehicle>=0 && ((uint32_t)s.world.vehicle>=w->count || (w->objects[s.world.vehicle].id!=14 && w->objects[s.world.vehicle].id!=13 && w->objects[s.world.vehicle].id!=51))) || s.actor.room<0 || (uint32_t)s.actor.room>=l->room_count || (uint32_t)s.actor.control.animation>=l->animations.count){free(data);return 0;}
    if(s.world.vehicle>=0){Tr2Object mounted;memcpy(&mounted,p+s.world.vehicle*sizeof mounted,sizeof mounted);if(mounted.id!=13 && mounted.id!=14){free(data);return 0;}}
    Tr2AiState *ai=malloc(sizeof *ai+3*w->count*sizeof(int));if(!ai){free(data);return 0;}
    ai->count=w->count;ai->head=-1;ai->begun=0;
    for(uint32_t i=0;i<w->count;i++){ai->data[i]=-1;ai->data[w->count+i]=-1;ai->data[2*w->count+i]=0;}
    if(h.version>=8){
        const unsigned char *extension=data+n+sizeof *totals+sizeof l->custom;
        memcpy(&ai->head,extension,sizeof(int));memcpy(ai->data,extension+sizeof(int),3*w->count*sizeof(int));
        unsigned limit=w->count+(h.version>=9?TR2_MAX_DARTS:0);
        int valid=ai->head>=-1 && ai->head<(int)limit;
        for(uint32_t i=0;i<w->count;i++)if(ai->data[i]<-1 || ai->data[i]>=(int)limit || ai->data[w->count+i]<-1 || ai->data[w->count+i]>=(int)w->count || (ai->data[2*w->count+i]!=0 && ai->data[2*w->count+i]!=1))valid=0;
        unsigned char seen[TR2_MAX_DARTS]={0};
        int at=ai->head;
        for(unsigned steps=0;valid && at>=0 && steps<=limit;steps++){
            if((unsigned)at>=limit){valid=0;break;}
            if((unsigned)at>=w->count){
                unsigned d=(unsigned)at-w->count;Tr2Object *o=s.hazards.darts+d;
                if(seen[d] || o->id!=248 || !o->active || o->linked[1]!=1){valid=0;break;}
                seen[d]=1;at=o->linked[0];
            }else{
                if(!ai->data[2*w->count+at]){valid=0;break;}
                ai->data[2*w->count+at]=0;at=ai->data[at];
            }
        }
        for(uint32_t i=0;i<w->count;i++)if(ai->data[2*w->count+i])valid=0;
        if(h.version>=9)for(int i=0;i<TR2_MAX_DARTS;i++){
            Tr2Object *o=s.hazards.darts+i;
            if(o->id==248 && (o->linked[1]!=seen[i] || (!!o->active)!=seen[i]))valid=0;
        }
        if(!valid){free(ai);free(data);return 0;}
        memcpy(ai->data+2*w->count,extension+sizeof(int)+2*w->count*sizeof(int),w->count*sizeof(int));
    }else{
        /* Old snapshots never stored activation order or enemy pointers.
           Match the original load-time head insertion in item order. */
        for(uint32_t i=0;i<w->count;i++){Tr2Object o;memcpy(&o,p+i*sizeof o,sizeof o);if(o.active){ai->data[i]=ai->head;ai->head=(int)i;ai->data[2*w->count+i]=1;}}
    }
    if(h.version<9)for(int i=0;i<TR2_MAX_DARTS;i++)if(s.hazards.darts[i].id==248)s.hazards.darts[i].linked[1]=0;
    Tr2LotNode **nodes=calloc(w->count,sizeof *nodes);if(!nodes){free(ai);free(data);return 0;}
    unsigned char *lot=p+w->count*(sizeof(Tr2Object)+sizeof(Tr2Creature));
    for(uint32_t i=0;i<w->count;i++){size_t bytes=l->boxes.count*sizeof(Tr2LotNode);if(*lot){nodes[i]=malloc(bytes);if(!nodes[i]){for(uint32_t j=0;j<i;j++)free(nodes[j]);free(nodes);free(ai);free(data);return 0;}memcpy(nodes[i],lot+1,bytes);}lot+=1+bytes;}
    /* All validation and allocation finishes before changing the live world. */
    if(s.world.flip_status!=w->flip_status)tr2_flip_rooms(l);
    for(uint32_t i=0;i<w->count;i++){Tr2Object o;transfer(&p,&o,sizeof o,1);for(int j=0;j<4;j++)o.door[j].sector=w->objects[i].door[j].sector;/* Earlier builds stored these unsupported enemies with zero health. */
        /* Older snapshots retained the placement bit in the runtime flags.
           Removed items are unlinked and must keep their removal flag. */
        if(i<l->items.count && (tr2_u16(l->items.data+i*24+22)&0x8000) && !(o.pose.control.flags&0x100)){
            o.pose.control.flags|=0x100;
            if(o.listed_room>=0)o.flags&=0x7fff;
        }
        if(((h.version<3 && tr2_tibetan_enemy(o.id)) || (h.version<4 && tr2_xian_enemy(o.id))) && o.pose.control.health==0){
            o.pose.control.health=w->objects[i].pose.control.health;
            o.status=o.active?1:w->objects[i].status;
            if(o.id==41 || o.id==43){o.pose.control=w->objects[i].pose.control;o.mesh_mask=w->objects[i].mesh_mask;}
        }
        if(h.version<4 && o.id==40){o.pose.x=w->objects[i].pose.x;o.pose.z=w->objects[i].pose.z;}
        w->objects[i]=o;}
    for(uint32_t i=0;i<w->count;i++){free(w->creatures[i].lot.nodes);transfer(&p,w->creatures+i,sizeof(Tr2Creature),1);w->creatures[i].lot.nodes=nodes[i];}free(nodes);p=lot;
    transfer(&p,w->fragments,sizeof(Tr2Fragment)*TR2_MAX_FRAGMENTS,1);
    for(uint32_t i=0;i<l->room_count;i++)transfer(&p,(void *)l->rooms[i].sectors.data,l->rooms[i].sectors.count*8,1);
    transfer(&p,(void *)l->boxes.data,l->boxes.count*8,1);
    s.world.lara=a;s.world.objects=w->objects;s.world.level=l;s.world.fragments=w->fragments;s.world.creatures=w->creatures;s.world.inventory=w->inventory;s.world.hazards=w->hazards;s.world.combat=w->combat;s.world.start_inventory=w->start_inventory;s.world.start_combat=w->start_combat;
    *w=s.world;*w->inventory=s.inventory;*w->hazards=s.hazards;*w->combat=s.combat;*w->start_inventory=s.start_inventory;*w->start_combat=s.start_combat;*a=s.actor;*water=s.water;l->world=w;
    free(l->ai);l->ai=ai;
    if(h.version<9)for(int i=0;i<TR2_MAX_DARTS;i++)
        if(w->hazards->darts[i].id==248 && w->hazards->darts[i].active)tr2_grenade_activate(w,i);
    /* ExtractSaveGame 43a0b0 clears Lara's current-routing AI pointer.
       Reusing the saved LOT can retain an exhausted route from the other
       flip-map state, preventing a newly enabled current from finding Lara. */
    if((uint32_t)l->lara<w->count)tr2_enemy_disable(w,l->lara);
    /* Normalize terminal corpses after restoring state, while preserving
       enemies whose death animations have not yet finished. */
    for(uint32_t i=0;i<w->count;i++){Tr2Object *o=w->objects+i;
        if(o->id>=106 && o->id<=113 && o->listed_room>=0)tr2_world_room(w,(int)i,o->pose.room);
        if(o->status==2 && o->pose.control.health<=0 && ((o->id>=15 && o->id<=18) || o->id==20 || o->id==21 || o->id==30 || o->id==31 || o->id==34 || (o->id==32 || o->id==33) || o->id==36 || o->id==38 || tr2_xian_enemy(o->id) || tr2_tibetan_enemy(o->id) || o->id==47 || o->id==49 || o->id==50 || o->id==51 || o->id==39 || o->id==214))tr2_enemy_finish(w,(int)i);}
    if((uint32_t)w->combat->target<w->count){Tr2Object *target=w->objects+w->combat->target;
        if((target->flags&0x8000) || (target->status==3 && target->pose.control.health<=0))w->combat->target=-1;
    }
    memset(totals,0,sizeof *totals);if(h.version>=2)memcpy(totals,p,sizeof *totals);
    l->custom.swim_override=l->custom.swim_jump_held=l->custom.swim_tap_ticks=0;
    if(h.version>=5)memcpy(&l->custom,p+sizeof *totals,h.version>=7?sizeof l->custom:offsetof(Tr2Customisation,swim_override));
    if(h.version<5 || (h.version==5 && !(l->custom.options&TR2_CONSISTENT_WEAPONS))){
        int gun=w->combat->weapon==8?w->combat->last_weapon:w->combat->weapon;
        l->custom.sidearm=w->inventory->count[135]?1:0;
        if((gun==2 && w->inventory->count[137]) || (gun==3 && w->inventory->count[138]))l->custom.sidearm=gun;
    }
    tr2_shooter=shooter;tr2_shooter.jump_held=tr2_shooter.aim_held=0;if(h.version<10)tr2_tps_level(a);free(data);return 1;
}








int tr2_slot_level(const char *path){
    FILE *f=fopen(path,"rb");if(!f)return -1;Header h;
    int ok=fread(&h,sizeof h,1,f)==1 && h.magic==0x32534254 && (h.version>=1 && h.version<=SAVE_VERSION) && (h.index>=1 || h.version>=5) && h.index<256;
    if(ok){ok=!fseek(f,0,SEEK_END) && ftell(f)==(long)(sizeof h+h.size);}
    fclose(f);return ok?(int)h.index:-1;
}

int tr2_slot_mode(const char *path){
 FILE *f=fopen(path,"rb");if(!f)return 0;Header h;Tr2Shooter s={0};
 if(fread(&h,sizeof h,1,f)==1 && h.magic==0x32534254 && h.version>=10 && h.version<=SAVE_VERSION && h.size>=sizeof s && !fseek(f,(long)(sizeof h+h.size-sizeof s),SEEK_SET)){
  if(fread(&s,sizeof s,1,f)!=1)s.mode=0;
 }fclose(f);return s.mode==1;
}
