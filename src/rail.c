// Optional asset generator. From the project root:
// cc -std=c99 src/rail.c -lm -o /tmp/ig-rail && /tmp/ig-rail
// Quake MDL v6 and SPR v1. The finished assets are checked in.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *out;
static void begin(const char *path) {
    out = fopen(path, "wb");
    if (!out) { perror(path); exit(1); }
}
static void finish(void) {
    if (ferror(out) || fclose(out)) { perror("writing asset"); exit(1); }
}
static void byte(int v) { fputc(v & 255, out); }
static void word(uint32_t v) {
    for (int i = 0; i < 4; ++i) byte(v >> (8*i));
}
static void real(float f) {
    uint32_t bits;
    memcpy(&bits, &f, sizeof bits);
    word(bits);
}
static void vertex(int x, int y, int z) {
    byte(x); byte(y); byte(z); byte(5);
}
static void face(int a, int b, int c) {
    word(1); word(a); word(b); word(c);
}

// TE_BEAM repeats at 30 units with a fresh random roll. Use a circular
// profile, overlapping ends and a painted blue collar around a hot core.
static void beam(void) {
    enum { sides = 6, rings = 2, width = 64, height = 8 };
    const int x[rings] = {0, 248};
    const int radius[rings] = {40, 40};
    begin("progs/beam.mdl");
    fwrite("IDPO", 1, 4, out); word(6);
    real(0.125f); real(1.f/32); real(1.f/32);
    real(-0.5f); real(-4); real(-4);
    real(32); real(0); real(0); real(0);
    word(1); word(width); word(height);
    word(rings*sides); word((rings-1)*sides*2);
    word(1); word(0); word(0); real(4);
    word(0);
    for (int t = 0; t < height; ++t)
        for (int s = 0; s < width; ++s) {
            int d = abs(s-30);
            // Fullbright ice blue, cyan-white and a narrow white flash.
            int color = d < 2 ? 254 : d < 6 ? 244 : d < 10 ? 246 : 245;
            byte(t == 0 ? 0 : color);
        }
    for (int k = 0; k < rings; ++k)
        for (int i = 0; i < sides; ++i) {
            word(0); word(1 + x[k]/4); word(4);
        }
    for (int k = 0; k < rings-1; ++k)
        for (int i = 0; i < sides; ++i) {
            int a = k*sides+i, b = k*sides+(i+1)%sides;
            face(a, a+sides, b);
            face(b, a+sides, b+sides);
        }
    word(0); vertex(0,61,61); vertex(248,195,195);
    const char name[16] = "arc";
    fwrite(name,1,16,out);
    for (int k = 0; k < rings; ++k)
        for (int i = 0; i < sides; ++i) {
            double a = 6.283185307179586*i/sides;
            vertex(x[k],128+lround(radius[k]*cos(a)),128+lround(radius[k]*sin(a)));
        }
    finish();
}

// A star collapsing into a broken expanding ring. Palette 255 is clear.
static void impact(void) {
    begin("progs/igflash.spr");
    fwrite("IDSP",1,4,out); word(1); word(2);
    real(46); word(64); word(64); word(5); real(0); word(0);
    for (int f = 0; f < 5; ++f) {
        word(0); word(-32); word(32); word(64); word(64);
        for (int y = 0; y < 64; ++y)
            for (int x = 0; x < 64; ++x) {
                double u = x-31.5, v = y-31.5;
                double r = hypot(u,v), a = atan2(v,u);
                double ray = pow(fabs(cos(2*a + .32)),18);
                double star = (7 + 23*ray + 5*pow(fabs(cos(4*a+.64)),9)) * pow(.61,f);
                int c = 255;
                if (fabs(r-(6+5*f)) < 1.35-.19*f && sin(7*a+f)+cos(3*a) > f*.55-2)
                    c = f < 2 ? 245 : 244;
                if (r < star) c = r < star*.48 ? 254 : r < star*.76 ? 246 : 244;
                byte(c);
            }
    }
    finish();
}

// Oriented sprite for a static surface. Cool from white-blue to char.
static void mark(void) {
    begin("progs/igmark.spr");
    fwrite("IDSP",1,4,out); word(1); word(3);
    real(34); word(48); word(48); word(3); real(0); word(0);
    for (int f=0; f<3; ++f) {
        word(0); word(-24); word(24); word(48); word(48);
        for (int y=0; y<48; ++y)
            for (int x=0; x<48; ++x) {
                double u=x-23.5, v=y-23.5, a=atan2(v,u);
                double r=hypot(u,v)+.7*sin(7*a)+.55*cos(13*a);
                double cracks=pow(.5+.5*cos(9*a+1.6*sin(4*a)+.33*r),12);
                double edge=14+1.2*sin(11*a)+6*cracks;
                int c=255;
                if (r < edge) c=2;
                if (r < edge-2) c=0;
                // Electric rim, heat fractures and a white-hot centre.
                double rim=9.5-f*1.5;
                if (r < rim+2+4*cracks && r > rim-1.5+f*.45)
                    c=f==0 ? 245 : f==1 ? 244 : 210;
                if (fabs(r-rim)<1 && f<2) c=f ? 245 : 246;
                if (r < 5.5-1.5*f) c=f==0 ? 246 : f==1 ? 245 : 244;
                if (r < 3.5-2*f) c=254;
                byte(c);
            }
    }
    finish();
}

int main(void) { beam(); impact(); mark(); return 0; }
