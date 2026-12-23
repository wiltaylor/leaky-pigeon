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
    "", "GRAB A YELLOW FILE FIRST", "MATCH THE PRESS VAN LANE",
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
static void burst(int x, int y, int z, int kind, int n) {
    for (int i=0; i<SPARKS && n; i++) {
        Particle *p = &g.fx[i];
        if (p->life) continue;
        *p = (Particle){x*F,y*F,z*F,16+rnd(18),rnd(337)-168,34+rnd(191),rnd(241)-120,kind};
        --n;
    }
}

static void award(int amount, int x, int y, int z) {
    int idx=0;
    for (int i=1; i<6; i++)
        if (g.points[i].life < g.points[idx].life) idx=i;
    g.points[idx]=(Points){x,y,z,48,amount};
    g.score=clamp(g.score+amount,0,SCORE_MAX);
}

static void remember(void) {
    if (g.demo) return;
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
    g.x=0; g.y=360*F;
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
    g.bike[0]=(Rider){.x=274*F,.z=2460*F,.kind=BOSS_KIND,.id=++g.serial};
    screen(FLIGHT);
    music(PURSUIT);
    sound(STING);
}

/* The road moves towards the camera. Speeds are distances per sixtieth of a
 * second. A serial number keeps a shot tied to one bike across slot reuse. */
static void cyclists(void) {
    if (!g.boss && --g.next_rider<=0) {
        for (int i=0;i<RIDERS;i++) {
            Rider *r=&g.bike[i];
            if (r->id) continue;
            int side=g.serial&1 ? 1:-1;
            int speed=(11+g.level*2+rnd(3))*F;
            int vx=(3+rnd(3))*F;
            int k=g.serial ? (g.serial+rnd(3))%4 : 0;
            *r=(Rider){.x=side*184*F,.z=(g.serial?2630:2150)*F,
                       .vx=-side*vx,.speed=speed,.kind=k,
                       .quip=rnd(10),.id=++g.serial,.yaw=-side*31};
            g.next_rider=107-12*g.level+rnd(33);
            break;
        }
    }
    for (int i=0;i<RIDERS;i++) {
        Rider *r=&g.bike[i];
        if (!r->id) continue;
        r->age++;
        if (r->hit) r->hit++;
        if (r->kind==BOSS_KIND) {
            int speed=F*(7+BOSS_HP-g.mayor_hp);
            int goal=wave(g.stage_time+51,225,285)*F;
            r->vx=clamp(goal-r->x,-speed,speed);
            if (r->hit>=UMBRELLA_DOWN) r->hit=0;
            /* After a splat he slows down and comes into close view under
             * the umbrella. Give him room to accelerate before it closes. */
            int close=r->hit && r->hit<UMBRELLA_DOWN-23;
            int ahead=(close?710:975)+wave(g.stage_time,149,42);
            r->speed=clamp(r->z-ahead*F,-16*F,21*F);
        } else if (r->hit) {
            r->vx=r->vx*15/16;
            r->speed=(r->hit<44?5:18)*F;
        } else if (distance(r->x,0)>=196*F) {
            r->vx=-r->vx;
        }
        r->x+=r->vx;
        r->z-=r->speed;
        int target=clamp(r->vx*3/5,-37,37);
        r->yaw+=clamp(target-r->yaw,-4,4);
        if (r->z<330*F) r->id=0;
    }
}

static void player(unsigned pad) {
    int horizontal=!!(pad&PAD_RIGHT)-!!(pad&PAD_LEFT);
    int vertical=!!(pad&PAD_UP)-!!(pad&PAD_DOWN);
    int diagonal=horizontal && vertical;
    g.vx+=clamp(horizontal*(diagonal?150:182)-g.vx,-31,31);
    g.vy+=clamp(vertical*(diagonal?85:101)-g.vy,-20,20);
    g.x=clamp(g.x+g.vx,-MAX_X*F,MAX_X*F);
    g.y=clamp(g.y+g.vy,LOW_FLIGHT*F,HIGH_FLIGHT*F);
    if (g.invincible) g.invincible--;
    if (g.kick) g.kick--;
    if (g.shake) g.shake--;
    if (g.reload) g.reload--;
    if (g.rush) g.rush--;
    if (g.combo && !--g.combo) g.chain=0;
}

