#ifndef MOROS_PREFS_H
#define MOROS_PREFS_H
#include <stdint.h>
#define MOROS_PREF_BLOCK 512u
typedef struct {unsigned density,columns,art,expansive,palette,finish,type;uint32_t accent;unsigned card_width,art_height;} moros_preferences;
#define MOROS_PROFILE_COUNT 6u
#define MOROS_PROFILE_NAME 24u
typedef struct {unsigned used;char name[MOROS_PROFILE_NAME];moros_preferences appearance;} moros_profile;
typedef struct {moros_profile slot[MOROS_PROFILE_COUNT];} moros_profiles;
void moros_profiles_init(moros_profiles*);
int moros_profile_set(moros_profiles*,unsigned,const char*,const moros_preferences*);
int moros_profile_remove(moros_profiles*,unsigned);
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
/* The full journal commits active settings and personal profiles atomically. */
int moros_prefs_load_all(const moros_pref_io*,moros_preferences*,moros_profiles*,uint64_t*);
int moros_prefs_save_all(const moros_pref_io*,const moros_preferences*,const moros_profiles*,uint64_t*);
#endif
