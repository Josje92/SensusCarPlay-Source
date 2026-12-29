/* SPDX-License-Identifier: GPL-3.0-or-later
 * Bounded, opt-in application-level connectivity tests. No firewall or route changes. */
#pragma once
namespace probe {
using U=unsigned;
struct Result { U stage,err,addr,routeCount,hotspotRoutes,defaults,accepted,http,peer,syn,established,reverse,reverseErr,elapsed,tcpTableOk; };
static Result history[8]; static U count;
static void record(const Result &r) { if(count==8) { for(U i=1;i<8;i++) history[i-1]=history[i]; --count; } history[count++]=r; }
static bool guest(U a) { return diag::category(a)==1 || diag::category(a)==3; }
static bool target(U last) { return last>=2 && last<=14; }
static const char request[]="GET /sensus-test HTTP/1.0\r\nHost: sensus-test\r\nConnection: close\r\n\r\n";
static const char reply[]="HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nCache-Control: no-store\r\nContent-Length: 21\r\nConnection: close\r\n\r\nSENSUS WIRELESS OK!\r\n";
static bool headerComplete(const char *b,U n) {for(U i=0;i+4<=n;i++)if(!memcmp(b+i,"\r\n\r\n",4))return true;return false;}
static bool marker(const char *b,U n) { const char m[]="SENSUS MAC OK"; for(U i=0;i+sizeof(m)-1<=n;i++) if(!memcmp(b+i,m,sizeof(m)-1)) return true; return false; }
#ifndef DIAG_HOST
static struct {
 int (*startup)(unsigned short,void*),(*cleanup)(); U (*open)(int,int,int); int (*bind)(U,const void*,int),(*listen)(U,int); U (*accept)(U,void*,int*); int (*connect)(U,const void*,int),(*recv)(U,void*,int,int),(*send)(U,const void*,int,int),(*close)(U),(*select)(int,void*,void*,void*,const void*),(*control)(U,long,U*),(*error)(),(*state)(U,int,int,void*,int*);
} api;
static HANDLE dll,ipdll; static U (*tcpTable)(void*,U*,int);
static bool initialized; static const U none=~0u,port=18765,ttl=120000;
static U listener=none,client=none,out=none,started,clientAt,outAt,addr,outLen,outSent,clientSent,clientLen;
static Result result; static bool active; static char incoming[2048],outbuf[512];
static U fault() { return api.error?(U)api.error():0; }
static bool init() {
 if(initialized) return true;
 if(!dll) dll=LoadLibraryW(L"ws2.dll");
 if(!dll) { result.err=1;return false; }
 const struct {void **p; const wchar_t *n;} f[]={
 {(void**)&api.startup,L"WSAStartup"},{(void**)&api.cleanup,L"WSACleanup"},{(void**)&api.open,L"socket"},{(void**)&api.bind,L"bind"},{(void**)&api.listen,L"listen"},{(void**)&api.accept,L"accept"},{(void**)&api.connect,L"connect"},{(void**)&api.recv,L"recv"},{(void**)&api.send,L"send"},{(void**)&api.close,L"closesocket"},{(void**)&api.select,L"select"},{(void**)&api.control,L"ioctlsocket"},{(void**)&api.error,L"WSAGetLastError"},{(void**)&api.state,L"getsockopt"}};
 for(auto &x:f) if(!(*x.p=GetProcAddressW(dll,x.n))) {result.err=2;return false;}
 alignas(8) static char wsa[1024]; int e=api.startup(0x0202,wsa);if(e){result.err=(U)e;return false;} initialized=true;
 if(!ipdll) ipdll=LoadLibraryW(L"iphlpapi.dll");
 if(ipdll) tcpTable=(U(*)(void*,U*,int))GetProcAddressW(ipdll,L"GetTcpTable"); return true;
}
struct Address { alignas(4) unsigned char b[16]; };
static Address address(U ip,U p) { Address a={};a.b[0]=2;a.b[2]=p>>8;a.b[3]=p;for(U i=0;i<4;i++)a.b[4+i]=ip>>(24-8*i);return a; }
static U peer(const Address &a) { return (U)a.b[4]<<24|(U)a.b[5]<<16|(U)a.b[6]<<8|a.b[7]; }
static void close(U &s) {if(s!=none) {api.close(s);s=none;}}
static bool nonblock(U s) {U on=1;return api.control(s,(long)0x8004667e,&on)==0;}
static void finish(U state) {
 if(!active)return; close(client);close(out);close(listener);active=false;result.stage=state;result.elapsed=(GetTickCount()-started)/1000;
 if(result.reverse>=1&&result.reverse<=3) {result.reverse=6;result.reverseErr=10060;}
 record(result); ihu_log(L"[probe] end state=%u err=%u accepted=%u http=%u syn=%u established=%u reverse=%u error=%u",result.stage,result.err,result.accepted,result.http,result.syn,result.established,result.reverse,result.reverseErr);
 if(initialized){api.cleanup();initialized=false;}
}
static void failed(U e) {result.err=e;finish(4);}
static void begin(const diag::Snapshot &s) {
 if(active)return;result={};addr=diag::privateAddress;result.addr=diag::masked(addr);result.routeCount=s.routes;result.hotspotRoutes=s.hotspotRoutes;result.defaults=s.defaults;started=GetTickCount();active=true;result.stage=1;
 if(!guest(addr)) {failed(3);return;} if(!init()){failed(result.err);return;}
 listener=api.open(2,1,6);if(listener==none){failed(fault());return;} Address a=address(addr,port);
 if(!nonblock(listener)||api.bind(listener,a.b,16)||api.listen(listener,2)){failed(fault());return;} result.stage=2; ihu_log(L"[probe] listening on one private adapter; port %u",port);
}
static void reverse(U last) {
 if(!active||!target(last)||out!=none)return;
 result.reverse=1;result.reverseErr=0;outLen=outSent=0;outAt=GetTickCount();
 out=api.open(2,1,6);if(out==none){result.reverse=5;result.reverseErr=fault();return;}
 if(!nonblock(out)){result.reverse=5;result.reverseErr=fault();close(out);return;}
 Address a=address(0xc0a83700u|last,port);if(api.connect(out,a.b,16)==0)result.reverse=2;else { U e=fault();if(e!=10035&&e!=10036&&e!=10037){result.reverse=5;result.reverseErr=e;close(out);} }
}
static void knocks() {
 if(!tcpTable)return; static U tab[1+5*256]; U n=sizeof tab;
 if(tcpTable(tab,&n,0)||n<4||n>sizeof tab)return; result.tcpTableOk=1;
 U syn=0,est=0;for(U i=0;i<tab[0]&&i<(n-4)/20;i++){U *r=tab+1+5*i; if(diag::swap(r[1])!=addr||((r[2]>>8&255)|(r[2]&255)<<8)!=port)continue; if(r[0]==4)++syn;if(r[0]==5)++est;}
 if(syn>result.syn)result.syn=syn;if(est>result.established)result.established=est;
}
static void tick() {
 if(!active)return;U now=GetTickCount();if(now-started>=ttl){finish(3);return;}result.elapsed=(now-started)/1000;
 knocks();
 if(client==none){Address a={};int n=16;U c=api.accept(listener,a.b,&n);if(c!=none){U p=peer(a);if(n==16&&guest(p)&&nonblock(c)){client=c;clientAt=now;clientSent=clientLen=0;++result.accepted;result.peer=diag::category(p);}else api.close(c);}else {U e=fault();if(e!=10035){failed(e);return;}}}
 if(client!=none){if(now-clientAt>=5000)close(client);else if(!headerComplete(incoming,clientLen)&&clientLen<sizeof incoming){int n=api.recv(client,incoming+clientLen,sizeof incoming-clientLen,0);if(n>0)clientLen+=(U)n;else if(!n||fault()!=10035)close(client);if(client!=none&&clientLen>=4&&memcmp(incoming,"GET ",4))close(client);} 
 if(client!=none&&clientLen==sizeof incoming&&!headerComplete(incoming,clientLen))close(client);
 if(client!=none&&headerComplete(incoming,clientLen)){int n=api.send(client,reply+clientSent,sizeof(reply)-1-clientSent,0);if(n>0){clientSent+=n;if(clientSent==sizeof(reply)-1){++result.http;close(client);}}else if(!n||fault()!=10035)close(client);}}
 if(out==none)return;
 if(now-outAt>=8000){result.reverse=6;result.reverseErr=10060;close(out);return;}
 if(result.reverse==1){struct Set{U count,s[1];};Set good={1,{out}},bad={1,{out}};int tv[2]={0,0};int n=api.select(0,0,&good,&bad,tv);if(n>0){int e=0,k=4;int r=api.state(out,0xffff,0x1007,&e,&k);if(r||e||!good.count){result.reverse=5;result.reverseErr=e?(U)e:fault();close(out);return;}result.reverse=2;}else if(n<0){result.reverse=5;result.reverseErr=fault();close(out);return;}}
 if(result.reverse==2){int n=api.send(out,request+outSent,sizeof(request)-1-outSent,0);if(n>0){outSent+=n;if(outSent==sizeof(request)-1)result.reverse=3;}else if(!n||fault()!=10035){result.reverse=5;result.reverseErr=fault();close(out);return;}}
 if(result.reverse==3){int n=api.recv(out,outbuf+outLen,sizeof outbuf-outLen,0);if(n>0){outLen+=n;if(marker(outbuf,outLen)){result.reverse=4;close(out);}else if(outLen==sizeof outbuf){result.reverse=7;close(out);}}else if(!n||fault()!=10035){result.reverse=7;result.reverseErr=n?fault():0;close(out);}}
}
#endif
}
