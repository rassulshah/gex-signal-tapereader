// 2.80.0 (Rassul 2027-01-01 20:07 CT "if the range isnt 1.2 but it increases , we can show a smaller circle"): the small circle = every rule of the circle, but the range under 1.2x normal and bigger than the candle before.
// g++ -std=c++17 -w -O1 -fsanitize=address,undefined -I.. t_sm2800.cpp && ./a.out
#include <cstring>
#include "SweepCobLogic.h"
#include "VolRangeLogic.h"
#include <cstdio>
static int ok = 0, bad = 0; static void chk(bool c, const std::string& s) { c ? ++ok : ++bad; std::printf("%s %s\n", c ? "ok  " : "FAIL", s.c_str()); }
static std::vector<swc::Bar> rd(const char* p) { std::vector<swc::Bar> R; swc::Bar b; long long q; FILE* f = std::fopen(p, "r"); if (!f) return R; while (std::fscanf(f, "%lld %lf %lf %lf %lf %lf %lld", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v, &q) == 7) R.push_back(b); std::fclose(f); return R; }
static long long at(int d, int h, int m) { return 1798588800LL + (d - 30) * 86400LL + h * 3600 + m * 60; }
static int ix(const swc::Engine& E, long long t) { for (size_t i = 0; i < E.B.size(); ++i) if (E.B[i].t == t) return (int)i; return -1; }
int main() {
    const char* F[] = { "gc_1231.txt", "es_1231.txt", "cl_1231.txt" }, *M[] = { "GC", "ES", "CL" }; const double T[] = { .1, .25, .01 };
    for (int k = 0; k < 3; ++k) { const auto B = rd(F[k]); swc::Engine E; E.setMarket(M[k], T[k], 180); E.rr.pocMust = true; vrr::Engine R; R.mode = vrr::RANGE; R.tick = T[k]; R.spb = 180; R.mkt = M[k]; R.hlOn = true; std::vector<int> then; int full0 = 0;
        for (const auto& b : B) { E.addBar(b); vrr::Bar z; z.t = b.t; z.o = b.o; z.h = b.h; z.l = b.l; z.c = b.c; z.v = b.v; R.addBar(z); const int i = (int)E.B.size() - 1; then.push_back(E.rr.sAt(i) ? swc::bsSmall(swc::liveView(E, nullptr), i) : 0); }
        const swc::Engine V = swc::liveView(E, nullptr); const int n = (int)V.B.size(); int uP = -1, uN = -1, mP = -1, mN = -1, off = 0, small = 0, full = 0, shown = 0, moved = 0, rng = 0, two = 0; const swc::RAcc A{ V.B, V.tick };
        for (int i = 0; i < n; ++i) { const swc::Bar& b = V.B[i]; int w = 0, s = 0; const int d = b.c > b.o ? 1 : b.c < b.o ? -1 : 0, p = d > 0 ? V.rr.pUp[i] : V.rr.pDn[i]; int& u = d > 0 ? uP : uN; int& m = d > 0 ? mP : mN;
            if (i > 0 && d && p >= 0 && p != u && i - p <= 3) { const double a8 = V.rr.A8[i - 1]; const long long r1 = std::llround((b.h - b.l) / T[k]), r0 = std::llround((V.B[i - 1].h - V.B[i - 1].l) / T[k]), dist = d > 0 ? std::llround((b.l - V.B[p].l) / T[k]) : std::llround((V.B[p].h - b.h) / T[k]), c2 = 2 * std::llround(b.c / T[k]), m2 = std::llround(b.h / T[k]) + std::llround(b.l / T[k]);
                const bool warm = V.rr.eaFirst >= 0 && i - 1 - V.rr.eaFirst >= 7 && a8 > 0, rest = warm && V.B[i - 1].v > 0 && std::floor(b.v / V.B[i - 1].v * 10 + .5) >= 12 && (d > 0 ? b.l < V.B[p].h : b.h > V.B[p].l) && dist < a8 - 1e-9 && (d > 0 ? c2 > m2 : c2 < m2);
                if (rest && std::floor(r1 / a8 * 10 + .5) >= 12) { w = d; u = p; } else if (rest && r1 > r0 && p != m) { s = d; m = p; } }
            off += w != V.rr.rAt(i) || s != V.rr.sAt(i); full += w != 0; small += s != 0; shown += swc::bsSmall(V, i) != 0; moved += then[i] != swc::bsSmall(V, i); rng += (i < (int)R.rv.size() ? R.rv[i] : 0) != w; two += w && s; }
        chk(n > 1000 && off == 0 && small > 20, std::string(M[k]) + ": " + std::to_string(full) + " triggers, " + std::to_string(small) + " small ones (" + std::to_string(shown) + " with a small circle); by hand " + std::to_string(off) + " different");
        chk(moved == 0, std::string(M[k]) + ": " + std::to_string(moved) + " changed after their close"); chk(rng == 0 && two == 0, std::string(M[k]) + ": the Range pane colours the full ones only; no candle is both"); chk(V.rr.sm.size() == V.rr.rv.size(), "one entry a candle");
        if (k == 0) { const int i = ix(V, at(30, 20, 15)), j = ix(V, at(30, 20, 3)); chk(i > 0 && swc::bsSmall(V, i) == 1 && swc::bsSide(V, i) == 0, "gold 8:15 PM: the small green circle"); chk(j > 0 && swc::bsSide(V, j) == 1 && swc::bsSmall(V, j) == 0, "gold 8:03 PM: the full one");
            swc::View v; v.l = 0; v.r = 1400; v.b = 600; v.bw = 15; v.first = i - 50; v.last = i + 50; double lo = 1e9, hi = -1e9; for (int x = v.first; x <= v.last; ++x) lo = std::min(lo, V.B[x].l), hi = std::max(hi, V.B[x].h); v.X = [=](int x) { return 20.0 + (x - v.first) * 13; }; v.Y = [=](double p) { return 560 - (p - lo) / (hi - lo) * 500; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; }; E.rrGate = true;
            int dot[2] = { 0, 0 }, wI = 0, wJ = 0, buyI = 0; for (const swc::Prim& p : swc::zigLayout(E, v, nullptr)) { if (p.k == 5 && p.bar == i) { ++dot[0]; wI = std::max(wI, p.x1 - p.x0 + 1); } if (p.k == 5 && p.bar == j) { ++dot[1]; wJ = std::max(wJ, p.x1 - p.x0 + 1); } if (p.k == 1 && p.bar == i && (p.s == "Buy" || p.s == "Sell")) ++buyI; }
            chk(dot[0] == 2 && dot[1] == 2 && wI == 7 && wJ == 11, "drawn: " + std::to_string(wI) + " px against " + std::to_string(wJ) + ", both with the white edge"); chk(buyI == 0, "no Buy badge on a small one"); } }
    for (int bw = 1; bw < 60; ++bw) if (swc::dotSmallR(bw) < 1 || swc::dotSmallR(bw) >= swc::dotR(bw)) { chk(false, "the small one is smaller at every zoom"); break; } chk(swc::bsSmall(swc::Engine(), 0) == 0 && swc::bsSmall(swc::Engine(), -1) == 0, "no candles: none");
    std::printf("%d passed, %d failed\n", ok, bad); return bad; }
