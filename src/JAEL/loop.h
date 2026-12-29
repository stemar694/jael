// SPDX-License-Identifier: GPL-3.0-only
/* The audio thread owns transport and tape. The UI posts button events
   and reads a snapshot. One tick is 1/64 of a quarter, independent of BPM. */
enum { PPQ=64, BAR=4*PPQ, MAX_BARS=8, CLOCK_LIMIT=60*RATE };
enum { EMPTY, COUNT_IN, RECORD, PLAYING, ARMED, DUB, PAUSE };
enum { REC_TAP=1, TOGGLE, CLEAR };
typedef struct { uint8_t key, velocity, pressure, bend; } Frame;
typedef struct {
    int mode, tick, phase, bars, tracks, close, pending, last_serial;
    Play part[2];
} Transport;
static Frame tape[2][BAR*MAX_BARS];
static Transport loop;
static volatile unsigned tempo, length, click, view, read_at, write_at;
static volatile uint8_t events[8];
static int page,rec_down;
static uint32_t rec_time;
static void reset_loop(void){
    loop=(Transport){0};
    tempo=100; length=2; click=1; page=rec_down=0;
    read_at=write_at=view=0;
}
static void post(unsigned e){
    unsigned next=(write_at+1)%8;
    if(next!=read_at){ events[write_at]=e;write_at=next; }
}
static void command(unsigned e){
    if(e==CLEAR){
        loop=(Transport){0};
        return;
    }
    if(e==TOGGLE){
        if(loop.mode==COUNT_IN)loop=(Transport){0};
        else if(loop.mode==PAUSE)loop.mode=PLAYING;
        else if(loop.mode==PLAYING || loop.mode==ARMED)loop.mode=PAUSE;
        else if(loop.mode==RECORD || loop.mode==DUB)loop.close=1;
        return;
    }
    switch(loop.mode){
    case EMPTY:
        loop=(Transport){.mode=COUNT_IN,.bars=length,.pending=1};
        break;
    case COUNT_IN: loop=(Transport){0}; break;
    case RECORD: loop.close=1; break;
    case PLAYING: if(loop.tracks==1)loop.mode=ARMED; break;
    case ARMED: loop.mode=PLAYING; break;
    case DUB: loop.close=1; break;
    }
}
static void next_tick(void){
    loop.pending=1;
    loop.tick++;
    if(loop.mode==COUNT_IN){
        if(loop.tick==BAR){loop.mode=RECORD;loop.tick=0;}
        return;
    }
    if(loop.mode==RECORD && loop.close && loop.tick%BAR==0)
        loop.bars=loop.tick/BAR;
    if(loop.tick<loop.bars*BAR)return;
    loop.tick=0;
    if(loop.mode==RECORD || loop.mode==DUB){
        loop.tracks++;
        loop.mode=PLAYING;
        loop.close=0;
    }else if(loop.mode==ARMED)loop.mode=DUB;
}
static int tick_event(Play live){
    loop.pending=0;
    int pos=loop.tick;
    if(loop.mode==RECORD || loop.mode==DUB){
        int onset=live.velocity && (!pos || live.serial!=loop.last_serial);
        /* On a second tap during the overdub, fill the remainder with rests. */
        if(loop.mode==DUB && loop.close)live.velocity=0;
        tape[loop.tracks][pos]=(Frame){
            live.key | (live.fall<<7),live.velocity | (onset<<7),
            live.pressure | (live.slur<<7),(live.bend+8192)>>6};
        loop.last_serial=live.serial;
    }
    for(int t=0;t<loop.tracks;t++){
        Frame f=tape[t][pos];
        Play *p=&loop.part[t];
        p->key=f.key&127; p->fall=f.key>>7;
        p->velocity=f.velocity&127; p->pressure=f.pressure&127;
        p->bend=f.bend*64-8192;
        p->slur=pos && (f.pressure>>7);
        if(f.velocity&128)p->serial++;
    }
    int sound=loop.mode==COUNT_IN || (click && (click==2 || loop.mode==RECORD || loop.mode==DUB));
    return sound && pos%PPQ==0 ? (pos%BAR==0?2:1) : 0;
}
static void render(int32_t *out,uint32_t n){
    Play live=channel[active];
    while(read_at!=write_at){
        command(events[read_at]);read_at=(read_at+1)%8;
    }
    unsigned rate=tempo*PPQ;
    while(n){
        unsigned span=n>256?256:n;
        int running=loop.mode!=EMPTY && loop.mode!=PAUSE;
        int pulse=running && loop.pending?tick_event(live):0;
        if(running){
            unsigned until=(CLOCK_LIMIT-loop.phase+rate-1)/rate;
            if(span>until)span=until;
        }
        for(int i=0;i<2;i++){
            loop.part[i].patch=live.patch;
            loop.part[i].mod=live.mod;
        }
        HB_FAR(ensemble)(out,span,live,loop.part,running?loop.tracks:0,pulse);
        out+=span*2;n-=span;
        if(running){
            loop.phase+=span*rate;
            if(loop.phase>=CLOCK_LIMIT){
                loop.phase-=CLOCK_LIMIT;
                next_tick();
            }
        }
    }
    view=loop.mode|(loop.tracks<<3)|(loop.bars<<5)|(loop.tick<<9)|
         (loop.close<<21)|((!!(loop.part[0].velocity || loop.part[1].velocity))<<22);
}
