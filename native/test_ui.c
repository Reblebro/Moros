#include "moros_ui.h"
#include <assert.h>
static int W,H,draws;
static void rect(int x,int y,int w,int h,uint32_t c){
    (void)c;assert(w>0&&h>0&&x>=0&&y>=0&&x+w<=W&&y+h<=H);draws++;
}
static void text(int x,int y,const char*s,int z,uint32_t c){
    (void)c;assert(x>=0&&y>=0&&y+7*z<=H);
    while(*s++){assert(x+5*z<=W);x+=6*z;}draws++;
}
static int dispatch(void*ctx,const moros_game*g,const moros_launch_request*r){
    (void)g;assert(r->runtime==MOROS_STEAM_CLIENT);(*(int*)ctx)++;return 1;
}
static int confirm_import(void*ctx,const moros_import_entry*e){
    (void)e;return *(int*)ctx;
}
int main(void){
    moros_ui u;moros_ui_init(&u);
    const moros_game games[]={{"a","Alpha","", "42",MOROS_STEAM,MOROS_STEAM_CLIENT,1,0},{"b","Beta","",0,MOROS_LOCAL,MOROS_EMULATION,1,1}};
    moros_ui_bind(&u,games,2);
    moros_painter p={rect,text,0,0};
    const int sizes[][2]={{640,480},{1280,800},{2560,1440},{3840,2160}};
    for(unsigned j=0;j<sizeof sizes/sizeof sizes[0];j++){
        W=sizes[j][0];H=sizes[j][1];
        for(unsigned i=0;i<MV_COUNT;i++){moros_ui_draw(&u,W,H,&p);moros_ui_key(&u,MK_NEXT,W,H,0,0);}
    }
    assert(draws>100);
    W=640;H=480;
    moros_ui_key(&u,MK_NEXT,W,H,0,0);assert(u.view==MV_LIBRARY);
    moros_ui_char(&u,'a',W,H,0,0);assert(u.query_length==1);
    moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(u.status==MS_RUNTIME_UNAVAILABLE);
    int sent=0;moros_ui_key(&u,MK_ENTER,W,H,dispatch,&sent);assert(sent==1&&u.status==MS_REQUEST_ACCEPTED);
    moros_ui_char(&u,8,W,H,0,0);assert(!u.query_length);
    moros_ui_key(&u,MK_NEXT,W,H,0,0);moros_ui_key(&u,MK_NEXT,W,H,0,0);assert(u.view==MV_EMULATION);
    moros_ui_key(&u,MK_ENTER,W,H,dispatch,&sent);assert(sent==1&&u.status==MS_RUNTIME_UNAVAILABLE);
    moros_ui_key(&u,MK_NEXT,W,H,0,0);moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(u.density);
    assert(moros_ui_key(&u,MK_ESCAPE,W,H,0,0)==1);
    moros_ui_bind(&u,0,100);assert(!u.count);
    moros_catalog cat;moros_game rows[2];moros_fields fields[2];
    assert(moros_catalog_init(&cat,rows,fields,2));
    assert(moros_catalog_import_archive(&cat,"wii","Wii","/test.wbfs")==MC_ADDED);
    moros_ui_init(&u);moros_ui_bind_catalog(&u,&cat);
    moros_ui_draw(&u,640,480,&p);
    /* Actual favorite button position for 640x480 layout. */
    moros_ui_click(&u,640,480,410,400,0,0);
    assert(rows[0].favorite);
    assert(moros_catalog_import_archive(&cat,"apk","Android","/test.apk")==MC_ADDED);
    moros_ui_refresh_catalog(&u);
    W=2560;H=1440;moros_ui_draw(&u,W,H,&p);
    moros_ui_key(&u,MK_RIGHT,W,H,0,0);assert(u.selected==1);
    moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(u.launch_attempts==1&&u.launch_accepted==0);
    for(unsigned i=0;i<4;i++)moros_ui_key(&u,MK_NEXT,W,H,0,0);
    assert(u.view==MV_SETTINGS);
    /* At 2560x1440, expansive window starts at (180,130), content x=326. */
    int sx,sy,sw,sh;moros_ui_bounds(&u,W,H,&sx,&sy,&sw,&sh);
    moros_ui_click(&u,W,H,sx+166,sy+162,0,0);assert(u.columns==1);
    moros_ui_click(&u,W,H,sx+166,sy+212,0,0);assert(u.art==0);
    moros_ui_draw(&u,W,H,&p);
    moros_ui_click(&u,W,H,sx+166,sy+262,0,0);assert(!u.expansive);
    moros_ui_draw(&u,W,H,&p);
    moros_ui_key(&u,MK_NEXT,W,H,0,0);assert(u.view==MV_DOWNLOADS);
    moros_ui_draw(&u,W,H,&p);
    assert(moros_catalog_remove(&cat,1));
    assert(moros_catalog_remove(&cat,0));moros_ui_refresh_catalog(&u);assert(!u.count);
    W=640;H=480;moros_ui_init(&u);moros_ui_bind_catalog(&u,&cat);
    moros_ui_key(&u,MK_IMPORT,W,H,0,0);assert(u.modal==MM_IMPORT);
    moros_ui_draw(&u,W,H,&p);
    moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(u.modal_status==1&&!cat.count);
    moros_ui_key(&u,MK_ESCAPE,W,H,0,0);assert(!u.modal);
    const moros_import_entry candidates[]={{"fixture","Fixture","/test.wbfs"},{"second","Android","/test.apk"}};
    int allowed=0;moros_ui_bind_imports(&u,candidates,2,confirm_import,&allowed);
    moros_ui_key(&u,MK_IMPORT,W,H,0,0);
    moros_ui_key(&u,MK_DOWN,W,H,0,0);assert(u.import_selected==1);
    moros_ui_draw(&u,W,H,&p);
    moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(u.modal_status==2&&!cat.count);
    allowed=1;moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(!u.modal&&cat.count==1&&u.status==MS_IMPORT_OK);
    assert(cat.fields[0].platform==MP_ANDROID);
    moros_ui_key(&u,MK_DETAILS,W,H,0,0);assert(u.modal==MM_DETAILS);
    moros_ui_draw(&u,W,H,&p);
    moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(u.modal==MM_REMOVE&&cat.count==1);
    moros_ui_draw(&u,W,H,&p);
    moros_ui_key(&u,MK_ESCAPE,W,H,0,0);assert(!u.modal&&cat.count==1);
    moros_ui_key(&u,MK_DETAILS,W,H,0,0);moros_ui_key(&u,MK_ENTER,W,H,0,0);
    moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(!u.modal&&!cat.count&&u.status==MS_REMOVED);
    moros_ui_init(&u);u.view=MV_SETTINGS;
    moros_ui_key(&u,MK_IMPORT,W,H,0,0);assert(u.modal==MM_STUDIO);
    moros_ui_key(&u,MK_RIGHT,W,H,0,0);assert(u.palette==1&&u.density==1&&u.finish==1);
    moros_ui_draw(&u,W,H,&p);
    moros_ui_key(&u,MK_DOWN,W,H,0,0);moros_ui_key(&u,MK_RIGHT,W,H,0,0);
    assert(u.palette==2&&u.density==1&&u.finish==1);
    moros_ui_key(&u,MK_FAVORITE,W,H,0,0);
    moros_ui_key(&u,MK_IMPORT,W,H,0,0);assert(u.palette==2);
    assert(!moros_ui_request_close(&u)&&u.modal==MM_STUDIO_CONFIRM);
    moros_ui_draw(&u,W,H,&p);
    moros_ui_key(&u,MK_LEFT,W,H,0,0);assert(!u.modal&&u.palette==0&&u.density==0&&u.finish==0);
    moros_ui_key(&u,MK_IMPORT,W,H,0,0);
    for(unsigned i=0;i<8;i++){moros_ui_key(&u,MK_RIGHT,W,H,0,0);moros_ui_draw(&u,W,H,&p);}
    moros_ui_key(&u,MK_RIGHT,W,H,0,0);
    moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(!u.modal&&u.palette==1);
    moros_ui_key(&u,MK_DETAILS,W,H,0,0);assert(u.modal==MM_PROFILES);
    moros_ui_draw(&u,W,H,&p);
    moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(u.modal_status==1);
    moros_ui_key(&u,MK_FAVORITE,W,H,0,0);assert(u.modal==MM_PROFILE_NAME);
    moros_ui_draw(&u,W,H,&p);
    moros_ui_char(&u,'V',W,H,0,0);moros_ui_char(&u,'1',W,H,0,0);
    moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(u.modal==MM_PROFILES&&u.profiles.slot[0].used);
    moros_ui_key(&u,MK_ESCAPE,W,H,0,0);u.palette=5;
    moros_ui_key(&u,MK_DETAILS,W,H,0,0);moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(u.palette==1);
    moros_ui_key(&u,MK_IMPORT,W,H,0,0);assert(u.modal==MM_PROFILE_DELETE);
    moros_ui_draw(&u,W,H,&p);
    moros_ui_key(&u,MK_ESCAPE,W,H,0,0);assert(u.profiles.slot[0].used);
    moros_ui_key(&u,MK_IMPORT,W,H,0,0);moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(!u.profiles.slot[0].used);
    moros_ui_key(&u,MK_ESCAPE,W,H,0,0);
    moros_ui_key(&u,MK_FAVORITE,W,H,0,0);assert(u.modal==MM_ACCENT);
    moros_ui_key(&u,MK_LEFT,W,H,0,0);
    const char*hex="FF44AA";for(unsigned i=0;i<6;i++)moros_ui_char(&u,(unsigned char)hex[i],W,H,0,0);
    moros_ui_draw(&u,W,H,&p);
    moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(!u.modal&&u.accent==0x1ff44aau);
    moros_ui_key(&u,MK_DETAILS,W,H,0,0);moros_ui_key(&u,MK_FAVORITE,W,H,0,0);
    moros_ui_char(&u,'C',W,H,0,0);moros_ui_key(&u,MK_ENTER,W,H,0,0);
    assert(u.profiles.slot[0].appearance.accent==0x1ff44aau);
    moros_ui_key(&u,MK_ESCAPE,W,H,0,0);
    moros_ui_key(&u,MK_FAVORITE,W,H,0,0);moros_ui_key(&u,MK_FAVORITE,W,H,0,0);assert(!u.accent);
    moros_ui_key(&u,MK_DETAILS,W,H,0,0);moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(u.accent==0x1ff44aau);
    moros_ui_init(&u);u.view=MV_SETTINGS;
    moros_ui_key(&u,MK_UP,W,H,0,0);assert(u.modal==MM_CARD_SIZE);
    for(const char*s="352";*s;s++)moros_ui_char(&u,(unsigned char)*s,W,H,0,0);
    moros_ui_key(&u,MK_NEXT,W,H,0,0);
    for(const char*s="240";*s;s++)moros_ui_char(&u,(unsigned char)*s,W,H,0,0);
    moros_ui_draw(&u,W,H,&p);moros_ui_key(&u,MK_ENTER,W,H,0,0);
    assert(!u.modal&&u.card_width==352&&u.art_height==240);
    moros_ui_bind(&u,games,2);u.view=MV_LIBRARY;
    const unsigned widths[]={144,192,352,512,1024},heights[]={48,62,240,512,1024};
    for(unsigned j=0;j<sizeof sizes/sizeof sizes[0];j++){W=sizes[j][0];H=sizes[j][1];
        for(unsigned a=0;a<5;a++)for(unsigned b=0;b<5;b++){
            u.card_width=widths[a];u.art_height=heights[b];
            moros_ui_draw(&u,W,H,&p);
        }
    }
    moros_ui_init(&u);u.view=MV_SETTINGS;
    moros_ui_key(&u,MK_DOWN,W,H,0,0);assert(u.modal==MM_CONTROL_CENTER);
    moros_ui_key(&u,MK_RIGHT,W,H,0,0);assert(moros_choice(u.control_draft,MOPT_START_SHIFT,7)==1&&!u.controls);
    moros_ui_draw(&u,W,H,&p);
    for(unsigned i=0;i<8;i++){moros_ui_key(&u,MK_NEXT,W,H,0,0);moros_ui_draw(&u,W,H,&p);}
    moros_ui_key(&u,MK_ESCAPE,W,H,0,0);assert(u.modal==MM_CONTROL_CONFIRM);
    moros_ui_draw(&u,W,H,&p);moros_ui_key(&u,MK_LEFT,W,H,0,0);assert(!u.modal&&!u.controls);
    moros_ui_key(&u,MK_DOWN,W,H,0,0);for(unsigned i=0;i<5;i++)moros_ui_key(&u,MK_NEXT,W,H,0,0);
    moros_ui_key(&u,MK_DOWN,W,H,0,0);moros_ui_key(&u,MK_RIGHT,W,H,0,0);
    moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(u.controls&MOPT_BLOCK_LAUNCH);
    moros_ui_bind(&u,games,2);u.view=MV_LIBRARY;int previous=sent;
    moros_ui_key(&u,MK_ENTER,W,H,dispatch,&sent);assert(sent==previous&&u.status==MS_REQUEST_REJECTED);
    u.controls=MOPT_WRAP_NAV|MOPT_HIDE_SEARCH;u.selected=0;
    moros_ui_key(&u,MK_LEFT,W,H,0,0);assert(u.selected==1);
    moros_ui_char(&u,'A',W,H,0,0);assert(!u.query_length);
    for(unsigned j=0;j<sizeof sizes/sizeof sizes[0];j++){W=sizes[j][0];H=sizes[j][1];u.view=MV_SETTINGS;
        moros_ui_key(&u,MK_DOWN,W,H,0,0);
        for(unsigned i=0;i<8;i++){moros_ui_draw(&u,W,H,&p);moros_ui_key(&u,MK_NEXT,W,H,0,0);}
        moros_ui_key(&u,MK_ESCAPE,W,H,0,0);assert(!u.modal);
    }
    /* Every descriptor can change a draft; no committed option changes before Apply. */
    moros_ui_init(&u);u.view=MV_SETTINGS;
    moros_ui_key(&u,MK_DOWN,W,H,0,0);
    const unsigned counts[]={5,5,5,5,5,3,4,3};
    unsigned changed=0;
    for(unsigned group=0;group<8;group++){
        for(unsigned row=0;row<counts[group];row++){
            uint64_t before=u.control_draft;
            moros_ui_key(&u,MK_RIGHT,W,H,0,0);
            assert(before!=u.control_draft&&moros_controls_valid(u.control_draft)&&!u.controls);changed++;
            moros_ui_key(&u,MK_DOWN,W,H,0,0);
        }
        moros_ui_key(&u,MK_NEXT,W,H,0,0);
    }
    assert(changed==35);
    moros_ui_key(&u,MK_ENTER,W,H,0,0);assert(u.controls&&moros_controls_valid(u.controls));
    moros_ui_init(&u);u.view=MV_SETTINGS;W=2560;H=1440;
    moros_ui_bounds(&u,W,H,&sx,&sy,&sw,&sh);assert(sw<=1120&&sh<=620);
    moros_ui_key(&u,MK_DOWN,W,H,0,0);
    moros_ui_click(&u,W,H,sx+146+12+170+8,sy+90+34+8,0,0);assert(u.control_category==1);
    moros_ui_click(&u,W,H,sx+146+12+(sw-160-24)/2+10,sy+90+34+56+6+10,0,0);
    assert(u.control_row==1&&(u.control_draft&MOPT_HIDE_REMOTE));
    moros_ui_draw(&u,W,H,&p);
    /* True UHD layout uses physical coordinates, including three-column settings. */
    moros_ui_init(&u);moros_ui_bind(&u,games,2);W=3840;H=2160;
    moros_ui_bounds(&u,W,H,&sx,&sy,&sw,&sh);assert(sw==3200&&sh==1760);
    moros_ui_draw(&u,W,H,&p);
    u.view=MV_SETTINGS;moros_ui_bounds(&u,W,H,&sx,&sy,&sw,&sh);assert(sw==1480&&sh==760);
    moros_ui_key(&u,MK_DOWN,W,H,0,0);
    moros_ui_click(&u,W,H,sx+146+12+2*(sw-160-24)/3+12,sy+90+34+56+6+10,0,0);
    assert(u.control_row==2&&moros_choice(u.control_draft,MOPT_SOURCE_SHIFT,7)==1);
    moros_ui_draw(&u,W,H,&p);
    moros_ui_init(&u);moros_ui_bind(&u,games,2);
    moros_ui before=u;moros_damage_rect damage[2];
    moros_ui_key(&u,MK_RIGHT,W,H,0,0);
    assert(moros_ui_selection_damage(&before,&u,W,H,damage)==2);
    assert(damage[0].x!=damage[1].x&&damage[0].w>0&&damage[1].h>0);
    u.status=MS_REQUEST_REJECTED;assert(!moros_ui_selection_damage(&before,&u,W,H,damage));
    u.status=MS_IDLE;u.palette=1;assert(!moros_ui_selection_damage(&before,&u,W,H,damage));
}
