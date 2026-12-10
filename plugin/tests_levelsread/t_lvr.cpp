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
static int lineOf(const lvr::Out& R, const char* start) { for (size_t i = 0; i < R.lines.size(); ++i) if (R.lines[i].text.rfind(start, 0) == 0) return (int)i; return -1; }
int main() { setvbuf(stdout, nullptr, _IONBF, 0);
    // (1.3.0) the 5 questions. 1 ES 10:54 (mockup v0.6): a Cob bouncing to its 62% offers at PFL, buy stops above the Cob's start, OPoc above
    lvr::In es; es.tick = 0.25; es.box = 1.0; es.px = 7121.5; es.shi = 7302; es.slo = 7108; es.closes = { 7110, 7111, 7114, 7118, 7120, 7121.5 };
    es.waveOn = true; es.wave.dir = -1; es.wave.org = 7150; es.wave.ext = 7109;
    es.wave.pb = { B(7143.17, 7146.58, 1.6, false), B(7132.92, 7136.33, 5.3, true) };
    { pfb::Box t = B(7102.17, 7105.58, 4.7, true); t.ext = 1.125; es.wave.tg = { t }; }
    es.lv = { L("PFL/S1", 7136.5), L("PDL", 7163.25), L("ONL/AsiaLO", 7169) };
    es.op = { O("OPoc", 7150, 2.9, "Build", "P79%"), O("opS", 7100, 4.3, "Build", "P95%"), O("opR", 7200, 6.1, "Build", "P52%") };
    es.sr.ok = true; es.sr.dir = 1; es.sr.name = "PFL"; es.sr.t = 20000LL * 86400 + 10 * 3600 + 36 * 60; es.sr.x = 0.65; es.sr.mag = 1;
    { const lvr::Out R = lvr::build(es); show(R);
      CHECK(R.ok && R.mode == 1 && R.lines.size() == 5);
      CHECK(R.lines[0].col == lvr::RED && R.lines[0].text == "Price is targeting the 62% retracement at 7132.92-7136.33 (PFL) with heavy offers (5.3x) resting there.");
      CHECK(R.lines[1].col == lvr::WHITE && R.lines[1].text == "Stops: buy stops likely above 7150.00 (the Cob's start) - not run; sell stops under PFL were taken at 10:36 AM (light, 0.7x).");
      CHECK(R.lines[2].col == lvr::RED && R.lines[2].text == "Options: 7150 OPoc Build (P79%), 2.9x volume above the zone - resistance.");
      CHECK(R.lines[3].col == lvr::RED && R.lines[3].text == "Likely to reverse down from 7132.92-7136.33? heavy offers and PFL.");   // (1.3.1) OPoc 7150 is 14 boxes above: not a vote at the zone
      CHECK(R.lines.size() > 4 && R.lines[4].text == "Plan: sell 7132.92, stop 7151.00, take profit 7109.00 (1.3R)?"); }   // (1.3.1) a pullback entry: the Cob low first
    // 2 the same Cob at 11:33: price back at the low, moving down to the 1.12 extension bids; opS 7100 under them (lime)
    { lvr::In in = es; in.px = 7109.5; in.slo = 7106.25; in.closes = { 7116, 7114, 7112, 7111, 7110.75, 7109.5 };
      in.wave.pb = { B(7143.17, 7146.58, 3.3, true), B(7129.50, 7132.92, 2.7, false) };
      pfb::Box t1 = B(7102.17, 7105.58, 4.4, true); t1.ext = 1.125; pfb::Box t2 = B(7091.92, 7095.33, 3.1, false); t2.ext = 1.375; in.wave.tg = { t1, t2 };
      in.sr.name = "4HL"; in.sr.t = 20000LL * 86400 + 11 * 3600 + 33 * 60; in.sr.x = 0.82;
      const lvr::Out R = lvr::build(in); show(R);
      CHECK(R.lines.size() == 5 && R.lines[0].col == lvr::GREEN && R.lines[0].text == "Price is targeting the 1.12 extension at 7102.17-7105.58 with heavy bids (4.4x) resting there.");
      CHECK(R.lines[1].text == "Stops: sell stops likely under 7100.00 (opS) - not run; sell stops under 4HL were taken at 11:33 AM (light, 0.8x).");
      CHECK(R.lines[2].col == lvr::LIME && R.lines[2].text.rfind("Options: 7100 opS Build (P95%), 4.3x volume", 0) == 0 && R.lines[2].text.find("- support.") != std::string::npos);
      CHECK(R.lines[3].col == lvr::GREEN && R.lines[3].text.rfind("Likely to reverse up from 7102.17-7105.58?", 0) == 0);
      CHECK(R.lines[4].text == "Plan: buy 7105.58, stop 7099.00, take profit 7129.50 (3.6R)?");   // stop past the stops under 7100, target the 2.7x offers
      // the 4HL run is not "the stops at this target" (its level is not in / just past the zone)
      CHECK(R.lines[3].text.find("stops already run") == std::string::npos); }
    // 3 the stops AT the target were run (the level by name in the zone) -> counts for a reversal
    { lvr::In in = es; in.px = 7128.0; in.closes = { 7118, 7121, 7123, 7125, 7127, 7128 }; in.sr.dir = -1; in.sr.name = "PFL";
      in.wave.pb = { B(7132.92, 7136.33, 1.8, true) };
      const lvr::Out R = lvr::build(in); show(R);
      CHECK(lineOf(R, "Stops: buy stops likely above 7150.00 (the Cob's start) - not run; buy stops above PFL were taken at 10:36 AM") == 1);
      const int v = lineOf(R, "Likely to reverse down from 7132.92-7136.33?"); CHECK(v >= 0 && R.lines[(size_t)v].text.find("stops already run") != std::string::npos); }
    // 4 pulled offers in the zone -> likely to go through, to the stops beyond
    { lvr::In in = es; pfb::Box p = B(7132.92, 7136.33, 2.4, true); in.wave.pb = { p }; in.lv = { L("PDL", 7163.25) }; in.op.clear(); in.sr = lvr::StopRun();
      in.wave.pb[0].st = 0; in.wave.pb[0].filled = 0;
      const lvr::Out R0 = lvr::build(in); show(R0);
      lvr::In q = in; q.lq = {}; q.wave.pb = { B(7132.92, 7136.33, 1.2, true) };   // under 1.5x: no big orders there
      const lvr::Out R1 = lvr::build(q); show(R1);
      CHECK(R1.lines.size() >= 3 && R1.lines[0].text.find("no big orders seen there") != std::string::npos); }
    // 5 a level zone (no wave) whose bids were pulled -> through it, toward the stops under the key low beyond
    { lvr::In in; in.px = 5003; in.tick = 0.25; in.box = 1.0; in.shi = 5030; in.slo = 4999; in.closes = { 5010, 5008, 5006, 5005, 5004, 5003 };
      in.lv = { L("PDL", 5000), L("ONL", 4990) }; in.lq = { Q('B', 4999.5, 5000.5, 2.4, "pulled", "PDL") }; in.op = { O("opS", 4975, 3.0, "Quiet", "P55%") };
      const lvr::Out R = lvr::build(in); show(R);
      CHECK(R.mode == 2 && R.lines[0].col == lvr::GREEN && R.lines[0].text == "Price is targeting 5000.00 PDL, where moderate bids (2.4x) are being pulled.");
      CHECK(lineOf(R, "Stops: sell stops likely under 4990.00 ONL - not run") == 1);
      const int v = lineOf(R, "Likely to go through 5000.00"); CHECK(v >= 0 && R.lines[(size_t)v].col == lvr::RED && R.lines[(size_t)v].text.find("bids pulled") != std::string::npos);
      CHECK(lineOf(R, "Plan") < 0); }
    // 6 a fresh confirmed stop run turns the target the other way (sell stops taken -> price looks up)
    { lvr::In in; in.px = 3739.2; in.tick = (double)0.1f; in.box = 1.0; in.shi = 3830; in.slo = 3736.7; in.closes = { 3752, 3748.3, 3748.9, 3747.7, 3739.2, 3741 };
      in.op = { O("opR", 3750, 8.7, "Build", "C61%"), O("opS", 3700, 8.6, "Hold", "P70%") }; in.lv = { L("PFL", 3745.5), L("VAL", 3762) };
      in.sr.ok = true; in.sr.dir = 1; in.sr.name = "PFL"; in.sr.t = 11 * 3600 + 30 * 60; in.sr.x = 3.63; in.sr.mag = 2; in.now = 11 * 3600 + 33 * 60; in.spb = 180;
      const lvr::Out R = lvr::build(in); show(R);
      CHECK(R.lines.size() >= 3 && R.lines[0].text == "Price is targeting 3745.5 PFL - no big orders seen there.");
      CHECK(R.lines[1].text == "Stops: sell stops under PFL were taken at 11:30 AM (moderate, 3.6x).");
      lvr::In old = in; old.now = in.sr.t + 3600;   // an hour later the run no longer turns the target
      const lvr::Out R2 = lvr::build(old); CHECK(R2.lines.size() >= 1 && R2.lines[0].text.find("3700") != std::string::npos); }
    // 7 decoding the Stop Spike's line (LRA_SSP_): fresh, this session, confirmed
    { lvr::StopRun s; const std::string v = "1000|20432|1|PFL|1796902200|3.63|-1.000|3|1|0|-1.00|0|2|3.63|1|38|1.50";
      CHECK(lvr::decStopRun(v, 1000 + 60000, 20432, s) && s.dir == 1 && s.name == "PFL" && s.t == 1796902200 && s.mag == 2 && s.x > 3.6);
      CHECK(!lvr::decStopRun(v, 1000 + 16 * 60000, 20432, s));          // the Stop Spike stopped posting
      CHECK(!lvr::decStopRun(v, 1000, 20431, s));                       // another session
      CHECK(!lvr::decStopRun("1000|20432|0||0|-1|-1|0|0|0|-1|0|-1|-1", 1000, 20432, s));   // no run yet
      CHECK(!lvr::decStopRun("garbage", 1000, 20432, s) && !s.ok); }
    // 9 traces in the target: an absorbed pullback box names its lots; a pulled one is not the target
    { lvr::In in = gold(); in.waveOn = true; in.wave.dir = 1; in.wave.org = 3789.2; in.wave.ext = 3826.0; in.closes = { 3815, 3813, 3811, 3810, 3809, 3808.8 };
      pfb::Box a = B(3797.6, 3801.6, 2.2, true); a.st = 'A'; a.filled = 340; in.wave.pb = { a }; in.wave.tg = { B(3846.0, 3850.0, 2.4, true) };
      const lvr::Out R = lvr::build(in); show(R);
      CHECK(R.lines.size() >= 1 && R.lines[0].text.find("with moderate bids (2.2x) that absorbed price (340 filled)") != std::string::npos);
      a.st = 'P'; in.wave.pb = { a, B(3793.0, 3795.0, 1.6, false) };
      const lvr::Out R2 = lvr::build(in); show(R2);
      CHECK(R2.lines.size() >= 1 && R2.lines[0].text.find("3793.0-3795.0") != std::string::npos && R2.lines[0].text.find("light bids (1.6x)") != std::string::npos); }
    // 8 words: liquidity size, retracement / extension snapping, times
    CHECK(lvr::magWord(3.0) == "heavy" && lvr::magWord(2.0) == "moderate" && lvr::magWord(1.5) == "light" && lvr::magWord(1.4).empty());
    CHECK(lvr::retTxt(0.62) == "62%" && lvr::retTxt(0.40) == "38%" && lvr::retTxt(0.71) == "71%" && lvr::extTxt(1.125) == "1.12" && lvr::extTxt(1.26) == "1.27");
    CHECK(lvr::hhmm(10 * 3600 + 36 * 60) == "10:36 AM" && lvr::hhmm(13 * 3600 + 5 * 60) == "1:05 PM" && lvr::hhmm(12 * 3600) == "12:00 PM");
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
