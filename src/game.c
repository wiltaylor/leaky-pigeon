#include "game.h"
#include <string.h>

Game game;
#define g game

const Route routes[ROUTES] = {
    {"CITY HALL", 60, 2, 4},
    {"SUNSET PIER", 65, 3, 6},
    {"NEON MILE", 70, 3, 8}
};

const char *const headlines[][2] = {
    {"CITY BANS CRUMBS", "NEAR PARK BENCHES"},
    {"MAYOR CAUGHT", "HOARDING BREAD"},
    {"PIER TOLL PAID", "IN STALE CHIPS"},
    {"GULLS ON MAYOR'S", "SECRET PAYROLL"},
    {"BREAD STASH FOUND", "ON MAYOR'S YACHT"},
    {"MAYOR USES DRONES", "TO SPY ON BIRDS"},
    {"CRUMB TAKES BRIBE", "FROM BIG BAGEL"},
    {"MAYOR FLEES", "ON CITY BIKE"},
    {"MAYOR RESIGNS", "IN DISGRACE"},
    {"CATS CAUGHT", "RIGGING ELECTION"},
    {"PARK STATUE SAYS", "'I HAVE HAD IT'"},
    {"DUCKS EXPOSED AS", "UNDERCOVER GEESE"},
    {"TRAFFIC LIGHTS", "RUN BY HAMSTERS"},
    {"PARK BENCH COSTS", "TWO MILLION LOAVES"},
    {"LOCAL SPARROW", "IS THREE BEES"}
};
const char *const quips[] = {
    "WOW. WARM.", "MY LYCRA!", "NOT AGAIN!", "OI!", "OH CRAP!",
    "WHY ME?!", "ON MY NEW BIKE?", "THAT BIRD!", "COO DID IT?", "I'M TELLING!"
};
const char *const messages[] = {
    "", "GRAB A YELLOW FILE FIRST", "FLY OVER THE PRESS VAN",
    "PRESS VAN ON ITS WAY!", "TOAST! RAPID FIRE!", "WATCH THE SKY!",
    "HEART REFILLED!", "10 SECONDS TO DEADLINE!"
};

static int rnd(int n) {
    g.seed = g.seed * 1664525u + 1013904223u;
    return (int)((g.seed >> 12) % (unsigned)n);
}

int wave(int t, int period, int amplitude) {
    int a = (t%period) * 256 / period;
    int x = a & 127;
    int y = (x * (128-x) * amplitude) >> 12;
    return a < 128 ? y : -y;
}

static void screen(enum Screen mode) {
    g.screen=mode;
    g.age=0;
}
static void notice(enum Notice n, int ticks) {
    g.notice = n;
    g.notice_age = ticks;
}
static void burst(int x, int y, int kind, int n) {
    for (int i=0; i<SPARKS && n; i++) {
        Particle *p = &g.fx[i];
        if (p->life) continue;
        *p = (Particle){x*F,y*F,14+rnd(18),rnd(81)-40,-rnd(55)-8,kind};
        --n;
    }
}

static void award(int amount, int x, int y) {
    int idx=0;
    for (int i=1; i<6; i++)
        if (g.points[i].life < g.points[idx].life) idx=i;
    g.points[idx]=(Points){clamp(x,23,297),clamp(y,62,198),48,amount};
    g.score=clamp(g.score+amount,0,SCORE_MAX);
}

static void remember(void) {
    g.record = g.score > g.best;
    if (g.record) g.best = g.score;
}

static void reset(int level, int score, int endless) {
    int best=g.best, user_music=g.music_off, user_sfx=g.sound_off;
    memset(&g,0,sizeof(g));
    g.best=best;
    g.music_off=user_music;
    g.sound_off=user_sfx;
    g.score=g.base_score=score;
    g.endless=endless;
    g.level=level;
    g.seed=0x74756974 + 87*level;
    g.time=routes[level].duration*60;
    g.health=HEARTS;
    g.x=88*F; g.y=91*F;
    g.next_rider=5;
    g.next_foe=level==0 && !endless ? 410 : 205;
    g.folder.delay=20;
    g.bread.delay=570;
    g.van.delay=100;
    g.focus=-1;
    g.news=-1;
}

static void home(void) {
    remember();
    reset(0,0,0);
    title_load();
    screen(TITLE);
    music_pause(0);
    music(THEME);
}

void game_init(void) {
    cast_load();
    home();
}

