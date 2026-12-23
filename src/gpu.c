#include "gpu.h"
#include <psxgpu.h>
#include <string.h>

extern const uint32_t title_data[], ui_data[];

/* VRAM 0..319 holds two 320x240 buffers and the CLUTs. Each half of
 * 320..959 holds five 8-bit texture pages, indexed starting at the bottom.
 * The title replaces part of the top row with a direct-colour texture. */
typedef struct {
    DISPENV view;
    DRAWENV draw;
    uint32_t first;
    uint32_t cmds[LIST_BYTES/4];
} Buffer;

static Buffer buffers[2];
static int current, last_page;
static uint32_t *cursor, *tail;
static uint32_t discard[32];
unsigned peak_bytes,overflows;

static void begin(void) {
    Buffer *b = &buffers[current];
    tail = &b->first;
    *tail = 0;
    cursor = b->cmds;
    last_page = -1;
}

/* Linked GPU commands in painter's order, so sprites with different texture
 * pages and blend modes can be interleaved without a sort. */
static inline void *command(int bytes) {
    uint32_t *p = cursor;
    if (p + bytes/4 > buffers[current].cmds + LIST_BYTES/4) {
        overflows++;
        return discard;
    }
    cursor += bytes/4;
    catPrim(tail, p);
    tail = p;
    return p;
}

#define RGB(p, color) setRGB0(p, (color) >> 16, (color) >> 8, (color))
#define PX(page) (320 + ((page) % 5) * 128)
#define PY(page) ((page) < 5 ? 256 : 0)

/* The PS1 has no depth buffer. Append each visible polygon to a 4 cm
 * depth bucket. Concatenate only nonempty buckets back to front before
 * drawing the HUD. Packet storage is part of the double-buffered list. */
#define BINS 1536
static struct { uint32_t *head, *last; } order[BINS];
static inline uint32_t *polygon(int z, unsigned length) {
    uint32_t *p=cursor;
    if (p+length+1>buffers[current].cmds+LIST_BYTES/4) {
        overflows++;
        return discard;
    }
    cursor+=length+1;
    *p=length<<24;
    if (z<=0) {
        catPrim(tail,p);
        tail=p;
    } else {
        int slot=(z>>2)<BINS ? z>>2 : BINS-1;
        if (order[slot].head) catPrim(order[slot].last,p);
        else order[slot].head=p;
        order[slot].last=p;
    }
    return p;
}
void geometry_end(void) {
    for (int i=BINS-1;i>=0;i--) {
        if (!order[i].head) continue;
        catPrim(tail,order[i].head);
        tail=order[i].last;
        order[i].head=NULL;
    }
    last_page=-1;
}
/* Perimeter order A-B-C-D becomes A-B-D-C for the GPU triangle strip. */
void face3(int z, uint32_t a, uint32_t b, uint32_t c, uint32_t rgb) {
    uint32_t *p=polygon(z,4);
    p[1]=0x20000000|rgb;
    p[2]=a; p[3]=b; p[4]=c;
}
void face4(int z, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t rgb) {
    uint32_t *p=polygon(z,5);
    p[1]=0x28000000|rgb;
    p[2]=a; p[3]=b; p[4]=d; p[5]=c;
}
void mapping(int z, uint32_t a, uint32_t b, uint32_t c, uint32_t d,
             int page, int u, int v, int w, int h, int tint) {
    POLY_FT4 *p=(POLY_FT4*)polygon(z,9);
    setPolyFT4(p);
    *(uint32_t*)&p->x0=a;
    *(uint32_t*)&p->x1=b;
    *(uint32_t*)&p->x2=d;
    *(uint32_t*)&p->x3=c;
    int eu=u+w-(w>0?1:-1), ev=v+h-(h>0?1:-1);
    setUV4(p,u,v, eu,v, u,ev, eu,ev);
    setClut(p,0,480+page);
    setTPage(p,1,0,PX(page),PY(page));
    RGB(p,tint);
    last_page=-1;
}

static void upload(int x, int y, int w, int h, const uint32_t *data) {
    RECT dest = { x, y, w, h };
    LoadImage(&dest, data);
    DrawSync(0);
}

void load_page(int page, const uint32_t *data, int height) {
    upload(0, 480 + page, 256, 1, data);
    upload(PX(page), PY(page), 128, height, data + 128);
}

void title_load(void) {
    DrawSync(0);
    upload(320, 0, 320, 240, title_data);
}

void video_init(void) {
    ResetGraph(0);
    SetVideoMode(MODE_NTSC);
    SetDispMask(0);
    for (int i=0; i<2; ++i) {
        Buffer *b = &buffers[i];
        SetDefDispEnv(&b->view, 0, SCREEN_H * i, SCREEN_W, SCREEN_H);
        SetDefDrawEnv(&b->draw, 0, SCREEN_H * i, SCREEN_W, SCREEN_H);
        b->draw.dtd = 0;
        b->draw.isbg = 0;
    }
    load_page(FONT_PAGE, ui_data, 80);
    begin();
}

