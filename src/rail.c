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
// profile and overlapping ends. Two outer shells are wound inside out, so
// only their far walls are drawn. They sit behind the white-hot core and
// read as a blue glow from every angle. Width matches the launcher's bore.
static void beam(void) {
    enum { sides = 8, shells = 3, width = 64, height = 8 };
    const int x[2] = {0, 248};
    const int radius[shells] = {42, 70, 96};    // 1.3, 2.2 and 3 units
    const int color[shells] = {254, 245, 244};
    begin("progs/beam.mdl");
    fwrite("IDPO", 1, 4, out); word(6);
    real(0.125f); real(1.f/32); real(1.f/32);
    real(-0.5f); real(-4); real(-4);
    real(32); real(0); real(0); real(0);
    word(1); word(width); word(height);
    word(shells*2*sides); word(shells*sides*2);
    word(1); word(0); word(0); real(4);
    word(0);
    // One fullbright band of the skin for each shell.
    for (int t = 0; t < height; ++t)
        for (int s = 0; s < width; ++s)
            byte(s+t ? color[s*shells/width] : 0);
    for (int n = 0; n < shells; ++n)
        for (int i = 0; i < 2*sides; ++i) {
            word(0); word(10 + n*21); word(4);
        }
    for (int n = 0; n < shells; ++n)
        for (int i = 0; i < sides; ++i) {
            int a = n*2*sides+i, b = n*2*sides+(i+1)%sides;
            if (n) { face(b, a+sides, a); face(b+sides, a+sides, b); }
            else   { face(a, a+sides, b); face(b, a+sides, b+sides); }
        }
    word(0); vertex(0,32,32); vertex(248,224,224);
    const char name[16] = "arc";
    fwrite(name,1,16,out);
    for (int n = 0; n < shells; ++n)
        for (int k = 0; k < 2; ++k)
            for (int i = 0; i < sides; ++i) {
                double a = 6.283185307179586*i/sides;
                vertex(x[k],128+lround(radius[n]*cos(a)),128+lround(radius[n]*sin(a)));
            }
    finish();
}

// Static impact sprites. Palette index 255 is transparent.
static void impact(void) {
    begin("progs/igflash.spr");
    fwrite("IDSP",1,4,out); word(1); word(2);
    real(46); word(64); word(64); word(1); real(0); word(0);
    word(0); word(-32); word(32); word(64); word(64);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x) {
            double u = x-31.5, v = y-31.5;
            double r = hypot(u,v), a = atan2(v,u);
            double ray = pow(fabs(cos(2*a + .32)),18);
            double star = 7 + 23*ray + 5*pow(fabs(cos(4*a+.64)),9);
            int c = fabs(r-6) < 1.35 ? 245 : 255;
            if (r < star) c = r < star*.48 ? 254 : r < star*.76 ? 246 : 244;
            byte(c);
        }
    finish();
}

static void mark(void) {
    begin("progs/igmark.spr");
    fwrite("IDSP",1,4,out); word(1); word(3);
    real(34); word(48); word(48); word(1); real(0); word(0);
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
            if (r < 11.5+4*cracks && r > 8) c=245;
            if (fabs(r-9.5)<1 || r < 5.5) c=246;
            if (r < 3.5) c=254;
            byte(c);
        }
    finish();
}

int main(void) { beam(); impact(); mark(); return 0; }
