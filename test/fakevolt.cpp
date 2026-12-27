// A pretend audio interface: a real COM ASIO driver that plays a WAV in as the guitar and saves what comes back.
#include <windows.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>
#include <cmath>
#include <algorithm>
#include "iasiodrv.h"
#include "../src/wavfile.h"
static const CLSID ID = {0x7a11fa4e,0x0001,0x4000,{1,2,3,4,5,6,7,8}}; static LONG g_ref;
struct Fake : IASIO { LONG n=1; std::thread t; std::atomic<bool> run{false}; std::vector<int32_t> b[4][2]; int kind[4],chan[4],nb=0; long bs=0; ASIOCallbacks* cb=0; std::vector<float> in, in2; FILE* out=0;
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID r,void**o)override{ if(IsEqualIID(r,ID)||IsEqualIID(r,IID_IUnknown)){*o=this;AddRef();return S_OK;} return E_NOINTERFACE; } ULONG STDMETHODCALLTYPE AddRef()override{return ++n;} ULONG STDMETHODCALLTYPE Release()override{ if(!--n){delete this;return 0;} return n; }
 ASIOBool init(void*)override{ if(getenv("FAKE_UNPLUGGED"))return 0; double sr;std::string e;ws::readWav(getenv("FAKE_IN"),in,sr,e);if(getenv("FAKE_IN2"))ws::readWav(getenv("FAKE_IN2"),in2,sr,e);return 1;} void getDriverName(char*s)override{strcpy(s,"Volt test");} long getDriverVersion()override{return 1;} void getErrorMessage(char*s)override{strcpy(s,"device not found");}
 ASIOError getChannels(long*i,long*o)override{*i=2;*o=2;return 0;} ASIOError getLatencies(long*i,long*o)override{*i=bs+32;*o=bs+48;return 0;} ASIOError getBufferSize(long*a,long*b,long*p,long*g)override{*a=32;*b=2048;*p=256;*g=-1;return 0;}
 ASIOError canSampleRate(ASIOSampleRate r)override{return r==48000||r==44100?0:ASE_NoClock;} ASIOError getSampleRate(ASIOSampleRate*r)override{*r=48000;return 0;} ASIOError setSampleRate(ASIOSampleRate)override{return 0;} ASIOError getClockSources(ASIOClockSource*,long*n)override{*n=0;return 0;} ASIOError setClockSource(long)override{return 0;} ASIOError getSamplePosition(ASIOSamples*,ASIOTimeStamp*)override{return 0;}
 ASIOError getChannelInfo(ASIOChannelInfo*c)override{c->type=ASIOSTInt32LSB;sprintf(c->name,c->isInput?"Volt In %ld":"Volt Out %ld",c->channel+1);return 0;}
 ASIOError createBuffers(ASIOBufferInfo*x,long k,long s,ASIOCallbacks*c)override{bs=s;nb=k;cb=c;for(int i=0;i<k;i++){kind[i]=x[i].isInput;chan[i]=x[i].channelNum;for(int h=0;h<2;h++){b[i][h].assign(s,0);x[i].buffers[h]=b[i][h].data();}}return 0;}
 ASIOError start()override{run=true;out=fopen(getenv("FAKE_OUT"),"wb");t=std::thread([this]{timeBeginPeriod(1);LARGE_INTEGER f,a,q;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&a);{FILETIME w;GetSystemTimePreciseAsFileTime(&w);if(FILE*o=fopen((std::string(getenv("FAKE_OUT"))+".t").c_str(),"w")){fprintf(o,"%.3f",((double)w.dwHighDateTime*4294967296.0+w.dwLowDateTime)/1e4-11644473600000.0);fclose(o);}}const double hz=48000*(1+(getenv("FAKE_PPM")?atof(getenv("FAKE_PPM"))*1e-6:0));size_t p=0;long h=0;
   for(long long k=0;run;k++){ do{QueryPerformanceCounter(&q); if((q.QuadPart-a.QuadPart)*hz/f.QuadPart>=double(k)*bs)break; Sleep(0);}while(run);
     for(int i=0;i<nb;i++)if(kind[i])for(long j=0;j<bs;j++)b[i][h][j]=chan[i]==0?(int32_t)(in[(p+j)%in.size()]*2147483000.0):in2.size()?(int32_t)(in2[(p+j)%in2.size()]*2147483000.0):0; p+=bs; cb->bufferSwitch(h,1); for(long j=0;j<bs;j++)for(int i=0;i<nb;i++)if(!kind[i])fwrite(&b[i][h][j],4,1,out); h^=1; } });return 0;}
 ASIOError stop()override{run=false;if(t.joinable())t.join();if(out)fclose(out);out=0;return 0;} ASIOError disposeBuffers()override{return 0;} ASIOError controlPanel()override{cb->asioMessage(kAsioResetRequest,0,0,0);return 0;} ASIOError future(long,void*)override{return ASE_NotPresent;} ASIOError outputReady()override{return 0;} virtual ~Fake()=default; };
struct Fac : IClassFactory { HRESULT STDMETHODCALLTYPE QueryInterface(REFIID,void**o)override{*o=this;return S_OK;} ULONG STDMETHODCALLTYPE AddRef()override{return 2;} ULONG STDMETHODCALLTYPE Release()override{return 1;} HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown*,REFIID r,void**o)override{auto*f=new Fake;HRESULT h=f->QueryInterface(r,o);f->Release();return h;} HRESULT STDMETHODCALLTYPE LockServer(BOOL)override{return S_OK;} } fac;
extern "C" __declspec(dllexport) HRESULT WINAPI DllGetClassObject(REFCLSID c,REFIID,void**o){ if(!IsEqualCLSID(c,ID))return CLASS_E_CLASSNOTAVAILABLE;*o=&fac;return S_OK; }
extern "C" __declspec(dllexport) HRESULT WINAPI DllCanUnloadNow(){return S_FALSE;}
