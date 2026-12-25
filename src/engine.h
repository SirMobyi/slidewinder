// Slidewinder audio engine: multisampled harmonica (CC0 recordings) plus breath, hands, mic, echo, room.
#pragma once
#include <math.h>
#include <string.h>
#include <stdint.h>
#include <atomic>
#include "params.h"
#include "zones.h"
extern "C" const int16_t slw_samples[];
static const float PI2=6.28318530718f;
static inline float clampf(float x,float a,float b){return x<a?a:x>b?b:x;}
struct Sinc{float t[257][16];Sinc(){for(int p=0;p<=256;p++){double s=0;for(int k=0;k<16;k++){double x=(k-7)-p/256.0,w=.5+.5*cos(M_PI*x/8.0);if(fabs(x)>=8)w=0;double v=(fabs(x)<1e-9?1:sin(M_PI*x*.96)/(M_PI*x*.96))*w;t[p][k]=(float)v;s+=v;}for(int k=0;k<16;k++)t[p][k]/=(float)s;}}};
static const Sinc SINC;
struct Voice{const Zone*z=nullptr;double pos=0,pos2=0;int key=-1;float note=0,vel=0,env=0,lp=0,lp2=0,scoop=0,age=0,gain=0,hp=0,nl=0;bool gate=false,held=false,fast=false;int stamp=0,out=0;};
struct Reverb{static const int NC=8,NA=4;float cb[2][NC][2200*3],ab[2][NA][700*3],cl[2][NC];int cn[2][NC],an[2][NA],ci[2][NC],ai[2][NA];
 void init(float sr){static const int c[8]={1116,1188,1277,1356,1422,1491,1557,1617},a[4]={556,441,341,225};memset(this,0,sizeof *this);float k=clampf(sr/44100.f,.2f,4.f);
  for(int s=0;s<2;s++){for(int i=0;i<NC;i++){int n=(int)((c[i]+s*23)*k);cn[s][i]=n<6600?n:6599;}for(int i=0;i<NA;i++){int n=(int)((a[i]+s*23)*k);an[s][i]=n<2100?n:2099;}}}
 inline float run(int s,float x){float o=0;for(int i=0;i<NC;i++){float*b=cb[s][i];int&p=ci[s][i];float y=b[p];cl[s][i]=y*.62f+cl[s][i]*.38f;b[p]=x+cl[s][i]*.8f;if(++p>=cn[s][i])p=0;o+=y;}
  for(int i=0;i<NA;i++){float*b=ab[s][i];int&p=ai[s][i];float y=b[p],v=o+y*.5f;b[p]=v;o=y-v*.5f;if(++p>=an[s][i])p=0;}return o*.03f;}};
struct SVF{float a=0,b=0;inline float lp(float x,float g,float k){float h=1/(1+g*(g+k)),v3=x-b,v1=h*(a+g*v3),v2=b+g*v1;a=2*v1-a;b=2*v2-b;return v2;}
 inline float bp(float x,float g,float k){float h=1/(1+g*(g+k)),v3=x-b,v1=h*(a+g*v3),v2=b+g*v1;a=2*v1-a;b=2*v2-b;return v1;}};
