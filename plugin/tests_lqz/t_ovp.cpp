// t_ovp.cpp - OptVolLogic 1.1.0 (Limit Profile 2.86.0): OVP rows, PS / CR, the Options box lines. ES 2026-12-02, the 10:09 Cob (high 7427.50,
// origin 7396), MenthorQ grids 9:08 .. 10:26 CT (es_1202_ovp.txt); the read at the 10:27 close uses the grids up to 10:23 (the mockup cob-steps.html)
#include "../OptVolLogic.h"
#include <fstream>
#include <cstdio>
static int fails = 0, passes = 0;
#define C(x, m) do { if (x) ++passes; else { ++fails; std::printf("FAIL %s\n", m); } } while (0)
static ovl::Hist load(long long uptoSod) {
    ovl::Hist H; std::ifstream in("es_1202_ovp.txt"); std::string ln;
    while (std::getline(in, ln)) { if (ln.size() > 5 && ln[0] == 'O' && ln[1] == 'V' && (ln[2] == 'H' || ln[2] == 'P') && std::atoll(ln.c_str() + 4) > uptoSod) continue; ovl::parseLine(H, ln); }
    return H; }
static size_t idx(const ovl::Hist& H, double k) { for (size_t i = 0; i < H.k.size(); ++i) if (std::fabs(H.k[i] - k) < 1e-6) return i; return 999; }
int main() {
    const long long tExt = ovl::ctKey(2026, 12, 2, 10 * 3600 + 9 * 60);   // the Cob's high candle 10:09 CT (end)
    {   const ovl::Hist H = load(37380); C(H.v.size() == 6 && H.p.size() == 6 && H.p.back().size() == H.k.size(), "OVH + OVP rows paired");
        const ovl::Col A = ovl::added(H, tExt, 0); const double px = 7406.25;   // the 10:27 close
        const int ps = ovl::pickStrike(A, px, 7396, 7427.5, true), cr = ovl::pickStrike(A, px, 7396, 7427.5, false);
        C(ps >= 0 && A.bars[(size_t)ps].px == 7400 && A.bars[(size_t)ps].val == 553, "PS 7400 (+553 since the Cob)");
        C(cr >= 0 && A.bars[(size_t)cr].px == 7425 && A.bars[(size_t)cr].val == 1617, "CR 7425 (+1,617)");
        const ovl::SideRead P = ovl::sideRead(H, idx(H, 7400), tExt, true), R = ovl::sideRead(H, idx(H, 7425), tExt, false);
        C(P.ok && P.split && P.side == 403 && std::fabs(P.share - 0.7288) < 1e-3 && P.pace == 1.7 && P.word == 1, "PS: +403 puts, 73%, 1.7x, Building");
        C(R.ok && R.split && R.side == 1451 && std::fabs(R.share - 0.897) < 1e-3 && R.pace == 5.7 && R.word == 1, "CR: +1,451 calls, 90%, 5.7x, Building");
        const std::string l = ovl::sideLine(true, "7400", P, true, "\xB7");
        C(l == "Put support 7400: +403 puts since the high (73%) \xB7 1.7x pace \xB7 Building", "the PS line");
        C(ovl::sideLine(false, "7425", R, true, "-") == "Call resistance 7425: +1,451 calls since the high (90%) - 5.7x pace - Building", "the CR line"); }
    {   const ovl::Hist H = load(36960);   // the 10:21 / 10:24 reads (grids up to 10:16)
        const ovl::SideRead P = ovl::sideRead(H, idx(H, 7400), tExt, true);
        C(P.side == 197 && P.pace == 0.8 && P.word == 0, "10:21: +197 puts, 0.8x, Steady"); }
    {   const ovl::Hist H = load(36660); const ovl::SideRead P = ovl::sideRead(H, idx(H, 7400), tExt, true);
        C(P.side == 110 && P.pace == 1.1 && P.word == 0, "10:15: +110 puts, 1.1x (vs the 9:08 -> 10:06 pace), Steady"); }
    {   const ovl::Hist H = load(36360); const ovl::SideRead P = ovl::sideRead(H, idx(H, 7400), tExt, true);
        C(P.ok && P.side == 0 && !P.why.empty(), "no grid since the high: zero, pace not known"); }
    {   ovl::Hist H; ovl::parseLine(H, "OVK|1,2"); ovl::parseLine(H, "OVH|10|2026-12-02|5,9");
        C(ovl::parseLine(H, "OVP|10|2026-12-02|bad") && ovl::parseLine(H, "OVP|11|2026-12-02|1,1") && ovl::parseLine(H, "OVP|10|2026-12-02|6,1"), "bad / unmatched / too big OVP ignored, never fatal");
        C(H.p.back().empty(), "nothing taken from them"); C(ovl::parseLine(H, "OVP|10|2026-12-02|4,1") && H.p.back().size() == 2, "a good OVP pairs");
        C(ovl::parseLine(H, "OVP|10|2026-12-02|3,1") && H.p.back()[0] == 4, "a second OVP for the same row ignored");
        ovl::parseLine(H, "OVH|20|2026-12-02|6,10");   // no OVP: no split
        const ovl::SideRead r = ovl::sideRead(H, 0, ovl::ctKey(2026, 12, 2, 15), true); C(r.ok && !r.split && r.total == 1, "no puts row: total only");
        C(ovl::sideLine(true, "1", r, false, "-") == "Put support 1: +1 since the low (no calls / puts split yet)", "no split line"); }
    {   ovl::Col A; A.ok = true; for (double k : { 10.0, 20.0, 30.0 }) { ovl::Bar b; b.px = k; b.val = k; A.bars.push_back(b); }
        C(ovl::pickStrike(A, 20, 0, 100, true) == 1 && ovl::pickStrike(A, 20, 0, 100, false) == 2 && ovl::pickStrike(A, 20, 25, 100, true) == -1, "pick: at / below = support, above = resistance, inside the wave"); }
    C(ovl::intText(1451) == "1,451" && ovl::intText(12) == "12" && ovl::intText(1234567) == "1,234,567", "int text");
    std::printf("t_ovp: %d passed, %d failed\n", passes, fails); return fails ? 1 : 0;
}
