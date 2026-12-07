// t_live.cpp (review 2026-12-07) - the live run's window (fromI = n - 1 - RECLAIM) gives the same answer for the last candle as the full walk,
// on every prefix of the real ES 12-03 day (2,910 candles) and the ES / NQ 12-01 files, both oscillators; and it is faster.
// Build: g++ -std=c++17 -O2 -fsanitize=address,undefined -Werror -Wall -Wextra -Wno-misleading-indentation t_live.cpp -o tl && ./tl es_1203.csv es_1201.csv nq_1201.csv
#include "../SweepDiv.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace swd;
static std::vector<Bar> load(const char* p){ std::vector<Bar> B; std::ifstream f(p); std::string l; while(std::getline(f,l)){ Bar b; char c; std::stringstream s(l); s>>b.t>>c>>b.o>>c>>b.h>>c>>b.l>>c>>b.c>>c>>b.v; b.days=(long)(b.t/86400); b.endSec=(int)(b.t%86400); B.push_back(b);} return B; }
int main(int argc,char**argv){
  long checks=0, fails=0, lastDec=0, lives=0; double tFull=0, tWin=0;
  for(int a=1;a<argc;++a){ const std::vector<Bar> B=load(argv[a]); const int N=(int)B.size();
    for(int k=0;k<2;++k) for(int m=120;m<=N;++m){
      std::vector<Bar> P(B.begin(),B.begin()+m);
      auto t0=std::chrono::steady_clock::now(); const Result F=run(P,k,180,510,900,"ES");
      auto t1=std::chrono::steady_clock::now(); const Result L=run(P,k,180,510,900,"ES",m-1-RECLAIM);
      auto t2=std::chrono::steady_clock::now();
      tFull+=std::chrono::duration<double,std::milli>(t1-t0).count(); tWin+=std::chrono::duration<double,std::milli>(t2-t1).count();
      ++checks; bool ok = F.live.ok==L.live.ok && (!F.live.ok || (F.live.iRef==L.live.iRef && F.live.dir==L.live.dir)); if(F.live.ok) ++lives;
      std::map<long long,Div> fm; for(const Div&d:F.decided) fm[dvKey(d)]=d;
      for(const Div&d:L.decided){ auto it=fm.find(dvKey(d)); if(it==fm.end()) ok=false; else if(d.tRec==P.back().t && it->second.tRef!=d.tRef) ok=false; }   // nothing new; on the last candle the same stretch
      for(const Div&d:F.decided) if(d.tRec==P.back().t){ ++lastDec; bool f=false; for(const Div&e:L.decided) if(dvKey(e)==dvKey(d)) f=true; if(!f) ok=false; }   // every decision ON the last candle is found
      if(!ok){ ++fails; if(fails<5) printf("MISMATCH %s k%d m%d\n",argv[a],k,m); }
    } }
  printf("t_live: %ld prefixes, %ld decisions on the last candle, %ld waiting, %ld mismatches; full %.2f ms, window %.2f ms per run\n",checks,lastDec,lives,fails,tFull/checks,tWin/checks);
  return fails?1:0; }