static void hazard(void) {
    if (--g.next_foe<=0) {
        for (int i=0;i<FOES;i++) {
            Foe *f=&g.foes[i];
            if (f->age) continue;
            int is_gull=(g.level || g.endless) && rnd(3)==1;
            int base=clamp(g.y/F+36-rnd(73),LOW_FLIGHT,HIGH_FLIGHT);
            int x=clamp(g.x/F+63-rnd(127),-358,358);
            *f=(Foe){x*F,base*F,2870*F,base,(18+3*g.level+(is_gull?6:0))*F,is_gull,1,0};
            g.next_foe=209-40*g.level+rnd(65);
            if (g.endless) g.next_foe=clamp(145-g.tick/150,68,145)+rnd(60);
            if (g.boss) g.next_foe=109+rnd(52);
            sound(ALARM);
            break;
        }
    }
    for (int i=0;i<FOES;i++) {
        Foe *f=&g.foes[i];
        if (!f->age) continue;
        f->age++;
        f->z-=f->speed;
        if (f->hit) {
            f->y-=f->hit++*11;
        } else {
            f->y=(f->base+wave(f->age,115,f->kind?15:34))*F;
            if (!g.invincible && distance(f->x,g.x)<105*F &&
                distance(f->y,g.y)<68*F && distance(f->z,BIRD_Z*F)<85*F) {
                f->hit=1;
                --g.health;
                g.invincible=114;
                g.shake=12;
                g.chain=g.combo=0;
                notice(HIT,72);
                burst(g.x/F,g.y/F,BIRD_Z,FEATHER,15);
                sound(YELP);
            }
        }
        if (f->z<190*F || f->y<10*F) f->age=0;
    }
}

static void pickup(Pickup *p,int bread) {
    if (!bread && (g.carrying || g.parcel.age || g.boss ||
                   (!g.endless && g.leaks>=routes[g.level].files))) return;
    if (p->delay && --p->delay) return;
    if (!p->age) {
        int tutorial=!bread && !g.level && !g.leaks;
        int lane=(g.level+g.leaks+1)&1;
        p->x=(tutorial ? -222 : bread ? rnd(641)-320 : (lane?-1:1)*(204+rnd(111)))*F;
        p->y=(tutorial ? 409 : bread ? 277+rnd(187) : (lane?467:269))*F;
        p->z=(tutorial?2310:2700)*F;
        if (!bread) g.file_count++;
    }
    ++p->age;
    p->z-=(road_speed()-(bread?1:3))*F;
    int y=pickup_height(p);
    if (distance(g.x,p->x)<115*F && distance(g.y,y)<80*F &&
        distance(p->z,BIRD_Z*F)<121*F) {
        burst(p->x/F,y/F,p->z/F,bread?HEART_DUST:GOLD_DUST,11);
        award(bread?150:100,p->x/F,y/F+45,p->z/F);
        if (bread) {
            g.rush=300;
            notice(g.health<HEARTS ? SAVED:BREAD_BUFF,95);
            if (g.health<HEARTS) g.health++;
            sound(CRUNCH);
        } else {
            g.carrying=1;
            g.van.delay=26;
            g.notice_age=0;
            sound(PAPER_RUSTLE);
        }
        p->age=0;
        p->delay=bread?710:73;
    } else if (p->z<365*F) {
        p->age=0;
        p->delay=bread?472:30;
    }
}

