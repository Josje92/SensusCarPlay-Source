// src/bluetooth.h against a pretended Bluetooth library, chip and phone.
#include <ihu/ihu.h>
#include "../src/bluetooth.h"
#include <algorithm>
using Bytes=std::vector<unsigned char>;
static unsigned clock_=1000; DWORD GetTickCount() { return clock_; } static void phone(); void Sleep(DWORD ms) { clock_+=ms; phone(); } DWORD GetLastError() { return 126; } void SetLastError(DWORD) {} BOOL CloseHandle(HANDLE) { return 1; }
static std::string said; void ihu_log(const wchar_t *f,...) { wchar_t b[400]; std::wstring s(f); for(size_t i=0;(i=s.find(L"%s",i))!=s.npos;i+=3) s.replace(i,2,L"%ls"); va_list v; va_start(v,f); vswprintf(b,400,s.c_str(),v); va_end(v); for(wchar_t *p=b;*p;p++) said+=(char)*p; said+='\n'; }
static bool there=true; HANDLE LoadLibraryW(const wchar_t *n) { return std::wstring(n)==L"btapi4.dll" && !there ? 0 : (HANDLE)1; }
// The chip: a register is chosen and then read or written
static unsigned char reg; static Bytes asked; static BOOL ctl(HANDLE,DWORD,void *p,DWORD,void*,DWORD,DWORD*,void*) { reg=*(unsigned char*)p; return 1; }
HANDLE CreateFileW(const wchar_t *n,DWORD,DWORD,void*,DWORD,DWORD,HANDLE) { assert(std::wstring(n)==L"IPD1:"); return (HANDLE)5; }
BOOL ReadFile(HANDLE,void *to,DWORD n,DWORD *g,void*) { auto *b=(unsigned char*)to; memset(b,0,n); if(reg==0x30) { b[0]=3; b[1]=0x8c; } if(reg==0x31) memset(b,0x30,n); if(reg==0x11) b[1]=128; if(reg==0x12) memset(b,0x77,n); *g=n; return 1; }
BOOL WriteFile(HANDLE,const void *p,DWORD n,DWORD *g,void*) { if(reg==0x20) asked.assign((const unsigned char*)p+2,(const unsigned char*)p+n); *g=n; return 1; }
// The library
static int (*cb)(const unsigned char*); static int started,users,services,records,fails; static bool line; static unsigned credits,chan; static Bytes heard;
static void event(int kind,unsigned which,const Bytes &d={}) { unsigned char e[0x20]={}; e[0]=(unsigned char)kind; unsigned o=blue::Ours+which; memcpy(e+8,&o,4); unsigned short n=(unsigned short)d.size(); memcpy(e+0x10,&n,2); const unsigned char *p=d.data(); memcpy(e+0x14,&p,sizeof p); cb(e); }
static int f_start() { if(fails) { --fails; return 1; } ++started; return 0; } static int f_clean() { assert(!users && !services); --started; return 0; }
static int f_user(int (*f)(const unsigned char*),unsigned *u) { cb=f; ++users; *u=0x51; return 0; } static int f_unuser(unsigned u) { assert(u==0x51 && !services); --users; return 0; }
static int f_chan(unsigned u,unsigned most,unsigned z,unsigned ours,unsigned *s,unsigned *c,unsigned sec,unsigned cr) { assert(u==0x51 && most==0x7db && !z && sec==0x12 && cr==7 && !*s); *s=9+ours-blue::Ours; *c=0x1c+ours-blue::Ours; ++services; return 0; }
static int f_end(unsigned u,unsigned s) { assert(u==0x51 && (s==9 || s==10)); --services; return 0; }
static int f_rec(unsigned k,unsigned z,unsigned s,const unsigned char *n,const wchar_t *name,const wchar_t*,const wchar_t*,unsigned,unsigned *r) { assert(k==0x12 && !z && *name && (s==9 ? n[15]==0xff && n[4]==0xde : n[0]==0xec)); ++records; *r=1; return 0; }
static int f_acc(unsigned c) { chan=c; line=true; return 2; } static int f_rej(unsigned) { return 0; } static int f_close(unsigned c) { assert(c==chan); line=false; return 0; }
static unsigned largest=2000,room=1u<<30,turn_; static int f_send(unsigned c,const unsigned char *p,unsigned n,unsigned) { assert(c==chan && line && n && n<=0x7db); static unsigned used; if(turn_!=clock_) { turn_=clock_; used=0; } if(n>largest || used+n>room) return 18; used+=n; heard.insert(heard.end(),p,p+n); return 2; }
static int f_cred(unsigned,unsigned n) { credits+=n; return 0; } static int f_by(unsigned) { return 1; }
void *GetProcAddressW(HANDLE,const wchar_t *n) { const std::pair<std::wstring,void*> f[]={{L"DeviceIoControl",(void*)ctl},{L"BT_Startup",(void*)f_start},{L"BT_Cleanup",(void*)f_clean},{L"BTRF_RegisterUser",(void*)f_user},{L"BTRF_DeregisterUser",(void*)f_unuser},{L"BTRF_RegisterServerChannelEx",(void*)f_chan},{L"BTRF_DeregisterService",(void*)f_end},{L"BTRF_AddServiceRecord",(void*)f_rec},{L"BTRF_AcceptChannel",(void*)f_acc},{L"BTRF_RejectChannel",(void*)f_rej},{L"BTRF_CloseChannel",(void*)f_close},{L"BTRF_SendData",(void*)f_send},{L"BTRF_AdvanceCredit",(void*)f_cred},{L"BTRF_CreditFlowEnabled",(void*)f_by}}; for(auto &x:f) if(x.first==n) return x.second; assert(!"a name"); return 0; }
// The phone, written from the packets of LIVI
static unsigned char mine,theirs; static int story,refuse; static unsigned stage,visits; static Bytes texts; static bool marked,synced; static std::vector<unsigned> got; static unsigned receipts;
static unsigned char sum(const unsigned char *p,size_t n) { unsigned char s=0; while(n--) s=(unsigned char)(s-*p++); return s; }
static Bytes pack(unsigned control,unsigned session,const Bytes &d) { const size_t n=d.size() ? d.size()+10 : 9; Bytes b={0xff,0x5a,(unsigned char)(n>>8),(unsigned char)n,(unsigned char)control,mine,theirs,(unsigned char)session}; b.push_back(sum(b.data(),8)); if(d.size()) { b.insert(b.end(),d.begin(),d.end()); b.push_back(sum(d.data(),d.size())); } return b; }
static void give(const Bytes &b,size_t piece=7) { for(size_t i=0;i<b.size();i+=piece) event(5,0,Bytes(b.begin()+i,b.begin()+std::min(b.size(),i+piece))); }
static void say(unsigned id,const Bytes &d={}) { Bytes b={0x40,0x40,0,(unsigned char)(6+d.size()),(unsigned char)(id>>8),(unsigned char)id}; b.insert(b.end(),d.begin(),d.end()); ++mine; give(pack(0x40,10,b),200); }
static bool has(const Bytes &b,unsigned id) { for(size_t i=6;i+4<=b.size();) { const unsigned n=b[i]<<8|b[i+1]; assert(n>=4 && i+n<=b.size()); if((unsigned)(b[i+2]<<8|b[i+3])==id) return true; i+=n; } return false; }
static void answer(const Bytes &b) {
    const unsigned id=b[4]<<8|b[5]; got.push_back(id);
    if(id==0x1d01) { assert(has(b,17) && has(b,0) && has(b,13)); if(refuse) { assert(has(b,24)==(std::count(got.begin(),got.end(),0x1d01u)==1)); --refuse; say(0x1d03,{0,4,0,24}); return; } say(0x1d02); say(0xaa00); }
    if(id==0xaa01) { assert(b.size()==6+4+908 && b[10]==0x30); Bytes q={0,24,0,0}; for(int i=0;i<20;i++) q.push_back((unsigned char)(i+1)); say(0xaa02,q); }
    if(id==0xaa03) { assert(b.size()==6+4+128 && b[10]==0x77 && asked.size()==20 && asked[19]==20); say(0xaa05); if(story!=3) say(0x4300,{0,5,0,0,1}); }
}
static void phone() {
    if(!started || story==2) return;
    if(!line) { if(stage) { stage=0; } if(visits<2 && clock_%1000<60) { ++visits; stage=1; mine=40; theirs=0; marked=synced=false; heard.clear(); texts.clear(); event(1,0); event(2,0); } return; }
    if(story==4 && visits==1 && marked) { line=false; event(4,0); stage=0; return; }       // it goes away in the middle and comes again
    const unsigned char M[]={0xff,0x55,2,0,0xee,0x10};
    while(heard.size()) {
        if(heard.size()<9 && !(heard.size()>=6 && heard[1]==0x55)) break;
        if(!marked) { assert(heard.size()>=6 && !memcmp(heard.data(),M,6)); heard.erase(heard.begin(),heard.begin()+6); marked=true; give(Bytes(M,M+6),2); continue; }
        if(heard.size()>=6 && !memcmp(heard.data(),M,6)) { heard.erase(heard.begin(),heard.begin()+6); continue; }
        assert(heard.size()>=9 && heard[0]==0xff && heard[1]==0x5a && !sum(heard.data(),9)); const size_t n=heard[2]<<8|heard[3]; if(heard.size()<n) break; assert((n==9 || !sum(&heard[9],n-9)));
        Bytes p(heard.begin(),heard.begin()+n); heard.erase(heard.begin(),heard.begin()+n);
        if(p[4]==0x80) { theirs=p[5]; if(!synced) { synced=true; give(pack(0xc0,0,{1,4,8,0,5,220,0,100,5,2,10,0,2})); say(0x1d00); } continue; }
        if(n==9) { ++receipts; continue; }
        assert(p[4]==0x40 && p[7]==10 && (unsigned char)(theirs+1)==p[5]); theirs=p[5]; texts.insert(texts.end(),p.begin()+9,p.end()-1); give(pack(0x40,0,{}));
        while(texts.size()>=6) { const size_t k=texts[2]<<8|texts[3]; if(texts.size()<k) break; Bytes t(texts.begin(),texts.begin()+k); texts.erase(texts.begin(),texts.begin()+k); answer(t); }
    }
}
static unsigned go(int s,int r=0,int f=0) {
    using namespace blue; story=s; refuse=r; fails=f; visits=0; stage=0; line=false; best=code=doneAt=0; in=out=lost=0; up=open_=false; got.clear(); records=0; asked.clear();
    const unsigned began=clock_; unsigned told=0; run([&]{ return s==5 && clock_-began>2000; },[&]{ ++told; }); assert(told && !started && !users && !services && !up); return clock_-began;
}
int main() {
    using namespace blue;
    unsigned t=go(1); assert(best==Wanted && t<20000 && t>3000 && records==2 && credits && receipts && !lost && got==(std::vector<unsigned>{0x1d01,0xaa01,0xaa03}));
    for(unsigned l:{667u,255u,127u,30u}) for(unsigned r:{1u<<30,150u,31u}) { largest=l; room=r; t=go(1); assert(best==Wanted && t<40000); } largest=2000; room=1u<<30;     // small frames, a line that is full
    go(1,1); assert(best==Wanted && got[1]==0x1d01 && said.find("refuses way 0, fields 1000000")!=said.npos);     // the second way
    go(1,2); assert(best==Answers);
    t=go(2); assert(best==Waiting && t>=Limit && t<Limit+1000);          // nobody comes
    t=go(3); assert(best==Trusted && t>45000 && t<60000);                          // it does not want CarPlay
    go(4); assert(best==Wanted && visits==2 && records==2);
    t=go(5); assert(t<4000 && best>=Waiting);                            // stopped
    go(1,0,2); assert(best==Wanted);                                     // busy at first
    go(1,0,99); assert(best==Starting && code==1); there=false; go(1); assert(best==Starting && code==126);
    puts(said.substr(0,3000).c_str()); puts("OK");
}
