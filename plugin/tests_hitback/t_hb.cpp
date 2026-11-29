#include "../HitBack.h"
#include <cassert>
#include <cstdio>
int main() {
  long long k,b,s; assert(hbk::parse("1795766000|163|0",k,b,s) && k==1795766000 && b==163 && s==0);
  assert(!hbk::parse("",k,b,s)); assert(!hbk::parse("1|2",k,b,s)); assert(!hbk::parse("1|2|3|4",k,b,s)); assert(!hbk::parse("a|2|3",k,b,s)); assert(!hbk::parse("0|2|3",k,b,s)); assert(!hbk::parse("1|-2|3",k,b,s));
  assert(!hbk::parse("1|99999999|3",k,b,s));
  long long bad=0; size_t n=0; hbk::Store m=hbk::load("5|1|2\r\nbad\n6|3|4\n\n5|9|9\n",&bad,&n); assert(m.size()==2 && m[5].first==9 && bad==1 && n==4);
  assert(hbk::load(hbk::dump(m))==m);
  { std::string t; for (int i=1;i<=7000;++i) t+=hbk::line(i,1,0); hbk::Store q=hbk::load(t); assert(q.size()==hbk::KEEP && q.begin()->first==1001); }
  // ratio: ES 11-02 2:57 candle: net +4251 vs ~250 normal -> 17x
  std::vector<long long> nets(15,250); std::vector<char> have(15,1); nets[14]=4251; for(int i=0;i<14;++i) nets[i]=(i%2? 250:-250);
  hbk::Bar x=hbk::bar(nets,have,14,56); assert(x.ok && x.net==4251 && std::fabs(x.x-17.004)<0.01);
  // floor: quiet stretch -> normal = the big size
  std::vector<long long> q(15,0); q[14]=112; hbk::Bar y=hbk::bar(q,have,14,56); assert(std::fabs(y.x-2.0)<1e-9);
  // missing candles skipped, uncounted candle -> no bar
  std::vector<char> h2(15,0); h2[14]=1; h2[3]=1; std::vector<long long> n2(15,0); n2[3]=-300; n2[14]=600; hbk::Bar z=hbk::bar(n2,h2,14,56); assert(z.ok && std::fabs(z.x-2.0)<1e-9);
  assert(!hbk::bar(n2,h2,5,56).ok); assert(!hbk::bar(n2,h2,-1,56).ok); assert(!hbk::bar(n2,h2,99,56).ok);
  std::printf("t_hb OK\n"); return 0;
}
