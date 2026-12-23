#include "game.h"
#include "art.h"
#include <stddef.h>
#include <stdio.h>

#define g game
#define PANEL 0x252354
#define DARK_BLUE 0x292c64
#define PRINT 0x261933
#define STOCK 0xffeed0
/* Allow for displays that present only the inner 224 NTSC lines. */
#define HUD_TEXT 14
#define NEWS_TOP 217
#define NEWS_TEXT 221

void panel(int x,int y,int w,int h,int stroke,int fill) {
    box(x+2,y,w-4,h,stroke);
    box(x,y+2,w,h-4,stroke);
    box(x+1,y+1,w-2,h-2,stroke);
    box(x+2,y+2,w-4,h-4,fill);
}
void prompt(int x,int y,int circle) {
    panel(x-8,y-8,17,17,0x393158,INK);
    if (circle) {
        for(int i=-4;i<=4;i++) {
            int k=i<-2||i>2 ? 3:4;
            box(x+i,y-k,1,2,RED);
            box(x+i,y+k-1,1,2,RED);
            box(x-k,y+i,2,1,RED);
            box(x+k-1,y+i,2,1,RED);
        }
    } else {
        for (int i=-4;i<=4;i++) {
            box(x+i-1,y+i,3,1,AQUA);
            box(x+i-1,y-i,3,1,AQUA);
        }
    }
}
void caption(int x,int y,const char *s,int c) {
    center(x+1,y+1,s,INK,BOLD);
    center(x-1,y+1,s,INK,BOLD);
    center(x,y-1,s,INK,BOLD);
    center(x,y,s,c,BOLD);
}
static void score(int x,int y,int amount) {
    char label[16];
    sprintf(label,"%06d",amount);
    text(x,y,label,WHITE,BOLD);
}
static void progress(int x,int done,int total) {
    char label[16];
    if (g.endless) sprintf(label,"%02d",clamp(done,0,999));
    else sprintf(label,"%d/%d",clamp(done,0,99),total);
    text(x,HUD_TEXT,label,!g.endless && done>=total ? MINT:WHITE,BOLD);
}
static void hud(void) {
    char label[48];
    const Route *route=&routes[g.level];
    box(0,0,320,29,INK);
    box(0,29,320,1,DARK_BLUE);
    for (int i=0;i<HEARTS;i++) paint(HEART,10+14*i,12,i<g.health?NORMAL:0x333052);
    score(57,HUD_TEXT,g.score);
    box(106,11,1,13,0x4b487b);
    box(231,11,1,13,0x4b487b);
    if (g.boss) {
        text(115,HUD_TEXT,"MAYOR",YELLOW,BOLD);
        for (int i=0;i<BOSS_HP;i++) {
            box(158+i*22,13,20,10,i<g.mayor_hp ? RED:DARK_BLUE);
            if (i<g.mayor_hp) box(158+i*22,13,20,2,PINK);
        }
    } else {
        scale(FILE_ICON,115,10,19,15);
        progress(138,g.leaks,route->files);
        scale(SPLAT,171,11,22,13);
        progress(198,g.splats,route->hits);
        if (g.carrying) {
            box(115,26,45,2,MINT);
            sparkle(131,11,1+(g.tick/7)%3,WHITE);
        }
    }
    if (g.demo) center(272,HUD_TEXT,"DEMO",MINT,BOLD);
    else if (!g.endless) {
        int sec=(g.time+59)/60;
        sprintf(label,"%d:%02d",sec/60,sec%60);
        int c=sec>10?YELLOW:RED;
        panel(244,11,14,14,c,INK);
        box(249,9,4,2,c);
        box(250,14,2,5,WHITE);
        box(251,18,3,1,WHITE);
        text(266,HUD_TEXT,label,c,BOLD);
        if (sec<=10 && g.tick%30<12) box(238,27,74,2,RED);
    } else text(244,HUD_TEXT,"OVERTIME",YELLOW,BOLD);

    if (g.screen==INTRO) return;
    if (g.combo && g.chain>1) {
        sprintf(label,"X%d",g.chain);
        panel(10,35,31,16,INK,0xcd3546);
        center(25,39,label,WHITE,BOLD);
        box(12,49,g.combo*27/240,2,YELLOW);
    }
    if (g.rush) {
        panel(255,35,55,16,INK,0x144855);
        center(282,39,"RAPID!",MINT,BOLD);
        box(257,49,51*g.rush/300,2,MINT);
    }
}
static void ticker(void) {
    const char *s=NULL;
    int c=WHITE;
    if (g.notice_age) {
        s=messages[g.notice];
        c=g.notice==HIT||g.notice==LOW_TIME?PINK:YELLOW;
    } else if (g.boss && g.bike[0].hit>=UMBRELLA_UP) {
        s="WAIT FOR THE UMBRELLA TO CLOSE!";
        c=PINK;
    } else if (g.boss && g.stage_time<255 && g.screen!=SCOOP) {
        s="SPLAT MAYOR CRUMB THREE TIMES!";
        c=YELLOW;
    } else if (g.van_near) {
        s="CIRCLE  /  LEAK TO THE PRESS!";
        c=MINT;
    } else if (g.news_age && g.news>=0) {
        char label[64];
        sprintf(label,"%s %s",headlines[g.news][0],headlines[g.news][1]);
        box(0,NEWS_TOP,320,240-NEWS_TOP,INK);
        box(0,NEWS_TOP,55,240-NEWS_TOP,RED);
        text(11,NEWS_TEXT,"EXTRA!",WHITE,SMALL);
        center(184,NEWS_TEXT,label,WHITE,SMALL);
        return;
    } else if (g.carrying) {
        s=g.van.age && !g.van.leaving?"HOLD CIRCLE IN THE VAN LANE":"FILE SECURED! FIND THE PRESS VAN";
        c=MINT;
    } else if (g.parcel.age) {
        s="SENDING TO THE NEWSROOM...";
    } else if (g.folder.age && distance(g.y,pickup_height(&g.folder))>=74*F) {
        s=g.y<g.folder.y?"FLY UP TO THE FILE":"DIVE DOWN TO THE FILE";
        c=YELLOW;
    } else if (g.level==0 && !g.leaks && !g.endless) {
        s=g.folder.age && distance(g.x,g.folder.x)>109*F ?
            (g.x>g.folder.x?"STEER LEFT TO THE FILE":"STEER RIGHT TO THE FILE"):
            "FLY THROUGH THE YELLOW FILE";
        c=YELLOW;
    } else if (!g.endless && g.leaks>=routes[g.level].files && !g.boss) {
        s="HOLD CROSS TO POOP ON CYCLISTS";
    } else if (g.level==1 && g.tick<290) {
        s="DODGE THE GULLS AND CAMERA DRONES";
    }
    if (s) {
        box(0,NEWS_TOP,320,240-NEWS_TOP,INK);
        center(160,NEWS_TEXT,s,c,SMALL);
    }
}

