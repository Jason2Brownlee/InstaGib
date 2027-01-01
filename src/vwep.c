// InstaGib visible weapon. Builds the player model other people see, with
// the rail launcher in its hands. From the root of the checkout:
// cc -std=c99 src/vwep.c -lm -o /tmp/ig-vwep && /tmp/ig-vwep "/path/to/id1/pak0.pak"
// The finished NetQuake MDL is included so this isn't a build dependency.
//
// The idea is the one behind QuakeWorld VWep 1.3 (MDQNet, 1999), which
// FrikaC also built a FrikBot for. Each w_*.mdl is a complete player holding
// one gun, and setmodel() picks it. No client patch, no extra entity, and
// you never see your own copy. No VWep code or models are used here.
//
// The body and all 143 frames are id Software's player.mdl, read from your
// own pak0.pak. Its gun, axe and orange muzzle flash are removed. The rail
// launcher is new geometry that shares the skin of progs/v_rail.mdl.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Tiles in the v_rail.mdl atlas. See launcher.c.
enum { BLACK, STEEL, PLATE, COBALT, EDGE, VENT, STRIPE, RED,
       BLADE, COIL, ICE, WHITE, LENS, SOCKET, BADGE, HOT };
enum { MAXV=1024, MAXT=2048, MAXF=160, HEAD=84, GAP=2 };
typedef struct { double x,y,z; } Point;
typedef struct { int seam,s,t; } Coord;
typedef struct { int front,v[3]; } Triangle;
typedef struct { double r[3][3]; Point from,to; } Pose;
// Cross section of a part: centre line, half width, top and bottom.
typedef struct { double x,y,w,top,bottom; } Section;

// The 162 vertex normals built into every Quake engine, times 1000.
static const short normals[162][3] = {
    {-526,0,851}, {-443,239,864}, {-295,0,955}, {-309,500,809},
    {-162,263,951}, {0,0,1000}, {0,851,526}, {-148,717,682}, {148,717,682},
    {0,526,851}, {309,500,809}, {526,0,851}, {295,0,955}, {443,239,864},
    {162,263,951}, {-682,148,717}, {-809,309,500}, {-588,425,688},
    {-851,526,0}, {-864,443,239}, {-717,682,148}, {-688,588,425},
    {-500,809,309}, {-239,864,443}, {-425,688,588}, {-717,682,-148},
    {-500,809,-309}, {-526,851,0}, {0,851,-526}, {-239,864,-443},
    {0,955,-295}, {-263,951,-162}, {0,1000,0}, {0,955,295}, {-263,951,162},
    {239,864,443}, {263,951,162}, {500,809,309}, {239,864,-443},
    {263,951,-162}, {500,809,-309}, {851,526,0}, {717,682,148},
    {717,682,-148}, {526,851,0}, {425,688,588}, {864,443,239}, {688,588,425},
    {809,309,500}, {682,148,717}, {588,425,688}, {955,295,0}, {1000,0,0},
    {951,162,263}, {851,-526,0}, {955,-295,0}, {864,-443,239}, {951,-162,263},
    {809,-309,500}, {682,-148,717}, {851,0,526}, {864,443,-239},
    {809,309,-500}, {951,162,-263}, {526,0,-851}, {682,148,-717},
    {682,-148,-717}, {851,0,-526}, {809,-309,-500}, {864,-443,-239},
    {951,-162,-263}, {148,717,-682}, {309,500,-809}, {425,688,-588},
    {443,239,-864}, {588,425,-688}, {688,588,-425}, {-148,717,-682},
    {-309,500,-809}, {0,526,-851}, {-526,0,-851}, {-443,239,-864},
    {-295,0,-955}, {-162,263,-951}, {0,0,-1000}, {295,0,-955}, {162,263,-951},
    {-443,-239,-864}, {-309,-500,-809}, {-162,-263,-951}, {0,-851,-526},
    {-148,-717,-682}, {148,-717,-682}, {0,-526,-851}, {309,-500,-809},
    {443,-239,-864}, {162,-263,-951}, {239,-864,-443}, {500,-809,-309},
    {425,-688,-588}, {717,-682,-148}, {688,-588,-425}, {588,-425,-688},
    {0,-955,-295}, {0,-1000,0}, {263,-951,-162}, {0,-851,526}, {0,-955,295},
    {239,-864,443}, {263,-951,162}, {500,-809,309}, {717,-682,148},
    {526,-851,0}, {-239,-864,-443}, {-500,-809,-309}, {-263,-951,-162},
    {-851,-526,0}, {-717,-682,-148}, {-717,-682,148}, {-526,-851,0},
    {-500,-809,309}, {-239,-864,443}, {-263,-951,162}, {-864,-443,239},
    {-809,-309,500}, {-688,-588,425}, {-682,-148,717}, {-443,-239,864},
    {-588,-425,688}, {-309,-500,809}, {-148,-717,682}, {-425,-688,588},
    {-162,-263,951}, {443,-239,864}, {162,-263,951}, {309,-500,809},
    {148,-717,682}, {0,-526,851}, {425,-688,588}, {588,-425,688},
    {688,-588,425}, {-955,295,0}, {-951,162,263}, {-1000,0,0}, {-851,0,526},
    {-955,-295,0}, {-951,-162,263}, {-864,443,-239}, {-951,162,-263},
    {-809,309,-500}, {-864,-443,-239}, {-951,-162,-263}, {-809,-309,-500},
    {-682,148,-717}, {-682,-148,-717}, {-851,0,-526}, {-688,588,-425},
    {-588,425,-688}, {-425,688,-588}, {-425,-688,-588}, {-588,-425,-688},
    {-688,-588,-425},
};

