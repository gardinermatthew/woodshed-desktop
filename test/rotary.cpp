#include "../src/dsp.h"
#include "../src/wavfile.h"
#include <cstdio>
#include <chrono>
using namespace ws; typedef std::vector<float> V;
struct R{Rotary q;R(){q.setup(48000);}void go(const V&x,V&l,V&r,bool f,bool s,float d=6,float b=5,float sp=7){l.resize(x.size());r.resize(x.size());for(size_t i=0;i+64<=x.size();i+=64)q.process(&x[i],&l[i],&r[i],64,f,s,d,b,sp);}};
static V tone(double f,int n){V x(n);for(int i=0;i<n;i++)x[i]=.2f*sin(2*kPi*f*i/48000);return x;}
static double rate(const V&y){V e;for(size_t i=48000;i+480<=y.size();i+=480){float s=0;for(int k=0;k<480;k++)s+=y[i+k]*y[i+k];e.push_back(sqrt(s/480));}double m=0;for(float v:e)m+=v;m/=e.size();double best=0,bf=0;for(double f=.3;f<10;f+=.05){double c=0,s=0;for(size_t i=0;i<e.size();i++){c+=(e[i]-m)*cos(2*kPi*f*i/100);s+=(e[i]-m)*sin(2*kPi*f*i/100);}if(c*c+s*s>best){best=c*c+s*s;bf=f;}}return bf;}
int main(){V l,r;{R q;q.go(tone(2000,480000),l,r,false,false);printf("slow horn %.2f Hz\n",rate(l));q.go(tone(2000,480000),l,r,true,false);printf("fast horn %.2f Hz\n",rate(l));q.go(tone(200,480000),l,r,true,false);printf("fast drum %.2f Hz\n",rate(l));float j=0;for(size_t i=4800;i<l.size();i++)j=std::max(j,std::fabs(l[i]-l[i-1]));printf("largest step on a 200 Hz tone %.4f (clean tone: %.4f)\n",j,.2*2*kPi*200/48000*1.12);}
 {R q;V x(64,0.f);auto T=[&](bool f,float a){int k=0;while((f?q.q.hornHz()<a:q.q.hornHz()>a)&&k<99999){V u,v;q.go(x,u,v,f,false);k++;}return k*64/48000.;};printf("speeds up in %.1f s, ",T(true,6));printf("slows down in %.1f s\n",T(false,1.2));}
 V in;double sr;std::string e;readWav("test/guitar.wav",in,sr,e);R q;auto t=std::chrono::steady_clock::now();q.go(in,l,r,true,false);double u=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count()/8*100;double a=0,b=0,c=0,d=0;for(size_t i=0;i<in.size();i++){a+=in[i]*in[i];b+=l[i]*l[i];c+=r[i]*r[i];d+=l[i]*r[i];}printf("level L %+.1f R %+.1f dB, left/right similarity %.2f, load %.1f%%\n",10*log10(b/a),10*log10(c/a),d/sqrt(b*c),u);
 q.go(in,l,r,false,true);printf("stopped ok\n");}
