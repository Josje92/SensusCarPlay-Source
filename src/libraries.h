#pragma once
// The button "Get DiPO libraries": copies what the radio's own CarPlay is made of to the driver's stick, beside
// the window's work. Nothing is started and nothing in the radio is changed.
#include "programs.h"
namespace libraries {
enum { None, Working, Done, NoStick, Failed };
static unsigned state,finished;
static DWORD __stdcall work(void*) {
    programs::libraries(stick::folder,[]{});
    __atomic_store_n(&finished,1,__ATOMIC_RELEASE);
    return 0;
}
static void start(const wchar_t *base) {
    if(state==Working) return;
    const unsigned found=stick::run(base);
    if(!stick::folder[0]) { state=found==2 ? NoStick : Failed; return; }
    finished=0; programs::parted=programs::partsDone=programs::kept=0;
    HANDLE h=CreateThread(0,0,work,0,0,0);
    if(h) { CloseHandle(h); state=Working; } else { ihu_log(L"[programs] no thread, error %u",GetLastError()); state=Failed; }
}
// Called by the window's clock. True once, when the copying has ended.
static bool ended(const wchar_t *base) {
    if(state!=Working || !__atomic_load_n(&finished,__ATOMIC_ACQUIRE)) return false;
    // All but the program itself, or it is said how many are missing
    state=programs::kept ? Done : Failed;
    stick::run(base);                                     // the report names what was copied
    return true;
}
}