static int nv,nt,frame,frames,width,height,wide,tall,base,charge,flare;
static Coord coords[MAXV];
static Triangle tris[MAXT];
static unsigned char positions[MAXF][MAXV][4];
static double scale[3],origin[3];
static Pose pose;
static FILE *out;

static void fail(const char *why) { fprintf(stderr,"vwep: %s\n",why); exit(1); }
static uint32_t word(const unsigned char *b) {
    return b[0] | b[1]<<8 | b[2]<<16 | (uint32_t)b[3]<<24;
}
static float real(const unsigned char *b) {
    uint32_t n=word(b); float f; memcpy(&f,&n,4); return f;
}
static unsigned char *load(const char *path,long *size) {
    FILE *f=fopen(path,"rb");
    if (!f) { perror(path); exit(1); }
    fseek(f,0,SEEK_END); *size=ftell(f); rewind(f);
    unsigned char *b=malloc(*size+1);
    if (!b || fread(b,1,*size,f)!=(size_t)*size) fail("read error");
    fclose(f);
    return b;
}

static Point place(Point p) {
    double a[3]={p.x-pose.from.x,p.y-pose.from.y,p.z-pose.from.z},q[3];
    for (int i=0;i<3;i++)
        q[i]=pose.r[i][0]*a[0]+pose.r[i][1]*a[1]+pose.r[i][2]*a[2];
    return (Point){q[0]+pose.to.x,q[1]+pose.to.y,q[2]+pose.to.z};
}
static int pack(double v,int axis) {
    long n=lround((v-origin[axis])/scale[axis]);
    return n<0 ? 0 : n>255 ? 255 : n;
}

// A quad with flat shading. Corners run rear left, front left, front
// right, rear right as seen from outside. "out" points away from the gun
// and fixes the winding, so a mirrored part needs no special case.
static void panel(Point a,Point b,Point c,Point d,Point o,int tile,int mirror) {
    Point p[4]={a,b,c,d};
    const int u[4]={2,2,29,29},v[4]={61,2,2,61};
    double e[3]={c.x-a.x,c.y-a.y,c.z-a.z},f[3]={d.x-b.x,d.y-b.y,d.z-b.z};
    double n[3]={e[1]*f[2]-e[2]*f[1],e[2]*f[0]-e[0]*f[2],e[0]*f[1]-e[1]*f[0]};
    int flip=n[0]*o.x+n[1]*o.y+n[2]*o.z > 0;
    if (nv+4>MAXV || nt+2>MAXT) fail("model is too big");
    double w[3],best=-2; int shade=0;
    for (int i=0;i<3;i++)
        w[i]=(pose.r[i][0]*n[0]+pose.r[i][1]*n[1]+pose.r[i][2]*n[2])*(flip?1:-1);
    for (int i=0;i<162;i++) {
        double dot=w[0]*normals[i][0]+w[1]*normals[i][1]+w[2]*normals[i][2];
        if (!i || dot>best) { best=dot; shade=i; }
    }
    for (int i=0;i<4;i++) {
        Point q=place(p[i]);
        unsigned char *k=positions[frame][nv+i];
        k[0]=pack(q.x,0); k[1]=pack(q.y,1); k[2]=pack(q.z,2); k[3]=shade;
        coords[nv+i]=(Coord){0,tile%8*32+(mirror?31-u[i]:u[i]),
                             base+tile/8*64+v[i]};
    }
    // Quake's front faces are clockwise.
    for (int i=0;i<2;i++) {
        int j=nv+1+i,k=nv+2+i;
        tris[nt++]=(Triangle){1,{nv,flip?k:j,flip?j:k}};
    }
    nv+=4;
}

