/* SPDX-License-Identifier: GPL-3.0-or-later
 * Passive IPv4 diagnostics. No socket, firewall, route, telematics or Bluetooth writes. */
#pragma once
namespace diag {
using U = unsigned;
struct Snapshot { U adapterError, routeError, ipError, adapters, privateAdapters, internalAdapters, routes, defaults, hotspotRoutes, interfaces, received, noRoute; };
static U swap(U v) { return v>>24|(v>>8&0xff00)|(v&0xff00)<<8|v<<24; }
static U category(U a) {
    if (!a) return 0;
    if (a>>8==0xc0a837) return 1; // known upstream hotspot subnet, not assumed universal
    if (a>>16==0xc612) return 2;
    if (a>>24==10 || a>>16==0xc0a8 || a>>20==0xac1) return 3;
    if (a>>24==127 || a>>16==0xa9fe || a>>28>=14) return 4;
    return 5;
}
// Display only the first three octets of local addresses, never full host addresses.
static U masked(U a) { U c=category(a); return c==1 || c==2 || c==3 ? a>>8 : 0; }
static U prefix(U mask) { U n=0; while(mask&0x80000000u) { ++n; mask<<=1; } return n; }
static bool parse(const char *p,U &ip) {
    U v=0,pos=0;
    for(U i=0;i<4;i++) {
        U x=0,n=0;
        while(pos<16 && p[pos]>='0' && p[pos]<='9') { if(++n>3) return false; x=x*10+(U)(p[pos++]-'0'); }
        if(!n || x>255 || pos>=16 || p[pos++]!=(i<3?'.':0)) return false;
        v=(v<<8)|x;
    }
    ip=v; return true;
}
struct RouteDetail { U dstClass, dstMasked, prefix, viaClass, viaMasked, iface, metric, type; };
struct AdapterDetail { U addrClass, addrMasked, mask, viaClass, viaMasked; };
static RouteDetail routeDetails[32];
static AdapterDetail adapterDetails[8];
static U routeDetailCount,adapterDetailCount;
static U privateIndex;
static U privateAddress; // runtime only; never included in log / report
#ifndef DIAG_HOST
static const wchar_t *label(U a) {
    static const wchar_t *k[]={L"default/any",L"known hotspot",L"internal",L"private",L"local/multicast",L"other"};
    return k[category(a)];
}
static Snapshot collect(U stage) {
    routeDetailCount=adapterDetailCount=0; privateAddress=privateIndex=0; bool preferred=false;
    Snapshot s={}; s.adapterError=s.routeError=s.ipError=~0u;
    HANDLE lib=LoadLibraryW(L"iphlpapi.dll");
    if(!lib) { ihu_log(L"[snapshot %u] iphlpapi unavailable",stage); return s; }
    typedef U (*Adapters)(void*,U*);
    typedef U (*Routes)(void*,U*,int);
    typedef U (*Stats)(void*);
    Adapters adapters=(Adapters)GetProcAddressW(lib,L"GetAdaptersInfo");
    Routes routes=(Routes)GetProcAddressW(lib,L"GetIpForwardTable");
    Stats ips=(Stats)GetProcAddressW(lib,L"GetIpStatistics");
    alignas(8) static unsigned char buf[32768];
    static U table[1+14*256],stat[64];
    U size=sizeof buf;
    memset(buf,0,sizeof buf);
    if(adapters) s.adapterError=adapters(buf,&size);
    // IP_ADAPTER_INFO layout observed by upstream on ARM WinCE; bound every access to supplied buffer.
    if(!s.adapterError && size<=sizeof buf) {
        const unsigned char *p=buf;
        for(U i=0;i<64 && p;i++) {
            const U off=(U)p-(U)buf;
            if(off>size || size-off<0x1e8 || (off&3)) { ihu_log(L"[adapter] truncated or unknown structure"); break; }
            U ip=0,gw=0;
            ++s.adapters;
            bool valid=parse((const char*)p+0x1b0,ip);
            bool hasGateway=parse((const char*)p+0x1d8,gw) && gw!=0;
            U mask=0; bool hasMask=parse((const char*)p+0x1c0,mask);
            if(adapterDetailCount<8) adapterDetails[adapterDetailCount++]={valid?category(ip):6,valid?masked(ip):0,hasMask?prefix(mask):255,hasGateway?category(gw):0,hasGateway?masked(gw):0};
            if(valid && (category(ip)==1 || category(ip)==3)) { ++s.privateAdapters; if(!privateAddress || (!preferred && hasGateway)) {privateAddress=ip;memcpy(&privateIndex,p+0x19c,4);preferred=hasGateway;} }
            if(valid && category(ip)==2) ++s.internalAdapters;
            ihu_log(L"[adapter %u] address %s; gateway %s",i,valid?label(ip):L"unknown",hasGateway?label(gw):L"none/unknown");
            const unsigned char *next=*(const unsigned char *const*)p;
            if(next==p) break;
            p=next;
        }
    }
    size=sizeof table; memset(table,0,sizeof table);
    if(routes) s.routeError=routes(table,&size,1);
    if(!s.routeError && size>=4 && size<=sizeof table) {
        U count=table[0],max=(size-4)/(14*4); if(count>max) count=max; if(count>256) count=256;
        U indices[256]={};
        for(U i=0;i<count;i++) {
            const U *r=table+1+14*i; U dst=swap(r[0]),mask=swap(r[1]),gw=swap(r[3]);
            U idx=r[4]; bool newIndex=true;
            for(U j=0;j<s.interfaces;j++) if(indices[j]==idx) newIndex=false;
            if(newIndex) indices[s.interfaces++]=idx;
            ++s.routes;
            if(routeDetailCount<32) routeDetails[routeDetailCount++]={category(dst),masked(dst),prefix(mask),category(gw),masked(gw),idx,r[9],r[5]};
            if(!dst && !mask) ++s.defaults;
            if(category(dst)==1) ++s.hotspotRoutes;
            if(category(dst)!=4) ihu_log(L"[route %u] %s /%u via %s; interface %u; metric %u",i,label(dst),prefix(mask),label(gw),idx,r[9]);
        }
    }
    memset(stat,0,sizeof stat);
    if(ips) s.ipError=ips(stat);
    if(!s.ipError) { s.received=stat[2]; s.noRoute=stat[12]; }
    ihu_log(L"[snapshot %u] errors adapter=%u route=%u ip=%u; adapters=%u private=%u internal=%u routes=%u defaults=%u known_hotspot=%u interfaces=%u rx=%u no_route=%u",stage,s.adapterError,s.routeError,s.ipError,s.adapters,s.privateAdapters,s.internalAdapters,s.routes,s.defaults,s.hotspotRoutes,s.interfaces,s.received,s.noRoute);
    FreeLibrary(lib);
    return s;
}
#endif
}

