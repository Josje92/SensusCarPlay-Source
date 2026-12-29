/* SPDX-License-Identifier: GPL-3.0-or-later
 * Isolated protocol receiver derived from SensusCarPlay. No renderer, audio device,
 * system CarPlay control, firmware, firewall changes, or persistent service. */
#define SENSUS_WIRELESS_PROTO
#include <ihu/ihu.h>
#include "../src/session.h"
#include "../src/chip.h"
#include "diagnostics.h"
#include "prototype_bonjour.h"
static wchar_t base[260];
extern "C" int cr_random(void *out,unsigned n){static BOOL(*make)(DWORD,BYTE*);if(!make){HANDLE c=LoadLibraryW(L"coredll.dll");if(c)make=(BOOL(*)(DWORD,BYTE*))GetProcAddressW(c,L"CeGenRandom");}return make&&make(n,(BYTE*)out);}
namespace pairing {
static void name(wchar_t *w,const char *s){const wchar_t *prefix=L"proto-";unsigned i=0;while(prefix[i]){w[i]=prefix[i];++i;}while(*s&&i<31)w[i++]=(unsigned char)*s++;w[i]=0;}
bool load(const char *file,void *to,unsigned n){wchar_t w[32];name(w,file);return check::readFile(base,w,to,n);}
void save(const char *file,const void *from,unsigned n){wchar_t w[32];name(w,file);check::writeFile(base,w,from,n);}
unsigned certificate(const u8 *&at){return chip::certificate(at);}
unsigned sign(const u8 digest[20],u8 *to,unsigned room){return chip::sign(digest,to,room);}
}
static bool path(){int n=(int)GetModuleFileNameW(0,base,260);if(n<=0||n>=260)return false;for(int level=0;level<2;level++){if(level)n--;while(n>0&&base[n-1]!=L'\\')n--;if(!n)return false;}base[n]=0;return true;}
__attribute__((noinline)) static void touchStack(int pages){char page[3800];page[0]=page[3799]=(char)pages;__asm__ volatile(""::"r"(page):"memory");if(pages>1)touchStack(pages-1);__asm__ volatile(""::"r"(page):"memory");}
static bool stop(){auto &a=*shared::area;auto &x=a.experiment;return __atomic_load_n(&a.stop,__ATOMIC_ACQUIRE)||x.magic!=experiment::Magic||experiment::expired(GetTickCount(),x.started,__atomic_load_n(&x.uiBeat,__ATOMIC_ACQUIRE));}
static void knocks(experiment::State &x){static unsigned (*table)(void*,unsigned*,int);if(!table){HANDLE h=LoadLibraryW(L"iphlpapi.dll");if(h)table=(unsigned(*)(void*,unsigned*,int))GetProcAddressW(h,L"GetTcpTable");}if(!table)return;static unsigned t[1+5*256];unsigned n=sizeof t;if(table(t,&n,0)||n<4||n>sizeof t)return;unsigned syn=0,est=0;for(unsigned i=0;i<t[0]&&i<(n-4)/20;i++){const unsigned *r=t+1+5*i;if(diag::swap(r[1])!=x.address||((r[2]>>8&255)|(r[2]&255)<<8)!=x.port)continue;if(r[0]==4)++syn;if(r[0]==5)++est;}if(syn>x.syn)x.syn=syn;if(est>x.established)x.established=est;}
extern "C" int ihu_main(void){
 if(!path()||!shared::open())return 1;auto &a=*shared::area;auto &x=a.experiment;if(stop())return 2;
 // Same exclusion mutex as upstream: never operate alongside its receiver.
 SetLastError(0);HANDLE lock=CreateMutexW(0,FALSE,L"SensusCarPlayReceiverRun");if(!lock||GetLastError()==183){if(lock)CloseHandle(lock);x.receiver=5;x.receiverError=183;return 3;}
 touchStack(10);x.receiver=1;sock::four=true;static check::Status s={};s.magic=check::Magic;s.run=GetTickCount();s.step=check::StepStart;
 if(!sock::start()){x.receiver=5;x.receiverError=1;CloseHandle(lock);return 4;}
 if(!pairing::begin()){x.receiver=5;x.receiverError=2;CloseHandle(lock);return 5;}
 session::makeMac();memcpy(a.air.id,pairing::me.id,sizeof a.air.id);memcpy(a.air.mac,session::macText,sizeof a.air.mac);memcpy(a.air.number,pairing::me.mac,6);__atomic_store_n(&a.air.known,1u,__ATOMIC_RELEASE);x.receiver=2;
 bool opened=false;unsigned sampled=GetTickCount()-1000;
 while(!stop()){
  const unsigned now=GetTickCount();if(now-sampled>=1000){sampled=now;auto n=diag::collect(2);x.routes=n.routes;x.hotspotRoutes=n.hotspotRoutes;
   if(opened&&diag::privateAddress!=x.address){x.receiverError=4;break;}
   if(!opened&&experiment::privateIp(diag::privateAddress)){sock::bindAddress=diag::privateAddress;if(session::openDoors()){x.receiverError=0;x.address=diag::privateAddress;x.iface=diag::privateIndex;x.port=session::port[session::Control];shared::clear();session::begin(s);__atomic_store_n(&a.air.port,x.port,__ATOMIC_RELEASE);x.receiver=3;opened=true;bonjour::begin(x,x.iface,x.port);}else{x.receiverError=3;}}
   if(opened)knocks(x);
  }
  if(opened){session::step(100);bonjour::step();x.receiver=s.now?4:3;s.step=s.now?check::StepLive:s.joined?check::StepJoined:check::StepWait;s.ms=now-x.started;a.status=s;}
  else Sleep(100);
 }
 if(opened){bonjour::end();session::finish();a.status=s;}__atomic_store_n(&a.air.port,0u,__ATOMIC_RELEASE);s.step=check::StepDone;a.status.step=check::StepDone;x.receiver=x.receiverError?5:6;__atomic_store_n(&a.stop,1u,__ATOMIC_RELEASE);CloseHandle(lock);return 0;
}
