// t_pof.cpp - PullOfLogic.h 1.0.0 + the swc order-flow lines of Price Wave 1.47.0
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
static int fails = 0, passes = 0;
static void C(bool ok, const char* what) { if (ok) ++passes; else { ++fails; std::printf("FAIL %s\n", what); } }

static pof::FpBar bar(double o, double h, double l, double c, std::vector<pof::Row> rows) {
    pof::FpBar b; b.ok = true; b.o = o; b.h = h; b.l = l; b.c = c; b.rows = rows; for (const pof::Row& r : rows) { b.buy += r.buy; b.sell += r.sell; } return b; }
static pof::Row R(double px, long long bu, long long se) { pof::Row r; r.px = px; r.buy = bu; r.sell = se; return r; }

int main() {
    const double tk = 0.25;
    // A: heavy selling in the bottom third, close in the top half
    { pof::FpBar b = bar(100.5, 101, 100, 100.75, { R(100, 10, 300), R(100.25, 20, 40), R(100.5, 30, 20), R(100.75, 40, 10), R(101, 10, 5) });
      C(pof::fpLetters(b, nullptr, true, tk).find('A') != std::string::npos, "A on heavy selling at the low with a close up");
      C(pof::fpLetters(b, nullptr, false, tk).find('A') == std::string::npos, "no bearish A on the same bar"); }
    // E: thin extreme, selling under 0.7x the bar before
    { pof::FpBar p = bar(101, 101.5, 100.5, 100.75, { R(100.5, 50, 200), R(101, 50, 200), R(101.5, 50, 100) });
      pof::FpBar b = bar(100.75, 101, 99.75, 100.5, { R(99.75, 1, 2), R(100, 1, 2), R(100.25, 60, 80), R(100.5, 80, 60), R(100.75, 70, 50), R(101, 40, 20) });
      C(pof::fpLetters(b, &p, true, tk).find('E') != std::string::npos, "E: a thin low and selling dried up"); }
    // T: most volume in the lower half, close in the top third
    { pof::FpBar b = bar(100.25, 101, 100, 100.9, { R(100, 100, 120), R(100.25, 90, 100), R(100.5, 10, 10), R(100.75, 10, 5), R(101, 5, 5) });
      C(pof::fpLetters(b, nullptr, true, tk).find('T') != std::string::npos, "T: trapped sellers under a close near the high"); }
    // D: delta flips to buyers
    { pof::FpBar p = bar(101, 101, 100, 100, { R(100, 10, 50), R(101, 10, 40) }), b = bar(100, 101, 100, 100.5, { R(100, 40, 10), R(101, 30, 10) });
      C(pof::fpLetters(b, &p, true, tk).find('D') != std::string::npos, "D: delta flip to buyers");
      C(pof::fpLetters(b, &p, false, tk).find('D') == std::string::npos, "no bearish D"); }
    // not ok / empty bars give nothing
    { pof::FpBar b; C(pof::fpLetters(b, nullptr, true, tk).empty(), "no footprint = no letters"); }
    // formatting: fixed order, commas, caps, S first on an origin, the dot between bars
    C(pof::join("DIA", 4) == "A,I,D", "order A..D with commas");
    C(pof::originLine("DISA") == "S,A,I,D", "S first on a Rly / Cob");
    C(pof::originLine("AETSKPID") == "S,A,E,T", "at most 4");
    C(pof::pullLine("E", "ID") == std::string("E\xB7I,D"), "pullback: before \xB7 turn");
    C(pof::pullLine("", "S") == std::string("\xB7S"), "turn only");
    C(pof::pullLine("", "").empty(), "nothing = no 2nd line");
    // the nightly file: strict
    { pof::Book b; C(pof::parse({ "VERSION,1", "MARKET,ES", "B,1796382000,KI,-", "B,1796382180,-,HB" }, "ES", b) && b.at.size() == 2 && b.at[1796382000].first == "KI" && b.at[1796382180].second == "HB", "file read");
      C(!pof::parse({ "MARKET,ES", "VERSION,1" }, "ES", b), "VERSION first");
      C(!pof::parse({ "VERSION,1", "MARKET,NQ", "B,1,K,-" }, "ES", b), "other market refused");
      C(!pof::parse({ "VERSION,1", "MARKET,ES", "B,1,A,-" }, "ES", b), "footprint letters are not the file's");
      C(!pof::parse({ "VERSION,1", "MARKET,ES", "B,x,K,-" }, "ES", b), "bad time refused");
      C(!pof::parse({ "VERSION,1", "MARKET,ES", "B,1,K" }, "ES", b), "short line refused"); }
    // the S on a pullback and a Rly origin, on real ES (es_bars): every Pb / Tst / Tbo / Rly line is well formed, and S agrees with the rule
    { std::vector<swc::Bar> B; std::ifstream in("es_bars.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b);
      swc::Engine E; E.setMarket("ES", 0.25, 180); for (const swc::Bar& x : B) E.addBar(x);
      const swc::Engine V = swc::liveView(E, nullptr); swc::View v;   // no footprint: S only
      long pulls = 0, pS = 0, rl = 0, rS = 0, bad = 0;
      for (size_t k = 0; k < V.W.size(); ++k) { const swc::Wave& w = V.W[k];
          if (w.pb || w.tst || w.bkt) { ++pulls; const std::string s = swc::pullOf(V, v, k); if (!s.empty()) { if (s.find('S') == std::string::npos || s.find('\xB7') == std::string::npos) ++bad; else ++pS; } }
          if (w.rly || w.cob) { ++rl; const std::string s = swc::originOf(V, v, k); if (!s.empty()) { if (s != "S") ++bad; else ++rS; } } }
      std::printf("real ES: pullbacks %ld (S %ld), Rly / Cob %ld (S at the origin %ld), bad %ld\n", pulls, pS, rl, rS, bad);
      C(bad == 0 && pulls > 50 && rl > 50 && pS > 0 && rS > 0, "S lines on real ES"); }
    // with a footprint source: the host's letters land in the right group
    { std::vector<swc::Bar> B; std::ifstream in("es_bars.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b);
      swc::Engine E; E.setMarket("ES", 0.25, 180); for (const swc::Bar& x : B) E.addBar(x);
      const swc::Engine V = swc::liveView(E, nullptr); swc::View v;
      v.of = [](int j, bool bull) { return (j % 2 == 0) ? std::string(bull ? "A" : "T") : std::string("K"); };
      bool ok = true; long n = 0;
      for (size_t k = 0; k < V.W.size() && n < 200; ++k) { const swc::Wave& w = V.W[k]; if (!(w.pb || w.tst || w.bkt)) continue; ++n;
          const std::string s = swc::pullOf(V, v, k); const size_t dot = s.find('\xB7'); if (dot == std::string::npos) { ok = false; continue; }
          const bool bull = w.dir < 0; const std::string turn = s.substr(dot + 1);
          const std::string want = (w.e % 2 == 0) ? std::string(bull ? "A" : "T") : std::string("K");
          if (turn.find(want) == std::string::npos) ok = false; }
      C(ok && n > 0, "the turn bar's letters go right of the dot"); }
    std::printf("t_pof: %d passed, %d failed\n", passes, fails);
    return fails ? 1 : 0;
}