// A closed eight-sided housing between two sections. The top bevel is
// "edge" wide and the bottom bevel matches it.
static void ring(Point *p,Section s,double bevel) {
    double l=s.y+s.w,r=s.y-s.w,b=bevel;
    p[0]=(Point){s.x,l,s.bottom+b}; p[1]=(Point){s.x,l,s.top-b};
    p[2]=(Point){s.x,l-b,s.top};    p[3]=(Point){s.x,r+b,s.top};
    p[4]=(Point){s.x,r,s.top-b};    p[5]=(Point){s.x,r,s.bottom+b};
    p[6]=(Point){s.x,r+b,s.bottom}; p[7]=(Point){s.x,l-b,s.bottom};
}
static void hull(Section a,Section b,double bevel,int top,int edge,int side,
                 int under,int back,int front) {
    static const Point o[8]={{0,1,0},{0,1,1},{0,0,1},{0,-1,1},
                             {0,-1,0},{0,-1,-1},{0,0,-1},{0,1,-1}};
    int tiles[8]={side,edge,top,edge,side,edge,under,edge};
    Point p[8],q[8];
    ring(p,a,bevel); ring(q,b,bevel);
    for (int i=0;i<8;i++)
        panel(p[i],q[i],q[(i+1)%8],p[(i+1)%8],o[i],tiles[i],i==4);
    if (back>=0) {
        panel(p[0],p[1],p[4],p[5],(Point){-1,0,0},back,0);
        panel(p[1],p[2],p[3],p[4],(Point){-1,0,0},back,0);
        panel(p[7],p[0],p[5],p[6],(Point){-1,0,0},back,0);
    }
    if (front>=0) {
        panel(q[0],q[1],q[4],q[5],(Point){1,0,0},front,0);
        panel(q[1],q[2],q[3],q[4],(Point){1,0,0},front,0);
        panel(q[7],q[0],q[5],q[6],(Point){1,0,0},front,0);
    }
}
static void lid(double x,double end,double y,double w,double z,int tile) {
    panel((Point){x,y+w,z},(Point){end,y+w,z},(Point){end,y-w,z},
          (Point){x,y-w,z},(Point){0,0,1},tile,0);
}
// A slanted grip that disappears into a hand.
static void grip(double x,double foot,double y,double w,double len,
                 double top,double bottom) {
    Point p[8];
    for (int i=0;i<8;i++) {
        double c=i&4 ? foot : x;
        p[i]=(Point){c+(i&1?len:0),y+(i&2?-w:w),i&4?bottom:top};
    }
    panel(p[4],p[0],p[1],p[5],(Point){0,1,0},BLACK,0);
    panel(p[6],p[2],p[3],p[7],(Point){0,-1,0},BLACK,0);
    panel(p[4],p[0],p[2],p[6],(Point){-1,0,0},STEEL,0);
    panel(p[5],p[1],p[3],p[7],(Point){1,0,0},STEEL,0);
    panel(p[4],p[5],p[7],p[6],(Point){0,0,-1},STEEL,0);
}

