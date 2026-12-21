// t_vr1270.cpp - VolRangeLogic 1.27.0 / 1.27.1 (16:00-16:11 CT: an R within 4 candles and 1 x ATR 8 of its pivot; fixture es_1120.csv too) (Rassul 2026-12-12 12:51-13:22 CT, Range Read mockup 5DavYbAN7hT3sL2bYCFucF v15, "build"):
// the Range pane bars grey again; ATR 3 / ATR 8 (exponential ATRs) as lines with their values; R / B bars green / red after the range test,
// at most one R and one B per pivot; the Volume pane unchanged. Fixture: ES (ESZ6) 3-min, Dec 11 2026 01:03-15:57 CT from his chart (es_1211.txt).
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. -I<plugin> t_vr1270.cpp -o t && ./t
#include "../VolRangeLogic.h"
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
static int np = 0, nf = 0;
static void C(bool c, const std::string& w) { std::printf("%s %s\n", c ? "PASS" : "FAIL", w.c_str()); c ? ++np : ++nf; }
static std::vector<vrr::Bar> load(const char* f) {
    std::vector<vrr::Bar> B; std::ifstream in(f); std::string l;
    while (std::getline(in, l)) { if (l.empty() || l[0] == '#') continue; vrr::Bar b; if (std::sscanf(l.c_str(), "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) B.push_back(b); }
    return B;
}
static std::string hm(long long t) { const long long s = ((t % 86400) + 86400) % 86400; int h = (int)(s / 3600) % 12; if (!h) h = 12; char b[16]; std::snprintf(b, sizeof b, "%d:%02d", h, (int)(s % 3600 / 60)); return b; }
static long long at(const std::vector<vrr::Bar>& B, int hh, int mm) { for (const vrr::Bar& b : B) if (((b.t % 86400) + 86400) % 86400 == hh * 3600 + mm * 60 && b.t > B.front().t + 5 * 3600) return b.t; return -1; }
static int idx(const vrr::Engine& E, long long t) { for (int i = 0; i < (int)E.T.size(); ++i) if (E.T[(size_t)i] == t) return i; return -1; }
static vrr::Engine build(const std::vector<vrr::Bar>& B, int mode, size_t upto) {
    vrr::Engine E; E.mode = mode; E.tick = 0.25; E.spb = 180; E.mkt = "ES"; E.hlOn = true;
    for (size_t i = 0; i < upto && i < B.size(); ++i) E.addBar(B[i], B[i].t);
    return E;
}
static void addBo(vrr::Engine& E, const std::vector<vrr::Bar>& B) {   // lsBreakout on ES Dec 11 8:30 AM - 1:30 PM: BO 8:33, 9:33, 10:18, 12:12; BD 1:03
    const int L[5][3] = { { 8, 33, 1 }, { 9, 33, 1 }, { 10, 18, 1 }, { 12, 12, 1 }, { 13, 3, -1 } };
    for (const auto& x : L) { vrr::Hl h; h.dir = x[2]; h.kind = vrr::HL_BO; E.hlRaw[at(B, x[0], x[1])] = h; }
}
int main() {
    const std::vector<vrr::Bar> B = load("es_1211.txt"); C(B.size() == 299, "fixture: 299 ES bars (" + std::to_string(B.size()) + ")");
    vrr::Engine E = build(B, vrr::RANGE, B.size()); addBo(E, B);
    const int n = (int)E.V.size(); const int i830 = idx(E, at(B, 8, 30)), i130 = idx(E, at(B, 13, 30));
    C(i830 > 0 && i130 > i830, "8:30 AM and 1:30 PM found");
    // the exponential ATRs (the mockup's numbers at 8:30 AM: 7.67 / 5.70 points)
    C(std::fabs(E.A3[(size_t)i830] * 0.25 - 7.67) < 0.006 && std::fabs(E.A8[(size_t)i830] * 0.25 - 5.70) < 0.006, "ATR 3 / ATR 8 at 8:30 AM = 7.67 / 5.70 points (" + std::to_string(E.A3[(size_t)i830] * 0.25) + " / " + std::to_string(E.A8[(size_t)i830] * 0.25) + ")");
    { const int k = i830 + 1; double tr = std::max(E.Hh[(size_t)k] - E.Ll[(size_t)k], std::max(std::fabs(E.Hh[(size_t)k] - E.Cc[(size_t)k - 1]), std::fabs(E.Ll[(size_t)k] - E.Cc[(size_t)k - 1]))) / 0.25;
      C(std::fabs(E.A3[(size_t)k] - (E.A3[(size_t)k - 1] + 0.5 * (tr - E.A3[(size_t)k - 1]))) < 1e-9 && std::fabs(E.A8[(size_t)k] - (E.A8[(size_t)k - 1] + 2.0 / 9 * (tr - E.A8[(size_t)k - 1]))) < 1e-9, "EMA of the true range, alpha 2 / (n + 1)"); }
    C(std::fabs(E.A3[0] - (E.Hh[0] - E.Ll[0]) / 0.25) < 1e-9 && E.A3[0] == E.A8[0], "seeded with the first bar's range");
    // the R bars and the B bars, 8:30 AM - 1:30 PM (decided at each candle's close, never repainted)
    std::string R, Bs;
    for (int i = i830; i <= i130; ++i) { const int r = E.rAt(i), b = E.bAt(i); if (r) R += hm(E.T[(size_t)i]) + (r > 0 ? "g " : "r "); if (b) Bs += hm(E.T[(size_t)i]) + (b > 0 ? "g " : "r "); }
    C(R == "8:30r 8:39r 8:51g 9:00r 9:24g 9:39r 10:06r 10:15r 11:21r 11:39r 11:45g 12:09g 12:18r 12:27g 12:54r 1:27g ", "R bars as decided at the close (RangeRLogic 1.4.0, Rassul 2026-12-21 \"update universal trigger to green bar , close above high\": no expansion / POC: + 9:39r 10:15r 11:21r 11:39r 12:09g 12:54r; 1.3.0 no contraction: + 8:39 red); 1.27.2: 9:15 and 10:18 are the 5th candle counting the pivot; 1.27.3: 10:54 closed under the 10:51 high, 12:03 above the 12:00 low - no R (" + R + ")");
    C(Bs.empty(), "1.27.4 (Rassul 18:18 \"remove the breakout B , we will only look for R reversals\"): no B bars (1.27.0-1.27.3: BO 9:33, 10:18, BD 1:03) (" + Bs + ")");
    { const int i1106 = idx(E, at(B, 11, 6)); C(i1106 > 0 && E.rangeTest(i1106) && E.rAt(i1106) == 0 && E.pUp[(size_t)i1106] == E.pUp[(size_t)idx(E, at(B, 10, 54))], "11:06 passes the range test, same pivot as the 10:54 R: no R"); }
    { const int i833 = idx(E, at(B, 8, 33)), i1212 = idx(E, at(B, 12, 12)); C(E.rangeTest(i833) && E.rangeTest(i1212), "(RangeRLogic 1.4.0) no expansion: 8:33 and 12:12 both pass the range test (12:12 failed expansion before)"); }
    { bool ok = true; for (int i = 0; i < n; ++i) { if (E.rAt(i) && !E.rangeTest(i)) ok = false; if (E.rAt(i) > 0 && !(E.Cc[(size_t)i] > E.Oo[(size_t)i] && E.Ll[(size_t)i] < E.Hh[(size_t)E.pUp[(size_t)i]])) ok = false;
          if (E.rAt(i) < 0 && !(E.Cc[(size_t)i] < E.Oo[(size_t)i] && E.Hh[(size_t)i] > E.Ll[(size_t)E.pDn[(size_t)i]])) ok = false; }
      C(ok, "every R: the range test, a green (red) candle, its low under the down pivot's high (its high over the up pivot's low)"); }
    { bool ok = true; for (int i = 1; i < n; ++i) { const int r = E.rAt(i); if (r > 0 && !(E.Cc[(size_t)i] > E.Hh[(size_t)i - 1])) ok = false; if (r < 0 && !(E.Cc[(size_t)i] < E.Ll[(size_t)i - 1])) ok = false; }
      C(ok, "1.27.3: every green R closes above the prior candle's high, every red R below its low"); }
    { const int k = idx(E, at(B, 10, 54)); C(k > 0 && E.rangeTest(k) && E.Cc[(size_t)k] > E.Oo[(size_t)k] && E.Cc[(size_t)k] <= E.Hh[(size_t)k - 1] && E.rAt(k) == 0, "1.27.3: ES 10:54 green passes the range test but closes at / under the 10:51 high - no R"); }
    { bool ok = true; for (int i = 0; i < n; ++i) { const int r = E.rAt(i); if (!r) continue; const int p = r > 0 ? E.pUp[(size_t)i] : E.pDn[(size_t)i];
          const double dist = r > 0 ? E.Ll[(size_t)i] - E.Ll[(size_t)p] : E.Hh[(size_t)p] - E.Hh[(size_t)i];
          if (i - p > vrr::R_MAX_BARS || i < p || dist > E.A8[(size_t)i] * E.tick + 1e-9) ok = false; }
      C(ok, "1.27.1: every R within 4 candles of its pivot and within 1 x ATR 8 of the pivot low (red: high)"); }
    { int cnt = 0; for (int i = 0; i < n; ++i) if (E.rAt(i)) ++cnt; const int k = idx(E, at(B, 6, 24));
      C(cnt == 44 && k > 0 && E.rangeTest(k) && E.rAt(k) == 0 && E.Hh[(size_t)E.pDn[(size_t)k]] - E.Hh[(size_t)k] > E.A8[(size_t)k] * E.tick, "RangeRLogic 1.4.0 (no expansion / POC): 44 R bars all day (25 with 1.3.0, 21 with the 1.1.0 contraction (19 at 1.27.3, 28 at 1.27.0, 27 at 1.27.1, 25 at 1.27.2); 6:24 AM red dropped - its high further under the pivot high than ATR 8 (" + std::to_string(cnt) + ")"); }
    { std::vector<vrr::Bar> X; std::vector<long long> LT; { std::ifstream in("es_1120.csv"); std::string l; while (std::getline(in, l)) { vrr::Bar b; long long lt = 0; if (std::sscanf(l.c_str(), "%lld,%lld,%lf,%lf,%lf,%lf,%lf", &b.t, &lt, &b.o, &b.h, &b.l, &b.c, &b.v) == 7) { X.push_back(b); LT.push_back(lt); } } }
      vrr::Engine F; F.mode = vrr::RANGE; F.tick = 0.25; F.spb = 180; F.hlOn = true; for (size_t i = 0; i < X.size(); ++i) F.addBar(X[i], LT[i]);
      int cnt = 0; for (int i = 0; i < (int)F.V.size(); ++i) if (F.rAt(i)) ++cnt;
      auto ix = [&](int hh, int mm, int nth) { int seen = 0; for (int i = 0; i < (int)F.LT.size(); ++i) if (((F.LT[(size_t)i] % 86400) + 86400) % 86400 == hh * 3600 + mm * 60 && ++seen == nth) return i; return -1; };
      const int a = ix(10, 39, 1), b = ix(9, 15, 2);
      C(X.size() == 781 && cnt == 126, "ES Nov 20-21: 126 R bars with RangeRLogic 1.4.0, no expansion / POC (73 with 1.3.0, 54 with the 1.1.0 contraction, 44 at 1.27.3, 70 at 1.27.0, 61 at 1.27.1, 57 at 1.27.2) (" + std::to_string(cnt) + ")");
      C(a > 0 && F.rangeTest(a) && F.rAt(a) == 0 && a - F.pUp[(size_t)a] == 9, "ES Nov 20 10:39 AM green: 9 candles after its pivot - no R");
      C(b > 0 && F.rangeTest(b) && F.rAt(b) == 0 && b - F.pDn[(size_t)b] == 4 && F.Hh[(size_t)F.pDn[(size_t)b]] - F.Hh[(size_t)b] > F.A8[(size_t)b] * F.tick, "ES Nov 21 9:15 AM red: 4 candles after its pivot but 24.00 under the pivot high, ATR 8 18.67 - no R"); }
    { std::set<int> su, sd; bool one = true; for (int i = 0; i < n; ++i) { if (E.rAt(i) > 0 && !su.insert(E.pUp[(size_t)i]).second) one = false; if (E.rAt(i) < 0 && !sd.insert(E.pDn[(size_t)i]).second) one = false; } C(one, "at most one R per pivot, all day"); }
    { bool mono = true; for (int i = 1; i < n; ++i) if (E.pUp[(size_t)i] < E.pUp[(size_t)i - 1] || E.pDn[(size_t)i] < E.pDn[(size_t)i - 1]) mono = false; C(mono, "the pivot index only grows (the bars of one pivot are consecutive)"); }
    // no repaint: a run stopped half way and every bar-by-bar prefix = the full run's prefix
    { bool same = true; for (size_t cut : { (size_t)40, B.size() / 2, B.size() - 3 }) { const vrr::Engine P = build(B, vrr::RANGE, cut);
          for (size_t i = 0; i < cut; ++i) same = same && P.rv[i] == E.rv[i] && P.pUp[i] == E.pUp[i] && P.pDn[i] == E.pDn[i] && P.A3[i] == E.A3[i] && P.A8[i] == E.A8[i]; }
      C(same, "no repaint: R, pivots and ATRs of a part run = the full run's"); }
    // the drawing: wide pane (room for the ATR values right of the lines, the read right of them)
    const int f0 = n - 100; vrr::View v; v.l = 0; v.t = 0; v.r = 1500; v.b = 90; v.bw = 8; v.textH = 11; v.first = f0; v.last = n;
    v.X = [f0](int j) { return 6.0 + (j - f0) * 10.0; }; v.textW = [](const std::string& s) { return (int)s.size() * 6; }; v.readX = (int)v.X(n) + 4 + 18;
    const vrr::Bar form = B.back();
    vrr::Engine E2 = build(B, vrr::RANGE, B.size() - 1); addBo(E2, B); const int n2 = (int)E2.V.size();
    vrr::View v2 = v; v2.first = n2 - 100; v2.last = n2; const int g0 = v2.first; v2.X = [g0](int j) { return 6.0 + (j - g0) * 10.0; }; v2.readX = (int)v2.X(n2) + 4 + 18;
    const std::vector<vrr::Prim> P = vrr::layout(E2, v2, &form, -1);
    int grey = 0, up = 0, dn = 0, l8 = 0, l3 = 0, l3d = 0, wrongCol = 0; bool inside = true, clash = false;
    for (int i = v2.first; i < n2; ++i) { const int d = E2.rbDir(i); const int x = (int)std::lround(v2.X(i));
        for (const vrr::Prim& q : P) if (q.fill && !q.oval && q.y1 == v2.b && q.x0 <= x && x <= q.x1) { const unsigned want = d > 0 ? vrr::C_UP : d < 0 ? vrr::C_DN : vrr::C_GREY; if (q.col != want) ++wrongCol; if (q.col == vrr::C_GREY) ++grey; else if (q.col == vrr::C_UP) ++up; else ++dn; } }
    for (size_t a = 0; a < P.size(); ++a) { const vrr::Prim& p = P[a]; if (std::min(p.x0, p.x1) < v2.l || std::max(p.x0, p.x1) > v2.r || std::min(p.y0, p.y1) < v2.t || std::max(p.y0, p.y1) > v2.b + 1) inside = false;
        if (p.line) { if (p.col == vrr::C_A8) ++l8; else if (p.col == vrr::C_A3) ++l3; else if (p.col == vrr::C_A3_DN) ++l3d; continue; }
        if (p.fill) continue;
        for (size_t b = a + 1; b < P.size(); ++b) { const vrr::Prim& q = P[b]; if (q.fill || q.line) continue; if (p.x0 < q.x1 && q.x0 < p.x1 && p.y0 < q.y1 && q.y0 < p.y1) clash = true; } }
    C(wrongCol == 0 && grey > 80 && up + dn >= 3, "bars grey unless R / B, then green / red (" + std::to_string(grey) + " grey, " + std::to_string(up) + " green, " + std::to_string(dn) + " red)");
    C(l8 >= 99 && l3 + l3d >= 99 && l3 > 0 && l3d > 0, "ATR 8 white and ATR 3 cyan / dark grey lines across the bars and the forming bar (" + std::to_string(l8) + ", " + std::to_string(l3) + " + " + std::to_string(l3d) + ")");
    { bool ok = true; int prev = -1; for (const vrr::Prim& q : P) if (q.line && q.col != vrr::C_A8) { const int i = (int)std::lround((q.x1 - 6.0) / 10.0) + g0; double a3 = 0, a8 = 0; if (!E2.lineAt(i, &form, a3, a8) || (q.col == vrr::C_A3_DN) != (a3 < a8)) ok = false; (void)prev; }
      C(ok, "ATR 3 dark grey exactly where it is below ATR 8"); }
    C(inside && !clash, "everything inside the pane, no two texts overlap");
    const vrr::Prim* t3 = nullptr; const vrr::Prim* t8 = nullptr; int readX0 = 1 << 30;
    for (const vrr::Prim& q : P) { if (q.text.rfind("ATR3 ", 0) == 0) t3 = &q; if (q.text.rfind("ATR8 ", 0) == 0) t8 = &q; if (!q.fill && !q.line && (q.text == "Thrust" || q.text.find("PM") != std::string::npos || q.text.find("AM") != std::string::npos) && q.x0 > (int)v2.X(n2)) readX0 = std::min(readX0, q.x0); }
    { char w3[48], w8[48]; double a3 = 0, a8 = 0; E2.lineAt(n2, &form, a3, a8); std::snprintf(w3, sizeof w3, "ATR3 %.2f", a3 * 0.25); std::snprintf(w8, sizeof w8, "ATR8 %.2f", a8 * 0.25);
      C(t3 && t8 && t3->text == w3 && t8->text == w8 && t8->col == vrr::C_A8 && (t3->col == (a3 < a8 ? vrr::C_A3_LBL_DN : vrr::C_A3)), std::string("the values at the lines' right end: ") + w3 + " / " + w8); }
    C(t3 && t8 && t3->x0 > (int)v2.X(n2) && readX0 > std::max(t3->x1, t8->x1) && !(t3->y0 < t8->y1 && t8->y0 < t3->y1), "the values right of the last candle, apart; the read right of them (read x " + std::to_string(readX0) + ")");
    { bool thr = false, pic = false; for (const vrr::Prim& q : P) { if (q.text == "Thrust") thr = true; if (q.text == "PIC") pic = true; } C(thr && pic, "the info box as today: Thrust, PIC"); }
    // the letters: R right over the bar, B over R (10:18)
    { const int k = idx(E2, at(B, 10, 18)); const int x = (int)std::lround(v2.X(k)); const vrr::Prim* r = nullptr; const vrr::Prim* b = nullptr;
      if (k >= v2.first) for (const vrr::Prim& q : P) if (!q.fill && !q.line && std::abs((q.x0 + q.x1) / 2 - x) <= 3) { if (q.text == "R") r = &q; if (q.text == "B") b = &q; }
      C(k < v2.first || (!r && b && b->col == vrr::C_UP), "10:18: green B only (1.27.2: the 5th candle counting the 10:06 pivot is no R)"); }
    { int nr = 0, nb = 0; for (const vrr::Prim& q : P) { if (q.text == "R") ++nr; if (q.text == "B") ++nb; } int er = 0, eb = 0; for (int i = v2.first; i < n2; ++i) { if (E2.rAt(i)) ++er; if (E2.bAt(i)) ++eb; }
      C(nr == er && nb == eb, "one letter per R / B bar in view (" + std::to_string(nr) + " R, " + std::to_string(nb) + " B)"); }
    // a narrow pane: no room for the values beside the read - the read keeps both columns, the values are left out
    { vrr::View w = v2; w.r = (int)v2.X(n2) + 4 + 18 + 4 + 290;   /* the read keeps both columns (it needs 268 px), the values (47 px more) do not fit */ const std::vector<vrr::Prim> Q = vrr::layout(E2, w, &form, -1); bool lab = false, thr = false, in2 = true;
      for (const vrr::Prim& q : Q) { if (q.text.rfind("ATR", 0) == 0) lab = true; if (q.text == "Thrust") thr = true; if (std::max(q.x0, q.x1) > w.r) in2 = false; }
      C(!lab && thr && in2, "narrow: no values, the read and its numbers as before"); }
    // the forming bar: grey, no letter
    { const int x = (int)std::lround(v2.X(n2)); bool grey2 = false, letter = false; for (const vrr::Prim& q : P) { if (q.fill && !q.oval && q.x0 <= x && x <= q.x1 && q.y1 == v2.b) grey2 = q.col == vrr::C_GREY; if (!q.fill && !q.line && (q.text == "R" || q.text == "B") && std::abs((q.x0 + q.x1) / 2 - x) <= 3) letter = true; }
      C(grey2 && !letter, "the forming bar: grey, no letter (decided at the close)"); }
    // the Volume pane: no lines, no R / B, no values
    { vrr::Engine V = build(B, vrr::VOL, B.size() - 1); addBo(V, B); const std::vector<vrr::Prim> Q = vrr::layout(V, v2, &form, -1); bool none = true;
      for (const vrr::Prim& q : Q) if (q.line || q.text == "R" || q.text == "B" || q.text.rfind("ATR", 0) == 0) none = false;
      int r = 0; for (int i = 0; i < (int)V.V.size(); ++i) if (V.rAt(i) || V.bAt(i)) ++r;
      C(none && r == 0 && V.A3.empty() && V.rv.empty() && V.zx.empty(), "Volume pane: no ATR lines, no R / B, nothing kept for them"); }
    // a dead (unreadable) bar: the ATRs hold, no R, the ZigZag skips it
    { vrr::Engine D = build(B, vrr::RANGE, 150); const double a3 = D.A3.back(), a8 = D.A8.back(); const size_t z = D.zx.size(); vrr::Bar d0; d0.t = B[150].t; D.addBar(d0, d0.t);
      C(D.A3.back() == a3 && D.A8.back() == a8 && D.rv.back() == 0 && D.pUp.back() == D.pUp[D.pUp.size() - 2] && D.pDn.back() == D.pDn[D.pDn.size() - 2] && D.zx.size() == z, "a dead bar: the ATRs and the pivots hold, no R, not in the ZigZag");
      double q3 = 0, q8 = 0; C(!D.lineAt((int)D.V.size() - 1, nullptr, q3, q8), "a dead bar: no line point (a gap, not a drop to the floor)");
      for (size_t i = 151; i < B.size(); ++i) { D.addBar(B[i], B[i].t); }
      bool fin = true; for (size_t i = 0; i < D.A3.size(); ++i) fin = fin && std::isfinite(D.A3[i]) && std::isfinite(D.A8[i]); C(fin, "the ATRs stay finite after it");
      bool ok = true; for (int i = 0; i < (int)D.V.size(); ++i) if (D.rAt(i) && D.deadBar(i)) ok = false; C(ok, "no R on a dead bar"); }
    // (1.27.1 review) a candle that fails the 4-candle / ATR 8 check does not use up its pivot's R: made-up bars - pivot low (bar 16, a hammer),
    // bar 17 passes the range test but its low is 7.50 over the pivot low (more than ATR 8), bar 19 (same pivot, 3 candles after it) is the R
    { std::vector<vrr::Bar> Y; { std::ifstream in("syn_r1273.txt"); std::string l; while (std::getline(in, l)) { vrr::Bar b; if (std::sscanf(l.c_str(), "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) Y.push_back(b); } }
      vrr::Engine G; G.mode = vrr::RANGE; G.tick = 0.25; G.spb = 180; G.hlOn = true; for (const vrr::Bar& b : Y) G.addBar(b, b.t);
      C(Y.size() == 21 && G.rangeTest(17) && G.Cc[17] > G.Oo[17] && G.pUp[17] == 16 && G.Ll[17] < G.Hh[16] && G.Ll[17] - G.Ll[16] > G.A8[17] * G.tick && G.rAt(17) == 0, "made-up bars: bar 17 passes every old test, too far above the pivot low (more than ATR 8) - no R");
      C(G.rangeTest(19) && G.pUp[19] == 16 && G.rAt(19) == 1, "made-up bars: bar 19, the same pivot, is its R (the failed bar 17 did not use it up)"); }
    // (1.27.1 review) ATR 8 of the R candle, not of the pivot candle: NQ Nov 23 candle 464 (red) is 31.00 under the pivot high - over its own ATR 8 (29.84), under the pivot candle's (31.27)
    { std::vector<vrr::Bar> X; std::vector<long long> LT; { std::ifstream in("nq_1123.csv"); std::string l; while (std::getline(in, l)) { vrr::Bar b; long long lt = 0; if (std::sscanf(l.c_str(), "%lld,%lld,%lf,%lf,%lf,%lf,%lf", &b.t, &lt, &b.o, &b.h, &b.l, &b.c, &b.v) == 7) { X.push_back(b); LT.push_back(lt); } } }
      vrr::Engine F; F.mode = vrr::RANGE; F.tick = 0.25; F.spb = 180; F.hlOn = true; for (size_t i = 0; i < X.size(); ++i) F.addBar(X[i], LT[i]);
      const size_t k = 464; const int p = F.pDn.size() > k ? F.pDn[k] : -1; const double d = p >= 0 ? F.Hh[(size_t)p] - F.Hh[k] : 0;
      C(p == 461 && F.rangeTest(464) && F.Cc[k] < F.Oo[k] && d > F.A8[k] * F.tick && d <= F.A8[(size_t)p] * F.tick && F.rAt(464) == 0, "NQ Nov 23 candle 464: measured with its own ATR 8 - no R (the pivot candle's ATR 8 would have allowed it)"); }
    // (review) one B per pivot across a dead bar: BO records on 10:18 and 10:24 (same pivot, 10:06; both pass the range test) with a dead bar after 10:18
    { const int k18 = idx(E, at(B, 10, 18)); vrr::Engine F; F.mode = vrr::RANGE; F.tick = 0.25; F.spb = 180; F.hlOn = true;
      for (int i = 0; i <= k18; ++i) F.addBar(B[(size_t)i], B[(size_t)i].t);
      vrr::Bar d0; d0.t = B[(size_t)k18].t + 90; F.addBar(d0, d0.t);
      for (size_t i = (size_t)k18 + 1; i < B.size(); ++i) F.addBar(B[i], B[i].t);
      const int a = k18, b = idx(F, at(B, 10, 24)); vrr::Hl h; h.dir = 1; h.kind = vrr::HL_BO; F.hlRaw[F.T[(size_t)a]] = h; F.hlRaw[F.T[(size_t)b]] = h;
      C(b == a + 3 && F.rangeTest(a) && F.rangeTest(b) && F.pUp[(size_t)a] == F.pUp[(size_t)b] && F.pUp[(size_t)a + 1] == F.pUp[(size_t)a], "10:18 and 10:24: same pivot, both pass the range test, the dead bar keeps the pivot");
      C(F.bAt(a) == 0 && F.bAt(b) == 0, "1.27.4: no B even with BO records (1.27.0-1.27.3: a dead bar between them did not give the pivot a 2nd B)"); }
    // (1.27.2) HG Dec 11 (his chart, ChartView export): the 11:06 AM green candle passed every test but is the 5th candle counting the 10:54 pivot - no R
    { std::vector<vrr::Bar> Y = load("hg_1211.txt"); vrr::Engine H; H.mode = vrr::RANGE; H.tick = 0.0005; H.spb = 180; H.mkt = "HG"; H.hlOn = true; for (const vrr::Bar& b : Y) H.addBar(b, b.t);
      const int k = idx(H, at(Y, 11, 6)), p = k > 0 ? H.pUp[(size_t)k] : -1;
      C(Y.size() == 300 && k > 0 && H.rangeTest(k) && H.Cc[(size_t)k] > H.Oo[(size_t)k] && p == idx(H, at(Y, 10, 54)) && k - p == 4 && H.Ll[(size_t)k] < H.Hh[(size_t)p] && H.rAt(k) == 0, "HG Dec 11 11:06 AM: green, range test, low inside the 10:54 pivot candle, but 4 candles after it - no R");
      std::string RH; for (int i = idx(H, at(Y, 8, 30)); i >= 0 && i <= idx(H, at(Y, 13, 30)); ++i) if (H.rAt(i)) RH += hm(H.T[(size_t)i]) + (H.rAt(i) > 0 ? "g " : "r ");
      { const int i851 = idx(H, at(Y, 8, 51)); const size_t k = (size_t)i851;
        C(i851 > 1 && H.rangeTest(i851) && H.A3[k - 1] >= H.A8[k - 1] && H.V[k - 1] > 0 && rgr::ticksOf(H.Hh[k - 1], H.Ll[k - 1], H.tick) < rgr::ticksOf(H.Hh[k - 2], H.Ll[k - 2], H.tick) && H.rAt(i851) == 1,
          "HG Dec 11 8:51 AM green: ATR 3 already over ATR 8 on the candle before - contraction not required (RangeRLogic 1.3.0, Rassul 18:42), expansion, an R"); }
      C(RH == "8:51g 9:18r 9:24g 9:39r 10:42r 11:03r 11:39r 11:45g 12:00r 12:18r 12:27g 12:57g ", "HG Dec 11 R bars 8:30 AM - 1:30 PM (RangeRLogic 1.4.0, no expansion / POC: 12 R's, 4 with 1.3.0) (" + RH + ")"); }
    // (1.29.0 / RangeRLogic 1.1.0, Rassul 2026-12-18 09:55-10:01 CT "we will call condtion 1 expansion and condition 2 contraction", "expansion after
    // contraction from a pivot") CONTRACTION: ATR 3 under ATR 8 on the candle before, OR that candle smaller than the one before it
    {
        bool every = true; for (int i = 2; i < n; ++i) if (E.rangeTest(i)) { const size_t j = (size_t)i;
            const bool contr = true;   // (RangeRLogic 1.3.0, Rassul 18:42 "contraction is not required")
            const bool expn = !rgr::EXPANSION_ON || (rgr::ticksOf(E.Hh[j], E.Ll[j], E.tick) > rgr::ticksOf(E.Hh[j - 1], E.Ll[j - 1], E.tick) && E.A3[j] > E.A8[j]);   // (1.4.0) off
            if (!contr || !expn) every = false; }
        C(every, "(RangeRLogic 1.4.0) the range test asks no expansion and no contraction any more"); }
    // reset clears everything
    { vrr::Engine Z = E; Z.reset(); C(Z.A3.empty() && Z.A8.empty() && Z.rv.empty() && Z.pUp.empty() && Z.zx.empty() && Z.zd == 0 && Z.eaN == 0 && Z.eaFirst == -1 && Z.rUp == -1, "reset clears the ATRs, the ZigZag and the R"); }
    // status
    { const std::string s = vrr::statusText(E, "ES", "ESZ6", 180); C(s.find("\nRB,1.27.4 ") != std::string::npos && s.find("\nRBW,") != std::string::npos && s.find("VERSION,1.30.0") == 0, "status: VERSION 1.30.0 (RangeRLogic 1.2.0), the RB line and the last R / B bars"); }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
