#include "world.h"

#define g game
#define PAGE_WORDS (128+64*256)
#define EDGE 525
#define BLOCK 768
#define FAR 5600
extern const uint32_t streets_data[];

void city_load(int level) {
    load_page(CITY_PAGE,streets_data+PAGE_WORDS*level,256);
    load_page(STREET_MAP,streets_data+PAGE_WORDS*3,256);
    load_page(PROPS_PAGE,streets_data+PAGE_WORDS*4,256);
}

/* Road markings have their own geometry so the lines stay straight through
 * the PS1's affine texture interpolation. Split the foreground into shorter
 * strips, where changes to depth are much greater across the face. */
static void stripe(int x,int r,int z0,int z1,int y,int color) {
    solid(project(x,y,z0),project(r,y,z0),project(r,y,z1),project(x,y,z1),color,0);
}
static void road(int offset) {
    static const int gutters[]={0x676083,0xb46673,0x322951};
    static const int walk[]={0x807d7b,0x945d65,0x403463};
    static const int asphalt[]={0x545777,0x76547c,0x2d2453};
    static const int yellow[]={0xffd759,0xffbf4a,0xf2a143};
    int level=g.level;
    int u=(level&1)*128,v=(level>>1)*128;
    if (level!=1) stripe(-1600,1600,200,FAR+300,0,gutters[level]);
    stripe(-EDGE,EDGE,200,FAR+80,0,asphalt[level]);
    for (int z=-offset%1024;z<4900;z+=1024) {
        int step=z<1130?128:z<2160?256:512;
        for (int j=0;j<1024;j+=step) {
            int near=z+j,far=near+step;
            if (far<295) continue;
            if (near<202) near=202;
            Point a=project(-EDGE,0,far),b=project(EDGE,0,far);
            Point c=project(-EDGE,0,near),d=project(EDGE,0,near);
            tex(a,b,d,c,STREET_MAP,u,v+128-(j+step)/8,128,step/8,NORMAL,0);
            for (int side=-1;side<=1;side+=2) {
                int x=side*EDGE,r=level==1 && side<0 ? -741:side*970;
                Point e=project(x,10,far),f=project(x,10,near);
                Point h=project(r,10,far),i=project(r,10,near);
                solid(e,side<0?a:b,side<0?c:d,f,gutters[level],0);
                tex(e,h,i,f,STREET_MAP,128,128+((1024-j-step)/8),64,step/8,walk[level],0);
            }
        }
    }
    for (int s=-1;s<=1;s+=2) {
        for (int z=225;z<=5070;z+=517)
            stripe(s*(EDGE-23),s*(EDGE-15),z,z+517,1,yellow[level]);
        for (int z=512-offset%512;z<4100;z+=512)
            stripe(s*163,s*176,z,z+217,1,level==2?0xffb1cb:0xffefd0);
    }
    for (int z=BLOCK*4-offset%(BLOCK*4);z<4300;z+=BLOCK*4) {
        for(int x=-468;x<490;x+=102)
            stripe(x,x+62,z,z+152,1,level==2?0xbca3d7:0xffefcb);
    }
}