// The gun in world units, as held in frame rockatt1 with the barrel along
// +X. Proportions follow v_rail.mdl. Details are kept above half a unit,
// because Quake stores this model in steps of about a third of a unit.
static void gun(void) {
    const double y=-13.6;
    // Stock, receiver and belly.
    hull((Section){-9,y,1.2,13.4,10.2},(Section){-1,y,2.3,14,8.8},
         .6,COBALT,EDGE,PLATE,STEEL,VENT,-1);
    hull((Section){-1,y,3.1,13.4,7.6},(Section){17.5,y,2.6,12.8,7.9},
         .8,PLATE,STEEL,PLATE,STEEL,BLACK,BLACK);
    // Plasma chamber with three hoops.
    hull((Section){9,y,1.7,14.4,9},(Section){21,y,1.7,14.1,9},
         .7,COIL,ICE,COIL,COIL,-1,-1);
    for (int i=0;i<3;i++) {
        double x=10.6+3*i;
        hull((Section){x,y,2.2,14.95,8.6},(Section){x+1.1,y,2.2,14.95,8.6},
             .8,EDGE,STEEL,STEEL,STEEL,STEEL,STEEL);
    }
    // Muzzle block with its bright collar and a glowing bore.
    hull((Section){18.6,y,2.7,14.6,7.3},(Section){23,y,2.9,14.8,7.1},
         .9,VENT,COBALT,PLATE,VENT,BLACK,-1);
    hull((Section){23,y,2.75,14.6,7.3},(Section){24,y,2.75,14.6,7.3},
         .9,ICE,ICE,ICE,ICE,-1,-1);
    hull((Section){24,y,3.1,15.1,6.9},(Section){26.2,y,2.9,14.8,7.1},
         1,PLATE,STEEL,PLATE,STEEL,STEEL,STEEL);
    panel((Point){26.7,y+1.5,9.4},(Point){26.7,y+1.5,12.5},
          (Point){26.7,y-1.5,12.5},(Point){26.7,y-1.5,9.4},
          (Point){1,0,0},LENS,0);
    for (int s=-1;s<=1;s+=2) {
        // Twin rails running forward from the lightning housings.
        hull((Section){-.4,y+s*2.9,1.05,14.3,9.6},(Section){9,y+s*2.9,1,14.2,9.9},
             .4,BADGE,COBALT,BADGE,BLACK,BLACK,BLACK);
        hull((Section){9,y+s*2.6,.8,13.7,10.4},(Section){20,y+s*2.3,.6,13.2,10.9},
             .3,STRIPE,COBALT,STRIPE,STEEL,-1,-1);
        // Red radiator fins, swept up and out.
        Point a={5,y+s*3.5,11.6},b={9,y+s*6.3,15.6},c={11.6,y+s*6.1,15.2};
        Point d={15,y+s*2.9,11.4},e={5,y+s*2.7,11.6},f={9,y+s*5.6,15.9};
        Point g={11.6,y+s*5.4,15.5},h={15,y+s*2.1,11.4};
        panel(a,b,c,d,(Point){0,s,-.6},RED,0);
        panel(e,f,g,h,(Point){0,-s,.6},RED,0);
        panel(a,b,f,e,(Point){-1,0,.8},BLADE,0);
        panel(b,c,g,f,(Point){0,0,1},HOT,0);
        panel(c,d,h,g,(Point){1,0,.6},HOT,0);
    }
    // Charge display. Empty bars sink into the housing, as on v_rail.mdl.
    hull((Section){-.8,y,1.75,15.1,12},(Section){8.6,y,1.6,15.1,12},
         .5,PLATE,EDGE,BLACK,BLACK,COBALT,STEEL);
    for (int i=0;i<5;i++)
        lid(.2+1.6*i,1.3+1.6*i,y,1.05,i<charge?15.55:14,WHITE);
    grip(-1.2,-2.4,y-.2,.9,2.6,8.4,4.6);
    grip(10.6,10.2,y-.4,.9,2.8,8.2,5.4);
    // A hard blue-white flare, folded away inside the bore until it fires.
    double r=flare?2.6:0,q=flare?1.1:0,tip=flare?37.5:25,mid=flare?28.6:25,
           z=10.95,root=flare?26.4:25;
    for (int i=0;i<4;i++) {
        double c=cos(i*acos(-1)/2+.4),s=sin(i*acos(-1)/2+.4);
        double C=cos((i+1)*acos(-1)/2+.4),S=sin((i+1)*acos(-1)/2+.4);
        Point m={mid,y+r*c,z+r*s},n={mid,y+r*C,z+r*S},t={tip,y,z};
        panel(m,t,t,n,(Point){.2,c+C,s+S},i&1?WHITE:ICE,0);
        panel((Point){root,y+q*c,z+q*s},m,n,(Point){root,y+q*C,z+q*S},
              (Point){-.2,c+C,s+S},WHITE,0);
    }
}

