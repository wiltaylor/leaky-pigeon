#pragma once
#include <stdint.h>
#include <psxpad.h>

/* Positions are sixteenths of a centimetre relative to the moving camera.
 * The same world-space volumes drive collection, aiming and collision. */
#define F 16
#define BIRD_Z 614
#define RIDERS 4
#define FOES 3
#define DROPS 8
#define SPARKS 42
#define HEARTS 3
#define ROUTES 3
#define BOSS_KIND 4
#define BOSS_HP 3
#define MAGNET 149
#define LOW_FLIGHT 242
#define HIGH_FLIGHT 496
#define MAX_X 398
#define RIDER_HEIGHT 162
#define UMBRELLA_UP 55
#define UMBRELLA_DOWN 151
#define SCORE_MAX 999999

static inline int clamp(int x, int lo, int hi) { return x < lo ? lo : x > hi ? hi : x; }
static inline int distance(int a, int b) { return a>b ? a-b : b-a; }

enum Screen { TITLE, INTRO, FLIGHT, PAUSE, GUIDE, PAPER, DEFEAT, SCOOP };
enum Sound { COOO, BUTTON, FLUSH, PLOP, DING, PAPER_RUSTLE, CASH, YELP, ALARM, CRUNCH,
             CHEER, WHISTLE, STING, FANFARE, FAIL };
enum Song { THEME, DAY, DUSK, NIGHT, PURSUIT, BYLINE, SILENCE };
enum Effect { MILK, GOLD_DUST, FEATHER, HEART_DUST, SPARKS_FX };
enum Notice { NONE, FIND_FILE, GET_CLOSER, NO_VAN, BREAD_BUFF, HIT, SAVED, LOW_TIME };

typedef struct {
    const char *name;
    int duration, files, hits;
} Route;

typedef struct {
    int x, z, vx, speed, kind, age, hit, quip, id, yaw;
} Rider;
typedef struct {
    int x, y, z, base, speed, kind, age, hit;
} Foe;
typedef struct {
    int x, y, z, vx, vy, vz, target_id, age, stain, perfect;
} Dropping;
typedef struct {
    int x, y, z, life, vx, vy, vz, kind;
} Particle;
typedef struct {
    int x, y, z, life, points;
} Points;
typedef struct {
    int x, y, z, delay, age;
} Pickup;
typedef struct {
    int x, z, delay, age, leaving;
} PressVan;
typedef struct {
    int x, y, z, age, start_x, start_y;
} Parcel;
typedef struct {
    enum Screen screen, from;
    int age, tick, level, endless, boss, mayor_hp;
    int score, best, base_score, seconds_bonus, record;
    int time, leaks, splats, chain, combo, health, pause_item;
    int x, y, vx, vy, invincible, reload, rush, kick, shake, carrying;
    int next_rider, next_foe, serial, file_count, notice_age, notice;
    int news, news_age, focus, van_near, stage_time;
    unsigned seed;
    Pickup folder, bread;
    PressVan van;
    Parcel parcel;
    Rider bike[RIDERS];
    Foe foes[FOES];
    Dropping drops[DROPS];
    Particle fx[SPARKS];
    Points points[6];
    int sound_off, music_off, demo;
} Game;
extern Game game;
extern const Route routes[ROUTES];
extern const char *const headlines[][2];
extern const char *const quips[];
extern const char *const messages[];
static inline int road_speed(void) { return 16+game.level*2; }
static inline int perfect_aim(const Rider *r) {
    return distance(game.x,r->x)<=53*F && r->z>=875*F && r->z<=1270*F;
}
int wave(int tick, int period, int amplitude);
static inline int pickup_height(const Pickup *p) { return p->y+wave(p->age,105,17*F); }
void game_init(void);
void game_step(unsigned pad, unsigned pressed);
void game_draw(void);
void cast_load(void);
void scene_load(int level);
void title_load(void);
void audio_init(void);
void audio_step(void);
void sound(enum Sound effect);
void music(enum Song song);
void music_pause(int paused);
