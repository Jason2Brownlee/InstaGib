// InstaGib rail launcher. Generate from the root of the checkout with
// cc -std=c99 src/launcher.c -lm -o /tmp/ig-gun && /tmp/ig-gun
// The finished NetQuake MDL is included so this isn't a build dependency.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W=256, H=128, FRAMES=7, MAXV=1024, MAXT=2048 };
enum { BLACK, STEEL, PLATE, COBALT, EDGE, VENT, STRIPE, RED,
       BLADE, COIL, ICE, WHITE, LENS, SOCKET, BADGE, HOT };
typedef struct { double x,y,z; } Point;
typedef struct { int a,b,c; } Triangle;
static int nv, nt, frame, charge, uv[MAXV][2];
static Triangle tris[MAXT];
static unsigned char positions[FRAMES][MAXV][4];
static FILE *out;

// All faces use an inset within a 32x64 atlas tile. Weathering stays
// fixed across animation frames and is repeatable across platforms.
static int paint(int tile, int u, int v) {
    int x = abs(2*u-31)/2, y = abs(2*v-63)/2;
    unsigned seed = (unsigned)(u+v*W+tile*8192);
    seed = (seed ^ (seed>>6)) * 0x9e3779b9u;
    int grain = (seed>>28)==0 ? -2 : (seed>>28)<4 ? -1 : (seed>>28)>13;
    int light = (x<10)+(x<7)+(x<4);
    int line = x==12 || y==28;
    int border = x>12 || y>28;
    int stud = (x-9)*(x-9)+(y-24)*(y-24);
    switch (tile) {
    case BLACK: return 2+light/2+grain;
    case STEEL: return 37+light+grain+(x==11?3:0);
    case PLATE:
        if (border) return 2;
        if (line) return 42;
        if (stud<=5) return stud<=2 ? 9 : 1;
        if (y==18 || y==19) return y==18?2:38;
        return 34+light+grain;
    case COBALT:
        if (border) return 220;
        if (line) return 42;
        if (stud<=5) return stud<=2 ? 10 : 1;
        if (y==19) return 219;
        return 215-light+grain;
    case EDGE: return 42+light+grain;
    case VENT:
        if (border) return 2;
        if (line) return 40;
        if (y<20 && x<9) {
            int row = (v+x/3)%8;
            if (row<4) return row==0 ? 0 : 2;
            if (row==4) return 43;
        }
        if (stud<=5) return stud<=2 ? 11 : 1;
        return 35+light+grain;
    case STRIPE:
        if (x>11) return 2;
        if (x==10) return 43;
        if (x>5 || y>24) return 215-light+grain;
        if (x>=4 || y==24) return 1;
        return x<2 ? 245 : 244;
    case RED:
        if (x>12 || y>28) return 2;
        if (x>10) return 249;
        if (v>24 && v<51 && x<7) return (v-24)%7<3 ? 2 : 72+grain;
        if (y==14 || x==8) return 247;
        return 75+grain;
    case BLADE:
        if (x>12) return 2;
        if (x==12) return 76;
        if (y<12 && x<8 && (v+x/3)%8<4) return 1;
        if (v>46 && v<51) return 45;
        if (v==46 || v==51) return 3;
        if (stud<=4) return stud==0?11:1;
        return x<9 ? 248 : 250;
    case COIL:
        if (x>12) return 212;
        if (v%12<3) return 210;
        if (v%12==3) return 246;
        return x<5 ? 245 : 244;
    case ICE: return 244;
    case WHITE: return 246;
    case LENS: return x<9 && y<20 ? 246 : 244;
    case SOCKET: return border?38 : line?1 : 219+grain;
    case BADGE: {
        // Stencilled lightning bolt above a row of recessed vents.
        if (border) return 2;
        if (line) return 39;
        if (stud<=4) return stud<=1 ? 11 : 1;
        if (v>41 && x<10) return v%5<3 ? 1 : 37+grain;
        v+=17;
        int a=u*3+v;
        if ((v>=24 && v<=39 && a>=76 && a<=96) ||
            (v>=36 && v<=42 && u>=12 && u<=21) ||
            (v>=39 && v<=55 && 2*u+v>=75 && 2*u+v<=(108-v*3/5)))
            return 246;
        return 216-light+grain;
    }
    case HOT: return x>10 ? 247 : 250;
    }
    abort();
}

