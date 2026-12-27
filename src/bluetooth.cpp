// SensusCarPlayBluetooth.exe: the test of bluetooth.h, as a program of its own, so that neither a
// crash nor what it does to the car's Bluetooth outlives it or touches the receiver. Started by the app.
#include <ihu/ihu.h>
static unsigned begun;
#define ihu_log(text,...) ihu_log(L"%u " text,GetTickCount()-begun,##__VA_ARGS__)
#include "shared.h"
#include "bluetooth.h"
extern "C" int ihu_main(void) {
    static wchar_t base[260],file[320];
    int n=(int)GetModuleFileNameW(0,base,260);
    for(int level=0;level<2;level++) { if(level) n--; while(n>0 && base[n-1]!=L'\\') n--; }
    base[n]=0;
    SetLastError(0);
    CreateMutexW(0,FALSE,L"SensusCarPlayBluetoothRun");
    if(GetLastError()==183) return 1;
    check::path(file,base,L"bluetooth.txt");
    DeleteFileW(file);
    ihu_log_to_file(file);
    begun=GetTickCount();
    ihu_log(L"[bluetooth] SensusCarPlay 0.10.0");
    if(!shared::open()) return 2;
    auto &b=shared::area->blue;
    blue::run([&]{ return b.stop!=0; },[&]{ b.step=blue::best; b.error=blue::code; b.beat=GetTickCount()-begun+1; });
    b.step=blue::best; b.error=blue::code;
    __atomic_store_n(&b.done,1u,__ATOMIC_RELEASE);
    return 0;
}
