/* SPDX-License-Identifier: GPL-3.0-or-later
 * Manual iAP2/MFi test using the upstream service and known hotspot interface.
 * No connectivity source changes, unknown telematics commands, or memory scraping. */
#define SENSUS_WIRELESS_PROTO
#include <ihu/ihu.h>
#include "../src/shared.h"
#include "../src/bluetooth.h"
#include "../src/hotspot.h"
static bool stop(){auto &a=*shared::area;auto &x=a.experiment;return __atomic_load_n(&a.stop,__ATOMIC_ACQUIRE)||x.magic!=experiment::Magic||experiment::expired(GetTickCount(),x.started,__atomic_load_n(&x.uiBeat,__ATOMIC_ACQUIRE));}
static void ipText(char *to,unsigned ip){for(int i=24;i>=0;i-=8){unsigned v=(ip>>i)&255;if(v>=100)*to++=(char)('0'+v/100);if(v>=10)*to++=(char)('0'+v/10%10);*to++=(char)('0'+v%10);if(i)*to++='.';}*to=0;}
extern "C" int ihu_main(void){
 if(!shared::open()||stop())return 1;auto &a=*shared::area;auto &x=a.experiment;
 SetLastError(0);HANDLE lock=CreateMutexW(0,FALSE,L"SensusCarPlayBluetoothRun");if(!lock||GetLastError()==183){if(lock)CloseHandle(lock);x.btError=183;return 2;}
 for(unsigned i=0;i<200&&!stop()&&!__atomic_load_n(&a.air.known,__ATOMIC_ACQUIRE);i++)Sleep(100);
 if(stop()||!a.air.known){x.btError=1;CloseHandle(lock);return 3;}
 auto &net=blue::net;memcpy(net.id,a.air.id,sizeof net.id);memcpy(net.mac,a.air.mac,sizeof net.mac);memcpy(net.number,a.air.number,6);
 static char addr[1][16];net.ip=addr;HANDLE ap=CreateThread(0,0,hotspot::run,0,0,0);if(!ap)x.apError=GetLastError();
 blue::run(stop,[&]{x.bt=blue::best;x.btError=blue::code;x.apMode=(unsigned)(hotspot::mode+1);x.apKnown=hotspot::known;x.apChanged=hotspot::switches;if(ap)x.apError=hotspot::useless?127:hotspot::refused?1:hotspot::requestError;
   const unsigned p=__atomic_load_n(&a.air.port,__ATOMIC_ACQUIRE);net.port=p;const unsigned v=x.address;net.ips=p&&experiment::privateIp(v)?1:0;net.all=net.ips?v:0;if(net.ips)ipText(addr[0],v);
 },[&]{if(!hotspot::ready())return false;if(!net.name[0]){memcpy(net.name,hotspot::name,sizeof net.name);memcpy(net.key,hotspot::key,sizeof net.key);}return true;},[&]{return a.status.now?2:a.status.joined?1:0;});
 hotspot::over=1;if(ap){WaitForSingleObject(ap,3000);CloseHandle(ap);}x.bt=blue::best;x.btError=blue::code;memset(net.name,0,sizeof net.name);memset(net.key,0,sizeof net.key);__atomic_store_n(&a.stop,1u,__ATOMIC_RELEASE);CloseHandle(lock);return 0;
}
