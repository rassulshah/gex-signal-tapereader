// tests_swd/t_pbdiv.cpp - SweepDiv 1.7.0 pullback divergence (Rassul 2026-12-05 11:30 CT): parsePbw, pullDiv, applyPullDiv; on real ES the Price
// Wave 1.49.0 pullbacks (the LRA_PBW_ pairs) through the momentum and MFI oscillators.
// Build: g++ -std=c++17 -fsanitize=address,undefined -Werror -Wall -Wextra -Wno-misleading-indentation -I.. t_pbdiv.cpp -o t && ./t ../tests_sweepcob/es_bars.txt
#include "../SweepCobLogic.h"
#include "../SweepDiv.h"
#include <cstdio>
#include <fstream>
static int ok = 0, bad = 0;
static void C(bool c, const char* m) { if (c) ++ok; else { ++bad; std::printf("FAIL %s\n", m); } }
int main(int argc, char** argv) {
    using namespace swd;
    std::vector<PbWave> W;
    C(parsePbw("5000|100,400,1;700,900,-1;", 5500, W) && W.size() == 2 && W[0].tPrev == 100 && W[0].tPiv == 400 && W[0].dir == 1 && W[1].dir == -1, "parse");
    C(!parsePbw("5000|100,400,1;", 70000, W) && !parsePbw("5000|400,100,1;", -1, W) && !parsePbw("5000|1,2,3;", -1, W) && !parsePbw("x|1,2,1;", -1, W), "stale / backwards / bad side / garbled refused");
    // a pullback up: the earlier high 110 (bar 1), down to 100, the pullback high 110.5 (bar 6); the oscillator 80 at the earlier high, 60 at the pullback high
    std::vector<Bar> B(9); std::vector<double> I = { 50, 80, 40, 20, 30, 50, 60, 40, 30 };
    const double hs[9] = { 105, 110, 106, 101, 103, 107, 110.5, 108, 104 }, ls[9] = { 100, 105, 101, 100, 101, 103, 107, 104, 100 };
    for (int i = 0; i < 9; ++i) { B[(size_t)i].t = 1000 + i * 180; B[(size_t)i].h = hs[i]; B[(size_t)i].l = ls[i]; B[(size_t)i].o = B[(size_t)i].c = (hs[i] + ls[i]) / 2; }
    std::vector<PbWave> X = { { 1000 + 180, 1000 + 6 * 180, 1 } };
    std::vector<PbDiv> D = pullDiv(B, I, X);
    C(D.size() == 1 && D[0].a == 1 && D[0].b == 6 && D[0].col == -1, "higher high, lower oscillator peak: red from the earlier high to the pullback high");
    std::vector<int> col(9, 0); col[3] = 1; applyPullDiv(col, D);
    C(col[1] == 0 && col[2] == -1 && col[3] == 1 && col[6] == -1 && col[7] == 0, "colours the stretch, keeps a sweep divergence's colour");
    I[6] = 85; C(pullDiv(B, I, X).empty(), "a higher oscillator peak: no divergence");
    I[6] = 60; B[6].h = 108.5; C(pullDiv(B, I, X).empty(), "the pullback stopped well short of the earlier high: none");
    B[6].h = 109.2; C(pullDiv(B, I, X).size() == 1, "within 10% of the drop below the earlier high: a test, counted");
    if (argc > 1) {   // real ES: every Price Wave pullback through MOM and MFI
        std::vector<swc::Bar> R; std::ifstream in(argv[1]); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) R.push_back(b);
        swc::Engine E; E.setMarket("ES", 0.25, 180); for (const swc::Bar& x : R) E.addBar(x); const swc::Engine V = swc::liveView(E, nullptr);
        std::vector<Bar> S2; for (const swc::Bar& x : R) { Bar y; y.t = x.t; y.o = x.o; y.h = x.h; y.l = x.l; y.c = x.c; y.v = x.v; S2.push_back(y); }
        std::vector<PbWave> P;
        for (size_t k = 2; k < V.W.size(); ++k) { const swc::Wave& w = V.W[k]; if (!(w.pb || w.tst || w.bkt || w.toi)) continue; const swc::Wave& q = V.W[k - 2]; if (q.dir != w.dir || q.e >= w.e) continue;
            PbWave x; x.tPrev = V.B[(size_t)q.e].t; x.tPiv = V.B[(size_t)w.e].t; x.dir = w.dir; P.push_back(x); }
        for (int kind : { MOM, MFI }) { const std::vector<double> O = osc(S2, kind); const std::vector<PbDiv> Q = pullDiv(S2, O, P); int wrong = 0;
            for (const PbDiv& d : Q) { const bool up = d.col < 0; const double oa = O[(size_t)d.a], ob = O[(size_t)d.b]; (void)oa; (void)ob; if (d.b <= d.a || (up ? S2[(size_t)d.b].h : S2[(size_t)d.b].l) == 0) ++wrong; }
            std::printf("real ES %s: %zu pullbacks, %zu with a divergence, %d wrong\n", kind == MOM ? "MOM" : "MFI", P.size(), Q.size(), wrong);
            C(!P.empty() && !Q.empty() && Q.size() < P.size() && wrong == 0, "real ES: some, not all, pullbacks diverge"); } }
    std::printf("t_pbdiv: %d passed, %d failed\n", ok, bad); return bad ? 1 : 0;
}
