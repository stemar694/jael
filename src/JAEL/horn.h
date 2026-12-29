// SPDX-License-Identifier: GPL-3.0-only
#ifndef JAEL_H
#define JAEL_H
#include <stdint.h>
enum { RATE=44100 };
enum { BREATH, EDGE, SHAKE, ROOM, ATTACK, SLIDE, VOICE, PARAMS };
typedef struct { uint8_t value[PARAMS]; } Patch;
typedef struct { int key, velocity, serial, slur, bend, mod, pressure, fall; Patch patch; } Play;
extern const Patch factory[4];
void prepare(void);
void ensemble(int32_t *out,unsigned frames,Play live,const Play *part,int tracks,int click);
void horn(int32_t *out,unsigned frames,Play play);
#endif
