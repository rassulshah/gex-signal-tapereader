// t_sq2640.cpp - Price Wave 2.64.0 (Rassul 2026-12-30 15:27 CT "add the square on the BO badges if they meet rule 4 about Its volume is at least 1.2x the candle before it"): on real candles (argv: market tick file ...)
// every BO / BD / CBO / CBD badge whose candle has 1.2 times the volume of the candle before has its square, no other candle has one; its colour; clear of the circle and of the badges; one a candle
#include "../SweepCobLogic.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
static int P = 0, F = 0; static void ok(bool c, const std::string& t) { if (c) ++P; else { ++F; std::printf("FAIL %s\n", t.c_str()); } }
static double pr(double r) { return r < 9.95 ? std::floor(r * 10 + 0.5) / 10 : std::floor(r + 0.5); }
int main(int ac, char** av) { for (int a0 = 1; a0 + 2 < ac; a0 += 3) { const std::string m = av[a0]; const double tk = std::atof(av[a0 + 1]); std::vector<swc::Bar> X; std::vector<double> pc; { std::ifstream in(av[a0 + 2]); swc::Bar b; double p; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v >> p) { X.push_back(b); pc.push_back(p); } }
    if (X.size() > 2400) { X.erase(X.begin(), X.end() - 2400); pc.erase(pc.begin(), pc.end() - 2400); }
    swc::Engine E; E.setMarket(m, tk, 180); std::vector<double> Q; E.cpocAt = [&](int i) { return i >= 0 && i < (int)Q.size() ? Q[(size_t)i] : NAN; }; E.rr.pocMust = true; for (size_t i = 0; i < X.size(); ++i) { Q.push_back(pc[i]); E.addBar(X[i]); } const swc::Engine D = swc::liveView(E, nullptr);
    std::map<int, int> dir; int vol = 0, off = 0, old = 0; for (const swc::BrkSig& g : D.brk) { dir[g.bar] = g.dir; const double v = X[(size_t)g.bar].v / X[(size_t)g.bar - 1].v, c = X[(size_t)g.bar].c, w = D.VW[(size_t)g.bar]; const swc::RAcc a{ D.B, D.tick }; if (!(pr(v) >= 1.2 - 1e-9)) continue; ++vol; const bool side = g.dir > 0 ? c > w : c < w; if (!side) ++off; if (side && pr(rgr::rangeRatio(D.rr, a, g.bar)) >= 1.2 - 1e-9) ++old; }
    int nb = 0, ns = 0, miss = 0, bad = 0, col = 0, hit = 0, both = 0, dbl = 0, cov = 0, noBadge = 0; for (int end = 160; end < (int)X.size(); end += 80) { swc::View v; v.l = 0; v.t = 0; v.r = 1500; v.b = 700; v.first = end - 160; v.last = end; double lo = 1e18, hi = 0; for (int i = v.first; i <= v.last; ++i) { lo = std::min(lo, X[(size_t)i].l); hi = std::max(hi, X[(size_t)i].h); }
        const double sp = 1440.0 / 161; const int f0 = v.first; v.bw = 12; v.X = [=](int j) { return 25.0 + (j - f0) * sp; }; v.Y = [=](double q) { return 60 + (hi - q) / (hi - lo) * 580; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; }; v.textH = 14; v.lastX = 1465; v.gate = [](long long, int) { return true; };
        std::map<int, swc::Prim> sq, dot; std::set<int> bd; const std::vector<swc::Prim> Z = swc::zigLayout(E, v, nullptr, &D);
        for (const swc::Prim& q : Z) { if (q.k == 6 && q.col != 0x00FFFFFF) { if (sq.count(q.bar)) ++dbl; sq[q.bar] = q; } if (q.k == 5 && q.col != 0x00FFFFFF) dot[q.bar] = q; if (q.k == 1 && (q.s == "BO" || q.s == "BD" || q.s == "CBO" || q.s == "CBD")) bd.insert(q.bar); }
        nb += (int)bd.size(); ns += (int)sq.size();
        for (int i : bd) { const bool w = pr(X[(size_t)i].v / X[(size_t)i - 1].v) >= 1.2 - 1e-9; if (w && !sq.count(i)) ++miss; if (!w && sq.count(i)) ++bad; }
        for (const auto& s : sq) { if (!dir.count(s.first)) { ++bad; continue; } if (!bd.count(s.first)) ++noBadge; if (s.second.col != (dir[s.first] > 0 ? swc::C_UP : swc::C_DN)) ++col;
            for (const swc::Prim& q : Z) if (q.k == 0 && !q.tr && q.x0 <= s.second.x1 && q.x1 >= s.second.x0 && q.y0 <= s.second.y1 && q.y1 >= s.second.y0) { ++cov; break; }
            const auto d = dot.find(s.first); if (d == dot.end()) continue; ++both; if (s.second.y0 - 1 <= d->second.y1 + 1) ++hit; } }
    std::printf("%s: %zu breaks, %d with the volume (%d by the old rule; %d of them on the other side of the VWAP); on the pictures %d badges, %d squares, %d with a circle too, %d where the badge found no room\n", m.c_str(), D.brk.size(), vol, old, off, nb, ns, both, noBadge);
    ok(nb > 60 && ns > 30 && !miss, m + ": every badge with the volume has it (" + std::to_string(miss) + " missing)"); ok(!bad, m + ": no other candle has one (" + std::to_string(bad) + ")"); ok(!col, m + ": its colour"); ok(!hit, m + ": clear of the circle"); ok(!dbl, m + ": one a candle"); ok(cov <= 1, m + ": no badge on a square (" + std::to_string(cov) + ")"); ok(noBadge * 10 <= ns, m + ": where the badge is (no room for it on " + std::to_string(noBadge) + ")"); }
    std::printf("t_sq2640: %d pass, %d fail\n", P, F); return F ? 1 : 0; }
