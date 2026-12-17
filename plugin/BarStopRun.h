// BarStopRun.h 1.3.0 (2026-12-17) - SDK-free: Price Wave's own SR / SRc / c badges when lsStopSpike is not on the chart.
// 1.3.0 (Rassul 2026-12-17 11:09 CT on 6E 'its there .. look' - the 8:48 AM LOD ran PhrL on a 99+ candle, no SR badge because it was not a new
// SESSION low; 11:10 "yeah , fix it , i need to see stop runs badge !"): RTH_RUNS - in RTH a candle that makes a new RTH low (high: 1+ tick past
// every earlier price since the RTH open) is a run too, of the nearest key level on its side that exists by then and that no candle has traded
// past since it existed (its stops still there); the SR candle / confirm / close-back rules as before. A new SESSION extreme keeps the 1.2.0 path.
// 1.3.0 also (Rassul 11:28 "lets add increasing volume with a ratio of 2x or more", "use VolTh value >=2 and bigger than the prior bar", "volth ratio"):
// the SR candle's volume test = BV 50+ OR BVMax 99+ OR (VolTH 2.0x+ AND more volume than the candle before); VolTH = volume / the average volume of
// the 14 candles before it (the Volume pane's VolTH, VolRangeLogic thStat: dead candles skipped, fewer than 14 = no VolTH).
// 1.2.0 (Rassul 2026-12-14 17:46 CT "change it to BV 50+ or BV Max 99+"): the SR candle needs BV 50+ (all candles) OR BVMax 99+ (the Volume
// pane's capped count, i.e. the biggest of its colour in 99+ candles); 1.1.0 (BVMax 50+) never went live.
// 1.1.0 (Rassul 2026-12-14 16:00 CT "so maybe it is better to also allow BVMax", 16:01 "are you sure , i have BVMax at 99+", 16:05 "just look for the
// the BVmax"; copper 7:21 AM ONL run, BV 5 but BVG 99+): the SR candle is the one with BVMax 50+ - BVMax = the larger of BV (all candles) and
// BVG / BVR (same-colour candles), counted as the Volume pane counts it (VolRangeLogic statFor: stop at the first candle as big or bigger,
// cap 99, at most 1500 back, green = close >= open). The 1.0.0 spike test (2x the candle before or BV 10+) and the separate BV 50 check are gone.
// Rassul 2026-12-14 10:10 CT "why is there no stop run badge on copper ?", 10:16 "i am not using stop spike indicator , can another indicator
// place the badge instead ?", 10:24 (sr-badge-mockup.html v0.1) "isn't there a rule that a level can get a stop run only once , unless it was
// run deeper ?", "the way it was designed before", "Go, mockup first".
// lsStopSpike's rules (StopSpikeLogic.h) on closed candles - Price Wave has no order feed, so the spike is the candle's volume, and the push
// is E and the 3 candles before it (Stop Spike looks 15 back):
//   LEVELS   key PRICE levels only (his 12-06 rule: no VAH / VAL / POC / gamma): ON, London, Asia, the prior hour, PD, PF, PW, CW (10:46 "or CW
//            right") (LRA-KeyLevels), each only once it exists: PD / PF / PW / CW from the 5:00 PM open, Asia after 2:00 AM, London after 7:30 AM, ON and the prior hour
//            at the RTH open (SessionVWAPLogic rthOf: HG 7:10).
//   RUN      a candle E making a NEW SESSION LOW (HIGH) 1+ tick past every earlier price of the session and past a key level on its side;
//            E holds: the next 3 candles (all 3 closed - review: with 2 a 3rd candle 1 tick past E removed a shown badge) do not trade beyond it.
//   WHOLE    (review; Stop Spike 1.3.2 covered()) the whole session is on the chart: its first candle ends by 5:06 PM (2 candles) and no
//            two candles are more than 30 minutes apart - else no badge (a level taken in the missing hours would look fresh).
//   ONCE     (10:27 "the first one already identified the stop run , can yo tell me about the deeper rule", recommendation sent 10:31; 10:33 "the
//            first run was the stop run of the key level and it was already found , so lets just keep it like that .. build the badge") a level's
//            stops run once: ONLY the FIRST push through a key level gets a badge, "SR <level>" (DEEPER_RUNS false). The 10:31 option, kept
//            switched off: a later push past the session's earlier low (high) runs the
//            new stops under THAT low, so it is labelled "LOD" / "HOD" (RTH; "Low" / "High" outside it), never the key level again, and counts
//            only when that low is a real stop pool: it held 10+ candles, price bounced 1+ ATR(14) away from it, and the push goes less than
//            1 ATR past it (farther = a break - his 12-13 rule). Either way the SR candle or one of the 2 after it closes back across the
//            level / the earlier low (else it is a break - his 12-06 rule).
//   SR CANDLE  among E and the PIVOT_BARS (2) candles before it (the low on the SR candle or within 2 candles after it, his 12-09 rule):
//            past the level, beyond the 20 candles before it, with BV >= BV_MIN (50; his 12-11 rule) OR BVMax >= BVMAX_MIN (99; 1.2.0,
//            17:46 "BV 50+ or BV Max 99+"); the strongest (biggest BVMax) wins, then the later one.
//   BVMAX    the larger of BV (how many candles in a row before it had less volume) and BVG / BVR (the same over green / red candles
//            only, by the candle's own colour), as the Volume pane shows it (cap 99).
//   CONFIRM  a low: the SR candle or the next is green or a doji (body <= 1 tick), or the 2nd after is green (a high: red). Only a
//            confirmed run is shown: SRc = the SR candle confirmed itself, else SR + a c on the confirming candle.
// The caller keeps only the latest stop run per Price Wave wave (spm::latestPerWave, his 12-08 rule) and publishes the latest to the RS box's
// SR row (LRA_SRH_), so the badge and the box agree (his 12-09 rule). Tests: tests_sweepcob/t_bsr198.cpp (1.1.0: t_bsr197.cpp, 1.0.0: t_bsr196.cpp).
#pragma once
#include "SpikeMarks.h"
#include "StopSpikeLogic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace bsr {
static const char* const VERSION = "1.5.0";   // 1.5.0 the stop run at every Cob origin (Rassul 2026-12-17 15:13 / 15:32 CT)
// was static const char* const VERSION = "1.4.0";   // 1.4.0 the climax spike (Rassul 2026-12-17 13:52 "go"); was "1.3.0" RTH_RUNS (11:10); was "1.2.0"
static const int BV_MIN = 50;          // his 12-11 rule (Stop Spike SR_BV_MIN): BV (all candles) 50+ ...
static const int BVMAX_MIN = 99;       // ... or BVMax 99+ (1.2.0, 17:46 "change it to BV 50+ or BV Max 99+"; 99 = the Volume pane's cap, shown "99+")
static const int BVM_CAP = 99, BVM_LOOK = 1500;   // (1.1.0) as VolRangeLogic CAP / LOOK: counts stop at 99, at most 1500 candles back
static const int PIVOT_BARS = 2;       // his 12-09 rule
static const int HOLD_BARS = 3, HOLD_MIN = 3;   // (review) all 3 candles after E closed: a badge is decided once and never removed (no repaint)
static const long long HOLE_SEC = 30 * 60;      // (review) Stop Spike's HOLE_SEC: two session candles farther apart = part of the session is missing
static const int EXT_N = 20;           // the SR candle is beyond the 20 candles before it
static const double VOLTH_MIN = 2.0;   // (1.3.0, Rassul 11:28) ... or VolTH 2.0x+ with more volume than the candle before
static const int VOLTH_N = 14;         // VolTH = volume / VMA(14), as the Volume pane (VolRangeLogic TH_N)
static const bool DEEPER_RUNS = false;   // (10:33 "the first run was the stop run of the key level and it was already found , so lets just keep it like that") a later push past the
                                         // earlier low is NOT a stop run: only the first run of a key level gets a badge (true = the 10:31 'SR LOD' recommendation, kept for later)
