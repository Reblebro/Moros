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
int main(void){
    moros_ui u;moros_ui_init(&u);
    const moros_game games[]={{"a","Alpha","", "42",MOROS_STEAM,MOROS_STEAM_CLIENT,1,0},{"b","Beta","",0,MOROS_LOCAL,MOROS_EMULATION,1,1}};
    moros_ui_bind(&u,games,2);
    moros_painter p={rect,text};
    const int sizes[][2]={{640,480},{1280,800},{2560,1440}};
    for(unsigned j=0;j<3;j++){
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
}
