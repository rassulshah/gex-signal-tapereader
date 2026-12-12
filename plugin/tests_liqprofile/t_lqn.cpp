// t_lqn.cpp -- LiqColumnNodes.h (lsLiquidityColumn 1.2.0): the row text, labels, the resting lots / since / left, the level keys, the level
// merge, the LPoc history record, the params file, the event lines.
// g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -I.. t_lqn.cpp
#include "../LiqColumnNodes.h"
#include <cstdio>
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static const long long D0 = 20000LL * 86400;   // a day at local midnight
static lqp::Open op(int side, double px, long long size, long long since) { lqp::Open o; o.side = side; o.px = px; o.size = size; o.since = since; o.t0 = since; return o; }

int main() {
    // ---- the text inside a row and its label
    lqn::Row r; r.kind = lqn::PB; r.side = 1; r.lo = 5.569; r.hi = 5.5748; r.ratio = 4.4;
    r.rest.lots = 20; r.rest.oldest = D0 + 19 * 3600 + 59 * 60;
    CHECK(lqn::inside(r) == "20 \xB7 7:59 PM" && lqn::label(r) == "4.4x");
    r.rest = lqn::Rest(); r.rest.leftAt = D0 + 20 * 3600 + 40 * 60; CHECK(lqn::inside(r) == "0 \xB7 left 8:40 PM");
    r.rest = lqn::Rest(); CHECK(lqn::inside(r) == "0");
    r.during = true; r.filled = 20; r.pulled = 5; r.rest.lots = 3; CHECK(lqn::inside(r) == "20F 5P \xB7 3 left");
    r.during = false; r.st = 'A'; r.rest.fresh = 8; r.tag = "PDL"; CHECK(lqn::inside(r) == "20F 5P \xB7 8 new" && lqn::label(r) == "A PDL 4.4x");
    r.rest.fresh = 0; CHECK(lqn::inside(r) == "20F 5P \xB7 3 left");
    r.st = '?'; CHECK(lqn::inside(r) == "no MBO" && lqn::label(r) == "? PDL 4.4x");
    lqn::Row t; t.kind = lqn::TG; t.side = 0; t.ext = lqp::Targets::extOf(0); t.ratio = 5.1; t.rest.lots = 20; t.rest.oldest = D0 + 18 * 3600;
    CHECK(lqn::inside(t) == "1.04 \xB7 20 \xB7 6:00 PM" && lqn::support(t) == false && lqn::support(r) == true);
    t.rest.lots = 12000; CHECK(lqn::inside(t) == "1.04 \xB7 12k \xB7 6:00 PM");
    // ---- lots resting now: 30 s at the price, conf, not a remainder, in the box by its edge; fresh = arrived at / after `after`; left = the last piece's end
    lqp::Tracker T; T.minRest = 30; const long long now = D0 + 21 * 3600;
    T.live[1] = op(1, 5.5725, 10, now - 600); T.live[2] = op(1, 5.5700, 5, now - 20);   // the second one too new (20 s)
    T.live[3] = op(0, 5.5725, 50, now - 600);                                            // an offer
    { lqp::Open o = op(1, 5.571, 7, now - 300); o.remnant = true; T.live[4] = o; }        // a followed remainder
    { lqp::Open o = op(1, 5.571, 9, now - 300); o.conf = false; T.live[5] = o; }          // reloaded, never heard of
    T.live[6] = op(1, 5.5748, 40, now - 900);                                            // on the top edge: in (lo, hi] only
    lqn::Rest a = lqn::restIn(T, 1, 5.569, 5.5748, 1, now, now - 700, now - 3600);
    CHECK(a.lots == 10 && a.oldest == now - 600 && a.fresh == 10 && a.leftAt == 0);
    a = lqn::restIn(T, 1, 5.569, 5.5748, -1, now, 0, now - 3600); CHECK(a.lots == 50 && a.oldest == now - 900 && a.fresh == 0);
    lqp::Tracker E; E.minRest = 30; { lqp::Seg s; s.t0 = now - 900; s.t1 = now - 400; s.since = now - 900; s.side = 1; s.px = 5.5725; s.size = 10; E.segs.push_back(s);
      s.t1 = now - 200; s.px = 5.60; E.segs.push_back(s); s.t1 = now + 50; s.px = 5.5725; E.segs.push_back(s); }   // other box / after now
    a = lqn::restIn(E, 1, 5.569, 5.5748, 1, now, 0, now - 3600); CHECK(a.lots == 0 && a.leftAt == now - 400);
    a = lqn::restIn(E, 1, 5.569, 5.5748, 1, now, 0, now - 300); CHECK(a.leftAt == 0);   // pieces before `from` not searched
    // ---- level keys
    { int sd = -1; long long bx = 0; std::string nm;
      CHECK(lqn::parseLevelKey(lqn::levelKey(1, 1114, "PDL"), sd, bx, nm) && sd == 1 && bx == 1114 && nm == "PDL");
      CHECK(lqn::parseLevelKey(lqn::levelKey(0, -5, "LHI"), sd, bx, nm) && sd == 0 && bx == -5 && nm == "LHI");
      CHECK(!lqn::parseLevelKey("P|1|2|x", sd, bx, nm) && !lqn::parseLevelKey("L|2|5|x", sd, bx, nm) && !lqn::parseLevelKey("L|1|5|", sd, bx, nm) && !lqn::parseLevelKey("L|1|x|PDL", sd, bx, nm)); }
    // ---- the level inside a box: the most important key level, short name
    { std::vector<pfb::Level> L(3); L[0].name = "PDL"; L[0].px = 5.557; L[1].name = "ONL/PDL"; L[1].px = 5.556; L[2].name = "LonLO"; L[2].px = 5.70;
      CHECK(lqn::levelInside(L, 5.555, 5.560) == "ONL"); CHECK(lqn::levelInside(L, 5.60, 5.61).empty()); CHECK(lqn::levelInside(L, 5.70, 5.705) == "LLO"); }
    // ---- merge: a level row over a Rly row goes; neighbours of one side / level / state merge (biggest ratio, lots summed, oldest kept)
    { std::vector<lqn::Row> rly(1); rly[0].lo = 5.569; rly[0].hi = 5.5748;
      std::vector<lqn::Row> lv(4);
      lv[0].kind = lqn::LV; lv[0].side = 1; lv[0].lo = 5.570; lv[0].hi = 5.575; lv[0].tag = "PDL"; lv[0].ratio = 3;   // over the Rly row
      lv[1].kind = lqn::LV; lv[1].side = 1; lv[1].lo = 5.555; lv[1].hi = 5.560; lv[1].tag = "PDL"; lv[1].ratio = 2.1; lv[1].rest.lots = 10; lv[1].rest.oldest = 50;
      lv[2].kind = lqn::LV; lv[2].side = 1; lv[2].lo = 5.550; lv[2].hi = 5.555; lv[2].tag = "PDL"; lv[2].ratio = 3.4; lv[2].rest.lots = 20; lv[2].rest.oldest = 40;
      lv[3].kind = lqn::LV; lv[3].side = 0; lv[3].lo = 5.600; lv[3].hi = 5.605; lv[3].tag = "PDH"; lv[3].ratio = 1.6; lv[3].rest.leftAt = 99;
      const std::vector<lqn::Row> m = lqn::mergeLevels(lv, rly);
      CHECK(m.size() == 2 && m[0].tag == "PDH" && m[1].tag == "PDL" && m[1].lo == 5.550 && m[1].hi == 5.560 && m[1].ratio == 3.4 && m[1].rest.lots == 30 && m[1].rest.oldest == 40); }
    // ---- the LPoc history: changes only, capped, the record
    { lqn::LpHist H; H.dir = 1; H.org = 5.5405; H.ext = 5.609;
      lqn::lpAdd(H, 100, 0); lqn::lpAdd(H, 280, 5.5725); lqn::lpAdd(H, 460, 5.5725); lqn::lpAdd(H, 640, 5.574); lqn::lpAdd(H, 820, NAN);
      CHECK(H.h.size() == 4 && H.h[1].first == 280 && H.h[2].second == 5.574 && H.h[3].second == 0 && H.upto == 820);
      CHECK(lqn::encLp(7, H, 0.15) == "7|1|5.5404999999999998|5.609|0.14999999999999999|100:0;280:5.5724999999999998;640:5.5739999999999998;820:0");
      for (int i = 0; i < 400; ++i) lqn::lpAdd(H, 1000 + i, i % 2 ? 1.0 : 2.0);
      CHECK(H.h.size() == lqn::LP_MAX && H.h.back().first == 1399);
      CHECK(lqn::sameWave(H, 1, 5.5405, 5.609, 0, 0) && !lqn::sameWave(H, -1, 5.5405, 5.609, 0, 0)); }
    // ---- the params file: strict
    { double v = 0; std::string why;
      CHECK(lqn::parseParams("VERSION|1\nMARKET|HG\nTLPOC_ATR|0.2\n", "HG", v, why) && v == 0.2 && why == "nightly file");
      CHECK(!lqn::parseParams("VERSION|1\nMARKET|ES\nTLPOC_ATR|0.2\n", "HG", v, why) && v == lqn::TLPOC_ATR_DEF);
      CHECK(!lqn::parseParams("VERSION|1\nMARKET|HG\nTLPOC_ATR|0.9\n", "HG", v, why) && v == lqn::TLPOC_ATR_DEF);
      CHECK(!lqn::parseParams("VERSION|2\nMARKET|HG\n", "HG", v, why) && !lqn::parseParams("MARKET|HG\n", "HG", v, why) && !lqn::parseParams("VERSION|1\nMARKET|HG\nTLPOC_ATR|x\n", "HG", v, why));
      CHECK(lqn::parseParams("# tuned\r\nVERSION|1\r\nMARKET|HG\r\n", "HG", v, why) && v == lqn::TLPOC_ATR_DEF); }
    // ---- the event lines
    { lqn::Row e; e.kind = lqn::TG; e.side = 0; e.lo = 114; e.hi = 115; e.ratio = 4.6; e.st = 'H'; e.filled = 0; e.pulled = 40; e.tTouch = 900; e.tag = "ONH";
      CHECK(lqn::trLine(e, 1080, 1, 100, 112) == "TR,T,0,114,115,4.5999999999999996,H,0,40,900,1080,ONH,1,100,112\n");
      CHECK(lqn::lpLine(280, 5.5725, 1, 5.5405, 5.609) == "LP,280,5.5724999999999998,1,5.5404999999999998,5.609\n"); }
    {   lqn::Row a; a.kind = lqn::LV; a.lo = 100; a.hi = 101; a.st = 'H'; a.ratio = 3.0; a.tag = "PDL";      // a trace
        lqn::Row b = a; b.st = 0; b.ratio = 2.0; b.tag = "ONL";                                                 // a live node on the same box
        lqn::Row c = a; c.lo = 101; c.hi = 102; c.st = 0; c.ratio = 1.6;                                        // the box above (touching, not overlapping)
        lqn::Row d = a; d.st = 0; d.during = true; d.lo = 101; d.hi = 102; d.ratio = 1.5;                       // being tested on c's box
        const std::vector<lqn::Row> o = lqn::oneRowPerBox({a, b, c, d});
        CHECK(o.size() == 2 && o[0].during && o[0].lo == 101 && o[1].tag == "ONL" && o[1].lo == 100); }   // (review) one row per box: tested > live > trace
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
