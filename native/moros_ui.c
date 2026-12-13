#include "moros_ui.h"
typedef struct {uint32_t bg,panel,edge,active,ink,dim,accent;unsigned square,large;uint32_t accent_text;} moros_style;
static const moros_style palettes[8]={
 {0x080b17,0x151b30,0x3d456b,0x302958,0xeef2ff,0x9caac9,0x80d9e9,0,0,0},
 {0x101010,0x171717,0x2b2b2b,0x333333,0xe5e5e5,0xb3b3b3,0xbdbdbd,0,0,0},
 {0x030305,0x09090d,0x171721,0x252533,0xd8d8e1,0x9a9aac,0xaaaac4,0,0,0},
 {0x071a20,0x123039,0x225760,0x20504f,0xe1f9f5,0xa3c9c6,0x69d9ca,0,0,0},
 {0x0b1728,0x14273e,0x284869,0x24496d,0xdceaff,0x9db9dd,0x7bade6,0,0,0},
 {0xedeae3,0xfaf7f0,0xdad5cb,0xddd4c5,0x25282d,0x615a50,0x72542e,0,0,0},
 {0x1c1210,0x2e1d18,0x653b28,0x503122,0xffe8d5,0xc8a998,0xe3a46f,0,0,0},
 {0x121419,0x20232a,0x404650,0x343944,0xf4f5f6,0xb1b7c1,0x939ba7,0,0,0}
};
#define BG (theme->bg)
#define PANEL (theme->panel)
#define EDGE (theme->edge)
#define ACTIVE (theme->active)
#define INK (theme->ink)
#define DIM (theme->dim)
#define ACCENT (theme->accent)
#define ACCENT_TEXT (theme->accent_text)
static const char*const preset_names[]={"COSMIC","BARE BONES","VOID","AURORA","BLUEPRINT","PORCELAIN","EMBER","MONOLITH"};
static const moros_preferences presets[8]={
 {0,0,1,1,0,0,0,0,0,0},{1,1,0,0,1,1,0,0,0,0},{1,1,0,1,2,0,0,0,0,0},
 {0,3,1,1,3,0,0,0,0,0},{0,4,0,1,4,1,0,0,0,0},{0,2,0,1,5,0,1,0,0,0},
 {0,2,1,0,6,0,1,0,0,0},{1,1,0,1,7,1,1,0,0,0}
};
static const char*const chunk_names[]={"ENTIRE MOROS","PALETTE","CARD LAYOUT","ARTWORK","WINDOW","SURFACE","TYPOGRAPHY"};
static moros_preferences current(const moros_ui*u){
    moros_preferences p={u->density,u->columns,u->art,u->expansive,u->palette,u->finish,u->type,u->accent,u->card_width,u->art_height};return p;
}
static void assign(moros_ui*u,moros_preferences p){
    u->density=p.density;u->columns=p.columns;u->art=p.art;u->expansive=p.expansive;
    u->palette=p.palette;u->finish=p.finish;u->type=p.type;u->accent=p.accent;u->card_width=p.card_width;u->art_height=p.art_height;
}
static int equal(moros_preferences a,moros_preferences b){
    return a.density==b.density&&a.columns==b.columns&&a.art==b.art&&a.expansive==b.expansive&&a.palette==b.palette&&a.finish==b.finish&&a.type==b.type&&a.accent==b.accent&&a.card_width==b.card_width&&a.art_height==b.art_height;
}
static int chunk_equal(moros_preferences a,moros_preferences b,unsigned n){
    switch(n){case 1:return a.palette==b.palette&&a.accent==b.accent;case 2:return a.density==b.density&&a.columns==b.columns&&a.card_width==b.card_width&&a.art_height==b.art_height;case 3:return a.art==b.art;case 4:return a.expansive==b.expansive;case 5:return a.finish==b.finish;case 6:return a.type==b.type;default:return equal(a,b);}
}
static void chunk_apply(moros_ui*u,unsigned n,unsigned preset){
    moros_preferences p=current(u),s=presets[preset%8];
    switch(n){case 1:p.palette=s.palette;p.accent=s.accent;break;case 2:p.density=s.density;p.columns=s.columns;p.card_width=s.card_width;p.art_height=s.art_height;break;case 3:p.art=s.art;break;case 4:p.expansive=s.expansive;break;case 5:p.finish=s.finish;break;case 6:p.type=s.type;break;default:p=s;break;}
    assign(u,p);
}
static unsigned chunk_match(const moros_ui*u,unsigned n){
    moros_preferences a=current(u);
    for(unsigned i=0;i<8;i++)if(chunk_equal(a,presets[i],n))return i;
    return 8;
}
#define MAX_ROWS 12
#define MAX_CARDS 144
typedef struct {int x,y,w,h,bx,bw,ry,rh,rows,cols,cw,ah;} layout;
static int min(int a,int b){return a<b?a:b;}
static layout measure(int w,int h,const moros_ui*u){
    layout l;
    l.w=min(u->expansive?2200:1360,w-32);l.h=min(u->expansive?1180:860,h-96);
    l.x=(w-l.w)/2;l.y=(h-l.h)/2;
    l.bx=l.x+146;l.bw=l.w-160;l.ry=l.y+124;
    int target=u->card_width?(int)u->card_width+6:230;
    int fit=min(u->card_width?12:4,l.bw/target);if(fit<1)fit=1;
    l.cols=u->density?1:(u->columns?min((int)u->columns,fit):fit);
    l.cw=l.bw/l.cols;
    if(!u->density&&u->card_width)l.cw=min(l.cw,target);
    int room=l.y+l.h-70-l.ry;
    l.ah=min(u->art_height?(int)u->art_height:62,room-62);
    if(l.ah<16)l.ah=16;
    l.rh=u->density?36:l.ah+62;
    l.rows=min(MAX_ROWS,(l.y+l.h-70-l.ry)/l.rh);if(l.rows<1)l.rows=1;
    return l;
}
void moros_ui_bounds(const moros_ui*u,int w,int h,int*x,int*y,int*width,int*height){
    layout l=measure(w,h,u);*x=l.x;*y=l.y;*width=l.w;*height=l.h;
}
static size_t page_capacity(layout l){return (size_t)l.rows*(size_t)l.cols;}
static void bump(moros_ui*u){u->revision++;}
static void reset_selection(moros_ui*u){u->selected=0;u->status=MS_IDLE;}
void moros_ui_init(moros_ui*u){
    if(!u)return;
    u->imports=0;u->import_count=0;u->import_selected=0;u->detail_index=0;u->modal=MM_NONE;u->modal_status=0;u->import_confirm=0;u->import_ctx=0;
    u->artwork=0;u->artwork_ctx=0;
    u->catalog=0;u->games=0;u->count=0;u->selected=0;u->view=MV_HOME;u->filter=MOROS_ALL;
    u->revision=1;u->density=0;u->columns=0;u->art=1;u->expansive=1;u->palette=0;u->finish=0;u->type=0;u->accent=0;u->card_width=0;u->art_height=0;u->size_field=0;u->size_width=0;u->size_height=0;u->size_typing=0;u->accent_length=0;u->accent_hex[0]=0;u->studio_original=current(u);u->studio_row=0;u->studio_preset=0;u->studio_locks=0;u->studio_shuffle=0;u->launch_attempts=0;u->launch_accepted=0;u->pref_status=MPS_VOLATILE;u->pref_storage=0;u->pref_generation=0;u->library_generation=0;u->library_storage=0;u->library_status=MPS_VOLATILE;u->status=MS_IDLE;u->source=-1;u->query_length=0;
    moros_profiles_init(&u->profiles);u->profile_selected=0;u->profile_length=0;
    for(unsigned i=0;i<sizeof u->profile_name;i++)u->profile_name[i]=0;
    for(unsigned i=0;i<sizeof u->query;i++)u->query[i]=0;
}
static void preference_changed(moros_ui*u){
    u->pref_status=u->pref_storage?MPS_DIRTY:MPS_VOLATILE;
    bump(u);
}
void moros_ui_load_preferences(moros_ui*u,const moros_pref_io*io){
    if(!u||!io)return;
    moros_preferences pref;uint64_t gen=0;
    int result=moros_prefs_load_all(io,&pref,&u->profiles,&gen);
    u->pref_storage=result>=0;u->pref_status=result<0?MPS_ERROR:result?MPS_SAVED:MPS_READY;
    if(result==1){assign(u,pref);u->pref_generation=gen;}
    bump(u);
}
void moros_ui_save_preferences(moros_ui*u,const moros_pref_io*io){
    if(!u||!io||!u->pref_storage||u->modal==MM_STUDIO||u->modal==MM_STUDIO_CONFIRM||u->modal==MM_PROFILE_NAME||u->modal==MM_PROFILE_DELETE||u->modal==MM_ACCENT||u->modal==MM_CARD_SIZE)return;
    moros_preferences pref=current(u);
    uint64_t gen=0;
    if(moros_prefs_save_all(io,&pref,&u->profiles,&gen)==1){u->pref_generation=gen;u->pref_status=MPS_SAVED;}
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
void moros_ui_bind_artwork(moros_ui*u,moros_art_lookup lookup,void*ctx){if(!u)return;u->artwork=lookup;u->artwork_ctx=ctx;bump(u);}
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
static void size_open(moros_ui*u){
    u->size_width=u->card_width;u->size_height=u->art_height;
    u->size_field=0;u->size_typing=0;u->modal=MM_CARD_SIZE;u->modal_status=0;bump(u);
}
static void size_apply(moros_ui*u){
    if((u->size_width&&(u->size_width<144||u->size_width>1024))||(u->size_height&&(u->size_height<48||u->size_height>1024))){u->modal_status=1;bump(u);return;}
    u->card_width=u->size_width;u->art_height=u->size_height;close_modal(u);preference_changed(u);
}
static void size_select(moros_ui*u,unsigned field){u->size_field=field;u->size_typing=0;u->modal_status=0;bump(u);}
static void size_adjust(moros_ui*u,int direction){
    unsigned*value=u->size_field?&u->size_height:&u->size_width;
    unsigned low=u->size_field?48u:144u;
    if(direction>0)*value=*value==0?low:(*value>=1008?1024:*value+16);
    else *value=*value<=low+15?0:*value-16;
    u->size_typing=0;u->modal_status=0;bump(u);
}
static int hex_digit(unsigned char c){
    if(c>='0'&&c<='9')return c-'0';
    if(c>='A'&&c<='F')return c-'A'+10;
    if(c>='a'&&c<='f')return c-'a'+10;
    return -1;
}
static int accent_value(const moros_ui*u,uint32_t*v){
    if(u->accent_length!=6)return 0;
    uint32_t a=0;for(unsigned i=0;i<6;i++){int d=hex_digit((unsigned char)u->accent_hex[i]);if(d<0)return 0;a=(a<<4)|(unsigned)d;}
    *v=a;return 1;
}
static void accent_open(moros_ui*u){
    const char*digits="0123456789ABCDEF";
    uint32_t color=u->accent?u->accent&0xffffffu:palettes[u->palette].accent;
    for(unsigned i=0;i<6;i++)u->accent_hex[i]=digits[(color>>(20-4*i))&15u];
    u->accent_hex[6]=0;u->accent_length=6;u->modal=MM_ACCENT;u->modal_status=0;bump(u);
}
static void accent_apply(moros_ui*u){
    uint32_t v;
    if(!accent_value(u,&v)){u->modal_status=1;bump(u);return;}
    u->accent=0x1000000u|v;close_modal(u);preference_changed(u);
}
static void accent_reset(moros_ui*u){u->accent=0;close_modal(u);preference_changed(u);}
static void profiles_open(moros_ui*u){u->modal=MM_PROFILES;u->modal_status=0;bump(u);}
static void profile_edit(moros_ui*u){
    const moros_profile*s=u->profiles.slot+u->profile_selected;
    u->profile_length=0;
    for(unsigned i=0;i<MOROS_PROFILE_NAME;i++){
        u->profile_name[i]=s->used?s->name[i]:0;
        if(u->profile_name[i])u->profile_length++;
    }
    u->modal=MM_PROFILE_NAME;u->modal_status=0;bump(u);
}
static void profile_store(moros_ui*u){
    moros_preferences a=current(u);
    if(!moros_profile_set(&u->profiles,u->profile_selected,u->profile_name,&a)){u->modal_status=1;bump(u);return;}
    profiles_open(u);preference_changed(u);
}
static void profile_load(moros_ui*u){
    const moros_profile*s=u->profiles.slot+u->profile_selected;
    if(!s->used){u->modal_status=1;bump(u);return;}
    assign(u,s->appearance);profiles_open(u);preference_changed(u);
}
static void profile_delete(moros_ui*u){
    if(moros_profile_remove(&u->profiles,u->profile_selected))preference_changed(u);
    profiles_open(u);
}
static void open_studio(moros_ui*u){
    u->studio_original=current(u);u->studio_row=0;u->studio_preset=chunk_match(u,0)%8;
    u->modal=MM_STUDIO;u->modal_status=0;bump(u);
}
static void studio_apply(moros_ui*u){
    int changed=!equal(current(u),u->studio_original);
    close_modal(u);if(changed)preference_changed(u);
}
static void studio_discard(moros_ui*u){assign(u,u->studio_original);close_modal(u);}
static void studio_close(moros_ui*u){
    if(!equal(current(u),u->studio_original)){u->modal=MM_STUDIO_CONFIRM;bump(u);}
    else close_modal(u);
}
int moros_ui_request_close(moros_ui*u){
    if(!u)return 1;
    if(u->modal==MM_ACCENT||u->modal==MM_CARD_SIZE){close_modal(u);return 0;}
    if(u->modal==MM_PROFILE_NAME||u->modal==MM_PROFILE_DELETE){profiles_open(u);return 0;}
    if(u->modal==MM_STUDIO){studio_close(u);return 0;}
    if(u->modal==MM_STUDIO_CONFIRM){u->modal=MM_STUDIO;bump(u);return 0;}
    return 1;
}
static void studio_cycle(moros_ui*u,unsigned row,int dir){
    unsigned old=chunk_match(u,row);if(!row)old=u->studio_preset;
    unsigned next=old>=8?0:(old+(dir>0?1u:7u))%8;
    for(unsigned k=0;k<8&&row&&chunk_equal(current(u),presets[next],row);k++)next=(next+(dir>0?1u:7u))%8;
    if(!row)u->studio_preset=next;
    chunk_apply(u,row,next);bump(u);
}
static void studio_shuffle(moros_ui*u){
    unsigned seed=++u->studio_shuffle+u->revision;
    for(unsigned row=1;row<=6;row++)if(!(u->studio_locks&(1u<<row))){
        seed=seed*1664525u+1013904223u;chunk_apply(u,row,(seed>>16)%8);
    }
    bump(u);
}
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
    if(u->modal==MM_CARD_SIZE){
        if(key==MK_ENTER)size_apply(u);else if(key==MK_ESCAPE)close_modal(u);
        else if(key==MK_UP||key==MK_DOWN||key==MK_NEXT)size_select(u,u->size_field^1u);
        else if(key==MK_LEFT||key==MK_RIGHT)size_adjust(u,key==MK_RIGHT?1:-1);
        else if(key==MK_FAVORITE){u->size_width=0;u->size_height=0;u->size_typing=0;bump(u);}
        return 0;
    }
    if(u->modal==MM_ACCENT){if(key==MK_ENTER)accent_apply(u);else if(key==MK_ESCAPE)close_modal(u);else if(key==MK_FAVORITE)accent_reset(u);else if(key==MK_LEFT){u->accent_length=0;u->accent_hex[0]=0;bump(u);}return 0;}
    if(u->modal==MM_PROFILE_NAME){
        if(key==MK_ENTER)profile_store(u);else if(key==MK_ESCAPE)profiles_open(u);
        return 0;
    }
    if(u->modal==MM_PROFILE_DELETE){
        if(key==MK_ENTER)profile_delete(u);else if(key==MK_ESCAPE)profiles_open(u);
        return 0;
    }
    if(u->modal==MM_PROFILES){
        if(key==MK_ESCAPE)close_modal(u);
        else if(key==MK_ENTER)profile_load(u);
        else if(key==MK_FAVORITE)profile_edit(u);
        else if(key==MK_IMPORT&&u->profiles.slot[u->profile_selected].used){u->modal=MM_PROFILE_DELETE;bump(u);}
        else if(key==MK_UP||key==MK_DOWN){u->profile_selected=(u->profile_selected+MOROS_PROFILE_COUNT+(key==MK_DOWN?1u:MOROS_PROFILE_COUNT-1u))%MOROS_PROFILE_COUNT;u->modal_status=0;bump(u);}
        return 0;
    }
    if(u->modal==MM_STUDIO_CONFIRM){if(key==MK_ENTER)studio_apply(u);else if(key==MK_LEFT)studio_discard(u);else if(key==MK_ESCAPE){u->modal=MM_STUDIO;bump(u);}return 0;}
    if(u->modal==MM_STUDIO){
        if(key==MK_ESCAPE)studio_close(u);
        else if(key==MK_ENTER)studio_apply(u);
        else if(key==MK_UP){u->studio_row=(u->studio_row+6)%7;bump(u);}
        else if(key==MK_DOWN||key==MK_NEXT){u->studio_row=(u->studio_row+1)%7;bump(u);}
        else if(key==MK_LEFT||key==MK_RIGHT)studio_cycle(u,u->studio_row,key==MK_RIGHT?1:-1);
        else if(key==MK_FAVORITE&&u->studio_row){u->studio_locks^=1u<<u->studio_row;bump(u);}
        else if(key==MK_IMPORT)studio_shuffle(u);
        return 0;
    }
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
    if(u->view==MV_SETTINGS&&key==MK_UP){size_open(u);return 0;}
    if(u->view==MV_SETTINGS&&key==MK_FAVORITE){accent_open(u);return 0;}
    if(u->view==MV_SETTINGS&&key==MK_DETAILS){profiles_open(u);return 0;}
    if(u->view==MV_SETTINGS&&key==MK_IMPORT){open_studio(u);return 0;}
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
    if(u->modal==MM_CARD_SIZE){
        unsigned*v=u->size_field?&u->size_height:&u->size_width;
        if(c==8){*v/=10;u->size_typing=1;}
        else if(c>='0'&&c<='9'){
            unsigned next=(u->size_typing?*v:0)*10+(unsigned)(c-'0');
            if(next>9999)return;
            *v=next;u->size_typing=1;
        }else return;
        u->modal_status=0;bump(u);return;
    }
    if(u->modal==MM_ACCENT){
        if(c==8&&u->accent_length)u->accent_length--;
        else if(hex_digit(c)>=0&&u->accent_length<6)u->accent_hex[u->accent_length++]=(char)c;
        else return;
        u->accent_hex[u->accent_length]=0;u->modal_status=0;bump(u);return;
    }
    if(u->modal==MM_PROFILE_NAME){
        if(c==8&&u->profile_length)u->profile_length--;
        else if(c>=32&&c<=126&&u->profile_length+1<MOROS_PROFILE_NAME)u->profile_name[u->profile_length++]=(char)c;
        else return;
        u->profile_name[u->profile_length]=0;u->modal_status=0;bump(u);return;
    }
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
    if(u->modal==MM_CARD_SIZE){
        int x0=l.bx,y0=l.y+90,by=l.y+l.h-50;
        if(hit(x,y,x0+12,by,100,24))size_apply(u);
        else if(hit(x,y,x0+l.bw-86,by,74,24))close_modal(u);
        else if(hit(x,y,x0+120,by,100,24)){u->size_width=0;u->size_height=0;u->size_typing=0;bump(u);}
        else if(hit(x,y,x0+12,y0+54,l.bw-24,34))size_select(u,0);
        else if(hit(x,y,x0+12,y0+100,l.bw-24,34))size_select(u,1);
        return 0;
    }
    if(u->modal==MM_ACCENT){
        int mx=l.bx,my=l.y+90,mw=l.bw,mh=l.h-104,by=my+mh-36;
        if(hit(x,y,mx+12,by,84,24))accent_apply(u);
        else if(hit(x,y,mx+100,by,84,24))accent_reset(u);
        else if(hit(x,y,mx+188,by,84,24)){u->accent_length=0;u->accent_hex[0]=0;bump(u);}
        else if(hit(x,y,mx+mw-86,by,74,24))close_modal(u);
        return 0;
    }
    if(u->modal==MM_PROFILES||u->modal==MM_PROFILE_NAME||u->modal==MM_PROFILE_DELETE){
        int mx=l.bx,my=l.y+90,mw=l.bw,mh=l.h-104,by=my+mh-36;
        if(u->modal==MM_PROFILES){
            if(hit(x,y,mx+12,by,84,24))profile_load(u);
            else if(hit(x,y,mx+100,by,84,24))profile_edit(u);
            else if(hit(x,y,mx+188,by,84,24)&&u->profiles.slot[u->profile_selected].used){u->modal=MM_PROFILE_DELETE;bump(u);}
            else if(hit(x,y,mx+mw-86,by,74,24))close_modal(u);
            else if(hit(x,y,mx+12,my+42,mw-24,6*24)){u->profile_selected=(unsigned)((y-my-42)/24);u->modal_status=0;bump(u);}
        }else{
            if(hit(x,y,mx+12,by,120,24)){if(u->modal==MM_PROFILE_NAME)profile_store(u);else profile_delete(u);}
            else if(hit(x,y,mx+mw-86,by,74,24))profiles_open(u);
        }
        return 0;
    }
    if(u->modal==MM_STUDIO||u->modal==MM_STUDIO_CONFIRM){
        int mx=l.bx,my=l.y+90,mw=l.bw,mh=l.h-104,by=my+mh-36;
        if(u->modal==MM_STUDIO_CONFIRM){
            if(hit(x,y,mx+12,by,106,24))studio_apply(u);
            else if(hit(x,y,mx+126,by,106,24))studio_discard(u);
            else if(hit(x,y,mx+mw-110,by,98,24)){u->modal=MM_STUDIO;bump(u);}
        }else{
            if(hit(x,y,mx+12,by,106,24))studio_apply(u);
            else if(hit(x,y,mx+126,by,106,24))studio_shuffle(u);
            else if(hit(x,y,mx+mw-110,by,98,24))studio_close(u);
            else if(hit(x,y,mx+12,my+42,mw-24,7*24)){
                unsigned row=(unsigned)((y-my-42)/24);u->studio_row=row;
                if(row&&x>=mx+mw-68){u->studio_locks^=1u<<row;bump(u);}
                else studio_cycle(u,row,1);
            }
        }
        return 0;
    }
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
        if(hit(x,y,l.x+10,l.y+l.h-48,120,26)){open_studio(u);return 0;}
        if(hit(x,y,l.bx+192,l.y+100,180,34)){profiles_open(u);return 0;}
        if(hit(x,y,l.bx+192,l.y+200,180,34)){accent_open(u);return 0;}
        if(hit(x,y,l.bx+192,l.y+250,180,34)){size_open(u);return 0;}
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
static void rounded(const moros_painter*p,const moros_style*theme,int x,int y,int w,int h,uint32_t c){
    if(theme->square||w<8||h<8){if(w>0&&h>0)p->rect(x,y,w,h,c);return;}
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
static void button(const moros_painter*p,const moros_style*theme,int x,int y,int w,int h,const char*s,int selected){
    rounded(p,theme,x,y,w,h,selected?ACTIVE:PANEL);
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
/* Resolution-independent scene: stable normalized positions and analytic
 * sphere, rendered with monotone edge walking and blended one-pixel edges.
 * The gradient groups identical bands, reducing painter dispatch. */
static void cosmic(const moros_painter*p,int x,int y,int w,int h,uint32_t seed){
    const uint32_t palette[]={0x55417e,0x24536e,0x663b6b,0x2e6659};
    uint32_t color=palette[seed%4u];
    if(w<20||h<16||(p->visible&&!p->visible(x,y,w,h)))return;
    int j=0;
    while(j<h){
        unsigned t=(unsigned)(j<h/2?j:h-j)*110u/(unsigned)(h/2);
        int end=j+1;
        while(end<h&&((unsigned)(end<h/2?end:h-end)*110u/(unsigned)(h/2))==t)end++;
        p->rect(x,y+j,w,end-j,mix(0x0d1123,color,t));j=end;
    }
    unsigned stars=(unsigned)((uint64_t)w*(unsigned)h/1100u);
    if(stars<24)stars=24;
    if(stars>320)stars=320;
    for(unsigned i=0;i<stars;i++){
        seed=seed*1664525u+1013904223u;int sx=(int)(((uint64_t)(seed>>16)*(unsigned)w)>>16);
        seed=seed*1664525u+1013904223u;int sy=(int)(((uint64_t)(seed>>16)*(unsigned)h)>>16);
        p->rect(x+sx,y+sy,1,1,i%6?0x7586b0:0xd7e3ff);
    }
    int r=min(h/3,w/4),cx=x+w-r-12,cy=y+h/2;
    if(r<5||cx-r-1<x||cx+r+1>=x+w)return;
    int half=r,rr=r*r;
    for(int dy=0;dy<=r;dy++){
        while(half>0&&half*half+dy*dy>rr)half--;
        for(int sign=-1;sign<=1;sign+=2){
            if(!dy&&sign==1)continue;
            int py=cy+sign*dy;
            unsigned shade=(unsigned)(r+sign*dy)*150u/(unsigned)(2*r);
            uint32_t body=mix(color,0x14172c,shade);
            unsigned t=(unsigned)(py-y<h/2?py-y:h-(py-y))*110u/(unsigned)(h/2);
            uint32_t back=mix(0x0d1123,color,t);
            p->rect(cx-half,py,half*2+1,1,body);
            unsigned coverage=(unsigned)(rr-half*half-dy*dy)*255u/(unsigned)(2*half+1);
            if(coverage>255)coverage=255;
            if(coverage){uint32_t edge=mix(back,body,coverage);p->rect(cx-half-1,py,1,1,edge);p->rect(cx+half+1,py,1,1,edge);}
        }
    }
    for(int dx=-r-6;dx<=r+6;dx++){
        int px=cx+dx,py=cy-dx/3;
        if(px>=x&&px<x+w&&py>=y&&py<y+h)p->rect(px,py,1,1,0x80d9e9);
    }
}
static void draw_modal(const moros_ui*u,layout l,const moros_painter*p,const moros_style*theme){
    int x=l.bx,y=l.y+90,w=l.bw,h=l.h-104;
    rounded(p,theme,x,y,w,h,EDGE);rounded(p,theme,x+1,y+1,w-2,h-2,BG);
    p->text(x+12,y+12,u->modal==MM_IMPORT?"IMPORT LOCAL GAME":u->modal==MM_REMOVE?"REMOVE FROM LIBRARY":"GAME DETAILS",2,INK);
    if(u->modal==MM_IMPORT){
        if(!u->import_confirm)textfit(p,x+12,y+48,"NATIVE FILE SERVICE NOT CONNECTED",1,w-24,ACCENT_TEXT);
        else if(!u->import_count)textfit(p,x+12,y+48,"NO SUPPORTED FILES SELECTED BY PROVIDER",1,w-24,DIM);
        size_t first=u->import_selected/5*5;
        for(size_t i=first;i<u->import_count&&i-first<5;i++){
            const moros_import_entry*e=u->imports+i;int py=y+42+(int)(i-first)*29;
            rounded(p,theme,x+12,py,w-24,26,i==u->import_selected?ACTIVE:PANEL);
            textfit(p,x+20,py+4,e->title,1,w-40,INK);
            textfit(p,x+20,py+15,moros_platform_name(moros_archive_platform(e->path)),1,w-40,DIM);
        }
        const char*messages[]={"UP / DOWN SELECT FILE / ENTER IMPORT","FILE SERVICE OR CATALOG NOT AVAILABLE","FILE NOT VERIFIED OR FORMAT UNSUPPORTED","LIBRARY CAPACITY REACHED"};
        textfit(p,x+12,y+h-60,messages[u->modal_status],1,w-24,ACCENT_TEXT);
        button(p,theme,x+12,y+h-40,120,28,"IMPORT",u->import_count&&u->catalog);
    }else if(u->detail_index<u->count){
        const moros_game*g=u->games+u->detail_index;
        textfit(p,x+12,y+50,g->title,2,w-24,INK);
        if(u->modal==MM_REMOVE){
            textfit(p,x+12,y+84,"REMOVE THIS METADATA RECORD?",1,w-24,ACCENT_TEXT);
            textfit(p,x+12,y+103,"NO GAME FILE WILL BE DELETED",1,w-24,DIM);
            textfit(p,x+12,y+122,"ENTER CONFIRMS / ESC CANCELS",1,w-24,DIM);
            button(p,theme,x+12,y+h-40,120,28,"CONFIRM REMOVE",1);
        }else{
            textfit(p,x+12,y+84,g->source>=MOROS_STEAM&&g->source<=MOROS_LOCAL?sources[g->source]:"UNKNOWN",1,w-24,DIM);
            textfit(p,x+12,y+102,u->catalog?moros_platform_name(u->catalog->fields[u->detail_index].platform):"PLATFORM UNKNOWN",1,w-24,ACCENT_TEXT);
            textfit(p,x+12,y+120,g->favorite?"FAVORITE":"NOT FAVORITED",1,w-24,DIM);
            textfit(p,x+12,y+138,g->installed?"LOCAL FILE HINT / NOT VERIFIED":"REMOTE RECORD",1,w-24,DIM);
            textfit(p,x+12,y+156,g->path,1,w-24,INK);
            if(u->catalog)button(p,theme,x+12,y+h-40,120,28,"REMOVE RECORD",0);
        }
    }
    button(p,theme,x+w-84,y+h-40,72,28,"CLOSE",0);
}
void moros_ui_draw(const moros_ui*u,int w,int h,const moros_painter*p){
    if(!u||!p||!p->rect||!p->text||w<640||h<480)return;
    layout l=measure(w,h,u);
    moros_style local=palettes[u->palette<8?u->palette:0];local.square=u->finish;local.large=u->type;local.accent_text=local.accent;if(u->accent){local.accent=u->accent&0xffffffu;local.accent_text=local.ink;}const moros_style*theme=&local;
    rounded(p,theme,l.x,l.y,l.w,l.h,EDGE);rounded(p,theme,l.x+1,l.y+1,l.w-2,l.h-2,BG);
    if(u->art)cosmic(p,l.x+6,l.y+4,l.w-12,56,0x4d4f524fu);else rounded(p,theme,l.x+6,l.y+4,l.w-12,56,PANEL);
    p->text(l.x+17,l.y+13,"MOROS",theme->large?4:3,u->art&&u->palette==5?0xfaf7f0:INK);p->text(l.x+17,l.y+44,"OMNIVARETH GAME HUB",1,u->art&&u->palette==5?0xe3c8a2:ACCENT_TEXT);
    button(p,theme,l.x+l.w-38,l.y+8,30,30,"X",0);
    rounded(p,theme,l.x+8,l.y+64,126,l.h-72,PANEL);
    for(unsigned i=0;i<MV_COUNT;i++){
        int y=l.y+74+(int)i*43;
        if(u->view==i){rounded(p,theme,l.x+10,y,120,35,ACTIVE);p->rect(l.x+12,y+6,3,23,ACCENT);}
        textfit(p,l.x+23,y+14,views[i],1,100,u->view==i?INK:DIM);
    }
    if(catalog_view(u))button(p,theme,l.x+10,l.y+l.h-48,120,26,"IMPORT F10",0);
    else if(u->view==MV_SETTINGS)button(p,theme,l.x+10,l.y+l.h-48,120,26,"STUDIO F10",1);
    else p->text(l.x+18,l.y+l.h-34,"NATIVE PREVIEW",1,DIM);
    p->text(l.bx,l.y+64,views[u->view],theme->large?3:2,INK);
    if(u->modal==MM_CARD_SIZE){
        int x=l.bx,y=l.y+90,w=l.bw,h=l.h-104,by=y+h-36;
        rounded(p,theme,x,y,w,h,EDGE);rounded(p,theme,x+1,y+1,w-2,h-2,BG);
        textfit(p,x+12,y+10,"ADAPTIVE GAME CARDS",2,w-24,INK);
        textfit(p,x+12,y+32,"TYPE PIXELS / TAB SWITCHES FIELD / ARROWS ADJUST",1,w-24,DIM);
        rounded(p,theme,x+12,y+54,w-24,34,u->size_field==0?ACTIVE:PANEL);
        textfit(p,x+22,y+66,"CARD WIDTH",1,120,INK);num(p,x+160,y+66,u->size_width,ACCENT_TEXT);
        rounded(p,theme,x+12,y+100,w-24,34,u->size_field==1?ACTIVE:PANEL);
        textfit(p,x+22,y+112,"ART HEIGHT",1,120,INK);num(p,x+160,y+112,u->size_height,ACCENT_TEXT);
        textfit(p,x+12,y+150,"WIDTH 144-1024 / ART 48-1024 / ZERO AUTO",1,w-24,DIM);
        textfit(p,x+12,y+166,"FITS AVAILABLE SCREEN SPACE WITHOUT STRETCHING",1,w-24,DIM);
        if(u->modal_status)textfit(p,x+12,y+h-54,"SIZE OUTSIDE SUPPORTED RANGE",1,w-24,INK);
        button(p,theme,x+12,by,100,24,"APPLY",1);button(p,theme,x+120,by,100,24,"AUTO",0);button(p,theme,x+w-86,by,74,24,"CANCEL",0);
        return;
    }
    if(u->modal==MM_ACCENT){
        int x=l.bx,y=l.y+90,w=l.bw,h=l.h-104,by=y+h-36;
        rounded(p,theme,x,y,w,h,EDGE);rounded(p,theme,x+1,y+1,w-2,h-2,BG);
        textfit(p,x+12,y+10,"CUSTOM ACCENT",2,w-24,INK);
        textfit(p,x+12,y+38,"TYPE SIX RGB HEX DIGITS / LEFT CLEARS",1,w-24,DIM);
        rounded(p,theme,x+12,y+58,w-24,34,PANEL);
        textfit(p,x+22,y+67,u->accent_hex,2,w-44,INK);
        uint32_t v;
        if(accent_value(u,&v)){
            p->rect(x+12,y+106,w-24,44,v);
            textfit(p,x+12,y+158,"LIVE COLOR SWATCH",1,w-24,INK);
        }else textfit(p,x+12,y+106,"SIX HEX DIGITS REQUIRED",1,w-24,INK);
        if(u->modal_status)textfit(p,x+12,y+h-54,"INVALID COLOR",1,w-24,INK);
        button(p,theme,x+12,by,84,24,"APPLY",1);button(p,theme,x+100,by,84,24,"RESET",0);button(p,theme,x+188,by,84,24,"CLEAR",0);button(p,theme,x+w-86,by,74,24,"CANCEL",0);
        return;
    }
    if(u->modal==MM_PROFILES||u->modal==MM_PROFILE_NAME||u->modal==MM_PROFILE_DELETE){
        int x=l.bx,y=l.y+90,w=l.bw,h=l.h-104,by=y+h-36;
        rounded(p,theme,x,y,w,h,EDGE);rounded(p,theme,x+1,y+1,w-2,h-2,BG);
        textfit(p,x+12,y+10,u->modal==MM_PROFILES?"PERSONAL PROFILES":u->modal==MM_PROFILE_NAME?"NAME YOUR PROFILE":"DELETE PROFILE?",2,w-24,INK);
        if(u->modal==MM_PROFILES){
            textfit(p,x+12,y+30,"ENTER LOAD / F9 STORE / F10 DELETE / F2 SAVE",1,w-24,DIM);
            for(unsigned i=0;i<MOROS_PROFILE_COUNT;i++){
                int py=y+42+(int)i*24;const moros_profile*s=u->profiles.slot+i;
                rounded(p,theme,x+12,py,w-24,21,i==u->profile_selected?ACTIVE:PANEL);
                num(p,x+20,py+7,i+1,INK);
                textfit(p,x+38,py+7,s->used?s->name:"EMPTY SLOT",1,w-152,INK);
                if(s->used){const moros_style*a=palettes+s->appearance.palette; p->rect(x+w-100,py+4,24,13,a->bg);p->rect(x+w-72,py+4,24,13,a->panel);p->rect(x+w-44,py+4,24,13,s->appearance.accent?s->appearance.accent&0xffffffu:a->accent);}
            }
            if(u->modal_status)textfit(p,x+12,y+h-54,"SLOT IS EMPTY",1,w-24,ACCENT_TEXT);
            button(p,theme,x+12,by,84,24,"LOAD",1);button(p,theme,x+100,by,84,24,"STORE",0);button(p,theme,x+188,by,84,24,"DELETE",0);button(p,theme,x+w-86,by,74,24,"CLOSE",0);
        }else{
            textfit(p,x+12,y+48,u->modal==MM_PROFILE_DELETE?"REMOVE THE SELECTED SAVED APPEARANCE?":u->profiles.slot[u->profile_selected].used?"REPLACE THE SELECTED PROFILE WITH CURRENT STYLE?":"STORE CURRENT STYLE IN THIS SLOT?",1,w-24,DIM);
            if(u->modal==MM_PROFILE_NAME){
                rounded(p,theme,x+12,y+74,w-24,32,PANEL);
                textfit(p,x+20,y+85,u->profile_name,1,w-40,INK);
                textfit(p,x+12,y+120,u->modal_status?"ENTER A NONEMPTY NAME":"TYPE UP TO 23 CHARACTERS / ENTER CONFIRMS",1,w-24,ACCENT_TEXT);
            }else textfit(p,x+12,y+85,u->profiles.slot[u->profile_selected].name,2,w-24,INK);
            button(p,theme,x+12,by,120,24,u->modal==MM_PROFILE_NAME?"STORE PROFILE":"CONFIRM DELETE",1);
            button(p,theme,x+w-86,by,74,24,"CANCEL",0);
        }
        return;
    }
    if(u->modal==MM_STUDIO||u->modal==MM_STUDIO_CONFIRM){
        int x=l.bx,y=l.y+90,w=l.bw,h=l.h-104,by=y+h-36;
        rounded(p,theme,x,y,w,h,EDGE);rounded(p,theme,x+1,y+1,w-2,h-2,BG);
        textfit(p,x+12,y+10,u->modal==MM_STUDIO?"BUILD YOUR MOROS":"UNSAVED STUDIO CHANGES",2,w-24,INK);
        if(u->modal==MM_STUDIO_CONFIRM){
            textfit(p,x+12,y+54,"APPLY THE DRAFT OR DISCARD IT?",1,w-24,ACCENT_TEXT);
            textfit(p,x+12,y+76,"APPLY KEEPS YOUR MIXED APPEARANCE",1,w-24,DIM);
            textfit(p,x+12,y+98,"F2 SAVES APPLIED SETTINGS TO STORAGE",1,w-24,DIM);
            button(p,theme,x+12,by,106,24,"APPLY",1);button(p,theme,x+126,by,106,24,"DISCARD",0);
            button(p,theme,x+w-110,by,98,24,"KEEP EDITING",0);
        }else{
            textfit(p,x+12,y+30,"LIVE DRAFT / CLICK TO CYCLE / F9 LOCK / F10 MIX",1,w-24,DIM);
            for(unsigned row=0;row<7;row++){
                int py=y+42+(int)row*24;unsigned m=chunk_match(u,row);
                rounded(p,theme,x+12,py,w-24,21,row==u->studio_row?ACTIVE:PANEL);
                textfit(p,x+20,py+7,chunk_names[row],1,124,INK);
                const char*value=m<8?preset_names[m]:"CUSTOM MIX";
                if(row==2)value=u->density?"COMPACT LIST":u->columns==0?"AUTO GRID":u->columns==1?"1 COLUMN":u->columns==2?"2 COLUMNS":u->columns==3?"3 COLUMNS":"4 COLUMNS";
                if(row==3)value=u->art?"COSMIC ART":"NO ART";
                if(row==4)value=u->expansive?"EXPANSIVE":"COMPACT";
                if(row==5)value=u->finish?"SQUARE":"ROUNDED";
                if(row==6)value=u->type?"LARGE":"STANDARD";
                textfit(p,x+154,py+7,value,1,w-230,ACCENT_TEXT);
                if(row)textfit(p,x+w-62,py+7,(u->studio_locks&(1u<<row))?"LOCK":"FREE",1,48,DIM);
            }
            button(p,theme,x+12,by,106,24,"APPLY",1);button(p,theme,x+126,by,106,24,"MIX UNLOCKED",0);
            button(p,theme,x+w-110,by,98,24,"CLOSE",0);
        }
        return;
    }
    if(u->modal!=MM_NONE){draw_modal(u,l,p,theme);return;}
    if(u->view==MV_ACCOUNTS){
        for(unsigned i=0;i<4;i++){
            int y=l.y+93+(int)i*44;
            rounded(p,theme,l.bx,y,l.bw,36,PANEL);
            p->text(l.bx+12,y+8,sources[i],1,INK);
            p->text(l.bx+12,y+21,"ACCOUNT SERVICE NOT CONNECTED",1,DIM);
            size_t count=0;for(size_t j=0;j<u->count;j++)if(u->games[j].source==(enum moros_source)i)count++;
            num(p,l.bx+l.bw-66,y+8,count,ACCENT_TEXT);
        }
        p->text(l.bx,l.y+l.h-34,"NO CREDENTIALS COLLECTED",1,ACCENT_TEXT);return;
    }
    if(u->view==MV_SETTINGS){
        p->text(l.bx,l.y+88,"LIBRARY DENSITY",1,DIM);
        button(p,theme,l.bx,l.y+100,180,34,u->density?"COMPACT":"COMFORTABLE",1);
        button(p,theme,l.bx+192,l.y+100,180,34,"PROFILES F11",1);
        const char*cols[]={"AUTO COLUMNS","ONE COLUMN","TWO COLUMNS","THREE COLUMNS","FOUR COLUMNS"};
        button(p,theme,l.bx,l.y+150,180,34,cols[u->columns],1);
        textfit(p,l.bx+192,l.y+163,"RESPONSIVE CARD GRID",1,l.bw-196,DIM);
        button(p,theme,l.bx,l.y+200,180,34,u->art?"SPACE ART ON":"SPACE ART OFF",1);
        button(p,theme,l.bx+192,l.y+200,180,34,"CUSTOM ACCENT F9",1);
        button(p,theme,l.bx,l.y+250,180,34,u->expansive?"EXPANSIVE WINDOW":"COMPACT WINDOW",1);
        button(p,theme,l.bx+192,l.y+250,180,34,"CARD SIZE UP",1);
        const char*pref_state[]={"SESSION ONLY / STORAGE UNAVAILABLE","F2 SAVE PREFERENCES","UNSAVED / F2 SAVE","PREFERENCES SAVED","PREFERENCE STORAGE ERROR"};
        textfit(p,l.bx,l.y+l.h-34,pref_state[u->pref_status],1,l.bw,ACCENT_TEXT);return;
    }
    if(u->view==MV_DOWNLOADS){
        rounded(p,theme,l.bx,l.y+94,l.bw,104,PANEL);
        p->text(l.bx+12,l.y+108,"SESSION LAUNCH REQUESTS",1,DIM);
        num(p,l.bx+12,l.y+130,u->launch_attempts,INK);
        p->text(l.bx+12,l.y+151,"ACCEPTED BY RUNTIME",1,DIM);
        num(p,l.bx+12,l.y+173,u->launch_accepted,ACCENT_TEXT);
        textfit(p,l.bx,l.y+220,"DOWNLOAD SERVICE NOT AVAILABLE",1,l.bw,ACCENT_TEXT);
        textfit(p,l.bx,l.y+238,"NO DOWNLOAD OR GAME EXECUTION IS SIMULATED",1,l.bw,DIM);return;
    }
    button(p,theme,l.bx,l.y+82,100,28,filters[u->filter],u->filter!=MOROS_ALL);
    button(p,theme,l.bx+106,l.y+82,118,28,u->source<0?"ALL SOURCES":sources[u->source],u->source>=0);
    p->text(l.bx+234,l.y+85,"SEARCH:",1,DIM);
    textfit(p,l.bx+234,l.y+97,u->query,1,l.bw-238,INK);
    size_t total=0,indices[MAX_CARDS],capacity=page_capacity(l);
    collect(u,0,0,0,&total);
    size_t selected=u->selected<total?u->selected:0,start=selected/capacity*capacity;
    size_t n=collect(u,start,indices,capacity,0);
    if(!n){
        int hero_h=min(122,l.h-194);
        if(u->art)cosmic(p,l.bx,l.ry,l.bw,hero_h,0x4d4f524fu);
        else rounded(p,theme,l.bx,l.ry,l.bw,hero_h,PANEL);
        textfit(p,l.bx+12,l.ry+18,u->query_length?"NO MATCHES":"YOUR ORBIT IS CLEAR",2,l.bw-24,u->art&&u->palette==5?0xfaf7f0:INK);
        textfit(p,l.bx+12,l.ry+44,u->view==MV_EMULATION?"EMULATION SERVICE NOT CONNECTED":"WAITING FOR A LIBRARY PROVIDER",1,l.bw-24,DIM);
        textfit(p,l.bx+12,l.ry+60,"NO RECORDS TO DISPLAY",1,l.bw-24,DIM);
        if(!u->query_length&&u->view!=MV_EMULATION)textfit(p,l.bx+12,l.ry+80,"ACCOUNTS / LOCAL GAMES / EMULATION",1,l.bw-24,ACCENT_TEXT);
    }
    for(size_t i=0;i<n;i++){
        const moros_game*g=u->games+indices[i];
        int x=l.bx+(int)(i%(size_t)l.cols)*l.cw,y=l.ry+(int)(i/(size_t)l.cols)*l.rh;
        int cw=l.cw-6,ch=l.rh-6,sel=start+i==selected;
        rounded(p,theme,x,y,cw,ch,sel?ACTIVE:PANEL);
        p->rect(x+4,y+4,3,ch-8,sel?ACCENT:EDGE);
        const char*source=g->source>=MOROS_STEAM&&g->source<=MOROS_LOCAL?sources[g->source]:"UNKNOWN";
        if(!u->density){
            int ax=x+9,ay=y+4,aw=cw-15,ah=l.ah;
            if(!p->visible||p->visible(ax,ay,aw,ah)){
                int drawn=0;
                if(u->art&&u->artwork&&p->row){
                    moros_image image={0};
                    if(u->artwork(u->artwork_ctx,g,(unsigned)aw,(unsigned)ah,&image)){
                        rounded(p,theme,ax,ay,aw,ah,PANEL);
                        drawn=moros_art_draw(&image,ax,ay,aw,ah,p->row);
                    }
                }
                if(!drawn&&u->art)cosmic(p,ax,ay,aw,ah,hash_id(g->id));
                else if(!drawn)rounded(p,theme,ax,ay,aw,ah,PANEL);
            }
            rounded(p,theme,x+12,y+8,min(cw-24,96),15,PANEL);
            textfit(p,x+15,y+12,source,1,min(cw-30,90),INK);
            textfit(p,x+13,y+l.ah+12,g->title,1,cw-34,INK);
            textfit(p,x+13,y+l.ah+29,u->catalog?moros_platform_name(u->catalog->fields[indices[i]].platform):source,1,cw-86,DIM);
            textfit(p,x+cw-65,y+l.ah+29,g->installed?"LOCAL":"REMOTE",1,58,ACCENT_TEXT);
        }else{
            textfit(p,x+13,y+6,g->title,1,cw-150,INK);
            textfit(p,x+13,y+18,source,1,cw-150,DIM);
            textfit(p,x+cw-112,y+8,g->installed?"LOCAL":"REMOTE",1,72,ACCENT_TEXT);
        }
        if(g->favorite)p->text(x+cw-18,y+8,"F",1,ACCENT_TEXT);
    }
    if(u->status!=MS_IDLE)textfit(p,l.bx,l.y+l.h-64,status[u->status],1,l.bw,ACCENT_TEXT);
    else if(n){const char*state[]={"SESSION LIBRARY","F2 SAVE LIBRARY","UNSAVED LIBRARY / F2 SAVE","LIBRARY SAVED","LIBRARY STORAGE ERROR"};textfit(p,l.bx,l.y+l.h-64,state[u->library_status],1,l.bw,ACCENT_TEXT);}
    button(p,theme,l.bx,l.y+l.h-44,50,30,"PREV",0);button(p,theme,l.bx+56,l.y+l.h-44,50,30,"NEXT",0);
    num(p,l.bx+116,l.y+l.h-35,total,DIM);
    textfit(p,l.bx+116,l.y+l.h-22,"MATCHES",1,l.bw-394,DIM);
    button(p,theme,l.x+l.w-288,l.y+l.h-44,66,30,"DETAILS",n>0);
    if(u->catalog)button(p,theme,l.x+l.w-216,l.y+l.h-44,66,30,"FAVORITE",0);
    button(p,theme,l.x+l.w-144,l.y+l.h-44,128,30,"LAUNCH",n>0);
}
