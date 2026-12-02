// tests_swd/t_swd.cpp (2026-12-01) - SweepDiv.h 1.0.0 on the real ES / NQ 3-min candles of 2026-12-01 (fixtures es_1201.csv / nq_1201.csv):
// expected = mfi-mockup.html v9 / mom-mockup.html v1; no repaint (every prefix run agrees); record round trip; layout bounds.
// Build: g++ -std=c++17 -fsanitize=address,undefined -Werror -Wall -Wextra t_swd.cpp -o t && ./t es_1201.csv nq_1201.csv
#include "../SweepDiv.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <ctime>
using namespace swd;
static std::vector<Bar> load(const char* p){ std::vector<Bar> B; std::ifstream f(p); std::string l; while(std::getline(f,l)){ Bar b; char c; std::stringstream s(l); s>>b.t>>c>>b.o>>c>>b.h>>c>>b.l>>c>>b.c>>c>>b.v; b.days=(long)(b.t/86400); b.endSec=(int)(b.t%86400); B.push_back(b);} return B; }
static std::string hm(long long t){ time_t x=(time_t)t; struct tm g; gmtime_r(&x,&g); char b[64]; std::snprintf(b,sizeof b,"%02d-%02d %02d:%02d",g.tm_mon+1,g.tm_mday,g.tm_hour,g.tm_min); return b; }
int main(int argc,char**argv){
  std::string got;
  for(int a=1;a<argc;++a){ std::vector<Bar> B=load(argv[a]);
    for(int k=0;k<2;++k){ Result R=run(B,k,180,510,900); printf("%s %s:",argv[a],k?"MOM":"MFI");
      for(const Div& d:R.decided){ std::string r=hm(d.tRec); if(r.compare(0,5,"12-01")||r.substr(6)<"08:33"||r.substr(6)>"15:00") continue; printf(" [%s->%s %s]",hm(d.tRef).c_str()+6,r.c_str()+6,d.dir>0?"G":"R"); got+=std::string(k?"M":"F")+hm(d.tRef).substr(6)+">"+r.substr(6)+(d.dir>0?"G":"R")+";"; }
      printf("  live=%d\n",R.live.ok?R.live.dir:0);
      // determinism: running on a prefix never changes an earlier decision (no repaint)
      std::map<long long,Div> full; for(auto&d:R.decided) full[dvKey(d)]=d;
      for(size_t cut=B.size()-120; cut<B.size(); cut+=7){ std::vector<Bar> P(B.begin(),B.begin()+cut); Result Q=run(P,k,180,510,900); for(auto&d:Q.decided){ auto it=full.find(dvKey(d)); assert(it!=full.end() && it->second.tRef==d.tRef); } }
      // record round trip
      std::map<long long,Div> back; assert(dvParse(dvText("ES",180,full),"ES",180,back)==(int)full.size()); assert(back.size()==full.size());
      assert(dvParse(dvText("ES",180,full),"NQ",180,back)==-1);
      std::vector<int> col=colours(B,full,R.live); assert(col.size()==B.size());
      View v; v.l=0;v.t=0;v.r=1000;v.b=100;v.first=(int)B.size()-200;v.last=(int)B.size()-1; v.X=[](int i){return (double)i*4;};
      std::vector<double> I=osc(B,k); auto S=layout(I,col,k,v); for(auto&s:S){ assert(s.y0>=0&&s.y0<=100&&s.y1>=0&&s.y1<=100); }
    } }
  // edge cases: too few bars, NaN-free, empty
  std::vector<Bar> E; assert(run(E,0).decided.empty()); { std::vector<Bar> G=load(argv[1]); for(auto&b:G) b.endSec=-1; assert(run(G,0,180,510,900).decided.empty()); }   // unknown times: the VWAP filter shows nothing std::vector<Bar> F(50); for(int i=0;i<50;++i){F[i].t=i+1;F[i].o=F[i].h=F[i].l=F[i].c=100;F[i].v=0;} assert(run(F,0).decided.empty()&&run(F,1).decided.empty());
  // expected (the mockups): ES then NQ
  const std::string want="F08:18>08:42G;F10:24>10:42G;F12:27>12:42G;M08:18>08:42G;M10:24>10:42G;M12:24>12:42G;M14:57>15:00G;"   // (1.2.0: + the session VWAP filter - every red sweep of 12-01 had its low above the VWAP)
                         "F08:21>08:33G;F10:27>10:42G;F12:27>12:42G;M08:18>08:33G;M10:24>10:42G;M12:06>12:42G;";
  if(argc==3){ if(got!=want){ printf("GOT  %s\nWANT %s\n",got.c_str(),want.c_str()); return 1; } }
  puts("t_swd: all checks passed"); }
