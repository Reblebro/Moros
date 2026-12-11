#!/usr/bin/env python3
"""Prepare Moros on the pinned Voramnia desktop review baseline, in a disposable checkout.
No remote writes, storage schema changes, networking, installation or execution of games."""
import argparse
from pathlib import Path
import subprocess

PIN = "97f9368f597f6b4abdde52e0c4c262f9f2a52b8754081c9a3c74c71260fc8799"
HERE = Path(__file__).resolve().parent
def stage(root):
    root=Path(root).resolve()
    actual=subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip()
    if actual!=PIN:raise ValueError("Unsupported Voramnia baseline; rebase with Lilly first.")
    if subprocess.check_output(["git","-C",str(root),"status","--porcelain"],text=True).strip():
        raise ValueError("Use a clean, disposable review checkout.")
    changes={}
    def patch(path,a,b):
        f=root/path
        data=changes.get(f)
        if data is None:data=f.read_text(encoding="utf-8")
        if data.count(a)!=1:raise ValueError("Anchor mismatch: "+path+" / "+a[:80])
        changes[f]=data.replace(a,b,1)
    patch("src/desktop.h",'#include "offline_update.h"','#include "offline_update.h"\n#include "moros_ui.h"')
    patch("src/desktop.h","struct desktop { int w,h,selected,step;","struct desktop { unsigned moros_open; moros_ui moros; int w,h,selected,step;")
    patch("src/desktop.h","CANCEL_UPDATE };","CANCEL_UPDATE, MOROS };")
    patch("src/desktop.c","d->w=w;d->h=h;d->selected=0;","moros_ui_init(&d->moros);d->moros_open=0;d->w=w;d->h=h;d->selected=0;")
    patch("src/desktop.c","void desktop_action(struct desktop*d,enum action a){",'''void desktop_action(struct desktop*d,enum action a){
 if(a==MOROS){d->moros_open=!d->moros_open;d->notes_open=0;d->settings_open=0;d->drag=-1;return;}
 if(d->moros_open){
  enum moros_key key;
  switch(a){case NEXT:key=MK_NEXT;break;case PREVIOUS:key=MK_PREV;break;
   case LEFT:key=MK_LEFT;break;case RIGHT:key=MK_RIGHT;break;case UP:key=MK_UP;break;
   case DOWN:key=MK_DOWN;break;case CLOSE_SETTINGS:key=MK_ESCAPE;break;default:return;}
  if(moros_ui_key(&d->moros,key,d->w,d->h,0,0))d->moros_open=0;
  return;
 }''')
    patch("src/desktop.c","case CANCEL_UPDATE:return;","case CANCEL_UPDATE:case MOROS:return;")
    patch("src/desktop.c","d->my=clamp(d->my+clamp(dy,-32768,32768),0,d->h-1);",'''d->my=clamp(d->my+clamp(dy,-32768,32768),0,d->h-1);
 if(d->moros_open){if((buttons&1)&&!(d->buttons&1)&&moros_ui_click(&d->moros,d->w,d->h,d->mx,d->my,0,0))d->moros_open=0;d->buttons=buttons;return;}
 if((buttons&1)&&!(d->buttons&1)&&d->my<TOP_H&&d->mx>=d->w-SETTINGS_BUTTON_W-NOTES_BUTTON_W-104&&d->mx<d->w-SETTINGS_BUTTON_W-NOTES_BUTTON_W){desktop_action(d,MOROS);d->buttons=buttons;return;}
''')
    patch("src/input.c","case 0x41:*a=CANCEL_UPDATE;break;","case 0x41:*a=CANCEL_UPDATE;break;case 0x42:*a=MOROS;break;")
    patch("src/kernel.c","static struct desktop d,old;","static struct desktop d,old;\nstatic moros_catalog moros_library;\nstatic moros_game moros_records[256];\nstatic moros_fields moros_record_fields[256];")
    patch("src/kernel.c","desktop_init(&d,b->width,b->height);","desktop_init(&d,b->width,b->height);\n moros_catalog_init(&moros_library,moros_records,moros_record_fields,256);moros_ui_bind_catalog(&d.moros,&moros_library);")
    patch("src/kernel.c","if(d.notes_open){if(!keyboard_editor_byte","if(d.notes_open||d.moros_open){if(!keyboard_editor_byte")
    patch("src/kernel.c"," if(ch){if(!desktop_note_char"," if(d.moros_open){if(ch)moros_ui_char(&d.moros,ch,d.w,d.h,0,0);else desktop_action(&d,a);}\n else if(ch){if(!desktop_note_char")
    patch("src/kernel.c",'log("VORAMNIA: INPUT APPLIED\\r\\n");','value("VORAMNIA: MOROS OPEN ",d.moros_open);value("VORAMNIA: MOROS VIEW ",d.moros.view);value("VORAMNIA: MOROS QUERY LENGTH ",d.moros.query_length);value("VORAMNIA: MOROS DENSITY ",d.moros.density);log("VORAMNIA: INPUT APPLIED\\r\\n");')
    patch("src/graphics.c",'text(w-SETTINGS_BUTTON_W-NOTES_BUTTON_W+8,12,"NOTES",2,0xe5e8f6);','text(w-SETTINGS_BUTTON_W-NOTES_BUTTON_W+8,12,"NOTES",2,0xe5e8f6);rect(w-SETTINGS_BUTTON_W-NOTES_BUTTON_W-104,4,100,32,0x292542);text(w-SETTINGS_BUTTON_W-NOTES_BUTTON_W-94,12,"MOROS",2,0x80d9e9);')
    patch("src/graphics.c","if(d->notes_open)notes_draw(d);if(d->mouse_visible)","if(d->notes_open)notes_draw(d);if(d->moros_open){const moros_painter p={rect,text};moros_ui_draw(&d->moros,w,h,&p);}if(d->mouse_visible)")
    patch("src/graphics.c","if(old->w!=d->w||old->h!=d->h){draw_desktop","if(old->w!=d->w||old->h!=d->h||old->moros_open!=d->moros_open||(d->moros_open&&old->moros.revision!=d->moros.revision)){draw_desktop")
    patch("Makefile","SOURCES := boot desktop graphics","SOURCES := moros_native moros_catalog moros_ui boot desktop graphics")
    # All host targets that link desktop must link the two new modules.
    f=root/"Makefile";changes[f]=changes[f].replace("src/desktop.c","src/desktop.c src/moros_native.c src/moros_catalog.c src/moros_ui.c")
    for name in ("moros_native.h","moros_native.c","moros_catalog.h","moros_catalog.c","moros_ui.h","moros_ui.c"):
        dest=root/"src"/name
        if dest.exists():raise ValueError("Refusing to overwrite "+name)
        changes[dest]=(HERE/name).read_text(encoding="utf-8")
    for f,data in changes.items():f.write_text(data,encoding="utf-8")
    print("Staged native Moros on exact review baseline; no remote modifications.")
if __name__=="__main__":
    ap=argparse.ArgumentParser();ap.add_argument("checkout");stage(ap.parse_args().checkout)
