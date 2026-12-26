// the built-in real amps must sound the same at 48, 96 and 192 kHz
#include "../src/dsp.h"
#include "NAM/get_dsp.h"
#include <cstdio>
#include <chrono>
using namespace ws;
int main(){for(int k=0;k<R_COUNT;k++)for(double sr:{44100.,48000.,96000.,192000.}){const char*N[]={"clean","edge","crunch","lead"};std::filesystem::path f=std::string("data/")+N[k]+".nam";Amp a;a.real=k;a.model=nam::get_dsp(f);for(int c=Amp::copies(sr,48000);c>1;c--)a.more.push_back(nam::get_dsp(f));a.fit(sr,64);printf("%-7s %6.0f x%d ",N[k],sr,(int)a.more.size()+1);double t=0;
 for(double q:{110.,440.,2000.,6000.}){int n=(int)sr/2;std::vector<float>x(n),y(n);for(int i=0;i<n;i++)x[i]=.02f*std::sin(2*kPi*q*i/sr);auto s=std::chrono::steady_clock::now();for(int i=0;i<n;){int b=std::min(n-i,37+(i%3)*13);a.process(&x[i],&y[i],b,5);i+=b;}t+=std::chrono::duration<double>(std::chrono::steady_clock::now()-s).count();double u=0,v=0;for(int i=n/2;i<n;i++){u+=y[i]*std::cos(2*kPi*q*i/sr);v+=y[i]*std::sin(2*kPi*q*i/sr);}printf(" %5.0fHz %6.1f",q,20*std::log10(std::sqrt(u*u+v*v)/(n/4.)));}printf("  load %.0f%%\n",t/2*100);}}
