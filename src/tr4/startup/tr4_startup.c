#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "tr4_startup.h"
#include "../settings/tr4_options.h"
#include "../input/tr4_input.h"
#include "tr4_startup_shared.h"
static int startup_present(HWND window,HDC dc,GLuint texture,const Tr4StartupFrame *frame,const char *root,int movie,int hidden){
 RECT r;GetClientRect(window,&r);int width=r.right,height=r.bottom;if(width<1||height<1)return 1;
 void (APIENTRY *use_program)(GLuint)=NULL;PROC address=wglGetProcAddress("glUseProgram");memcpy(&use_program,&address,sizeof use_program);if(use_program)use_program(0);
 glDisable(GL_DEPTH_TEST);glDisable(GL_ALPHA_TEST);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);glViewport(0,0,width,height);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
 int vw=width,vh=width*3/4;if(vh>height){vh=height;vw=height*4/3;}int left=(width-vw)/2,bottom=(height-vh)/2;glViewport(left,bottom,vw,vh);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,1,1,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,texture);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,640,480,0x80e1,GL_UNSIGNED_BYTE,frame->pixels);
 glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2i(0,0);glTexCoord2f(1,0);glVertex2i(1,0);glTexCoord2f(1,1);glVertex2i(1,1);glTexCoord2f(0,1);glVertex2i(0,1);glEnd();
 if(hidden&&(frame->frame==120||frame->frame==720)){
  /* Check the displayed backbuffer against decoded pixels, including Y flip. */
  for(int j=1;j<4;j++){int x=vw*j/5,y=vh*j/5,sx=(int)((x+.5)*640/vw),sy=(int)((1-(y+.5)/vh)*480);unsigned char rgb[3];glReadPixels(left+x,bottom+y,1,1,GL_RGB,GL_UNSIGNED_BYTE,rgb);const unsigned char *p=frame->pixels+(sy*640+sx)*4;if(rgb[0]!=p[2]||rgb[1]!=p[1]||rgb[2]!=p[0])return 0;}
  char path[2*MAX_PATH];snprintf(path,sizeof path,"%s/build",root);CreateDirectoryA(path,NULL);snprintf(path,sizeof path,"%s/build/tr4-startup-window-%d-%u.ppm",root,movie,frame->frame);
  FILE *f=fopen(path,"wb");unsigned char *pixels=malloc((size_t)width*height*3);if(!f||!pixels){if(f)fclose(f);free(pixels);return 0;}glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,pixels);fprintf(f,"P6\n%d %d\n255\n",width,height);int ok=1;for(int y=height-1;y>=0;y--)if(fwrite(pixels+(size_t)y*width*3,3,(size_t)width,f)!=(size_t)width)ok=0;free(pixels);if(fclose(f)||!ok)return 0;
 }
 int ok=glGetError()==GL_NO_ERROR;SwapBuffers(dc);return ok;
}
static WNDPROC previous_proc;static int startup_closed,skip_seen;
static LRESULT CALLBACK startup_proc(HWND window,UINT message,WPARAM w,LPARAM l){
 if(message==WM_CLOSE){startup_closed=1;SetPropA(window,"TR4StartupStop",(HANDLE)1);return 0;}
 if(message==WM_KEYDOWN||message==WM_SYSKEYDOWN){
  if(message==WM_SYSKEYDOWN&&w==VK_F4){SendMessageA(window,WM_CLOSE,0,0);return 0;}
  unsigned char keys[256]={0};keys[((l>>16)&127)|((l&(1L<<24))?128:0)]=1;
  if(tr4g_bound_input(keys,tr4_options.scan)&256){skip_seen=1;SetPropA(window,"TR4StartupStop",(HANDLE)1);}return 0;
 }
 if(message==WM_CHAR||message==WM_SYSCHAR||message==WM_KEYUP||message==WM_SYSKEYUP)return 0;
 return CallWindowProcA(previous_proc,window,message,w,l);
}
int tr4_startup(HWND window,HDC dc,const char *root,int hidden,int test_skip,int movie){
 char executable[MAX_PATH],command[3*MAX_PATH];DWORD n=GetModuleFileNameA(NULL,executable,sizeof executable);if(!n||n>=sizeof executable)return 1;
 char *name=strrchr(executable,'\\');if(!name)return 1;snprintf(name+1,sizeof executable-(size_t)(name+1-executable),"tr4-startup-player.exe");
 char mapping_name[96];tr4_startup_mapping(mapping_name,window);HANDLE mapping=CreateFileMappingA(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,sizeof(Tr4StartupFrame),mapping_name);if(!mapping)return 1;
 Tr4StartupFrame *shared=MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,sizeof *shared);if(!shared){CloseHandle(mapping);return 1;}memset(shared,0,sizeof *shared);
 GLuint texture;glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,640,480,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
 tr4_options_load(root,hidden);startup_closed=skip_seen=0;RemovePropA(window,"TR4StartupStop");
 previous_proc=(WNDPROC)SetWindowLongPtrA(window,GWLP_WNDPROC,(LONG_PTR)startup_proc);
 if(test_skip)SendMessageA(window,WM_KEYDOWN,VK_ESCAPE,1L<<16);
 glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);SwapBuffers(dc);
 /* Exercise the real sound/clock path without showing a window in regression tests. */
 int audio_test=hidden&&getenv("TR4_STARTUP_AUDIO_TEST")!=NULL;
 snprintf(command,sizeof command,"\"%s\" \"%s\" %llu %s %d",executable,root,(unsigned long long)(uintptr_t)window,hidden&&!audio_test?"hidden":"live",movie);
 STARTUPINFOA startup={0};startup.cb=sizeof startup;startup.dwFlags=STARTF_USESHOWWINDOW;startup.wShowWindow=SW_HIDE;PROCESS_INFORMATION process={0};
 int failed=!CreateProcessA(executable,command,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,NULL,&startup,&process);
 if(!failed){
  CloseHandle(process.hThread);DWORD wait;
  for(;;){
   if(InterlockedCompareExchange(&shared->ready,0,0)){if(!startup_present(window,dc,texture,shared,root,movie,hidden)){failed=1;SetPropA(window,"TR4StartupStop",(HANDLE)1);}InterlockedExchange(&shared->ready,0);}
   wait=MsgWaitForMultipleObjects(1,&process.hProcess,FALSE,1,QS_ALLINPUT);if(wait==WAIT_OBJECT_0||wait==WAIT_FAILED)break;
   MSG msg;while(PeekMessageA(&msg,NULL,0,0,PM_REMOVE)){if(msg.message==WM_QUIT){startup_closed=1;SetPropA(window,"TR4StartupStop",(HANDLE)1);}else{TranslateMessage(&msg);DispatchMessageA(&msg);}}
  }
  DWORD code=1;if(wait==WAIT_OBJECT_0)GetExitCodeProcess(process.hProcess,&code);else {SetPropA(window,"TR4StartupStop",(HANDLE)1);WaitForSingleObject(process.hProcess,INFINITE);}CloseHandle(process.hProcess);if(code)fprintf(stderr,"TR4 FMV%02d player exit 0x%08lx\n",movie,(unsigned long)code);failed|=code!=0;
 }
 SetWindowLongPtrA(window,GWLP_WNDPROC,(LONG_PTR)previous_proc);RemovePropA(window,"TR4StartupStop");
 glDeleteTextures(1,&texture);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);glDisable(GL_TEXTURE_2D);UnmapViewOfFile(shared);CloseHandle(mapping);
 if(test_skip&&!skip_seen)failed=1;
 /* 4808e0 selects uk.bmp for this SCRIPT.DAT. Neither owned EXE nor disc
    contains that bitmap; the original loader logs the failed load and carries on. */
 if(hidden)printf("TR4 FMV%02d %s; %s handoff ready\n",movie,failed?"failed":test_skip?"skip passed":"completed",movie==0?"title (UK boot bitmap absent)":movie==1?"Tomb of Seth":"Angkor");
 return startup_closed?2:failed;
}
