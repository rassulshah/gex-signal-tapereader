#include "StopRunRead.h"
#include <iostream>
static int fails = 0;
static void eq(const std::string& a, const std::string& b, const char* w) { if (a != b) { ++fails; std::cout << "FAIL " << w << ": got [" << a << "] want [" << b << "]\n"; } }
int main() {
    std::vector<srr::Cdl> C;
    for (int i = 0; i < 25; ++i) { srr::Cdl c; c.ok = true; c.o = 105; c.h = 106; c.l = 104; c.c = 105; c.buy = 100; c.sell = 100; c.book = true; c.nb = (i % 2) ? 50 : -50; c.na = 0; C.push_back(c); }
    // run candle 25: sell stops under 104.0, low 103.0, sellers 300
    { srr::Cdl c; c.ok = true; c.o = 105; c.h = 105; c.l = 103; c.c = 104.5; c.buy = 100; c.sell = 300; c.book = true; c.nb = -100; c.rec = true; c.aggrC[0] = 300; c.sweepSize[0] = 40; c.ice[0] = 12; c.iceTraded[0] = 90; c.iceShown[0] = 30; c.aggrMax[1] = 60; c.thrAggr = 50; C.push_back(c); }
    { srr::Cdl c; c.ok = true; c.o = 104.5; c.h = 105.5; c.l = 103.5; c.c = 105.2; c.buy = 120; c.sell = 100; c.book = true; c.nb = 20; C.push_back(c); }
    { srr::Cdl c; c.ok = true; c.o = 105.2; c.h = 107; c.l = 105; c.c = 106.8; c.buy = 320; c.sell = 100; c.book = true; c.nb = 140; C.push_back(c); }
    { srr::Cdl c; c.ok = true; C.push_back(c); C.back().o = 106; C.back().h = 107; C.back().l = 106; C.back().c = 106.5; C.back().buy = 90; C.back().sell = 90; }
    srr::Run R; R.k = 25; R.dir = 1; R.loc = true; R.px = 104.0; R.spike = 2.6;
    const srr::Hit H = srr::hitOf(C, 25, 1, 28); eq(std::to_string(H.j), "27", "hit back on the first candle with 1.9x+ (3.2x market, 2.7x bids)");
    const srr::Read r = srr::read(C, R, 26, 28, 0.25, [](int k) { return std::to_string(k); }, false);
    eq(r.line[0], "Big stop run 2.6x: sell stops under swing low 104.00, 300 lots sold, biggest sweep 40, 4 ticks deep", "line 1");
    eq(r.line[1], "Many bid icebergs (12), the biggest took 90 lots showing 30 - Big (3.0x); Big buyer 60 lots", "line 2");
    eq(r.line[2], "Big hit back 27: buyers 3.2x, bids 2.7x, reclaimed 26", "line 3");
    eq(r.verdict, "Accumulated - bullish", "verdict"); eq(r.rows.back().text, "Accumulated - bullish", "box read");
    // no hit back yet, no data on the run candle
    { std::vector<srr::Cdl> D(C.begin(), C.begin() + 27); D[25].rec = false; const srr::Read q = srr::read(D, R, -1, 26, 0.25, [](int k) { return std::to_string(k); }, false);
      eq(q.line[1], "no order data", "no record"); eq(q.line[2].substr(0, 8), "not yet ", "hit back pending"); eq(q.verdict, "Not accumulated yet", "verdict pending"); }
    eq(srr::word(0.6) + srr::word(1.2) + srr::word(1.6) + srr::word(3) + srr::word(5), "LightModerateStrongBigHuge", "words");
    std::cout << (fails ? "FAILED " : "all passed ") << fails << "\n"; return fails ? 1 : 0; }