static void news_van(unsigned pad,unsigned pressed) {
    if (g.boss) return;
    PressVan *v=&g.van;
    Parcel *p=&g.parcel;
    if (!v->age && g.carrying && --v->delay<=0) {
        int side=g.folder.x<0?1:-1;
        *v=(PressVan){side*343*F,2790*F,0,1,0};
        sound(WHISTLE);
    }
    if (v->age) {
        ++v->age;
        if (v->age>304 && !p->age) v->leaving=1;
        if (v->leaving) v->z+=34*F;
        else v->z-=clamp(v->z-1020*F,0,22*F);
        if (v->z>3580*F) {
            v->age=0;
            v->delay=53;
        }
    }
    g.van_near=g.carrying && v->age && !v->leaving && v->z<1530*F &&
               distance(g.x,v->x)<=MAGNET*F;
    if ((pad&PAD_CIRCLE) && g.van_near) {
        g.carrying=g.van_near=0;
        g.notice_age=0;
        *p=(Parcel){g.x,g.y,BIRD_Z*F,1,g.x,g.y};
        sound(FLUSH);
    } else if ((pressed&PAD_CIRCLE) && !p->age && (g.endless || g.leaks<routes[g.level].files)) {
        notice(!g.carrying ? FIND_FILE : v->age&&!v->leaving ? GET_CLOSER : NO_VAN,67);
    }
    if (!p->age) return;
    int t=p->age++;
    p->x=p->start_x+(v->x-p->start_x)*t/32;
    p->y=p->start_y+(190*F-p->start_y)*t/32+t*(32-t)*7;
    p->z=BIRD_Z*F+(v->z-BIRD_Z*F)*t/32;
    if (t>=32) {
        g.news=g.endless ? 9+g.leaks%6 : (g.level==0?0:g.level==1?2:5)+g.leaks;
        g.news_age=186;
        g.leaks++;
        v->leaving=1;
        p->age=0;
        award(1000,v->x/F,255,v->z/F);
        burst(p->x/F,196,p->z/F,GOLD_DUST,21);
        sound(CASH);
    }
}

static void tag(Rider *r,int perfect) {
    r->hit=1;
    g.combo=240;
    g.chain=clamp(g.chain+1,1,5);
    if (r->kind==BOSS_KIND) g.mayor_hp--;
    else g.splats++;
    int x=r->x/F,y=RIDER_HEIGHT+10,z=r->z/F;
    burst(x,y,z,MILK,16);
    if (perfect) {
        burst(x,y,z,GOLD_DUST,11);
        sound(DING);
    }
    /* Keep the score beside the rider and the speech balloon above. */
    int side=r->x>g.x*7/16 ? -1:1;
    award((r->kind==BOSS_KIND?500:100)*g.chain+(perfect?250:0),x+side*195,y-28,z);
    g.shake=5;
    sound(PLOP);
}

static void fire(unsigned pad,unsigned pressed) {
    g.focus=-1;
    int best=1000;
    for (int i=0;i<RIDERS;i++) {
        Rider *r=&g.bike[i];
        if (!r->id || r->hit || r->z>1430*F || r->z<795*F) continue;
        int dx=distance(g.x,r->x)/F;
        int cost=dx+distance(1110,r->z/F)/6;
        if (dx<132 && cost<best) { g.focus=i; best=cost; }
    }
    if (!(pad&PAD_CROSS) || g.reload) return;
    for (int i=0;i<DROPS;i++) {
        Dropping *d=&g.drops[i];
        if (d->age) continue;
        Rider *r=g.focus<0 ? NULL : &g.bike[g.focus];
        *d=(Dropping){g.x,g.y-25*F,(BIRD_Z-42)*F,g.vx/3,F,10*F,
                      r?r->id:0,1,0,r && perfect_aim(r) && (pressed&PAD_CROSS)};
        g.reload=g.rush?10:26;
        g.kick=9;
        sound(FLUSH);
        break;
    }
}

