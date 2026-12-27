#pragma once
// When the second tile opens the app. Once each time its place appears, so that nobody is held there, and by a touch.
// Not when the car has put the tile back by itself after a start.
namespace door {
enum Say { Opening, Touch, Refused, Missing };
struct Door {
    bool shown=false,first=true,asked=false;
    int say=Opening;
    unsigned at=0;                                        // when it is due, or when the wait is over
    bool due=false;
    void show(bool on,bool byCar,unsigned now) {
        if(on==shown) return;
        shown=on; due=asked=false;
        if(!on) return;
        if(first && byCar) say=Touch; else { say=Opening; due=true; at=now+300; }
        first=false;
    }
    void touch(unsigned now) { if(shown && !due && !asked) { say=Opening; due=true; at=now; } }
    // True: the app is to be asked for now
    bool step(unsigned now) {
        if(due && (int)(now-at)>=0) { due=false; asked=true; at=now+6000; return true; }
        if(asked && (int)(now-at)>=0) { asked=false; say=Touch; }
        return false;
    }
    void failed(int why) { asked=false; say=why; }
};
}