static void intro(void) {
    char s[48];
    const Route *r=&routes[g.level];
    int x=160;
    if (g.age<12) x+=(12-g.age)*(12-g.age)*2;
    if (g.age>75) x-=(g.age-75)*(g.age-75);
    panel(x-113,39,226,64,INK,PANEL);
    box(x-102,58,204,1,0x545281);
    if (g.endless) {
        center(x,46,"ENDLESS FLIGHT",MINT,BOLD);
        headline(x,65,"OVERTIME",YELLOW);
        center(x,88,"NO DEADLINE. ONE LAST RUN.",WHITE,SMALL);
    } else {
        sprintf(s,"ROUTE %02d  /  %02d",g.level+1,ROUTES);
        center(x,46,s,AQUA,BOLD);
        headline(x,65,r->name,YELLOW);
        sprintf(s,"LEAK %d FILES    SPLAT %d RIDERS",r->files,r->hits);
        center(x,88,s,WHITE,BOLD);
    }
}
static void guide(void) {
    box(0,0,320,240,INK);
    panel(10,10,300,220,0x665994,PANEL);
    headline(160,21,"FLIGHT SCHOOL",YELLOW);
    box(23,43,274,1,0x655d92);
    draw(BIRD+(g.age/4)%8,21,38);
    draw(FILE_ICON,49,61);
    text(84,54,"D-PAD   /   FLY",AQUA,BOLD);
    text(84,67,"STEER AND CLIMB TO THE FILE.",WHITE,SMALL);
    scale(PRESS,19,86,56,35);
    box(21,99,32,10,0x17519e);
    text(22,101,"PRESS",WHITE,SMALL);
    text(84,89,"CIRCLE   /   LEAK",RED,BOLD);
    text(84,102,"MATCH THE VAN LANE AND HOLD.",WHITE,SMALL);
    scale(RIDER+(g.age/4)%6,26,121,40,40);
    draw(DROP,46,116);
    text(84,127,"CROSS   /   POOP",AQUA,BOLD);
    text(84,140,"LINE UP WITH A RIDER AND HOLD.",WHITE,SMALL);
    draw(DRONE+(g.age/2)%4,20,170);
    draw(TOAST,51,168);
    text(84,165,"DODGE GULLS AND DRONES.",YELLOW,BOLD);
    text(84,178,"TOAST HEALS + RAPID FIRE.",WHITE,SMALL);
    box(23,198,274,1,0x655d92);
    center(160,209,"START  /  BACK",MINT,BOLD);
}

