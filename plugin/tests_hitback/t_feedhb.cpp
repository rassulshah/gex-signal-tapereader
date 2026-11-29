#include "../OrderFlowFeed.h"
#include <cassert>
#include <cstdio>
int main() {
  off::Engine E; off::Acc a; off::Params P;
  auto ag=[&](long long id,int side,long long sz){ off::Aggr g; g.side=side; g.size=sz; g.nPx=1; a.aggr[id]=g; };
  ag(1,off::ASK,60); ag(2,off::ASK,55); ag(3,off::BID,100); ag(4,off::BID,56); ag(5,off::ASK,0);
  off::Rec r0=E.numbers(a,false,P); assert(!r0.hbOk && r0.hbC[0]==0 && r0.hbC[1]==0);   // not set = not counted (the other panes)
  E.hbThr=off::hbLotFor("ES"); assert(E.hbThr==56);
  off::Rec r=E.numbers(a,false,P); assert(r.hbOk && r.hbC[off::ASK]==60 && r.hbC[off::BID]==156);
  std::vector<long long> v; off::recNums(r,v); assert((int)v.size()==off::REC_NUMS);   // the record line is unchanged
  off::Rec back; assert(off::recFrom(v,0,back) && back.hbC[0]==0 && !back.hbOk);         // not persisted in the record (the pane's own file keeps it)
  assert(off::hbLotFor("NQ")==27 && off::hbLotFor("CL")==50 && off::hbLotFor("GC")==30 && off::hbLotFor("HG")==30 && off::hbLotFor("NG")==50 && off::hbLotFor("EU")==123 && off::hbLotFor("6E")==123 && off::hbLotFor("ZB")==0);
  std::printf("t_feedhb OK\n"); return 0;
}
