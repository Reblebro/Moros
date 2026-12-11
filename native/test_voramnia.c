#include "desktop.h"
#include "graphics.h"
#include "input.h"
#include <assert.h>
#include <stdlib.h>
int main(void){
    struct desktop d,old;struct keyboard k={0};enum action a;
    desktop_init(&d,640,480);
    assert(!d.moros_open);
    moros_catalog cat;moros_game rows[4];moros_fields fields[4];
    assert(moros_catalog_init(&cat,rows,fields,4));
    assert(moros_catalog_import_archive(&cat,"wii","Wii Game","/games/test.wbfs")==MC_ADDED);
    moros_ui_bind_catalog(&d.moros,&cat);assert(d.moros.count==1);
    assert(keyboard_byte(&k,0x42,&a)&&a==MOROS);
    desktop_action(&d,a);assert(d.moros_open);
    desktop_action(&d,NEXT);assert(d.moros.view==MV_LIBRARY);
    moros_ui_char(&d.moros,'A',d.w,d.h,0,0);assert(d.moros.query_length==1);
    unsigned long n=640ul*480ul;
    uint32_t* pixels=calloc(n,sizeof(*pixels));assert(pixels);
    struct boot_info b={0};
    b.width=640;b.height=480;b.stride=640;b.format=1;b.framebuffer=(uintptr_t)pixels;b.framebuffer_size=n*4;
    draw_desktop(&b,&d);assert(graphics_writes()>0);
    old=d;
    desktop_action(&d,CLOSE_SETTINGS);assert(!d.moros_open);
    redraw_desktop(&b,&old,&d);assert(graphics_writes()>0);
    free(pixels);return 0;
}
