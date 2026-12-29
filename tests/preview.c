#include <stdio.h>
#include "../src/JAEL/horn.h"
static void block(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t c){
    printf("<rect x='%u' y='%u' width='%u' height='%u' fill='#%02x%02x%02x'/>",x,y,w,h,
        (c>>11)*255/31,((c>>5)&63)*255/63,(c&31)*255/31);
}
#include "../src/JAEL/art.h"
int main(void){
    solo(0,0,1); sound_rays(0,0,1,3);
    prepare();
    for(int v=0;v<4;v++){
        Play p={.key=60,.velocity=105,.serial=1+v,.patch=factory[v]};
        char name[]="build/0.raw"; name[6]+=v;
        FILE *f=fopen(name,"wb");
        if(!f)return 1;
        for(int i=0;i<600;i++){
            int32_t buf[256]={0};
            if(i==300)p.fall=1;
            if(i==413)p.velocity=0;
            horn(buf,128,p);
            for(int j=0;j<256;j+=2){
                int16_t sample=(buf[j]+buf[j+1])/2;
                fwrite(&sample,2,1,f);
            }
        }
        fclose(f);
    }
}
