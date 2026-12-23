#include "world.h"
#include "art.h"

#define g game
#define WORDS(height) (128+64*(height))
extern const uint32_t cast_data[], skies_data[];

void cast_load(void) {
    geometry_init();
    for (int i=0;i<CAST_PAGES;i++)
        load_page(CAST_PAGE+i,cast_data+i*WORDS(256),256);
}

void scene_load(int level) {
    const uint32_t *sky=skies_data+level*2*WORDS(176);
    load_page(SKY1_PAGE,sky,176);
    load_page(SKY2_PAGE,sky+WORDS(176),176);
    city_load(level);
}

static void sky(void) {
    static const int fog[]={0x95e6fb,0xff976e,0x7149bc};
    int far=(g.level==0?214:g.level==1?158:479)+camera.x/11-curve(5600)/48;
    box(0,0,320,240,fog[g.level]);
    for (int i=far/256,x=-(far&255); x<320; ++i,x+=256)
        sprite(SKY1_PAGE+(i&1),x,-55,0,0,256,176,NORMAL);
    if (g.level==2) {
        int moon=155-camera.x/14+curve(5600)/37;
        sprite(PROPS_PAGE,moon-14,33,178,136,29,29,NORMAL);
    }
}

void badge(int t) {
    Pose p;
    look(0,0,113,137);
    pose(&p,0,-157,588,wave(t,194,12),-10,8);
    model(&p,M_BADGE,0);
    geometry_end();
    if (t%150<20) sparkle(132,123,(10-distance(t%150,10))/2,WHITE);
}

static void pigeon(int x,int y,int t) {
    Pose body,part,tip;
    int flap=t*9;
    int tilt=-g.vx/13;
    int bob=sn(flap+64)*8>>12;
    int turn=g.screen==INTRO?clamp(111-g.age,0,64):0;
    int yaw=turn*turn*(192-2*turn)*114/(64*64*64);
    int z=BIRD_Z-turn*4;
    pose(&body,x,y+bob-turn/2,z,g.vx/10+yaw,7+g.vy/20+g.kick/2,tilt);
    model(&body,M_PIGEON,0);
    pose(&part,0,0,0,yaw+(turn?wave(t,80,10)-17:wave(t,250,18))+g.vx/14,1,tilt);
    part.t=local(&body,0,60,42);
    model(&part,turn?M_PIGEON_HEAD:M_HEAD_BACK,-2);
    if (g.carrying) {
        joint(&part,&body,0,31,-36,-39,9);
        model(&part,M_LETTER,-24);
        tex(pin(&part,-34,22,-4),pin(&part,34,22,-4),
            pin(&part,34,-24,-4),pin(&part,-34,-24,-4),
            PROPS_PAGE,0,64,80,52,NORMAL,eye_z(part.t.y,part.t.z)-45);
    }
    for (int i=0;i<2;i++) {
        int s=i?1:-1;
        int lift=5+((sn(flap)*22)>>12);
        int flex=-6+((sn(flap-66)*23)>>12);
        joint(&part,&body,s*28,9,15,0,s*lift);
        model(&part,i?M_WING_RIGHT:M_WING_LEFT,0);
        joint(&tip,&part,s*68,11,0,0,s*flex);
        model(&tip,i?M_WINGTIP_RIGHT:M_WINGTIP_LEFT,0);
    }
}

void stage_draw(void) {
    int t=g.screen==INTRO ? g.age/3 : g.tick+36;
    int x=g.x/F, y=g.y/F;
    int j=g.shake;
    look(x*7/16,308+y*9/16,160+wave(t,7,j/3),120+wave(t,5,j/4));
    camera.bend=wave(t,983,58+g.level*14)+wave(t+348,627,17);
    sky();
    city_draw(t);
    actors_draw();
    pigeon(x,y,t);
    geometry_end();
    flight_cues();
}
