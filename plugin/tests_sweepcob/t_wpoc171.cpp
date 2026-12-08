// t_wpoc171.cpp - Price Wave 1.71.0 (Rassul 2026-12-08 12:39-12:45 CT "find the first box and the poc will be in it or in the box above it",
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
      chk(swc::wavePocPick(P, 0.25) && P.pocPx == 103.5 && P.pocVol == 60, "P = the biggest row in box 2 or box 3 (103.50), not the 105.75 row");
      std::printf("up P %.2f vol %.0f why %s\n", P.pocPx, P.pocVol, P.why.c_str()); }
    // down Rly 112 -> 100, mirrored: first highlighted box from the origin (the top) going down, P in it or the box below
    { std::vector<std::pair<double,double> > D; for (auto r : R) D.push_back({212 - r.first - 0.25, r.second});
      swc::WavePoc P = mk(-1, D); chk(swc::wavePocPick(P, 0.25) && std::fabs(P.pocPx - (212 - 103.5 - 0.25)) < 1e-9, "bearish mirror: P 108.25");
      std::printf("dn P %.2f\n", P.pocPx); }
    // nothing highlighted in the origin half: the old rule (the biggest row origin -> 50%)
    { std::vector<std::pair<double,double> > F; for (int i = 0; i < 48; ++i) { const double px = 100 + i * 0.25; F.push_back({px, px == 104.25 ? 14.0 : 10.0}); }
      swc::WavePoc P = mk(1, F); chk(swc::wavePocPick(P, 0.25) && P.pocPx == 104.25, "no highlighted box: P = the biggest row origin -> 50% (old rule)"); }
    // a highlighted box only above the 50%: not used
    { std::vector<std::pair<double,double> > G; for (int i = 0; i < 48; ++i) { const double px = 100 + i * 0.25; G.push_back({px, (px >= 109 && px < 110) ? 60.0 : (px == 101.5 ? 12.0 : 10.0)}); }
      swc::WavePoc P = mk(1, G); chk(swc::wavePocPick(P, 0.25) && P.pocPx == 101.5, "a highlighted box above the 50% is ignored"); }
    chk(std::string(swc::VERSION) >= "1.71.0", "version 1.71.0+");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
