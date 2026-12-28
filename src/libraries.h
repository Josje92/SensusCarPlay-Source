#pragma once
// The button "Get DiPO libraries": what the radio's own CarPlay is made of, for the driver's stick. It is read out of
// DiPO.exe as it stands in memory, the way quiet.h reads it: no library is loaded for that and no other program is
// looked into. First into the app's own folder, then to the stick, slowly and behind everything else, because an
// earlier way (0.15.2) made the radio stand still. Each step is named in the report before it is taken.
#include "programs.h"
namespace libraries {
enum { None, Working, Done, NoStick, Failed };
enum { Most=24u<<20, Room=80u<<20, Patience=300000 };     // bytes of one, bytes of all, ms for all
struct Part { wchar_t name[64]; DWORD base,bytes; bool here; };
static unsigned state,finished;
static unsigned count,done,kept,copying;                  // for the window
static Part part[128];
static const wchar_t *base_;
static unsigned char piece[65536];
static HANDLE program;
static BOOL (*readOf)(HANDLE,const void*,void*,DWORD,DWORD*);
static DWORD begun;
static bool late() { return GetTickCount()-begun>Patience; }
// Windows' own, of no use to us
static bool plain(const wchar_t *name) {
    static const wchar_t *const all[]={L"coredll.dll",L"ole32.dll",L"oleaut32.dll",L"urlmon.dll",L"wininet.dll",L"shlwapi.dll",L"crypt32.dll",L"ws2.dll",L"wspm.dll",L"ssllsp.dll",L"rsaenh.dll",L"bcrypt.dll",
        L"msvcr90.dll",L"rpcrt4legacy.dll",L"lpcrt.dll",L"msasn1.dll",L"normalize.dll",L"locale.dll",L"sorting.dll",L"fpcrt.dll",L"iphlpapi.dll",L"toolhelp.dll",L"commctrl.dll",L"secur32.dll",L"mmtimer.dll"};
    for(const wchar_t *n:all) if(programs::same(name,n)) return true;
    return false;
}
// Those that matter most come first, should the rest not follow
static unsigned rank(const wchar_t *name) {
    static const wchar_t *const first[]={L"RNCommLib.dll",L"UICommonLib.dll",L"IPILib.dll",L"EBLib.dll",L"NEventBaseLib.dll",L"NStandardLib.dll",L"DipoClient.dll",L"DiPOAdapter.dll"};
    unsigned i=0;
    for(const wchar_t *n:first) { if(programs::same(name,n)) return i; ++i; }
    return i;
}
static bool list() {
    static programs::Process p; static programs::Module m;
    HANDLE core=LoadLibraryW(L"coredll.dll"),lib=LoadLibraryW(L"toolhelp.dll");
    HANDLE (*openOf)(DWORD,BOOL,DWORD); HANDLE (*snapshot)(DWORD,DWORD); BOOL (*shut)(HANDLE),(*first)(HANDLE,void*),(*next)(HANDLE,void*),(*firstPart)(HANDLE,void*),(*nextPart)(HANDLE,void*);
    const struct { void *to; HANDLE from; const wchar_t *name; } all[]={{&readOf,core,L"ReadProcessMemory"},{&openOf,core,L"OpenProcess"},{&snapshot,lib,L"CreateToolhelp32Snapshot"},{&shut,lib,L"CloseToolhelp32Snapshot"},
        {&first,lib,L"Process32First"},{&next,lib,L"Process32Next"},{&firstPart,lib,L"Module32First"},{&nextPart,lib,L"Module32Next"}};
    for(auto &a:all) { void *f=a.from ? (void*)GetProcAddressW(a.from,a.name) : 0; if(!f) { ihu_log(L"[libraries] missing %s",a.name); return false; } memcpy(a.to,&f,sizeof f); }
    DWORD id=0;
    HANDLE h=snapshot(0x40000002,0);
    if(!h || h==INVALID_HANDLE_VALUE) { ihu_log(L"[libraries] the programs are not told, error %u",GetLastError()); return false; }
    p.size=sizeof p;
    if(first(h,&p)) do { ihu_log(L"[libraries] program %s",p.exe); if(programs::same(p.exe,L"DiPO.exe")) id=p.id; p.size=sizeof p; } while(next(h,&p));
    shut(h);
    if(!id) { ihu_log(L"[libraries] DiPO.exe does not run"); return false; }
    ihu_log(L"[libraries] asking for its parts");
    h=snapshot(0x40000008,id);
    if(!h || h==INVALID_HANDLE_VALUE) { ihu_log(L"[libraries] its parts are not told, error %u",GetLastError()); return false; }
    m.size=sizeof m;
    if(firstPart(h,&m)) do {
        ihu_log(L"[libraries] part %s, %x, %u bytes",m.name,m.base,m.bytes);
        if(count<128 && m.base && m.bytes && m.bytes<=Most && !plain(m.name) && !programs::same(m.name,L"DiPO.exe")) {
            unsigned at=count++;
            for(;at && rank(part[at-1].name)>rank(m.name);at--) part[at]=part[at-1];
            Part &n=part[at]; unsigned k=0;
            for(;k<63 && m.name[k];k++) n.name[k]=m.name[k];
            n.name[k]=0; n.base=m.base; n.bytes=m.bytes; n.here=false;
        }
        m.size=sizeof m;
    } while(nextPart(h,&m));
    shut(h);
    if(!(program=openOf(0,0,id)) && !(program=openOf(0x1f0fff,0,id))) { ihu_log(L"[libraries] DiPO.exe cannot be opened, error %u",GetLastError()); return false; }
    return true;
}
// As it stands in memory: what cannot be read, often its first page, becomes zeros. 1 written, 0 nothing to read, -1 no room
static int read(const Part &n,const wchar_t *to) {
    HANDLE out=CreateFileW(to,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if(out==INVALID_HANDLE_VALUE) { ihu_log(L"[libraries] no file, error %u",GetLastError()); return -1; }
    unsigned good=0,bad=0,code=0; DWORD put=0; bool room=true;
    for(unsigned i=0;i<n.bytes && room && !late();i+=sizeof piece) {
        const unsigned now=n.bytes-i<sizeof piece ? n.bytes-i : (unsigned)sizeof piece;
        for(unsigned k=0;k<now;k+=4096) {
            const unsigned size=now-k<4096 ? now-k : 4096; DWORD got=0;
            if(readOf(program,(const void*)(size_t)(n.base+i+k),piece+k,size,&got) && got==size) ++good;
            else { if(!bad++) code=GetLastError(); memset(piece+k,0,size); }
        }
        room=WriteFile(out,piece,now,&put,0) && put==now;
        Sleep(20);
    }
    CloseHandle(out);
    ihu_log(L"[libraries] %s: %u pages read, %u not (error %u)%s",n.name,good,bad,code,room ? L"" : L", no room");
    if(room && good && !late()) return 1;
    DeleteFileW(to);
    return room ? 0 : -1;
}
static bool copy(const wchar_t *from,const wchar_t *to) {
    HANDLE in=CreateFileW(from,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    if(in==INVALID_HANDLE_VALUE) return false;
    HANDLE out=CreateFileW(to,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    bool ok=out!=INVALID_HANDLE_VALUE; DWORD n=0,put=0;
    while(ok) { if(late() || !ReadFile(in,piece,sizeof piece,&n,0)) ok=false; else if(!n) break; else { ok=WriteFile(out,piece,n,&put,0) && put==n; Sleep(20); } }
    if(out!=INVALID_HANDLE_VALUE) { ok=FlushFileBuffers(out) && ok; CloseHandle(out); }
    CloseHandle(in);
    return ok;
}
static void run() {
    static wchar_t own[340],there[400];
    begun=GetTickCount();
    if(!list()) return;
    ihu_log(L"[libraries] %u to read",count);
    unsigned all=0;
    for(unsigned i=0;i<count && !late();i++) {
        Part &n=part[i]; done=i;
        wsprintfW(own,L"%sdata\\%s-pamiec.bin",base_,n.name); wsprintfW(there,L"%s\\%s-pamiec.bin",stick::folder,n.name);
        if(programs::size(there)==n.bytes) continue;      // from an earlier run
        if(programs::size(own)==n.bytes) { n.here=true; continue; }
        if((all+=n.bytes)>Room) { ihu_log(L"[libraries] enough for one time"); break; }
        ihu_log(L"[libraries] reading %s",n.name);
        const int r=read(n,own);
        n.here=r>0;
        if(r<0) break;
    }
    CloseHandle(program); program=0;
    ihu_log(L"[libraries] now to the stick");
    done=0; copying=1;
    for(unsigned i=0;i<count;i++) {
        Part &n=part[i]; done=i;
        wsprintfW(own,L"%sdata\\%s-pamiec.bin",base_,n.name); wsprintfW(there,L"%s\\%s-pamiec.bin",stick::folder,n.name);
        if(programs::size(there)==n.bytes) { ++kept; DeleteFileW(own); continue; }
        if(!n.here) continue;
        ihu_log(L"[libraries] copying %s",n.name);
        if(!copy(own,there)) { ihu_log(L"[libraries] the stick does not take it, error %u%s",GetLastError(),late() ? L", time is up" : L""); DeleteFileW(there); break; }
        DeleteFileW(own); ++kept;
    }
    done=count;
    ihu_log(L"[libraries] %u of %u on the stick after %u ms",kept,count,GetTickCount()-begun);
}
static DWORD __stdcall work(void*) {
    auto set=(BOOL(*)(HANDLE,int))GetProcAddressW(LoadLibraryW(L"coredll.dll"),L"CeSetThreadPriority");
    if(set) set((HANDLE)(size_t)0x41,253);                // 0x41: this thread; behind the ordinary ones (251)
    run();
    __atomic_store_n(&finished,1,__ATOMIC_RELEASE);
    return 0;
}
static void start(const wchar_t *base) {
    if(state==Working) return;
    const unsigned found=stick::run(base);
    if(!stick::folder[0]) { state=found==2 ? NoStick : Failed; return; }
    base_=base; finished=count=done=kept=copying=0;
    HANDLE h=CreateThread(0,0,work,0,0,0);
    if(h) { CloseHandle(h); state=Working; } else { ihu_log(L"[libraries] no thread, error %u",GetLastError()); state=Failed; }
}
// Called by the window's clock: when the copying has ended, the report is saved anew, it names what was copied.
static void look() {
    if(state!=Working || !__atomic_load_n(&finished,__ATOMIC_ACQUIRE)) return;
    state=kept ? Done : Failed;
    stick::run(base_);
}
}
