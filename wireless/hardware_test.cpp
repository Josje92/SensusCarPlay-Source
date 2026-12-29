/* Portable adversarial parser tests for the read-only capability survey. */
#include <cassert>
#include <cstring>
#include <vector>
#define DIAG_HOST
#include "diagnostics.h"
#include "hardware.h"
static bool read(void *ctx,unsigned p,void *b,unsigned n){auto &v=*(std::vector<unsigned char>*)ctx;if(p>v.size()||n>v.size()-p)return false;memcpy(b,v.data()+p,n);return true;}
static void put(std::vector<unsigned char>&v,unsigned p,unsigned x,unsigned n=4){for(unsigned i=0;i<n;i++)v[p+i]=x>>(8*i);}
int main(){using namespace hardware;
 assert(classify(L"WLAN NDIS",9)==(Wifi|Ndis));assert(classify(L"bthpan",6)==(Bluetooth|Pan));assert(!classify(L"serial",6));
 assert(exportBit("WlanHostedNetworkStartUsing",28)==(1u<<11));assert(exportBit("WlanHostedNetworkStartUsingX",29)==0);
 std::vector<unsigned char> pe(1024);pe[0]='M';pe[1]='Z';put(pe,60,64);put(pe,64,0x4550);put(pe,70,1,2);put(pe,84,224,2);
 const unsigned opt=88,sec=312;put(pe,opt,0x10b,2);put(pe,opt+60,512);put(pe,opt+92,16);put(pe,opt+96,0x1000);put(pe,opt+100,200);put(pe,sec+12,0x1000);put(pe,sec+16,512);put(pe,sec+20,512);
 put(pe,512+24,2);put(pe,512+32,0x1040);put(pe,576,0x1080);put(pe,580,0x10b0);memcpy(pe.data()+640,"WlanHostedNetworkStartUsing",28);memcpy(pe.data()+688,"NotInAllowlist",15);
 auto r=inspect(&pe,read,pe.size());assert(r.state==3&&r.bits==(1u<<11)&&r.scanned==2&&r.total==2);
 put(pe,580,0xffffffff);r=inspect(&pe,read,pe.size());assert(r.state==4&&r.scanned==1);
 put(pe,60,0xffffffff);assert(inspect(&pe,read,pe.size()).state==2);
 for(unsigned size=0;size<512;size++)assert(inspect(&pe,read,size).state==2);
 diag::Snapshot s={};s.routes=18;s.hotspotRoutes=2;capture(2,s);assert(network[2].valid&&network[2].routes==18&&network[2].hotspotRoutes==2&&!network[0].valid);
}