// Positive X points downrange. Positive Y is the player's left.
static int vertex(Point p, int normal, int tile, int u, int v) {
    int i = nv++;
    if (i>=MAXV) abort();
    long x=lround((p.x-4)*8), y=lround((p.y+8)*16), z=lround((p.z+16)*16);
    if (x<0 || x>255 || y<0 || y>255 || z<0 || z>255) abort();
    unsigned char *b=positions[frame][i];
    b[0]=x; b[1]=y; b[2]=z; b[3]=normal;
    uv[i][0]=tile%8*32+u;
    uv[i][1]=tile/8*64+v;
    return i;
}
static void tri(int a,int b,int c) {
    if (nt>=MAXT) abort();
    tris[nt++]=(Triangle){a,b,c};
}
static void panel(Point a,Point b,Point c,Point d,int normal,int tile) {
    int i=vertex(a,normal,tile,2,61);
    vertex(b,normal,tile,2,2);
    vertex(c,normal,tile,29,2);
    vertex(d,normal,tile,29,61);
    tri(i,i+1,i+2); tri(i,i+2,i+3);
}

// Cross section from the left skirt over the spine to the right skirt.
// Only the top, sides and rear can be seen on a first-person weapon.
typedef struct { double x,y,z,w; } Section;
static void profile(Point *p,Section s,double bevel,double bottom) {
    double x=s.x,l=s.y+s.w,r=s.y-s.w,z=s.z;
    p[0]=(Point){x,l,bottom}; p[1]=(Point){x,l,z-bevel};
    p[2]=(Point){x,l-bevel,z}; p[3]=(Point){x,r+bevel,z};
    p[4]=(Point){x,r,z-bevel}; p[5]=(Point){x,r,bottom};
}
static void body(Section a,Section b,double bevel,double bottom,
                 int top,int edge,int side,int back) {
    Point p[6],q[6];
    int normals[]={32,7,5,130,104};
    int tiles[]={side,edge,top,edge,side};
    profile(p,a,bevel,bottom);
    profile(q,b,bevel,bottom);
    for (int i=0;i<5;i++) {
        // Mirror the lightning stencils on opposite sides of the receiver.
        panel(p[i],q[i],q[i+1],p[i+1],normals[i],tiles[i]);
        if (tiles[i]==BADGE && a.y<0)
            for (int j=nv-4;j<nv;j++) uv[j][0]=64*(BADGE%8)+31-uv[j][0];
    }
    int k=nv;
    for (int i=0;i<6;i++)
        vertex(p[i],143,back,16+lround((p[i].y-a.y)*13/a.w),
               61-lround((p[i].z-bottom)*59/(a.z-bottom)));
    for (int i=1;i<5;i++) tri(k,k+i,k+i+1);
}

static void lid(double x,double end,double z,double w,int mat) {
    panel((Point){x,w,z},(Point){end,w,z},(Point){end,-w,z},(Point){x,-w,z},5,mat);
}
// Reflect left-hand panels while preserving clockwise winding.
static void blade(int s,Point a,Point b,Point c,Point d,int tile) {
    a.y*=s; b.y*=s; c.y*=s; d.y*=s;
    if (s>0) panel(a,b,c,d,7,tile);
    else panel(d,c,b,a,130,tile);
}

