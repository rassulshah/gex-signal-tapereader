// 2.78.0 (Rassul 2027-01-01 19:18 CT "remove the rule about the poc"): the trigger of the circle, the Buy / Sell and the Range pane's coloured bars does not look at the candle's own POC.
// g++ -std=c++17 -w -O2 -I.. t_poc2780.cpp && ./a.out ; the rule before: -DRGR_DS_POC=true
#include <cstring>
#define SWC_BS_HOUR 1   // the rule before 2.79.0: the hourly candle too, no Rly pullback (t_rp2790 tests the new one)
#define SWC_BS_RLY 0
#include "SweepCobLogic.h"
#include <cstdio>
static int ok = 0, bad = 0; static void chk(bool c, const std::string& s) { c ? ++ok : ++bad; std::printf("%s %s\n", c ? "ok  " : "FAIL", s.c_str()); }
struct Row { swc::Bar b; long long poc; };
static std::vector<Row> rd(const char* p) { std::vector<Row> R; Row r; FILE* f = std::fopen(p, "r"); if (!f) return R; while (std::fscanf(f, "%lld %lf %lf %lf %lf %lf %lld", &r.b.t, &r.b.o, &r.b.h, &r.b.l, &r.b.c, &r.b.v, &r.poc) == 7) R.push_back(r); std::fclose(f); return R; }
static long long at(int d, int h, int m) { return 1798588800LL + (d - 30) * 86400LL + h * 3600 + m * 60; }   // December 2026, the chart's own clock
// mode 0 = the POCs are known, 1 = none is, and the host says it must be (pocMust)
static void run(swc::Engine& E, const std::vector<Row>& R, const char* m, double tick, int mode, int& asked) {
    E.setMarket(m, tick, 180); E.rr.pocMust = true; E.cpocAt = [&, tick, mode](int i) { ++asked; return mode || i < 0 || i >= (int)R.size() || R[i].poc <= 0 ? NAN : R[i].poc * tick; };
    for (const Row& r : R) E.addBar(r.b); }
static int ix(const swc::Engine& E, long long t) { for (size_t i = 0; i < E.B.size(); ++i) if (E.B[i].t == t) return (int)i; return -1; }
int main() {
    auto C = rd("cl_1231.txt"), S = rd("es_1231.txt"); chk(C.size() > 1000 && S.size() > 1000, "the candles: crude " + std::to_string(C.size()) + ", ES " + std::to_string(S.size()));
    for (Row& r : C) if (r.b.t == at(30, 20, 3)) r.poc = 7846;   // the order-by-order record: 42 lots at 78.46, 41 at 78.47
    int a0 = 0, a1 = 0, a2 = 0; swc::Engine E, N, Q; run(E, C, "CL", .01, 0, a0); run(N, C, "CL", .01, 1, a1); run(Q, S, "ES", .25, 0, a2);
    const int i = ix(E, at(30, 20, 3)), j = ix(E, at(31, 11, 36)), k = ix(Q, at(31, 13, 42));
    chk(i > 0 && std::llround(E.B[i].c * 100) == 7846, "crude 8:03 PM closed at 78.46, exactly its own POC");
#if defined(OLD_POC)
    chk(E.rr.rAt(i) == 0 && swc::bsSide(E, i) == 0, "the rule before: no trigger on it"); chk(a0 > 0, "the rule before: the POC is asked for"); chk(!N.rr.pend.empty(), "the rule before: a candle without a POC waits");
#else
    chk(E.rr.rAt(i) == 1 && swc::bsSide(E, i) == 1, "it is a trigger now, above the VWAP, its hour green: the green circle");
    chk(a0 == 0 && a1 == 0, "no candle's POC is asked for (" + std::to_string(a0) + ", " + std::to_string(a1) + ")"); chk(E.rr.pend.empty() && N.rr.pend.empty(), "no candle waits for a POC");
    chk(E.rr.rv == N.rr.rv, "the same triggers with and without the POCs loaded");
    // the whole rule again, by hand
    for (const swc::Engine* e : { &E, &Q }) { int n = 0, diff = 0, up = -1, dn = -1; const swc::RAcc A{ e->B, e->tick }; for (int x = 0; x < (int)e->B.size(); ++x) { const swc::Bar& b = e->B[x]; int want = 0; if (x > 0) { const int d = b.c > b.o ? 1 : b.c < b.o ? -1 : 0, p = d > 0 ? e->rr.pUp[x] : e->rr.pDn[x]; int& u = d > 0 ? up : dn;
            if (d && p >= 0 && p != u && x - p <= 3) { const double T = e->tick, rg = std::llround((b.h - b.l) / T), vr = e->B[x - 1].v > 0 ? b.v / e->B[x - 1].v : 0, rr = e->rr.A8[x - 1] > 0 ? rg / e->rr.A8[x - 1] : 0; const bool warm = e->rr.eaFirst >= 0 && x - 1 - e->rr.eaFirst >= 7;
                const double dist = d > 0 ? std::llround((b.l - e->B[p].l) / T) : std::llround((e->B[p].h - b.h) / T);
                if (warm && std::floor(vr * 10 + .5) >= 12 && std::floor(rr * 10 + .5) >= 12 && (d > 0 ? b.l < e->B[p].h : b.h > e->B[p].l) && dist < e->rr.A8[x - 1] - 1e-9 && (d > 0 ? 2 * std::llround(b.c / T) > std::llround(b.h / T) + std::llround(b.l / T) : 2 * std::llround(b.c / T) < std::llround(b.h / T) + std::llround(b.l / T))) { want = d; u = p; } } }
            n += want != 0; diff += want != e->rr.rAt(x); } chk(n > 20 && diff == 0, "every trigger by hand: " + std::to_string(n) + ", " + std::to_string(diff) + " different"); }
    chk(k > 0 && Q.rr.rAt(k) == 1 && Q.B[k].c < Q.VW[k] && swc::bsSide(Q, k) == 0, "ES 1:42 PM: a trigger under the VWAP, no circle (the VWAP rule stays)");
    chk(j > 0 && E.rr.rAt(j) == -1 && swc::hrCandle(E, j) == 1 && swc::bsSide(E, j) == 0, "crude 11:36 AM: a red trigger in a green hour, no circle (the hourly rule stays)");
    {   swc::View v; v.l = 0; v.r = 1400; v.b = 600; v.bw = 9; v.first = i - 60; v.last = i + 60; double lo = 1e9, hi = -1e9; for (int x = v.first; x <= v.last; ++x) lo = std::min(lo, E.B[x].l), hi = std::max(hi, E.B[x].h);
        v.X = [=](int x) { return 20.0 + (x - v.first) * 11; }; v.Y = [=](double p) { return 560 - (p - lo) / (hi - lo) * 500; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; }; E.rrGate = true; int here = 0;
        for (const swc::Prim& p : swc::zigLayout(E, v, nullptr)) if (p.k != 1 && p.k != 2 && p.bar == i) ++here; chk(here > 0, "the circle is drawn on it (" + std::to_string(here) + ")"); }
#endif
    std::printf("%d passed, %d failed\n", ok, bad); return bad; }
