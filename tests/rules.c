/* Fast edge cases. This links the console's actual simulation translation
 * unit. The separate campaign tests drive the real disc without stubs. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

#define g game
static int loaded, last_song, paused;
void cast_load(void) {}
void scene_load(int level) { assert(level>=0 && level<ROUTES); loaded=level; }
void title_load(void) {}
void sound(enum Sound effect) { assert(effect>=COOO && effect<=FAIL); }
void music(enum Song song) { last_song=song; }
void music_pause(int p) { paused=p; }

static void tap(unsigned mask) { game_step(mask,mask); }
static void hold(int n, unsigned mask) { while (n-->0) game_step(mask,0); }
static void fresh(void) {
    memset(&g,0,sizeof(g));
    game_init();
    assert(g.screen==TITLE && last_song==THEME);
    tap(PAD_START);
    assert(g.screen==INTRO && g.health==3 && !loaded);
    tap(PAD_CROSS);
    assert(g.screen==FLIGHT && !g.tick);
}

static void input_and_menu(void) {
    fresh();
    hold(150,PAD_LEFT | PAD_UP);
    assert(g.x==26*F && g.y==HIGH_FLIGHT*F);
    hold(140,PAD_RIGHT | PAD_DOWN);
    assert(g.x==293*F && g.y==LOW_FLIGHT*F);
    int time=g.time;
    tap(PAD_START);
    hold(140,PAD_START);
    assert(g.time==time && g.screen==PAUSE && paused);
    tap(PAD_DOWN); tap(PAD_CROSS);
    assert(g.screen==GUIDE);
    tap(PAD_SELECT); assert(g.screen==PAUSE && g.time==time);
    tap(PAD_DOWN); tap(PAD_DOWN); tap(PAD_LEFT);
    assert(g.music_off && !g.sound_off);
    tap(PAD_DOWN); tap(PAD_CROSS); assert(g.sound_off);
    tap(PAD_UP); tap(PAD_UP); tap(PAD_CROSS);
    assert(g.screen==INTRO && !paused && g.sound_off && g.music_off);
    assert(g.time==routes[0].duration*60 && g.score==0);
}

static void route_results(void) {
    /* A stationary bird can learn the controls, but must actually fly
     * for the second file, even with both buttons held all minute. */
    fresh();
    hold(3601,PAD_CROSS|PAD_CIRCLE);
    assert(g.screen==DEFEAT && g.leaks==1 && g.splats>=4);
    fresh();
    g.time=1;
    hold(1,0);
    assert(g.screen==DEFEAT && g.health==3 && g.time==0);
    tap(PAD_CROSS);
    assert(g.screen==DEFEAT);
    hold(32,0);
    tap(PAD_CROSS);
    assert(g.screen==INTRO);
    tap(PAD_START);
    g.health=1;
    g.foes[0]=(Foe){g.x,g.y,g.y/F,0,0,1,0};
    hold(1,0);
    assert(g.screen==DEFEAT && !g.health && g.time);
    fresh();
    g.health=1;
    g.bread=(Pickup){g.x,g.y,0,1};
    hold(1,0);
    assert(g.health==2 && g.rush==300 && g.score==150);
    g.time=1;
    g.leaks=1;
    g.splats=4;
    g.van=(PressVan){160*F,0,40,0};
    g.parcel=(Parcel){0,0,26,0,0};
    hold(1,0);
    assert(g.screen==SCOOP && g.leaks==2 && g.news==1);
    hold(90,0);
    assert(g.screen==PAPER && g.score==1550 && g.best==1550);
    hold(35,0);
    tap(PAD_START);
    assert(g.screen==INTRO && g.score==1550 && loaded==1);
    tap(PAD_START);
    g.time=1; g.score+=300; hold(45,0);
    tap(PAD_START);
    assert(g.level==1 && g.screen==INTRO && g.score==1550 && g.best==1850);
}

static void van_and_bikes(void) {
    fresh();
    tap(PAD_CIRCLE);
    assert(!g.leaks && !g.parcel.age && g.notice==FIND_FILE);
    g.folder=(Pickup){g.x,g.y,0,1};
    hold(1,0);
    assert(g.carrying);
    g.van=(PressVan){220*F,0,1,0};
    tap(PAD_CIRCLE);
    assert(g.carrying && !g.leaks && !g.van_near);
    g.van.leaving=1;
    g.van.x=g.x;
    hold(1,PAD_CIRCLE);
    assert(g.carrying && !g.leaks && !g.van_near);
    hold(360,PAD_CIRCLE);
    assert(!g.carrying && g.leaks==1 && g.news==0);
    fresh();
    g.bike[0]=(Rider){g.x+7*F,LANE_NEAR,20,0,1,0,1,34};
    tap(PAD_CROSS);
    assert(g.focus==0 && g.drops[0].perfect);
    hold(25,0);
    assert(g.splats==1 && g.chain==1 && g.score==350);
    hold(80,PAD_CROSS);
    assert(g.splats==1);
    fresh();
    g.foes[1]=(Foe){g.x,g.y,g.y/F,0,1,1,0};
    hold(1,0);
    assert(g.health==2);
    g.foes[2]=g.foes[1]; g.foes[2].hit=0;
    hold(1,0);
    assert(g.health==2);
}

static void overtime_and_boss(void) {
    fresh();
    g.level=2;
    g.leaks=3;
    g.splats=8;
    g.news=7;
    hold(80,0);
    assert(g.boss && g.mayor_hp==3 && g.screen==FLIGHT && g.health==3);
    g.bike[0].hit=UMBRELLA_UP;
    g.drops[0]=(Dropping){g.bike[0].x,(LANE_NEAR-79)*F,0,20,0,1,0,0};
    hold(1,0);
    assert(g.mayor_hp==3 && !g.drops[0].age);
    g.mayor_hp=0;
    hold(125,0);
    assert(g.screen==PAPER && g.news==8);
    tap(PAD_START); tap(PAD_START);
    assert(g.screen==FLIGHT && g.endless && loaded==0 && g.score==0);
    g.leaks=3;
    g.score=SCORE_MAX-50;
    g.van=(PressVan){160*F,0,40,0};
    g.parcel=(Parcel){0,0,26,0,0};
    hold(1,0);
    assert(g.score==SCORE_MAX && loaded==1 && g.leaks==4);
    g.health=0;
    hold(35,0);
    tap(PAD_START);
    assert(g.endless && loaded==0 && !g.leaks);
}

static void varied_inputs(void) {
    unsigned n=787;
    for(int run=0;run<80;run++) {
        fresh();
        g.level=run%3;
        g.endless=run&1;
        g.next_foe=2;
        unsigned prev=0;
        for(int i=0;i<5000;i++) {
            if (i%11==0) n=n*1664525u+1013904223u;
            unsigned mask=(n>>12)&(PAD_LEFT|PAD_RIGHT|PAD_UP|PAD_DOWN|PAD_CROSS|PAD_CIRCLE);
            game_step(mask,mask&~prev);
            prev=mask;
            assert(g.score>=0 && g.score<=SCORE_MAX);
            assert(g.health>=0 && g.health<=HEARTS);
            assert((unsigned)g.level<ROUTES && g.chain>=0 && g.chain<=5);
            assert(!g.carrying || (!g.folder.age && !g.parcel.age));
            assert(g.news>=-1 && g.news<15);
            if (g.screen==DEFEAT || g.screen==PAPER) break;
        }
    }
}

int main(void) {
    input_and_menu();
    route_results();
    van_and_bikes();
    overtime_and_boss();
    varied_inputs();
    puts("Game rules passed.");
    return 0;
}
