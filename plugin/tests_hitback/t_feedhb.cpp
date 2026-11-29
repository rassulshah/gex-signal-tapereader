// OrderFlowFeed 1.20.0: Rec.hbC (1.19.0) and hbLo / hbHi - the big lots after the candle's low / high printed
#include "../OrderFlowFeed.h"
#include <cassert>
#include <cstdio>
int main() {
  off::Engine E; off::Acc a; off::Params P;
  auto ag=[&](long long id,int side,long long sz,long long t0=-1,long long lo=0,long long hi=0){ off::Aggr g; g.side=side; g.size=sz; g.nPx=1; g.t0=t0; g.lo=lo; g.hi=hi; a.aggr[id]=g; };
  ag(1,off::ASK,60); ag(2,off::ASK,55); ag(3,off::BID,100); ag(4,off::BID,56); ag(5,off::ASK,0);
  off::Rec r0=E.numbers(a,false,P); assert(!r0.hbOk && r0.hbC[0]==0 && r0.hbC[1]==0 && r0.hbLo[0]==0 && r0.hbHi[1]==0);
  E.hbThr=off::hbLotFor("ES"); assert(E.hbThr==56);
  off::Rec r=E.numbers(a,false,P); assert(r.hbOk && r.hbC[off::ASK]==60 && r.hbC[off::BID]==156);
  assert(r.hbLo[0]==0 && r.hbLo[1]==0 && r.hbHi[0]==0 && r.hbHi[1]==0);                  // no times / prices known: nothing after the extremes
  std::vector<long long> v; off::recNums(r,v); assert((int)v.size()==off::REC_NUMS);
  off::Rec back; assert(off::recFrom(v,0,back) && back.hbC[0]==0 && !back.hbOk && back.hbLo[0]==0 && back.hbHi[0]==0);
  assert(off::hbLotFor("NQ")==27 && off::hbLotFor("CL")==50 && off::hbLotFor("GC")==30 && off::hbLotFor("HG")==30 && off::hbLotFor("NG")==50 && off::hbLotFor("EU")==123 && off::hbLotFor("6E")==123 && off::hbLotFor("ZB")==0);
  // a candle: high 105 printed at second 10, low 100 printed at second 40 (by a small order), big orders before / at / after
  off::Acc c;
  auto cg=[&](long long id,int side,long long sz,long long t0,long long lo,long long hi){ off::Aggr g; g.side=side; g.size=sz; g.nPx=1; g.t0=t0; g.lo=lo; g.hi=hi; c.aggr[id]=g; };
  cg(1,off::ASK,80,5,103,104);    // big buy before the high
  cg(2,off::ASK,60,10,104,105);   // big buy that prints the high at second 10
  cg(3,off::BID,100,20,102,103);  // big sell after the high, before the low
  cg(4,off::BID,3,40,100,101);    // a small sell prints the low at second 40
  cg(5,off::BID,70,40,101,101);   // big sell in the low's second
  cg(6,off::ASK,90,50,101,102);   // big buy after the low
  cg(7,off::BID,56,39,101,102);   // big sell one second before the low
  cg(8,off::ASK,200,-1,0,0);      // no time: counted in the candle total only
  off::Rec q=E.numbers(c,false,P);
  assert(q.hbC[off::ASK]==80+60+90+200 && q.hbC[off::BID]==100+70+56);
  assert(q.hbHi[off::ASK]==60+90 && q.hbHi[off::BID]==100+70+56);     // from second 10 on
  assert(q.hbLo[off::ASK]==90 && q.hbLo[off::BID]==70);               // from second 40 on
  // a tie on the low price: the EARLIER second is the print
  cg(9,off::BID,2,30,100,100); q=E.numbers(c,false,P); assert(q.hbLo[off::BID]==70+56 && q.hbLo[off::ASK]==90);
  std::printf("t_feedhb OK\n"); return 0;
}
