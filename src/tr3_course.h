#ifndef TR3_COURSE_H
#define TR3_COURSE_H
typedef Tr3CourseSnapshot Tr3Course;
typedef struct {char text[32];int colour;} Tr3RecordRow;
static inline int tr3_course_records(const Tr3Course *c,Tr3RecordRow rows[24]){
    int n=0;
    for(int kind=0;kind<2;kind++){
        if(kind && !c->records[1][0])break;
        if(kind){rows[n].text[0]=0;rows[n++].colour=0;}
        snprintf(rows[n].text,sizeof rows[n].text,"%s",kind?"Quadbike Track":"Assault Course");rows[n++].colour=5;
        if(!c->records[kind][0]){snprintf(rows[n].text,sizeof rows[n].text,"No Times Set");rows[n++].colour=11;}
        else for(int i=0;i<10 && c->records[kind][i];i++){
            unsigned t=c->records[kind][i];snprintf(rows[n].text,sizeof rows[n].text,"%u:%02u.%02u",t/1800,t/30%60,(t%30)*334/100);rows[n++].colour=i?2:10;
        }
    }
    return n;
}
static inline void tr3_course_record(unsigned records[10],unsigned ticks){int i;for(i=0;i<10;i++)if(!records[i] || ticks<records[i])break;if(i==10)return;for(int j=9;j>i;j--)records[j]=records[j-1];records[i]=ticks;}
static inline void tr3_course_effect(Tr3Course *c,int effect){
    switch(effect){
    case 28:c->running=c->visible=c->penalty=c->penalty_time=0;break;
    case 29:c->running=0;c->visible=1;break;
    case 30:c->ticks=0;c->running=c->visible=1;c->penalty=c->penalty_time=0;c->targets=7;break;
    case 31:if(c->running){c->penalty_time=300;c->target_penalty=c->targets*300;c->ticks+=c->penalty+c->target_penalty;if((unsigned)c->ticks>107997)c->ticks=107997;tr3_course_record(c->records[0],(unsigned)c->ticks);c->running=0;}break;
    case 33:case 37:if(c->running){c->penalty_time=120;c->penalty+=effect==33?240:900;}break;
    case 34:if(c->vehicle!=-1){c->ticks=0;c->running=c->visible=1;}break;
    case 35:if(c->vehicle!=-1){c->running=0;c->visible=1;}break;
    case 36:if(c->vehicle!=-1 && c->running){if((unsigned)c->ticks>107997)c->ticks=107997;c->lap=c->ticks;c->lap_time=300;tr3_course_record(c->records[1],(unsigned)c->ticks);c->running=0;}break;
    }
}
typedef struct {int x,y,glyph,colour;} Tr3CourseGlyph;
static inline int tr3_course_text(const char *text,int x,int y,int colour,Tr3CourseGlyph *out){
    int n=0;for(const char *p=text;*p;p++){
        if(*p==' '){x+=8;continue;}
        if(*p=='T'){x-=6;out[n++]=(Tr3CourseGlyph){x,y+1,12,0};x+=16;}
        else if(*p=='s'){x-=6;out[n++]=(Tr3CourseGlyph){x-4,y,13,9};x+=14;}
        else if(*p==':' || *p=='.'){x-=6;out[n++]=(Tr3CourseGlyph){x,y,*p==':'?10:11,colour};x+=14;}
        else{out[n++]=(Tr3CourseGlyph){x,y,*p-'0',colour};x+=20;}
    }return n;
}
static inline int tr3_course_time_text(int ticks,int x,int colour,Tr3CourseGlyph *out){char text[32];snprintf(text,sizeof text,"%d:%02d.%02d",ticks/1800,(ticks/30)%60,(ticks%30)*334/100);return tr3_course_text(text,x,36,colour,out);}
static inline int tr3_course_layout(const Tr3Course *c,int width,Tr3CourseGlyph out[64]){
    int n=0,centre=width>>1;
    if(c->visible && !c->lap_time){int ticks=c->ticks>107997?107997:c->ticks<2?0:c->ticks;n+=tr3_course_time_text(ticks,centre-50,2,out+n);}
    if(c->visible && c->penalty_time){
        char text[32];int ticks=c->penalty>107997?107997:c->penalty;
        if(ticks){snprintf(text,sizeof text,"%d:%02d s",ticks/1800,(ticks/30)%60);n+=tr3_course_text(text,centre-175,36,9,out+n);}
        ticks=c->target_penalty>107997?107997:c->target_penalty;
        if(ticks){snprintf(text,sizeof text,"T %d:%02d s",ticks/1800,(ticks/30)%60);n+=tr3_course_text(text,centre-193,c->penalty?64:36,9,out+n);}
    }
    if(c->lap_time){n+=tr3_course_time_text(c->lap,centre-50,9,out+n);n+=tr3_course_time_text((int)c->records[1][0],centre+100,10,out+n);}
    return n;
}
#endif

