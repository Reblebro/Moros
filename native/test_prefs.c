#include "moros_prefs.h"
#include <assert.h>
#include <string.h>
typedef struct{unsigned char blocks[2][512];int fail,tear;} disk;
static int rd(void*c,unsigned n,void*p){disk*d=c;if(n>=2||d->fail==1)return 0;memcpy(p,d->blocks[n],512);return 1;}
static int wr(void*c,unsigned n,const void*p){disk*d=c;if(n>=2||d->fail==2)return 0;memcpy(d->blocks[n],p,d->tear?16:512);return 1;}
static int fl(void*c){return ((disk*)c)->fail!=3;}
int main(void){
    disk d={0};moros_pref_io io={&d,rd,wr,fl};moros_preferences a={1,3,0,1,2,1,1,0,0,0,0},b={0};uint64_t g=9;
    assert(moros_prefs_load(&io,&b,&g)==0&&g==0);
    assert(moros_prefs_save(&io,&a,&g)==1&&g==1);
    assert(moros_prefs_load(&io,&b,&g)==1&&b.density==1&&b.columns==3&&b.art==0&&b.expansive==1&&b.palette==2&&b.finish==1&&b.type==1);
    a.columns=4;assert(moros_prefs_save(&io,&a,&g)==1&&g==2);
    d.blocks[1][30]^=1;
    assert(moros_prefs_load(&io,&b,&g)==1&&g==1&&b.columns==3);
    d.tear=1;assert(moros_prefs_save(&io,&a,&g)==-1);
    assert(moros_prefs_load(&io,&b,&g)==1&&g==1&&b.columns==3);
    d.tear=0;assert(moros_prefs_save(&io,&a,&g)==1&&g==2);
    a.columns=5;assert(moros_prefs_save(&io,&a,&g)==-1);
    d.fail=1;assert(moros_prefs_load(&io,&b,&g)==-1);d.fail=0;
    memcpy(d.blocks[0],d.blocks[1],512);assert(moros_prefs_load(&io,&b,&g)==-1);
    d.blocks[0][0]=0;d.blocks[1][0]=0;assert(moros_prefs_load(&io,&b,&g)==-1);
    disk e={0};io.ctx=&e;moros_profiles profiles,restored;moros_profiles_init(&profiles);
    a.columns=2;a.accent=0x1ff44aau;a.card_width=352;a.art_height=240;a.controls=MOPT_BLOCK_LAUNCH|MOPT_KEEP_SEARCH|(UINT64_C(3)<<MOPT_START_SHIFT);
    assert(!moros_profile_set(&profiles,0,"   ",&a));
    assert(moros_profile_set(&profiles,0,"My Void",&a));
    assert(moros_profile_set(&profiles,5,"Second",&a));
    assert(moros_prefs_save_all(&io,&a,&profiles,&g)==1&&g==1);
    assert(moros_prefs_load_all(&io,&b,&restored,&g)==1&&restored.slot[0].used&&restored.slot[5].used);
    assert(!strcmp(restored.slot[0].name,"My Void")&&restored.slot[0].appearance.palette==2&&restored.slot[0].appearance.accent==0x1ff44aau&&b.accent==0x1ff44aau&&b.card_width==352&&b.art_height==240&&restored.slot[0].appearance.card_width==352&&b.controls==a.controls&&!restored.slot[0].appearance.controls);
    a.palette=4;a.accent=0x1000000u;assert(moros_prefs_save(&io,&a,&g)==1&&g==2);
    assert(moros_prefs_load_all(&io,&b,&restored,&g)==1&&b.palette==4&&b.accent==0x1000000u&&restored.slot[0].appearance.palette==2&&restored.slot[0].appearance.accent==0x1ff44aau);
    assert(moros_profile_remove(&restored,0));
    assert(moros_prefs_save_all(&io,&a,&restored,&g)==1&&g==3);
    assert(moros_prefs_load_all(&io,&b,&profiles,&g)==1&&!profiles.slot[0].used&&profiles.slot[5].used);
    e.blocks[0][25]^=1;
    assert(moros_prefs_load_all(&io,&b,&profiles,&g)==1&&g==2&&profiles.slot[0].used);
}