static const bool CLIMAX_RUNS = true;  // (1.3.0, Rassul 2026-12-17 12:19-12:28 CT CL 10:42 HOD "do you see the sr in cl ?", "did you see the sr in crude ?") a new session / RTH extreme
                                       // with no key level: the SR candle BVMax 99+ or the VolTH rule, and a close back past its open = "SR HOD" / "SR LOD"
static const int CLIMAX_POOL = 5;      // (1.3.0) a climax run: the earlier extreme it runs is 5+ candles old
static const bool RTH_RUNS = true;     // (1.3.0, Rassul 2026-12-17 11:10) a new RTH low / high that runs a level whose stops were still there gets a badge too
static const int POOL_BARS = 10, ATR_N = 14, PUSH_BARS = 3;   // the earlier low's stop pool: held 10+ candles; ATR(14); the push = E and the 3 candles before

struct Bar { long long t = 0; double o = 0, h = 0, l = 0, c = 0, v = 0; };   // t = END, local seconds
struct Lv { std::string name; double px = 0; };
struct Why { long long t = 0; int side = 0; std::string lvl, why; int bv = 0; };   // a run that failed a rule (status / tests); bv = the BVMax (1.1.0)

// (1.1.0) BVMax of every candle, as the Volume pane (VolRangeLogic statFor): BV = candles in a row before it with LESS volume (stops at the
// first one as big or bigger), BVG / BVR = the same over candles of its own colour (green = close >= open); the larger; capped at 99; 0 for no volume
struct BvStats { std::vector<int> all, mx; };   // (1.2.0) BV (all candles) and BVMax per candle
inline BvStats bvStats(const std::vector<Bar>& B) {
    const int n = (int)B.size(); BvStats r; r.all.assign((size_t)n, 0); r.mx.assign((size_t)n, 0);
    for (int i = 0; i < n; ++i) { const double x = B[(size_t)i].v; if (!(x > 0)) continue; const bool g = B[(size_t)i].c >= B[(size_t)i].o;
        int all = 0, same = 0; bool da = false, ds = false; const int lo = std::max(0, i - BVM_LOOK);
        for (int j = i - 1; j >= lo && !(da && ds); --j) { const bool big = B[(size_t)j].v >= x;
            if (!da) { if (big || all >= BVM_CAP) da = true; else ++all; }
            if (!ds && (B[(size_t)j].c >= B[(size_t)j].o) == g) { if (big || same >= BVM_CAP) ds = true; else ++same; } }
        r.all[(size_t)i] = all; r.mx[(size_t)i] = std::max(all, same); }
    return r; }
