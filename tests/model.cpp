#include "../shared/model.h"
#include <cassert>
#include <cstdio>
int main(){
 assert(measuredTenths(4.8f,100)==80 && measuredTenths(-19.8f,100)==330 && measuredTenths(0,0)==0); Settings s; assert(valid(s));
 int cases[][3]={{230,15,18},{245,114,9},{240,238,20},{5,202,18},{4,176,170},{7,17,250},{131,6,239},{210,205,217},{0,0,0}};
 for(int i=0;i<9;i++){
  Reading v; v.clear=900;for(int j=0;j<3;j++)v.raw[j]=cases[i][j];
  classify(v,s);assert(v.band==(i<7?i:-1));
  v.clear=1;classify(v,s);assert(v.band==-1);
  v.clear=20480;classify(v,s);assert(v.band==-1);
 }
 Reading a,b;a.clear=b.clear=900;
 a.raw[0]=b.raw[0]=200;a.raw[1]=a.raw[2]=45;b.raw[1]=b.raw[2]=120;
 classify(a,s);classify(b,s);assert(a.band==b.band&&a.depth>b.depth);
 Gate g;g.feed(3);assert(g.active==-1);g.feed(3);assert(g.active==3);
 g.feed(-1);g.feed(-1);assert(g.active==3);g.feed(-1);assert(g.active==-1);
 assert(fresh(549,0)&&!fresh(550,0)&&fresh(1,0xfffffff0));
 s.notes[6]=7;assert(!valid(s));s=Settings{};s.white[1]=0;assert(!valid(s));
 puts("PASS: seven bands, neutral/dark/saturation, depth, debounce, timeout/wrap, invalid settings");
}