static void model(void) {
    // Matches the idle pose and six charge stages in W_WeaponFrame.
    static const double kick[]={0, .83, 1, .79, .50, .24, .06};
    static const double lift[]={0, .85, .20, -.52, -.36, -.18, -.05};
    static const double spread[]={0, .45, 1, 1, .70, .37, .12};
    double k=kick[frame], d=spread[frame], h=lift[frame];
    double r=-1.25*k, f=-3.35*k, z=-.45*k;
    charge=frame ? frame-1 : 5;

    // Armoured receiver, sliding barrel and exposed plasma chamber.
    body((Section){8+r,0,-8.9+z,4.5},(Section){25+r,0,-9.3+z,3.2},
         1,-14,PLATE,STEEL,BLACK,BLACK);
    body((Section){17.65+r,0,-8.1+h,1.85},(Section){29+f,0,-8.1+h,1.85},
         .7,-12,COIL,ICE,COBALT,BLACK);
    for (int n=0;n<3;n++) {
        double x=20+f+n*2.65;
        body((Section){x,0,-7.88+h,2.1},(Section){x+.72,0,-7.88+h,2.1},
             .77,-12,STEEL,EDGE,BLACK,BLACK);
    }
    body((Section){26+f,0,-7.55+h,2.8},(Section){30.5+f,0,-7.45+h,2.92},
         .88,-13,VENT,COBALT,BLACK,STEEL);
    body((Section){29.4+f,0,-7.25+h,3},(Section){30.05+f,0,-7.25+h,3},
         .91,-13.1,ICE,ICE,ICE,ICE);
    body((Section){30.1+f,0,-7.1+h,3.12},(Section){32+f,0,-7.1+h,3.12},
         1,-13.25,PLATE,STEEL,BLACK,BLACK);

    for (int s=-1;s<=1;s+=2) {
        // Two forward rails, bright filaments protected by blue steel.
        body((Section){12+r,s*2.99,-7.96+z,1.35},(Section){28+r,s*2.68,-8.38+z,.78},
             .39,-12.5,STRIPE,COBALT,STEEL,BLACK);
        body((Section){10+r,s*3.12,-8.09+z,1.47},(Section){16.8+r,s*3.05,-7.66+z,1.36},
             .43,-13,BADGE,COBALT,BLACK,BLACK);
        // Swept radiator blades with a red leading edge, hinged at the muzzle.
        double y=5.94+1.02*d, t=-5.30+.37*d;
        Point a={15+r,4.73,-9.8+z}, b={18+r,y+.34,t};
        Point c={18+r,y-.34,t}, e={15+r,3.55,-9.8+z};
        Point p={24+r,4.15,-9.8+z}, q={20.5+r,y+.22,t-.38};
        Point u={20.5+r,y-.38,t-.38}, v={24+r,3.06,-9.8+z};
        blade(s,a,b,c,e,BLADE);
        blade(s,b,q,u,c,HOT);
        blade(s,e,c,u,v,RED);
        blade(s,p,q,b,a,RED);
        body((Section){13.25+r,s*3.83,-8.37+z,.86},(Section){21+r,s*3.89,-8.77+z,.73},
             .22,-11.5,COBALT,STEEL,BLACK,BLACK);
        body((Section){26.7+f,s*2.01,-6.85+h,.39},(Section){29.2+f,s*2.01,-6.85+h,.39},
             .14,-8.5,STEEL,EDGE,BLACK,ICE);
    }

    // The five emitter strips rise through the dark display as it recharges.
    body((Section){8+r,0,-7.48+z,1.99},(Section){17.85+r,0,-7.48+z,1.76},
         .41,-10.4,COBALT,EDGE,BLACK,STEEL);
    body((Section){10.1+r,0,-7.21+z,1.36},(Section){17.34+r,0,-7.21+z,1.28},
         .20,-8.2,PLATE,STEEL,BLACK,BLACK);
    lid(11.1+r,16.92+r,-7.1+z,.96,BLACK);
    for (int i=0;i<5;i++) {
        double x=11.55+r+i*1.07, w=.78-.047*i;
        lid(x,x+.67,-7.025+z,w,SOCKET);
        lid(x+.06,x+.61,(i<charge ? -6.94 : -7.32)+z,w-.06,LENS);
    }
}

static void byte(int n) { fputc(n&255,out); }
static void word(uint32_t n) { for (int i=0;i<4;i++) byte(n>>(8*i)); }
static void real(float f) { uint32_t n; memcpy(&n,&f,4); word(n); }

int main(void) {
    int verts=0,faces=0;
    for (frame=0;frame<FRAMES;frame++) {
        nv=nt=0;
        model();
        if (frame && (verts!=nv || faces!=nt)) abort();
        verts=nv; faces=nt;
    }
    out=fopen("progs/v_rail.mdl","wb");
    if (!out) { perror("v_rail.mdl"); return 1; }
    fwrite("IDPO",1,4,out); word(6);
    real(.125); real(.0625); real(.0625);
    real(4); real(-8); real(-16);
    real(36); real(0); real(0); real(0);
    word(1); word(W); word(H); word(nv); word(nt); word(FRAMES);
    word(0); word(0); real(2); word(0);
    for (int v=0;v<H;v++)
        for (int u=0;u<W;u++)
            byte(u+v ? paint(u/32+8*(v/64),u%32,v%64) : 0);
    for (int i=0;i<nv;i++) { word(0); word(uv[i][0]); word(uv[i][1]); }
    for (int i=0;i<nt;i++) {
        word(1); word(tris[i].a); word(tris[i].b); word(tris[i].c);
    }
    for (int j=0;j<FRAMES;j++) {
        char name[16]={0};
        snprintf(name,sizeof name,"rail%d",j);
        word(0);
        for (int b=0;b<2;b++) {
            for (int c=0;c<3;c++) {
                int bound=b?0:255;
                for (int i=0;i<nv;i++) {
                    int n=positions[j][i][c];
                    if (b ? n>bound : n<bound) bound=n;
                }
                byte(bound);
            }
            byte(0);
        }
        fwrite(name,1,16,out);
        fwrite(positions[j],4,nv,out);
    }
    if (ferror(out) || fclose(out)) return 1;
    printf("v_rail.mdl: %d vertices, %d triangles, %d frames\n",nv,nt,FRAMES);
    return 0;
}
