#!/usr/bin/env python3
"""Prepare Moros on the pinned Voramnia desktop review baseline, in a disposable checkout.
No remote writes, networking, installation or execution of games. Optional VM-only preference journal."""
import argparse
from pathlib import Path
import subprocess

PIN = "97f9368f597f6b4abdde52e0c4c262f9f2a52b8754081c9a3c74c71260fc8799"
HERE = Path(__file__).resolve().parent
def stage(root,owner_assets=None):
    root=Path(root).resolve()
    actual=subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip()
    if actual!=PIN:raise ValueError("Unsupported Voramnia baseline; rebase with Lilly first.")
    if subprocess.check_output(["git","-C",str(root),"status","--porcelain"],text=True).strip():
        raise ValueError("Use a clean, disposable review checkout.")
    changes={}
    if owner_assets:
        from owner_icons import build_header
        header,manifest=build_header(owner_assets)
        changes[root/"src"/"moros_owner_icons.h"]=header
        changes[root/"moros-owner-icons.json"]=manifest
    else:
        changes[root/"src"/"moros_owner_icons.h"]="#define MOROS_OWNER_ICONS 0\n"
    def patch(path,a,b):
        f=root/path
        data=changes.get(f)
        if data is None:data=f.read_text(encoding="utf-8")
        if data.count(a)!=1:raise ValueError("Anchor mismatch: "+path+" / "+a[:80])
        changes[f]=data.replace(a,b,1)
    patch("src/desktop.h",'#include "offline_update.h"','#include "offline_update.h"\n #include "moros_ui.h"')
    patch("src/desktop.h","struct desktop { int w,h,selected,step;","struct desktop { unsigned moros_open; moros_ui moros; int w,h,selected,step;")
    patch("src/desktop.h","CANCEL_UPDATE };","CANCEL_UPDATE, MOROS, MOROS_FAVORITE, MOROS_IMPORT, MOROS_DETAILS };")
    patch("src/desktop.c","d->w=w;d->h=h;d->selected=0;","moros_ui_init(&d->moros);d->moros_open=0;d->w=w;d->h=h;d->selected=0;")
    patch("src/desktop.c","void desktop_action(struct desktop*d,enum action a){",'''void desktop_action(struct desktop*d,enum action a){
 if(a==MOROS){if(d->moros_open&&!moros_ui_request_close(&d->moros))return;d->moros_open=!d->moros_open;d->notes_open=0;d->settings_open=0;d->drag=-1;return;}
 if(d->moros_open){
  enum moros_key key;
  switch(a){case NEXT:key=MK_NEXT;break;case PREVIOUS:key=MK_PREV;break;
   case LEFT:key=MK_LEFT;break;case RIGHT:key=MK_RIGHT;break;case UP:key=MK_UP;break;
   case DOWN:key=MK_DOWN;break;case CLOSE_SETTINGS:key=MK_ESCAPE;break;case MOROS_FAVORITE:key=MK_FAVORITE;break;case MOROS_IMPORT:key=MK_IMPORT;break;case MOROS_DETAILS:key=MK_DETAILS;break;default:return;}
  if(moros_ui_key(&d->moros,key,d->w,d->h,0,0))d->moros_open=0;
  return;
 }''')
    patch("src/desktop.c","case CANCEL_UPDATE:return;","case CANCEL_UPDATE:case MOROS:case MOROS_FAVORITE:case MOROS_IMPORT:case MOROS_DETAILS:return;")
    patch("src/desktop.c","d->my=clamp(d->my+clamp(dy,-32768,32768),0,d->h-1);",'''d->my=clamp(d->my+clamp(dy,-32768,32768),0,d->h-1);
 if(d->moros_open){if((buttons&1)&&!(d->buttons&1)&&moros_ui_click(&d->moros,d->w,d->h,d->mx,d->my,0,0))d->moros_open=0;d->buttons=buttons;return;}
 if((buttons&1)&&!(d->buttons&1)&&d->my<TOP_H&&d->mx>=d->w-SETTINGS_BUTTON_W-NOTES_BUTTON_W-104&&d->mx<d->w-SETTINGS_BUTTON_W-NOTES_BUTTON_W){desktop_action(d,MOROS);d->buttons=buttons;return;}
''')
    patch("src/input.c","case 0x41:*a=CANCEL_UPDATE;break;","case 0x41:*a=CANCEL_UPDATE;break;case 0x42:*a=MOROS;break;case 0x43:*a=MOROS_FAVORITE;break;case 0x44:*a=MOROS_IMPORT;break;case 0x57:*a=MOROS_DETAILS;break;")
    patch("src/kernel.c","static struct desktop d,old;","static struct desktop d,old;\nstatic moros_catalog moros_library;\nstatic moros_game moros_records[256];\nstatic moros_fields moros_record_fields[256];")
    patch("src/kernel.c","desktop_init(&d,b->width,b->height);","desktop_init(&d,b->width,b->height);\n moros_catalog_init(&moros_library,moros_records,moros_record_fields,256);moros_ui_bind_catalog(&d.moros,&moros_library);")
    patch("src/kernel.c","static struct desktop d,old;",'''static struct desktop d,old;
#ifdef MOROS_VM_PREFS
#include "moros_library_store.h"
#define MOROS_PREF_LBA 1032u
#define MOROS_LIBRARY_LBA 1034u
_Static_assert(MOROS_LIBRARY_LBA+2*MLS_BANK_BLOCKS<=STATE_DISK_SECTORS,"Moros library exceeds state disk");
static moros_catalog moros_scratch;
static moros_game scratch_records[256];
static moros_fields scratch_fields[256];
static unsigned char library_workspace[MLS_PAYLOAD];
static int library_read(void*c,unsigned slot,void*p){struct state_io*io=c;return slot<2*MLS_BANK_BLOCKS&&io->read(io->ctx,MOROS_LIBRARY_LBA+slot,p);}
static int library_write(void*c,unsigned slot,const void*p){struct state_io*io=c;return slot<2*MLS_BANK_BLOCKS&&io->write(io->ctx,MOROS_LIBRARY_LBA+slot,p);}
_Static_assert(MOROS_PREF_LBA>=OFFLINE_PAYLOAD_SECTOR+OFFLINE_PAYLOAD_LIMIT/STATE_SECTOR,"Moros overlaps update payload");
_Static_assert(MOROS_PREF_LBA+1<STATE_DISK_SECTORS,"Moros exceeds VM disk");
static int pref_read(void*c,unsigned slot,void*p){struct state_io*io=c;return slot<2&&io->read(io->ctx,MOROS_PREF_LBA+slot,p);}
static int pref_write(void*c,unsigned slot,const void*p){struct state_io*io=c;return slot<2&&io->write(io->ctx,MOROS_PREF_LBA+slot,p);}
static int pref_flush(void*c){struct state_io*io=c;return io->flush(io->ctx);}
#endif
''')
    patch("src/kernel.c"," d.hardware.valid=1;",'''#ifdef MOROS_VM_PREFS
 moros_pref_io pref_io={&storage,pref_read,pref_write,pref_flush};
 if(disk)moros_ui_load_preferences(&d.moros,&pref_io);
 moros_library_io library_io={&storage,library_read,library_write,pref_flush};
 if(disk){
  uint64_t g=0;moros_catalog_init(&moros_scratch,scratch_records,scratch_fields,256);
  int r=moros_library_load(&library_io,&moros_library,&moros_scratch,library_workspace,sizeof library_workspace,&g);
  moros_ui_refresh_catalog(&d.moros);moros_ui_library_state(&d.moros,r>=0,r<0?MPS_ERROR:r?MPS_SAVED:MPS_READY,g);
 }
#endif
 d.hardware.valid=1;''')
    patch("src/kernel.c","if(d.notes_open){if(!keyboard_editor_byte","if(d.notes_open||d.moros_open){if(!keyboard_editor_byte")
    patch("src/kernel.c"," if(ch){if(!desktop_note_char"," if(d.moros_open){if(ch)moros_ui_char(&d.moros,ch,d.w,d.h,0,0);\n#ifdef MOROS_VM_PREFS\n else if(a==SAVE&&d.moros.view==MV_SETTINGS&&disk)moros_ui_save_preferences(&d.moros,&pref_io);\n else if(a==SAVE&&disk&&!d.moros.modal&&d.moros.library_storage&&(d.moros.view==MV_HOME||d.moros.view==MV_LIBRARY||d.moros.view==MV_EMULATION)){uint64_t g=d.moros.library_generation;int r=moros_library_save(&library_io,&moros_library,&moros_scratch,library_workspace,sizeof library_workspace,&g);moros_ui_library_state(&d.moros,1,r==1?MPS_SAVED:MPS_ERROR,g);}\n#endif\n else desktop_action(&d,a);}\n else if(ch){if(!desktop_note_char")
    patch("src/kernel.c",'log("VORAMNIA: INPUT APPLIED\\r\\n");','value("VORAMNIA: MOROS OPEN ",d.moros_open);value("VORAMNIA: MOROS VIEW ",d.moros.view);value("VORAMNIA: MOROS QUERY LENGTH ",d.moros.query_length);value("VORAMNIA: MOROS DENSITY ",d.moros.density);value("VORAMNIA: MOROS PREF STATUS ",d.moros.pref_status);value("VORAMNIA: MOROS PREF GENERATION ",d.moros.pref_generation);value("VORAMNIA: MOROS LIBRARY GENERATION ",d.moros.library_generation);value("VORAMNIA: MOROS LIBRARY COUNT ",d.moros.count);value("VORAMNIA: MOROS LIBRARY STATUS ",d.moros.library_status);value("VORAMNIA: MOROS MODAL ",d.moros.modal);value("VORAMNIA: MOROS PALETTE ",d.moros.palette);value("VORAMNIA: MOROS FINISH ",d.moros.finish);value("VORAMNIA: MOROS PROFILE USED ",d.moros.profiles.slot[0].used);value("VORAMNIA: MOROS PROFILE PALETTE ",d.moros.profiles.slot[0].appearance.palette);value("VORAMNIA: MOROS ACCENT ",d.moros.accent);value("VORAMNIA: MOROS CONTROLS LOW ",(unsigned)d.moros.controls);value("VORAMNIA: MOROS CONTROLS HIGH ",(unsigned)(d.moros.controls>>32));value("VORAMNIA: MOROS PROFILE ACCENT ",d.moros.profiles.slot[0].appearance.accent);value("VORAMNIA: MOROS FIRST FAVORITE ",d.moros.count?d.moros.games[0].favorite:0);log("VORAMNIA: INPUT APPLIED\\r\\n");')
    patch("src/graphics.c",'#include "graphics.h"','#include "graphics.h"\n#include "moros_owner_icons.h"')
    patch("src/graphics.c","static const char*names[ICON_COUNT]",'''#if MOROS_OWNER_ICONS
static void owner_icon_draw(int x,int y,int size,const uint32_t*data,uint32_t bg){
 for(int j=0;j<size;j++)for(int i=0;i<size;i++){
  uint32_t v=data[j*size+i],a=v>>24;if(!a)continue;
  uint32_t out=0;
  for(unsigned shift=0;shift<=16;shift+=8)out|=((((v>>shift)&255u)*a+((bg>>shift)&255u)*(255u-a)+127u)/255u)<<shift;
  rect(x+i,y+j,1,1,out);
 }
}
#endif
static const char*names[ICON_COUNT]''')
    patch("src/graphics.c","rect(x+35,y+10,42,42,0x0e1323);",'''
#if MOROS_OWNER_ICONS
 if(i==0||i==1){owner_icon_draw(x+32,y+6,48,i==0?owner_naroth:owner_aether,sel?0x272345:0x151b2e);text(x+8,y+62,names[i],2,0xe5e8f6);return;}
#endif
 rect(x+35,y+10,42,42,0x0e1323);''')
    patch("src/graphics.c","static void text(int x,int y",'''static int moros_visible(int x,int y,int w,int h){return x<cx1&&y<cy1&&x+w>cx0&&y+h>cy0;}
static void moros_row(int x,int y,const uint32_t*p,int n){
 if(y<cy0||y>=cy1)return;
 if(x<cx0){int skip=cx0-x;if(skip>=n)return;p+=skip;n-=skip;x=cx0;}
 if(x+n>cx1)n=cx1-x;
 if(n<=0)return;
 volatile uint32_t*q=(volatile uint32_t*)(uintptr_t)fb->framebuffer+(size_t)y*fb->stride+x;
 writes+=(uint64_t)n;
 if(fb->format==1)for(int i=0;i<n;i++)q[i]=p[i]&0xffffffu;
 else for(int i=0;i<n;i++)q[i]=pixel(p[i]);
}
static void text(int x,int y''')
    patch("src/graphics.c",'text(w-SETTINGS_BUTTON_W-NOTES_BUTTON_W+8,12,"NOTES",2,0xe5e8f6);','text(w-SETTINGS_BUTTON_W-NOTES_BUTTON_W+8,12,"NOTES",2,0xe5e8f6);rect(w-SETTINGS_BUTTON_W-NOTES_BUTTON_W-104,4,100,32,0x292542);text(w-SETTINGS_BUTTON_W-NOTES_BUTTON_W-94,12,"MOROS",2,0x80d9e9);')
    patch("src/graphics.c",'text(w-SETTINGS_BUTTON_W-NOTES_BUTTON_W-94,12,"MOROS",2,0x80d9e9);','''
#if MOROS_OWNER_ICONS
 owner_icon_draw(w-SETTINGS_BUTTON_W-NOTES_BUTTON_W-101,8,24,owner_moros,0x292542);text(w-SETTINGS_BUTTON_W-NOTES_BUTTON_W-72,14,"MOROS",1,0x80d9e9);
#else
 text(w-SETTINGS_BUTTON_W-NOTES_BUTTON_W-94,12,"MOROS",2,0x80d9e9);
#endif
 ''')
    patch("src/graphics.c","for(int i=0;i<ICON_COUNT;i++)if(i!=d->selected)icon_draw(d,i);icon_draw(d,d->selected);","for(int i=0;i<ICON_COUNT;i++){if(i!=d->selected)icon_draw(d,i);}icon_draw(d,d->selected);")
    patch("src/graphics.c","if(d->notes_open)notes_draw(d);if(d->mouse_visible)","if(d->notes_open)notes_draw(d);if(d->moros_open){const moros_painter p={rect,text,moros_row,moros_visible};moros_ui_draw(&d->moros,w,h,&p);}if(d->mouse_visible)")
    patch("src/graphics.c","if(old->w!=d->w||old->h!=d->h){draw_desktop","if(old->w!=d->w||old->h!=d->h){draw_desktop")
    patch("src/graphics.c","fb=b;writes=0;if(old->notes_open","fb=b;writes=0;if(old->moros_open!=d->moros_open||(d->moros_open&&old->moros.revision!=d->moros.revision)){moros_damage_rect damage[2];if(old->moros_open&&d->moros_open&&moros_ui_selection_damage(&old->moros,&d->moros,d->w,d->h,damage)==2){for(unsigned k=0;k<2;k++)region(d,damage[k].x,damage[k].y,damage[k].w,damage[k].h);}else{int x,y,w,h,ox,oy,ow,oh;moros_ui_bounds(&d->moros,d->w,d->h,&x,&y,&w,&h);moros_ui_bounds(&old->moros,d->w,d->h,&ox,&oy,&ow,&oh);if(old->moros_open&&d->moros_open&&(x!=ox||y!=oy||w!=ow||h!=oh))region(d,ox,oy,ow,oh);region(d,d->moros_open?x:ox,d->moros_open?y:oy,d->moros_open?w:ow,d->moros_open?h:oh);}}if(old->notes_open")
    patch("src/virtio_state.c","return ((s>=1&&s<=4)||s==6)&&operation(1,s,(void*)p);",'''#ifdef MOROS_VM_PREFS
 if(s>=1032u&&s<2048u)return operation(1,s,(void*)p);
#endif
 return ((s>=1&&s<=4)||s==6)&&operation(1,s,(void*)p);'''.replace("#ifdef","\n#ifdef"))
    patch("Makefile","SOURCES := boot desktop graphics","SOURCES := moros_native moros_catalog moros_prefs moros_library_store moros_art moros_ui boot desktop graphics")
    patch("Makefile","CFLAGS += -DVORAMNIA_VM_STORAGE","CFLAGS += -DVORAMNIA_VM_STORAGE\nifeq ($(MOROS_VM_PREFS),1)\nCFLAGS += -DMOROS_VM_PREFS\nendif")
    patch("Makefile",'\"$(VM_STORAGE)\" > build/.mode.new','\"$(VM_STORAGE):$(MOROS_VM_PREFS)\" > build/.mode.new')
    # All host targets that link desktop must link the two new modules.
    f=root/"Makefile";changes[f]=changes[f].replace("src/desktop.c","src/desktop.c src/moros_native.c src/moros_catalog.c src/moros_prefs.c src/moros_library_store.c src/moros_art.c src/moros_ui.c")
    for name in ("moros_native.h","moros_native.c","moros_catalog.h","moros_catalog.c","moros_prefs.h","moros_prefs.c","moros_library_store.h","moros_library_store.c","moros_art.h","moros_art.c","moros_ui.h","moros_ui.c"):
        dest=root/"src"/name
        if dest.exists():raise ValueError("Refusing to overwrite "+name)
        changes[dest]=(HERE/name).read_text(encoding="utf-8")
    for f,data in changes.items():f.write_text(data,encoding="utf-8")
    print("Staged native Moros on exact review baseline; no remote modifications.")
if __name__=="__main__":
    ap=argparse.ArgumentParser();ap.add_argument("checkout");ap.add_argument("--owner-assets",type=Path);args=ap.parse_args();stage(args.checkout,args.owner_assets)
