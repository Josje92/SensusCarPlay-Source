/* SPDX-License-Identifier: GPL-3.0-or-later
 * Launch and supervise only our own experimental helpers. */
#pragma once
#define SENSUS_WIRELESS_PROTO
#include "../src/shared.h"
namespace prototype_ui {
using U=unsigned;
static HANDLE workers[2];static bool active,stopping;static U stopAt,reason,launchError,forced;static experiment::Result last;
static U get(const U &n){return __atomic_load_n(&n,__ATOMIC_ACQUIRE);}
static void snapshot(){if(!shared::area)return;const auto &a=*shared::area;const auto &x=a.experiment;const auto &s=a.status;last={get(x.mode),reason,(GetTickCount()-get(x.started))/1000,get(x.receiver),get(x.receiverError),get(x.bt),get(x.btError),get(x.apMode),get(x.apKnown),get(x.apChanged),get(x.apError),experiment::privateIp(get(x.address))?(get(x.address)>>8):0,get(x.routes),get(x.hotspotRoutes),get(x.port),get(x.syn),get(x.established),get(x.bonjour),get(x.bonjourError),get(x.discovered),get(s.joined),get(s.paired),get(s.verified),get(s.chip),get(s.session),get(s.live),get(s.events),get(s.main),get(s.map),get(s.broken),launchError,forced};}
static void stop(U why){if(!active||stopping)return;stopping=true;reason=why;stopAt=GetTickCount();__atomic_store_n(&shared::area->stop,1u,__ATOMIC_RELEASE);}
static bool launch(const wchar_t*dir,const wchar_t*name,HANDLE &h){wchar_t path[320];wsprintfW(path,L"%s%s",dir,name);PROCESS_INFORMATION pi={};if(!CreateProcessW(path,0,0,0,0,0,0,0,0,&pi)){launchError=GetLastError();return false;}if(pi.hThread)CloseHandle(pi.hThread);h=pi.hProcess;return h!=0;}
static bool start(const wchar_t *dir,U mode){
 if(active||!shared::open()){last.launchError=5;return false;}
 auto &a=*shared::area;auto &x=a.experiment;
 // A crashed UI must not reuse memory while an old helper might still hold it.
 if(x.magic==experiment::Magic){last.launchError=183;return false;}
 memset(&a,0,sizeof a);x.magic=experiment::Magic;x.mode=mode;x.started=GetTickCount();x.uiBeat=x.started;active=true;stopping=false;reason=launchError=forced=0;last={};
 if(!launch(dir,L"SensusWirelessReceiver.exe",workers[0])||!launch(dir,L"SensusWirelessBluetooth.exe",workers[1])){if(!launchError)launchError=1;stop(5);}
 snapshot();return true;
}
static void tick(bool visible){if(!active)return;auto &a=*shared::area;const U now=GetTickCount();if(!stopping){if(!visible)stop(3);else if(now-a.experiment.started>=experiment::Limit)stop(2);else __atomic_store_n(&a.experiment.uiBeat,now,__ATOMIC_RELEASE);}
 for(U i=0;i<2;i++)if(workers[i]){if(WaitForSingleObject(workers[i],0)==WAIT_OBJECT_0){CloseHandle(workers[i]);workers[i]=0;stop(4);}}
 if(stopping&&now-stopAt>=experiment::Grace){for(U i=0;i<2;i++)if(workers[i]&&!(forced&(1u<<i))){if(TerminateProcess(workers[i],1))forced|=1u<<i;}}
 snapshot();if(!workers[0]&&!workers[1]){experiment::record(last);a.experiment.magic=0;active=false;stopping=false;}
}
}
