// SPDX-License-Identifier: GPL-3.0-only
/* Three bits per row, top row first. */
static void caption(unsigned y,const char *s,unsigned scale,uint16_t color)
{
    static const char alphabet[]="0123456789%ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    static const uint16_t glyph[]={
        075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,051245,
        025755,065656,074447,065556,074647,074644,074557,055755,072227,011157,
        055655,044447,057755,065555,075557,075744,075571,075765,074717,072222,
        055557,055552,055775,055255,055222,071247
    };
    unsigned len=0;
    while (s[len]) len++;
    unsigned x=(240-(4*len-1)*scale)/2;
    for (;*s;s++,x+=4*scale) {
        unsigned i=0;
        while (alphabet[i] && alphabet[i]!=*s) i++;
        if (!alphabet[i]) continue;
        for (unsigned j=0;j<15;j++)
            if (glyph[i] & (1u<<(14-j)))
                block(x+j%3*scale,y+j/3*scale,scale,scale,color);
    }
}

/* Side profile under a stage light. Same pixel grid for LCD and loader. */
#define B(x,y,w,h,c) block(ox+(x)*z,oy+(y)*z,(w)*z,(h)*z,c)
static void solo(unsigned ox,unsigned oy,unsigned z)
{
    enum { Hair=0x390e, Light=0x81d0, Face=0xd349, Gold=0xfcc6,
           Sun=0xff35, Plum=0xa9d0, Pink=0xfbd5, Dark=0x18a7 };
    B(3,18,14,4,Plum); B(5,16,9,4,Plum); B(7,12,4,6,Face);
    B(8,16,2,2,Gold); B(4,4,10,8,Hair); B(6,3,7,2,Light);
    B(3,6,4,8,Hair); B(1,2,6,6,Hair); B(2,1,4,2,Light);
    B(0,4,2,3,Hair); B(4,3,3,1,Pink); B(4,7,2,1,Gold);
    B(7,7,7,6,Face); B(9,6,5,2,Face); B(12,5,2,2,Face);
    B(9,12,4,2,Face); B(13,9,2,1,Face); B(10,8,3,1,Dark);
    B(12,7,2,1,Dark); B(12,11,3,1,Pink); B(6,9,2,2,Face);
    B(6,11,1,3,Sun); B(7,14,1,1,Gold); B(8,12,1,2,Gold);
    B(5,18,2,4,Pink); B(11,17,1,2,Sun); B(12,19,1,1,Sun);
    B(15,10,1,3,Sun); B(16,11,10,1,Gold);
    B(18,12,1,3,Gold); B(19,15,7,1,Gold); B(25,12,1,3,Gold);
    for(int j=0;j<3;j++){B(20+2*j,9,1,6,Sun); B(20+2*j,9,1,1,0xffff);}
    B(26,10,2,3,Gold); B(28,9,2,5,Gold); B(30,8,1,7,Sun);
    B(26,10,2,1,Sun); B(28,9,2,1,Sun);
    B(12,20,7,2,Plum); B(16,18,4,3,Pink); B(18,16,3,3,Face);
    B(19,13,3,4,Face); B(19,13,4,1,0xf48b); B(22,15,2,1,0xf48b);
}
static void sound_rays(unsigned ox,unsigned oy,unsigned z,unsigned beat)
{
    B(32,6,6,11,0);
    for(unsigned i=0;i<beat;i++){
        B(32+i*2,10-i,1,3+i*2,i==2?0xfcc6:0x67ba);
    }
}
#undef B
