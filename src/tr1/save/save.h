#ifndef TOMB_SAVE_H
#define TOMB_SAVE_H
#include "../runtime/tr1_gameplay.h"
#include "../camera/follow_camera.h"
/* Versioned reconstruction saves, not DOS SAVEGAME.* files. */
int tomb_save_write(const char *,int,const TombPlaytest *,const TombObjects *,const TombFollowCamera *,const TombInventory *);
int tomb_save_level_start_write(const char *,int,const TombPlaytest *,const TombObjects *,const TombFollowCamera *,const TombInventory *);
int tomb_save_crystal_find(const TombPlaytest *,const TombObjects *);
int tomb_save_crystal_write(const char *,int,const TombPlaytest *,TombObjects *,const TombFollowCamera *,const TombInventory *,int);
int tomb_save_level(const char *);
/* Inspect a slot without restoring or changing the running game. */
int tomb_save_info(const char *,int *mode);
int tomb_save_read(const char *,int,TombPlaytest *,TombObjects *,TombFollowCamera *,TombInventory *);
#endif