static void enter_route(int level, int score, int endless) {
    reset(level,score,endless);
    scene_load(level);
    screen(INTRO);
    music_pause(0);
    music(DAY+level);
    sound(COOO);
}

static void result(int won) {
    if (won) {
        g.seconds_bonus = ((g.time+59)/60)*20 + g.health*200;
        g.score=clamp(g.score+g.seconds_bonus,0,SCORE_MAX);
    }
    remember();
    screen(won ? PAPER : DEFEAT);
    music(won ? BYLINE : SILENCE);
    sound(won ? FANFARE : FAIL);
}

static void showdown(void) {
    g.boss=1;
    g.mayor_hp=BOSS_HP;
    g.time=30*60;
    g.next_rider=10000;
    g.next_foe=195;
    g.news_age=g.notice_age=0;
    g.stage_time=0;
    g.health=HEARTS;
    g.van=(PressVan){0};
    g.folder=(Pickup){0};
    g.carrying=g.van_near=g.invincible=g.shake=g.reload=0;
    g.focus=-1;
    g.bread.age=0;
    g.bread.delay=320;
    memset(g.foes,0,sizeof(g.foes));
    memset(g.drops,0,sizeof(g.drops));
    memset(g.bike,0,sizeof(g.bike));
    g.bike[0]=(Rider){370*F,LANE_NEAR,0,BOSS_KIND,0,0,0,++g.serial};
    screen(FLIGHT);
    music(PURSUIT);
    sound(STING);
}

/* Entries outside the left edge are deactivated by clearing their id,
 * so a projectile can never lock on to a new rider reusing the same slot. */
static void cyclists(void) {
    if (!g.boss && --g.next_rider<=0) {
        for (int i=0; i<RIDERS; ++i) {
            Rider *r=&g.bike[i];
            if (r->id) continue;
            int k = g.serial==0 ? 0 : (g.serial + rnd(3))%4;
            int speed = 20 + g.level*3 + rnd(5);
            int y = g.serial&1 ? LANE_NEAR : LANE_FAR;
            *r=(Rider){350*F,y,speed,k,0,0,rnd(10),++g.serial};
            g.next_rider=115 - 14*g.level + rnd(42);
            break;
        }
    }
    for (int i=0; i<RIDERS; ++i) {
        Rider *r=&g.bike[i];
        if (!r->id) continue;
        r->age++;
        if (r->hit) r->hit++;
        if (r->kind == BOSS_KIND) {
            int speed = 46+4*(BOSS_HP-g.mayor_hp);
            int goal = (156+wave(g.stage_time+66,250,112))*F;
            r->x+=clamp(goal-r->x,-speed,speed);
            if (r->hit>=UMBRELLA_DOWN) r->hit=0;
        } else {
            r->x-=r->speed+(r->hit ? 8:0);
            if (r->x<-34*F) r->id=0;
        }
    }
}

static void player(unsigned pad) {
    int horizontal = !!(pad&PAD_RIGHT) - !!(pad&PAD_LEFT);
    int vertical = !!(pad&PAD_DOWN) - !!(pad&PAD_UP);
    int speed = horizontal && vertical ? 32 : 43;
    g.vx += clamp(horizontal*speed-g.vx,-8,8);
    g.vy += clamp(vertical*speed-g.vy,-8,8);
    g.x=clamp(g.x+g.vx,26*F,293*F);
    g.y=clamp(g.y+g.vy,HIGH_FLIGHT*F,LOW_FLIGHT*F);
    if (g.invincible) g.invincible--;
    if (g.kick) g.kick--;
    if (g.shake) g.shake--;
    if (g.reload) g.reload--;
    if (g.rush) g.rush--;
    if (g.combo && !--g.combo) g.chain=0;
}

