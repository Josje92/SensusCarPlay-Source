#pragma once
// When CarPlay is chosen in the list on the driver display, the radio puts its own CarPlay into the fourth tile and ends
// the app that was there: ours, and with its window the sound. The phone and the map stay, they are the receiver's.
// Here the radio is asked to open the app again, as Homebrew does it for "Start with car" (SPAppstore, core/platform).
// Only after such a choice: a window that the driver has closed stays closed.
namespace reopen {
enum : unsigned { Settled=2000, Silent=1000, Patience=8000, Tries=2 };      // ms: the radio's change of tiles; no sign of the window; for one opening
static int (*activate)(void*,int); static void *(*text)(void*,const wchar_t*);
static volatile unsigned chosen;                          // when, 0 never (wheel.h)
static unsigned began,asked,tries,again;                  // again: when the tiles are to hear anew what plays
static bool looked;
static bool library() {
    HANDLE i=LoadLibraryW(L"IPILib.dll"),s=LoadLibraryW(L"NStandardLib.dll");
    void *a=i ? (void*)GetProcAddressW(i,L"?RequestActivateQtApplication@IPI_QtArbiter@@SA?AW4IPI_RESULT@@VNString@@H@Z") : 0,*t=s ? (void*)GetProcAddressW(s,L"??0NString@@QAA@PB_W@Z") : 0;
    memcpy(&activate,&a,sizeof a); memcpy(&text,&t,sizeof t);
    if(!a || !t) ihu_log(L"[reopen] the radio cannot open apps");
    return a && t;
}
static void open() {
    alignas(8) static unsigned id[16];                    // an object of the radio's, which it takes apart itself
    const unsigned t=GetTickCount();
    text(id,L"0x000000e9");
    const int e=activate(id,0);
    ihu_log(L"[reopen] the radio has closed our window and is asked to open it, time %u: %d (0 is good), %u ms",tries,e,GetTickCount()-t);
}
// window: the last sign of the app's window. True once when the tiles are to be told again
static bool step(unsigned window) {
    const unsigned t=GetTickCount(),c=chosen;
    if(c && c!=began) { began=c; asked=tries=0; again=(c+3000)|1; }
    if(began && (int)(t-began)>=(int)Settled) {
        const bool there=window && (int)(t-window)<(int)Silent;
        if(there) {
            if(asked) { ihu_log(L"[reopen] our window is back after %u ms",t-asked); again=(t+2000)|1; asked=0; began=0; chosen=0; }
            else if((int)(t-began)>(int)Patience) { began=0; chosen=0; }      // it was never closed
        } else if(!asked || (int)(t-asked)>(int)Patience) {
            if(!looked) { looked=true; library(); }
            if(!activate || !text || tries>=Tries) { if(tries) ihu_log(L"[reopen] our window does not come back"); began=0; chosen=0; }
            else { ++tries; open(); asked=GetTickCount()|1; }
        }
    }
    if(again && (int)(t-again)>=0) { again=0; return true; }
    return false;
}
}
