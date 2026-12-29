// SPDX-License-Identifier: GPL-3.0-only
#include "horn.h"
#include <math.h>
#include <string.h>

const Patch factory[4]={
    {{84,56,28,28,14,24,0}}, {{88,28,38,38,30,44,1}},
    {{82,74,20,19,7,18,2}}, {{95,92,16,24,4,10,3}}
};
/* Build paired soft and brassy cycles. The bell's broad resonances stay
   near the same frequencies while the lip fundamental changes register. */
enum { N=1024, BANDS=7 };
static int16_t waves[4][BANDS][2][N], sine[N];
static float freq[128];
static int32_t steps[128],room[2][2671];
static struct {
    int32_t pitch,env,lip,depth,air,tongue,scoop,mix,drop;
    uint32_t phase,vibrato;
    int pos, serial;
    uint32_t seed;
} voices[3];
static int layer[256], click_left, accent;
#define s voices[index]
static float peak(float x){return 1.f/(1.f+x*x);}
void prepare(void)
{
    memset(voices,0,sizeof voices);
    click_left=0;
    memset(room,0,sizeof room);
    for(int index=0;index<3;index++)s.seed=0x6a61656cu+index; /* jael */
    for(int i=0;i<128;i++) freq[i]=440.f*powf(2.f,(i-69)/12.f);
    for(int i=0;i<128;i++) steps[i]=(int32_t)(freq[i]*(4294967296.f/44100.f));
    for(int i=0;i<N;i++) sine[i]=(int16_t)(32767.f*sinf(6.283185307f*i/N));
    for(int v=0;v<4;v++) for(int b=0;b<BANDS;b++) for(int loud=0;loud<2;loud++){
        float buf[N]={0}, top=0, fundamental=freq[42+12*b];
        for(int k=1;k<=36 && (k==1 || k*fundamental<12900.f);k++){
            float f=k*fundamental;
            float form= v==0 ? .7f+1.4f*peak((f-1300)/750) :
                        v==1 ? .35f+1.2f*peak((f-640)/440) :
                        v==2 ? .24f+3.4f*peak((f-1740)/340) :
                               .68f+2.3f*peak((f-2700)/1150);
            float gain=form/(1.f+(k-1)*(loud?.46f:1.55f));
            gain*=peak(f/(loud?(v==1?2300.f:5800.f):1550.f));
            if(k==1) gain+=v==2?.38f:.7f;
            for(int j=0;j<N;j++)
                buf[j]+=gain*sine[(k*j+k*k*3)&1023];
        }
        for(int j=0;j<N;j++) if(fabsf(buf[j])>top) top=fabsf(buf[j]);
        for(int j=0;j<N;j++) waves[v][b][loud][j]=(int16_t)(buf[j]*18500.f/top);
    }
}

/* Keep all three lip oscillators independent, then share the stereo room. */
static inline __attribute__((always_inline))
void dry_voice(unsigned index,unsigned frames,Play play)
{
    if(!play.velocity && !s.env)return;
    const uint8_t *p=play.patch.value;
    int b=play.key/12-3;
    b=b<0?0:b>6?6:b;
    int16_t (*cycle)[N]=waves[p[VOICE]][b];
    /* Q31 envelope and Q32 wrapping phase. Pitch modulation in Q14. */
    int target=play.velocity?(28+play.velocity)*(22+p[BREATH])*110000:0;
    int hz=steps[play.key]+(steps[play.key]>>15)*((play.bend*465)>>10);
    int glide=1+(p[SLIDE]>0?5+p[SLIDE]/20:0);
    int rise=5+(p[ATTACK]>1)+(p[ATTACK]>4)+(p[ATTACK]>10)+
             (p[ATTACK]>20)+(p[ATTACK]>40)+(p[ATTACK]>75);
    int depth=p[SHAKE]*3/2+play.mod;
    if(s.serial!=play.serial){
        s.serial=play.serial;
        s.drop=0;
        if(!play.slur || s.env<10000000){
            s.pitch=hz;
            s.tongue=32767;
            s.scoop=(200+5*(127-play.velocity))<<12;
            s.depth=0;
        }
    }
    for(unsigned i=0;i<frames;i++){
        s.seed=s.seed*1664525u+1013904223u;
        int noise=(int)(s.seed>>16)-32768;
        s.air+=(noise-s.air)>>2;
        s.lip+=(noise-s.lip)>>9;
        s.env+=(target-s.env)>>(target>s.env?rise:10);
        if(s.env<0)s.env=0;
        s.pitch+=(hz-s.pitch)>>glide;
        s.vibrato+=511306u;
        s.depth+=((depth<<16)-s.depth)>>13;
        int vib=(sine[s.vibrato>>22]*(s.depth>>16))>>15;
        /* Hold FX to lower the horn by a fifth, release to recover. */
        s.drop+=((play.fall?22000000:0)-s.drop)>>13;
        int deviation=vib-(s.drop>>12)-(s.scoop>>12)+(s.lip>>6);
        s.phase+=s.pitch+(s.pitch>>14)*deviation;
        int j=s.phase>>22;
        int edge=p[EDGE]*2+play.velocity+(play.pressure>>1)+(s.tongue>>9)+(vib>>3)+(s.lip>>7)-75;
        edge=edge<0?0:edge>256?256:edge;
        int tone=cycle[0][j]+((edge*(cycle[1][j]-cycle[0][j]))>>8);
        int jet=((noise-s.air)*(165+(s.tongue>>4)))>>15;
        int dry=(s.env>>16)*(((tone*(32768-((s.tongue*85)>>8)))>>15)+jet+(s.air>>7))>>15;
        s.tongue-=(s.tongue+255)>>8;
        s.scoop-=(s.scoop+511)>>9;
        layer[i]+=dry;
    }
}

__attribute__((noinline,section(".ram_text.horn")))
void ensemble(int32_t *out,unsigned frames,Play live,const Play *part,int tracks,int click)
{
    for(unsigned i=0;i<frames;i++)layer[i]=0;
    for(int k=0;k<3;k++){
        Play sound=live;
        if(k){
            if(k<=tracks)sound=part[k-1];
            else { sound.velocity=0; sound.serial=voices[k].serial=0; }
        }
        dry_voice(k,frames,sound);
    }
    unsigned index=0;
    const uint8_t *p=live.patch.value;
    if(click){click_left=600;accent=click;}
    for(unsigned i=0;i<frames;i++){
        int dry=layer[i];
        if(dry>14500)dry=14500+(dry-14500)/5;
        if(dry< -14500)dry=-14500+(dry+14500)/5;
        s.mix+=((p[ROOM]*11796)-s.mix)>>10;
        int a=s.pos,c=a+734;
        if(c>=2671)c-=2671;
        int l=room[0][a],r=room[1][c];
        room[0][a]=dry+(r>>1);
        room[1][a]=dry-(l>>1);
        if(++s.pos==2671)s.pos=0;
        int left=dry+((s.mix>>6)*l>>15),right=dry+((s.mix>>6)*r>>15);
        if(click_left){
            int pos=(600-click_left)*(accent==2?42:28);
            int tick=(sine[pos&1023]*click_left)>>12;
            left+=tick; right+=tick; click_left--;
        }
        *out+++=left>28000?28000:left< -28000?-28000:left;
        *out+++=right>28000?28000:right< -28000?-28000:right;
    }
}

#undef s
void horn(int32_t *out,unsigned frames,Play play){
    while(frames){
        unsigned n=frames>256?256:frames;
        ensemble(out,n,play,0,0,0);
        out+=2*n;frames-=n;
    }
}
