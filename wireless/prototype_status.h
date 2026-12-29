/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
namespace experiment {
using U=unsigned;
enum { Limit=180000, Lease=5000, Grace=10000, Magic=0x53575035u };
struct State { U magic,started,uiBeat,mode,receiver,receiverError,bt,btError,apMode,apKnown,apChanged,apError,address,iface,routes,hotspotRoutes,port,syn,established,bonjour,bonjourError,discovered; };
// Only these values (no full IP, phone identity or credentials) leave the app in its QR.
struct Result { U mode,reason,elapsed,receiver,receiverError,bt,btError,apMode,apKnown,apChanged,apError,privatePrefix,routes,hotspotRoutes,port,syn,established,bonjour,bonjourError,discovered,joined,paired,verified,chip,session,live,events,main,map,broken,launchError,forced; };
static Result history[4];static U count;
static void record(const Result&r){if(count==4){for(U i=1;i<4;i++)history[i-1]=history[i];--count;}history[count++]=r;}
static bool privateIp(U ip){return (ip>>24)==10||(ip>>16)==0xc0a8||(ip>>20)==0xac1;}
static bool expired(U now,U start,U beat){return now-start>=Limit||!beat||(int)(now-beat)>=(int)Lease;}
}
