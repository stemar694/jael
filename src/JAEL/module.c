// SPDX-License-Identifier: GPL-3.0-only
#include "hb_module.h"
#include "horn.h"
static const hb_host_t *host;
static Play state, channel[2];
static volatile unsigned active;
static uint8_t keys[128],velocity[128];
static int count,focus,notice;
static uint32_t last,changed;
static uint16_t screen[240*240];
static void publish(void){
    unsigned next=active^1;
    channel[next]=state;
    __asm__ volatile("":::"memory");
    active=next;
}
#include "loop.h"
static int init(const hb_host_t *h){
    host=h;
    prepare();reset_loop();
    count=0;
    state=(Play){.key=60,.patch=factory[0]};
    if(h->bank_load && !h->bank_load(&state.patch,sizeof state.patch)){
        for(int i=0;i<PARAMS;i++) if(state.patch.value[i]>(i==VOICE?3:100)) state.patch=factory[0];
    }
    publish();
    return 0;
}
static void release(void){count=0;state.velocity=0;publish();}
static void note(uint32_t ch,uint32_t k,uint32_t v){
    (void)ch;
    if(k>127 || v>127)return;
    int overlap=count>0;
    for(int i=0;i<count;i++)if(keys[i]==k){
        --count;
        for(int j=i;j<count;j++) keys[j]=keys[j+1];
        break;
    }
    if(v){ keys[count++]=k;velocity[k]=v; }
    if(count){
        if(v || state.key!=keys[count-1]){
            state.key=keys[count-1];
            state.velocity=velocity[state.key];
            state.slur=overlap;state.pressure=0;
            state.serial++;
        }
    }else state.velocity=0;
    publish();
}
static void cc(uint32_t ch,uint32_t n,uint32_t v){
    (void)ch;
    if(n==120 || n==123)release();
    if(n==1)state.mod=v;
    if(n==2 || n==11)state.patch.value[BREATH]=v*100/127;
    publish();
}
static void midi(uint32_t st,uint32_t a,uint32_t b){
    unsigned kind=st&240;
    if(kind==144 || kind==128)note(st&15,a,kind==128?0:b);
    if(kind==176)cc(st&15,a,b);
    if(kind==208 || (kind==160 && a==(unsigned)state.key)){
        state.pressure=kind==208?a:b;
        publish();
    }
    if((st&240)==224){state.bend=(int)(a+128*b)-8192;publish();}
}
static unsigned adjust(unsigned v,int d,unsigned lo,unsigned hi){
    int x=(int)v+d;
    return x<(int)lo?lo:x>(int)hi?hi:(unsigned)x;
}
static void ui(uint32_t e,int32_t d){
    unsigned id=HB_EV_ID(e);
    unsigned kind=HB_EV_KIND(e);
    if(id==HB_BTN_REC && kind==HB_EV_BTN_DOWN){
        if(!rec_down){rec_down=1;rec_time=host->ms();}
        return;
    }
    if(id==HB_BTN_REC && kind==HB_EV_BTN_UP && rec_down){
        rec_down=0;
        post(host->ms()-rec_time>=900?CLEAR:REC_TAP);return;
    }
    if(kind==HB_EV_BTN_DOWN && id==HB_BTN_PLAY){post(TOGGLE);return;}
    if(kind==HB_EV_BTN_DOWN && id==HB_BTN_SEQ){page=!page;return;}
    if(page && kind==HB_EV_ENC){
        if(id==HB_ENC_SELECT){tempo=adjust(tempo,d,40,220);return;}
        if(id==HB_ENC_ALGORITHM){
            if((view&7)==EMPTY)length=adjust(length,d,1,MAX_BARS);
            return;
        }
        if(id==HB_ENC_KNOB1){click=adjust(click,d,0,2);return;}
    }
    if(id==HB_BTN_FX && (HB_EV_KIND(e)==HB_EV_BTN_DOWN || HB_EV_KIND(e)==HB_EV_BTN_UP)){
        state.fall=HB_EV_KIND(e)==HB_EV_BTN_DOWN;
        publish();return;
    }
    if(HB_EV_KIND(e)==HB_EV_BTN_DOWN && id==HB_BTN_SAVE){
        notice=host->bank_save && !host->bank_save(&state.patch,sizeof state.patch)?1:-1;
        changed=host->ms();return;
    }
    if(HB_EV_KIND(e)!=HB_EV_ENC || id>6)return;
    static const int map[]={ATTACK,SLIDE,BREATH,EDGE,SHAKE,ROOM,VOICE};
    focus=map[id]; changed=host->ms();notice=0;
    int x=state.patch.value[focus]+d;
    if(focus==VOICE)state.patch=factory[(x%4+4)%4];
    else state.patch.value[focus]=x<0?0:x>100?100:x;
    publish();
}
static void block(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t c){
    c=(c<<8)|(c>>8);
    for(unsigned j=y;j<y+h && j<240;j++)
        for(unsigned i=x;i<x+w && i<240;i++)screen[j*240+i]=c;
}
#include "art.h"
static void transport(unsigned snapshot,int settings,int clearing){
    static const char *names[]={"READY","COUNT IN","RECORD","PLAY","DUB NEXT","OVERDUB","PAUSE"};
    unsigned mode=snapshot&7, tracks=(snapshot>>3)&3;
    unsigned bars=mode==EMPTY?length:(snapshot>>5)&15;
    unsigned tick=(snapshot>>9)&4095, beat=tick/PPQ%4;
    unsigned total=mode==COUNT_IN?BAR:bars*BAR;
    unsigned ink=mode==RECORD || mode==DUB ? 0xfbd5:0x67ba;
    char bpm[]={'0'+tempo/100,'0'+tempo/10%10,'0'+tempo%10,' ','B','P','M',' ',' ','0'+bars,' ','B','A','R','S',0};
    if(bars==1)bpm[14]=0;
    caption(157,bpm+(tempo<100),3,0xff35);
    const char *label=clearing?"RELEASE TO CLEAR":(snapshot&(1u<<21))?"CLOSING":
        mode==PLAYING && tracks==2?"PLAY DUET":names[mode];
    caption(179,label,3,ink);
    for(unsigned i=0;i<4;i++)block(24+49*i,200,45,6,mode && i==beat?ink:0x390e);
    block(24,211,192,3,0x390e);
    block(24,211,tick*192/total,3,ink);
    if(settings)caption(222,click==0?"CLICK COUNT ONLY":click==1?"CLICK RECORD":"CLICK ALWAYS",2,0xffff);
    else caption(222,mode==COUNT_IN?"GET READY":tracks==2?"TWO LAYERS":"SEQ SETTINGS",2,0xffff);
}
static void vinyl(unsigned snapshot){
    int tick=(snapshot>>9)&4095;
    for(int y=-55;y<=55;y++){
        for(int x=-55;x<=55;x++){
            int r=x*x+y*y;
            if(r>3025)continue;
            int color=r<400?0x81d0:r>2840?0xa9d0:((r/170)%3==0?0x390e:0x18a7);
            block(112+x,93+y,1,1,color);
        }
    }
    static const int8_t circle[16]={0,18,33,43,47,43,33,18,0,-18,-33,-43,-47,-43,-33,-18};
    int a=tick/16%16;
    block(110+circle[a],91-circle[(a+4)%16],4,4,0xff35);
}
static void draw(uint32_t full){
    uint32_t now=host->ms();
    if(!full && now-last<65)return;
    last=now;
    const char *names[]={"OPEN","FLUGEL","CUP MUTE","LEAD"};
    const char *knobs[]={"BREATH","EDGE","VIBRATO","ROOM","ATTACK","GLIDE","PRESET"};
    block(0,0,240,240,0);
    block(12,19,69,2,0xfcc6);block(159,19,69,2,0xfcc6);
    caption(11,"JAEL",4,0xff35);
    unsigned snapshot=view;
    int clearing=rec_down && now-rec_time>=900;
    int sounding=state.velocity || ((snapshot&7)!=PAUSE && (snapshot>>22));
    if(page || (snapshot&7))vinyl(snapshot);
    int dy=sounding?(now/260)%2:2;
    solo(25,37+dy,5);
    sound_rays(25,37+dy,5,sounding?1+(now/100)%3:0);
    if(page || (snapshot&7) || clearing){
        transport(snapshot,page,clearing);
        host->blit(0,0,240,240,screen);return;
    }
    caption(158,names[state.patch.value[VOICE]],4,0x67ba);
    int edit=now-changed<1500 && (notice || (changed && focus!=VOICE));
    caption(189,edit?(notice?(notice>0?"SAVED":"SAVE ERROR"):knobs[focus]):state.fall?"FALL":"HER SOLO",3,0xfbd5);
    for(int i=0;i<6;i++){
        unsigned x=12+36*i;
        block(x,216,31,6,0x390e);
        block(x,216,(31*state.patch.value[i]+50)/100,6,edit && i==focus?0xffff:0xfcc6);
    }
    host->blit(0,0,240,240,screen);
}
HB_DESC={HB_ABI,"JAEL",init,release,note,cc,render,ui,draw,0,0,HB_F_SCREEN,midi,0};
