#include "game.h"
#include "art.h"
#include <stdio.h>

#define g game
#define WORDS(height) (128+64*(height))
extern const uint32_t cast_data[], skies_data[], streets_data[];

void cast_load(void) {
    for (int i=0;i<CAST_PAGES;i++)
        load_page(CAST_PAGE+i,cast_data+i*WORDS(256),256);
}

void scene_load(int level) {
    /* Art banks are built offline. Change the upper texture pages only at a
     * route boundary to leave the cast and the UI resident during play. */
    const uint32_t *sky=skies_data+level*2*WORDS(176);
    const uint32_t *street=streets_data+level*(2*WORDS(224)+WORDS(64));
    load_page(SKY1_PAGE,sky,176);
    load_page(SKY2_PAGE,sky+WORDS(176),176);
    load_page(MID1_PAGE,street,224);
    load_page(MID2_PAGE,street+WORDS(224),224);
    load_page(STREET_PAGE,street+2*WORDS(224),64);
}

static void scenery(int tick) {
    int shift=(g.shake>0 && g.screen==FLIGHT) ? (g.shake&1 ? 2:-2) : 0;
    int shift_x=shift>0 ? 2:0;
    int far=(tick/8 + shift_x)%512;
    int mid=(tick*(8+g.level*2)/8 + shift_x)%1024;
    int street=(tick*(36+g.level*3)/F + shift_x)%256;
    for (int i=0,x=-(far&255); x<320; ++i,x+=256) {
        int chunk=(i+far/256)&1;
        sprite(SKY1_PAGE+chunk,x,shift,0,0,256,176,NORMAL);
    }
    if (g.level==2) {
        for (int i=0;i<9;i++) {
            int x=((261+129*i-far)&511);
            int t=(tick+i*21)%147;
            if (x>0 && x<320 && t<18)
                sparkle(x,35+(i*17)%48,(t<9?t:18-t)/3,WHITE);
        }
    }
    for (int i=0,x=-(mid&255);x<320;++i,x+=256) {
        int chunk=(i+mid/256)&3;
        sprite(MID1_PAGE+chunk/2,x,64+shift,0,(chunk&1)*112,256,112,NORMAL);
    }
    for (int x=-street;x<320;x+=256)
        sprite(STREET_PAGE,x,176+shift,0,0,256,64,NORMAL);
    if (shift<0) box(0,238,320,2,INK);
}

static void shadow(int x, int y, int w) {
    shade(x-w/2,y,w,3,0x080626);
    shade(x-w/2+4,y-1,w-8,1,0x080626);
}

