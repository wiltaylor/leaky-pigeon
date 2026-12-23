#pragma once
#include "gpu.h"
#include "cast.h"

static inline void paint(int id, int x, int y, int tint) {
    const Sprite *s=&sprites[id];
    sprite(s->page,x,y,s->u,s->v,s->w,s->h,tint);
}
static inline void draw(int id, int x, int y) { paint(id,x,y,NORMAL); }
static inline void scale(int id, int x, int y, int w, int h) {
    const Sprite *s=&sprites[id];
    stretch(s->page,x,y,w,h,s->u,s->v,s->w,s->h,NORMAL);
}

void stage_draw(void);
void badge(int t);
void panel(int x, int y, int w, int h, int stroke, int fill);
void prompt(int x, int y, int circle);
void caption(int x, int y, const char *s, int color);
