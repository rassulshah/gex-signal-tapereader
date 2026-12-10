// t_review_lvr.cpp - Levels Read 1.3.1 regression (every former BUG line must print "fixed"); from the independent review 2026-12-10: Levels Read 1.3.0 (LevelsReadLogic.h + the host's clock / session key from LevelsRead.cpp,
// replicated below) against the Stop Spike's board line (StopSpikeLogic.h boardSession / StopSpike.cpp localOf), plus OptProfileLogic opR.
// g++ -std=c++17 -O1 -fsanitize=address,undefined -Wall -Wextra -Wno-misleading-indentation -I.. t_review_lvr.cpp -o trl && ./trl
#include "../LevelsReadLogic.h"
#include "../StopSpikeLogic.h"
#include "../OptProfileLogic.h"
#include <cstdio>
#include <ctime>
#include <cstring>
static int bugs = 0, oks = 0, okFails = 0;
#define BUGCHK(name, c) do { if (c) std::printf("fixed  %s\n", name); else { ++bugs; std::printf("BUG    %s\n", name); } } while (0)
#define OKCHK(name, c) do { if (c) { ++oks; std::printf("ok     %s\n", name); } else { ++okFails; std::printf("FAIL   %s\n", name); } } while (0)
// LevelsRead.cpp 1.3.1 session(): nowLocal and the session key, copied as written (now with - 719468: days since 1970)
static long long lvrNowLocal(const struct tm& t) { long long y = t.tm_year + 1900; const unsigned m = (unsigned)t.tm_mon + 1, dd = (unsigned)t.tm_mday; y -= m <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dd - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (era * 146097 + (long long)doe - 719468) * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec; }
static long long lvrKey(const struct tm& t) { long long y = t.tm_year + 1900; const unsigned m = (unsigned)t.tm_mon + 1, dd = (unsigned)t.tm_mday;
    y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dd - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long long days = era * 146097 + (long long)doe - 719468; return t.tm_hour >= 17 ? days + 1 : days; }
