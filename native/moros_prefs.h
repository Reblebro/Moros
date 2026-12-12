#ifndef MOROS_PREFS_H
#define MOROS_PREFS_H
#include <stdint.h>
#define MOROS_PREF_BLOCK 512u
typedef struct {unsigned density,columns,art,expansive,palette,finish,type;} moros_preferences;
typedef struct {
    void *ctx;
    int (*read)(void*,unsigned,void*);
    int (*write)(void*,unsigned,const void*);
    int (*flush)(void*);
} moros_pref_io;
/* Host supplies two logical blocks. 1 restored/saved, 0 empty, -1 invalid/I/O.
   Never allocates, touches a device directly, or assumes a filesystem. */
int moros_prefs_load(const moros_pref_io*,moros_preferences*,uint64_t*);
int moros_prefs_save(const moros_pref_io*,const moros_preferences*,uint64_t*);
#endif