// Rotation that best carries the old gun from its rockatt1 position to
// another frame. Horn's quaternion method by power iteration.
static Pose fit(const unsigned char *a,const unsigned char *b,
                const unsigned char *in,int count) {
    Pose p={{{0}},{0,0,0},{0,0,0}};
    double ca[3]={0},cb[3]={0},s[3][3]={{0}},n[4][4],q[4]={1,.1,.1,.1};
    int k=0;
    for (int i=0;i<count;i++) if (in[i]==1) {
        for (int j=0;j<3;j++) {
            ca[j]+=a[i*4+j]*scale[j]+origin[j];
            cb[j]+=b[i*4+j]*scale[j]+origin[j];
        }
        k++;
    }
    for (int j=0;j<3;j++) { ca[j]/=k; cb[j]/=k; }
    for (int i=0;i<count;i++) if (in[i]==1)
        for (int j=0;j<3;j++) for (int l=0;l<3;l++)
            s[j][l]+=(a[i*4+j]*scale[j]+origin[j]-ca[j])
                    *(b[i*4+l]*scale[l]+origin[l]-cb[l]);
    double t[4][4]={
        {s[0][0]+s[1][1]+s[2][2],s[1][2]-s[2][1],s[2][0]-s[0][2],s[0][1]-s[1][0]},
        {0,s[0][0]-s[1][1]-s[2][2],s[0][1]+s[1][0],s[2][0]+s[0][2]},
        {0,0,-s[0][0]+s[1][1]-s[2][2],s[1][2]+s[2][1]},
        {0,0,0,-s[0][0]-s[1][1]+s[2][2]}};
    double shift=0;
    for (int i=0;i<4;i++) for (int j=0;j<4;j++) {
        n[i][j]=t[i<j?i:j][i<j?j:i];
        shift+=fabs(n[i][j]);
    }
    for (int pass=0;pass<20000;pass++) {
        double m[4],len=0;
        for (int i=0;i<4;i++) {
            m[i]=shift*q[i];
            for (int j=0;j<4;j++) m[i]+=n[i][j]*q[j];
            len+=m[i]*m[i];
        }
        len=sqrt(len);
        for (int i=0;i<4;i++) q[i]=m[i]/len;
    }
    double w=q[0],x=q[1],y=q[2],z=q[3];
    double r[3][3]={{1-2*(y*y+z*z),2*(x*y-w*z),2*(x*z+w*y)},
                    {2*(x*y+w*z),1-2*(x*x+z*z),2*(y*z-w*x)},
                    {2*(x*z-w*y),2*(y*z+w*x),1-2*(x*x+y*y)}};
    memcpy(p.r,r,sizeof r);
    p.from=(Point){ca[0],ca[1],ca[2]};
    p.to=(Point){cb[0],cb[1],cb[2]};
    return p;
}

static void put(uint32_t n) { for (int i=0;i<4;i++) fputc(n>>(8*i)&255,out); }

