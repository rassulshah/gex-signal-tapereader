// t_lvr170.cpp - LevelsProfLogic 1.7.0 (Rassul 2026-12-29 18:25 CT "add the ratio to the levels also"): the strike's ratio beside every level. His gold and ES files of that evening.
#include "../LevelsProfLogic.h"
#include <cstdio>
#include <fstream>
#include <random>
static int P = 0, F = 0; static void ck(bool c, const std::string& n) { if (c) ++P; else { ++F; std::printf("FAIL %s\n", n.c_str()); } }
static kol::Grid load(const char* p) { std::ifstream f(p); std::string l; kol::Parser Q; while (std::getline(f, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); Q.line(l); } return Q.finish(); }
static int tw(const std::string& s, int pt, bool) { return (int)std::lround(s.size() * pt * 1.33 * 0.58); }
static double putOf(const kol::Grid& G, double k) { for (size_t i = 0; i < G.k.size(); ++i) if (std::fabs(G.k[i] - k) < 1e-6) return std::max(0.0, G.oiP[i]) + std::max(0.0, G.put[i]); return 0; }
static double callOf(const kol::Grid& G, double k) { for (size_t i = 0; i < G.k.size(); ++i) if (std::fabs(G.k[i] - k) < 1e-6) return std::max(0.0, G.oiC[i]) + std::max(0.0, G.vol[i] - G.put[i]); return 0; }
struct Sc { double last, lo, hi, win; std::vector<std::pair<const char*, double> > lv; double close1 = std::nan(""); int L = 1000, R = 1194; };
static lvp::Out run(const kol::Grid& G, const Sc& s, kol::Walls* wo = nullptr, bool typ = true) {
    std::vector<double> kp; std::vector<lvp::Lvl> lv; for (const auto& x : s.lv) { kp.push_back(x.second); lvp::Lvl v; v.name = x.first; v.px = x.second; lv.push_back(v); }
    kol::Walls w = kol::walls(G, kp, s.last, std::nan(""), std::nan(""), s.win); if (wo) *wo = w; lvp::In in; in.G = &G; in.last = s.last; in.L = s.L; in.R = s.R; in.top = 20; in.bot = 720; in.gridTime = "3:59 PM"; in.ps = w.ps.c; in.cr = w.cr.c; if (!in.ps.show()) in.ps.on = false; if (!in.cr.show()) in.cr.on = false;
    if (typ) { in.typP = w.typP; in.typC = w.typC; } in.close1 = s.close1; in.atr = 2; return lvp::layout(in, lv, [&](double p) { return (int)std::lround(20 + (s.hi - p) / (s.hi - s.lo) * 700); }, tw); }