static void bay(int side,int x,int z,int end,int k,int level,int floors) {
    int tile=k*64;
    int u=side<0 ? tile:tile+63;
    int w=side<0 ? 64:-64;
    int shade=side<0 ? NORMAL : (level==1?0x6a5265:level==2?0x846c88:0x696c7e);
    int front=side<0?0x59658a:level==1?0x9a7470:NORMAL;
    int r=x+side*800;
    int far=end;
    int near=z<265?265:z;
    int height=428;
    if (end<346) return;
    for (int i=0;i<floors;i++) {
        int y=i*height,h=y+height;
        if (i && project(x,y,far).y<26) break;
        Point a=project(x,h,near),b=project(x,h,far);
        Point c=project(x,y,near),d=project(x,y,far);
        if (z>400) {
            tex(a,project(r,h,z),project(r,y,z),c,CITY_PAGE,
                side<0?tile+63:tile,64*i,side<0?-64:64,64,front,z-4);
        }
        if (outside4(a,b,d,c)) continue;
        if (z<1700) {
            int mid=(z+end)/2;
            Point m=project(x,h,mid),n=project(x,y,mid);
            tex(a,m,n,c,CITY_PAGE,u,i*64,w/2,64,shade,(near+mid)/2);
            tex(m,b,d,n,CITY_PAGE,u+w/2,i*64,w/2,64,shade,(far+mid)/2);
        } else tex(a,b,d,c,CITY_PAGE,u,i*64,w,64,shade,(near+far)/2);
    }
    if (z<2100) {
        int x1=x-side*73;
        int color=level==2 ? (k&1?0x5bedfa:0xff59ba):0x594063;
        solid(project(x1,292,near+20),project(x1,292,far-20),
              project(x1,265,far-20),project(x1,265,near+20),color,(near+far)/2-6);
        tex(project(x,300,near+20),project(x,300,far-20),
            project(x1,284,far-20),project(x1,284,near+20),
            CITY_PAGE,u,20,w,7,NORMAL,(near+far)/2-9);
    }
    int y=floors*height;
    if (z>1310 && y<1290) {
        int trim=level==2 ? 0x4ff5ee:0xf5d6b8;
        solid(project(x,y+20,z),project(x,y+20,end),project(x,y,end),project(x,y,z),trim,(near+far)/2);
        solid(project(x,y+20,z),project(r,y+20,z),project(r,y,z),project(x,y,z),trim,z-6);
    }
}
static void skyline(int side,int offset) {
    for (int i=7;i>=-1;i--) {
        int start=BLOCK*i-(offset% BLOCK);
        int z=start+8;
        int slot=(offset/BLOCK+i+32);
        int seed=slot*87+(side<0?11:34)+g.level*21;
        int k=(seed+slot/4*2)&3;
        int height=2+((seed/4)%3);
        int x=side*(718+(seed%5)*42);
        if (slot%4==0) z+=206;
        if (z>=FAR || start+BLOCK<=350) continue;
        bay(side,x,z,start+BLOCK,k,g.level,height);
    }
}
static void pillar(int x,int y,int z,int w,int h,int col) {
    Point a=project(x,y+h,z),b=project(x,y,z);
    int r=clamp(w*FOCAL/(z*2),1,35);
    Point c=a,d=b;
    a.x-=r; b.x-=r; c.x+=r; d.x+=r;
    solid(a,c,d,b,col,z);
}
static void lights(int side,int offset) {
    int pitch=BLOCK*2;
    for(int z=380+pitch-(offset+380)%pitch;z<4650;z+=pitch) {
        int x=side*574;
        int color=g.level==2?0xa673bc:0x343558;
        pillar(x,5,z,14,560,color);
        pillar(x,7,z,47,64,0x343255);
        int a=x-side*112;
        solid(project(x,565,z),project(a,594,z),project(a,580,z),project(x,544,z),color,z);
        solid(project(a-49,602,z),project(a+49,602,z),
              project(a+51,576,z),project(a-51,576,z),0x22243b,z-4);
        solid(project(a-43,581,z),project(a+43,581,z),
              project(a+37,566,z),project(a-37,566,z),g.level==2?0x80fafa:0xfff79d,z-7);
    }
}
/* The water plane is below the boardwalk. Thin strips of reflected light
 * move with the camera, while the two sailboats stay anchored in the bay. */
static void water(int offset) {
    int h=HORIZON+16;
    const int colors[]={0xe38091,0xb6729b,0x9065ad,0x6963ac,0x536bb7,0x326db3};
    box(0,h,281,164,0x4153a5);
    for (int i=0;i<6;i++) {
        int w=6+i*4;
        box(0,h,280,w,colors[i]);
        h+=w;
    }
    for (int i=0;i<58;i++) {
        int z=397+(i*939+12700-offset%6300)%6300;
        int x=-890-(i*593%2630);
        if (x+curve(z)+130-camera.x < -z*3/4-120) continue;
        int c=i%5 ? 0xff9d94 : 0xffdb9d;
        stripe(x-109,x+109,z,z+20+z/45,-79,c);
    }
    for (int i=0;i<2;i++) {
        int z=450+(i*3400+13600-offset%6800)%6800;
        int x=i?-2400:-1630;
        Point pt=project(x,57,z);
        if (pt.x < -66 || pt.x>194) continue;
        Pose p;
        pose(&p,x,-103,z,i?34:-37,0,wave(offset/18,175,2));
        model(&p,M_YACHT,0);
    }
}
static void railing(int offset) {
    for (int z=290+371-(offset+290)%371;z<5290;z+=371) {
        int e=z+371;
        pillar(-706,1,z,27,131,0x703945);
        pillar(-706,112,z,32,18,0xffd875);
        for (int y=44;y<115;y+=61) {
            solid(project(-706,y,z),project(-706,y,e),project(-706,y+14,e),
                  project(-706,y+14,z),y<60?0x903550:0xff9762,z+140);
        }
    }
}