static void pause_menu(void) {
    const char *items[]={"RESUME","FLIGHT SCHOOL","RETRY ROUTE",
        g.music_off?"MUSIC   OFF":"MUSIC    ON",
        g.sound_off?"SOUND   OFF":"SOUND    ON","QUIT TO TITLE"};
    shade(0,0,320,240,INK);
    panel(61,30,198,181,INK,PANEL);
    headline(160,46,"PAUSED",YELLOW);
    box(74,72,172,1,0x5f598b);
    for (int i=0;i<6;i++) {
        int y=82+i*20;
        if (i==g.pause_item) {
            box(77,y-4,166,16,YELLOW);
            text(84,y,">",INK,BOLD);
        }
        center(160,y,items[i],i==g.pause_item?INK:WHITE,BOLD);
    }
}
static void newspaper(void) {
    char s[64];
    int final=g.level==ROUTES-1;
    int y=g.age<23 ? (23-g.age)*(23-g.age)/2 : 0;
    shade(0,0,320,240,INK);
    panel(22,y+14,280,217,INK,INK);
    box(19,y+11,280,217,STOCK);
    center(159,y+21,"THE DAILY COO",PRINT,BIG);
    box(28,y+40,261,2,PRINT);
    sprintf(s,"ROUTE 0%d   /   %s",g.level+1,routes[g.level].name);
    text(31,y+46,s,PRINT,SMALL);
    text(235,y+46,"1 CRUMB",PRINT,SMALL);
    box(28,y+57,261,1,PRINT);
    center(158,y+64,headlines[g.news][0],PRINT,BIG);
    center(158,y+81,headlines[g.news][1],PRINT,BIG);
    box(28,y+100,261,1,PRINT);
    box(30,y+106,91,70,PRINT);
    box(32,y+108,87,66,0xa8d1e2);
    if (final) {
        draw(RIDER+24+(g.age/5)%6,46,y+118);
        draw(SPLAT,66,y+114);
    } else {
        scale(BIRD+(g.age/5)%8,34,y+105,70,69);
        draw(FILE_ICON,87,y+137);
    }
    box(126,y+106,162,16,0xb42837);
    center(207,y+110,final?"SPECIAL EDITION":"ROUTE CLEAR!",WHITE,BOLD);
    sprintf(s,"FILES %d    SPLATS %d",g.leaks,g.splats);
    text(132,y+128,s,PRINT,SMALL);
    sprintf(s,"BONUS  +%d",g.seconds_bonus);
    text(132,y+141,s,PRINT,SMALL);
    sprintf(s,"SCORE  %06d",g.score);
    text(132,y+155,s,PRINT,BOLD);
    if (g.record) text(132,y+167,"NEW HIGH SCORE",0xb42837,SMALL);
    box(28,y+182,261,2,PRINT);
    center(159,y+192,final?"START  /  ENDLESS MODE":"START  /  NEXT ROUTE",PRINT,BOLD);
    center(159,y+208,"CIRCLE  /  QUIT TO TITLE",PRINT,SMALL);
}
static void defeat(void) {
    char s[60];
    shade(0,0,320,240,INK);
    panel(24,45,272,153,INK,PANEL);
    center(160,59,g.health?"MISSED THE DEADLINE":"OUT OF HEARTS",PINK,BOLD);
    headline(160,78,"GROUNDED!",YELLOW);
    sprintf(s,"FILES %d     SPLATS %d",g.leaks,g.splats);
    center(160,107,s,WHITE,BOLD);
    sprintf(s,"SCORE %06d    BEST %06d",g.score,g.best);
    center(160,123,s,AQUA,SMALL);
    box(39,141,242,1,0x665b8e);
    center(160,155,g.endless?"START  /  TRY AGAIN":"START  /  RETRY ROUTE",YELLOW,BOLD);
    center(160,175,"CIRCLE  /  QUIT TO TITLE",WHITE,SMALL);
}

void game_draw(void) {
    if (g.screen==TITLE) {
        title_draw(g.age);
        badge(g.age);
        if (g.best) {
            char s[32];
            sprintf(s,"BEST %06d",g.best);
            caption(160,222,s,WHITE);
        }
        return;
    }
    if (g.screen==GUIDE) { guide(); return; }
    stage_draw();
    hud();
    switch (g.screen) {
        case INTRO: intro(); break;
        case FLIGHT:
            if (g.demo) {
                box(0,NEWS_TOP,320,240-NEWS_TOP,INK);
                center(160,NEWS_TEXT,"PRESS START TO PLAY",g.tick%64<47?YELLOW:WHITE,BOLD);
            } else ticker();
            break;
        case SCOOP:
            ticker();
            if (g.age>12) {
                const char *s=g.boss?"STOP THE PRESS!":
                    g.level==ROUTES-1?"MAYOR ON THE RUN!":"FRONT PAGE!";
                headline(160,47-clamp(21-g.age,0,8),s,YELLOW);
            }
            break;
        case PAUSE: pause_menu(); break;
        case PAPER: newspaper(); break;
        case DEFEAT: defeat(); break;
        default: break;
    }
}
