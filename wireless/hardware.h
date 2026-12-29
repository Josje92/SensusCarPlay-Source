/* SPDX-License-Identifier: GPL-3.0-or-later
 * Offline capability inventory. Never starts or loads a vendor driver, opens a
 * device handle, calls a telematics command, reads credentials or writes the registry. */
#pragma once
namespace hardware {
using U=unsigned;
// Stable report identifiers. Only these allowlisted file names are queried.
static const wchar_t *const files[]={L"IPILib.dll",L"NStandardLib.dll",L"WLAN.exe",L"Telematics.exe",L"wzcsapi.dll",L"wzcsvc.dll",L"wlanapi.dll",L"ndis.dll",L"ndisuio.dll",L"wlan.dll",L"btd.dll",L"bthutil.dll",L"iphlpapi.dll",L"ws2.dll",L"wifidirect.dll"};
enum {FileCount=sizeof files/sizeof *files,Wifi=1,Bluetooth=2,Ethernet=4,Ndis=8,Virtual=16,Pan=32};
// Matching name fragments are deliberately reported as hints, not proof of an interface.
static unsigned lower(unsigned v){return v>='A'&&v<='Z'?v+32:v;}
static bool contains(const wchar_t *v,U n,const char *pattern){for(U i=0;i<n&&v[i];i++){U j=0;while(pattern[j]&&i+j<n&&v[i+j]&&lower(v[i+j])==(unsigned char)pattern[j])++j;if(!pattern[j])return true;}return false;}
static U classify(const wchar_t *v,U n){U m=0;if(contains(v,n,"wlan")||contains(v,n,"wifi")||contains(v,n,"wireless")||contains(v,n,"802.11"))m|=Wifi;if(contains(v,n,"bluetooth")||contains(v,n,"bth"))m|=Bluetooth;if(contains(v,n,"ethernet"))m|=Ethernet;if(contains(v,n,"ndis"))m|=Ndis;if(contains(v,n,"virtual")||contains(v,n,"rndis"))m|=Virtual;if(contains(v,n,"bthpan")||contains(v,n,"tether")||contains(v,n,"bluetooth pan"))m|=Pan;return m;}
// Explicit, known export names, not an arbitrary dump of firmware symbols.
static const char *const exports[]={"?RequestTelematicsCommand@IPI_Unknown@@SA?AW4IPI_RESULT@@ABVNString@@HKKKKPAE@Z","?GetInstance@IPI_ExternalInterface@@KAPAV1@XZ","?IPI_APLNAME_TELEMATICS@@3VNString@@B","?Create@NProcMsgReceiver@@QAAHPB_WKG@Z","?ReceiveMsg@NProcMsgReceiver@@QAA?AW4NPROC_MSG_RESULT@@PAEKPAKK@Z","WZCEnumInterfaces","WZCQueryInterface","WZCSetInterface","WlanOpenHandle","WlanEnumInterfaces","WlanQueryInterface","WlanHostedNetworkStartUsing","WlanHostedNetworkInitSettings","WlanHostedNetworkQueryStatus","WlanHostedNetworkForceStart","WlanGetNetworkBssList","WFDOpenHandle","WFDStartOpenSession","NdisOpenAdapter","NdisRequest","GetAdaptersInfo","GetIfTable","GetIpForwardTable","WSAStartup","BthGetMode","BthSetMode"};
enum {ExportCount=sizeof exports/sizeof *exports};
static U exportBit(const char *n,U len){for(U i=0;i<ExportCount;i++){U j=0;while(j<len&&n[j]&&exports[i][j]&&n[j]==exports[i][j])++j;if(j<len&&!n[j]&&!exports[i][j])return 1u<<i;}return 0;}
struct FileResult {U state,bits,scanned,total,loaded,loadedBits;}; // 0 absent/not visible, 1 inaccessible, 2 unsupported image, 3 complete, 4 partial
struct Inventory {bool valid;FileResult f[FileCount];U registryError,driverCount,hints[6],truncated,commError,commCount,commHints[6],commTruncated;};
struct Network {bool valid;U adapterError,routeError,adapters,privateAdapters,internalAdapters,routes,defaults,hotspotRoutes,interfaces;};
static Inventory inventory;
static Network network[3];
static void capture(U i,const diag::Snapshot &s){if(i>=3)return;network[i]={true,s.adapterError,s.routeError,s.adapters,s.privateAdapters,s.internalAdapters,s.routes,s.defaults,s.hotspotRoutes,s.interfaces};}
// Small, bounded PE32 export reader. On ROM modules with no readable PE representation
// it reports unsupported, not absent. Absolute sizes and offsets are checked at each read.
using Read=bool(*)(void*,U,void*,U);
static U le16(const unsigned char*p){return (U)p[0]|(U)p[1]<<8;}
static U le32(const unsigned char*p){return le16(p)|le16(p+2)<<16;}
struct Section{U va,raw,size;};
struct Pe {void *ctx;Read read;U size,headers,count;Section secs[32];};
static bool range(U at,U n,U total){return at<=total&&n<=total-at;}
static bool get(Pe&p,U at,void*dest,U n){return range(at,n,p.size)&&p.read(p.ctx,at,dest,n);}
static bool resolve(const Pe&p,U rva,U n,U &offset){if(range(rva,n,p.headers)&&range(rva,n,p.size)){offset=rva;return true;}for(U i=0;i<p.count;i++){auto&s=p.secs[i];if(rva>=s.va&&range(rva-s.va,n,s.size)&&s.raw<=p.size&&range(rva-s.va,n,p.size-s.raw)){offset=s.raw+rva-s.va;return true;}}return false;}
static bool atRva(Pe&p,U rva,void*dest,U n){U off=0;return resolve(p,rva,n,off)&&get(p,off,dest,n);}
static FileResult inspect(void *ctx,Read read,U size){
 FileResult result={2,0,0,0,0,0};Pe p={};p.ctx=ctx;p.read=read;p.size=size;
 unsigned char b[120]; if(size>64u*1024u*1024u||!get(p,0,b,64)||b[0]!='M'||b[1]!='Z')return result;
 U pe=le32(b+60);if(!get(p,pe,b,24)||le32(b)!=0x4550)return result;
 p.count=le16(b+6);U opt=le16(b+20);if(!p.count||p.count>32||opt<104||!range(pe,24+opt+40*p.count,size)||!get(p,pe+24,b,104)||le16(b)!=0x10b)return result;
 p.headers=le32(b+60);if(p.headers>size)return result;
 U exp=le32(b+96),expSize=le32(b+100);if(le32(b+92)==0||!exp||!expSize){result.state=3;return result;}
 for(U i=0;i<p.count;i++){if(!get(p,pe+24+opt+i*40,b,40))return result;p.secs[i]={le32(b+12),le32(b+20),le32(b+16)};}
 if(expSize<40||!atRva(p,exp,b,40))return result;
 result.total=le32(b+24);U names=le32(b+32);if(!result.total){result.state=3;return result;}if(!names)return result;
 result.state=3;U limit=result.total;if(limit>2048){limit=2048;result.state=4;}
 for(U i=0;i<limit;i++){
  if(names>~0u-4*i||!atRva(p,names+4*i,b,4)){result.state=4;break;}
  U rva=le32(b),off=0;if(!resolve(p,rva,1,off)){result.state=4;continue;}
  U n=sizeof b;while(n&&!resolve(p,rva,n,off))n/=2;
  if(!n||!get(p,off,b,n)){result.state=4;continue;}
  U end=0;while(end<n&&b[end])++end;if(end==n){result.state=4;continue;}
  result.bits|=exportBit((const char*)b,n);++result.scanned;
 }
 return result;
}
#ifndef DIAG_HOST
static bool readFile(void*ctx,U off,void*to,U n){HANDLE f=(HANDLE)ctx;DWORD got=0;return SetFilePointer(f,(LONG)off,0,FILE_BEGIN)==off&&ReadFile(f,to,n,&got,0)&&got==n;}
static void registry(Inventory &r){
 // Read only two non-secret descriptor fields of each active driver; never export the values.
 HANDLE core=LoadLibraryW(L"coredll.dll");if(!core){r.registryError=r.commError=~0u;return;}
 typedef LONG(*Enum)(HANDLE,DWORD,wchar_t*,DWORD*,DWORD*,wchar_t*,DWORD*,void*);
 Enum keys=(Enum)GetProcAddressW(core,L"RegEnumKeyExW");if(!keys){r.registryError=r.commError=~0u;FreeLibrary(core);return;}
 HANDLE root=0;const HANDLE hklm=(HANDLE)0x80000002u;
 r.registryError=(U)RegOpenKeyExW(hklm,L"Drivers\\Active",0,0,&root);
 if(!r.registryError){
  U i=0;for(;i<128;i++){wchar_t key[128]={};DWORD n=127;LONG e=keys(root,i,key,&n,0,0,0,0);if(e==259)break;if(e){r.registryError=(U)e;break;}if(n>=127){r.truncated=1;continue;}key[n]=0;++r.driverCount;
   HANDLE sub=0;if(RegOpenKeyExW(root,key,0,0,&sub)){r.truncated=1;continue;}U mask=0;
   const wchar_t* fields[]={L"Name",L"Key"};for(auto name:fields){wchar_t val[256]={};DWORD type=0,bytes=sizeof val-2;LONG er=RegQueryValueExW(sub,name,0,&type,val,&bytes);if(!er&&type==1&&bytes<=sizeof val-2){val[255]=0;mask|=classify(val,bytes/2);}else if(er==234)r.truncated=1;}
   for(U b=0;b<6;b++)if(mask&(1u<<b))++r.hints[b];RegCloseKey(sub);
  }if(i==128)r.truncated=1;RegCloseKey(root);
 }
 root=0;r.commError=(U)RegOpenKeyExW(hklm,L"Comm",0,0,&root);
 if(!r.commError){U i=0;for(;i<128;i++){wchar_t key[128]={};DWORD n=127;LONG e=keys(root,i,key,&n,0,0,0,0);if(e==259)break;if(e){r.commError=(U)e;break;}if(n>=127){r.commTruncated=1;continue;}++r.commCount;U mask=classify(key,n);for(U b=0;b<6;b++)if(mask&(1u<<b))++r.commHints[b];}if(i==128)r.commTruncated=1;RegCloseKey(root);}
 FreeLibrary(core);
}
static void loaded(Inventory &r){
 // Query the current process's existing module handles only. No vendor DLL is loaded.
 HANDLE core=LoadLibraryW(L"coredll.dll");if(!core)return;
 typedef HANDLE (*GetModule)(const wchar_t*);GetModule getModule=(GetModule)GetProcAddressW(core,L"GetModuleHandleW");
 if(getModule)for(U i=0;i<FileCount;i++){r.f[i].loaded=1;HANDLE mod=getModule(files[i]);if(!mod)continue;r.f[i].loaded=2;
  for(U e=0;e<ExportCount;e++){wchar_t name[128]={};U n=0;while(exports[e][n]&&n<127){name[n]=(unsigned char)exports[e][n];++n;}if(!exports[e][n]&&GetProcAddressW(mod,name))r.f[i].loadedBits|=1u<<e;}
 }
 FreeLibrary(core);
}
static volatile U runState=0; // 0 idle, 1 running, 2 finished, 3 thread start error
static DWORD run(void*){
 Inventory r={};for(U i=0;i<FileCount;i++){
  wchar_t path[96];wsprintfW(path,L"\\Windows\\%s",files[i]);
  HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
  if(f==INVALID_HANDLE_VALUE){U err=GetLastError();r.f[i].state=(err==2||err==3)?0:1;continue;}
  DWORD high=0,size=GetFileSize(f,&high);if(high||size==~0u)r.f[i].state=2;else r.f[i]=inspect(f,readFile,size);CloseHandle(f);
 }
 registry(r);loaded(r);r.valid=true;inventory=r;__atomic_store_n(&runState,2u,__ATOMIC_RELEASE);return 0;
}
static bool start(){if(__atomic_load_n(&runState,__ATOMIC_ACQUIRE)==1)return false;__atomic_store_n(&runState,1u,__ATOMIC_RELEASE);HANDLE h=CreateThread(0,0,run,0,0,0);if(h)CloseHandle(h);else __atomic_store_n(&runState,3u,__ATOMIC_RELEASE);return h!=0;}
#endif
}
