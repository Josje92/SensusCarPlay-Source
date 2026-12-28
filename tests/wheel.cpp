// src/wheel.h and src/present.h against a pretended radio, which calls its own CarPlay as the real one does.
#include <ihu/ihu.h>
namespace quiet { static volatile int wanted; }
namespace shared { static std::vector<unsigned> pressed; static void press(unsigned v) { pressed.push_back(v); } }
#include "../src/wheel.h"
#include "../src/present.h"
static unsigned clock_=1000; static std::string said; static void (*tick)();
DWORD GetTickCount() { return clock_; } void Sleep(DWORD ms) { clock_+=ms; if(tick) tick(); } static DWORD error_; DWORD GetLastError() { return error_; } void SetLastError(DWORD e) { error_=e; }
HANDLE LoadLibraryW(const wchar_t*) { return (HANDLE)1; } BOOL CloseHandle(HANDLE) { return 1; }
void ihu_log(const wchar_t *f,...) { wchar_t b[300]; std::wstring s(f); for(size_t i;(i=s.find(L"%s"))!=s.npos;) s.replace(i,2,L"%ls"); va_list v; va_start(v,f); vswprintf(b,300,s.c_str(),v); va_end(v); for(wchar_t *p=b;*p;p++) said+=(char)*p; said+='\n'; }
int wsprintfW(wchar_t *to,const wchar_t *f,...) { va_list v; va_start(v,f); const int n=vswprintf(to,48,f,v); va_end(v); return n; }
static unsigned list_[2000],other[200],queue_[200]; static bool there;
static HANDLE c_make(HANDLE,void*,DWORD,DWORD,DWORD,const wchar_t *n) { const std::wstring s=n; error_=there?183:0; return (HANDLE)(size_t)(s==L"UI_FUNCDB_SHAREDINFO_MEMORY" ? 1 : s==L"UI_FUNCDB_QUEUE_FUNCTION_02" ? 2 : 3); }
static void *c_map(HANDLE h,DWORD how,DWORD,DWORD,DWORD) { assert(how==4 && there); return h==(HANDLE)1 ? list_ : h==(HANDLE)2 ? queue_ : other; }
static void *instance_; static bool named; static std::string told; static bool has=true;
static void *i_get() { return instance_; } static void *i_make(void *p) { assert(p==present::face); return instance_=p; } static void *i_text(void *p,const wchar_t *s) { assert(p==present::name && std::wstring(s)==L"CarPlay"); named=true; return p; }
static int i_tell(unsigned app,const void *n,int on) { assert(app==12 && n==present::name && named); told+=on?'1':'0'; return 0; }
void *GetProcAddressW(HANDLE,const wchar_t *n) { const std::wstring s=n; if(s==L"CreateFileMappingW") return (void*)c_make; if(s==L"MapViewOfFile") return (void*)c_map; if(!has) return 0;
    if(!s.find(L"?GetInstance@")) return (void*)i_get; if(!s.find(L"??_FIPI")) return (void*)i_make; if(!s.find(L"??0NString")) return (void*)i_text; assert(!s.find(L"?NotifyApplicationStateEvent@")); return (void*)i_tell; }
static void name(unsigned i,const char *n) { auto *w=(WORD*)(list_+1)+(0x88+128*i)/2; for(;;n++) { *w++=*n; if(!*n) break; } }
static unsigned *q=queue_+1;
static void look(int n=3) { while(n--) wheel::step(); }
// A question with its values, then what is left of it. answer: -1 none
static void ask(unsigned f,std::vector<unsigned> v,int answer=-1,bool seen=true) {
    q[1]=q[2]=0; if(seen) wheel::step(); q[4]=f|7<<16; q[1]=4; for(unsigned x:v) { if(seen) wheel::step(); q[4+q[1]/4]=x; q[1]+=4; } q[3]=1; if(seen) look();
    q[2]=q[1]; if(seen) look(1); q[1]=q[2]=0; if(answer>=0) { q[4]=(unsigned)answer; q[1]=4; } q[3]=4; look(); if(answer>=0) { q[2]=4; look(); } q[3]=0; look();
}
int main() {
    using V=std::vector<unsigned>; V &p=shared::pressed;
    wheel::create=c_make; wheel::map=c_map;
    wheel::find(); assert(!wheel::queue); wheel::step(); there=true; wheel::find(); assert(!wheel::queue);      // not yet; and not looked for all the time
    list_[1+0x80/4]=3; name(0,"HMI"); name(1,"DIPOX"); name(2,"DIPO"); q[0]=0x10400; q[4]=2; q[5]=0; q[6]=2;                   // an old button is there
    clock_+=4000; wheel::find(); assert(wheel::queue==q); look(); assert(p.empty());
    ask(2,{0,0}); ask(2,{0,2}); assert(p==V({4})); ask(2,{1,0}); ask(2,{1,1}); ask(2,{1,2}); assert(p==V({4,5})); ask(2,{2,0}); ask(2,{2,2}); assert(p==V({4,5,3}));
    // Quickly one after the other; other questions in between, whose answer looks like a button's number
    p.clear(); for(int i=0;i<3;i++) { ask(2,{0,0},-1,i&1); ask(2,{0,2},-1,i&1); } assert(p==V({4,4,4}));
    ask(6,{},2); ask(6,{},2,false); ask(0,{3}); ask(22,{1,2,3,4},17); ask(6,{},17); assert(p.size()==3);
    // The beginning was missed; the assistant and anything unknown are not for us
    ask(2,{1,2}); assert(p.back()==5 && p.size()==4); ask(2,{5,0}); ask(2,{5,2}); ask(2,{9,0}); ask(2,{0,7}); assert(p.size()==4);
    // Chosen in the driver's list: play. Two times, with something in between
    ask(17,{}); assert(p.back()==1 && p.size()==5); look(9); assert(p.size()==5); ask(6,{},2); ask(17,{}); assert(p.size()==6); ask(13,{}); assert(p.size()==6);
    // It begins anew, with another number; what is not a queue is left alone
    list_[1+0x80/4]=4; name(3,"DIPO"); clock_+=4000; wheel::find(); assert(wheel::queue==q); assert(said.find("button 0, down")!=said.npos);
    // The whole thread: a button without a phone is passed over
    p.clear(); quiet::wanted=0; tick=[] { static int n; ++n; if(n==3) { q[1]=0; q[4]=2; q[5]=0; q[6]=0; } if(n==6) quiet::wanted=1; if(n==20) { q[4]=2; q[5]=2; q[6]=0; } if(n==40) wheel::over=1; }; wheel::run(0); assert(p==V({3}));
    // The radio is told once, a short break is no news, and at the end it is taken back
    static unsigned from; from=clock_; tick=[] { const unsigned t=clock_-from; present::wanted=(t>500 && t<3000) || (t>4000 && t<9000) || (t>20000); if(t>30000) present::over=1; if(t==3900) assert(told=="1"); if(t==13000) assert(told=="10"); };
    assert(!present::run(0) && told=="1010");
    told=""; present::over=0; from=clock_; tick=[] { present::over=clock_-from>2000; }; present::wanted=0; present::run(0); assert(told=="");
    has=false; present::over=0; present::wanted=1; tick=0; assert(present::run(0)==1); puts(said.c_str()); puts("OK");
}
