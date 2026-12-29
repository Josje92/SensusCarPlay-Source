/* SPDX-License-Identifier: GPL-3.0-or-later
   Offline JSON report and QR image. Only classified/masked network values. */
#pragma once
#include "qr/qrcodegen.h"
#include "probe.h"
#include "hardware.h"
#include "prototype_status.h"
namespace report {
using U=unsigned;
struct Sample {
    bool valid; diag::Snapshot s; U ac,rc;
    diag::AdapterDetail a[8]; diag::RouteDetail r[32];
};
static Sample samples[2];
static void capture(U stage,const diag::Snapshot &s) {
    if(stage<1 || stage>2) return;
    Sample &p=samples[stage-1]; p.valid=true; p.s=s;
    p.ac=diag::adapterDetailCount; p.rc=diag::routeDetailCount;
    memcpy(p.a,diag::adapterDetails,p.ac*sizeof(p.a[0]));
    memcpy(p.r,diag::routeDetails,p.rc*sizeof(p.r[0]));
}
static char data[4096]; static U len; static bool overflow;
static void chr(char c) { if(len+1<sizeof data) data[len++]=c; else overflow=true; }
static void str(const char *s) { while(*s) chr(*s++); }
static void num(U x) {
    char b[10]; U n=0;
    do { b[n++]=(char)('0'+x%10);x/=10; }while(x);
    while(n) chr(b[--n]);
}
static void arr(const U *x,U n) { chr('['); for(U i=0;i<n;i++) { if(i)chr(','); num(x[i]); } chr(']'); }
static void sample(const Sample &p) {
    if(!p.valid) { str("null"); return; }
    const auto &s=p.s;
    str("{\"err\":"); const U e[]={s.adapterError,s.routeError,s.ipError}; arr(e,3);
    str(",\"counts\":"); const U v[]={s.adapters,s.privateAdapters,s.internalAdapters,s.routes,s.defaults,s.hotspotRoutes,s.interfaces,s.received,s.noRoute}; arr(v,9);
    str(",\"adapters\":[");
    for(U i=0;i<p.ac;i++) { if(i)chr(','); const auto &a=p.a[i]; U v[]={a.addrClass,a.addrMasked,a.mask,a.viaClass,a.viaMasked}; arr(v,5); }
    str("],\"routes\":[");
    for(U i=0;i<p.rc;i++) { if(i)chr(','); const auto &r=p.r[i]; U v[]={r.dstClass,r.dstMasked,r.prefix,r.viaClass,r.viaMasked,r.iface,r.metric,r.type}; arr(v,8); }
    str("]}");
}
static bool json(U mode) {
    len=0; overflow=false;
    if(mode==5) {
        str("{\"v\":5,\"runs\":[");for(U i=0;i<experiment::count;i++){if(i)chr(',');const auto &r=experiment::history[i];const U a[]={r.mode,r.reason,r.elapsed,r.receiver,r.receiverError,r.bt,r.btError,r.apMode,r.apKnown,r.apChanged,r.apError,r.privatePrefix,r.routes,r.hotspotRoutes,r.port,r.syn,r.established,r.bonjour,r.bonjourError,r.discovered,r.joined,r.paired,r.verified,r.chip,r.session,r.live,r.events,r.main,r.map,r.broken,r.launchError,r.forced};arr(a,32);}str("]}");data[len]=0;return experiment::count&&!overflow;
    }
    if(mode==4) {
        const auto &h=hardware::inventory;
        str("{\"v\":4,\"hw\":");
        if(!h.valid) str("null"); else {
            str("{\"files\":[");
            for(U i=0;i<hardware::FileCount;i++){if(i)chr(',');const auto &f=h.f[i];const U a[]={f.state,f.bits,f.scanned,f.total,f.loaded,f.loadedBits};arr(a,6);}
            str("],\"drivers\":");const U d[]={h.registryError,h.driverCount,h.truncated,h.hints[0],h.hints[1],h.hints[2],h.hints[3],h.hints[4],h.hints[5]};arr(d,9);str(",\"comm\":");const U c[]={h.commError,h.commCount,h.commTruncated,h.commHints[0],h.commHints[1],h.commHints[2],h.commHints[3],h.commHints[4],h.commHints[5]};arr(c,9);chr('}');
        }
        str(",\"net\":[");bool valid=h.valid;
        for(U i=0;i<3;i++){if(i)chr(',');const auto &n=hardware::network[i];if(!n.valid){str("null");continue;}valid=true;const U a[]={n.adapterError,n.routeError,n.adapters,n.privateAdapters,n.internalAdapters,n.routes,n.defaults,n.hotspotRoutes,n.interfaces};arr(a,9);}
        str("]}"); data[len]=0;return valid&&!overflow;
    }
    if(mode==3) {
        str("{\"v\":3,\"tests\":[");
        for(U i=0;i<probe::count;i++) {if(i)chr(',');const auto &r=probe::history[i];const U a[]={r.stage,r.err,r.addr,r.routeCount,r.hotspotRoutes,r.defaults,r.accepted,r.http,r.peer,r.syn,r.established,r.reverse,r.reverseErr,r.elapsed,r.tcpTableOk};arr(a,15);}
        str("]}"); data[len]=0; return !overflow && probe::count;
    }
    str("{\"v\":2,\"baseline\":"); if(mode==2) str("null"); else sample(samples[0]);
    str(",\"hotspot\":"); if(mode==1) str("null"); else sample(samples[1]); chr('}'); data[len]=0;
    return !overflow && (mode==1?samples[0].valid:mode==2?samples[1].valid:samples[0].valid||samples[1].valid);
}
static uint8_t tmp[qrcodegen_BUFFER_LEN_MAX],qr[qrcodegen_BUFFER_LEN_MAX];
static void le(unsigned char *p,U x,U n) { for(U i=0;i<n;i++) { p[i]=(unsigned char)x;x>>=8; } }
static bool write(HANDLE f,const void *p,DWORD n) { DWORD got=0;return WriteFile(f,p,n,&got,0)&&got==n; }
// mode: 0 combined; 1 baseline only; 2 hotspot only. No files outside own data directory.
static U image(const wchar_t *base,U mode,U version) {
    if(!json(mode)) return 0;
    if(!qrcodegen_encodeText(data,tmp,qr,qrcodegen_Ecc_MEDIUM,1,40,qrcodegen_Mask_AUTO,true)) return 0;
    const U modules=(U)qrcodegen_getSize(qr), scale=600/(modules+8), dim=(modules+8)*scale;
    const U stride=(dim*3+3)&~3u;
    static unsigned char row[1804],header[54];
    memset(header,0,sizeof header); header[0]='B';header[1]='M';
    le(header+2,54+stride*dim,4);le(header+10,54,4);le(header+14,40,4);
    le(header+18,dim,4);le(header+22,dim,4);le(header+26,1,2);le(header+28,24,2);le(header+34,stride*dim,4);
    wchar_t path[320];wsprintfW(path,L"%sdata\\report-%u.bmp",base,version%2);
    HANDLE f=CreateFileW(path,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if(f==INVALID_HANDLE_VALUE) return 0;
    bool ok=write(f,header,54);
    for(U y=0;y<dim&&ok;y++) {
        memset(row,255,stride);
        int my=(int)((dim-1-y)/scale)-4;
        if(my>=0 && my<(int)modules) for(U x=0;x<dim;x++) {
            int mx=(int)(x/scale)-4;
            if(mx>=0 && mx<(int)modules && qrcodegen_getModule(qr,mx,my)) row[x*3]=row[x*3+1]=row[x*3+2]=0;
        }
        ok=write(f,row,stride);
    }
    ok=ok&&FlushFileBuffers(f);CloseHandle(f);
    if(!ok) { DeleteFileW(path);return 0; }
    return dim;
}
}
