// t_lqn.cpp -- LiqColumnNodes.h (lsLiquidityColumn 1.2.0; 1.4.0 / LiqColumnNodes 1.2.0: how the lots left): the row text, labels, the resting lots / since / left, the level keys, the level
// merge, the LPoc history record, the params file, the event lines.
// g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -I.. t_lqn.cpp
#include "../LiqColumnNodes.h"
#include <cstdio>
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static const long long D0 = 20000LL * 86400;   // a day at local midnight
static lqp::Ev lqpEv(int a, int side, double px, long long sz, long long id, long long t) { lqp::Ev e; e.action = a; e.side = side; e.px = px; e.size = sz; e.id = id; e.t = t; return e; }
static lqp::Open op(int side, double px, long long size, long long since) { lqp::Open o; o.side = side; o.px = px; o.size = size; o.since = since; o.t0 = since; return o; }

int main() {
    // ---- the text inside a row and its label
    lqn::Row r; r.kind = lqn::PB; r.side = 1; r.lo = 5.569; r.hi = 5.5748; r.ratio = 4.4;
    r.rest.lots = 20; r.rest.oldest = D0 + 19 * 3600 + 59 * 60;
    CHECK(lqn::inside(r) == "20 \xB7 7:59 PM" && lqn::label(r) == "4.4x");
    r.rest = lqn::Rest(); r.rest.leftAt = D0 + 20 * 3600 + 40 * 60; CHECK(lqn::inside(r) == "0 \xB7 left 8:40 PM");   // nothing known about what left
    // (1.2.0) the lots that left and how
    r.rest.leftLots = 40; r.rest.leftP = 40; CHECK(lqn::inside(r) == "40 pulled 8:40 PM");
    r.rest.leftP = 0; r.rest.leftF = 15; CHECK(lqn::inside(r) == "15 filled 8:40 PM");
    r.rest.leftF = 10; r.rest.leftP = 5; CHECK(lqn::inside(r) == "10F 5P \xB7 8:40 PM");
    r.rest.leftF = 0; r.rest.leftP = 0; CHECK(lqn::inside(r) == "40 gone 8:40 PM");   // traded through, no fill / cancel heard
    { lqn::Row t2; t2.kind = lqn::TG; t2.side = 0; t2.ext = 1.54; t2.rest.leftAt = D0 + 19 * 3600 + 21 * 60; t2.rest.leftLots = 40; t2.rest.leftP = 40;
      CHECK(lqn::inside(t2) == "1.54 \xB7 40 pulled 7:21 PM"); }   // NQ Dec 13 (was "1.54 \xB7 0 \xB7 left 7:21 PM")
    {   // (1.2.0) ES Dec 13 8:3x PM: the box tested after its 30-lot offer had left at 8:12 PM
        lqn::Row e; e.kind = lqn::PB; e.side = 0; e.st = 'H'; e.ratio = 8.0; e.tTouch = D0 + 20 * 3600 + 33 * 60;
        e.rest.leftAt = D0 + 20 * 3600 + 12 * 60; e.rest.leftLots = 30; e.rest.leftP = 30; CHECK(lqn::inside(e) == "0F 0P \xB7 30 pulled 8:12 PM" && lqn::label(e) == "H 8.0x");
        e.rest.leftAt = D0 + 20 * 3600 + 35 * 60; CHECK(lqn::inside(e) == "0F 0P \xB7 0 left");   // left during the test: the F / P say it
        e.rest.leftAt = D0 + 20 * 3600 + 12 * 60; e.rest.lots = 5; CHECK(lqn::inside(e) == "0F 0P \xB7 5 left");
        e.rest.lots = 0; e.tTouch = 0; CHECK(lqn::inside(e) == "0F 0P \xB7 0 left");
        lqn::Rest none; CHECK(lqn::leftText(none).empty()); none.leftAt = 5; CHECK(lqn::leftText(none).empty()); }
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
    { lqp::Open o = op(1, 5.571, 9, now - 300); o.conf = false; T.live[5] = o; }          // reloaded, not heard of yet: (1.2.1) counts as resting
    T.live[6] = op(1, 5.5748, 40, now - 900);                                            // on the top edge: in (lo, hi] only
    lqn::Rest a = lqn::restIn(T, 1, 5.569, 5.5748, 1, now, now - 700, now - 3600);
    CHECK(a.lots == 19 && a.oldest == now - 600 && a.fresh == 19 && a.leftAt == 0);
    a = lqn::restIn(T, 1, 5.569, 5.5748, -1, now, 0, now - 3600); CHECK(a.lots == 59 && a.oldest == now - 900 && a.fresh == 0);
    {   // (1.2.1) HG Dec 13: the pieces end at the IRT unload (8:59 PM), the order is reloaded unconfirmed -> resting, not "8 gone 8:59 PM"
        lqp::Tracker H; H.minRest = 30; lqp::Seg s; s.t0 = now - 1500; s.t1 = now - 960; s.since = now - 1500; s.side = 1; s.px = 5.5725; s.size = 8; H.segs.push_back(s);
        lqp::Open o = op(1, 5.5725, 8, now - 1500); o.t0 = now - 360; o.conf = false; H.live[9] = o; H.sortSegs();
        lqn::Rest h = lqn::restIn(H, 1, 5.569, 5.5748, 1, now, 0, now - 3600); CHECK(h.lots == 8 && h.oldest == now - 1500 && h.leftAt == 0);
        H.live.clear(); h = lqn::restIn(H, 1, 5.569, 5.5748, 1, now, 0, now - 3600); CHECK(h.lots == 0 && h.leftAt == now - 960 && h.leftLots == 8); }   // dropped (never heard of): gone
    lqp::Tracker E; E.minRest = 30; { lqp::Seg s; s.t0 = now - 900; s.t1 = now - 400; s.since = now - 900; s.side = 1; s.px = 5.5725; s.size = 10; E.segs.push_back(s);
      s.t1 = now - 200; s.px = 5.60; E.segs.push_back(s); s.t1 = now + 50; s.px = 5.5725; E.segs.push_back(s); }   // other box / after now
    a = lqn::restIn(E, 1, 5.569, 5.5748, 1, now, 0, now - 3600); CHECK(a.lots == 0 && a.leftAt == now - 400);
    a = lqn::restIn(E, 1, 5.569, 5.5748, 1, now, 0, now - 300); CHECK(a.leftAt == 0);   // pieces before `from` not searched
    // (1.2.1) leftFrom: an hour back, or the window start when earlier (at most 12 h); an order that left 2 h ago is still found
    CHECK(lqn::leftFrom(now, 0) == now - 3600 && lqn::leftFrom(now, now - 600) == now - 3600 && lqn::leftFrom(now, now - 7200) == now - 7200
          && lqn::leftFrom(now, now - 20 * 3600) == now - 12 * 3600);
    { lqp::Tracker L; L.minRest = 30; lqp::Seg s; s.t0 = now - 9000; s.t1 = now - 7300; s.since = now - 9000; s.side = 1; s.px = 5.5725; s.size = 30; L.segs.push_back(s);
      lqp::Fill pl; pl.t = now - 7300; pl.side = 1; pl.px = 5.5725; pl.lots = 30; L.pulls.push_back(pl);
      a = lqn::restIn(L, 1, 5.569, 5.5748, 1, now, 0, now - 3600); CHECK(a.leftAt == 0);   // 1.2.0: lost after an hour -> "0 left"
      a = lqn::restIn(L, 1, 5.569, 5.5748, 1, now, 0, lqn::leftFrom(now, now - 9500)); CHECK(a.leftAt == now - 7300 && a.leftLots == 30 && a.leftP == 30); }
    // (1.2.1) orders taken back after a restart: how / when they really left, or unseen since the unload (HG / NQ / EU "N gone 8:59 PM", 12-13)
    {   const long long U = D0 + 20 * 3600 + 59 * 60;   // the unload, 8:59 PM
        lqp::Tracker G; G.big = 10; G.minRest = 30;
        { lqp::Seg s; s.t0 = U - 1200; s.t1 = U; s.since = U - 1200; s.side = 1; s.px = 5.5725; s.size = 47; G.segs.push_back(s); }   // its piece up to the unload
        lqp::Open o = op(1, 5.5725, 47, U - 1200); o.t0 = U + 900;
        G.reopen(77, o, U + 900, U);
        lqn::Rest x = lqn::restIn(G, 1, 5.569, 5.5748, 1, U + 1000, 0, U - 3600); CHECK(x.lots == 47);   // not heard of yet: still resting
        G.dropStale(U + 900 + lqp::UNCONF_S + 1);
        x = lqn::restIn(G, 1, 5.569, 5.5748, 1, U + 1600, 0, U - 3600);
        CHECK(x.lots == 0 && x.unseen && x.leftAt == U && x.leftLots == 47 && lqn::leftText(x) == "47 unseen since 8:59 PM");
        lqp::Tracker P2; P2.big = 10; P2.minRest = 30; P2.segs = G.segs; P2.reopen(77, o, U + 900, U);
        P2.onEvent(lqpEv(lqp::DEL, 1, 5.5725, 47, 77, U + 960));   // heard of: pulled at 9:15 PM
        x = lqn::restIn(P2, 1, 5.569, 5.5748, 1, U + 1600, 0, U - 3600);
        CHECK(!x.unseen && x.leftAt == U + 960 && x.leftP == 47 && lqn::leftText(x) == "47 pulled 9:15 PM");
        lqp::Tracker F2; F2.big = 10; F2.minRest = 30; F2.segs = G.segs; F2.reopen(77, o, U + 900, U);
        F2.onEvent(lqpEv(lqp::FILL, 1, 5.5725, 47, 77, U + 960));
        x = lqn::restIn(F2, 1, 5.569, 5.5748, 1, U + 1600, 0, U - 3600); CHECK(lqn::leftText(x) == "47 filled 9:15 PM");
        lqp::Tracker T2; T2.big = 10; T2.minRest = 30; T2.segs = G.segs; T2.reopen(77, o, U + 900, U);   // traded through, no event heard
        T2.tradedThrough(U + 1020, U + 960, 5.570, 5.580, U + 1020); T2.tradedThrough(U + 1200, U + 1140, 5.570, 5.580, U + 1200);
        x = lqn::restIn(T2, 1, 5.569, 5.5748, 1, U + 1600, 0, U - 3600); CHECK(lqn::leftText(x) == "47 gone 9:16 PM");
        // a later order that rested and left there is the latest: the normal piece path
        { lqp::Seg s; s.t0 = U + 1300; s.t1 = U + 1500; s.since = U + 1300; s.side = 1; s.px = 5.5730; s.size = 12; G.segs.push_back(s); }
        lqp::Fill q; q.t = U + 1500; q.side = 1; q.px = 5.5730; q.lots = 12; G.pulls.push_back(q);
        x = lqn::restIn(G, 1, 5.569, 5.5748, 1, U + 1600, 0, U - 3600); CHECK(!x.unseen && x.leftAt == U + 1500 && lqn::leftText(x) == "12 pulled 9:24 PM"); }
    // (1.2.0) how the lots left: filled at that second (and the followed rest up to ENDED_S later), pulled at that second, or neither
    { lqp::Tracker F; F.big = 10; F.minRest = 30; const long long t0 = now - 900;
      F.onEvent(lqpEv(lqp::NEW, 1, 5.5725, 15, 71, t0)); F.onEvent(lqpEv(lqp::FILL, 0, 5.5725, 1, 71, t0 + 107));   // ES-like: 15 lots, first fill cuts it under big
      F.onEvent(lqpEv(lqp::FILL, 0, 5.5725, 4, 71, t0 + 110)); F.onEvent(lqpEv(lqp::FILL, 0, 5.5725, 10, 71, t0 + 112));
      F.onEvent(lqpEv(lqp::NEW, 1, 5.5700, 20, 72, t0)); F.onEvent(lqpEv(lqp::DEL, 1, 5.5700, 20, 72, t0 + 82));      // 20 lots pulled
      F.sortSegs();
      lqn::Rest b = lqn::restIn(F, 1, 5.5720, 5.5748, 1, now, 0, now - 3600); CHECK(b.lots == 0 && b.leftAt == t0 + 112 && b.leftLots == 15 && b.leftF == 15 && b.leftP == 0);   // 15 -> 14 -> 10 -> 0
      b = lqn::restIn(F, 1, 5.5690, 5.5710, 1, now, 0, now - 3600); CHECK(b.leftAt == t0 + 82 && b.leftLots == 20 && b.leftP == 20 && b.leftF == 0);
      b = lqn::restIn(F, 1, 5.5690, 5.5748, 1, now, 0, now - 3600); CHECK(b.leftAt == t0 + 112 && b.leftLots == 15 && b.leftF == 15 && b.leftP == 0);   // both in one box: the latest
      { lqp::Tracker H; H.big = 15; H.minRest = 30; H.onEvent(lqpEv(lqp::NEW, 1, 5.5725, 15, 75, t0)); H.onEvent(lqpEv(lqp::FILL, 0, 5.5725, 1, 75, t0 + 107));   // ES 15: the first fill cuts it under big
        H.onEvent(lqpEv(lqp::FILL, 0, 5.5725, 4, 75, t0 + 110)); H.onEvent(lqpEv(lqp::FILL, 0, 5.5725, 10, 75, t0 + 112)); H.sortSegs();
        b = lqn::restIn(H, 1, 5.5720, 5.5748, 1, now, 0, now - 3600); CHECK(b.leftAt == t0 + 107 && b.leftLots == 15 && b.leftF == 15 && b.leftP == 0);
        b = lqn::restIn(H, 1, 5.5720, 5.5748, 1, t0 + 108, 0, t0 - 3600); CHECK(b.leftF == 1 && b.leftLots == 15); }   // as of 1 s after the first fill
      { lqp::Tracker C; C.big = 10; C.minRest = 30; C.onEvent(lqpEv(lqp::NEW, 1, 5.5725, 20, 76, t0)); C.onEvent(lqpEv(lqp::MOD, 1, 5.5725, 12, 76, t0 + 50));   // cut 8, then cancelled
        C.onEvent(lqpEv(lqp::DEL, 1, 5.5725, 12, 76, t0 + 82)); C.sortSegs();
        b = lqn::restIn(C, 1, 5.5720, 5.5748, 1, now, 0, now - 3600); CHECK(b.leftAt == t0 + 82 && b.leftLots == 20 && b.leftP == 20 && b.leftF == 0); }
      lqp::Tracker G; G.big = 10; G.minRest = 30; G.onEvent(lqpEv(lqp::NEW, 1, 5.5725, 30, 81, t0));
      G.tradedThrough(t0 + 300, t0, 5.5600, 5.5800, t0 + 300); G.tradedThrough(t0 + 300, t0, 5.5600, 5.5800, t0 + 305); G.sortSegs();
      b = lqn::restIn(G, 1, 5.5720, 5.5748, 1, now, 0, now - 3600); CHECK(b.leftAt == t0 + 300 && b.leftLots == 30 && b.leftF == 0 && b.leftP == 0); }   // traded through: "30 gone"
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
    {   // (1.2.0) the normal boxes and the box rest: bad values left out, never the whole file
        double v = 0; std::string why; lqn::Norms N;
        CHECK(lqn::parseParams("VERSION|1\nMARKET|NQ\nTLPOC_ATR|0.2\nNORM_PB|4.5\nNORM_PB_ASIA|2\nNORM_TG_LON|7\nNORM_TG|0.5\nNORM_PB_LON|x\nMIN_BOX_S|60\nMIN_BOX_S_ASIA|4\nMIN_BOX_S_LON|120\n", "NQ", v, why, &N));
        CHECK(v == 0.2 && N.pb == 4.5 && N.pbAsia == 2 && N.tgLon == 7 && N.tg == 0 && N.pbLon == 0 && N.n == 3 && N.boxS == 60 && N.boxSAsia == 0 && N.boxSLon == 120);
        lqn::Norms M; M.pb = 9; CHECK(!lqn::parseParams("VERSION|1\nMARKET|ES\nNORM_PB|5\n", "NQ", v, why, &M) && M.pb == 9); }   // refused file: untouched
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
    {   // (1.4.0, Rassul 2026-12-18 08:17 / 08:24 CT) inPlay: big orders resting now, and not B / P / ?
        CHECK(std::string(lqn::VERSION) == "1.4.0");
        lqn::Row r; r.rest.lots = 20; CHECK(lqn::inPlay(r));                              // live, "20 \xB7 7:59 PM"
        r.during = true; CHECK(lqn::inPlay(r));                                            // being tested, lots left
        r.rest.lots = 0; CHECK(!lqn::inPlay(r));                                           // "32F 24P \xB7 0 left"
        r.during = false; r.rest.leftAt = 1000; r.rest.leftLots = 15; r.rest.leftP = 15; CHECK(!lqn::inPlay(r));   // "15 pulled 8:15"
        r.rest.leftP = 0; r.rest.leftF = 0; CHECK(!lqn::inPlay(r));                       // "15 gone"
        lqn::Row h; h.st = 'A'; h.rest.lots = 60; h.rest.fresh = 30; CHECK(lqn::inPlay(h));   // held, orders still there ("10F 0P \xB7 30 new")
        h.st = 'H'; h.rest.lots = 3; CHECK(lqn::inPlay(h)); h.rest.lots = 0; CHECK(!lqn::inPlay(h));
        for (char c : { 'B', 'P', '?' }) { lqn::Row x; x.st = c; x.rest.lots = 50; CHECK(!lqn::inPlay(x)); } }   // broke / pulled / no feed: never, even with new orders
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
