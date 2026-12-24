// t_big2162.cpp - Price Wave 2.16.2: biggerMoves() = the bigger moves before the newest wave (Rassul 2026-12-23 14:42 CT "I agree that ps and cr need at least 1 and your recommendation .go")
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <fstream>
#include <ctime>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static double orgOf(const swc::Engine& E, const swc::Wave& w) { return w.origin != 0 ? w.origin : w.dir > 0 ? E.B[(size_t)w.s].l : E.B[(size_t)w.s].h; }
// his words again, the slow way: every older wave of the side, its start beyond the last one, no close beyond that start since
static std::vector<swc::BigMove> ref(const swc::Engine& E, size_t k) {
    std::vector<swc::BigMove> o; const int d = E.W[k].dir; double far = orgOf(E, E.W[k]);
    for (size_t j = k; j-- > 0 && o.size() < 2;) { const auto& w = E.W[j]; if (w.dir != d || !(w.rly || w.cob || w.bko) || w.s < 0 || w.e < 0 || w.e >= (int)E.B.size()) continue; const double g = orgOf(E, w); if (d * (far - g) <= 0) continue;
        bool ok = true; swc::BigMove m; m.org = g; int at = -1; for (int i = w.e; i < (int)E.B.size(); ++i) { const auto& b = E.B[(size_t)i]; if (i > w.e && d * (b.c - g) < 0) ok = false; const double x = d > 0 ? b.h : b.l; if (at < 0 || d * (x - m.ext) > 0) { m.ext = x; at = i; } }
        if (!ok || d * (m.ext - g) <= 0) continue; for (int i = at + 1; i < (int)E.B.size(); ++i) { const double x = d > 0 ? E.B[(size_t)i].l : E.B[(size_t)i].h; if (m.cx == 0 || d * (x - m.cx) < 0) m.cx = x; } o.push_back(m); far = g; }
    return o; }
int main() {
    setvbuf(stdout, NULL, _IONBF, 0);
    struct Fx { const char* f; const char* m; double t; } FX[4] = { { "es3m_align_1211.txt", "ES", 0.25 }, { "eu3m_1216.txt", "EU", 0.00005 }, { "cl3m_1211_1218.txt", "CL", 0.01 }, { "hg3m_1211_1218.txt", "HG", 0.0005 } };
    for (const Fx& fx : FX) { std::vector<swc::Bar> B; { std::ifstream in(fx.f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); } int n = 0, bad = 0, some = 0, two = 0; double us = 0;
        for (size_t c = 700; c <= B.size(); c += 41) { swc::Engine E; E.dayGate = false; /* (2.17.8) */ E.setMarket(fx.m, fx.t, 180); for (size_t i = c > 2600 ? c - 2600 : 0; i < c; ++i) E.addBar(B[i]); const swc::Engine V = swc::liveView(E, nullptr);
            for (size_t k = V.W.size(), z = 0; k-- > 0 && z < 6;) { const auto& w = V.W[k]; if (!(w.rly || w.cob || w.bko) || w.s < 0) continue; ++z; ++n; const std::clock_t a = std::clock(); const auto g = swc::biggerMoves(V, k); us += 1e6 * (std::clock() - a) / CLOCKS_PER_SEC; const auto r = ref(V, k); some += !g.empty(); two += g.size() == 2;
                bool same = g.size() == r.size() && g.size() <= 2; for (size_t i = 0; i < g.size() && same; ++i) same = g[i].org == r[i].org && g[i].ext == r[i].ext && g[i].cx == r[i].cx; double f = orgOf(V, w); for (const auto& m : g) { if (w.dir * (f - m.org) <= 0) same = false; f = m.org; } if (!same) ++bad; } }
        chk(n > 100 && bad == 0 && some > n / 4 && two > 0, std::string(fx.m) + ": " + std::to_string(n) + " waves, " + std::to_string(some) + " with a bigger move, " + std::to_string(two) + " with two, " + std::to_string(bad) + " wrong, " + std::to_string((int)(us / n)) + " us each"); }
    { swc::Engine E; chk(swc::biggerMoves(E, 0).empty(), "no waves: none"); }
    std::printf("%d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