static void sidewalk(int side,int offset) {
    Pose p;
    for (int i=0;i<6;i++) {
        int pitch=1024;
        int z=i*pitch+470+(side==1?437:0)-offset%pitch;
        if (z<318 || z>4470) continue;
        int n=i+offset/pitch;
        int x=side*623;
        if (g.level==2) {
            int col=n%2==0?0x47fffb:0xff529b;
            int y=n%3==0?311:396;
            /* Paired freestanding neon strips. */
            pillar(x,16,z,60,y,0x2c194a);
            pillar(x,38,z-11,29,y-39,col);
            pillar(x,16+y,z,64,20,col);
            continue;
        }
        int tree=(n%2==0 || (g.level==1 && side<0));
        int id=tree ? (g.level==0 ? M_TREE:M_PALM) : n%4==1?M_BIN:M_HYDRANT;
        if (tree && z>1810) id=g.level==0 ? M_TREE_FAR:M_PALM_FAR;
        Point pt=project(x,150,z);
        if (pt.x<-80 || pt.x>400) continue;
        pose(&p,x,10,z,n*37,0,0);
        model(&p,id,0);
    }
}

/* Painted directional signs along the avenue. Towers extend above the
 * boardwalk and carry the suspension cables in the sunset district. */
static void arch(int z) {
    int level=g.level;
    int post=level==0?0x436487:level==1?0xc63746:0x45265f;
    int edge=level==0?0x9dc8cb:level==1?0xff9455:0xff4397;
    int top=level==1 ? 1240:760;
    int w=level==1 ? 63:28;
    for (int i=-1;i<=1;i+=2) {
        int x=i*573;
        pillar(x,3,z,w,top,post);
        pillar(x-7,3,z-8,w/3,top,edge);
        pillar(x,7,z,w*2,94,post);
        if (level==1) {
            pillar(x,top,z,88,50,0xff8849);
            for (int s=-1;s<=1;s+=2) {
                int d=1430*s;
                int e=z+d;
                if (e<300) continue;
                solid(project(x,1181,z),project(x+37*i,243,e),
                      project(x+37*i,202,e),project(x,1141,z),edge,z+d/2);
                for (int j=1;j<5;j++)
                    pillar(x+7*i*j,0,z+d*j/5,11,1161-j*187,post);
            }
        }
    }
    for (int y=650;y<=720;y+=70) {
        solid(project(-585,y,z),project(585,y,z),project(585,y+28,z),
              project(-585,y+28,z),edge,z-11);
    }
    if (level==2) {
        for (int x=-541;x<550;x+=83)
            pillar(x,597,z-6,62,19,(x+g.tick*5)%160<77?0x55ffef:0x963eaf);
    }
    tex(project(-430,805,z),project(430,805,z),project(430,619,z),
        project(-430,619,z),PROPS_PAGE,0,128+level*38,160,38,NORMAL,z-118);
}

void city_draw(int tick) {
    int offset=tick*road_speed();
    if (g.level==1) water(offset);
    road(offset);
    if (g.level==1) railing(offset);
    else skyline(-1,offset);
    skyline(1,offset);
    for (int i=-1;i<=1;i+=2) {
        if (!(g.level==1 && i<0)) lights(i,offset);
        sidewalk(i,offset);
    }
    int period=g.level==2 ? BLOCK*5 : BLOCK*9;
    for (int z=370+period-(offset+370+period-4180%period)%period;z<5400;z+=period)
        arch(z);
}