inline std::vector<int> bvMax(const std::vector<Bar>& B) { return bvStats(B).mx; }
// (1.3.0) VolTH of candle k (volume / the average volume of the VOLTH_N live candles before it; a dead candle = no volume) and the live candle before it;
// fewer than VOLTH_N live candles before = NAN
inline double volTh(const std::vector<Bar>& B, int k, double* prevV = nullptr) {
    if (prevV) *prevV = NAN;
    if (k < 1 || k >= (int)B.size() || !(B[(size_t)k].v > 0)) return NAN;
    double s = 0; int m = 0; for (int j = k - 1; j >= 0 && m < VOLTH_N; --j) { if (!(B[(size_t)j].v > 0)) continue; if (m == 0 && prevV) *prevV = B[(size_t)j].v; s += B[(size_t)j].v; ++m; }
    return m < VOLTH_N || !(s > 0) ? NAN : B[(size_t)k].v / (s / m); }

// +1 = a high level (buy stops over it), -1 = a low level, 0 = not a stop-run level
inline int sideOf(const std::string& n) {
    static const char* const HI[] = { "ONH", "LonHI", "AsiaHI", "AHI", "PHH", "PhrH", "PDH", "PFH", "PWH", "CWH" };   // (10:46 "or CW right") + this week's high / low
    static const char* const LO[] = { "ONL", "LonLO", "AsiaLO", "ALO", "PHL", "PhrL", "PDL", "PFL", "PWL", "CWL" };
    for (const char* x : HI) if (n == x) return 1;
    for (const char* x : LO) if (n == x) return -1;
    return 0;
}
// when the level exists, local seconds; sessStart = the session's 5:00 PM
inline long long knownAt(const std::string& n, long long sessStart, int openMin) {
    if (n.compare(0, 2, "PD") == 0 || n.compare(0, 2, "PF") == 0 || n.compare(0, 2, "PW") == 0 || n.compare(0, 2, "CW") == 0) return sessStart;   // CWH / CWL: fixed at the session start (KeyLevelsLogic)
    if (n.compare(0, 4, "Asia") == 0 || n == "AHI" || n == "ALO") return sessStart + 9 * 3600;            // 2:00 AM
    if (n.compare(0, 3, "Lon") == 0) return sessStart + 14 * 3600 + 30 * 60;                              // 7:30 AM
    return sessStart + 7 * 3600 + (long long)openMin * 60;                                                // ON / prior hour: the RTH open
}
inline long long sessStartOf(long long t) {   // the 5:00 PM that opened the session holding a candle ending at t
    const long long d = sspk::floorDiv(t, 86400), mod = t - d * 86400;
    return (mod > 17 * 3600 ? d : d - 1) * 86400 + 17 * 3600;
}

