/* Host-only test for exact JSON and the BMP generated for Qt. */
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cstdlib>
#include <filesystem>
#define DIAG_HOST
#include "diagnostics.h"
using HANDLE=FILE*; using DWORD=unsigned long;
#define INVALID_HANDLE_VALUE nullptr
#define GENERIC_WRITE 0
#define CREATE_ALWAYS 0
#define FILE_ATTRIBUTE_NORMAL 0
static int wsprintfW(wchar_t *out,const wchar_t *,const wchar_t *base,unsigned n) { return swprintf(out,320,L"%lsdata/report-%u.bmp",base,n); }
static HANDLE CreateFileW(const wchar_t *p,int,int,int,int,int,int) { char path[512]; wcstombs(path,p,sizeof path);return fopen(path,"wb"); }
static bool WriteFile(HANDLE f,const void *p,DWORD n,DWORD *got,int) { *got=fwrite(p,1,n,f);return *got==n; }
static bool FlushFileBuffers(HANDLE f) { return fflush(f)==0; }
static void CloseHandle(HANDLE f) { fclose(f); }
static void DeleteFileW(const wchar_t *p) { char path[512];wcstombs(path,p,sizeof path);remove(path); }
#include "report.h"
int main(int argc,char **argv) {
    std::filesystem::path base=argc>1?argv[1]:"/tmp/sensus-wireless/";
    std::filesystem::create_directories(base/"data");
    auto w=base.wstring()+L"/";
    assert(!report::json(0));
    diag::Snapshot s={}; s.adapters=1;s.internalAdapters=1;s.routes=11;s.defaults=1;s.interfaces=2;
    diag::adapterDetailCount=1;diag::adapterDetails[0]={2,0xc61205,24,2,0xc61205};
    diag::routeDetailCount=11;
    for(unsigned i=0;i<11;i++)diag::routeDetails[i]={2,0xc61205+i,24,2,0xc61205,1,1,3};
    report::capture(1,s);
    s.routes=10;s.defaults=0;diag::routeDetailCount=10;
    report::capture(2,s);
    assert(report::json(0));assert(strstr(report::data,"\"baseline\":{"));assert(strstr(report::data,"\"hotspot\":{"));
    assert(strstr(report::data,"\"counts\":[1,0,1,11,1,0,2,0,0]"));
    assert(strstr(report::data,"\"counts\":[1,0,1,10,0,0,2,0,0]"));
    assert(!strstr(report::data,"198.18.5."));
    assert(report::image(w.c_str(),0,1)>0);
    FILE *f=fopen((base/"data/report.json").c_str(),"wb");assert(f);fputs(report::data,f);fclose(f);
    assert(report::image(w.c_str(),1,2)>0);assert(strstr(report::data,"\"hotspot\":null"));
    assert(report::image(w.c_str(),2,3)>0);assert(strstr(report::data,"\"baseline\":null"));
    probe::Result r={2,0,0xac140a,18,2,1,1,1,1,1,1,4,0,12,1};
    assert(probe::target(2)&&probe::target(14)&&!probe::target(1)&&!probe::target(15));
    assert(probe::guest(0xac140a05)&&!probe::guest(0xc6122201));
    assert(probe::headerComplete("GET / HTTP/1.0\r\n\r\n",18));
    assert(probe::marker("HTTP/1.0 200 OK\r\nSENSUS MAC OK",30));
    assert(!probe::marker("not a result",12));
    probe::record(r);assert(report::image(w.c_str(),3,2)>0);assert(strstr(report::data,"\"v\":3,\"tests\""));
    assert(strstr(report::data,"18,2,1,1,1,1,1,1,4,0,12"));
    FILE *g=fopen((base/"data/tests.json").c_str(),"wb");assert(g);fputs(report::data,g);fclose(g);
    hardware::inventory.valid=true;hardware::inventory.f[0]={3,1,12,12,2,1};hardware::inventory.driverCount=5;hardware::inventory.hints[0]=1;hardware::capture(2,s);
    assert(report::image(w.c_str(),4,2)>0);assert(strstr(report::data,"\"v\":4,\"hw\":"));assert(strstr(report::data,"[3,1,12,12,2,1]"));
    FILE *h=fopen((base/"data/hardware.json").c_str(),"wb");assert(h);fputs(report::data,h);fclose(h);
    experiment::Result x={};x.mode=1;x.reason=2;x.elapsed=180;x.privatePrefix=0xac140a;x.bt=8;x.port=52300;
    experiment::record(x);x.mode=2;x.live=1;experiment::record(x);
    assert(report::image(w.c_str(),5,4)>0);assert(strstr(report::data,"\"v\":5"));assert(strstr(report::data,"52300"));
    FILE *j=fopen((base/"data/prototype.json").c_str(),"wb");assert(j);fputs(report::data,j);fclose(j);
    std::filesystem::copy_file(base/"data/report-0.bmp",base/"data/prototype.bmp",std::filesystem::copy_options::overwrite_existing);
    // Re-create combined report for decode check.
    assert(report::image(w.c_str(),0,1)>0);
}
