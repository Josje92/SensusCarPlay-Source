// src/quiet.h against a pretended DiPO.exe.
#include <ihu/ihu.h>
#include "../src/programs.h"
#include "../src/quiet.h"
static unsigned clock_=1000; DWORD GetTickCount() { return clock_; } void Sleep(DWORD ms) { clock_+=ms; } DWORD GetLastError() { return 87; } BOOL CloseHandle(HANDLE) { return 1; } HANDLE LoadLibraryW(const wchar_t*) { return (HANDLE)1; }
static std::string said; void ihu_log(const wchar_t *f,...) { wchar_t b[300]; std::wstring s(f); for(size_t i;(i=s.find(L"%s"))!=s.npos;) s.replace(i,2,L"%ls"); va_list v; va_start(v,f); vswprintf(b,300,s.c_str(),v); va_end(v); for(wchar_t *p=b;*p;p++) said+=(char)*p; said+='\n'; }
static std::vector<unsigned char> mem(0x110000); static bool there=true,may=true; static int at_,puts_;
static HANDLE snap(DWORD,DWORD) { at_=0; return (HANDLE)2; } static BOOL shut(HANDLE) { return 1; } static BOOL proc(HANDLE,void *v) { auto &p=*(programs::Process*)v; assert(p.size==sizeof p); if(at_>1 || (at_==1 && !there)) return 0; wcscpy(p.exe,at_?L"dipo.exe":L"NK.EXE"); p.id=60+at_++; return 1; }
static HANDLE opened(DWORD,BOOL,DWORD id) { assert(id==61); return (HANDLE)61; } static BOOL rd(HANDLE h,const void *a,void *to,DWORD n,DWORD *g) { assert(h==(HANDLE)61); if(!there) return 0; memcpy(to,&mem[(size_t)a],n); *g=n; return 1; }
static BOOL wr(HANDLE h,void *a,const void *from,DWORD n,DWORD *g) { assert(h==(HANDLE)61 && (size_t)a==0xd03f9 && n==1); if(!may || !there) return 0; mem[(size_t)a]=*(const unsigned char*)from; *g=1; ++puts_; return 1; }
static LONG (*handler)(void**); static void *add(DWORD,LONG(*f)(void**)) { handler=f; return (void*)f; }
void *GetProcAddressW(HANDLE,const wchar_t *n) { const std::pair<std::wstring,void*> f[]={{L"ReadProcessMemory",(void*)rd},{L"WriteProcessMemory",(void*)wr},{L"OpenProcess",(void*)opened},{L"CreateToolhelp32Snapshot",(void*)snap},{L"CloseToolhelp32Snapshot",(void*)shut},{L"Process32First",(void*)proc},{L"Process32Next",(void*)proc},{L"AddVectoredExceptionHandler",(void*)add}}; for(auto &x:f) if(x.first==n) return x.second; assert(!"a name"); return 0; }
int main() {
    unsigned char &s=mem[0xd03f9]; using namespace quiet;
    // Another program: read, never written
    assert(lookUp()); wanted=1; step(); assert(never && !puts_ && !s && said.find("another one")!=said.npos); never=false; lookAt=0;
    // Its last word makes the sum right: each step of the sum can be undone.
    { unsigned h=0x811c9dc5; for(unsigned a=Code;a<Code+Bytes-4;a+=4) { unsigned v; memcpy(&v,&mem[a],4); h=(h^v)*0x01000193u; } unsigned inv=1; for(int i=0;i<6;i++) inv*=2-0x01000193u*inv; const unsigned v=(Sum*inv)^h; memcpy(&mem[Code+Bytes-4],&v,4); }
    wanted=0; step(); assert(!puts_); wanted=1; step(); assert(s==1 && on && puts_==1); step(); assert(puts_==1); s=0; step(); assert(s==1 && again==1);     // the radio has begun anew
    wanted=0; step(); assert(!s && !on); step(); assert(puts_==3); wanted=1; step(); assert(s==1 && again==0);
    // It ends and comes back; a value that is not known; a crash; a refusal
    there=false; s=0; step(); assert(!on && !program); clock_+=3000; step(); assert(!on); there=true; step(); assert(!on); clock_+=3000; step(); assert(s==1);
    onCrash(0); assert(!s && over); over=0; on=0; s=7; step(); assert(never && s==7 && !on); never=false; s=0; may=false; step(); assert(never && !s && !on); may=true; never=false; drop(); lookAt=0;
    // Which source plays: read from the same program, nothing is written
    { auto set=[&](size_t a,unsigned v) { memcpy(&mem[a],&v,4); }; assert(program || find()); const int w=puts_; set(0xd03a4,0); listen(); assert(!source); set(0xd03a4,0xe0000); set(0xe0044,1); set(0xe004c,0x5d); listen(); assert(source==0x1015d); set(0xe0044,2); set(0xe004c,3); listen(); listen(); assert(source==0x10203 && puts_==w && said.find("source: 3, whose 2")!=said.npos); there=false; listen(); assert(source==0x10203); there=true; }
    // Left on by a run that was killed; the radio's own use for a moment is not touched
    s=1; repair(); assert(!s); drop(); wanted=0; over=1; run(0); assert(handler && !s); puts(said.c_str()); puts("OK");
}
