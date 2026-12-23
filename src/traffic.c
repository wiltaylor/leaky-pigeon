#include "world.h"

#define g game

/* Project the shadow onto the asphalt. The three strips form an octagon
 * without darkening any pixel twice when the GPU blends them. */
static void shadow(int x,int z,int rx,int rz) {
    int a=rx*2/3,b=rz*2/3;
    Point p=project(x-a,2,z+rz),q=project(x+a,2,z+rz);
    Point l=project(x-rx,2,z+b),r=project(x+rx,2,z+b);
    Point u=project(x-rx,2,z-b),v=project(x+rx,2,z-b);
    Point i=project(x-a,2,z-rz),j=project(x+a,2,z-rz);
    if (outside4(p,q,j,i)) return;
    int c=TRANSLUCENT|bgr(0x0c0726);
    face4(0,p.xy,q.xy,r.xy,l.xy,c);
    face4(0,l.xy,r.xy,v.xy,u.xy,c);
    face4(0,u.xy,v.xy,j.xy,i.xy,c);
}

static void bike(const Rider *r) {
    Pose p,q;
    int x=r->x/F,z=r->z/F;
    if (project(x,260,z).y>242) return;
    int t=r->age;
    int roll=-r->yaw/7+(r->hit ? wave(r->hit,19,6) : wave(t,34,2));
    shadow(x,z,47,70);
    pose(&p,x,0,z,r->yaw,0,roll);
    int distant=z>1570 && !r->hit && r->kind!=BOSS_KIND;
    model(&p,distant?M_DISTANT0+r->kind:M_CYCLE,0);
    for (int i=-1;i<=1;i+=2) {
        joint(&q,&p,0,35,i*54,t*17,0);
        model(&q,z>1410?M_WHEEL_FAR:M_WHEEL,0);
    }
    if (distant) return;
    model(&p,M_PEDAL0+((t/4)&7),0);
    joint(&q,&p,0,wave(t,16,2),0,r->hit?3:0,-roll/2);
    model(&q,M_RIDER0+r->kind,0);
    if (r->hit) {
        if (r->kind==BOSS_KIND && r->hit>=UMBRELLA_UP) model(&p,M_UMBRELLA,0);
        else model(&q,M_GUNK,-6);
    }
}

static void press_van(void) {
    PressVan *v=&g.van;
    int x=v->x/F,z=v->z/F;
    shadow(x,z,113,198);
    Pose p,q;
    pose(&p,x,wave(v->age,20,2),z,0,0,0);
    model(&p,M_VAN,0);
    tex(pin(&p,-99,178,-175),pin(&p,99,178,-175),
        pin(&p,99,33,-175),pin(&p,-99,33,-175),
        PROPS_PAGE,0,0,96,64,NORMAL,eye_z(100,z-175)-6);
    int a=x<camera.x?99:-99;
    int near=a<0?-175:81,far=a<0?81:-175;
    tex(pin(&p,a,178,near),pin(&p,a,178,far),
        pin(&p,a,33,far),pin(&p,a,33,near),
        PROPS_PAGE,96,0,112,64,0x6a7186,eye_z(100,z-47)-4);
    for (int s=-1;s<=1;s+=2) {
        int on=(v->age/7&1)==(s>0);
        solid(pin(&p,s*65,201,-148),pin(&p,s*13,201,-148),
              pin(&p,s*13,181,-148),pin(&p,s*65,181,-148),
              on?(s<0?RED:AQUA):0x36305e,eye_z(190,z-148)-7);
    }
    pose(&q,x,225,z-40,wave(v->age,201,69),-25,0);
    model(&q,M_DISH,0);
}

static void hazard(const Foe *f) {
    int x=f->x/F,y=f->y/F,z=f->z/F;
    Pose p,q;
    int roll=f->hit ? f->hit*6 : wave(f->age,88,5);
    if (f->hit && z<373) return;
    shadow(x,z,85,34);
    pose(&p,x,y,z,0,0,roll);
    if (f->kind) {
        model(&p,M_GULL,0);
        for (int i=0;i<2;i++) {
            int s=i?1:-1;
            joint(&q,&p,s*17,0,0,0,s*wave(f->age,29,28));
            model(&q,M_GULL_LEFT+i,0);
        }
    } else if (z>1530) {
        model(&p,M_DRONE_FAR,0);
    } else {
        model(&p,M_DRONE,0);
        for (int s=-1;s<=1;s+=2) {
            pose(&q,0,0,0,f->age*31,0,roll);
            q.t=local(&p,s*71,19,2);
            model(&q,M_ROTOR,0);
        }
    }
}

static void file(int x,int y,int z,int t) {
    Pose p;
    pose(&p,x,y,z,wave(t+31,155,18),-5,wave(t,82,7));
    model(&p,M_FOLDER,0);
    tex(pin(&p,-67,42,-10),pin(&p,67,42,-10),pin(&p,67,-45,-10),
        pin(&p,-67,-45,-10),PROPS_PAGE,0,64,80,52,NORMAL,eye_z(y,z)-35);
}

void actors_draw(void) {
    Pose p;
    shadow(g.x/F,BIRD_Z+85,112,54);
    for (int i=0;i<RIDERS;i++) if (g.bike[i].id) bike(&g.bike[i]);
    if (g.van.age) press_van();
    if (g.folder.age) {
        Pickup *a=&g.folder;
        shadow(a->x/F,a->z/F,63,32);
        file(a->x/F,pickup_height(a)/F,a->z/F,a->age);
    }
    if (g.parcel.age) file(g.parcel.x/F,g.parcel.y/F,g.parcel.z/F,g.tick);
    if (g.bread.age) {
        Pickup *a=&g.bread;
        pose(&p,a->x/F,pickup_height(a)/F,a->z/F,wave(a->age,90,24),0,wave(a->age,58,13));
        model(&p,M_BREAD,0);
    }
    for (int i=0;i<FOES;i++) if (g.foes[i].age) hazard(&g.foes[i]);
    for (int i=0;i<DROPS;i++) {
        Dropping *d=&g.drops[i];
        if (!d->age) continue;
        int x=d->x/F,y=d->y/F,z=d->z/F;
        if (d->stain) {
            solid(project(x-47,3,z+9),project(x,3,z+36),project(x+47,3,z-9),
                  project(x,3,z-38),WHITE,0);
            solid(project(x-15,3,z-34),project(x-31,3,z-4),project(x+21,3,z+30),
                  project(x+41,3,z+10),WHITE,0);
        } else {
            pose(&p,x,y,z,0,-d->vz/25,d->vx/20);
            model(&p,M_DROP,0);
        }
    }
}
