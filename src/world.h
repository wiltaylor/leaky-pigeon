#pragma once
#include "game.h"
#include "gpu.h"
#include "models.h"

/* Coordinates in centimetres. +Y points up. The road recedes into +Z.
 * The GTE represents one turn as 256 angle steps in our animation tables. */
#define FOCAL 222
#define COS_PITCH 3956
#define SIN_PITCH 1061
#define CITY_PAGE MID1_PAGE
#define STREET_MAP MID2_PAGE
#define PROPS_PAGE STREET_PAGE
#define HORIZON 60
#define DOUBLE_SIDED 0x80000000u
#define TRANSLUCENT 0x02000000u
typedef struct {
    union { struct { int16_t x,y; }; uint32_t xy; };
    int z;
} Point;
typedef struct { int x,y,z; } Vec;
typedef struct { int m[3][3]; Vec t; } Pose;
typedef struct { int x,y,sx,sy,bend; } Camera;
extern Camera camera;
extern const int16_t sine[256];
static inline int sn(int a) { return sine[a&255]; }
static inline int cs(int a) { return sine[(a+64)&255]; }
static inline uint32_t bgr(uint32_t c) {
    return (c>>16)|((c&255)<<16)|(c&0xff00);
}
static inline int eye_y(int y,int z) {
    return ((camera.y-y)*COS_PITCH-z*SIN_PITCH)>>12;
}
static inline int eye_z(int y,int z) {
    return ((camera.y-y)*SIN_PITCH+z*COS_PITCH)>>12;
}
/* The road is described in lane coordinates. The track is tangent to the
 * bird's lane at its current position, then bends towards the next district.
 * Rigid models get this translation once, at their origin. */
static inline int curve(int z) {
    int d=z-BIRD_Z;
    return (((d*d)>>11)*camera.bend)>>10;
}
static inline Point project_raw(int x,int y,int z) {
    int d=eye_z(y,z);
    int scale=(FOCAL<<12)/(d<115?115:d);
    return (Point){.x=camera.sx+(((x-camera.x)*scale)>>12),
                   .y=camera.sy+((eye_y(y,z)*scale)>>12),.z=d};
}
static inline Point project(int x,int y,int z) {
    return project_raw(x+curve(z),y,z);
}
static inline int outside4(Point a,Point b,Point c,Point d) {
    return (a.x<0&&b.x<0&&c.x<0&&d.x<0) ||
           (a.x>=320&&b.x>=320&&c.x>=320&&d.x>=320) ||
           (a.y<27&&b.y<27&&c.y<27&&d.y<27) ||
           (a.y>=240&&b.y>=240&&c.y>=240&&d.y>=240);
}
static inline void solid(Point a,Point b,Point c,Point d,int color,int order) {
    if (!outside4(a,b,c,d)) face4(order,a.xy,b.xy,c.xy,d.xy,bgr(color));
}
static inline void tex(Point a,Point b,Point c,Point d,int page,
                       int u,int v,int w,int h,int tint,int order) {
    if (!outside4(a,b,c,d))
        mapping(order,a.xy,b.xy,c.xy,d.xy,page,u,v,w,h,tint);
}

void geometry_init(void);
void look(int x,int y,int sx,int sy);
void pose(Pose *p,int x,int y,int z,int yaw,int pitch,int roll);
void joint(Pose *p,const Pose *parent,int x,int y,int z,int rx,int rz);
Vec local(const Pose *p,int x,int y,int z);
Point pin(const Pose *p,int x,int y,int z);
void model(const Pose *p,int id,int bias);
void city_draw(int tick);
void city_load(int level);
void actors_draw(void);
void flight_cues(void);
