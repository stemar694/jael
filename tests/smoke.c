#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include "../src/JAEL/module.c"
static uint32_t now=400;
static uint32_t ms(void){return now;}
static void blit(int32_t x,int32_t y,int32_t w,int32_t h,const uint16_t *p){
    assert(w==240 && h==240 && p[19*240+16]);
}
#include "timing.h"
int main(void){
    hb_host_t h={.ms=ms,.blit=blit};
    init(&h);
    draw(1);
    midi(0x90,60,98); assert(state.velocity==98);
    midi(0xa0,60,99); assert(state.pressure==99);
    midi(0x80,60,22); assert(!state.velocity);
    ui(HB_EV_BTN_DOWN|HB_BTN_FX,0); assert(state.fall);
    ui(HB_EV_BTN_UP|HB_BTN_FX,0); assert(!state.fall);
    note(0,55,90);note(0,69,100);note(0,69,0);
    assert(state.key==55 && state.slur);
    release();
    for(int v=0;v<4;v++){
        if(v)ui(HB_EV_ENC|HB_ENC_PRESETS,1);
        assert(state.patch.value[VOICE]==v);
        note(0,69,110);
        int peak=0,cross=0,prev=0;
        for(int i=0;i<500;i++){
            int32_t b[256]={0};
            if(i==275) note(0,69,0);
            render(b,128);
            for(int j=0;j<256;j+=2){
                int y=b[j]; assert(abs(y)<=28000);
                if(abs(y)>peak)peak=abs(y);
                if(i>100 && i<270 && prev<0 && y>=0) cross++;
                prev=y;
                if(i>490)assert(abs(y)<20);
            }
        }
        assert(peak>1500 && cross>100);
    }
    for(int i=0;i<128;i++){int32_t b[512]={0};note(0,i,127);render(b,256);}
    for(int i=127;i>=0;i--)note(0,i,0);
    assert(!count && !state.velocity);
    timing();
    puts("JAEL host tests passed");
}
