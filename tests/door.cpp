// When the second tile opens the app
#include "../src/door.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main() {
    using namespace door;
    for(unsigned t:{1000u,0xffffff00u}) {                 // the clock may pass zero
        Door d; d.show(true,false,t); assert(!d.step(t+100)); assert(d.step(t+300)); assert(!d.step(t+320)); d.touch(t+400); assert(!d.step(t+400));
        d.show(true,false,t+500); assert(!d.step(t+900));  // the same place again: a swipe
        assert(!d.step(t+6300) && d.say==Touch); assert(!d.step(t+90000));
        d.touch(t+90000); assert(d.say==Opening && d.step(t+90000)); d.failed(Refused); assert(!d.step(t+99999) && d.say==Refused);
        d.show(false,false,t); d.touch(t); assert(!d.step(t+9000)); d.show(true,false,t); assert(d.step(t+300));
        Door c; c.show(true,true,t); assert(c.say==Touch && !c.step(t+9000)); c.touch(t+9000); assert(c.step(t+9000));
        c.show(false,true,t); c.show(true,true,t); assert(c.step(t+300));   // later the user opens it
        Door q; q.show(true,false,t); q.show(false,false,t+100); assert(!q.step(t+300)); // gone before it was due
    }
    puts("OK");
}
