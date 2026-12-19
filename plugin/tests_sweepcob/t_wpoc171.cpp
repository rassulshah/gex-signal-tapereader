// t_wpoc171.cpp - (2.12.4: P is now the busiest price 50-80%, the expectations below updated) Price Wave 1.71.0 (Rassul 2026-12-08 12:39-12:45 CT "find the first box and the poc will be in it or in the box above it",
// "its the first box from the low (origin) going up"): P = the biggest row in the first highlighted box from the origin or the box after it
#include "../SweepCobLogic.h"
#include <cstdio>
#include <string>
static int np = 0, nf = 0; static void chk(bool c, const char* m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m); } }
static swc::WavePoc mk(int dir, const std::vector<std::pair<double,double> >& rows) { swc::WavePoc P; P.dir = dir; P.org = dir > 0 ? 100 : 112; P.ext = dir > 0 ? 112 : 100; P.rows = rows; return P; }
int main() {
    // up Rly 100 -> 112: 12 boxes of 1.0; box 2 (102-103) jumps 4x over box 1 (cyan); a big row at 105.75 (box 5, under the 50% at 106)
    std::vector<std::pair<double,double> > R;
    for (int i = 0; i < 48; ++i) { const double px = 100 + i * 0.25; double v = 10; if (px >= 102 && px < 103) v = 40; if (px >= 103 && px < 104) v = 30; R.push_back({px, v}); }
    for (auto& r : R) if (r.first == 103.5) r.second = 60; if (true) for (auto& r : R) if (r.first == 105.75) r.second = 200;
    { swc::WavePoc P = mk(1, R); const auto B = swc::waveBoxes(P); chk(B.size() == 12 && B[2].kind != 0 && B[0].kind == 0 && B[1].kind == 0, "box 2 is the first highlighted box from the origin");
      chk(swc::wavePocPick(P, 0.25) && P.pocPx == 105.75 && P.pocVol == 200, "(2.12.4) P = the busiest price 50-80%: the 105.75 row (52% back); the boxes no longer pick P");
      std::printf("up P %.2f vol %.0f why %s\n", P.pocPx, P.pocVol, P.why.c_str()); }
    // down Rly 112 -> 100, mirrored: first highlighted box from the origin (the top) going down, P in it or the box below
    { std::vector<std::pair<double,double> > D; for (auto r : R) D.push_back({212 - r.first - 0.25, r.second});
      swc::WavePoc P = mk(-1, D); chk(swc::wavePocPick(P, 0.25) && std::fabs(P.pocPx - (212 - 103.5 - 0.25)) < 1e-9, "bearish mirror: P 108.25 ((2.12.4) the mirror shifts rows a quarter: the 200-lot row lands exactly on the 50%, 106.00, which does not count)");
      std::printf("dn P %.2f\n", P.pocPx); }
    // nothing highlighted in the origin half: the old rule (the biggest row origin -> 50%)
    { std::vector<std::pair<double,double> > F; for (int i = 0; i < 48; ++i) { const double px = 100 + i * 0.25; F.push_back({px, px == 104.25 ? 14.0 : 10.0}); }
      swc::WavePoc P = mk(1, F); chk(swc::wavePocPick(P, 0.25) && P.pocPx == 104.25, "no highlighted box: P = the biggest row origin -> 50% (old rule)"); }
    // a highlighted box only above the 50%: not used
    { std::vector<std::pair<double,double> > G; for (int i = 0; i < 48; ++i) { const double px = 100 + i * 0.25; G.push_back({px, (px >= 109 && px < 110) ? 60.0 : (px == 101.5 ? 12.0 : 10.0)}); }
      swc::WavePoc P = mk(1, G); chk(swc::wavePocPick(P, 0.25) && P.pocPx == 105.75, "(2.12.4) the box above the 50% is ignored and 101.5 is 87.5% back: equal rows in 50-80%, the one nearest the 50% (105.75)"); }
    // (1.84.1) the box above reaches past the 50%: its rows above the 50% are not used (Rassul 2026-12-10 19:46 CT, the HG 7:06 PM Rly)
    // HG 5.4865 -> 5.5260 (IRT's box totals 79 96 37 30 35 119 145 501 ...): the cyan box 5.5030-5.5063 holds 5.5050 (33 lots); the box above
    // holds 5.5085 (43) above the 50% at 5.5063 -> P 5.5050 (his yellow line)
    { std::vector<std::pair<double,double> > H = { {5.4865,35},{5.4870,9},{5.4885,6},{5.489,29},{5.4895,4},{5.49,27},{5.4905,14},{5.491,20},{5.4915,14},{5.492,10},{5.4925,11},{5.493,22},
        {5.4935,8},{5.494,3},{5.4945,6},{5.495,10},{5.4955,8},{5.496,10},{5.4965,4},{5.497,6},{5.4975,4},{5.498,8},{5.4985,8},{5.499,4},{5.4995,6},{5.5,10},{5.5005,4},{5.501,4},{5.5015,3},{5.502,4},{5.5025,8},
        {5.503,9},{5.5035,10},{5.504,17},{5.5045,22},{5.505,33},{5.5055,9},{5.506,19},{5.507,1},{5.5075,6},{5.508,41},{5.5085,43},{5.509,23},{5.5095,25},{5.51,182},{5.513,300},{5.515,277},{5.52,300},{5.525,138} };
      swc::WavePoc P; P.dir = 1; P.org = 5.4865; P.ext = 5.526; P.rows = H; const auto B = swc::waveBoxes(P);
      chk(B.size() == 12 && B[5].kind == 2, "HG: box 6 (5.5030-5.5063) is the first highlighted (a cyan jump)");
      chk(swc::wavePocPick(P, 0.0005) && std::fabs(P.pocPx - 5.505) < 1e-9 && P.pocVol == 33, "HG: P 5.5050 (33), not 5.5085 (43, above the 50%)");
      std::printf("HG P %.4f vol %.0f\n", P.pocPx, P.pocVol);
      swc::WavePoc Q = P; for (auto& r : Q.rows) { r.first = 5.526 + 5.4865 - r.first; } Q.dir = -1; Q.org = 5.526; Q.ext = 5.4865;   // the Cob mirror
      chk(swc::wavePocPick(Q, 0.0005) && std::fabs(Q.pocPx - (5.526 + 5.4865 - 5.505)) < 1e-9, "HG Cob mirror: P at the mirrored 5.5050"); }
    chk(std::string(swc::VERSION) >= "1.84.1", "version 1.84.1+");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
