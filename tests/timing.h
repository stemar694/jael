static void run(int n){
    while(n){
        int32_t b[512]={0};
        unsigned span=n>256?256:n;
        render(b,span); n-=span;
        for(int i=0;i<2*span;i++)assert(abs(b[i])<=28000);
    }
}
static void rec(unsigned ms){
    ui(HB_EV_BTN_DOWN|HB_BTN_REC,0);
    now+=ms;
    ui(HB_EV_BTN_UP|HB_BTN_REC,0);
}
static void timing(void){
    reset_loop();
    ui(HB_EV_BTN_DOWN|HB_BTN_SEQ,0);
    ui(HB_EV_ENC|HB_ENC_SELECT,20);
    ui(HB_EV_ENC|HB_ENC_ALGORITHM,-1);
    assert(tempo==120 && length==1);
    rec(50);run(RATE*2-1);assert(loop.mode==COUNT_IN);
    run(1);assert(loop.mode==RECORD);
    note(0,60,90);run(RATE);note(0,60,0);run(RATE);
    assert(loop.mode==PLAYING && loop.tick==0 && loop.tracks==1);
    run(1);assert(loop.part[0].velocity==90);
    rec(60);run(RATE*2-1);assert(loop.mode==DUB);
    note(0,67,112);run(RATE);note(0,67,0);run(RATE+1);
    assert(loop.tracks==2 && loop.part[1].key==67 && loop.part[0].key==60);
    assert(loop.part[0].velocity && loop.part[1].velocity);
    ui(HB_EV_BTN_DOWN|HB_BTN_PLAY,0);run(10000);
    assert(loop.mode==PAUSE && loop.tick==0);
    ui(HB_EV_ENC|HB_ENC_SELECT,-60);
    ui(HB_EV_BTN_DOWN|HB_BTN_PLAY,0);run(4*RATE-1);
    assert(loop.tick==0 && loop.phase==PPQ*120-PPQ*60);
    rec(950);run(1);assert(!loop.tracks && loop.mode==EMPTY);
    tempo=120;length=8;rec(60);run(2*RATE+400);
    rec(60);run(2*RATE-400);assert(loop.bars==1 && loop.mode==PLAYING);
    rec(1000);run(1);
    tempo=137;rec(60);
    run(60*RATE);
    assert(loop.tick==((137-4)%32)*PPQ && !loop.phase && loop.tracks==1);
    draw(1);
    puts("Count-in, two layers, pause, tempo, clear, early close and clock drift passed");
}
