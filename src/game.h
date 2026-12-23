#pragma once
#include <stdint.h>
#include <psxpad.h>

/* Simulation units are sixteenths of a pixel. The world advances once per
 * NTSC field. The same integers drive movement, collision and aiming cues. */
#define F 16
#define RIDERS 4
#define FOES 3
#define DROPS 8
#define SPARKS 42
#define HEARTS 3
#define ROUTES 3
#define BOSS_KIND 4
#define BOSS_HP 3
#define MAGNET 49
#define LANE_NEAR 216
#define LANE_FAR 207
#define ROAD_MARK 210
#define LOW_FLIGHT 137
#define HIGH_FLIGHT 52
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
    int x, y, speed, kind, age, hit, quip, id;
} Rider;
typedef struct {
    int x, y, base, speed, kind, age, hit;
} Foe;
typedef struct {
    int x, y, vx, vy, target_id, age, stain, perfect;
} Dropping;
typedef struct {
    int x, y, life, vx, vy, kind;
} Particle;
typedef struct {
    int x, y, life, points;
} Points;
typedef struct {
    int x, y, delay, age;
} Pickup;
typedef struct {
    int x, delay, age, leaving;
} PressVan;
typedef struct {
    int x, y, age, start_x, start_y;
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
    int sound_off, music_off;
} Game;
extern Game game;
extern const Route routes[ROUTES];
extern const char *const headlines[][2];
extern const char *const quips[];
extern const char *const messages[];
int wave(int tick, int period, int amplitude);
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
