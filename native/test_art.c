#include "moros_art.h"
#include <assert.h>
static uint32_t out[64][64];static unsigned calls;
static void row(int x,int y,const uint32_t*p,int n){
    assert(x>=0&&y>=0&&x+n<=64&&y<64&&n>0);calls++;
    for(int k=0;k<n;k++)out[y][x+k]=p[k]&0xffffffu;
}
int main(void){
    const uint32_t a[]={0x000000,0xffffff,0xffffff,0x000000};
    moros_image i={a,2,2,2,4};
    int x,y,w,h;assert(moros_art_fit(&i,0,0,12,6,&x,&y,&w,&h)&&x==3&&y==0&&w==6&&h==6);
    assert(moros_art_draw(&i,0,0,1,1,row)&&out[0][0]==0x808080);
    assert(moros_art_draw(&i,0,0,3,3,row)&&out[1][1]==0x808080&&out[0][0]==0);
    calls=0;assert(moros_art_draw(&i,0,0,2,2,row)&&calls==2&&out[0][1]==0xffffff);
    const uint32_t p[]={0xff0000,0x00ff00,0x0000ff,0xffffff};
    moros_image wide={p,4,1,4,4};
    assert(moros_art_fit(&wide,0,0,20,20,&x,&y,&w,&h)&&x==0&&y==7&&w==20&&h==5);
    assert(moros_art_draw(&wide,0,0,2,1,row)&&out[0][0]==0x808000&&out[0][1]==0x8080ff);
    i.count=3;assert(!moros_art_draw(&i,0,0,3,3,row));
}
