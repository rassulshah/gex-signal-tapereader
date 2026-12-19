// t_pin2123.cpp - Price Wave 2.12.3 (Rassul 2026-12-18 20:13 CT "are you sure it doesnt find the poc in a highlighted box ?", 20:2x "i thought the idea
// was to use the highlighted box", 20:56 "lets update the poc to be within the box"): wavePocPick takes P from INSIDE the first highlighted box (was:
// that box or the plain box above it), and the 80% rule moves P inside the next highlighted box only. The Block Profile tool uses the same pick.
// GC Fri 12/18 3:27 -> 3:57 PM Rly, 3667.4 -> 3677.3: IRT's 1-minute footprint volume at price for its candles (860 lots).
// On 2.12.2 (the box above counted) the P checks fail: 3670.3, its mirror and 103.5.
#include "../SweepCobLogic.h"
#include <cstdio>
#include <string>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
int main() {
    chk(std::string(swc::VERSION) == "2.12.3", std::string("Price Wave ") + swc::VERSION);
    const std::vector<std::pair<double, double> > R = { {3667.4,1},{3667.5,2},{3667.6,3},{3667.7,4},{3667.9,1},{3668.5,2},{3668.7,3},{3668.8,1},{3668.9,4},{3669.0,5},{3669.1,5},{3669.2,7},{3669.3,6},{3669.4,5},{3669.5,4},{3669.6,4},{3669.7,8},{3669.8,3},{3669.9,1},{3670.3,9},{3670.4,5},{3670.5,1},{3670.6,3},{3670.7,5},{3670.8,4},{3670.9,1},{3671.0,17},{3671.2,1},{3671.3,3},{3671.4,16},{3671.5,11},{3671.6,5},{3671.7,6},{3671.8,1},{3671.9,7},{3672.0,19},{3672.1,2},{3672.2,4},{3672.3,2},{3672.4,5},{3672.5,2},{3672.6,2},{3672.7,5},{3672.8,9},{3672.9,14},{3673.0,25},{3673.1,17},{3673.2,15},{3673.3,12},{3673.4,15},{3673.5,24},{3673.6,14},{3673.7,7},{3673.8,7},{3673.9,15},{3674.0,12},{3674.1,8},{3674.2,6},{3674.3,16},{3674.4,22},{3674.5,10},{3674.6,21},{3674.7,33},{3674.8,11},{3674.9,21},{3675.0,26},{3675.1,22},{3675.2,33},{3675.3,19},{3675.4,31},{3675.5,18},{3675.6,30},{3675.7,16},{3675.8,4},{3675.9,5},{3676.0,12},{3676.1,6},{3676.2,4},{3676.3,5},{3676.4,8},{3676.5,29},{3676.6,20},{3676.7,5},{3676.8,10},{3676.9,14},{3677.0,1},{3677.2,2},{3677.3,1} };
    swc::WavePoc P; P.dir = 1; P.org = 3667.4; P.ext = 3677.3; P.rows = R;
    const std::vector<swc::WaveBox> B = swc::waveBoxes(P); double tot = 0; for (const auto& r : R) tot += r.second;
    chk(B.size() == 12 && tot == 860, "12 boxes, 860 lots");
    int fb = -1; for (int i = 0; i < 6; ++i) if (B[(size_t)i].kind != 0) { fb = i; break; }
    chk(fb == 2 && B[2].kind == 2 && B[3].kind == 0, "the first highlighted box from the origin is box 3 (3669.05-3669.88, a cyan jump); box 4 above it is plain");
    const bool okP = swc::wavePocPick(P, 0.1);
    chk(okP && std::fabs(P.pocPx - 3669.7) < 1e-6 && P.pocVol == 8, "P 3669.7 (8 lots) inside the cyan box - was 3670.3 (9 lots) in the plain box above (" + std::to_string(P.pocPx) + ")");
    { const double lo = B[2].lo, hi = B[2].hi; chk(P.pocPx >= lo && P.pocPx < hi, "P is inside the highlighted box"); }
    chk((P.ext - P.pocPx) / (P.ext - P.org) <= 0.8 + 1e-9 && P.pocPx <= P.r38 + 1e-9, "P is 77% back: inside 50-80%, not moved");
    // bearish mirror: the same rows flipped around the wave
    { swc::WavePoc Q; Q.dir = -1; Q.org = 3677.3; Q.ext = 3667.4; for (const auto& r : R) Q.rows.push_back({3677.3 + 3667.4 - r.first, r.second});
      chk(swc::wavePocPick(Q, 0.1) && std::fabs(Q.pocPx - (3677.3 + 3667.4 - 3669.7)) < 1e-6, "bearish mirror: P at the mirrored 3675.0"); }
    // the 80% rule moves P INTO the next highlighted box: up wave 100 -> 112 (boxes of 1.0), box 2 (101-102) highlighted with its busiest price 101.5
    // 87.5% back -> the next highlighted box, box 3 (102-103): its busiest 102.5 (30 lots, 79% back). The plain box 4 above it holds 103.5 (35 lots) -
    // the old rule (that box or the box after it) took 103.5; now P = 102.5, inside the highlighted box
    { std::vector<std::pair<double, double> > T; for (int i = 0; i < 48; ++i) T.push_back({100 + i * 0.25, 4.0});
      for (auto& r : T) { if (r.first == 100.25) r.second = 30; if (r.first == 101.5) r.second = 50; if (r.first >= 102 && r.first < 103) r.second = 25; if (r.first == 102.5) r.second = 30; if (r.first == 103.5) r.second = 35; }
      swc::WavePoc Z; Z.dir = 1; Z.org = 100; Z.ext = 112; Z.rows = T; const auto ZB = swc::waveBoxes(Z);
      std::printf("  boxes:"); for (const auto& b : ZB) std::printf(" %d", b.kind); std::printf("\n");
      chk(ZB.size() == 12 && ZB[0].kind == 0 && ZB[1].kind != 0 && ZB[2].kind != 0 && ZB[3].kind == 0, "box 2 and box 3 highlighted, box 4 plain");
      const bool ok = swc::wavePocPick(Z, 0.25); std::printf("  P %.2f vol %.0f why %s\n", Z.pocPx, Z.pocVol, Z.why.c_str());
      chk(ok && Z.pocPx == 102.5 && Z.pocVol == 30 && std::isfinite(Z.poc0) && Z.poc0 == 101.5, "80% rule: 101.5 (87.5% back) -> 102.5 inside the next highlighted box, not 103.5 in the plain box above it"); }
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
