// InstaGib rail sounds. From the root of the checkout:
// cc -std=c99 src/sound.c -lm -o /tmp/ig-sound && /tmp/ig-sound
// The finished WAVs are included so this isn't a build dependency.
//
// assets/audio holds the blasts from 0.1.5. Each is slowed down to drop its
// pitch, then backed by a falling sub-bass thump. rail1-3 (people) carry on
// into the recharge. blast1-3 (bots) stop at the tail of the shot.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846
// Turn these to taste.
static const double DEPTH = .68;    // playback speed of the blast: lower is deeper
static const double THUMP = .50;    // level of the sub-bass drop
static const double CHARGE = .36;   // level of the recharge
static const double LOW = 46;       // recharge starts at this pitch, in Hz
static const double NORMAL = 220;   // and climbs back to this one
static const double START = .22;    // when the recharge fades in
static const double READY = .75;   //  must match IG_CYCLE in instagib.qc

enum { RATE=44100, MAXN=RATE*2, BLAST=RATE*52/100, RAIL=RATE*81/100 };

static uint32_t seed;
static double noise(void) {
    seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
    return seed/2147483648.-1;
}
static double ease(double x) {
    x = x<0 ? 0 : x>1 ? 1 : x;
    return x*x*(3-2*x);
}
static uint32_t get(const unsigned char *b,int n) {
    uint32_t v=0;
    while (n--) v=v<<8|b[n];
    return v;
}
static int load(const char *path,double *x) {
    static unsigned char b[MAXN*2+4096];
    FILE *f=fopen(path,"rb");
    if (!f) { perror(path); exit(1); }
    size_t size=fread(b,1,sizeof b,f),at=12;
    fclose(f);
    while (at+8<=size && memcmp(b+at,"data",4)) at+=8+(get(b+at+4,4)+1)/2*2;
    if (at+8>size) { fprintf(stderr,"%s: no audio data\n",path); exit(1); }
    int n=get(b+at+4,4)/2;
    if (n>MAXN || at+8+n*2>size) { fprintf(stderr,"%s: bad length\n",path); exit(1); }
    for (int i=0;i<n;i++) x[i]=(int16_t)get(b+at+8+2*i,2)/32768.;
    return n;
}
static void put(FILE *f,uint32_t v,int n) { while (n--) { fputc(v&255,f); v>>=8; } }
static void save(const char *path,const double *x,int n) {
    FILE *f=fopen(path,"wb");
    if (!f) { perror(path); exit(1); }
    fputs("RIFF",f); put(f,36+2*n,4); fputs("WAVEfmt ",f); put(f,16,4);
    put(f,1,2); put(f,1,2);             // PCM, mono
    put(f,RATE,4); put(f,RATE*2,4); put(f,2,2); put(f,16,2);
    fputs("data",f); put(f,2*n,4);
    for (int i=0;i<n;i++) put(f,(int)lround(x[i]*32767),2);
    if (ferror(f) || fclose(f)) { perror(path); exit(1); }
}

// A two-pole state variable filter. Returns the low pass, band in *band.
typedef struct { double low,band; } Filter;
static double filter(Filter *s,double in,double hz,double q,double *band) {
    double g=tan(PI*hz/RATE),k=1/q,a=1/(1+g*(g+k));
    double v=in-s->low,b=a*(s->band+g*v),l=s->low+g*b;
    s->band=2*b-s->band; s->low=2*l-s->low;
    if (band) *band=b*k;
    return l;
}

static void blast(const double *src,int count,double *out) {
    double phase=0,peak=0;
    Filter warm={0,0};
    for (int i=0;i<BLAST;i++) {
        double t=(double)i/RATE,p=i*DEPTH,x=0;
        int k=p;
        if (k+1<count) x=src[k]+(src[k+1]-src[k])*(p-k);
        // Warm the body, then keep a sliver of the original attack.
        x=.65*x+.7*filter(&warm,x,900,.7,NULL);
        if (i<count) x+=.3*src[i]*exp(-t/.018);
        // A drop from 105 to 36 Hz is the punch. Saturation adds overtones
        // so it still reads as deep on laptop speakers.
        phase+=2*PI*(36+69*exp(-t/.075))/RATE;
        x+=THUMP*tanh(2.2*sin(phase))*ease(t/.004)*exp(-t/.17);
        x=tanh(1.35*x)*(1-ease((t-.2)/.27));
        out[i]=x;
        if (fabs(x)>peak) peak=fabs(x);
    }
    for (int i=0;i<BLAST;i++) out[i]*=.95/peak;
}

// "Shhhheerup". A hiss of venting plasma, then a rough electric buzz that
// climbs from a growl to its normal hum and locks as the gun comes ready.
static void recharge(double *out,int take) {
    double a=0,b=0,flutter=0;
    Filter tone={0,0},tone2={0,0},hiss={0,0};
    double pitch=1+.025*(take-2);
    for (int i=(int)(START*RATE);i<RAIL;i++) {
        double t=(double)i/RATE,u=(t-START)/(READY-START),v=u>1?1:u;
        double hz=LOW*pow(NORMAL/LOW,pow(v,1.15))*pitch;
        double saw=0;
        a+=hz/RATE; b+=hz*1.011/RATE;
        for (int h=1;h*hz<5200 && h<90;h++)
            saw+=(sin(2*PI*h*a)+.7*sin(2*PI*h*b))/h;
        double cut=260*pow(3000/260.,pow(v,1.1));
        saw=filter(&tone,saw*.5,cut,3.2,NULL);
        saw=filter(&tone2,saw,cut*1.7,.8,NULL);
        flutter+=2*PI*(24+34*v)/RATE;
        saw*=1-.38*(1-.6*v)*(.5+.5*sin(flutter));
        double air;
        filter(&hiss,noise(),700*pow(4.2,v),1.1,&air);
        air*=3.2*ease(u/.25)*(1-.85*ease((u-.35)/.55));
        double level=(.35+.65*ease(u/.85))*ease(u/.16);
        level*=1-ease((t-READY)/.055);     // the lock
        out[i]+=CHARGE*level*(tanh(1.5*saw)+air);
    }
}

int main(void) {
    static double src[MAXN],out[MAXN];
    for (int take=1;take<=3;take++) {
        char path[64];
        snprintf(path,sizeof path,"assets/audio/blast%d.wav",take);
        int n=load(path,src);
        memset(out,0,sizeof out);
        blast(src,n,out);
        snprintf(path,sizeof path,"sound/instagib/blast%d.wav",take);
        save(path,out,BLAST);
        seed=0x1a57u*take;
        recharge(out,take);
        for (int i=0;i<RAIL;i++) if (fabs(out[i])>.97) out[i]=out[i]>0?.97:-.97;
        snprintf(path,sizeof path,"sound/instagib/rail%d.wav",take);
        save(path,out,RAIL);
    }
    return 0;
}
