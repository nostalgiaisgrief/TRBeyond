#define WIN32_LEAN_AND_MEAN
#include "host.h"
#include "../shared/ui/menu_actions.h"
#include "../platform/input/gamepad.h"
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "../tr2/ui/tr2_menu.h"
int tr2_main(int argc,char **argv){
 launcher_xr_close();pad_init();Tr2MenuHost host={launcher_window.window,launcher_window.dc,launcher_pad,toggle_fullscreen};
#ifdef TOMB_BUILD_TESTS
 char *test_args[]={"TombRaiderBeyond","--tr2-test"};
 if(getenv("TRB_LAUNCHER_HANDOFF_TEST")){argc=2;argv=test_args;}
#endif
 int result=tr2_menu_run(&host,argc,argv);pad_close();
 if(result==TR2_MENU_RETURN_TO_SELECTOR){
  launcher_close();
  return launcher_restart(0);
 }
 return result;
}
