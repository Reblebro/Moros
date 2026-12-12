#include "moros_prefs.h"
#include <assert.h>
#include <string.h>
typedef struct{unsigned char blocks[2][512];int fail,tear;} disk;
static int rd(void*c,unsigned n,void*p){disk*d=c;if(n>=2||d->fail==1)return 0;memcpy(p,d->blocks[n],512);return 1;}
static int wr(void*c,unsigned n,const void*p){disk*d=c;if(n>=2||d->fail==2)return 0;memcpy(d->blocks[n],p,d->tear?16:512);return 1;}
static int fl(void*c){return ((disk*)c)->fail!=3;}
int main(void){
    disk d={0};moros_pref_io io={&d,rd,wr,fl};moros_preferences a={1,3,0,1,2,1,1},b={0};uint64_t g=9;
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
}