static void hazard(void) {
    if (--g.next_foe<=0) {
        for (int i=0; i<FOES; ++i) {
            Foe *f=&g.foes[i];
            if (f->age) continue;
            int base = 56+rnd(73);
            int is_gull = (g.level || g.endless) && rnd(3)==1;
            if (is_gull) base=clamp(g.y/F,53,136);
            *f=(Foe){405*F,base*F,base,25+5*g.level+(is_gull?14:0),is_gull,1,0};
            g.next_foe=210-43*g.level+rnd(60);
            if (g.endless) g.next_foe=clamp(145-g.tick/150,68,145)+rnd(60);
            if (g.boss) g.next_foe=99+rnd(52);
            sound(ALARM);
            break;
        }
    }
    for (int i=0; i<FOES; ++i) {
        Foe *f=&g.foes[i];
        if (!f->age) continue;
        f->age++;
        f->x-=f->speed;
        if (f->hit) {
            f->y+=f->hit++*3;
        } else {
            f->y=(f->base+wave(f->age,115,f->kind?4:12))*F;
            if (!g.invincible && distance(f->x,g.x)<23*F && distance(f->y,g.y)<15*F) {
                f->hit=1;
                --g.health;
                g.invincible=114;
                g.shake=12;
                g.chain=g.combo=0;
                notice(HIT,72);
                burst(g.x/F,g.y/F,FEATHER,15);
                sound(YELP);
            }
        }
        if (f->x<-24*F || f->y>254*F) f->age=0;
    }
}

static void pickup(Pickup *p, int bread) {
    if (!bread && (g.carrying || g.parcel.age || g.boss ||
                   (!g.endless && g.leaks>=routes[g.level].files))) return;
    if (p->delay && --p->delay) return;
    if (!p->age) {
        p->x=342*F;
        if (bread) p->y=(57+rnd(74))*F;
        else {
            /* Start at the bird's height for the tutorial. After that, put
             * each scoop in a different band so the player has to fly. */
            int lane=(g.level+g.leaks)&1;
            p->y=(!g.level && !g.leaks ? 90 : (lane?57:128)+rnd(6))*F;
            g.file_count++;
        }
    }
    ++p->age;
    p->x -= (bread ? 28:24) + g.level*2;
    int y=p->y+wave(p->age,105,6*F);
    int dx=distance(g.x,p->x), dy=distance(g.y,y);
    if (dx<26*F && dy<21*F) {
        burst(p->x/F,y/F,bread?HEART_DUST:GOLD_DUST,10);
        award(bread ? 150:100,p->x/F,y/F-17);
        if (bread) {
            g.rush=300;
            notice(g.health<HEARTS ? SAVED:BREAD_BUFF,95);
            if (g.health<HEARTS) g.health++;
            sound(CRUNCH);
        } else {
            g.carrying=1;
            g.van.delay=35;
            g.notice_age=0;
            sound(PAPER_RUSTLE);
        }
        p->age=0;
        p->delay=bread?730:85;
    } else if (p->x< -18*F) {
        p->age=0;
        p->delay=bread?485:30;
    }
}

static void news_van(unsigned pad, unsigned pressed) {
    if (g.boss) return;
    PressVan *v=&g.van;
    Parcel *p=&g.parcel;
    if (!v->age && g.carrying && --v->delay<=0) {
        *v=(PressVan){373*F,0,1,0};
        sound(WHISTLE);
    }
    if (v->age) {
        ++v->age;
        if (v->age>248 && !p->age) v->leaving=1;
        v->x -= v->leaving ? 43 : v->x > 224*F ? 32 : 13;
        if (v->x < -54*F) {
            v->age=0;
            v->delay=65;
        }
    }
    g.van_near = g.carrying && v->age && !v->leaving && v->x<322*F && v->x>15*F &&
                 distance(g.x,v->x)<=MAGNET*F;
    if ((pad&PAD_CIRCLE) && g.van_near) {
        g.carrying=g.van_near=0;
        v->leaving=0;
        g.notice_age=0;
        *p = (Parcel){g.x,g.y,1,g.x,g.y};
        sound(FLUSH);
    } else if ((pressed&PAD_CIRCLE) && !p->age && (g.endless || g.leaks<routes[g.level].files)) {
        notice(!g.carrying ? FIND_FILE : v->age&&!v->leaving ? GET_CLOSER : NO_VAN,67);
    }
    if (!p->age) return;
    int t=p->age++;
    p->x = p->start_x+(v->x-14*F-p->start_x)*t/26;
    p->y = p->start_y+(153*F-p->start_y)*t/26 - t*(26-t)*2;
    if (t>=26) {
        g.news=g.endless ? 9+g.leaks%6 : (g.level==0?0:g.level==1?2:5)+g.leaks;
        g.news_age=205;
        g.leaks++;
        v->leaving=1;
        p->age=0;
        award(1000,v->x/F,144);
        burst(p->x/F,153,GOLD_DUST,21);
        sound(CASH);
    }
}