class Engine{
public:
 static const int NV=24,MAXPOLY=16;
 std::atomic<float> p[P_COUNT];std::atomic<uint8_t> lit[128];std::atomic<float> level{0};float tempo=120;
 Engine(){for(int i=0;i<P_COUNT;i++)p[i]=PI[i].def;for(auto&l:lit)l=0;setRate(44100);}
 void setRate(double r){sr=(float)r;rv.init(sr);reset();}
 void reset(){for(auto&v:V)v=Voice();memset(dl,0,sizeof dl);rv.init(sr);nheld=0;for(auto&l:lit)l=0;for(int i=0;i<P_COUNT;i++)s[i]=p[i];slideSm=s[P_SLIDE];lfo=0;lfoIn=0;di=0;for(auto&f:F)f=SVF();dT=.375f*sr;level=0;}
 // Keys 0 to 127 come from MIDI, 128 to 255 from the panel, so a click never cuts a sequenced note.
 int mapKey(int k){bool ui=k>=128;int n=k&127,mode=(int)(p[P_KEYS]*2+.5f),sa=(int)(p[P_SA]*11+.5f);unsigned m=SCALE[(int)(p[P_SCALE]*(NSCALE-1)+.5f)];if(!mode||m==0xFFF)return n;
  auto in=[&](int x){return (m>>(((x-sa)%12+12)%12))&1;};
  if(mode==2&&!ui){static const int8_t W[12]={0,0,1,1,2,3,3,4,4,5,5,6};int deg[12],c=0;for(int i=0;i<12;i++)if((m>>i)&1)deg[c++]=i;   // white keys walk up the raga, middle C is Sa
   int w=(n/12-5)*7+W[n%12],o=w>=0?w/c:-((-w+c-1)/c);n=60+(sa>6?sa-12:sa)+o*12+deg[w-o*c];while(n<36)n+=12;while(n>100)n-=12;return n;}
  for(int d=0;d<7;d++){if(in(n-d))return n-d;if(in(n+d))return n+d;}return n;}
 void noteOn(int k,float vel){if(k<0||k>255)return;if(vel<=0){noteOff(k);return;}
  bool leg=p[P_LEGATO]>.5f;bool prev=leg&&nheld>0;
  drop(k);if(nheld<256)held[nheld++]=k;hv[k]=vel;
  bool any=false;for(auto&v:V)any|=v.z&&v.gate;if(!any){lfo=0;lfoIn=0;}
  if(leg)for(auto&v:V)if(v.z&&(v.gate||v.held)){v.gate=v.held=false;v.fast=true;}
  for(auto&v:V)if(v.z&&v.key==k&&(v.gate||v.held)){v.gate=v.held=false;v.fast=true;}
  start(k,vel,prev);showLit();}
 void noteOff(int k){if(k<0||k>255)return;drop(k);bool ped=p[P_SUSTAIN]>.5f;
  for(auto&v:V)if(v.z&&v.key==k&&v.gate){if(ped)v.held=true;v.gate=false;
   if(p[P_LEGATO]>.5f&&nheld>0){v.fast=true;v.held=false;int b=held[nheld-1];start(b,hv[b],true);break;}}
  showLit();}
 void showLit(){uint8_t t[128]={0};for(auto&v:V)if(v.z&&(v.gate||v.held))t[v.out&127]=1;for(int i=0;i<128;i++)lit[i]=t[i];}
 void render(float*L,float*R,int n){while(n>0){int c=n<32?n:32;block(L,R,c);L+=c;R+=c;n-=c;}}
private:
 float sr=44100;Voice V[NV];float s[P_COUNT];int held[256],nheld=0,stamp=0;float hv[256];float lfo=0,lfoIn=0,slideSm=0;SVF F[14];Reverb rv;float dl[2][400000];int di=0;float dT=0;float el[2]={0,0};uint32_t rn=12345;float gHands=0,gAmp=1;
 void drop(int k){int j=0;for(int i=0;i<nheld;i++)if(held[i]!=k)held[j++]=held[i];nheld=j;}
 float rnd(){rn=rn*1664525u+1013904223u;return (int32_t)rn*4.6566e-10f;}
 void start(int key,float vel,bool legato){int k=mapKey(key);// past 16 sounding notes, fade the oldest one out instead of cutting it
  int act=0;Voice*old=nullptr;for(auto&v:V)if(v.z&&!v.fast){act++;if(!old||v.stamp<old->stamp)old=&v;}if(act>=MAXPOLY&&old){old->gate=old->held=false;old->fast=true;}
  Voice*b=&V[0];float bs=1e9f;for(auto&v:V){float q=!v.z?-1:(v.gate?1e6f+v.stamp:v.env*1000+v.stamp*1e-4f);if(q<bs){bs=q;b=&v;}}
  int harp=p[P_HARP]>.5f,lay=vel>.62f;const Zone*z=nullptr;float d=1e9f;for(int i=0;i<NZ;i++)if(ZONES[i].harp==harp&&ZONES[i].layer==lay){float e=fabsf(ZONES[i].root-k)+(ZONES[i].root<k-.5f?.1f:0);if(e<d){d=e;z=&ZONES[i];}}
  *b=Voice();b->z=z;b->key=key;b->out=k;b->note=(float)k+.03f*rnd();   // a few cents and tenths of a dB of variation, so repeats are not identical
  b->vel=vel;b->gate=true;b->stamp=++stamp;b->pos=legato?z->ls+(int)(fabsf(rnd())*.25f*(z->le-z->ls)):(int)(fabsf(rnd())*90);b->pos2=b->pos;b->fast=legato;b->scoop=legato?.12f*p[P_SCOOP]:(float)p[P_SCOOP];
  float hi=clampf((k-72)/28.f,0,1);b->gain=(.3f+.7f*powf(vel,1.4f))*(1-.42f*hi)*(1+.06f*rnd());}
 inline float rd(const Zone*z,double pos){int i=(int)pos;float f=(float)(pos-i)*256;int q=(int)f;f-=q;const float*a=SINC.t[q],*b=SINC.t[q+1];const int16_t*d=slw_samples+z->off;float o=0;int ll=z->le-z->ls;
  for(int k=0;k<16;k++){int j=i+k-7;if(j<0)continue;if(j>=z->le)j-=ll;o+=d[j]*(a[k]+(b[k]-a[k])*f);}return o*(1/32768.f);}
 float tn(float f){return tanf(3.14159265f*clampf(f,20,sr*.45f)/sr);}
 void block(float*L,float*R,int n){
  float dt=n/sr,sm=1-expf(-dt/.02f);for(int i=0;i<P_COUNT;i++){float t=p[i];s[i]+=(t-s[i])*(i==P_BEND?1-expf(-dt/.006f):sm);}
  slideSm+=(p[P_SLIDE]-slideSm)*(1-expf(-dt/.004f));
  bool ch=false;if(p[P_SUSTAIN]<.5f)for(auto&v:V)if(v.held){v.held=false;ch=true;}if(ch)showLit();
  float rate=3+5*s[P_RATE];lfo+=rate*dt;lfo-=floorf(lfo);lfoIn+=(1-lfoIn)*(1-expf(-dt/.22f));
  float w=.5f-.5f*cosf(PI2*lfo),dep=clampf(s[P_VIB]+s[P_MOD],0,1)*lfoIn;
  float bend=(s[P_BEND]-.5f)*4,pv=.16f*dep*sinf(PI2*lfo);
  float at=expf(-1/(sr*(.0015f+.35f*s[P_ATTACK]*s[P_ATTACK]))),rl=expf(-1/(sr*(.012f+.55f*s[P_RELEASE]*s[P_RELEASE]))),quick=expf(-1/(sr*.006f));
  float det=s[P_REEDS]>.002f?s[P_REEDS]:0,rs=44100.f/sr,br=s[P_BREATH]*s[P_BREATH]*.5f;
  float A[32]={0},B[32]={0};
  for(auto&v:V){if(!v.z)continue;v.age+=dt;v.scoop*=expf(-dt/.055f);
   float nt=v.note+slideSm+bend+pv-1.6f*v.scoop;double inc=rs*pow(2,(nt-v.z->root)/12.0),inc2=inc*pow(2,(5+17*det)/1200.0);
   float fc=1200+v.vel*v.vel*17000;float g=1-expf(-PI2*clampf(fc,20,sr*.45f)/sr),ng=1-expf(-PI2*5500/sr),nh=1-expf(-PI2*1400/sr);int ll=v.z->le-v.z->ls;
   bool on=v.gate||v.held;float tgt=on?1:0,co=on?(v.fast?quick:at):(v.fast?quick:rl);float chiff=1+5*expf(-v.age/.035f);float m1=det>0?.78f:.7071f;
   for(int i=0;i<n;i++){v.env=tgt+(v.env-tgt)*co;float x=rd(v.z,v.pos);v.pos+=inc;if(v.pos>=v.z->le)v.pos-=ll;v.lp+=g*(x-v.lp);
    float y=0;if(det>0){y=rd(v.z,v.pos2)*det;v.lp2+=g*(y-v.lp2);y=v.lp2;}v.pos2+=inc2;if(v.pos2>=v.z->le)v.pos2-=ll;
    v.nl+=ng*(rnd()-v.nl);v.hp+=nh*(v.nl-v.hp);float e=v.env*v.gain,nz=(v.nl-v.hp)*br*chiff*(.4f+fabsf(x)*3);
    float a=v.lp+nz;A[i]+=e*(a*m1+y*.35f);B[i]+=e*(a*m1*(1-.35f*det)+y*.8f);}
   if(!on&&v.env<1e-4f)v.z=nullptr;}
  // hands: closing darkens and focuses, the vibrato opens and closes them
  float cl=clampf(s[P_HANDS]*.85f+dep*.42f*w,0,.97f),am=1-.42f*dep*w,fc=700+12500*powf(1-cl,2.4f),g=tn(fc),k=1.35f-.75f*cl,bg=tn(1500-700*cl),bm=.9f*cl;
  float dr=s[P_MIC],pre=1+6*dr*dr,mk=1/(1+3.2f*dr),mg=tn(4500),mh=tn(180),mp=tn(1500);bool mic=dr>.003f;
  float tT=clampf(60/clampf(tempo,40,300)*.75f*sr,100,399000),ew=s[P_ECHO]*.75f,rm=s[P_ROOM]*1.1f,vol=s[P_VOLUME]<.002f?0:powf(10,(-40+48*s[P_VOLUME]*(2-s[P_VOLUME])-0)/20.f)*.6f;
  float eg=1-expf(-PI2*2600/sr),pk=0;
  for(int i=0;i<n;i++){float io[2]={A[i],B[i]};gAmp+=(am-gAmp)*.02f;
   for(int c=0;c<2;c++){float x=io[c]+1e-18f;SVF*f=F+c*7;x=f[0].lp(x,g,k)+f[1].bp(x,bg,.7f)*bm;x*=gAmp;
    if(mic){float y=x-f[2].lp(x,mh,1.4f);y=y+f[3].bp(y,mp,.9f)*.9f;y=y*pre*2.2f+.18f*dr;y=y/sqrtf(1+y*y)-.18f*dr;y=f[4].lp(y,mg,1.1f);y-=f[5].lp(y,mh*.5f,1.4f);x+=(y*mk*.5f*1.5f-x)*clampf(dr*5,0,1);}io[c]=x;}
   dT+=(tT-dT)*.0004f;float e[2];for(int c=0;c<2;c++){float r=di-dT;if(r<0)r+=400000;int j=(int)r;float q=r-j;e[c]=dl[c][j]*(1-q)+dl[c][j+1<400000?j+1:0]*q;el[c]+=eg*(e[c]-el[c]);}
   dl[0][di]=(io[0]+io[1])*.5f*(ew>.001f)+el[1]*.42f;dl[1][di]=el[0]*.8f;if(++di>=400000)di=0;
   float in=(io[0]+io[1])*.5f+(e[0]+e[1])*.25f*ew,wl=0,wr=0;wl=rv.run(0,in+1e-18f);wr=rv.run(1,in+1e-18f);
   float o[2]={io[0]+e[0]*ew+wl*rm,io[1]+e[1]*ew+wr*rm};for(int c=0;c<2;c++){float x=o[c]*vol,a=fabsf(x);if(a>.7f){a=.7f+.29f*tanhf((a-.7f)/.29f);x=x<0?-a:a;}o[c]=x;if(a>pk)pk=a;}L[i]=o[0];R[i]=o[1];}
  float lv=level;level=pk>lv?pk:lv*expf(-dt/.18f);}
};
