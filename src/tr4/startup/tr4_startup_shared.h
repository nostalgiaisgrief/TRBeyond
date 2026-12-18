#ifndef TR4_STARTUP_SHARED_H
#define TR4_STARTUP_SHARED_H
typedef struct {volatile LONG ready;unsigned frame;unsigned char pixels[640*480*4];} Tr4StartupFrame;
static void tr4_startup_mapping(char name[96],HWND window){DWORD owner=0;GetWindowThreadProcessId(window,&owner);snprintf(name,96,"Local\\TR4Startup-%lu-%llu",(unsigned long)owner,(unsigned long long)(uintptr_t)window);}
#endif