static void brackets(int x, int y, int w, int h, int color) {
    for (int i=-1;i<=1;i+=2) for (int j=-1;j<=1;j+=2) {
        int x0=x+i*w,y0=y+j*h;
        box(x0-1-(i==1?4:0),y0-1,7,4,INK);
        box(x0-1,y0-1-(j==1?4:0),4,7,INK);
        box(x0-(i==1?4:0),y0,5,2,color);
        box(x0,y0-(j==1?4:0),2,5,color);
    }
}
static void float_item(const Pickup *p, int id) {
    if (!p->age) return;
    int x=p->x/F, y=(p->y+wave(p->age,105,6*F))/F;
    int d=wave(p->age,53,2);
    if (id==FILE_ICON) {
        brackets(x,y,16+d,13+d,YELLOW);
        draw(id,x-12,y-10);
    } else draw(id,x-11,y-10);
    sparkle(x+10,y-9,3+d,WHITE);
    sparkle(x-13,y+6,2-d,YELLOW);
}
static void van(void) {
    if (!g.van.age) return;
    int x=g.van.x/F;
    shadow(x,201,93);
    draw(PRESS,x-47,145+(g.tick%20==0));
    if (g.tick%18<9) {
        box(x+3,158,5,2,RED);
        sparkle(x+4,157,2,WHITE);
    }
    if (g.carrying && x<349) {
        if (g.van_near) {
            brackets(x,176,47,25,MINT);
        } else if (!g.van.leaving) {
            int y=141+wave(g.tick,48,2);
            for (int i=0;i<4;i++) {
                box(x-6+i,y+i,13-2*i,3,INK);
                box(x-5+i,y+i,11-2*i,2,MINT);
            }
        }
    }
}
static void rider(const Rider *r, int index) {
    int boss=r->kind==BOSS_KIND;
    int x=r->x/F, y=r->y;
    shadow(x,y-1,55);
    int frame=RIDER+r->kind*6+(r->age/(r->hit?9:4))%6;
    int bounce=r->hit && r->hit<28 ? wave(r->hit,13,2) : 0;
    draw(frame,x-27+bounce,y-54);
    if (boss && r->hit>=UMBRELLA_UP) {
        int h=clamp(r->hit-UMBRELLA_UP+1,1,9);
        h=clamp(UMBRELLA_DOWN-r->hit,1,h);
        int w=6+6*h;
        int top=y-82+(9-h);
        line(x+7,top+13,x+15,y-32,INK);
        line(x+8,top+13,x+16,y-32,YELLOW);
        scale(UMBRELLA,x+7-w/2,top,w,25);
        if (g.tick%36<16) sparkle(x-8,top+11,3,WHITE);
    } else if (r->hit) {
        draw(SPLAT,x-7+bounce,y-60+bounce);
        if (r->hit<64 && x>=0 && x<312) {
            const char *words=boss?(g.mayor_hp==2?"SECURITY!":g.mayor_hp?"NO COMMENT!":"I QUIT!"):quips[r->quip];
            int w=text_width(words,SMALL)+10;
            int l=clamp(x+7-w/2,4,316-w);
            int top=y-81+bounce;
            box(l,top,w,15,INK);
            box(l+1,top+1,w-2,13,WHITE);
            text(l+5,top+4,words,INK,SMALL);
            int tail=clamp(x+7,l+6,l+w-5);
            for (int k=0;k<5;k++) {
                box(tail-k,top+14+k,6-k,1,INK);
                if (k<4) box(tail-k+1,top+14+k,4-k,1,WHITE);
            }
        }
    } else if (g.focus==index && !g.van_near) {
        int perfect=distance(g.x/F,x+6-(boss?0:13))<=9;
        brackets(x+7,y-46,14,12,g.reload ? WHITE : perfect ? MINT:YELLOW);
        if (!g.reload) prompt(x+7,y-69+wave(g.tick,48,2),0);
    }
}
static void patrol(void) {
    for (int i=0;i<FOES;i++) {
        const Foe *f=&g.foes[i];
        if (!f->age) continue;
        int x=f->x/F,y=f->y/F;
        if (x>338) {
            int l=300+wave(g.tick,21,3);
            panel(l,y-8,14,16,INK,RED);
            text(l+4,y-4,"!",WHITE,BOLD);
            continue;
        }
        if (f->kind) draw(GULL+(f->age/5)%6,x-20,y-16);
        else draw(DRONE+(f->age/2)%4,x-19,y-12);
        if (f->hit) scale(SPLAT,x-9,y-14,19,11);
    }
}
static void pigeon(void) {
    int x=g.x/F;
    int y=g.y/F + wave(g.tick,64,2) - g.kick/3;
    int frame=(g.tick/(g.vy<0?2:4))%8;
    if (g.vy>16) frame=2;
    int visible=!g.invincible || (g.tick%8>=3) || g.screen!=FLIGHT;
    if (visible && g.rush) {
        for (int i=0;i<5;i++) {
            int j=(g.tick+3*i)%12;
            box(x-24-j*3,y-8+4*i,10-j/2,1,i&1 ? WHITE:YELLOW);
        }
    }
    if (visible) draw(BIRD+frame,x-26,y-25);
    if (visible && g.carrying) {
        scale(FILE_ICON,x+15,y-4,18,14);
        sparkle(x+31,y-4,(g.tick/5)%4,WHITE);
    }
    if (g.parcel.age) draw(FILE_ICON,g.parcel.x/F-12,g.parcel.y/F-10);
    if (g.van_near) {
        int vx=g.van.x/F;
        int py=y>108 && distance(x,vx)<44 ? y-28 : 134;
        prompt(clamp(vx,12,308),py+wave(g.tick,42,2),1);
    }
}

static void ammunition(void) {
    for (int i=0;i<DROPS;i++) {
        const Dropping *p=&g.drops[i];
        if (!p->age) continue;
        int x=p->x/F,y=p->y/F;
        if (p->stain) {
            scale(SPLAT,x-10,ROAD_MARK,23,6);
        } else {
            box(x-1,y-10,1,4,WHITE);
            box(x+3,y-14,1,5,WHITE);
            draw(DROP,x-6,y-7);
        }
    }
}
static void sparks(void) {
    const int colors[]={WHITE,YELLOW,0xa5b4ec,RED,MINT};
    for (int i=0;i<SPARKS;i++) {
        const Particle *p=&g.fx[i];
        if (!p->life) continue;
        int x=p->x/F,y=p->y/F;
        int color=(p->life/4)%2?colors[p->kind]:WHITE;
        if (p->kind==MILK) {
            int a=1+p->life/10;
            box(x-1,y-1,a+2,a+2,0x483b71);
            box(x,y,a,a,color);
        } else if (p->kind==FEATHER) {
            line(x,y,x+4,y+wave(p->life,13,3),color);
            box(x+1,y-1,3,2,color);
        } else sparkle(x,y,1+(p->life%4),color);
    }
    char s[16];
    for (int i=0;i<6;i++) {
        Points *p=&g.points[i];
        if (p->life>0 && (p->life>10 || p->life%3)) {
            sprintf(s,"+%d",p->points);
            caption(p->x,p->y,s,YELLOW);
        }
    }
}

void stage_draw(void) {
    scenery(g.screen==INTRO ? g.age/4 : g.tick+27);
    van();
    for (int j=0;j<2;j++) for (int i=0;i<RIDERS;i++) {
        Rider *r=&g.bike[i];
        if (r->id && (r->y>=LANE_NEAR)==j) rider(r,i);
    }
    float_item(&g.folder,FILE_ICON);
    float_item(&g.bread,TOAST);
    patrol();
    ammunition();
    pigeon();
    sparks();
}
