#include "../LevelsReadLogic.h"
#include <cstdio>
static int n = 0, fails = 0;
#define CHECK(c) do { ++n; if (!(c)) { ++fails; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
static pfb::Level L(const char* nm, double p) { pfb::Level x; x.name = nm; x.px = p; return x; }
static pfb::Opt O(const char* r, double p, double ratio, const char* st, const char* cp) { pfb::Opt x; x.role = r; x.px = p; x.ratio = ratio; x.state = st; x.cp = cp; return x; }
static pfb::Liq Q(char s, double lo, double hi, double r, const char* st, const char* lv = "") { pfb::Liq x; x.side = s; x.lo = lo; x.hi = hi; x.ratio = r; x.state = st; x.level = lv; return x; }
static pfb::Box B(double lo, double hi, double r, bool gold, long long fl = 0) { pfb::Box b; b.lo = lo; b.hi = hi; b.ratio = r; b.gold = gold; b.filled = fl; return b; }
static void show(const lvr::Out& R) { for (const auto& l : R.lines) std::printf("  [%d] %s\n", l.col, l.text.c_str()); }
static lvr::In gold() { lvr::In in; in.px = 3808.8; in.tick = (double)0.1f; in.box = 2.0; in.shi = 3826; in.slo = 3789.2;
    in.lv = { L("ONH", 3867.1), L("AsiaHI", 3854.8), L("PDH", 3841.7), L("LonHI", 3824.1), L("DPoc", 3805.0), L("PDL/PhrL", 3797.7), L("LonLO/S1", 3778.1), L("HVL", 3760) };
    in.op = { O("opR", 3850, 4.0, "Build", "C93%"), O("OPoc", 3800, 3.0, "Build", "P64%"), O("S", 3825, 1.6, "Quiet", "C55%") };
    return in; }