static void tag(Rider *r, int perfect) {
    r->hit=1;
    g.combo=240;
    g.chain=clamp(g.chain+1,1,5);
    if (r->kind==BOSS_KIND) g.mayor_hp--;
    else g.splats++;
    int x=r->x/F+6, y=r->y-51;
    burst(x,y,MILK,16);
    if (perfect) {
        burst(x,y,GOLD_DUST,11);
        sound(DING);
    }
    award((r->kind==BOSS_KIND?500:100)*g.chain+(perfect?250:0),x+16,y-29);
    g.shake=5;
    sound(PLOP);
}

static void fire(unsigned pad, unsigned pressed) {
    g.focus=-1;
    int best=1000;
    /* Show a cue at the same instant that assist engages. A little lead
     * compensates for the time between releasing and reaching helmet height. */
    for (int i=0;i<RIDERS;i++) {
        Rider *r = &g.bike[i];
        if (!r->id || r->hit || r->x>311*F || r->x<0) continue;
        int d=distance(g.x/F, r->x/F+6-(r->kind==BOSS_KIND?0:13));
        if (d<best && d<29) { g.focus=i; best=d; }
    }
    if (!(pad&PAD_CROSS) || g.reload) return;
    for (int i=0;i<DROPS;i++) {
        Dropping *d=&g.drops[i];
        if (d->age) continue;
        *d=(Dropping){g.x-5*F,g.y+9*F,0,31,
                      g.focus<0?0:g.bike[g.focus].id,1,0,
                      best<=9 && (pressed&PAD_CROSS)};
        g.reload=g.rush ? 10:28;
        g.kick=9;
        sound(FLUSH);
        break;
    }
}

static void falling(void) {
    for (int i=0;i<DROPS;i++) {
        Dropping *d=&g.drops[i];
        if (!d->age) continue;
        d->age++;
        if (d->stain) {
            d->x-=36+g.level*3;
            if (++d->stain>60 || d->x<-20*F) d->age=0;
            continue;
        }
        d->vy += 5;
        d->y += d->vy;
        for (int j=0;j<RIDERS;j++) {
            Rider *r=&g.bike[j];
            if (!r->id || r->hit) continue;
            int head=(r->y-48)*F;
            if (r->id==d->target_id) {
                int gap = (r->x+6*F)-d->x;
                int eta = clamp((head-d->y)/(d->vy+15),1,26);
                d->vx=clamp(gap/eta-r->speed,-5*F,5*F);
            }
        }
        d->x+=d->vx;
        for (int j=0;j<FOES;j++) {
            Foe *f=&g.foes[j];
            if (!f->age || f->hit) continue;
            if (distance(d->x,f->x)<17*F && distance(d->y,f->y)<12*F) {
                burst(f->x/F,f->y/F,SPARKS_FX,12);
                award(250,f->x/F,f->y/F-10);
                f->hit=1;
                d->age=0;
                sound(DING);
                break;
            }
        }
        for (int j=0;j<RIDERS && d->age;j++) {
            Rider *r=&g.bike[j];
            if (!r->id) continue;
            if (r->kind==BOSS_KIND && r->hit>=UMBRELLA_UP &&
                distance(d->x,r->x+6*F)<29*F && d->y>=(r->y-78)*F && d->y<(r->y-49)*F) {
                burst(d->x/F,r->y-78,MILK,8);
                d->age=0;
                sound(DING);
            }
            if (r->hit || r->x<0 || r->x>311*F) continue;
            if (distance(d->x,r->x+6*F)<16*F && distance(d->y,(r->y-48)*F)<9*F) {
                tag(r,d->perfect && r->id==d->target_id);
                d->age=0;
            }
        }
        if (d->age && d->y>ROAD_MARK*F) {
            d->stain=1;
            burst(d->x/F,ROAD_MARK,MILK,4);
        }
    }
}

static void effects(void) {
    for (int i=0;i<SPARKS;i++) {
        Particle *p=&g.fx[i];
        if (!p->life) continue;
        p->x+=p->vx;
        p->y+=p->vy;
        p->vy+=3;
        p->life--;
    }
    for (int i=0;i<6;i++) if (g.points[i].life) {
        Points *p=&g.points[i];
        --p->life;
        p->y-=p->life&1;
    }
    if (g.notice_age) g.notice_age--;
    if (g.news_age) g.news_age--;
}

