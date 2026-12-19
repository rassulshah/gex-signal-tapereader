// t_pin2123.cpp - Price Wave P (wavePocPick). 2.12.4 (Rassul 2026-12-18 22:05 CT "lets update the poc just be the busiest node between the 50% and
// the 80%.. do you understand and would it identify the yellow line which is poc drawn manually", 22:1x "Strictly below 50%"): P = the busiest price
// deeper than the 50% retracement and at most 80% back (a price exactly on the 50% does not count; equal volume: the one nearest the 50%); nothing
// traded there = the busiest price deeper than the 50%. The boxes no longer pick P. (2.12.3 had P inside the first highlighted box; this file tested that.)
// GC Fri 12/18, IRT's 1-minute footprint volume at price: the 11:33 -> 11:54 AM Rly 3661.2 -> 3674.8 (his yellow line) and the 3:27 -> 3:57 PM Rly.
#include "../SweepCobLogic.h"
#include <cstdio>
#include <string>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static double ret(const swc::WavePoc& P, double px) { return (P.ext - px) / (P.ext - P.org); }
int main() {
    chk(std::string(swc::VERSION) == "2.13.1", std::string("Price Wave ") + swc::VERSION);
    const std::vector<std::pair<double, double> > R11 = { {3661.2,1},{3661.3,2},{3661.4,4},{3661.5,3},{3661.6,3},{3661.9,8},{3662.0,3},{3662.1,2},{3662.2,2},{3662.3,11},{3662.4,10},{3662.5,20},{3662.6,7},{3662.7,7},{3662.8,14},{3662.9,20},{3663.0,11},{3663.1,11},{3663.2,26},{3663.3,11},{3663.4,18},{3663.5,19},{3663.6,23},{3663.7,10},{3663.8,8},{3663.9,1},{3664.0,5},{3664.1,10},{3664.2,3},{3664.3,2},{3664.4,4},{3664.5,14},{3664.6,8},{3664.7,6},{3664.8,5},{3664.9,2},{3665.0,15},{3665.1,5},{3665.2,2},{3665.3,2},{3665.4,3},{3665.5,4},{3665.6,41},{3665.7,11},{3665.8,6},{3666.0,3},{3666.2,4},{3666.3,3},{3666.4,12},{3666.5,1},{3666.7,1},{3666.8,4},{3666.9,5},{3667.0,2},{3667.1,5},{3667.2,18},{3667.3,13},{3667.4,8},{3667.5,1},{3667.6,12},{3667.7,13},{3667.8,28},{3667.9,15},{3668.0,58},{3668.1,11},{3668.2,17},{3668.3,22},{3668.4,26},{3668.5,30},{3668.6,32},{3668.7,76},{3668.8,37},{3668.9,13},{3669.0,21},{3669.1,7},{3669.2,10},{3669.3,13},{3669.4,21},{3669.5,23},{3669.6,26},{3669.7,7},{3669.8,11},{3669.9,1},{3670.0,7},{3670.1,4},{3670.2,3},{3670.3,7},{3670.4,6},{3670.5,2},{3670.6,4},{3670.7,5},{3670.8,15},{3670.9,20},{3671.0,16},{3671.1,17},{3671.2,22},{3671.3,56},{3671.4,32},{3671.5,23},{3671.6,23},{3671.7,31},{3671.8,35},{3671.9,25},{3672.0,28},{3672.1,22},{3672.2,27},{3672.3,17},{3672.4,47},{3672.5,23},{3672.6,14},{3672.7,12},{3672.8,9},{3672.9,15},{3673.0,52},{3673.1,80},{3673.2,34},{3673.3,48},{3673.4,40},{3673.5,40},{3673.6,41},{3673.7,61},{3673.8,38},{3673.9,29},{3674.0,23},{3674.1,26},{3674.2,15},{3674.3,17},{3674.4,6},{3674.5,6},{3674.6,3},{3674.7,1},{3674.8,1} };
    const std::vector<std::pair<double, double> > R15 = { {3667.4,1},{3667.5,2},{3667.6,3},{3667.7,4},{3667.9,1},{3668.5,2},{3668.7,3},{3668.8,1},{3668.9,4},{3669.0,5},{3669.1,5},{3669.2,7},{3669.3,6},{3669.4,5},{3669.5,4},{3669.6,4},{3669.7,8},{3669.8,3},{3669.9,1},{3670.3,9},{3670.4,5},{3670.5,1},{3670.6,3},{3670.7,5},{3670.8,4},{3670.9,1},{3671.0,17},{3671.2,1},{3671.3,3},{3671.4,16},{3671.5,11},{3671.6,5},{3671.7,6},{3671.8,1},{3671.9,7},{3672.0,19},{3672.1,2},{3672.2,4},{3672.3,2},{3672.4,5},{3672.5,2},{3672.6,2},{3672.7,5},{3672.8,9},{3672.9,14},{3673.0,25},{3673.1,17},{3673.2,15},{3673.3,12},{3673.4,15},{3673.5,24},{3673.6,14},{3673.7,7},{3673.8,7},{3673.9,15},{3674.0,12},{3674.1,8},{3674.2,6},{3674.3,16},{3674.4,22},{3674.5,10},{3674.6,21},{3674.7,33},{3674.8,11},{3674.9,21},{3675.0,26},{3675.1,22},{3675.2,33},{3675.3,19},{3675.4,31},{3675.5,18},{3675.6,30},{3675.7,16},{3675.8,4},{3675.9,5},{3676.0,12},{3676.1,6},{3676.2,4},{3676.3,5},{3676.4,8},{3676.5,29},{3676.6,20},{3676.7,5},{3676.8,10},{3676.9,14},{3677.0,1},{3677.2,2},{3677.3,1} };
    {   swc::WavePoc P; P.dir = 1; P.org = 3661.2; P.ext = 3674.8; P.rows = R11; const bool ok = swc::wavePocPick(P, 0.1);
        chk(ok && std::fabs(P.pocPx - 3665.6) < 1e-6 && P.pocVol == 41, "11:33 AM Rly: P 3665.6 (41 lots, 75% back) = his yellow line and the 1:27 PM pullback low (got " + std::to_string(P.pocPx) + ")");
        double v50 = 0; for (const auto& r : R11) if (std::fabs(r.first - 3668.0) < 1e-6) v50 = r.second;
        chk(v50 == 58 && std::fabs(ret(P, 3668.0) - 0.5) < 1e-9, "3668.0 (58 lots, the busiest) is exactly the 50% line - it does not count");
        chk(ret(P, P.pocPx) > 0.5 && ret(P, P.pocPx) <= 0.8, "P is deeper than 50% and at most 80% back");
        swc::WavePoc Q; Q.dir = -1; Q.org = 3674.8; Q.ext = 3661.2; for (const auto& r : R11) Q.rows.push_back({3661.2 + 3674.8 - r.first, r.second});
        chk(swc::wavePocPick(Q, 0.1) && std::fabs(Q.pocPx - (3661.2 + 3674.8 - 3665.6)) < 1e-6, "bearish mirror: P at the mirrored 3670.4"); }
    {   swc::WavePoc P; P.dir = 1; P.org = 3667.4; P.ext = 3677.3; P.rows = R15;
        chk(swc::wavePocPick(P, 0.1) && std::fabs(P.pocPx - 3672.0) < 1e-6 && P.pocVol == 19, "3:27 PM Rly: P 3672.0 (19 lots, 54% back) - was 3669.7 (2.12.3) / 3670.3 (2.12.2)"); }
    // ties, the fallback, nothing deeper than the 50%: a wave 100 -> 112 (50% = 106, 80% = 102.4)
    {   std::vector<std::pair<double, double> > T; for (int i = 0; i < 48; ++i) T.push_back({100 + i * 0.25, 10.0});
        swc::WavePoc P; P.dir = 1; P.org = 100; P.ext = 112; P.rows = T;
        chk(swc::wavePocPick(P, 0.25) && P.pocPx == 105.75, "equal rows: the one nearest the 50% (105.75)");
        std::vector<std::pair<double, double> > U = { {100.5, 50}, {101.0, 20}, {107.0, 90} };
        swc::WavePoc Q; Q.dir = 1; Q.org = 100; Q.ext = 112; Q.rows = U;
        chk(swc::wavePocPick(Q, 0.25) && Q.pocPx == 100.5 && Q.why.find("past 80%") != std::string::npos, "nothing traded 50-80%: the busiest deeper than the 50% (100.5); 107 (above the 50%) never");
        std::vector<std::pair<double, double> > V = { {107.0, 90}, {106.0, 40} };
        swc::WavePoc Z; Z.dir = 1; Z.org = 100; Z.ext = 112; Z.rows = V;
        chk(!swc::wavePocPick(Z, 0.25), "nothing deeper than the 50% (106.0 is the 50% itself): no P"); }
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
