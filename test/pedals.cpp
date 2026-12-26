#include "../src/dsp.h"
#include "../src/wavfile.h"
#include <chrono>
#include <cstdio>
#include <random>
using namespace ws; typedef std::vector<float> V;
static double db(const V&v,size_t a=4800){double e=0;for(size_t i=a;i<v.size();i++)e+=v[i]*v[i];return 10*log10(e/(v.size()-a)+1e-20);}
static double mag(const V&y,double f,size_t a=24000){double c=0,s=0;size_t n=y.size();for(size_t i=a;i<n;i++){double w=.5-.5*cos(2*kPi*(i-a)/(n-a));c+=y[i]*w*cos(2*kPi*f*i/48000);s+=y[i]*w*sin(2*kPi*f*i/48000);}return 20*log10(sqrt(c*c+s*s)/(n-a)*4+1e-9);}
struct T{std::atomic<float> p[PD_COUNT*PD_SLOTS];Board b;V tmp=V(64);T(){for(int i=0;i<PD_COUNT*PD_SLOTS;i++)p[i]=kPeds[i/PD_SLOTS].k[i%PD_SLOTS].def;}void only(int d){b.want=Board::pack({d,PD_ROW});b.setup(48000);p[d*PD_SLOTS]=1;}std::atomic<float>&k(int d,int s){return p[d*PD_SLOTS+s];}
 double load=0;V run(V x){auto t=std::chrono::steady_clock::now();for(size_t i=0;i+64<=x.size();i+=64){unsigned c=_mm_getcsr();_mm_setcsr(c|0x8040);b.run(&x[i],64,p,tmp.data());_mm_setcsr(c);}load=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count()/(x.size()/48000.)*100;return x;}};
int main(){V in;double sr;std::string e;readWav("test/guitar.wav",in,sr,e);printf("in %.1f dB\n",db(in));
 for(int d=0;d<PD_COUNT;d++){printf("%-10s",kPeds[d].id);int dk=d==PD_LONE||d==PD_VELCRO||d==PD_BANSHEE||d==PD_DOUBLE?1:0;for(float dr:dk?std::vector<float>{0,5,10}:std::vector<float>{-1}){auto t=std::make_unique<T>();t->only(d);if(dr>=0){t->k(d,1)=dr;if(d==PD_LONE)t->k(d,3)=5;}V y=t->run(in);printf("  %s%.0f: %+.1f dB load %.1f%%",dk?"drive ":"",dr,db(y)-db(in),t->load);}
  if(d==PD_DOUBLE)for(float dr:{0.f,5.f,10.f}){auto t=std::make_unique<T>();t->only(d);t->k(d,0)=0;t->k(d,6)=1;t->k(d,3)=dr;V y=t->run(in);printf("  B%.0f: %+.1f",dr,db(y)-db(in));}
  puts("");}
 V s(96000);for(size_t i=0;i<s.size();i++)s[i]=.15f*sin(2*kPi*220*i/48000)+.04f*sin(2*kPi*440*i/48000);
 {auto t=std::make_unique<T>();t->only(PD_BASEMENT);t->k(PD_BASEMENT,1)=0;V y=t->run(s);printf("octave down: 110Hz %.1f 220Hz %.1f\n",mag(y,110),mag(y,220));t->k(PD_BASEMENT,2)=0;t->k(PD_BASEMENT,3)=6;y=t->run(s);printf("two down: 55Hz %.1f 110Hz %.1f 220Hz %.1f\n",mag(y,55),mag(y,110),mag(y,220));}
 V p(96000);for(size_t i=0;i<p.size();i++)p[i]=.1f*sin(2*kPi*330*i/48000);{auto t=std::make_unique<T>();t->only(PD_BANSHEE);t->k(PD_BANSHEE,2)=10;V y=t->run(p);printf("octave up: 330Hz %.1f 660Hz %.1f\n",mag(y,330),mag(y,660));}
 {auto t=std::make_unique<T>();t->only(PD_LONE);t->k(PD_LONE,1)=0;auto g=[&](double f){V q(48000);for(size_t i=0;i<q.size();i++)q[i]=.0004f*sin(2*kPi*f*i/48000);return mag(t->run(q),f,12000)-20*log10(.0004);};printf("lone EQ: 100Hz %.1f 720Hz %.1f 1.2k %.1f 5k %.1f\n",g(100),g(720),g(1200),g(5000));}
 // the looper hears what you played before you stepped on it, then keeps going in silence
 for(int d:{PD_DAYDREAM,PD_NIGHTMARE})for(int lm=0;lm<3;lm++)for(int wm=-1;wm<3;wm++){auto t=std::make_unique<T>();t->only(d);t->k(d,0)=0;t->k(d,9)=lm;t->k(d,8)=std::max(0,wm);t->k(d,6)=10;V a(in.begin(),in.begin()+96000);t->run(a);t->k(d,7)=1;if(wm>=0)t->k(d,0)=1;V z=t->run(V(192000,0.f));V play=t->run(V(in.begin()+96000,in.begin()+240000));float pk=0;for(float q:play)pk=std::max(pk,std::fabs(q));printf("%s loop %d wet %2d: silence-in %.1f dB, playing %.1f dB pk %.2f load %.1f%%\n",kPeds[d].id,lm,wm,db(z),db(play),pk,t->load);}
 {auto t=std::make_unique<T>();t->only(PD_DAYDREAM);t->k(PD_DAYDREAM,6)=10;t->k(PD_DAYDREAM,0)=0;t->k(PD_DAYDREAM,3)=8;for(float sp:{9.9f,7.5f,6.f}){t->k(PD_DAYDREAM,7)=0;t->k(PD_DAYDREAM,4)=sp;t->run(V(48000,0.f));t->run(s);t->k(PD_DAYDREAM,7)=1;V y=t->run(V(96000,0.f));printf("tape speed %.1f: 110 %.0f 220 %.0f 440 %.0f\n",sp,mag(y,110),mag(y,220),mag(y,440));}
  t->k(PD_DAYDREAM,4)=7.5f;t->k(PD_DAYDREAM,7)=0;t->run(V(48000,0.f));t->run(s);t->k(PD_DAYDREAM,7)=1;t->run(V(9600,0.f));t->k(PD_DAYDREAM,5)=6;V y=t->run(V(96000,0.f));printf("clock to half drops an octave: 110 %.0f 220 %.0f\n",mag(y,110),mag(y,220));}
 // abuse: random knobs, modes, order
 std::mt19937 g(7);std::uniform_real_distribution<float>u(0,1);float worst=0;bool bad=false;{auto r=std::make_unique<Rig>();r->prepare(48000,64);V L(64),R(64),x(64);for(int k=0;k<60000;k++){if(k%40==0){int i=P_PEDS+(int)(u(g)*132)%132;r->p[i]=kParams[i].lo+u(g)*(kParams[i].hi-kParams[i].lo);if(kParams[i].hi<=2)r->p[i]=std::round(r->p[i]);}if(k%3000==0){std::vector<int>o={0,1,2,3,4,5,6,7,8,9,10,PD_ROW};std::shuffle(o.begin(),o.end(),g);r->board.want=Board::pack(o);}for(int i=0;i<64;i++)x[i]=in[(k*64+i)%in.size()]*(k%5000<200?20:1);r->process(x.data(),L.data(),R.data(),64);for(float q:L){if(!std::isfinite(q))bad=true;worst=std::max(worst,std::fabs(q));}}printf("abuse: peak %.2f nan %d board applied %d\n",worst,bad,r->board.live==r->board.want);}
}
