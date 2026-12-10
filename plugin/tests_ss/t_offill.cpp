// OrderFlowFeed 1.21.1: a FILL's buySell is the AGGRESSOR's side (exchange replay Dec 8) - an order not in the book is booked on the other side
#include "../OrderFlowFeed.h"   // g++ -std=c++17 -I.. t_offill.cpp
#include <cstdio>
int main() {
    int fails = 0;
    { off::Engine E; off::Acc a; off::Ev e; e.action = off::FILL; e.side = off::BID; e.px = 1000; e.size = 5; e.id = 77; e.aggr = 900; e.arrMs = 1000; e.stamp = 1;
      E.apply(a, e); auto it = E.book.find(77);
      if (it == E.book.end() || it->second.side != off::ASK) { ++fails; std::printf("FAIL unknown filled order (buyer aggressor) should rest on the ASK side\n"); } }
    { off::Engine E; off::Acc a; off::Ev n; n.action = off::NEW; n.side = off::BID; n.px = 1000; n.size = 5; n.id = 78; n.arrMs = 900; n.stamp = 1; E.apply(a, n);
      off::Ev f = n; f.action = off::FILL; f.side = off::ASK; f.aggr = 901; f.arrMs = 1000; E.apply(a, f);   // a seller hits the known bid
      auto it = E.book.find(78); if (it == E.book.end() || it->second.side != off::BID || it->second.size != 0) { ++fails; std::printf("FAIL known bid filled\n"); } }
    std::printf("%s\n", fails ? "FAIL" : "ALL PASS: 2 checks"); return fails;
}
