#include "moros_library_store.h"
#include <assert.h>
#include <string.h>
static unsigned char media[2*MLS_BANK_BLOCKS][MLS_BLOCK],work[MLS_PAYLOAD];
static int fail_write=-1;
static int rd(void*c,unsigned s,void*p){(void)c;if(s>=2*MLS_BANK_BLOCKS)return 0;memcpy(p,media[s],MLS_BLOCK);return 1;}
static int wr(void*c,unsigned s,const void*p){(void)c;if(s>=2*MLS_BANK_BLOCKS||(int)s==fail_write)return 0;memcpy(media[s],p,MLS_BLOCK);return 1;}
static int fl(void*c){(void)c;return 1;}
int main(void){
    moros_library_io io={0,rd,wr,fl};moros_catalog live,scratch;
    moros_game a[8],b[8];moros_fields af[8],bf[8];uint64_t gen=0;
    assert(moros_catalog_init(&live,a,af,8)&&moros_catalog_init(&scratch,b,bf,8));
    assert(moros_library_load(&io,&live,&scratch,work,sizeof work,&gen)==0);
    assert(moros_catalog_import_archive(&live,"wii","Wii example","/games/a.wbfs")==MC_ADDED);
    assert(moros_catalog_favorite(&live,0));
    moros_game g={"42","Steam example","","42",MOROS_STEAM,MOROS_STEAM_CLIENT,0,0};
    assert(moros_catalog_upsert(&live,&g,MP_PC)==MC_ADDED);
    assert(moros_library_save(&io,&live,&scratch,work,sizeof work,&gen)==1&&gen==1);
    assert(moros_catalog_remove(&live,0));
    assert(moros_library_save(&io,&live,&scratch,work,sizeof work,&gen)==1&&gen==2);
    media[MLS_BANK_BLOCKS+1][10]^=1;
    assert(moros_library_load(&io,&live,&scratch,work,sizeof work,&gen)==1&&gen==1&&live.count==2);
    assert(a[0].favorite&&!strcmp(a[0].path,"/games/a.wbfs")&&af[0].platform==MP_WII);
    fail_write=MLS_BANK_BLOCKS;
    assert(moros_library_save(&io,&live,&scratch,work,sizeof work,&gen)==-1);
    assert(moros_library_load(&io,&live,&scratch,work,sizeof work,&gen)==1&&gen==1);
    fail_write=-1;
    assert(moros_library_save(&io,&live,&scratch,work,sizeof work,&gen)==1&&gen==2);
    media[0][0]^=1;media[MLS_BANK_BLOCKS][0]^=1;
    assert(moros_library_load(&io,&live,&scratch,work,sizeof work,&gen)==-1&&live.count==2);
    assert(moros_library_save(&io,&live,&scratch,work,sizeof work,&gen)==-1);
}
