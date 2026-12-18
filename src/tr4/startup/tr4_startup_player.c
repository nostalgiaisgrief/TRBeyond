/* 32-bit adapter for the owned Bink DLL. Original call order: 49c3e0.
   It draws into the unified app's existing window; it creates no window. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tr4_startup_shared.h"
typedef struct {uint32_t width,height,reserved[2],frames;} BinkMovie;
static unsigned diagnostic_frame;
static const char *diagnostic_stage="initializing";
static HMODULE diagnostic_dll;
static LONG CALLBACK startup_exception(EXCEPTION_POINTERS *e){
 fprintf(stderr,"TR4 startup exception 0x%08lx at %p (decoder %p), frame %u, %s\n",(unsigned long)e->ExceptionRecord->ExceptionCode,e->ExceptionRecord->ExceptionAddress,(void *)diagnostic_dll,diagnostic_frame,diagnostic_stage);fflush(stderr);return EXCEPTION_CONTINUE_SEARCH;
}
static int snapshot(const char *prefix,unsigned frame,const unsigned char *pixels,unsigned w,unsigned h){
 char path[MAX_PATH];snprintf(path,sizeof path,"%s-%u.ppm",prefix,frame);FILE *f=fopen(path,"wb");if(!f)return 0;
 fprintf(f,"P6\n%u %u\n255\n",w,h);for(size_t i=0;i<(size_t)w*h;i++){unsigned char rgb[3]={pixels[i*4+2],pixels[i*4+1],pixels[i*4]};if(fwrite(rgb,1,3,f)!=3){fclose(f);return 0;}}
 return fclose(f)==0;
}
int main(int argc,char **argv){
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 AddVectoredExceptionHandler(1,startup_exception);
 if(argc<5||argc>6)return 2;int number=atoi(argv[4]);if(strcmp(argv[4],"0")&&strcmp(argv[4],"1")&&strcmp(argv[4],"12"))return 2;int check=!strcmp(argv[2],"check"),hidden=!strcmp(argv[3],"hidden");
 if(!check){char log_path[MAX_PATH];snprintf(log_path,sizeof log_path,"%s/tr4-startup-player.log",argv[1]);freopen(log_path,"w",stderr);}
 if(!hidden&&strcmp(argv[3],"live"))return 2;
 HWND window=(HWND)(uintptr_t)strtoull(argv[2],NULL,10);
 if(!check&&(!IsWindow(window)||(hidden&&IsWindowVisible(window))))return 2;
 HANDLE mapping=NULL;Tr4StartupFrame *shared=NULL;
 if(!check){char name[96];tr4_startup_mapping(name,window);mapping=OpenFileMappingA(FILE_MAP_ALL_ACCESS,FALSE,name);if(!mapping)return 3;shared=MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,sizeof *shared);if(!shared)return 3;}
 char path[MAX_PATH];snprintf(path,sizeof path,"%s/Source/TR4/PC/STARTUP/binkw32.dll",argv[1]);
 HMODULE dll=LoadLibraryExA(path,NULL,LOAD_WITH_ALTERED_SEARCH_PATH);if(!dll)return 3;
 diagnostic_dll=dll;
#define IMPORT(result,fn,signature,exported) result (WINAPI *fn) signature=(void *)GetProcAddress(dll,exported);if(!fn)return 3
 IMPORT(BinkMovie *,open_movie,(const char *,unsigned),"_BinkOpen@8");
 IMPORT(void,close_movie,(BinkMovie *),"_BinkClose@4");
 IMPORT(int,do_frame,(BinkMovie *),"_BinkDoFrame@4");
 IMPORT(void,next_frame,(BinkMovie *),"_BinkNextFrame@4");
 IMPORT(int,wait_movie,(BinkMovie *),"_BinkWait@4");
 IMPORT(void,copy_frame,(BinkMovie *,void *,int,unsigned,unsigned,unsigned,unsigned),"_BinkCopyToBuffer@28");
 IMPORT(int,sound_system,(FARPROC,uintptr_t),"_BinkSetSoundSystem@8");
 LPDIRECTSOUND sound=NULL;
 if(!hidden&&!check&&SUCCEEDED(DirectSoundCreate(NULL,&sound,NULL))){
  sound->lpVtbl->SetCooperativeLevel(sound,window,DSSCL_NORMAL);
  /* The owned Bink adapter releases the supplied DirectSound reference when
     closing its movie. Retain a separate reference for our cleanup below. */
  sound->lpVtbl->AddRef(sound);
  sound_system(GetProcAddress(dll,"_BinkOpenDirectSound@4"),(uintptr_t)sound);
 }
 snprintf(path,sizeof path,"%s/Source/TR4/PC/STARTUP/FMV%02d.BIK",argv[1],number);FILE *f=fopen(path,"rb");if(!f)return 4;
 if(fseek(f,0,SEEK_END))return 4;long size=ftell(f);if(size<44||size>64*1024*1024)return 4;rewind(f);
 char *data=calloc(1,(size_t)size+16);if(!data||fread(data,1,(size_t)size,f)!=(size_t)size)return 4;fclose(f);
 BinkMovie *m=open_movie(data,0x40000000);if(!m||m->width!=640||m->height!=480||m->frames!=(number==0?880u:number==1?2773u:301u))return 4;
 unsigned char *pixels=calloc((size_t)m->width*m->height,4);if(!pixels)return 5;
 unsigned decoded=0;int ok=1;
 for(unsigned i=0;i<m->frames;i++){
  if(!check&&(!IsWindow(window)||GetPropA(window,"TR4StartupStop")))break;
  diagnostic_frame=i;diagnostic_stage="decode";do_frame(m);diagnostic_stage="wait";
  if(!hidden&&!check)while(wait_movie(m)){if(!IsWindow(window)||GetPropA(window,"TR4StartupStop"))break;Sleep(1);}
  if(!check&&(!IsWindow(window)||GetPropA(window,"TR4StartupStop")))break;
  diagnostic_stage="copy";copy_frame(m,pixels,m->width*4,m->height,0,0,1);decoded++;
  if(argc==6&&(i==120||i==720||i+1==m->frames)&&!snapshot(argv[5],i,pixels,m->width,m->height)){ok=0;break;}
  if(shared){memcpy(shared->pixels,pixels,sizeof shared->pixels);shared->frame=i;InterlockedExchange(&shared->ready,1);while(InterlockedCompareExchange(&shared->ready,0,0)){if(!IsWindow(window)||GetPropA(window,"TR4StartupStop"))break;Sleep(1);}}
  diagnostic_stage="next";if(i+1<m->frames)next_frame(m);
 }
 printf("TR4 FMV%02d decoded %u/%u frames%s\n",number,decoded,m->frames,hidden?" (silent hidden test)":"");
 diagnostic_stage="close decoder";close_movie(m);
 free(pixels);free(data);diagnostic_stage="release sound";if(sound)sound->lpVtbl->Release(sound);
 diagnostic_stage="unload decoder";FreeLibrary(dll);
 fprintf(stderr,"TR4 FMV%02d: %u frames, decoder and sound cleanup completed\n",number,decoded);
 if(shared)UnmapViewOfFile(shared);if(mapping)CloseHandle(mapping);
 return ok?0:6;
}
