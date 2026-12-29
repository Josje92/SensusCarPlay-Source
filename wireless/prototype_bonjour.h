/* SPDX-License-Identifier: GPL-3.0-or-later
 * Advertise only this receiver and browse the CarPlay control service on the chosen
 * private interface. No subnet scanning, no factory identity, no firewall changes. */
#pragma once
namespace bonjour {
using U=unsigned;using Ref=void*;
static struct {int(*reg)(Ref*,DWORD,DWORD,const char*,const char*,const char*,const char*,unsigned short,unsigned short,const void*,void*,void*);int(*browse)(Ref*,DWORD,DWORD,const char*,const char*,void*,void*);int(*socket)(Ref);int(*process)(Ref);void(*close)(Ref);} api;
static Ref ref[2];static experiment::State *x;
static void registered(Ref,DWORD,int e,const char*,const char*,const char*,void*){x->bonjour=e?3:2;x->bonjourError=(U)e;}
static void found(Ref,DWORD flags,DWORD,int e,const char*,const char*,const char*,void*){if(e){x->bonjourError=(U)e;return;}if(flags&2)++x->discovered;}
static void begin(experiment::State &s,U iface,U port){x=&s;if(!iface){s.bonjour=4;return;}
 HANDLE d=LoadLibraryW(L"dnssd.dll");const struct {void **p; const wchar_t*n;} f[]={
 {(void**)&api.reg,L"DNSServiceRegister"},{(void**)&api.browse,L"DNSServiceBrowse"},{(void**)&api.socket,L"DNSServiceRefSockFD"},{(void**)&api.process,L"DNSServiceProcessResult"},{(void**)&api.close,L"DNSServiceRefDeallocate"}};
 for(auto &a:f)if(!d||!(*a.p=GetProcAddressW(d,a.n))){s.bonjour=3;s.bonjourError=127;return;}
 static unsigned char txt[600];unsigned at=0;char pk[65];pairing::hex(pk,pairing::me.pk,32);
 auto add=[&](const char*k,const char*v){U start=at++;while(*k)txt[at++]=(unsigned char)*k++;while(*v)txt[at++]=(unsigned char)*v++;txt[start]=(unsigned char)(at-start-1);};
 add("deviceid=",session::macText);add("features=","0x44540380,0x61");add("flags=","0x4");add("model=",session::Name);add("srcvers=",session::Version);add("protovers=","1.1");add("pi=",pairing::me.id);add("pk=",pk);
 s.bonjour=1;int e=api.reg(&ref[0],0,iface,session::Name,"_airplay._tcp",0,0,(unsigned short)((port>>8)|(port&255)<<8),(unsigned short)at,txt,(void*)registered,0);if(e){ref[0]=0;s.bonjour=3;s.bonjourError=(U)e;}
 e=api.browse(&ref[1],0,iface,"_carplay-ctrl._tcp",0,(void*)found,0);if(e){ref[1]=0;s.bonjourError=(U)e;}
}
static void step(){if(!ref[0]&&!ref[1])return;sock::S sockets[2];unsigned char ready[2];for(U i=0;i<2;i++)sockets[i]=ref[i]?(sock::S)api.socket(ref[i]):sock::None;if(sock::wait(sockets,2,ready,0)>0)for(U i=0;i<2;i++)if(ref[i]&&ready[i]){int e=api.process(ref[i]);if(e){x->bonjourError=(U)e;api.close(ref[i]);ref[i]=0;}}}
static void end(){for(auto &r:ref)if(r){api.close(r);r=0;}}
}
