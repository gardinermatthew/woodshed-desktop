#include "../src/dsp.h"
#include "../src/wavfile.h"
#include <chrono>
#include <cstdio>
using namespace ws; typedef std::vector<float> V; static const char*N[9]={"spring bright","spring smooth","spring deep","plate bright","plate warm","plate dark","room","small hall","large hall"};
static double rms(const V&v,size_t a,size_t b){double e=0;for(size_t i=a;i<b;i++)e+=v[i]*v[i];return 10*log10(e/(b-a)+1e-20);}
static V run(Lantern&l,V x,const float*v,double*load=nullptr){auto t=std::chrono::steady_clock::now();for(size_t i=0;i+64<=x.size();i+=64){unsigned c=_mm_getcsr();_mm_setcsr(c|0x8040);l.process(&x[i],64,v);_mm_setcsr(c);}if(load)*load=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count()/(x.size()/48000.)*100;return x;}
static double t60(const V&y,int from){V e(y.size()+1,0);double s=0;std::vector<double>c(y.size());for(int i=(int)y.size()-1;i>=0;i--){s+=y[i]*y[i];c[i]=s;}double r=c[from];int a=-1,b=-1;for(size_t i=from;i<c.size();i++){double d=10*log10(c[i]/r+1e-20);if(a<0&&d<-5)a=i;if(b<0&&d<-35){b=i;break;}}return b<0?-1:(b-a)/48000.*2;}
static V filt(V x,double f,bool hp){Biquad a,b;if(hp){a.hp(f,.7,48000);b.hp(f,.7,48000);}else{a.lp(f,.7,48000);b.lp(f,.7,48000);}for(auto&q:x)q=b.run(a.run(q));return x;}
int main(){V in;double sr;std::string e;readWav("test/guitar.wav",in,sr,e);auto l=std::make_unique<Lantern>();
 for(int k=0;k<9;k++){float v[12]={1,5,0,10,5,5,2,(float)(k/3),(float)(k%3)};double load;l->setup(48000);V y=run(*l,in,v,&load);printf("%-14s wet vs dry %+5.1f dB load %.1f%%  t60:",N[k],rms(y,4800,y.size())-rms(in,4800,in.size()),load);float pk=0;for(float q:y)pk=std::max(pk,std::fabs(q));
  for(float d:{0.f,5.f,10.f}){v[1]=d;l->setup(48000);V i(48000*24,0.f);run(*l,V(4800,0.f),v);i[0]=.5f;V o=run(*l,i,v);printf(" %.2f",t60(o,200));}v[1]=5;double r[4];int c=0;for(int kn:{4,5})for(float q:{0.f,10.f}){v[4]=v[5]=5;v[kn]=q;l->setup(48000);run(*l,V(4800,0.f),v);V i(48000*16,0.f);i[0]=.5f;V o=run(*l,i,v);V f=filt(o,kn==4?200:4000,kn==5);r[c++]=k>=6?t60(f,300):rms(f,0,96000);}printf("  bass %.1f>%.1f treble %.1f>%.1f %s pk %.2f\n",r[0],r[1],r[2],r[3],k>=6?"s":"dB",pk);}
 {float v[12]={1,5,10,10,5,5,0,1,1};l->setup(48000);run(*l,V(4800,0.f),v);V i(48000,0.f);i[0]=1;V o=run(*l,i,v);int f=0;while(f<48000&&std::fabs(o[f])<1e-4)f++;printf("predelay at 10: first sound %.0f ms\n",f/48.);}
 {float v[12]={1,10,0,10,10,10,10,2,2};l->setup(48000);V x;for(int r=0;r<8;r++)x.insert(x.end(),in.begin(),in.end());V y=run(*l,x,v);printf("longest hall, everything up, 64 s of playing: end level %+.1f dB\n",rms(y,y.size()-48000*8,y.size())-rms(in,0,in.size()));}
 {float v[12]={1,5,0,10,5,5,2,0,0};l->setup(48000);double worst=0;V tone(48000);for(int i=0;i<48000;i++)tone[i]=.1f*sin(2*kPi*110*i/48000);run(*l,tone,v);float last=0;for(int k=0;k<18;k++){v[7]=k/3%3;v[8]=k%3;V y=run(*l,V(tone.begin(),tone.begin()+9600),v);for(size_t i=1;i<y.size();i++)worst=std::max(worst,(double)std::fabs(y[i]-y[i-1]));last=y.back();}printf("largest step while switching types: %.4f\n",worst);(void)last;}
}
