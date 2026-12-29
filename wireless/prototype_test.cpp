#include <cassert>
#include "prototype_status.h"
int main(){
 using namespace experiment;
 assert(privateIp(0x0a000001)&&privateIp(0xc0a83701)&&privateIp(0xac1fffff));
 assert(!privateIp(0xc6122201)&&!privateIp(0x7f000001)&&!privateIp(0xac200001)&&!privateIp(0));
 assert(!expired(1000,500,999));assert(expired(6000,500,1000));assert(expired(180500,500,180499));
 assert(!expired(5,0xfffffff0u,0xfffffffeu));assert(!expired(5,1,6));assert(expired(5,1,0));
 for(U i=0;i<6;i++){Result r={};r.mode=i;record(r);}
 assert(count==4&&history[0].mode==2&&history[3].mode==5);
}
