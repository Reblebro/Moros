#include "moros_ui.h"
#define BG 0x080b17u
#define PANEL 0x151b30u
#define EDGE 0x3d456bu
#define ACTIVE 0x302958u
#define INK 0xeef2ffu
#define DIM 0x9caac9u
#define ACCENT 0x80d9e9u
#define MAX_ROWS 12
#define MAX_CARDS 48
typedef struct {int x,y,w,h,bx,bw,ry,rh,rows,cols,cw;} layout;
static int min(int a,int b){return a<b?a:b;}
static layout measure(int w,int h,const moros_ui*u){
    layout l;
    l.w=min(u->expansive?2200:1360,w-32);l.h=min(u->expansive?1180:860,h-96);
    l.x=(w-l.w)/2;l.y=(h-l.h)/2;
    l.bx=l.x+146;l.bw=l.w-160;l.ry=l.y+124;
    int fit=min(4,l.bw/230);if(fit<1)fit=1;
    l.cols=u->density?1:(u->columns?min((int)u->columns,fit):fit);
    l.cw=l.bw/l.cols;l.rh=u->density?36:124;
    l.rows=min(MAX_ROWS,(l.y+l.h-70-l.ry)/l.rh);if(l.rows<1)l.rows=1;
    return l;
}
static size_t page_capacity(layout l){return (size_t)l.rows*(size_t)l.cols;}
static void bump(moros_ui*u){u->revision++;}
static void reset_selection(moros_ui*u){u->selected=0;u->status=MS_IDLE;}
void moros_ui_init(moros_ui*u){
    if(!u)return;
    u->imports=0;u->import_count=0;u->import_selected=0;u->detail_index=0;u->modal=MM_NONE;u->modal_status=0;u->import_confirm=0;u->import_ctx=0;
    u->catalog=0;u->games=0;u->count=0;u->selected=0;u->view=MV_HOME;u->filter=MOROS_ALL;
    u->revision=1;u->density=0;u->columns=0;u->art=1;u->expansive=1;u->launch_attempts=0;u->launch_accepted=0;u->pref_status=MPS_VOLATILE;u->pref_storage=0;u->pref_generation=0;u->library_generation=0;u->library_storage=0;u->library_status=MPS_VOLATILE;u->status=MS_IDLE;u->source=-1;u->query_length=0;
    for(unsigned i=0;i<sizeof u->query;i++)u->query[i]=0;
}
static void preference_changed(moros_ui*u){
    u->pref_status=u->pref_storage?MPS_DIRTY:MPS_VOLATILE;
    bump(u);
}
void moros_ui_load_preferences(moros_ui*u,const moros_pref_io*io){
    if(!u||!io)return;
    moros_preferences pref;uint64_t gen=0;
    int result=moros_prefs_load(io,&pref,&gen);
    u->pref_storage=result>=0;u->pref_status=result<0?MPS_ERROR:result?MPS_SAVED:MPS_READY;
    if(result==1){u->density=pref.density;u->columns=pref.columns;u->art=pref.art;u->expansive=pref.expansive;u->pref_generation=gen;}
    bump(u);
}
void moros_ui_save_preferences(moros_ui*u,const moros_pref_io*io){
    if(!u||!io||!u->pref_storage)return;
    moros_preferences pref={u->density,u->columns,u->art,u->expansive};
    uint64_t gen=0;
    if(moros_prefs_save(io,&pref,&gen)==1){u->pref_generation=gen;u->pref_status=MPS_SAVED;}
    else u->pref_status=MPS_ERROR;
    bump(u);
}
void moros_ui_bind(moros_ui*u,const moros_game*g,size_t n){
    if(!u)return;
    u->catalog=0;u->games=g;u->count=g?n:0;reset_selection(u);bump(u);
}
void moros_ui_refresh_catalog(moros_ui*u){
    if(!u||!u->catalog)return;
    u->games=u->catalog->games;u->count=u->catalog->count;u->modal=MM_NONE;reset_selection(u);bump(u);
}
void moros_ui_bind_catalog(moros_ui*u,moros_catalog*c){
    if(!u)return;
    if(!c){moros_ui_bind(u,0,0);return;}
    u->catalog=c;moros_ui_refresh_catalog(u);
}
void moros_ui_library_state(moros_ui*u,unsigned storage,unsigned status,uint64_t generation){
    if(!u)return;
    u->library_storage=storage;u->library_status=status;u->library_generation=generation;bump(u);
}
void moros_ui_bind_imports(moros_ui*u,const moros_import_entry*entries,size_t count,moros_import_confirm confirm,void*ctx){
    if(!u)return;
    u->imports=entries;u->import_count=entries&&confirm?count:0;u->import_confirm=confirm;u->import_ctx=ctx;u->import_selected=0;u->modal_status=0;bump(u);
}
static size_t collect(const moros_ui*u,size_t offset,size_t*out,size_t cap,size_t*total){
    moros_query q={(enum moros_filter)u->filter,u->source,u->query};
    if(u->view!=MV_EMULATION)return moros_page(u->games,u->count,q,offset,out,cap,total);
    size_t n=0,k=0;
    for(size_t i=0;i<u->count;i++){
        if(u->games[i].runtime!=MOROS_EMULATION)continue;
        size_t one=0;
        moros_page(u->games+i,1,q,0,0,0,&one);
        if(!one)continue;
        if(n>=offset&&k<cap)out[k++]=i;
        n++;
    }
    if(total)*total=n;
    return k;
}
static int catalog_view(const moros_ui*u){return u->view==MV_HOME||u->view==MV_LIBRARY||u->view==MV_EMULATION;}
static void set_view(moros_ui*u,unsigned v){
    u->modal=MM_NONE;u->view=v%MV_COUNT;u->source=-1;u->filter=MOROS_ALL;u->query_length=0;u->query[0]=0;
    reset_selection(u);bump(u);
}
static void favorite(moros_ui*u){
    size_t index;
    if(u->catalog&&collect(u,u->selected,&index,1,0)&&moros_catalog_favorite(u->catalog,index)){
        size_t total=0;collect(u,0,0,0,&total);
        if(u->selected>=total)u->selected=total?total-1:0;
        u->library_status=u->library_storage?MPS_DIRTY:MPS_VOLATILE;
        u->status=MS_IDLE;bump(u);
    }
}
static void changed_library(moros_ui*u){
    u->library_status=u->library_storage?MPS_DIRTY:MPS_VOLATILE;
}
static void close_modal(moros_ui*u){u->modal=MM_NONE;u->modal_status=0;bump(u);}
static void open_import(moros_ui*u){
    u->modal=MM_IMPORT;u->modal_status=0;u->import_selected=0;bump(u);
}
static void open_details(moros_ui*u){
    size_t index;
    if(!collect(u,u->selected,&index,1,0)){u->status=MS_NO_GAME;bump(u);return;}
    u->detail_index=index;u->modal=MM_DETAILS;u->modal_status=0;bump(u);
}
static void import_selected(moros_ui*u){
    if(!u->catalog||!u->import_confirm||u->import_selected>=u->import_count){u->modal_status=1;bump(u);return;}
    const moros_import_entry*e=u->imports+u->import_selected;
    if(!e->id||!e->title||moros_archive_platform(e->path)==MP_OTHER||!u->import_confirm(u->import_ctx,e)){
        u->modal_status=2;bump(u);return;
    }
    int result=moros_catalog_import_archive(u->catalog,e->id,e->title,e->path);
    if(result!=MC_ADDED&&result!=MC_UPDATED){u->modal_status=result==MC_FULL?3:2;bump(u);return;}
    moros_ui_refresh_catalog(u);changed_library(u);
    u->source=-1;u->filter=MOROS_ALL;u->query_length=0;u->query[0]=0;
    u->status=MS_IMPORT_OK;bump(u);
}
static void modal_enter(moros_ui*u){
    if(u->modal==MM_IMPORT){import_selected(u);return;}
    if(u->modal==MM_DETAILS&&u->catalog&&u->detail_index<u->count){u->modal=MM_REMOVE;bump(u);return;}
    if(u->modal==MM_REMOVE&&u->catalog&&u->detail_index<u->count){
        if(moros_catalog_remove(u->catalog,u->detail_index)){
            moros_ui_refresh_catalog(u);changed_library(u);u->status=MS_REMOVED;bump(u);return;
        }
    }
}
static void activate(moros_ui*u,moros_dispatch send,void*ctx){
    size_t index,total=0;
    if(!collect(u,u->selected,&index,1,&total)){u->status=MS_NO_GAME;bump(u);return;}
    moros_launch_request req;
    const moros_game*g=u->games+index;
    u->launch_attempts++;
    if(!send||!moros_plan_launch(g,&req))u->status=MS_RUNTIME_UNAVAILABLE;
    else {u->status=send(ctx,g,&req)?MS_REQUEST_ACCEPTED:MS_REQUEST_REJECTED;if(u->status==MS_REQUEST_ACCEPTED)u->launch_accepted++;}
    bump(u);
}
int moros_ui_key(moros_ui*u,enum moros_key key,int w,int h,moros_dispatch send,void*ctx){
    if(!u)return 0;
    if(u->modal!=MM_NONE){
        if(key==MK_ESCAPE){close_modal(u);return 0;}
        if(key==MK_ENTER){modal_enter(u);return 0;}
        if(u->modal==MM_IMPORT&&u->import_count){
            size_t before=u->import_selected;
            if(key==MK_UP&&before)u->import_selected--;
            if(key==MK_DOWN&&before<u->import_count-1)u->import_selected++;
            if(u->import_selected!=before){u->modal_status=0;bump(u);}
        }
        return 0;
    }
    if(key==MK_ESCAPE)return 1;
    if(key==MK_NEXT||key==MK_PREV){set_view(u,(u->view+MV_COUNT+(key==MK_NEXT?1u:MV_COUNT-1u))%MV_COUNT);return 0;}
    if(u->view==MV_SETTINGS&&(key==MK_ENTER||key==MK_LEFT||key==MK_RIGHT)){
        u->density=!u->density;preference_changed(u);return 0;
    }
    if(!catalog_view(u))return 0;
    if(key==MK_ENTER){activate(u,send,ctx);return 0;}
    if(key==MK_FAVORITE){favorite(u);return 0;}
    if(key==MK_IMPORT){open_import(u);return 0;}
    if(key==MK_DETAILS){open_details(u);return 0;}
    size_t total=0;collect(u,0,0,0,&total);
    if(!total)return 0;
    if(u->selected>=total)u->selected=total-1;
    size_t step=(size_t)measure(w,h,u).cols;
    if(key==MK_UP)u->selected=u->selected>=step?u->selected-step:0;
    else if(key==MK_DOWN)u->selected=total-1-u->selected<step?total-1:u->selected+step;
    else if(key==MK_LEFT)u->selected=u->selected?u->selected-1:0;
    else if(key==MK_RIGHT)u->selected=u->selected<total-1?u->selected+1:total-1;
    else return 0;
    u->status=MS_IDLE;bump(u);return 0;
}
void moros_ui_char(moros_ui*u,unsigned char c,int w,int h,moros_dispatch send,void*ctx){
    if(!u)return;
    if(c=='\n'){moros_ui_key(u,MK_ENTER,w,h,send,ctx);return;}
    if(u->modal!=MM_NONE||!catalog_view(u))return;
    if(c==8){if(!u->query_length)return;u->query_length--;}
    else if(c>=32&&c<=126&&u->query_length<sizeof u->query-1){u->query[u->query_length++]=(char)c;}
    else return;
    u->query[u->query_length]=0;reset_selection(u);bump(u);
}
static int hit(int x,int y,int a,int b,int w,int h){return x>=a&&x<a+w&&y>=b&&y<b+h;}
int moros_ui_click(moros_ui*u,int w,int h,int x,int y,moros_dispatch send,void*ctx){
    if(!u)return 0;
    layout l=measure(w,h,u);
    if(u->modal!=MM_NONE){
        int mx=l.bx,my=l.y+90,mw=l.bw,mh=l.h-104;
        if(hit(x,y,mx+mw-84,my+mh-40,72,28)){close_modal(u);return 0;}
        if(hit(x,y,mx+12,my+mh-40,120,28)){modal_enter(u);return 0;}
        if(u->modal==MM_IMPORT&&u->import_count){
            size_t first=u->import_selected/5*5;
            if(hit(x,y,mx+12,my+42,mw-24,5*29)){
                size_t index=first+(size_t)((y-my-42)/29);
                if(index<u->import_count){u->import_selected=index;u->modal_status=0;bump(u);}
            }
        }
        return 0;
    }
    if(hit(x,y,l.x+l.w-38,l.y+8,30,30))return 1;
    for(unsigned i=0;i<MV_COUNT;i++)if(hit(x,y,l.x+10,l.y+74+(int)i*43,120,35)){set_view(u,i);return 0;}
    if(u->view==MV_SETTINGS){
        if(hit(x,y,l.bx,l.y+100,180,34))u->density=!u->density;
        else if(hit(x,y,l.bx,l.y+150,180,34))u->columns=(u->columns+1)%5;
        else if(hit(x,y,l.bx,l.y+200,180,34))u->art=!u->art;
        else if(hit(x,y,l.bx,l.y+250,180,34))u->expansive=!u->expansive;
        else return 0;
        reset_selection(u);preference_changed(u);return 0;
    }
    if(!catalog_view(u))return 0;
    if(hit(x,y,l.x+10,l.y+l.h-48,120,26)){open_import(u);return 0;}
    if(hit(x,y,l.x+l.w-288,l.y+l.h-44,66,30)){open_details(u);return 0;}
    if(hit(x,y,l.bx,l.y+82,100,28)){u->filter=(u->filter+1)%4;reset_selection(u);bump(u);return 0;}
    if(hit(x,y,l.bx+106,l.y+82,118,28)){u->source=u->source==MOROS_LOCAL?-1:u->source+1;reset_selection(u);bump(u);return 0;}
    if(u->catalog&&hit(x,y,l.x+l.w-216,l.y+l.h-44,66,30)){favorite(u);return 0;}
    if(hit(x,y,l.x+l.w-144,l.y+l.h-44,128,30)){activate(u,send,ctx);return 0;}
    size_t capacity=page_capacity(l),total=0;collect(u,0,0,0,&total);
    size_t selected=u->selected<total?u->selected:0,start=selected/capacity*capacity;
    if(hit(x,y,l.bx,l.y+l.h-44,50,30)){
        if(start){u->selected=start-capacity;u->status=MS_IDLE;bump(u);}return 0;
    }
    if(hit(x,y,l.bx+56,l.y+l.h-44,50,30)){
        if(total-start>capacity){u->selected=start+capacity;u->status=MS_IDLE;bump(u);}return 0;
    }
    if(hit(x,y,l.bx,l.ry,l.cw*l.cols,l.rows*l.rh)){
        size_t row=(size_t)((y-l.ry)/l.rh),col=(size_t)((x-l.bx)/l.cw);
        size_t index=start+row*(size_t)l.cols+col;
        if(index<total){u->selected=index;u->status=MS_IDLE;bump(u);}
    }
    return 0;
}
static const char*const views[MV_COUNT]={"HOME","LIBRARY","ACCOUNTS","EMULATION","SETTINGS","DOWNLOADS"};
static const char*const sources[]={"STEAM","HEROIC","GOG GALAXY","ROCKSTAR","LOCAL"};
static const char*const filters[]={"ALL","INSTALLED","FAVORITES","REMOTE"};
static const char*const status[]={"","SELECT A GAME","RUNTIME NOT AVAILABLE","REQUEST REJECTED","REQUEST ACCEPTED","GAME METADATA IMPORTED","IMPORT FAILED","REMOVED FROM LIBRARY"};
static void rounded(const moros_painter*p,int x,int y,int w,int h,uint32_t c){
    if(w<8||h<8){if(w>0&&h>0)p->rect(x,y,w,h,c);return;}
    p->rect(x+3,y,w-6,1,c);p->rect(x+1,y+1,w-2,2,c);
    p->rect(x,y+3,w,h-6,c);p->rect(x+1,y+h-3,w-2,2,c);p->rect(x+3,y+h-1,w-6,1,c);
}
static void textfit(const moros_painter*p,int x,int y,const char*s,int scale,int width,uint32_t color){
    char b[97];unsigned n=0;int max=width/(6*scale);
    if(max<0)max=0;
    if(max>96)max=96;
    if(!s)s="";
    for(;n<(unsigned)max&&s[n];n++){unsigned char c=(unsigned char)s[n];b[n]=(char)(c>='a'&&c<='z'?c-32:(c>=32&&c<=126?c:' '));}
    b[n]=0;p->text(x,y,b,scale,color);
}
static void num(const moros_painter*p,int x,int y,size_t n,uint32_t color){
    char b[24];unsigned i=0;
    do{b[i++]=(char)('0'+n%10);n/=10;}while(n&&i<sizeof b-1);
    for(unsigned j=0;j<i/2;j++){char t=b[j];b[j]=b[i-j-1];b[i-j-1]=t;}b[i]=0;
    p->text(x,y,b,1,color);
}
static void button(const moros_painter*p,int x,int y,int w,int h,const char*s,int selected){
    rounded(p,x,y,w,h,selected?ACTIVE:PANEL);
    p->rect(x+4,y+3,w-8,1,selected?ACCENT:EDGE);
    textfit(p,x+9,y+(h-7)/2,s,1,w-16,selected?INK:DIM);
}
static uint32_t hash_id(const char*s){
    uint32_t v=2166136261u;if(s)for(;*s;s++){v^=(unsigned char)*s;v*=16777619u;}return v;
}
static uint32_t mix(uint32_t a,uint32_t b,unsigned t){
    uint32_t out=0;
    for(unsigned shift=0;shift<=16;shift+=8){
        unsigned v=((a>>shift)&255u)*(255u-t)+((b>>shift)&255u)*t;
        out|=(v/255u)<<shift;
    }return out;
}
static void cosmic(const moros_painter*p,int x,int y,int w,int h,uint32_t seed){
    const uint32_t palette[]={0x55417e,0x24536e,0x663b6b,0x2e6659};
    uint32_t color=palette[seed%4u];
    if(w<20||h<16)return;
    for(int j=0;j<h;j++){
        unsigned t=(unsigned)(j<h/2?j:h-j)*110u/(unsigned)(h/2);
        p->rect(x,y+j,w,1,mix(0x0d1123,color,t));
    }
    for(unsigned i=0;i<30;i++){
        seed=seed*1664525u+1013904223u;int sx=(int)(seed%(unsigned)w);
        seed=seed*1664525u+1013904223u;int sy=(int)(seed%(unsigned)h);
        p->rect(x+sx,y+sy,1,1,i%6?0x7586b0:0xd7e3ff);
    }
    int r=min(h/3,w/5),cx=x+w-r-12,cy=y+h/2;
    if(r<5||cx-r<x)return;
    for(int dy=-r;dy<=r;dy++){
        int half=r;while(half*half+dy*dy>r*r)half--;
        unsigned shade=(unsigned)(dy+r)*150u/(unsigned)(2*r);
        p->rect(cx-half,cy+dy,half*2+1,1,mix(color,0x14172c,shade));
    }
    for(int dx=-r-6;dx<=r+6;dx++){
        int px=cx+dx,py=cy-dx/3;
        if(px>=x&&px<x+w&&py>=y&&py<y+h)p->rect(px,py,1,1,0x80d9e9);
    }
}
static void draw_modal(const moros_ui*u,layout l,const moros_painter*p){
    int x=l.bx,y=l.y+90,w=l.bw,h=l.h-104;
    rounded(p,x,y,w,h,EDGE);rounded(p,x+1,y+1,w-2,h-2,BG);
    p->text(x+12,y+12,u->modal==MM_IMPORT?"IMPORT LOCAL GAME":u->modal==MM_REMOVE?"REMOVE FROM LIBRARY":"GAME DETAILS",2,INK);
    if(u->modal==MM_IMPORT){
        if(!u->import_confirm)textfit(p,x+12,y+48,"NATIVE FILE SERVICE NOT CONNECTED",1,w-24,ACCENT);
        else if(!u->import_count)textfit(p,x+12,y+48,"NO SUPPORTED FILES SELECTED BY PROVIDER",1,w-24,DIM);
        size_t first=u->import_selected/5*5;
        for(size_t i=first;i<u->import_count&&i-first<5;i++){
            const moros_import_entry*e=u->imports+i;int py=y+42+(int)(i-first)*29;
            rounded(p,x+12,py,w-24,26,i==u->import_selected?ACTIVE:PANEL);
            textfit(p,x+20,py+4,e->title,1,w-40,INK);
            textfit(p,x+20,py+15,moros_platform_name(moros_archive_platform(e->path)),1,w-40,DIM);
        }
        const char*messages[]={"UP / DOWN SELECT FILE / ENTER IMPORT","FILE SERVICE OR CATALOG NOT AVAILABLE","FILE NOT VERIFIED OR FORMAT UNSUPPORTED","LIBRARY CAPACITY REACHED"};
        textfit(p,x+12,y+h-60,messages[u->modal_status],1,w-24,ACCENT);
        button(p,x+12,y+h-40,120,28,"IMPORT",u->import_count&&u->catalog);
    }else if(u->detail_index<u->count){
        const moros_game*g=u->games+u->detail_index;
        textfit(p,x+12,y+50,g->title,2,w-24,INK);
        if(u->modal==MM_REMOVE){
            textfit(p,x+12,y+84,"REMOVE THIS METADATA RECORD?",1,w-24,ACCENT);
            textfit(p,x+12,y+103,"NO GAME FILE WILL BE DELETED",1,w-24,DIM);
            textfit(p,x+12,y+122,"ENTER CONFIRMS / ESC CANCELS",1,w-24,DIM);
            button(p,x+12,y+h-40,120,28,"CONFIRM REMOVE",1);
        }else{
            textfit(p,x+12,y+84,g->source>=MOROS_STEAM&&g->source<=MOROS_LOCAL?sources[g->source]:"UNKNOWN",1,w-24,DIM);
            textfit(p,x+12,y+102,u->catalog?moros_platform_name(u->catalog->fields[u->detail_index].platform):"PLATFORM UNKNOWN",1,w-24,ACCENT);
            textfit(p,x+12,y+120,g->favorite?"FAVORITE":"NOT FAVORITED",1,w-24,DIM);
            textfit(p,x+12,y+138,g->installed?"LOCAL FILE HINT / NOT VERIFIED":"REMOTE RECORD",1,w-24,DIM);
            textfit(p,x+12,y+156,g->path,1,w-24,INK);
            if(u->catalog)button(p,x+12,y+h-40,120,28,"REMOVE RECORD",0);
        }
    }
    button(p,x+w-84,y+h-40,72,28,"CLOSE",0);
}
void moros_ui_draw(const moros_ui*u,int w,int h,const moros_painter*p){
    if(!u||!p||!p->rect||!p->text||w<640||h<480)return;
    layout l=measure(w,h,u);
    rounded(p,l.x,l.y,l.w,l.h,EDGE);rounded(p,l.x+1,l.y+1,l.w-2,l.h-2,BG);
    cosmic(p,l.x+6,l.y+4,l.w-12,56,0x4d4f524fu);
    p->text(l.x+17,l.y+13,"MOROS",3,INK);p->text(l.x+17,l.y+39,"OMNIVARETH GAME HUB",1,ACCENT);
    button(p,l.x+l.w-38,l.y+8,30,30,"X",0);
    rounded(p,l.x+8,l.y+64,126,l.h-72,PANEL);
    for(unsigned i=0;i<MV_COUNT;i++){
        int y=l.y+74+(int)i*43;
        if(u->view==i){rounded(p,l.x+10,y,120,35,ACTIVE);p->rect(l.x+12,y+6,3,23,ACCENT);}
        textfit(p,l.x+23,y+14,views[i],1,100,u->view==i?INK:DIM);
    }
    if(catalog_view(u))button(p,l.x+10,l.y+l.h-48,120,26,"IMPORT F10",0);
    else p->text(l.x+18,l.y+l.h-34,"NATIVE PREVIEW",1,DIM);
    p->text(l.bx,l.y+64,views[u->view],2,INK);
    if(u->modal!=MM_NONE){draw_modal(u,l,p);return;}
    if(u->view==MV_ACCOUNTS){
        for(unsigned i=0;i<4;i++){
            int y=l.y+93+(int)i*44;
            rounded(p,l.bx,y,l.bw,36,PANEL);
            p->text(l.bx+12,y+8,sources[i],1,INK);
            p->text(l.bx+12,y+21,"ACCOUNT SERVICE NOT CONNECTED",1,DIM);
            size_t count=0;for(size_t j=0;j<u->count;j++)if(u->games[j].source==(enum moros_source)i)count++;
            num(p,l.bx+l.bw-66,y+8,count,ACCENT);
        }
        p->text(l.bx,l.y+l.h-34,"NO CREDENTIALS COLLECTED",1,ACCENT);return;
    }
    if(u->view==MV_SETTINGS){
        p->text(l.bx,l.y+88,"LIBRARY DENSITY",1,DIM);
        button(p,l.bx,l.y+100,180,34,u->density?"COMPACT":"COMFORTABLE",1);
        const char*cols[]={"AUTO COLUMNS","ONE COLUMN","TWO COLUMNS","THREE COLUMNS","FOUR COLUMNS"};
        button(p,l.bx,l.y+150,180,34,cols[u->columns],1);
        textfit(p,l.bx+192,l.y+163,"RESPONSIVE CARD GRID",1,l.bw-196,DIM);
        button(p,l.bx,l.y+200,180,34,u->art?"SPACE ART ON":"SPACE ART OFF",1);
        button(p,l.bx,l.y+250,180,34,u->expansive?"EXPANSIVE WINDOW":"COMPACT WINDOW",1);
        const char*pref_state[]={"SESSION ONLY / STORAGE UNAVAILABLE","F2 SAVE PREFERENCES","UNSAVED / F2 SAVE","PREFERENCES SAVED","PREFERENCE STORAGE ERROR"};
        textfit(p,l.bx,l.y+l.h-34,pref_state[u->pref_status],1,l.bw,ACCENT);return;
    }
    if(u->view==MV_DOWNLOADS){
        rounded(p,l.bx,l.y+94,l.bw,104,PANEL);
        p->text(l.bx+12,l.y+108,"SESSION LAUNCH REQUESTS",1,DIM);
        num(p,l.bx+12,l.y+130,u->launch_attempts,INK);
        p->text(l.bx+12,l.y+151,"ACCEPTED BY RUNTIME",1,DIM);
        num(p,l.bx+12,l.y+173,u->launch_accepted,ACCENT);
        textfit(p,l.bx,l.y+220,"DOWNLOAD SERVICE NOT AVAILABLE",1,l.bw,ACCENT);
        textfit(p,l.bx,l.y+238,"NO DOWNLOAD OR GAME EXECUTION IS SIMULATED",1,l.bw,DIM);return;
    }
    button(p,l.bx,l.y+82,100,28,filters[u->filter],u->filter!=MOROS_ALL);
    button(p,l.bx+106,l.y+82,118,28,u->source<0?"ALL SOURCES":sources[u->source],u->source>=0);
    p->text(l.bx+234,l.y+85,"SEARCH:",1,DIM);
    textfit(p,l.bx+234,l.y+97,u->query,1,l.bw-238,INK);
    size_t total=0,indices[MAX_CARDS],capacity=page_capacity(l);
    collect(u,0,0,0,&total);
    size_t selected=u->selected<total?u->selected:0,start=selected/capacity*capacity;
    size_t n=collect(u,start,indices,capacity,0);
    if(!n){
        int hero_h=min(122,l.h-194);
        if(u->art)cosmic(p,l.bx,l.ry,l.bw,hero_h,0x4d4f524fu);
        else rounded(p,l.bx,l.ry,l.bw,hero_h,PANEL);
        textfit(p,l.bx+12,l.ry+18,u->query_length?"NO MATCHES":"YOUR ORBIT IS CLEAR",2,l.bw-24,INK);
        textfit(p,l.bx+12,l.ry+44,u->view==MV_EMULATION?"EMULATION SERVICE NOT CONNECTED":"WAITING FOR A LIBRARY PROVIDER",1,l.bw-24,DIM);
        textfit(p,l.bx+12,l.ry+60,"NO RECORDS TO DISPLAY",1,l.bw-24,DIM);
        if(!u->query_length&&u->view!=MV_EMULATION)textfit(p,l.bx+12,l.ry+80,"ACCOUNTS / LOCAL GAMES / EMULATION",1,l.bw-24,ACCENT);
    }
    for(size_t i=0;i<n;i++){
        const moros_game*g=u->games+indices[i];
        int x=l.bx+(int)(i%(size_t)l.cols)*l.cw,y=l.ry+(int)(i/(size_t)l.cols)*l.rh;
        int cw=l.cw-6,ch=l.rh-6,sel=start+i==selected;
        rounded(p,x,y,cw,ch,sel?ACTIVE:PANEL);
        p->rect(x+4,y+4,3,ch-8,sel?ACCENT:EDGE);
        const char*source=g->source>=MOROS_STEAM&&g->source<=MOROS_LOCAL?sources[g->source]:"UNKNOWN";
        if(!u->density){
            if(u->art)cosmic(p,x+9,y+4,cw-15,62,hash_id(g->id));
            else rounded(p,x+9,y+4,cw-15,62,0x202840);
            textfit(p,x+15,y+12,source,1,cw-30,INK);
            textfit(p,x+13,y+74,g->title,1,cw-34,INK);
            textfit(p,x+13,y+91,u->catalog?moros_platform_name(u->catalog->fields[indices[i]].platform):source,1,cw-86,DIM);
            textfit(p,x+cw-65,y+91,g->installed?"LOCAL":"REMOTE",1,58,ACCENT);
        }else{
            textfit(p,x+13,y+6,g->title,1,cw-150,INK);
            textfit(p,x+13,y+18,source,1,cw-150,DIM);
            textfit(p,x+cw-112,y+8,g->installed?"LOCAL":"REMOTE",1,72,ACCENT);
        }
        if(g->favorite)p->text(x+cw-18,y+8,"F",1,ACCENT);
    }
    if(u->status!=MS_IDLE)textfit(p,l.bx,l.y+l.h-64,status[u->status],1,l.bw,ACCENT);
    else if(n){const char*state[]={"SESSION LIBRARY","F2 SAVE LIBRARY","UNSAVED LIBRARY / F2 SAVE","LIBRARY SAVED","LIBRARY STORAGE ERROR"};textfit(p,l.bx,l.y+l.h-64,state[u->library_status],1,l.bw,ACCENT);}
    button(p,l.bx,l.y+l.h-44,50,30,"PREV",0);button(p,l.bx+56,l.y+l.h-44,50,30,"NEXT",0);
    num(p,l.bx+116,l.y+l.h-35,total,DIM);
    textfit(p,l.bx+116,l.y+l.h-22,"MATCHES",1,l.bw-394,DIM);
    button(p,l.x+l.w-288,l.y+l.h-44,66,30,"DETAILS",n>0);
    if(u->catalog)button(p,l.x+l.w-216,l.y+l.h-44,66,30,"FAVORITE",0);
    button(p,l.x+l.w-144,l.y+l.h-44,128,30,"LAUNCH",n>0);
}
