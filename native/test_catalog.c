#include "moros_catalog.h"
#include <assert.h>
#include <string.h>
int main(void){
    moros_catalog c;moros_game rows[4];moros_fields fields[4];
    assert(moros_catalog_init(&c,rows,fields,4));
    char title[]="Portal";moros_game a={"42",title,"","42",MOROS_STEAM,MOROS_STEAM_CLIENT,0,0};
    assert(moros_catalog_upsert(&c,&a,MP_PC)==MC_ADDED);title[0]='X';
    assert(!strcmp(rows[0].title,"Portal"));assert(moros_catalog_favorite(&c,0));
    a.title="Portal 2";a.installed=1;
    assert(moros_catalog_upsert(&c,&a,MP_PC)==MC_UPDATED&&c.count==1&&rows[0].favorite);
    assert(moros_catalog_upsert(&c,&rows[0],MP_PC)==MC_UPDATED);
    assert(moros_catalog_import_archive(&c,"wii","Wii Game","/games/wii.WBFS")==MC_ADDED);
    assert(moros_catalog_import_archive(&c,"apk","Android Game","/games/game.apk")==MC_ADDED);
    assert(moros_catalog_import_archive(&c,"ipa","iOS Game","/games/game.ipa")==MC_ADDED);
    assert(fields[1].platform==MP_WII&&fields[2].platform==MP_ANDROID&&fields[3].platform==MP_IOS);
    assert(moros_catalog_import_archive(&c,"extra","Extra","/games/x.iso")==MC_FULL);
    assert(moros_catalog_import_archive(&c,"bad","Bad","/games.apk/no_extension")==MC_INVALID);
    unsigned rev=c.revision;a.title="bad\nname";
    assert(moros_catalog_upsert(&c,&a,MP_PC)==MC_INVALID&&c.revision==rev);
    assert(moros_catalog_source_count(&c,MOROS_LOCAL)==3);
    assert(moros_catalog_remove(&c,1)&&c.count==3&&!strcmp(rows[1].id,"apk")&&!strcmp(rows[2].id,"ipa"));
    assert(rows[1].title==fields[1].title&&fields[1].platform==MP_ANDROID);
    moros_launch_request r;assert(!moros_plan_launch(&rows[1],&r));
    assert(!moros_catalog_favorite(&c,99));
}