static void falling(void) {
    const int head=RIDER_HEIGHT*F;
    for (int i=0;i<DROPS;i++) {
        Dropping *d=&g.drops[i];
        if (!d->age) continue;
        d->age++;
        if (d->stain) {
            d->z-=road_speed()*F;
            if (++d->stain>60 || d->z<240*F) d->age=0;
            continue;
        }
        /* Cap the tracking correction so a miss is still possible. At the
         * last step the remaining gap is closed in a single tick. */
        d->vy-=12;
        for (int j=0;j<RIDERS;j++) {
            Rider *r=&g.bike[j];
            if (!r->id || r->hit || r->id!=d->target_id) continue;
            int eta=clamp((d->y-head)/(-d->vy+55),1,28);
            d->vx=clamp((r->x-d->x)/eta+r->vx,-20*F,20*F);
            d->vz=clamp((r->z-d->z)/eta-r->speed,-18*F,59*F);
        }
        d->x+=d->vx;
        d->y+=d->vy;
        d->z+=d->vz;
        for (int j=0;j<FOES;j++) {
            Foe *f=&g.foes[j];
            if (!f->age || f->hit) continue;
            if (distance(d->x,f->x)<67*F && distance(d->y,f->y)<43*F &&
                distance(d->z,f->z)<62*F) {
                burst(f->x/F,f->y/F,f->z/F,SPARKS_FX,12);
                award(250,f->x/F,f->y/F+38,f->z/F);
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
                distance(d->x,r->x)<101*F && distance(d->z,r->z)<105*F &&
                distance(d->y,220*F)<22*F) {
                burst(d->x/F,220,d->z/F,MILK,8);
                d->age=0;
                sound(DING);
            }
            if (r->hit) continue;
            if (distance(d->x,r->x)<48*F && distance(d->z,r->z)<77*F &&
                distance(d->y,head)<31*F) {
                tag(r,d->perfect && r->id==d->target_id);
                d->age=0;
            }
        }
        if (d->age && d->y<=4*F) {
            d->stain=1;
            burst(d->x/F,4,d->z/F,MILK,4);
        }
    }
}

static void effects(void) {
    for (int i=0;i<SPARKS;i++) {
        Particle *p=&g.fx[i];
        if (!p->life) continue;
        p->x+=p->vx;
        p->y+=p->vy;
        p->z+=p->vz;
        p->vy-=11;
        p->life--;
        if (p->z<140*F || p->y<0) p->life=0;
    }
    for (int i=0;i<6;i++) if (g.points[i].life) {
        Points *p=&g.points[i];
        --p->life;
        p->y+=2;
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
            if (r->z>590*F) r->z-=2*F;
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

/* Run a hands-off sample on the same streets with ordinary controller input.
 * Never copy its score into the player's high score. */
static unsigned demo_pad(void) {
    int x=0,y=363;
    if (g.carrying) {
        if (g.van.age) x=g.van.x/F;
    } else if (g.folder.age) {
        x=g.folder.x/F;
        y=g.folder.y/F;
    } else {
        for (int i=0;i<RIDERS;i++) {
            Rider *r=&g.bike[i];
            if (r->id && !r->hit && r->z>=800*F && r->z<=1940*F) {
                x=(r->x+3*r->vx)/F;
                break;
            }
        }
    }
    for (int i=0;i<FOES;i++) {
        Foe *f=&g.foes[i];
        if (f->age && !f->hit && f->z<1440*F && f->z>506*F &&
            distance(f->x,g.x)<174*F && distance(f->y/F,y)<102)
            y=f->y>369*F ? 253:483;
    }
    unsigned pad=PAD_CROSS|PAD_CIRCLE;
    int dx=x*F-g.x-2*g.vx,dy=y*F-g.y-2*g.vy;
    if (distance(dx,0)>21*F) pad|=dx<0 ? PAD_LEFT:PAD_RIGHT;
    if (distance(dy,0)>12*F) pad|=dy<0 ? PAD_DOWN:PAD_UP;
    return pad;
}

static void demo(void) {
    static int route;
    reset(route,0,0);
    scene_load(route);
    music(DAY+route);
    route=(route+1)%ROUTES;
    g.demo=1;
    screen(FLIGHT);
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
    if (g.demo) {
        if (confirm) enter_route(0,0,0);
        else if (pressed&(PAD_CIRCLE|PAD_SELECT|PAD_TRIANGLE)) {
            home();
            g.from=TITLE;
            screen(GUIDE);
        } else if (g.age>=602 || g.screen!=FLIGHT) home();
        else run(demo_pad(),0);
        return;
    }
    switch (g.screen) {
        case TITLE:
            if (confirm) enter_route(0,0,0);
            else if (pressed & (PAD_SELECT|PAD_TRIANGLE|PAD_CIRCLE)) {
                g.from=TITLE;
                screen(GUIDE);
                sound(BUTTON);
            } else if (g.age>=720) demo();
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
