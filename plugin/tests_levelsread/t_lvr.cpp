#include "../LevelsReadLogic.h"
#include <cstdio>
static int n = 0, fails = 0;
#define CHECK(c) do { ++n; if (!(c)) { ++fails; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
static pfb::Level L(const char* nm, double p) { pfb::Level x; x.name = nm; x.px = p; return x; }
static pfb::Opt O(const char* r, double p, const char* st) { pfb::Opt x; x.role = r; x.px = p; x.ratio = 2; x.state = st; return x; }
static pfb::Liq Q(char s, double lo, double hi, double r, const char* st) { pfb::Liq x; x.side = s; x.lo = lo; x.hi = hi; x.ratio = r; x.state = st; return x; }
static std::string txt(const lvr::Out& R, int k) { for (const auto& l : R.lines) if (l.kind == k) return l.text; return ""; }
int main() {
    // crude 8:14 AM (his screenshot)
    { lvr::In in; in.px = 82.74; in.tick = 0.01; in.box = 0.05; in.dir = 1; in.shi = 83.02; in.slo = 82.20;
      in.lv = { L("PFH/PDH/R1", 83.34), L("ONH/PhrH/LonHI", 83.11), L("Open/VAH", 82.56), L("HVL", 82.50), L("PhrL", 82.42), L("AsiaHI", 82.31), L("DPoc", 82.15), L("CWH", 84.86) };
      in.op = { O("opR", 84, "Hold"), O("OPoc", 82.5, "Build"), O("opS", 82, "Build") };
      in.lq = { Q('A', 83.10, 83.15, 2.1, "pulled"), Q('B', 82.40, 82.45, 2.4, ""), Q('B', 82.30, 82.35, 2.0, "") };
      const lvr::Out R = lvr::build(in);
      for (const auto& l : R.lines) std::printf("  %s\n", l.text.c_str());
      CHECK(R.ok && txt(R, lvr::K_DIR) == "Buyers in control (Rly). Next 83.11 ONH - likely breaks? Then 83.34 PFH");
      CHECK(txt(R, lvr::K_SUP) == "Floor 82.31-82.56: AsiaHI, PhrL, options OPoc building, big bids 2.0x (strong: 3 agree)");
      CHECK(txt(R, lvr::K_ENT) == "Plan: buy a pullback to 82.56, stop 82.21, take profit 83.11 then 83.34 (1.6R)?");
      CHECK(txt(R, lvr::K_HL) == "Stops to run: above 83.11 ONH (new high), under 82.00 opS (new low)"); }
    // gold 8:03, Cob
    { lvr::In in; in.px = 3808.8; in.tick = 0.1; in.box = 2.0; in.dir = -1; in.shi = 3826; in.slo = 3789.2;
      in.lv = { L("ONH", 3867.1), L("AsiaHI", 3854.8), L("PDH", 3841.7), L("LonHI", 3824.1), L("DPoc", 3805.0), L("PDL/PhrL", 3797.7), L("LonLO/S1", 3778.1), L("VAL", 3768.2) };
      in.op = { O("opR", 3850, "Build"), O("OPoc", 3800, "Build") };
      in.lq = { Q('B', 3799, 3801, 2.2, "pulled"), Q('A', 3824, 3826, 2.6, "refilled") };
      const lvr::Out R = lvr::build(in);
      for (const auto& l : R.lines) std::printf("  %s\n", l.text.c_str());
      CHECK(txt(R, lvr::K_DIR) == "Sellers in control (Cob). Next 3805.0 DPoc - likely stalls? Then 3797.7-3800.0 PDL");
      CHECK(txt(R, lvr::K_ENT) == "Plan: sell a bounce to 3824.1, stop 3829.0, take profit 3805.0 then 3800.0 (3.9R)?");
      CHECK(txt(R, lvr::K_HL) == "Stops to run: above 3841.7 PDH (new high), under 3778.1 LonLO (new low)"); }
    // edge: nothing, no wave, NaN
    { lvr::In in; in.px = 100; in.tick = 0.25; in.box = 1; CHECK(!lvr::build(in).ok);
      in.lv = { L("PDH", 110), L("PDL", 90) }; const lvr::Out R = lvr::build(in);
      CHECK(R.ok && txt(R, lvr::K_DIR) == "No clear direction. Above 110.00 PDH. Below 90.00 PDL." && txt(R, lvr::K_ENT).empty());
      in.px = NAN; CHECK(!lvr::build(in).ok);
      in.px = 100; in.lv.push_back(L("X", NAN)); in.lq = { Q('A', NAN, 1, 2, "") }; CHECK(lvr::build(in).ok); }
    CHECK(lvr::tokIs("PFH/PDH/R1", true) && !lvr::tokIs("DPoc", true) && !lvr::tokIs("DPoc", false) && lvr::tokIs("LonLO/S1", false) && lvr::decimals(0.00005) == 5 && lvr::decimals(0.25) == 2);
    std::printf(fails ? "FAILED %d of %d\n" : "ALL PASS: %d checks\n", fails ? fails : n, n); return fails ? 1 : 0;
}