/* Keep the clinching splat or delivery visible before the paper goes to
 * print. Only visual effects and coasting cyclists advance during this beat. */
static void scoop(void) {
    g.notice_age=0;
    g.news_age=120;
    g.focus=-1;
    if (g.boss) g.news=8;
    screen(SCOOP);
    sound(CHEER);
}

static void finish(unsigned confirm) {
    if (g.age>=78 || (confirm && g.age>28)) {
        if (g.level==ROUTES-1 && !g.boss) showdown();
        else result(1);
        return;
    }
    if (g.age&1) {
        ++g.tick;
        effects();
        if (g.kick) --g.kick;
        if (g.shake) --g.shake;
        for (int i=0;i<RIDERS;i++) {
            Rider *r=&g.bike[i];
            if (!r->id) continue;
            r->age++;
            if (r->hit) r->hit++;
            if (r->x>25*F) r->x-=r->speed/2;
        }
    }
}

static void run(unsigned pad, unsigned pressed) {
    ++g.tick;
    ++g.stage_time;
    if (!g.endless && g.time>0) {
        if (--g.time==600) { notice(LOW_TIME,85); sound(ALARM); }
    }
    player(pad);
    cyclists();
    hazard();
    pickup(&g.folder,0);
    pickup(&g.bread,1);
    int last=g.leaks;
    news_van(pad,pressed);
    if (g.endless && g.leaks!=last && g.leaks%4==0) {
        g.level=(g.level+1)%ROUTES;
        scene_load(g.level);
        music(DAY+g.level);
    }
    fire(pad,pressed);
    falling();
    effects();
    const Route *route=&routes[g.level];
    if (g.health<=0) result(0);
    else if (g.boss && !g.mayor_hp) scoop();
    else if (!g.endless && !g.boss && g.leaks>=route->files && g.splats>=route->hits) scoop();
    else if (!g.endless && !g.time) result(0);
}

static void pause_menu(unsigned pressed) {
    if (pressed & (PAD_CIRCLE|PAD_START)) {
        screen(FLIGHT);
        music_pause(0);
        sound(BUTTON);
    } else if (pressed & (PAD_UP|PAD_DOWN)) {
        g.pause_item=(g.pause_item+(pressed&PAD_UP ? 5:1))%6;
        sound(BUTTON);
    } else if (pressed&PAD_CROSS ||
               (g.pause_item>=3 && g.pause_item<=4 && (pressed&(PAD_LEFT|PAD_RIGHT)))) {
        switch (g.pause_item) {
            case 0: screen(FLIGHT); music_pause(0); break;
            case 1: g.from=PAUSE; screen(GUIDE); break;
            case 2: enter_route(g.endless?0:g.level,g.base_score,g.endless); break;
            case 3: g.music_off^=1; break;
            case 4: g.sound_off^=1; break;
            case 5: home(); break;
        }
        sound(BUTTON);
    }
}

void game_step(unsigned pad, unsigned pressed) {
    ++g.age;
    int confirm = pressed&(PAD_START|PAD_CROSS);
    switch (g.screen) {
        case TITLE:
            if (confirm) enter_route(0,0,0);
            else if (pressed & (PAD_SELECT|PAD_TRIANGLE|PAD_CIRCLE)) {
                g.from=TITLE;
                screen(GUIDE);
                sound(BUTTON);
            }
            break;
        case INTRO:
            if (g.age>=108 || confirm) screen(FLIGHT);
            break;
        case FLIGHT:
            if (pressed&PAD_START) {
                screen(PAUSE);
                g.pause_item=0;
                music_pause(1);
                sound(BUTTON);
            } else run(pad,pressed);
            break;
        case PAUSE: pause_menu(pressed); break;
        case SCOOP: finish(confirm); break;
        case GUIDE:
            if (confirm || (pressed & (PAD_CIRCLE|PAD_TRIANGLE|PAD_SELECT))) {
                screen(g.from);
                sound(BUTTON);
            }
            break;
        case PAPER:
            if (g.age<32) break;
            if (pressed&PAD_CIRCLE) home();
            else if (confirm) {
                if (g.level+1==ROUTES) enter_route(0,0,1);
                else enter_route(g.level+1,g.score,0);
            }
            break;
        case DEFEAT:
            if (g.age<30) break;
            if (confirm) enter_route(g.endless?0:g.level,g.base_score,g.endless);
            else if (pressed&PAD_CIRCLE) home();
            break;
    }
}