int main() {
    // gold, Rly in its pullback: pullback -> target -> on the way -> plan -> stops (mockup v0.4)
    { lvr::In in = gold(); in.waveOn = true; in.wave.dir = 1; in.wave.org = 3789.2; in.wave.ext = 3826.0;
      in.wave.pb = { B(3797.6, 3801.6, 2.2, true), B(3793.0, 3795.0, 1.6, false) }; in.wave.tg = { B(3846.0, 3850.0, 2.4, true) };
      in.lq = { Q('A', 3824, 3826, 1.6, "pulled", "LonHI") };
      const lvr::Out R = lvr::build(in); show(R);
      CHECK(R.ok && R.mode == 1 && R.lines.size() == 5);
      CHECK(R.lines[0].col == lvr::GREEN && R.lines[0].text == "Price is pulling back toward 3797.6-3801.6: bids 2.2x holding, options 3800 building (P64%) and PDL - strong buy zone?");
      CHECK(R.lines[1].col == lvr::RED && R.lines[1].text == "Then price targets 3846.0-3850.0: offers 2.4x and options 3850 building (C93%) - likely to stall there?");
      CHECK(R.lines[2].col == lvr::RED && R.lines[2].text.find("3824.1 LonHI, offers 1.6x were pulled") != std::string::npos && R.lines[2].text.find("likely to give way") != std::string::npos);
      CHECK(R.lines[3].text == "Plan: buy 3801.6, stop 3787.2, take profit 3846.0 (3.1R)?");   // LonHI is likely to give way: not a take-profit
      CHECK(R.lines[4].col == lvr::WHITE && R.lines[4].text == "Stops sit above 3841.7 PDH (new high) and under 3778.1 LonLO (new low)."); }
    // a weak (1-source) pullback zone: no plan; price inside it: "testing"
    { lvr::In in = gold(); in.op.clear(); in.waveOn = true; in.wave.dir = 1; in.wave.org = 3789.2; in.wave.ext = 3826.0; in.px = 3812.0;
      in.wave.pb = { B(3811.0, 3813.0, 2.0, true) }; in.wave.tg = { B(3846.0, 3850.0, 2.4, true) };
      const lvr::Out R = lvr::build(in); show(R);
      CHECK(R.lines[0].text.rfind("Price is testing 3811.0-3813.0: bids 2.0x holding - weak buy zone?", 0) == 0);
      bool plan = false; for (const auto& l : R.lines) if (l.text.rfind("Plan", 0) == 0) plan = true; CHECK(!plan); }
    // the wave failed (Price Wave gone / price through the origin): the levels mode, no Rly words
    { lvr::In in = gold(); in.waveOn = false; in.wave.dir = 1; in.wave.pb = { B(3797.6, 3801.6, 2.2, true) };
      in.closes = { 3800, 3802, 3804, 3806, 3808.8 }; in.lq = { Q('A', 3824, 3826, 2.6, "refilled", "LonHI") };
      const lvr::Out R = lvr::build(in); show(R);
      CHECK(R.mode == 2 && R.lines[0].col == lvr::RED && R.lines[0].text.rfind("Price is moving up toward 3824.1 LonHI, where offers 2.6x refilling", 0) == 0 && R.lines[0].text.find("likely to stall there?") != std::string::npos);
      for (const auto& l : R.lines) CHECK(l.text.find("Rly") == std::string::npos && l.text.find("no ") == std::string::npos); }
    // crude, no wave: moving up into ONH whose offers were pulled; breaks -> PFH; holds -> back to the floor (mockup v0.4)
    { lvr::In in; in.px = 82.74; in.tick = (double)0.01f; in.box = 0.05; in.shi = 83.02; in.slo = 82.20; in.closes = { 82.55, 82.6, 82.66, 82.7, 82.74 };
      in.lv = { L("PFH/PDH/R1", 83.34), L("ONH/PhrH/LonHI", 83.11), L("Open/VAH", 82.56), L("HVL", 82.50), L("PhrL", 82.42) };
      in.op = { O("opR", 84, 3.6, "Hold", "C87%"), O("OPoc", 82.5, 3.0, "Build", "C60%"), O("opS", 82, 4.3, "Build", "P51%") };
      in.lq = { Q('A', 83.10, 83.15, 2.1, "pulled", "ONH"), Q('B', 82.40, 82.45, 2.4, "", "PhrL") };
      const lvr::Out R = lvr::build(in); show(R);
      CHECK(R.mode == 2 && R.lines[0].col == lvr::RED && R.lines[0].text == "Price is moving up toward 83.11 ONH, where offers 2.1x were pulled - likely to break?");
      CHECK(R.lines[1].col == lvr::RED && R.lines[1].text.rfind("If it breaks, price targets 83.34 PDH", 0) == 0);
      CHECK(R.lines[2].col == lvr::GREEN && R.lines[2].text.rfind("If it holds, price likely falls back to 82.42-82.56 PhrL:", 0) == 0 && R.lines[2].text.find("bids 2.4x resting") != std::string::npos);
      CHECK(R.lines.back().text == "Stops sit above 83.11 ONH (new high) and under 82.00 opS (new low)."); }
    // re-check: a target box price already passed is not a target; flat on bids = support (green)
    { lvr::In in; in.px = 5060; in.tick = 0.25; in.box = 1.0; in.waveOn = true; in.wave.dir = 1; in.wave.org = 5000; in.wave.ext = 5040;
      in.wave.pb = { B(5005, 5006, 3.0, true) }; in.wave.tg = { B(5048, 5050, 3.0, true), B(5062, 5064, 1.8, false) };
      in.op = { O("S", 5005, 2.0, "Build", "P60%") }; in.lv = { L("PDL", 5006) };
      const lvr::Out R = lvr::build(in); show(R);
      CHECK(R.lines.size() >= 2 && R.lines[1].text.find("targets 5062.00-5064.00") != std::string::npos);
      for (const auto& l : R.lines) CHECK(l.text.find("5048") == std::string::npos); }
    { lvr::In in; in.px = 5000; in.tick = 0.25; in.box = 1.0; in.closes = { 5000, 5000.25, 5000, 4999.75, 5000 };
      in.lv = { L("PDL", 5000) }; in.lq = { Q('B', 4999.5, 5000.5, 3.0, "", "PDL") };
      const lvr::Out R = lvr::build(in); show(R);
      CHECK(R.lines[0].col == lvr::GREEN && R.lines[0].text.find("Price is testing 5000.00 PDL, where bids 3.0x resting - likely to hold?") == 0); }
    // one level per place, in his order: overnight, London, Asia, day, week, prior hour, then the rest
    CHECK(lvr::best("PDL/ONL/AsiaLO") == "ONL" && lvr::best("Open/VAH") == "VAH" && lvr::best("PhrL/PDL") == "PDL" && lvr::best("LonLO/S1") == "LonLO" && lvr::best("AsiaHI/PWH") == "AsiaHI");
    // helpers: float ticks, names, wrap, bad input
    CHECK(lvr::decimals((double)0.1f) == 1 && lvr::decimals((double)0.01f) == 2 && lvr::decimals(0.25) == 2 && lvr::decimals((double)0.00005f) == 5 && lvr::decimals((double)0.0005f) == 4);
    CHECK(lvr::tokIs("PFH/PDH/R1", true) && lvr::tokIs("LonLO/S1", false) && !lvr::tokIs("HVL", false) && !lvr::tokIs("DPoc", true) && lvr::tokIs("R2", true) && lvr::tokIs("ALO", false) && !lvr::tokIs("Open", true));
    { auto m = [](const std::string& s) { return (int)s.size() * 6; };
      const std::vector<std::string> w = lvr::wrap("one two three four five six seven", 60, 2, m);
      CHECK(w.size() == 2 && w[0] == "one two" && w[1].size() >= 2 && w[1].substr(w[1].size() - 2) == ".."); }
    { lvr::In in; in.px = NAN; in.tick = 0.25; in.box = 1; CHECK(!lvr::build(in).ok);
      in.px = 100; CHECK(!lvr::build(in).ok);
      in.lv = { L("X", NAN) }; in.lq = { Q('A', NAN, 1, 2, "") }; in.op = { O("S", NAN, 2, "Build", "") }; CHECK(!lvr::build(in).ok);
      in.waveOn = true; in.wave.dir = 1; in.wave.org = 99; in.wave.ext = 105; CHECK(!lvr::build(in).ok); }
    // board round trip of the wave and the options' cp field
    { pfb::Wave w; w.dir = -1; w.org = 10; w.ext = 8; w.cover = 0.5; w.pb = { B(9.0, 9.2, 2.0, true, 5) }; w.tg = { B(7.0, 7.2, 1.7, false) };
      pfb::Wave b; CHECK(pfb::decWave(pfb::encWave(100, w), 100, b) && b.dir == -1 && b.pb.size() == 1 && b.pb[0].gold && b.pb[0].filled == 5 && b.tg.size() == 1);
      std::vector<pfb::Opt> v = { O("S", 3800, 2, "Build", "P64%") }; std::vector<pfb::Opt> o; CHECK(pfb::decOpts(pfb::encOpts(1, v), 1, o) && o.size() == 1 && o[0].cp == "P64%");
      CHECK(pfb::decOpts("1|opR@84@3@Hold", 1, o) && o.size() == 1 && o[0].cp.empty()); }
    // (1.2.0) traces: an absorbed pullback box names its lots; a broken one is skipped for the next; a filled level node shows its lots
    { lvr::In in = gold(); in.waveOn = true; in.wave.dir = 1; in.wave.org = 3789.2; in.wave.ext = 3826.0;
      pfb::Box a = B(3797.6, 3801.6, 2.2, true); a.st = 'A'; a.filled = 340;
      in.wave.pb = { a }; in.wave.tg = { B(3846.0, 3850.0, 2.4, true) };
      const lvr::Out R = lvr::build(in); show(R);
      CHECK(R.lines[0].text.find("bids 2.2x absorbed, 340 filled") != std::string::npos); }
    { lvr::In in = gold(); in.waveOn = true; in.wave.dir = 1; in.wave.org = 3789.2; in.wave.ext = 3826.0;
      pfb::Box a = B(3797.6, 3801.6, 2.2, true); a.st = 'P'; pfb::Box b = B(3793.0, 3795.0, 1.6, false);
      in.wave.pb = { a, b }; in.wave.tg = { B(3846.0, 3850.0, 2.4, true) };
      const lvr::Out R = lvr::build(in); show(R);
      CHECK(R.lines[0].text.find("3793.0-3795.0: bids 1.6x holding") != std::string::npos); }
    { pfb::Liq q; q.side = 'B'; q.ratio = 2.1; q.state = "filled"; q.filled = 1300; CHECK(lvr::liqTxt(&q) == "bids 2.1x, 1.3k filled"); q.state = "refilled"; CHECK(lvr::liqTxt(&q) == "bids 2.1x refilling, 1.3k filled"); }
    { pfb::Box b; b.st = 'B'; b.filled = 12000; CHECK(lvr::boxWord(b, "") == " broke, 12k filled"); }
    { pfb::Wave w; w.dir = 1; w.org = 1; w.ext = 2; pfb::Box b; b.lo = 1.1; b.hi = 1.2; b.ratio = 2; b.st = 'A'; b.filled = 7; w.pb.push_back(b);
      pfb::Wave r; CHECK(pfb::decWave(pfb::encWave(5, w), -1, r) && r.pb.size() == 1 && r.pb[0].st == 'A' && r.pb[0].filled == 7);
      pfb::Box c = b; c.st = 0; w.pb[0] = c; CHECK(pfb::decWave(pfb::encWave(5, w), -1, r) && r.pb[0].st == 0);
      std::vector<pfb::Liq> v(1); v[0].ratio = 2; v[0].state = "filled"; v[0].filled = 99; std::vector<pfb::Liq> o;
      CHECK(pfb::decLiq(pfb::encLiq(5, v), -1, o) && o.size() == 1 && o[0].filled == 99);
      CHECK(pfb::decLiq("5|B@1@2@2@filled@PDL", -1, o) && o.size() == 1 && o[0].filled == 0); }   // an older record without lots
    std::printf(fails ? "FAILED %d of %d\n" : "ALL PASS: %d checks\n", fails ? fails : n, n); return fails ? 1 : 0;
}
