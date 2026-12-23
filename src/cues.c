#include "world.h"
#include "art.h"
#include <stdio.h>

#define g game

/* Cues are placed after the ordering table so that even when the player
 * overlaps the target, there is a readable indication of alignment. */
static void brackets(int x, int y, int w, int h, int color) {
    for (int i=-1;i<=1;i+=2) for (int j=-1;j<=1;j+=2) {
        int x0=x+i*w,y0=y+j*h;
        box(x0-1-(i==1?4:0),y0-1,7,4,INK);
        box(x0-1,y0-1-(j==1?4:0),4,7,INK);
        box(x0-(i==1?4:0),y0,5,2,color);
        box(x0,y0-(j==1?4:0),2,5,color);
    }
}

static void arrow(int x,int y,int dx,int dy,int color) {
    for (int i=0;i<6;i++) {
        int a=x-dx*i,b=y-dy*i;
        if (dx) box(a-2,b-i-1,5,2*i+3,INK);
        else box(a-i-1,b-2,2*i+3,5,INK);
    }
    for (int i=0;i<6;i++) {
        int a=x-dx*i,b=y-dy*i;
        if (dx) box(a-1,b-i,3,2*i+1,color);
        else box(a-i,b-1,2*i+1,3,color);
    }
}

static void delivery(void) {
    Pickup *p=&g.folder;
    if (p->age && p->z>(BIRD_Z-119)*F) {
        int y=pickup_height(p);
        Point a=project(p->x/F,y/F,p->z/F);
        int dx=distance(p->x,g.x)<109*F ? 0 : p->x>g.x ? 1:-1;
        int dy=distance(y,g.y)<74*F ? 0 : y<g.y ? 1:-1;
        int w=clamp(85*FOCAL/a.z,11,38),h=w*2/3;
        int beat=wave(g.tick,36,2);
        int c=dx||dy ? YELLOW:MINT;
        brackets(a.x,a.y,w+2,h+2,c);
        if (dx) arrow(a.x+dx*(w+14+beat),a.y,dx,0,YELLOW);
        if (dy) arrow(a.x,a.y+dy*(h+14+beat),0,dy,YELLOW);
        sparkle(a.x-w+1,a.y+h,2+beat,WHITE);
        if (!dy && a.y-h>45) caption(a.x,a.y-h-11,dx?"FILE":"LOCKED",c);
    }
    if (g.bread.age) {
        p=&g.bread;
        Point a=project(p->x/F,pickup_height(p)/F,p->z/F);
        sparkle(a.x-FOCAL*50/a.z,a.y,2+(g.tick/8)%3,YELLOW);
    }
    PressVan *v=&g.van;
    if (g.carrying && v->age && !v->leaving) {
        int x=v->x/F,z=v->z/F-175;
        Point a=project(x,104,z);
        int w=clamp(FOCAL*110/a.z,11,36);
        int h=w*3/4;
        int dx=distance(g.x,v->x)<=MAGNET*F ? 0 : v->x>g.x ? 1:-1;
        if (dx) arrow(a.x+dx*(w+13+wave(g.tick,40,2)),a.y,dx,0,MINT);
        brackets(a.x,a.y,w+2,h+2,g.van_near?MINT:WHITE);
        if (g.van_near) prompt(a.x,a.y+h+15+wave(g.tick,40,2),1);
    }
}

static void target(const Rider *r,int index) {
    int boss=r->kind==BOSS_KIND;
    Point a=project(r->x/F,RIDER_HEIGHT,r->z/F);
    if (r->hit && r->hit<UMBRELLA_UP && a.y<245) {
        const char *words=boss?(g.mayor_hp==2?"SECURITY!":g.mayor_hp?"NO COMMENT!":"I QUIT!"):quips[r->quip];
        int w=text_width(words,SMALL)+10;
        int side=a.x>161?1:-1;
        int l=clamp(a.x+side*15-w/2,4,316-w);
        int top=clamp(a.y-29,38,184);
        box(l,top,w,15,INK);
        box(l+1,top+1,w-2,13,WHITE);
        text(l+5,top+4,words,INK,SMALL);
        int tail=clamp(a.x,l+6,l+w-5);
        for (int k=0;k<5;k++) {
            box(tail-k,top+14+k,6-k,1,INK);
            if (k<4) box(tail-k+1,top+14+k,4-k,1,WHITE);
        }
    } else if (!r->hit && g.focus==index) {
        int c=g.reload?WHITE:perfect_aim(r)?MINT:AQUA;
        brackets(a.x,a.y,12,11,c);
        if (!g.reload) prompt(a.x+22,a.y+wave(g.tick,38,2),0);
    }
}

static void danger(const Foe *f) {
    if (!f->age || f->hit || f->z<BIRD_Z*F) return;
    Point p=project(f->x/F,f->y/F,f->z/F);
    int range=distance(f->x,g.x)<125*F && distance(f->y,g.y)<96*F;
    int w=clamp(FOCAL*105/p.z,10,40);
    int y=clamp(p.y-w/3-11,41,191);
    if (range) brackets(p.x,p.y,w,w/2,RED);
    panel(p.x-7,y-7,14,15,INK,range?RED:0x643761);
    center(p.x,y-3,"!",WHITE,BOLD);
}

static void sparks(void) {
    static const int colors[]={WHITE,YELLOW,0xa5b4ec,RED,MINT};
    for (int i=0;i<SPARKS;i++) {
        const Particle *p=&g.fx[i];
        if (!p->life) continue;
        Point a=project(p->x/F,p->y/F,p->z/F);
        int x=a.x,y=a.y;
        if (x<-4 || x>323 || y<26 || y>241) continue;
        int color=(p->life/4)%2?colors[p->kind]:WHITE;
        if (p->kind==MILK) {
            int s=1+p->life/10;
            box(x-1,y-1,s+2,s+2,0x483b71);
            box(x,y,s,s,color);
        } else if (p->kind==FEATHER) {
            line(x,y,x+4,y+wave(p->life,13,3),color);
            box(x+1,y-1,3,2,color);
        } else sparkle(x,y,1+(p->life%4),color);
    }
    char s[16];
    for (int i=0;i<6;i++) {
        Points *p=&g.points[i];
        if (p->life>0 && (p->life>10 || p->life%3)) {
            Point a=project(p->x,p->y,p->z);
            sprintf(s,"+%d",p->points);
            caption(clamp(a.x,22,298),clamp(a.y,38,201),s,YELLOW);
        }
    }
}
void flight_cues(void) {
    delivery();
    for (int i=0;i<FOES;i++) danger(&g.foes[i]);
    sparks();
    for (int i=0;i<RIDERS;i++) {
        Rider *r=&g.bike[i];
        if (r->id) target(r,i);
    }
}