static const lvp::Item* at(const lvp::Out& o, const std::string& t, int x) { for (const lvp::Item& i : o.items) if (i.k == 1 && i.align == 2 && i.s == t && i.l == x) return &i; return nullptr; }
static bool isR(const std::string& s) { return s.size() > 1 && s.back() == 'x' && s.find_first_not_of("0123456789.x") == std::string::npos; }
int main() {
    const kol::Grid G = load("lvr_gc_1229.csv"), E = load("lvr_es_1229.csv"); ck(G.ok() && E.ok(), "the files"); const int cx = 1000 + 4 + lvp::NAME_W + 2 + lvp::BADGE_W / 2;
    // his gold chart at 6:25 PM: price 3555.1, PDL on the 3560 row, PFL on 3550 (the PS)
    Sc g{ 3555.1, 3543, 3570, 0, { { "PDL", 3560.4 }, { "PFL+", 3549.6 } } }; kol::Walls w; lvp::Out o = run(G, g, &w); ck(o.ok && w.ps.c.k == 3550, "gold: PS 3550"); ck(o.lvR == 1 && o.lvRhid == 0, "one ratio: the PDL's; the PFL's strike has the PS's");
    const std::string tC = lvp::sizeText(callOf(G, 3560) / w.typC), tP = lvp::sizeText(putOf(G, 3560) / w.typP); const lvp::Item* q = at(o, tC, cx); ck(q && q->t == (int)std::lround(20 + (3570 - 3560.0) / 27 * 700), "PDL over price: 3560's calls, on its row: " + tC);
    // price over it: its puts, bold green
    g.last = 3562; o = run(G, g, &w); { const std::string t = lvp::sizeText(putOf(G, 3560) / w.typP); if (w.ps.c.k == 3560) { ck(o.lvR == 1, "3560 is the PS then, the PFL's strike keeps a ratio"); } else { q = at(o, t, cx); ck(q && q->bold && q->col == lvp::C_PUT, "price over PDL: its puts " + t); } }
    // price on the strike: the last closed candle decides
    Sc c{ 3560.2, 3543, 3590, 0, { { "A", 3575 }, { "B", 3560 } } }; for (double cl : { 3558.0, 3563.0 }) { c.close1 = cl; c.last = 3575.3; c.close1 = cl < 3560 ? 3574 : 3577; const lvp::Out z = run(G, c, &w); if (w.cr.c.k == 3575 || w.ps.c.k == 3575) continue; const bool put = c.close1 >= 3575; const std::string t = lvp::sizeText(put ? putOf(G, 3575) / w.typP : callOf(G, 3575) / w.typC); ck(at(z, t, cx) != nullptr, std::string("on the strike: ") + (put ? "closed over = puts " : "closed under = calls ") + t); }
    ck(run(G, g, nullptr, false).lvR == 0, "no average strike known: none"); 
    // the average = the plain mean of the strikes within 8 usual steps of price (no expected move given)
    { double s = 0, d = 0; int n = 0, m = 0; const double u = kol::usualStep(G.k); kol::Walls v = kol::walls(G, {}, 3555.1); for (size_t i = 0; i < G.k.size(); ++i) if (std::fabs(G.k[i] - 3555.1) <= 8 * u + 1e-6) { const double p = putOf(G, G.k[i]), a = callOf(G, G.k[i]); if (p > 0) { s += p; ++n; } if (a > 0) { d += a; ++m; } } ck(n && std::fabs(v.typP - s / n) < 1e-6 && std::fabs(v.typC - d / m) < 1e-6 && std::fabs(v.ps.c.typical - v.typP) < 1e-9, "the PS / CR's own yardstick"); }
    // any zoom, any levels: nothing over the PS / CR, its ratio or another ratio; one a row at most, never where no level is
    std::mt19937 r(5); int seen = 0, hid = 0, bad = 0, both = 0; for (int it = 0; it < 6000; ++it) { const kol::Grid& H = it % 2 ? G : E; const double mid = it % 2 ? 3555 : 7450, st = 5; Sc s; s.last = mid + (int)(r() % 60) - 30 + 0.25; const double span = 10 + r() % 140; s.lo = s.last - span * (0.3 + (r() % 40) / 100.0); s.hi = s.lo + span; s.win = r() % 3 ? 30 + r() % 40 : 0; const int n = (int)(r() % 9); for (int k = 0; k < n; ++k) s.lv.push_back({ "PDL", s.last + ((int)(r() % 200) - 100) * 0.25 * span / 25 }); s.close1 = s.last + (int)(r() % 9) - 4; (void)st;
        const lvp::Out z = run(H, s); if (!z.ok) continue;
        std::vector<std::pair<int, int> > b; int nr = 0; for (const lvp::Item& i : z.items) if (i.l == cx && i.k == 1 && i.align == 2 && (isR(i.s) || i.s == "PS" || i.s == "CR")) { b.push_back({ i.t - 7, i.t + 7 }); nr += isR(i.s); if (i.t < z.bandTop - 8 || i.t > z.bandBot + 8) ++bad; }
        if (nr != z.lvR + z.ps + z.cr) ++bad; if (z.lvR + z.ps + z.cr > z.rows) ++bad; if (n == 0 && z.lvR) ++bad; seen += z.lvR; hid += z.lvRhid; both += z.lvR > 0 && z.ps + z.cr > 0;
        // the level ratios against everything (a PS and a CR on neighbours of a tight grid may still touch, as before)
        for (size_t a = 0; a < b.size(); ++a) for (size_t c2 = a + 1; c2 < b.size(); ++c2) if (b[a].first < b[c2].second - 1 && b[c2].first < b[a].second - 1 && z.ps + z.cr < 2) ++bad; }
    std::printf("  random: level ratios %d, left out %d, with a PS / CR %d, bad %d\n", seen, hid, both, bad); ck(bad == 0 && seen > 2000 && both > 500, "random zooms");
    std::printf("t_lvr170: %d pass, %d fail\n", P, F); return F ? 1 : 0; }
