#ifndef TR4_OPTIONS_H
#define TR4_OPTIONS_H
#include <stdint.h>
typedef struct {int music,sfx,quality,targeting;uint8_t scan[18];} Tr4Options;
extern Tr4Options tr4_options;
void tr4_options_load(const char *root,int hidden);
void tr4_options_reset_keys(void);
void tr4_options_save(void);
void tr4_options_adjust(int row,int direction);
void tr4_options_bind(int row,unsigned scan);
void tr4_options_key_name(int row,char *text,unsigned capacity);
extern const char *tr4_control_names[18];
#endif
