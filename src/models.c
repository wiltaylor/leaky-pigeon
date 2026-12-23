#include "world.h"
#include <psxgte.h>
#include <inline_c.h>

typedef struct { uint8_t a,b,c,d; uint32_t rgb; } Face;
typedef struct {
    const SVECTOR *verts;
    const Face *faces;
    int batches,count;
} Mesh;
#include "meshes.h"

Camera camera;
static Point points[258];
unsigned triangles;

void geometry_init(void) {
    InitGeom();
    gte_SetGeomScreen(FOCAL);
}
void look(int x,int y,int sx,int sy) {
    camera=(Camera){x,y,sx,sy,0};
    triangles=0;
    gte_SetGeomOffset(sx,sy);
}

/* Rigid transforms use Q12 rotation coefficients. A child's anchor follows
 * its parent even while the parent is banking or pitching. */
void pose(Pose *p,int x,int y,int z,int yaw,int pitch,int roll) {
    int a=cs(yaw), b=sn(yaw), c=cs(pitch), d=sn(pitch);
    int e=cs(roll), f=sn(roll);
    int bd=b*d>>12, ad=a*d>>12;
    p->m[0][0]=(a*e-bd*f)>>12;
    p->m[0][1]=(-a*f-bd*e)>>12;
    p->m[0][2]=b*c>>12;
    p->m[1][0]=c*f>>12;
    p->m[1][1]=c*e>>12;
    p->m[1][2]=d;
    p->m[2][0]=(-b*e-ad*f)>>12;
    p->m[2][1]=(b*f-ad*e)>>12;
    p->m[2][2]=a*c>>12;
    p->t=(Vec){x,y,z};
}
Vec local(const Pose *p,int x,int y,int z) {
    Vec v=p->t;
    v.x+=(p->m[0][0]*x+p->m[0][1]*y+p->m[0][2]*z)>>12;
    v.y+=(p->m[1][0]*x+p->m[1][1]*y+p->m[1][2]*z)>>12;
    v.z+=(p->m[2][0]*x+p->m[2][1]*y+p->m[2][2]*z)>>12;
    return v;
}
Point pin(const Pose *p,int x,int y,int z) {
    Vec v=local(p,x,y,z);
    return project_raw(v.x+curve(p->t.z),v.y,v.z);
}
void joint(Pose *p,const Pose *parent,int x,int y,int z,int rx,int rz) {
    p->t=local(parent,x,y,z);
    int c=cs(rx),d=sn(rx),e=cs(rz),f=sn(rz);
    for(int i=0;i<3;i++) {
        int a=parent->m[i][0],b=parent->m[i][1],r=parent->m[i][2];
        int q=(b*c-r*d)>>12;
        p->m[i][0]=(a*e+q*f)>>12;
        p->m[i][1]=(q*e-a*f)>>12;
        p->m[i][2]=(b*d+r*c)>>12;
    }
}

/* The SDK matrix macros also use t0 and t1. Isolate the register loads so
 * interprocedural register allocation never retains values in them. */
__attribute__((noipa)) static void camera_matrix(const MATRIX *m) {
    __asm__ volatile("":::"memory");
    gte_SetRotMatrix(m);
    gte_SetTransMatrix(m);
}
void model(const Pose *p,int id,int bias) {
    const Mesh *mesh=&meshes[id];
    /* A cool highlight during recovery keeps the player's silhouette and
     * held folder visible even on a busy street. Low byte is red. */
    int glow=id<=M_WINGTIP_RIGHT && game.invincible && game.tick%25<11;
    MATRIX m;
    for (int i=0;i<3;i++) {
        int y=p->m[1][i],z=p->m[2][i];
        m.m[0][i]=p->m[0][i];
        m.m[1][i]=(-COS_PITCH*y-SIN_PITCH*z)>>12;
        m.m[2][i]=(-SIN_PITCH*y+COS_PITCH*z)>>12;
    }
    m.t[0]=p->t.x-camera.x+curve(p->t.z);
    m.t[1]=eye_y(p->t.y,p->t.z);
    m.t[2]=eye_z(p->t.y,p->t.z);
    camera_matrix(&m);
    const SVECTOR *v=mesh->verts;
    Point *s=points;
    for(int n=mesh->batches;n>0;n--,v+=3,s+=3) {
        gte_ldv3c(v);
        gte_rtpt();
        gte_stsxy3(&s[0].xy,&s[1].xy,&s[2].xy);
        gte_stsz3(&s[0].z,&s[1].z,&s[2].z);
    }
    const Face *last=mesh->faces+mesh->count;
    for(const Face *f=mesh->faces;f<last;f++) {
        const Point *a=&points[f->a],*b=&points[f->b],*c=&points[f->c];
        int area=(b->x-a->x)*(c->y-a->y)-(b->y-a->y)*(c->x-a->x);
        if (area<=0 && !(f->rgb&DOUBLE_SIDED)) continue;
        if (a->z<114 || b->z<114 || c->z<114) continue;
        unsigned color=f->rgb&0xffffff;
        if (glow) color=((color&0xfefefe)>>1)+0x796322;
        if (f->d==255) {
            if (!area) continue;
            int z=(a->z+b->z+c->z)/3+bias;
            face3(z,a->xy,b->xy,c->xy,color);
            triangles++;
        } else {
            const Point *d=&points[f->d];
            if (d->z<114) continue;
            int z=((a->z+b->z+c->z+d->z)>>2)+bias;
            face4(z,a->xy,b->xy,c->xy,d->xy,color);
            triangles+=2;
        }
    }
}
