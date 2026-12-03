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
    // (1.1.0) the nightly's values: strict parse, the line / window used, the odds row
    { std::vector<std::string> L = { "VERSION,1", "MARKET,ES", "HB_X,3.000", "HB_N,2", "KEY_ACC,48", "KEY_ACC_N,60", "KEY_NONE,12", "KEY_NONE_N,24",
                                     "LOC_ACC,43", "LOC_ACC_N,335", "LOC_NONE,24", "LOC_NONE_N,458", "ASOF,2026-12-03" };
      srr::Par P; std::string why; eq(srr::parse(L, "ES", P, why) ? "ok" : why, "ok", "parse good file");
      eq(std::to_string(P.hbN) + "/" + srr::x1(P.hbX), "2/3.0x", "values");
      const srr::Hit H3 = srr::hitOf(C, 25, 1, 28, P); eq(std::to_string(H3.j), "27", "3.2x market still over a 3.0x line");
      srr::Par P2 = P; P2.hbX = 3.5; eq(std::to_string(srr::hitOf(C, 25, 1, 28, P2).j), "-1", "no hit back over a 3.5x line");
      srr::Par P3 = P; P3.hbN = 2; P3.hbX = 1.9; { std::vector<srr::Cdl> D = C; D[27].buy = 100; D[27].nb = 0; eq(std::to_string(srr::hitOf(D, 25, 1, 28, P3).j), "-1", "window of 2 ends at 27"); }
      const srr::Read q = srr::read(C, R, 26, 28, 0.25, [](int k) { return std::to_string(k); }, false, P);
      std::string odds; for (const srr::Row& w : q.rows) if (w.lab == "Odds") odds = w.text;
      eq(odds, "43% turned (24% without A / hit back)", "local odds from the file");
      eq(q.line[2], "Big hit back 27: buyers 3.2x, bids 2.7x, reclaimed 26", "line 3 under the file");
      srr::Run K = R; K.loc = false; const srr::Read k2 = srr::read(C, K, 26, 28, 0.25, [](int k) { return std::to_string(k); }, false, P);
      for (const srr::Row& w : k2.rows) { if (w.lab == "Odds") odds = w.text; }
      eq(odds, "48% turned (12% without A / hit back)", "key odds from the file");
      srr::Par F = P; F.n[1] = 10; eq(srr::oddsText(F, false, false), "12% turned (48% with A / hit back) ?", "few runs = ?");
      // refused: every one keeps the compiled values
      auto bad = [&](std::vector<std::string> M, const char* w) { srr::Par Q; Q.hbX = 9; std::string y; const bool ok = srr::parse(M, "ES", Q, y); eq(ok ? "accepted" : (Q.hbX == 9 ? "refused" : "changed"), "refused", w); };
      { auto M = L; M[1] = "MARKET,NQ"; bad(M, "another market"); }
      { auto M = L; M[2] = "HB_X,4.0"; bad(M, "HB_X out of band"); }
      { auto M = L; M[3] = "HB_N,7"; bad(M, "HB_N out of band"); }
      { auto M = L; M[4] = "KEY_ACC,140"; bad(M, "odds over 100"); }
      { auto M = L; M[5] = "KEY_ACC_N,abc"; bad(M, "count not a number"); }
      { auto M = L; M.erase(M.begin() + 9); bad(M, "missing key"); }
      { auto M = L; M.insert(M.begin() + 3, "HB_X,2.0"); bad(M, "twice"); }
      { auto M = L; M[0] = "VERSION,2"; bad(M, "version"); }
      { auto M = L; M.push_back("FOO,1"); bad(M, "unknown key"); }
      { std::vector<std::string> M; bad(M, "empty"); }
      { auto M = L; M[1] = "MARKET,EU"; srr::Par Q; std::string y; eq(srr::parse(M, "6E", Q, y) ? "ok" : y, "ok", "6E reads the EU file"); }
      { auto M = L; M[6] = "KEY_NONE,-1"; srr::Par Q; std::string y; eq(srr::parse(M, "ES", Q, y) ? "ok" : y, "ok", "-1 = no runs yet"); eq(srr::oddsText(Q, false, true), "", "no odds text without both sides"); }
    }
    std::cout << (fails ? "FAILED " : "all passed ") << fails << "\n"; return fails ? 1 : 0; }
