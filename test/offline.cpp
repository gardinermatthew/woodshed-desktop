#include "../src/dsp.h"
#include "../src/wavfile.h"
#include "NAM/get_dsp.h"
#include <chrono>
#include <cstdio>
using namespace ws;
static double rms(const std::vector<float>&v,size_t a){double e=0;for(size_t i=a;i<v.size();i++)e+=v[i]*v[i];return 10*log10(e/(v.size()-a)+1e-20);}
int main(int c,char**v){ std::vector<float> in; double sr; std::string e; if(!readWav(v[1],in,sr,e)){puts(e.c_str());return 1;} printf("in sr %.0f n %zu rms %.1f\n",sr,in.size(),rms(in,0));
 auto go=[&](const char*name,std::unique_ptr<Amp>a,float drive,int cabi,int B,const char*save=nullptr){ Rig r; r.prepare(48000,B); a->tmp.resize(B); r.amp.offer(std::move(a)); r.amp.force(); auto cb=std::make_unique<Cab>(); cb->setup(builtinCab(cabi,48000)); r.cab.offer(std::move(cb)); r.cab.force(); r.p[P_DRIVE]=drive;
  std::vector<float> L(in.size()),R(in.size()); double worst=0,tot=0; int nb=0; for(size_t i=0;i+B<=in.size();i+=B){auto t=std::chrono::steady_clock::now(); r.process(&in[i],&L[i],&R[i],B); double u=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t).count(); worst=std::max(worst,u);tot+=u;nb++;}
  float pk=0;for(float x:L)pk=std::max(pk,std::fabs(x)); double per=B/48000.0*1e6; printf("%-26s drive %4.1f B%4d  rms %6.1f pk %.2f  load avg %4.1f%% worst %5.1f%%\n",name,drive,B,rms(L,4800),pk,tot/nb/per*100,worst/per*100); if(save){WavWriter w;w.open(save,1,48000);w.write(L.data(),L.size());w.close();} };
 const char*N[]={"clean","crunch","lead"}; for(int V=0;V<3;V++)for(float d:{0.f,2.5f,5.f,7.5f,10.f}){auto a=std::make_unique<Amp>();a->head.setup(V,48000);go(N[V],std::move(a),d,V,64);}
 nam::activations::Activation::enable_fast_tanh();
 for(int i=2;i<c;i++)for(int B:{32,64,128}){auto a=std::make_unique<Amp>();a->model=nam::get_dsp(std::filesystem::path(v[i]));a->model->Reset(48000,B);a->norm=a->model->HasLoudness()?db2lin(-22-a->model->GetLoudness()):1;go(strrchr(v[i],'/')+1,std::move(a),5,2,B);}
 // aliasing: 5 kHz tone into lead; look for energy that isn't a harmonic
 {BuiltinAmp h;h.setup(V_LEAD,48000);int n=48000;std::vector<float>x(n),y(n);for(int i=0;i<n;i++)x[i]=.2f*sinf(2*kPi*4990*i/48000);h.process(x.data(),y.data(),n,6);auto mag=[&](double f){double a=0,b=0;for(int i=4800;i<n;i++){double w=.5-.5*cos(2*kPi*(i-4800)/(n-4800));a+=y[i]*w*cos(2*kPi*f*i/48000);b+=y[i]*w*sin(2*kPi*f*i/48000);}return 20*log10(sqrt(a*a+b*b)+1e-9);};double f0=mag(4990);double worst=-200;for(int k=5;k<40;k++){double f=fmod(4990.0*k,48000);if(f>24000)f=48000-f;if(f<12000)worst=std::max(worst,mag(f)-f0);}printf("lead alias vs fundamental: %.1f dB\n",worst);}
 // tuner
 for(double f:{82.41,110.0,146.83,196.0,246.94,329.63}){Rig r;r.prepare(48000,64);r.tuner=true;std::vector<float>x(64),l(64),q(64);long t=0;for(int b=0;b<300;b++){for(int i=0;i<64;i++,t++){x[i]=0;for(int h=1;h<7;h++)x[i]+=.1f/h*sin(2*kPi*f*h*t/48000);}r.process(x.data(),l.data(),q.data(),64);}float g=findPitch(r);printf("tuner %.2f -> %.2f (%.1f cents)\n",f,g,1200*log2(g/f));}
}
