// t_bs2110.cpp - Price Wave 2.12.0 (Rassul 2026-12-18 15:01-15:06 CT "After it pulls back we should look for the universal trigger right ? If it is
// there put a compact buy badge on top of the candle", "Same with sell", "Yes" to buy-sell-badge-mockup.html; 15:03 "If both tlpoc and tpoc are true
// just show the deeper one", "You can track Both are tested, but just show one").
//  [1] the R after a pullback test is drawn as "Buy" (green box over the candle) / "Sell" (red box under it); no "R" text is drawn any more
//  [2] a Tpoc + TLpoc pullback draws only the deeper badge (bull parent: the lower level; bear: the higher; equal / unknown = Tpoc); both stay
//      tracked (testType "Tpoc+TLpoc", the R / Buy / Sell)
// Fixture: his ES 3-minute bars (es_bars.txt); P worked out from each candle's volume spread over its range (no volume at price in the file).
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <map>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& w) { std::printf("%s %s\n", c ? "PASS" : "FAIL", w.c_str()); c ? ++np : ++nf; }
static std::vector<swc::Bar> bars(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); std::string l;
    while (std::getline(in, l)) { if (l.empty() || l[0] == '#') continue; swc::Bar b; if (std::sscanf(l.c_str(), "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) B.push_back(b); } return B; }
static swc::Engine build(const std::vector<swc::Bar>& B, double tk) {
    swc::Engine E; E.setMarket("ES", tk, 180); for (const swc::Bar& b : B) E.addBar(b);
    const swc::Engine V0 = swc::liveView(E, nullptr);
    for (const swc::Wave& w : V0.W) { if (!swc::parW(w) || w.s < 0 || w.e <= w.s || w.e >= (int)E.B.size()) continue;
        swc::WavePoc P; P.dir = w.dir; P.org = w.dir > 0 ? E.B[(size_t)w.s].l : E.B[(size_t)w.s].h; P.ext = w.dir > 0 ? E.B[(size_t)w.e].h : E.B[(size_t)w.e].l;
        std::map<long long, double> rows; for (int i = w.s; i <= w.e; ++i) { const swc::Bar& b = E.B[(size_t)i]; const long long lo = std::llround(b.l / tk), hi = std::llround(b.h / tk);
            const double per = b.v / (double)(hi - lo + 1); for (long long t = lo; t <= hi; ++t) rows[t] += per; }
        for (const auto& r : rows) P.rows.push_back(std::make_pair(r.first * tk, r.second));
        if (swc::wavePocPick(P, tk)) E.poc[E.B[(size_t)w.s].t] = P.pocPx; }
    return swc::liveView(E, nullptr);
}
int main() {
    chk(std::string(swc::VERSION) == "2.13.6", "Price Wave 2.12.0");
    // [2] the rule itself
    { swc::Wave w; w.tpoc = true; w.tlpoc = true; w.dir = -1; w.tpx = 100; w.lp = 101;
      chk(swc::tpocShown(w) && !swc::tlpocShown(w), "bull parent (pullback down): P 100 below the LPoc 101 = the Tpoc is the deeper, only it shows");
      w.tpx = 102; chk(!swc::tpocShown(w) && swc::tlpocShown(w), "bull parent: the LPoc 101 below P 102 = only the TLpoc shows");
      w.dir = 1; chk(swc::tpocShown(w) && !swc::tlpocShown(w), "bear parent (pullback up): P 102 above the LPoc 101 = only the Tpoc shows");
      w.tpx = 100; chk(!swc::tpocShown(w) && swc::tlpocShown(w), "bear parent: the LPoc 101 above P 100 = only the TLpoc shows");
      w.tpx = 101; chk(swc::tpocShown(w) && !swc::tlpocShown(w), "equal = the Tpoc");
      w.lp = 0; chk(swc::tpocShown(w) && !swc::tlpocShown(w), "LPoc unknown = the Tpoc");
      w.lp = 101; w.tpx = 100; w.dir = 1; chk(swc::testType(w) == "Tpoc+TLpoc", "both still tracked: the record type stays Tpoc+TLpoc");
      swc::Wave a; a.tlpoc = true; a.lp = 5; chk(swc::tlpocShown(a) && !swc::tpocShown(a), "a TLpoc alone shows");
      swc::Wave b; b.tpoc = true; b.tpx = 5; chk(swc::tpocShown(b) && !swc::tlpocShown(b), "a Tpoc alone shows"); }
    const std::vector<swc::Bar> B = bars("es_bars.txt"); chk(B.size() > 20000, "ES fixture (" + std::to_string(B.size()) + " candles)");
    const swc::Engine T = build(B, 0.25);
    const int n = (int)T.B.size(), first = n - 1500, last = n - 1;
    double lo = 1e300, hi = -1e300; for (int i = first; i <= last; ++i) { lo = std::min(lo, T.B[(size_t)i].l); hi = std::max(hi, T.B[(size_t)i].h); }
    swc::View v; v.l = 0; v.r = 60000; v.t = 0; v.b = 4000; v.first = first; v.last = last; v.bw = 7;
    v.X = [first](int i) { return 20.0 + (i - first) * 38.0; }; v.Y = [lo, hi](double p) { return 60 + (hi - p) / (hi - lo) * 3800; };
    v.textW = [](const std::string& s) { return (int)s.size() * 7 + 2; }; v.textH = 13;
    // [1] Buy / Sell
    { int revs = 0, buy = 0, sell = 0, r = 0, above = 0, below = 0, green = 0, red = 0;
      for (const swc::Wave& w : T.W) if (w.rev >= first && w.rev <= last) ++revs;
      const std::vector<swc::Prim> L = swc::zigLayout(T, v, nullptr);
      for (size_t k = 0; k < L.size(); ++k) { const swc::Prim& p = L[k]; if (p.k != 1) continue;
          if (p.s == "R") ++r;
          if (p.s != "Buy" && p.s != "Sell") continue;
          const bool isBuy = p.s == "Buy"; isBuy ? ++buy : ++sell;
          if (p.bar >= 0 && p.bar < n) { const swc::Bar& b = T.B[(size_t)p.bar]; if (isBuy && p.y1 <= v.Y(b.h)) ++above; if (!isBuy && p.y0 >= v.Y(b.l)) ++below; }
          for (const swc::Prim& q : L) if (q.k == 0 && q.bar == p.bar && q.x0 == p.x0 && q.y0 == p.y0) { if (isBuy && q.col == swc::C_UP) ++green; if (!isBuy && q.col == swc::C_DN) ++red; } }
      std::printf("  last 1500 candles: R's %d -> Buy %d, Sell %d; old \"R\" texts %d\n", revs, buy, sell, r);
      chk(revs > 0 && buy + sell == revs, "every R after a test is drawn as Buy / Sell (" + std::to_string(buy + sell) + " of " + std::to_string(revs) + ")");
      chk(buy > 0 && sell > 0, "both kinds occur on the fixture");
      chk(r == 0, "no \"R\" text is drawn any more");
      chk(above == buy && below == sell, "Buy over the candle's high, Sell under its low");
      chk(green == buy && red == sell, "Buy in a green box, Sell in a red box"); }
    // [2] in the drawing: a pullback that is both draws one badge
    { int k = -1; for (size_t i = 0; i < T.W.size(); ++i) { const swc::Wave& w = T.W[i]; if (w.tpoc && w.e >= first + 5 && w.e <= last - 5 && w.tpx > 0) { k = (int)i; } }
      chk(k >= 0, "a Tpoc in the window");
      if (k >= 0) {
          auto count = [&](const swc::Engine& X) { int a = 0, b = 0; const double xc = v.X(X.W[(size_t)k].e);
              for (const swc::Prim& p : swc::zigLayout(X, v, nullptr, &X)) if (p.k == 1 && std::abs((p.x0 + p.x1) / 2.0 - xc) < 30) { if (p.s == "Tpoc") ++a; if (p.s == "TLpoc") ++b; } return std::make_pair(a, b); };
          swc::Engine X = T; swc::Wave& w = X.W[(size_t)k]; const double dpx = 4 * 0.25;   // the LPoc a point away
          w.tlpoc = true; w.lp = w.dir < 0 ? w.tpx + dpx : w.tpx - dpx;   // shallower than P
          auto c1 = count(X); chk(c1.first == 1 && c1.second == 0, "both, the LPoc shallower: only the Tpoc is drawn");
          w.lp = w.dir < 0 ? w.tpx - dpx : w.tpx + dpx;                  // deeper than P
          auto c2 = count(X); std::printf("  c2 %d %d (dir %d tpx %.2f lp %.2f shown %d/%d)\n", c2.first, c2.second, w.dir, w.tpx, w.lp, (int)swc::tpocShown(w), (int)swc::tlpocShown(w)); chk(c2.first == 0 && c2.second == 1, "both, the LPoc deeper: only the TLpoc is drawn");
          chk(swc::testType(w) == "Tpoc+TLpoc", "both still tracked in the record type"); } }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf);
    return nf ? 1 : 0;
}
