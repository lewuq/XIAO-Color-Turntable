#include "../STEP/src/rest.h"
#include <cassert>
#include <cstdio>
int main(){
 PaperRest r;
 assert(!r.advance(0,0,true,false,true)); // White on startup
 assert(r.advance(50,0,true,true,true));
 assert(r.advance(5049,640,true,false,true));
 assert(!r.advance(5050,640,true,false,true)); // 12 RPM
 assert(!r.advance(5051,640,true,false,true));
 assert(r.advance(5100,640,true,true,true));
 assert(r.advance(7600,640,true,false,true));
 assert(r.advance(7700,640,true,true,true)); // next color resets travel
 assert(r.advance(10200,640,true,false,true));
 assert(!r.advance(15200,320,true,false,true)); // speed halved
 assert(r.advance(15300,640,true,true,true));
 assert(!r.advance(15400,640,false,false,true)); // STOP, fault, timeout or OTA
 assert(!r.advance(15500,640,true,false,true));
 assert(r.advance(15600,640,true,true,true));
 assert(!r.advance(15700,640,true,false,false)); // dark/overexposed
 assert(r.advance(0xffffff00,640,true,true,true));
 assert(r.advance(0x10,640,true,false,true));
 assert(!r.advance(5000,640,true,false,true));
 puts("PASS: silent travel, one-turn limit, resume, speed, stop, rollover");
}
