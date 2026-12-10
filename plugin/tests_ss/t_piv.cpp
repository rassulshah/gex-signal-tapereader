// t_piv.cpp -- Stop Spike 1.4.0 pivot rule: synthetic cases + today's (2026-12-09) journals against the chart candles
#include "../StopSpikeLogic.h"
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace sspk;
static int fails = 0, passes = 0;
#define CHECK(c, m) do { if (c) ++passes; else { ++fails; std::printf("FAIL %d %s\n", __LINE__, m); } } while (0)
static Candle mk(long long e, long long h, long long l) { Candle c; c.end = e; c.h = h; c.l = l; c.o = l; c.c = h; return c; }
static std::vector<Candle> lowSeq(std::initializer_list<std::pair<long long,long long>> hl) { std::vector<Candle> v; long long e = 1000; for (auto& p : hl) { v.push_back(mk(e, p.first, p.second)); e += 180; } return v; }
int main(int argc, char** argv) {
    long long pe = 0;
    { // low SR on candle 0, turn: candle 1 higher high than ... need high over the 3 before
      auto C = lowSeq({{110,100},{108,101},{112,102}}); CHECK(pivotOf(C, -1, 1000, pe) == 1 && pe == 1000, "turn on the SR candle"); }
    { auto C = lowSeq({{110,100},{108,101}}); CHECK(pivotOf(C, -1, 1000, pe) == -1, "undecided"); }
    { auto C = lowSeq({{110,100},{105,99},{104,98},{103,97},{102,96},{120,110}}); CHECK(pivotOf(C, -1, 1000, pe) == 0 && pe == 1000 + 3 * 180, "kept going past 2 (1.6.2)"); }
    { auto C = lowSeq({{110,100},{105,99},{104,98},{103,97},{104,98},{111,105}}); CHECK(pivotOf(C, -1, 1000, pe) == 0, "low 3 candles on = kept going (1.6.2)"); CHECK(pivotOf(C, -1, 1000, pe, 3) == 1 && pe == 1000 + 3 * 180, "a 3-candle window still turns"); }
    { auto C = lowSeq({{110,100},{105,99},{104,98},{105,99},{111,105}}); CHECK(pivotOf(C, -1, 1000, pe) == 1 && pe == 1000 + 2 * 180, "low 2 candles on, then turn (1.6.2)"); }
    { auto C = lowSeq({{100,90},{102,91},{99,88},{120,95}}); CHECK(pivotOf(C, 1, 1000, pe) == 1 && pe == 1000 + 3*0 + 180*1, "high side: high on +1, turn when low under 3 before"); }
    { auto C = lowSeq({{110,100}}); CHECK(pivotOf(C, -1, 999, pe) == -1, "candle not in C"); CHECK(pivotOf(C, 0, 1000, pe) == -1, "bad side"); }
    // (1.6.3) one per pivot never removes a drawn run
    { Journal J; J.add("H|0.25|1.6.3");
      std::string r = "R|-1|1000|1000|0|ONL|50|-1|-1|0|0|0.000|0|0.000|0|-1.000"; for (int q = 0; q < NPANE; ++q) r += "|0|0|0.000|0|0|0|0"; r += "|0|0";
      std::string r2 = r; r2.replace(r2.find("1000|1000|0"), 11, "1180|1540|2");     // s2 at 1180 confirmed at 1540
      J.add(r); J.add("P|-1|1000|1180|1|1360"); J.add(r2); J.add("P|-1|1180|1180|1|1540");
      CHECK(shown(J, J.calls[std::make_pair(-1, 1000LL)]) && !shown(J, J.calls[std::make_pair(-1, 1180LL)]), "the earlier, already drawn run stays");
      Journal K; K.add("H|0.25|1.6.3"); std::string r3 = r; r3.replace(r3.find("1000|1000"), 9, "1180|1180");
      K.add(r); K.add(r3); K.add("P|-1|1000|1180|1|1360"); K.add("P|-1|1180|1180|1|1360");
      CHECK(!shown(K, K.calls[std::make_pair(-1, 1000LL)]) && shown(K, K.calls[std::make_pair(-1, 1180LL)]), "visible together: the nearest");
      CHECK(pivotLine(K.piv[std::make_pair(-1, 1180LL)]) == "P|-1|1180|1180|1|1360", "P line carries the decision candle"); }
    // journal: P parse, shown, legacy
    { Journal J; J.add("H|0.25|1.3.4");
      std::string r = "R|-1|1000|1000|0|ONL|50|-1|-1|0|0|0.000|0|0.000|0|-1.000"; for (int q = 0; q < NPANE; ++q) r += "|0|0|0.000|0|0|0|0"; r += "|0|0";
      J.add(r); std::string r2 = r; r2.replace(r2.find("1000|1000"), 9, "1180|1180"); J.add(r2);
      CHECK(!J.pivotRule() && shown(J, J.calls.begin()->second), "legacy journal shows all");
      J.add("P|-1|1000|1180|1"); J.add("P|-1|1180|1180|1");
      CHECK(J.pivotRule(), "P lines switch the rule on");
      CHECK(!shown(J, J.calls[std::make_pair(-1, 1000LL)]) && shown(J, J.calls[std::make_pair(-1, 1180LL)]), "one per pivot: the nearest");
      CHECK(latestConfirmed(J) && latestConfirmed(J)->srEnd == 1180, "board = the shown one");
      J.add("P|-1|1180|9999|0"); CHECK(J.piv[std::make_pair(-1, 1180LL)].ok == 1, "first P stands");
      const long long bad0 = J.bad; J.add("P|2|1|1|1"); J.add("P|-1|x|1|1"); J.add("P|-1|5|1|3"); CHECK(J.bad == bad0 + 3, "bad P lines rejected");
      Journal K; K.add("H|0.25|1.4.0"); K.add(r); CHECK(K.pivotRule() && !shown(K, K.calls.begin()->second), "1.4.0 journal: no pivot yet = hidden");
      std::string x = r; x[0] = 'X'; x.replace(x.find("|1000|0|"), 8, "|0|-1|"); Journal X; X.add("H|0.25|1.3.4"); X.add(x); CHECK(!X.calls.empty() && !shown(X, X.calls.begin()->second), "failed X never shown"); }
    // Decider: watchPivot + candles -> pivots
    { Decider d; d.setMarket("ES"); d.spb = 180; d.overnight = false; d.watchPivot(-1, 1000);
      for (auto& c : lowSeq({{110,100},{108,101},{112,102}})) d.add(c);
      CHECK(d.pivots.size() == 1 && d.pivots[0].ok == 1 && d.pivots[0].pivEnd == 1000 && d.waitingPivots() == 0, "decider decides the watched pivot");
      d.pivots.clear(); d.restart(); CHECK(d.waitingPivots() == 0, "nothing left"); d.watchPivot(1, 5000); d.restart(); CHECK(d.waitingPivots() == 1, "restart keeps waiting ones"); }
    // real journals
    for (int a = 1; a + 1 < argc; a += 2) {
        std::ifstream jf(argv[a]); Journal J; std::string l; while (std::getline(jf, l)) J.add(l);
        std::ifstream cf(argv[a + 1]); std::vector<Candle> C; long long e, o, h, lo, c; while (cf >> e >> o >> h >> lo >> c) { Candle k; k.end = e; k.o = o; k.h = h; k.l = lo; k.c = c; C.push_back(k); }
        int kept = 0, gone = 0, wait = 0, conf = 0;
        for (auto& it : J.calls) { const Call& k = it.second; if (k.tb < 0) continue; ++conf; long long p = 0; const int r = pivotOf(C, k.side, k.srEnd, p);
            const long long s = k.srEnd % 86400; char t[16]; std::snprintf(t, sizeof t, "%02lld:%02lld", s / 3600, s % 3600 / 60);
            const long long ps = p % 86400; char tp[16]; std::snprintf(tp, sizeof tp, "%02lld:%02lld", ps / 3600, ps % 3600 / 60);
            std::printf("  %s %s %-4s %s pivot %s -> %s\n", argv[a], t, k.side > 0 ? "high" : "low", k.lvl.substr(0, 28).c_str(), r >= 0 ? tp : "-", r == 1 ? "TURNED" : r == 0 ? "kept going" : "not decided / no candles");
            if (r == 1) { ++kept; PivotRec q; q.side = k.side; q.srEnd = k.srEnd; q.pivEnd = p; q.ok = 1; J.add(pivotLine(q)); } else if (r == 0) { ++gone; PivotRec q; q.side = k.side; q.srEnd = k.srEnd; q.pivEnd = p; q.ok = 0; J.add(pivotLine(q)); } else ++wait; }
        int sh = 0; for (auto& it : J.calls) if (shown(J, it.second)) { ++sh; const long long s = it.second.srEnd % 86400; std::printf("    SHOWN %02lld:%02lld %s\n", s / 3600, s % 3600 / 60, it.second.side > 0 ? "high" : "low"); }
        std::printf("  => %d confirmed: %d turned, %d kept going, %d undecided; drawn %d (was %d)\n", conf, kept, gone, wait, sh, conf);
    }
    std::printf("%d passed, %d failed\n", passes, fails); return fails ? 1 : 0;
}