int main(int argc,char **argv) {
    long size,gsize;
    if (argc!=2) fail("usage: ig-vwep /path/to/id1/pak0.pak (or player.mdl)");
    unsigned char *file=load(argv[1],&size),*mdl=file;
    if (size>12 && !memcmp(file,"PACK",4)) {
        uint32_t at=word(file+4),n=word(file+8)/64;
        mdl=NULL;
        for (uint32_t i=0;i<n && at+64*(i+1)<=(uint32_t)size;i++)
            if (!strcmp((char*)file+at+64*i,"progs/player.mdl"))
                mdl=file+word(file+at+64*i+56);
        if (!mdl) fail("no progs/player.mdl in that pak");
    }
    if (memcmp(mdl,"IDPO",4) || word(mdl+4)!=6) fail("not a Quake MDL");
    width=word(mdl+52); height=word(mdl+56);
    int verts=word(mdl+60),faces=word(mdl+64);
    frames=word(mdl+68);
    if (word(mdl+48)!=1 || width!=296 || height!=194 || verts!=212
        || faces!=408 || frames!=143)
        fail("this is not id Software's original player.mdl");
    for (int i=0;i<3;i++) { scale[i]=real(mdl+8+4*i); origin[i]=real(mdl+20+4*i); }
    unsigned char *gunmdl=load("progs/v_rail.mdl",&gsize);
    wide=word(gunmdl+52); tall=word(gunmdl+56);
    if (wide!=256 || tall!=128) fail("unexpected v_rail.mdl skin");
    base=height+GAP;

    unsigned char *skin=mdl+HEAD+4,*st=skin+width*height,*tri=st+12*verts;
    unsigned char *poses=tri+16*faces;
    int stride=4+24+4*verts;
    // Parts of the mesh that don't touch: 1 gun, 2 axe, 3 muzzle flash.
    unsigned char part[MAXV]={0};
    part[40]=1; part[9]=2; part[0]=3;
    for (int again=1;again;) {
        again=0;
        for (int i=0;i<faces;i++) {
            int top=0;
            for (int j=0;j<3;j++) {
                int p=part[word(tri+16*i+4+4*j)];
                if (p>top) top=p;
            }
            for (int j=0;j<3;j++) {
                unsigned char *p=&part[word(tri+16*i+4+4*j)];
                if (top && *p!=top) { *p=top; again=1; }
            }
        }
    }
    int remap[MAXV],body=0,attack=-1;
    for (int i=0;i<verts;i++) {
        remap[i]=part[i]?-1:body;
        if (!part[i]) {
            coords[body++]=(Coord){word(st+12*i),word(st+12*i+4),word(st+12*i+8)};
        }
    }
    int keep=0;
    for (int i=0;i<faces;i++)
        if (!part[word(tri+16*i+4)]) {
            tris[keep].front=word(tri+16*i);
            for (int j=0;j<3;j++) tris[keep].v[j]=remap[word(tri+16*i+4+4*j)];
            keep++;
        }
    for (int i=0;i<frames;i++)
        if (!strcmp((char*)poses+stride*i+12,"rockatt1")) attack=i;
    if (body!=149 || keep!=294 || attack<0) fail("unexpected player mesh");

    for (frame=0;frame<frames;frame++) {
        unsigned char *b=poses+stride*frame+28;
        for (int i=0;i<verts;i++)
            if (!part[i]) memcpy(positions[frame][remap[i]],b+4*i,4);
        // Six attack frames mirror the recharge. Every other pose is ready.
        int shot=frame-attack;
        flare=shot==0;
        charge=shot>=0 && shot<6 ? shot : 5;
        pose=fit(poses+stride*attack+28,b,part,verts);
        nv=body; nt=keep;
        gun();
    }

    out=fopen("progs/w_rail.mdl","wb");
    if (!out) { perror("w_rail.mdl"); return 1; }
    fwrite(mdl,1,52,out);               // id, version, scale, bounds, eye, skins
    put(width); put(base+tall); put(nv); put(nt); put(frames);
    fwrite(mdl+72,1,12,out);            // sync, flags, average size
    put(0);
    fwrite(skin,1,width*height,out);
    for (int t=-GAP;t<tall;t++)
        for (int s=0;s<width;s++)
            fputc(t>=0 && s<wide ? (t+s?gunmdl[HEAD+4+t*wide+s]:2) : 2,out);
    for (int i=0;i<nv;i++) { put(coords[i].seam); put(coords[i].s); put(coords[i].t); }
    for (int i=0;i<nt;i++) {
        put(tris[i].front);
        for (int j=0;j<3;j++) put(tris[i].v[j]);
    }
    for (int f=0;f<frames;f++) {
        put(0);
        for (int b=0;b<2;b++) {
            for (int c=0;c<3;c++) {
                int bound=b?0:255;
                for (int i=0;i<nv;i++) {
                    int n=positions[f][i][c];
                    if (b ? n>bound : n<bound) bound=n;
                }
                fputc(bound,out);
            }
            fputc(0,out);
        }
        fwrite(poses+stride*f+12,1,16,out);
        fwrite(positions[f],4,nv,out);
    }
    if (ferror(out) || fclose(out)) return 1;
    printf("w_rail.mdl: %d vertices, %d triangles, %d frames\n",nv,nt,frames);
    return 0;
}
