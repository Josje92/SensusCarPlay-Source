#define DIAG_HOST
#include "diagnostics.h"
#include <cassert>
int main() {
    unsigned ip=0;
    assert(diag::parse("192.168.55.4",ip) && diag::category(ip)==1);
    assert(diag::parse("198.18.2.3",ip) && diag::category(ip)==2);
    assert(diag::parse("172.16.0.1",ip) && diag::category(ip)==3);
    assert(diag::parse("0.0.0.0",ip) && diag::category(ip)==0);
    assert(!diag::parse("192.168.55.999",ip));
    assert(!diag::parse("1.2.3",ip)); assert(!diag::parse("1.2.3.4x",ip));
    assert(diag::prefix(0xffffff00)==24); assert(diag::prefix(0)==0);
    assert(diag::swap(0x040037c0)==0xc0370004);
}