void present(void) {
    Buffer *draw = &buffers[current];
    termPrim(tail);
    unsigned bytes = (cursor - draw->cmds) * 4;
    if (bytes > peak_bytes) peak_bytes = bytes;
    DrawSync(0);
    VSync(0);
    current ^= 1;
    PutDispEnv(&buffers[current].view);
    DrawOTagEnv(&draw->first, &draw->draw);
    SetDispMask(1);
    begin();
}

static void rect(int x, int y, int w, int h, int c, int blend) {
    if (w <= 0 || h <= 0) return;
    TILE *p = command(sizeof(*p));
    setTile(p);
    setXY0(p,x,y);
    setWH(p,w,h);
    RGB(p,c);
    if (blend) setSemiTrans(p,1);
}
void box(int x, int y, int w, int h, int c) { rect(x,y,w,h,c,0); }
void shade(int x, int y, int w, int h, int c) { rect(x,y,w,h,c,1); }

void line(int x, int y, int x1, int y1, int c) {
    LINE_F2 *p = command(sizeof(*p));
    setLineF2(p);
    setXY2(p,x,y,x1,y1);
    RGB(p,c);
}

static inline void page_set(int page) {
    if (last_page == page) return;
    DR_TPAGE *mode = command(sizeof(*mode));
    setDrawTPage(mode,0,0,page);
    last_page = page;
}

static void blit(int x, int y, int u, int v, int w, int h, int clut, int tint) {
    SPRT *s = command(sizeof(*s));
    setSprt(s);
    setXY0(s,x,y);
    setWH(s,w,h);
    setUV0(s,u,v);
    s->clut = clut;
    RGB(s,tint);
}

void sprite(int page, int x, int y, int u, int v, int w, int h, int tint) {
    if (x >= SCREEN_W || y >= SCREEN_H || x <= -w || y <= -h) return;
    page_set(getTPage(1,0,PX(page),PY(page)));
    blit(x,y,u,v,w,h,getClut(0,480+page),tint);
}

void stretch(int page, int x, int y, int width, int height,
             int u, int v, int w, int h, int tint) {
    POLY_FT4 *p = command(sizeof(*p));
    setPolyFT4(p);
    setXY4(p,x,y, x+width,y, x,y+height, x+width,y+height);
    setUVWH(p,u,v,w,h);
    setClut(p,0,480+page);
    setTPage(p,1,0,PX(page),PY(page));
    last_page = p->tpage;
    RGB(p,tint);
}

static int advance(enum Font face) {
    return face == BIG ? 14 : face == BOLD ? 7 : 6;
}
int text_width(const char *s, enum Font face) {
    return strlen(s)*advance(face) - (face == BIG ? 2 : 1);
}
void text(int x, int y, const char *s, int color, enum Font face) {
    int step = advance(face);
    for (; *s; s++, x+=step) {
        if (*s <= ' ' || *s > '_') continue;
        int n = *s - 32;
        int u = (n%32)*8, v = (n/32)*8 + (face == SMALL ? 0 : 32);
        if (face == BIG) stretch(FONT_PAGE, x,y,12,14,u,v,6,7,color);
        else sprite(FONT_PAGE,x,y,u,v,step-1,7,color);
    }
}
void center(int x, int y, const char *s, int color, enum Font face) {
    text(x-text_width(s,face)/2,y,s,color,face);
}
void headline(int x, int y, const char *s, int color) {
    center(x+1,y+3,s,INK,BIG);
    center(x,y+2,s,INK,BIG);
    center(x,y-1,s,INK,BIG);
    center(x-1,y,s,INK,BIG);
    center(x+1,y,s,INK,BIG);
    center(x,y,s,color,BIG);
}
void sparkle(int x, int y, int size, int color) {
    if (size < 1) return;
    box(x-size,y,2*size+1,1,color);
    box(x,y-size,1,2*size+1,color);
    if (size>2) box(x-1,y-1,3,3,color);
}
void title_draw(unsigned tick) {
    page_set(getTPage(2,0,320,0));
    blit(0,0,0,0,256,240,0,NORMAL);
    page_set(getTPage(2,0,576,0));
    blit(256,0,0,0,64,240,0,NORMAL);
    const uint16_t points[][2] = {{36,33},{133,24},{62,88},{225,67},{279,114},{105,150}};
    for (int i=0; i<6; i++) {
        int t = (tick+i*31)%151;
        if (t<24) sparkle(points[i][0],points[i][1],(t>12?24-t:t)/2,WHITE);
    }
    int pulse = (tick/3)%24;
    if (pulse > 12) pulse=24-pulse;
    sprite(FONT_PAGE,70,197,0,48,180,24,NORMAL+pulse*0x020306);
    int dx = pulse/3;
    for (int i=0;i<5;i++) {
        box(60+dx+i,203+i,2,10-2*i,YELLOW);
        box(258-dx-i,203+i,2,10-2*i,YELLOW);
    }
}