// every confirmed stop run of the session holding the last closed candle, as SpikeMarks marks (side -1 = a low, +1 = a high)
inline std::vector<spm::Mark> calls(const std::vector<Bar>& B, const std::vector<Lv>& L, int spb, int openMin, double tick,
                                    std::vector<Why>* why = nullptr, int bvMin = BV_MIN, bool deeper = DEEPER_RUNS, bool thRule = true, bool climax = CLIMAX_RUNS) {   // (1.3.0) thRule: the VolTH way in (false = 1.2.0)
    std::vector<spm::Mark> out; const int n = (int)B.size();
    if (n < 4 || !(tick > 0) || spb <= 0) return out;
    const long long ss = sessStartOf(B[(size_t)n - 1].t); int j0 = n - 1;
    while (j0 > 0 && B[(size_t)j0 - 1].t > ss) --j0;
    {   // (review) the whole session must be on the chart (IRT reopened before its back-fill finished = a taken level looks untaken)
        auto hm = [](long long t) { const long long d = ((t % 86400) + 86400) % 86400; char b[16]; std::snprintf(b, sizeof b, "%02lld:%02lld", d / 3600, (d % 3600) / 60); return std::string(b); };
        auto gap = [&](const std::string& w) { if (why) { Why y; y.t = B[(size_t)n - 1].t; y.side = 0; y.lvl = "session"; y.why = w; why->push_back(y); } return out; };
        if (B[(size_t)j0].t > ss + 2LL * spb) return gap("part of the session is missing (first candle " + hm(B[(size_t)j0].t) + ")");
        for (int k = j0 + 1; k < n; ++k) if (B[(size_t)k].t - B[(size_t)k - 1].t > HOLE_SEC)
            return gap("part of the session is missing (" + std::to_string((B[(size_t)k].t - B[(size_t)k - 1].t) / 60) + "-min hole before " + hm(B[(size_t)k].t) + ")");
    }
    const BvStats bst = bvStats(B); const std::vector<int>& bv = bst.mx; const std::vector<int>& bva = bst.all;   // (1.2.0) BVMax and BV, as the Volume pane
    const double eps = tick * 0.25;
    auto ext = [&](int i, int s) { return s < 0 ? B[(size_t)i].l : B[(size_t)i].h; };
    auto beyond = [&](double a, double b, int s) { return s < 0 ? a <= b - tick + eps : a >= b + tick - eps; };   // a is 1+ tick past b
    std::vector<std::pair<long long, int> > done;
    const long long rthT = ss + 7 * 3600 + (long long)openMin * 60;   // (1.3.0) the RTH open (local seconds)
    int r0 = j0; while (r0 < n && B[(size_t)r0].t - spb < rthT) ++r0;   // (1.3.0) the first RTH candle
    // (1.3.0) the start of the push into E: after the last candle that went past E's extreme, the candle with the highest high (a low run; mirror)
    auto pushStart = [&](int e, int s) { const double xe = s < 0 ? B[(size_t)e].l : B[(size_t)e].h; int a = e - 1;
        while (a >= j0 && !(s < 0 ? B[(size_t)a].l < xe - tick * 0.25 : B[(size_t)a].h > xe + tick * 0.25)) --a;
        int ps = std::max(j0, a + 1); double hb = s < 0 ? B[(size_t)ps].h : B[(size_t)ps].l;
        for (int k = ps; k < e; ++k) { const double x = s < 0 ? B[(size_t)k].h : B[(size_t)k].l; if (s < 0 ? x > hb : x < hb) { hb = x; ps = k; } }
        return ps; };
    struct RK { long long t; int s; std::string lvl; int ps; }; std::vector<RK> rk;   // (1.3.0) the RTH runs: one badge per level per push (the latest)
    for (int s : { -1, 1 }) {
        double reach = 0; bool have = false;   // the session's earlier reach on this side
        double rreach = 0; bool rhave = false;   // (1.3.0) the RTH's earlier reach on this side
        for (int e = j0; e < n; ++e) {
            const double xe = ext(e, s);
            const bool newX = have && beyond(xe, reach, s);
            if (!have || (s < 0 ? xe < reach : xe > reach)) { reach = xe; have = true; }
            const bool inR = B[(size_t)e].t - spb >= rthT;
            const bool newR = RTH_RUNS && inR && rhave && beyond(xe, rreach, s);   // (1.3.0) a new RTH extreme
            if (inR && (!rhave || (s < 0 ? xe < rreach : xe > rreach))) { rreach = xe; rhave = true; }
            if (!newX && !newR) continue;
            int after = 0; bool holds = true;
            for (int k = e + 1; k < n && k <= e + HOLD_BARS; ++k) { ++after; if (s < 0 ? B[(size_t)k].l < xe : B[(size_t)k].h > xe) { holds = false; break; } }
            if (!holds || after < HOLD_MIN) continue;
            // the reach BEFORE this push (E and the PUSH_BARS candles before it are one push) and the candle that made it
            const int w0 = std::max(j0, e - PUSH_BARS); double pre = 0; int ri = -1;
            for (int k = j0; k < w0; ++k) { const double x = ext(k, s); if (ri < 0 || (s < 0 ? x < pre : x > pre)) { pre = x; ri = k; } }
            // the key levels on this side that exist by E's start, that E passed and the session had NOT passed before this push
            const long long eStart = B[(size_t)e].t - spb; double best = 0; bool any = false, ranBefore = false;
            // (1.3.0) an RTH extreme that is not the session's: a level whose stops are still there = no candle since it existed traded past it before this push
            const int psb = newX ? -1 : pushStart(e, s), lim = newX ? w0 : std::min(w0, psb);   // (1.3.0) its stops still there when this push started
            auto ranSince = [&](const Lv& v) { const long long ka = knownAt(v.name, ss, openMin); for (int k = j0; k < lim; ++k) if (B[(size_t)k].t - spb >= ka && beyond(ext(k, s), v.px, s)) return true; return false; };
            if (newX) for (const Lv& v : L) { if (sideOf(v.name) != s || !(v.px > 0)) continue;
                if (ri >= 0 && beyond(pre, v.px, s)) { if (knownAt(v.name, ss, openMin) <= eStart) ranBefore = true; continue; }   // its stops were run earlier (a level that exists)
                if (knownAt(v.name, ss, openMin) > eStart || !beyond(xe, v.px, s)) continue;
                if (!any || std::fabs(v.px - xe) < std::fabs(best - xe)) { best = v.px; any = true; } }
            else for (const Lv& v : L) { if (sideOf(v.name) != s || !(v.px > 0)) continue;
                if (knownAt(v.name, ss, openMin) > eStart || !beyond(xe, v.px, s) || ranSince(v)) continue;
                if (!any || std::fabs(v.px - xe) < std::fabs(best - xe)) { best = v.px; any = true; } }
            std::string name; bool pool = false, clim = false;
            if (any) {
                std::string lvl; for (const Lv& v : L) if (sideOf(v.name) == s && std::fabs(v.px - best) < eps && knownAt(v.name, ss, openMin) <= eStart) { if (!lvl.empty()) lvl += " / "; lvl += v.name; }
                int nm = 0; name = sspk::boardName(lvl, nm);
            } else if (climax && inR) {   // (1.3.0) a climax run (RTH only): the stops past the earlier extreme (the session's, or the RTH's for an RTH extreme) with no key level
                double ref = 0; bool rf = false; int rk = -1; const int k0 = newX ? j0 : r0;
                for (int k = k0; k < w0; ++k) { const double x = ext(k, s); if (!rf || (s < 0 ? x < ref : x > ref)) { ref = x; rf = true; rk = k; } }
                if (!rf || e - rk < CLIMAX_POOL) continue;   // the earlier extreme held 5+ candles: a pool of stops (CL 12-17: the 10:15 double top 80.92, run at 10:39 - 10:42)
                name = inR ? (s < 0 ? "LOD" : "HOD") : (s < 0 ? "Low" : "High"); best = ref; clim = true;
            } else {
                if (!newX) continue;                                                                    // (1.3.0) an RTH extreme: a key level whose stops were still there, or nothing
                if (!deeper || !ranBefore || ri < 0) continue;                                          // (10:33) first runs only; no key level run this session yet
                // a run of the stops under the earlier low: a real pool (held, bounced) and a shallow push
                double atr = 0; int na = 0;
                for (int k = std::max(1, e - ATR_N); k < e; ++k) { const Bar& x = B[(size_t)k]; const double pc = B[(size_t)k - 1].c;
                    atr += std::max(x.h - x.l, std::max(std::fabs(x.h - pc), std::fabs(x.l - pc))); ++na; }
                atr = na > 0 ? atr / na : 0;
                double away = 0; for (int k = ri + 1; k < e; ++k) away = std::max(away, s < 0 ? B[(size_t)k].h - pre : pre - B[(size_t)k].l);
                auto fail0 = [&](const std::string& w) { if (why) { Why y; y.t = B[(size_t)e].t; y.side = s; y.lvl = "earlier low"; y.why = w; y.bv = bv[(size_t)e]; why->push_back(y); } };
                if (!(atr > 0)) continue;
                if (e - ri < POOL_BARS) { fail0("the earlier low held " + std::to_string(e - ri) + " candles (< 10)"); continue; }
                if (away < atr) { fail0("no 1-ATR bounce from the earlier low"); continue; }
                if (std::fabs(xe - pre) >= atr) { fail0("1+ ATR past the earlier low: a break"); continue; }
                const long long rth = ss + 7 * 3600 + (long long)openMin * 60;
                const bool inRth = B[(size_t)ri].t - spb >= rth && eStart >= rth;
                name = inRth ? (s < 0 ? "LOD" : "HOD") : (s < 0 ? "Low" : "High"); best = pre; pool = true;
            }
            (void)pool;
            int pick = -1, spk = -1, best_bv = -1, best_all = -1; double best_th = -1;   // (1.4.0) spk = the best spike candle (used only when no candle past the extreme qualifies)
            for (int k = std::max(j0, e - PIVOT_BARS); k <= e; ++k) {
                // (1.4.0) a climax run: the SR candle may be the volume spike up to 2 candles before E that pushed into the earlier extreme without
                // passing it itself (a red candle for a low run, green for a high); CL 12-17: the 9:21 spike (BVMax 99), low 80.27 vs the 8:03 low 80.24, E 9:24 80.18
                const bool past = beyond(ext(k, s), best, s);
                const bool spike = clim && !past && k < e && (s < 0 ? B[(size_t)k].c < B[(size_t)k].o : B[(size_t)k].c > B[(size_t)k].o);
                if (k < 1 || (!past && !spike)) continue;
                bool x20 = true; if (newX && past) for (int j = std::max(0, k - EXT_N); j < k; ++j) if (s < 0 ? !(B[(size_t)k].l < B[(size_t)j].l) : !(B[(size_t)k].h > B[(size_t)j].h)) { x20 = false; break; }   // (1.3.0) an RTH run: E is the new extreme; the SR candle may be the break candle before it (Rassul 11:35 GC 9:03 "a bar that breaks but is a stop run")
                if (!x20) continue;
                if (bv[(size_t)k] > best_bv) best_bv = bv[(size_t)k];
                if (bva[(size_t)k] > best_all) best_all = bva[(size_t)k];
                double pv = NAN; const double th = volTh(B, k, &pv); if (std::isfinite(th) && th > best_th) best_th = th;
                const bool thOk = thRule && std::isfinite(th) && th >= VOLTH_MIN - 1e-9 && std::isfinite(pv) && B[(size_t)k].v > pv;   // (1.3.0) VolTH 2.0x+ and more than the candle before
                if (clim ? (bv[(size_t)k] < BVMAX_MIN && !thOk) : (bva[(size_t)k] < bvMin && bv[(size_t)k] < BVMAX_MIN && !thOk)) continue;   // (1.3.0) a climax run: BVMax 99+ or the VolTH rule                  // (1.2.0) BV 50+ or BVMax 99+; (1.3.0) or the VolTH rule
                if (spike) { if (spk < 0 || bv[(size_t)k] >= bv[(size_t)spk]) spk = k; continue; }
                if (pick < 0 || bv[(size_t)k] >= bv[(size_t)pick]) pick = k;
            }
            const bool isSpike = pick < 0 && spk >= 0; if (isSpike) pick = spk;   // (1.4.0)
            auto fail = [&](const std::string& w, int k) { if (why) { Why y; y.t = B[(size_t)k].t; y.side = s; y.lvl = name; y.why = w; y.bv = bv[(size_t)k]; why->push_back(y); } };
            if (pick < 0) { fail(best_bv < 0 ? std::string("not a 20-candle extreme")
                                             : "BV " + std::to_string(best_all) + " < " + std::to_string(bvMin) + ", BVMax " + std::to_string(best_bv) + " < " + std::to_string(BVMAX_MIN)
                                               + (!thRule ? std::string() : ", VolTH " + (best_th >= 0 ? [&]() { char b[24]; std::snprintf(b, sizeof b, "%.2fx", best_th); return std::string(b); }() : std::string("-")) + " < 2.0x or not up"), e);
                if (why && !why->empty()) why->back().bv = best_bv < 0 ? 0 : best_bv;   // (review 1.1.0) the BVMax the text names (the best of the 3 candles), not bar e's own
                continue; }   // (1.1.0) was "no spike" / "BV n < 50"
            int conf = -1;
            for (int d = isSpike ? e - pick : 0; d <= 2 && pick + d < n; ++d) {   // (1.4.0) a spike SR candle: the confirming candle is E or after
                const Bar& x = B[(size_t)pick + (size_t)d]; const int col = x.c > x.o ? -1 : (x.c < x.o ? 1 : 0);   // green confirms a low (-1)
                const bool doji = std::fabs(x.c - x.o) <= tick + eps;
                if (col == s || (d < 2 && doji)) { conf = d; break; }
            }
            if (conf < 0) { if (pick + 2 < n) fail("no confirming candle", pick); continue; }   // not decided yet when the 2nd candle after is still to come
            // (1.3.0) an RTH run: the close back may also be across the RTH's earlier extreme that already lay past the level (the low it ran)
            bool rOk = false; double rpre = 0; if (!newX) for (int k = r0; k < w0; ++k) { const double x = ext(k, s); if (!rOk || (s < 0 ? x < rpre : x > rpre)) { rpre = x; rOk = true; } }
            if (rOk && (!beyond(rpre, best, s) || !beyond(xe, rpre, s))) rOk = false;   // the earlier extreme lay past the level and E ran it
            const int backTo = (newX && !clim) ? pick + 2 : std::max(pick + 2, e + 2);   // (1.3.0) a climax run too: up to 2 candles after the extreme   // (1.3.0) an RTH run: the close back up to 2 candles after the extreme E
            bool back = false; for (int d = isSpike ? e - pick : 0; pick + d <= backTo && pick + d < n && !back; ++d) { const double c = B[(size_t)pick + (size_t)d].c;
                if (clim) { back = s < 0 ? (c > B[(size_t)pick].o || (isSpike && c > best)) : (c < B[(size_t)pick].o || (isSpike && c < best)); continue; }   // (1.3.0) a climax run: a close back past the SR candle's open; (1.4.0) a spike SR candle: or back across the earlier extreme E ran, from E on
                back = s < 0 ? (c > best || (rOk && c > rpre)) : (c < best || (rOk && c < rpre)); }
            if (!back) { if (backTo < n) fail("no close back across " + name, pick); continue; }
            const long long t = B[(size_t)pick].t;
            if (std::find(done.begin(), done.end(), std::make_pair(t, s)) != done.end()) continue;
            done.push_back(std::make_pair(t, s));
            spm::Mark m; m.t = t; m.side = s; m.self = conf == 0; m.lvl = name; m.sr = t; out.push_back(m);
            if (!newX) { RK x; x.t = t; x.s = s; x.lvl = name; x.ps = psb; rk.push_back(x); }
            if (conf > 0) { spm::Mark c; c.t = B[(size_t)pick + (size_t)conf].t; c.side = s; c.c = true; c.sr = t; out.push_back(c); }
        }
    }
    (void)rk;   // (1.3.0) a decided badge is never removed (the no-repaint test); the host keeps the latest per Price Wave wave
    std::sort(out.begin(), out.end(), [](const spm::Mark& a, const spm::Mark& b) { return a.t != b.t ? a.t < b.t : a.c < b.c; });
    return out;
}
// (1.5.0, Rassul 2026-12-17 15:13 CT "also make sure you look for the stoprun no matter the level around the origin of the cobs , do you understand !",
// 15:32 "Yes") a stop run at every Cob ORIGIN, whatever level the Cob swept (a key level, S1 / S2 / R1 / R2) and whether or not the origin is a
// session / RTH extreme: the SR candle is the origin candle or one of the 2 before it -
//   past the level (a tick through it) with the volume (BV 50+, BVMax 99+ or VolTH 2.0x and more than the candle before), the one with the biggest BVMax;
//   else (1.4.0's spike) a candle into the level that stopped short of it, before the origin, with that volume;
// the confirming candle as calls() (green for a low, the SR candle itself = SRc; a spike: the origin or after); a close back across the level
// within 2 candles of the SR candle or the origin. An origin that already has a stop-run badge of its side (the origin or 2 candles either side) is left alone.
struct CobO { long long t = 0; int side = 0; double px = 0; std::string name; };   // t = the origin candle's END; side -1 = a low origin (a Cob up), +1 = a high origin
inline std::vector<spm::Mark> cobRuns(const std::vector<Bar>& B, const std::vector<CobO>& C, double tick, const std::vector<spm::Mark>& have,
                                      std::vector<Why>* why = nullptr, int bvMin = BV_MIN) {
    std::vector<spm::Mark> out; const int n = (int)B.size();
    if (n < 4 || !(tick > 0) || C.empty()) return out;
    const BvStats bst = bvStats(B); const std::vector<int>& bv = bst.mx; const std::vector<int>& bva = bst.all;
    const double eps = tick * 0.25;
    auto ext = [&](int i, int s) { return s < 0 ? B[(size_t)i].l : B[(size_t)i].h; };
    auto beyond = [&](double a, double b, int s) { return s < 0 ? a <= b - tick + eps : a >= b + tick - eps; };
    auto idx = [&](long long t) { int lo = 0, hi = n - 1; while (lo <= hi) { const int md = (lo + hi) / 2; if (B[(size_t)md].t == t) return md; if (B[(size_t)md].t < t) lo = md + 1; else hi = md - 1; } return -1; };
    auto fail = [&](const CobO& c, const std::string& w) { if (why) { Why y; y.t = c.t; y.side = c.side; y.lvl = "Cob " + c.name; y.why = w; why->push_back(y); } };
    for (const CobO& c : C) {
        const int o = idx(c.t), s = c.side; if (o < 1 || (s != -1 && s != 1) || !(c.px > 0) || !std::isfinite(c.px)) continue;
        const long long ta = B[(size_t)std::max(0, o - 2)].t, tb = B[(size_t)std::min(n - 1, o + 2)].t;
        bool dup = false;
        for (const spm::Mark& m : have) if (!m.c && m.side == s && m.t >= ta && m.t <= tb) { dup = true; break; }
        for (const spm::Mark& m : out) if (!m.c && m.side == s && m.t >= ta && m.t <= tb) { dup = true; break; }
        if (dup) continue;
        if (!beyond(ext(o, s), c.px, s)) { fail(c, "the origin did not trade past " + c.name); continue; }
        int pick = -1, spk = -1, best_bv = -1, best_all = -1;
        for (int k = std::max(1, o - PIVOT_BARS); k <= o; ++k) {
            const bool past = beyond(ext(k, s), c.px, s);
            const bool spike = !past && k < o && (s < 0 ? B[(size_t)k].c < B[(size_t)k].o : B[(size_t)k].c > B[(size_t)k].o);
            if (!past && !spike) continue;
            best_bv = std::max(best_bv, bv[(size_t)k]); best_all = std::max(best_all, bva[(size_t)k]);
            double pv = NAN; const double th = volTh(B, k, &pv);
            const bool thOk = std::isfinite(th) && th >= VOLTH_MIN - 1e-9 && std::isfinite(pv) && B[(size_t)k].v > pv;
            if (bva[(size_t)k] < bvMin && bv[(size_t)k] < BVMAX_MIN && !thOk) continue;
            if (spike) { if (spk < 0 || bv[(size_t)k] >= bv[(size_t)spk]) spk = k; continue; }
            if (pick < 0 || bv[(size_t)k] >= bv[(size_t)pick]) pick = k;
        }
        const bool isSpike = pick < 0 && spk >= 0; if (isSpike) pick = spk;
        if (pick < 0) { fail(c, "BV " + std::to_string(std::max(0, best_all)) + ", BVMax " + std::to_string(std::max(0, best_bv)) + ": no volume"); continue; }
        const int d0 = isSpike ? o - pick : 0;
        int conf = -1;
        for (int d = d0; d <= 2 && pick + d < n; ++d) {
            const Bar& x = B[(size_t)pick + (size_t)d]; const int col = x.c > x.o ? -1 : (x.c < x.o ? 1 : 0);
            if (col == s || (d < 2 && std::fabs(x.c - x.o) <= tick + eps)) { conf = d; break; }
        }
        if (conf < 0) { if (pick + 2 < n) fail(c, "no confirming candle"); continue; }
        const int backTo = std::max(pick + 2, o + 2); bool back = false;
        for (int d = d0; pick + d <= backTo && pick + d < n && !back; ++d) { const double x = B[(size_t)pick + (size_t)d].c; back = s < 0 ? x > c.px : x < c.px; }
        if (!back) { if (backTo < n) fail(c, "no close back across " + c.name); continue; }
        spm::Mark m; m.t = B[(size_t)pick].t; m.side = s; m.self = conf == 0; m.lvl = c.name; m.sr = m.t; out.push_back(m);
        if (conf > 0) { spm::Mark k2; k2.t = B[(size_t)pick + (size_t)conf].t; k2.side = s; k2.c = true; k2.sr = m.t; out.push_back(k2); }
    }
    std::sort(out.begin(), out.end(), [](const spm::Mark& a, const spm::Mark& b) { return a.t != b.t ? a.t < b.t : a.c < b.c; });
    return out;
}
} // namespace bsr