// StopSpike.cpp ssh::localOf (the Stop Spike's local-seconds clock)
static long long ssLocal(const struct tm& t) { long long y = t.tm_year + 1900; const unsigned m = (unsigned)t.tm_mon + 1, d = (unsigned)t.tm_mday; y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy; return (era * 146097 + (long long)doe - 719468) * 86400LL + t.tm_hour * 3600LL + t.tm_min * 60LL + t.tm_sec; }
static struct tm tmOf(int y, int mo, int d, int h, int mi) { struct tm t; std::memset(&t, 0, sizeof t); t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = d; t.tm_hour = h; t.tm_min = mi; return t; }
static pfb::Box box(double lo, double hi, double r, char st = 0, long long filled = 0, bool gold = false) { pfb::Box b; b.lo = lo; b.hi = hi; b.ratio = r; b.st = st; b.filled = filled; b.gold = gold; return b; }
static bool has(const lvr::Out& o, const char* s) { for (const auto& l : o.lines) if (l.text.find(s) != std::string::npos) return true; return false; }
static void dump(const lvr::Out& o) { for (const auto& l : o.lines) std::printf("         | %s\n", l.text.c_str()); }
int main() {
    // ---- R1 HIGH: the host's clock and session key are 719,468 days off the Stop Spike's: every stop run is rejected
    { const struct tm srT = tmOf(2026, 12, 10, 9, 33), nowT = tmOf(2026, 12, 10, 9, 39);
      const long long srEnd = ssLocal(srT);                                     // the Stop Spike's SR candle end
      const long long ses = sspk::boardSession(srEnd);                          // the session it posts
      char line[200]; std::snprintf(line, sizeof line, "5000|%lld|1|ONL|%lld|2.50|-1.000|1|1|0|-1.00|0|2|2.50|2|-1|-1.00", ses, srEnd);
      lvr::StopRun sr; const bool got = lvr::decStopRun(line, 5000, lvrKey(nowT), sr);
      std::printf("       R1 host session key %lld vs Stop Spike session %lld; nowLocal - srEnd = %lld s\n", lvrKey(nowT), ses, lvrNowLocal(nowT) - srEnd);
      BUGCHK("R1 a confirmed ONL stop run of this session is read by the Levels Read", got && sr.ok);
      lvr::In in; in.sr = sr; in.sr.ok = true; in.sr.dir = 1; in.sr.t = srEnd; in.now = lvrNowLocal(nowT); in.spb = 180;
      BUGCHK("R1b nowLocal is on the Stop Spike's clock (6 min after the run = fresh)", in.now - in.sr.t == 360); }
    // ---- R2 MEDIUM: freshness counted from the SR candle, but the run is only posted once its pivot is decided (up to ~5 candles later)
    { lvr::In in; in.px = 7205; in.tick = 0.25; in.box = 1.0; in.spb = 180; in.sr.ok = true; in.sr.dir = 1; in.sr.name = "ONL"; in.sr.t = 100000; in.sr.x = 2.5; in.sr.mag = 2;
      in.now = 100000 + 6 * 180;   // posted when the pivot was decided 5 candles on; the Levels Read sees it on the next candle
      pfb::Level l; l.name = "PDH"; l.px = 7215; in.lv.push_back(l); pfb::Level l2; l2.name = "PDL"; l2.px = 7195; in.lv.push_back(l2);
      pfb::Liq q; q.side = 'A'; q.lo = 7215; q.hi = 7216; q.ratio = 2.2; q.state = "rest"; q.level = "PDH"; in.lq.push_back(q);
      pfb::Liq q2; q2.side = 'B'; q2.lo = 7194; q2.hi = 7195; q2.ratio = 2.2; q2.state = "rest"; q2.level = "PDL"; in.lq.push_back(q2);
      in.closes = { 7206, 7205.5, 7205, 7204.5, 7204, 7204 };   // drifting down: without the run's flip the read targets PDL
      const lvr::Out o = lvr::build(in); dump(o);
      BUGCHK("R2 a just-posted sell-stop run still flips the target up (PDH)", has(o, "targeting 7215")); }
    // ---- R3 (a lone small order reading 8.0x) is fixed at the source: LiqProfile 1.4.0 gives a box a ratio only with 1 big order x 2 min (t_lqp)
    // ---- R4 MEDIUM: an options strike up to 15 boxes beyond the target votes 'options resistance' at the target
    { lvr::In in; in.px = 7200; in.tick = 0.25; in.box = 1.0; in.spb = 180;
      pfb::Level l; l.name = "ONH"; l.px = 7204; in.lv.push_back(l);
      pfb::Liq q; q.side = 'A'; q.lo = 7204; q.hi = 7205; q.ratio = 2.2; q.state = "rest"; q.level = "ONH"; in.lq.push_back(q);
      pfb::Opt op; op.role = "opR"; op.px = 7218; op.ratio = 2.0; op.state = "Hold"; in.op.push_back(op);   // 13 boxes above the zone
      in.closes = { 7198, 7199, 7200 };
      const lvr::Out o = lvr::build(in); dump(o);
      BUGCHK("R4 an opR 13 boxes beyond the zone does not count as resistance at the zone", !has(o, "options resistance")); }
    // ---- R5 MEDIUM: the pullback target is the gold / biggest box, not the next box price meets
    { lvr::In in; in.px = 109.5; in.tick = 0.25; in.box = 1.0; in.waveOn = true; in.spb = 180;
      in.wave.dir = 1; in.wave.org = 100; in.wave.ext = 112; in.wave.cover = 1;
      in.wave.pb.push_back(box(107, 108, 2.4)); in.wave.pb.push_back(box(101, 102, 1.6, 0, 0, true));   // 107 nearest, 101 gold (LPoc = first from the origin)
      in.closes = { 111, 110.5, 109.5 };
      const lvr::Out o = lvr::build(in); dump(o);
      BUGCHK("R5 a Rly pulling back from 109.5 targets the 107-108 bids first", has(o, "at 107")); }
    // ---- correct: no stop run line when the board says none; a level zone with pulled bids reads 'go through'
    { lvr::StopRun sr; OKCHK("OK-R1 an empty board line (no run) is rejected", !lvr::decStopRun("5000|20797|0||0|-1|-1|0|0|0|-1|0|-1|-1", 5000, 20797, sr) && !sr.ok); }
    { lvr::In in; in.px = 7201.5; in.tick = 0.25; in.box = 1.0; in.spb = 180;
      pfb::Level l; l.name = "ONL"; l.px = 7200; in.lv.push_back(l);
      pfb::Liq q; q.side = 'B'; q.lo = 7199; q.hi = 7200; q.ratio = 2.5; q.state = "pulled"; q.level = "ONL"; in.lq.push_back(q);
      in.closes = { 7204, 7203, 7201.5 };
      const lvr::Out o = lvr::build(in);
      OKCHK("OK-R2 pulled bids at ONL below price = 'Likely to go through'", has(o, "Likely to go through") && has(o, "being pulled")); }
    // ---- options: opR / opS are always above / below the BUILD price (OptProfileLogic) - a stale record is what puts opR under price
    { ovl::Hist H; H.k = { 3700, 3725, 3750, 3775, 3800 }; H.t = { ovl::ctKey(2026, 12, 10, 9 * 3600) }; H.v = { { 100, 200, 900, 300, 100 } };
      const opf::Out a = opf::build(H, 0, 3739, 80, opf::Ctx()), b = opf::build(H, 0, 3765, 80, opf::Ctx());
      OKCHK("OK-O1 opR 3750 at price 3739; at 3765 opR is above (3775) and 3750 becomes opS", a.ok && a.rows[(size_t)a.up].k == 3750 && b.ok && b.rows[(size_t)b.up].k > 3765 && b.rows[(size_t)b.dn].k == 3750);
      std::vector<pfb::Opt> v; pfb::Opt q; q.role = "opR"; q.px = 3750; q.ratio = 3; q.state = "Hold"; v.push_back(q); const std::string rec = pfb::encOpts(1000, v);
      BUGCHK("O2 a 10-minute-old opR record is refused by the Levels Read (9 min still used)", !lvr::fresh(rec, 1000 + 600001) && lvr::fresh(rec, 1000 + 540000)); }
    std::printf("%d bug tests failing on the current code, %d correct-behaviour tests passed, %d failed\n", bugs, oks, okFails);
    return (okFails || bugs) ? 1 : 0;
}
