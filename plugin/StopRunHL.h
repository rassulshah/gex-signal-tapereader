// StopRunHL.h 1.0.0 (2026-12-05) - SDK-free: the STOP RUN pane of Price Wave (lsSweepCobZig 1.52.0) - a narrow box down the left side
// of the price chart, one row per market: that market's latest Big stop run (or the nightly's line) through a level of the HOD / LOD stats.
// Rassul 2026-12-05 14:51 CT "create a stoprun line which identifies stop runs from major key levels and support and resistance levels ...
// for every market ... a moderate or higher stop run of a key level that can lead to a key reversal ... a vertical pane on the left hand
// side of the chart", 15:22 "The starting point would be the hod lod statistics where we clearly see that there is usually a sweep of
// some level associated with the hod and lod ... determine where and how the stops were run and how the market turned after the
// extremity", 15:31 "Note the market nuances", 15:50 "Use only the levels we already track in the hod lod stats because I want this
// connected to those stats learning from them", 15:51 "analysis of those high or low of day stopruns should be sharpening this as part of
// the nightly review", 15:52 "the name of the market to the left ... by itself", "This is good. Build." (mockup stoprun-pane.html v6).
//   LEVELS   the HOD / LOD stats' levels only (lra.hodlod_levels SWEEP_KEYS = lsHodLod's sweep rows): HOD side PHH (PhrH), ONH / LonHI /
//            AsiaHI (ON3), DPoc, VAH, PDH, PFH; LOD side PHL (PhrL), ONL / LonLO / AsiaLO, DPoc, VAL, PDL, PFL - today's prices from the
//            Limit Profile's LRA-KeyLevels-<MKT>.csv (hsw::parseKeys), a level counting only on its side of today's RTH open, as the stats.
//   PUSH     an RTH candle trading 2+ ticks through a level after the candle before was on the other side; it runs on until 3 closes
//            in a row back across the level or a close 1 ATR(14) back from its extreme; candles sharing an extreme are one push, its level
//            = the one nearest the extreme, "lv" = how many levels it took. (lra.hodlod_sweep 1.1.0, the same rules.)
//   STOPS    the push's biggest burst: the attackers' volume (IRT volume at price: sells at the bid under a low, buys at the ask over a
//            high) on a candle / the mean of the 20 candles before (5+), the crossing to the extreme. Size words: Light < 1.0x, Moderate,
//            Strong 1.5x, Big 2.5x, Huge 4x.
//   LIKE A HOD / LOD RUN (15:55 "The probabilities are so low that there is no point in even showing them, better to just identify stop
//            runs similar to the stop runs of levels that are mentioned in the hod lod stats"): a row shows a push that looks like the
//            stop runs that MADE the day's high / low at these levels, per market - its burst at least MIN_X (the 25th percentile of those
//            runs' bursts) and no deeper than MAX_ADR x the ADR (their 90th percentile); the nightly lra.hodlod_sweep re-fits both from
//            every new high / low (lsFlexLevels\LRA-StopRunHL-<MKT>.csv: VERSION,1 / MARKET / MIN_X / MAX_ADR / ADR,<value>,<session> /
//            ASOF). No odds are shown. Compiled: MIN_X 1.5, no depth cap.
//   AFTER    (15:57 "use the 3rd line for hitback and absorbtion or whatever typically happens after a stoprun and reversal and mention the
//            magnitude of the hit back") line 3: the defenders' hit back = their market orders (IRT volume at price: buys at the ask after a
//            run under a low) on the 3 candles after the extreme x the mean of the 20 candles before, with its size word ("Strong hit back
//            2.1x"; under 1.5x = "No hit back"); "Absorbed" when the extreme candle's attackers were 2.0x+ and it closed back inside the
//            level (SeqMarks A); else "back inside" / "holding beyond". Resting-order (limit) hit backs need the live book - not in this pane.
//   SHARED   each 3-minute chart publishes its market's row (LRA_SRH_<MKT>, the process environment, like the Cob box); every chart draws
//            all markets.
#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace srh {
static const char* const VERSION = "1.7.1";   // 1.7.1 (2026-12-07 12:28 CT, Rassul "for the SR leave the magnitude and add the BVMax value"): line 3 = "Light 0.8x \xB7 BVM 35" (12:28 "to save space just use BVM")
// was VERSION = "1.7.0";   // 1.7.0 (2026-12-07 11:46 CT, Rassul "sort by putting the latest stop runs on top"): the tiles with a stop run newest first (by the run candle's time), the markets with none after them in the usual order; (11:58-11:59 "replace the bottom line with the BVMax value", "you can use BVMax and VolTH value on that line instead") a Stop Spike line with a 16th / 17th field (BVMax / VolTH) shows "BVMax 35 \xB7 VolTH 2.3x" as line 3
// was VERSION = "1.6.0";   // 1.6.0 (2026-12-07 08:43 CT Rassul "also implement 90 min rule on SR box"): a market's stop run shows only for SR_MAX_S (90 min) after its candle; older = "no SR yet"
static const long long SR_MAX_S = 90 * 60;
// was VERSION = "1.5.0";   // 1.5.0 (2026-12-06 evening, Rassul "fix": the SR column should show the Stop Spike stop runs) a 15-field line (src 1 = SR, 2 = SRc) comes from lsStopSpike (LRA_SSP_<MKT>, its CONFIRMED stop runs); line 3 then reads "SRc \xB7 Big 9.6x" (the stop count vs normal). lsSweepCobZig prefers it per market; the older rule (LRA_SRH_) stays only for a market with no Stop Spike pane.
// was VERSION = "1.4.0";   // 1.4.0 (2026-12-06, Rassul 09:40 "go" on the Stop Run Study, 09:44 "the SR Lon lo was already swept on the move lower", 09:45 "how can you have stops below a level that is already ran ?"): (a) once price went through a level its stops are filled: a later push through it is a stop run only if it goes BEYOND the farthest earlier reach (else a re-test); (b) when the Reversal Read / lsSR order-feed engine publishes this market's graded stops (LRA_SRS_<MKT>, SRBack 1.2.0), a push is a stop run only if STOPS went through its level (on a re-push: beyond the earlier reach) (Light / Moderate / Big from the market's own stop size) - a push with no stops is not shown; line 3 then reads "Big 1.4x" (stop lots / the market's size) instead of the volume burst. No feed = as 1.3.0.   // was "1.3.0";   // 1.3.0 (2026-12-06 08:33 "some of these dont even run highs or lows") the push must also run the last swing low / high (3 candles each side) - matches lra.hodlod_sweep 1.4.0
// was VERSION = "1.2.0";   // 1.2.0 (2026-12-06 08:22-08:23 "are you sure you are measuring stop runs correctly ?", "ok fix") a stop run must close back across its level within 3 candles of its extreme; a level that broke (no close back) is gone for the session - matches lra.hodlod_sweep 1.3.0
// was VERSION = "1.1.1";   // 1.1.1 (2026-12-06 07:42 "swap time and the name of the market") time on line 1 with the level, the market big on line 2
// was VERSION = "1.1.0";   // 1.1.0 (22:16-22:24 his sketch, tile B, "build") a compact tile per market, header SR
// was VERSION = "1.0.5";   // 1.0.5 (21:59 his chart: the 3rd line touched the next row) rows 3 px taller
// was VERSION = "1.0.4";   // 1.0.4 (16:29 his chart: no box) a row = the market's fresh line whatever the clock's session (weekends show the last session); compact rows (3 lines + 3 px, 2 px apart) so 7 markets fit a normal price pane; rowsWith() drops markets with no line when it is short of room
// was "1.0.3";   // 1.0.3 (16:13 "dont put too much space to the right that is not needed"): the box is as wide as its longest line + 6 px
// was "1.0.2";   // 1.0.2 (2026-12-05 16:12 CT Rassul "i also want it to be simple i dont need the atr or the lv. the second line should simply be the magnitude of the stop run and the third should be the magnitude of the hitback"): line 2 "Big stop run 4.0x", line 3 "Strong hit back 2.1x" / "No hit back"
// was "1.0.1";   // 1.0.1 (2026-12-05 16:10 CT Rassul "make sure there is no blackspace on the left of the stop run box"): the rows fill the box edge to edge (1 px inside the frame) and the market name sits on the row's own colour - no dark block, no gap
static const double MIN_X_DEFAULT = 1.5;
static const double HB_MIN = 1.5;   // a hit back is named from Strong (1.5x) up; normal volume (about 1.0x) is not a hit back
static const int NORM_N = 20, NORM_MIN = 5, ATR_N = 14, PUSH_CAP = 60, RECLAIM_N = 3, SWING_K = 3;   // (1.2.0) RECLAIM_N: candles after the extreme for the close back
static const long long FRESH_MS = 6LL * 3600 * 1000;
static const char* const ORDER[7] = { "ES", "NQ", "CL", "GC", "HG", "NG", "EU" };
static const char* const WORDS[4] = { "Moderate", "Strong", "Big", "Huge" };
static const unsigned C_UP = 0x0016A34A, C_DN = 0x00DC2626, C_UPD = 0x0014532D, C_DND = 0x007F1D1D, C_NONE = 0x00262626,
                      C_BG = 0x00111111, C_EDGE = 0x00555555, C_DIM = 0x009CA3AF, C_TXT = 0x00D1D5DB, C_WHITE = 0x00FFFFFF;

// the HOD / LOD stats' RTH window (lra.hodlod_levels RTH, minutes after midnight CT)
inline void rth(const std::string& m, int& o, int& c) {
    if (m == "ES" || m == "NQ") { o = 510; c = 900; } else if (m == "CL" || m == "NG") { o = 480; c = 810; }
    else if (m == "GC") { o = 440; c = 750; } else if (m == "HG") { o = 430; c = 750; } else if (m == "EU" || m == "6E") { o = 440; c = 840; }
    else { o = 510; c = 900; }
}
inline std::string label(const std::string& m) { return m == "EU" ? "6E" : m; }
inline long long floorDay(long long t) { long long d = t / 86400; if (t < 0 && t % 86400) --d; return d; }
inline std::string word(double x) { return x < 0 ? "?" : x >= 4 ? "Huge" : x >= 2.5 ? "Big" : x >= 1.5 ? "Strong" : x >= 1.0 ? "Moderate" : "Light"; }
inline int wordIx(double x) { return x >= 4 ? 3 : x >= 2.5 ? 2 : x >= 1.5 ? 1 : x >= 1.0 ? 0 : -1; }

// ---- levels ----------------------------------------------------------------------------------------------------------------------
struct Lv { std::string key, name; double px = 0; int side = 0; };   // side -1 = a HOD level (above), +1 = a LOD level (below)
// one LRA-KeyLevels name -> its stats key on a side ("" = not a stats level)
inline std::string statKey(const std::string& n, int side) {
    static const char* const HI[][2] = { { "PHH", "PHH" }, { "ONH", "ON3" }, { "LonHI", "ON3" }, { "AsiaHI", "ON3" }, { "DPoc", "DPoc" }, { "VAH", "VAH" }, { "PDH", "PDH" }, { "PFH", "PFH" } };
    static const char* const LO[][2] = { { "PHL", "PHL" }, { "ONL", "ON3" }, { "LonLO", "ON3" }, { "AsiaLO", "ON3" }, { "DPoc", "DPoc" }, { "VAL", "VAL" }, { "PDL", "PDL" }, { "PFL", "PFL" } };
    for (int i = 0; i < 8; ++i) {
        const char* const* row = side < 0 ? HI[i] : LO[i];
        if (n == row[0]) return row[1];
    }
    return "";
}
inline std::string showName(const std::string& n) { return n == "PHH" ? "PhrH" : n == "PHL" ? "PhrL" : n; }
// the stats levels of today on each side of the RTH open
inline std::vector<Lv> statLevels(const std::vector<std::pair<std::string, double> >& keys, double open) {
    std::vector<Lv> out;
    for (const auto& k : keys) {
        if (!(k.second > 0) || !std::isfinite(k.second)) continue;
        for (int side : { -1, 1 }) {
            const std::string sk = statKey(k.first, side); if (sk.empty()) continue;
            if (side < 0 ? !(k.second > open) : !(k.second < open)) continue;
            Lv v; v.key = sk; v.name = showName(k.first); v.px = k.second; v.side = side; out.push_back(v);
        }
    }
    return out;
}

// ---- candles and the run ---------------------------------------------------------------------------------------------------------
struct Cdl { long long t = 0; double o = 0, h = 0, l = 0, c = 0; long long buy = -1, sell = -1; };   // t = END, local seconds
// (1.4.0) one graded stop of the order feed (SRBack's LRA_SRS_): side +1 = through a HIGH (buy stops), -1 = through a LOW (sell stops)
struct Stop { long long end = 0; int side = 0, grade = 0, visit = 1; double px = 0; long long lots = 0, thru = 0, past = 0, thr = 0; };
inline bool parseStops(const std::string& v, std::vector<Stop>& out) {
    out.clear(); if (v.size() < 5 || v.size() > 4000 || v.compare(0, 3, "S1|") != 0) return false;
    const size_t b = v.find('|', 3); if (b == std::string::npos) return false;
    size_t a = b + 1;
    while (a < v.size() && out.size() < 16) {
        size_t e = v.find(';', a); if (e == std::string::npos) e = v.size();
        const std::string one = v.substr(a, e - a); a = e + 1;
        char* p = nullptr; const char* q = one.c_str(); Stop t; double f[9]; int i = 0;
        for (; i < 9; ++i) { f[i] = std::strtod(q, &p); if (p == q || !std::isfinite(f[i])) break; q = p; if (*q == ',') ++q; else { ++i; break; } }
        if (i != 9) continue;
        t.end = (long long)f[0]; t.side = (int)f[1]; t.px = f[2]; t.grade = (int)f[3]; t.lots = (long long)f[4]; t.thru = (long long)f[5]; t.past = (long long)f[6]; t.thr = (long long)f[7]; t.visit = (int)f[8];
        if ((t.side != 1 && t.side != -1) || t.grade < 0 || t.grade > 3 || !(t.px > 0) || t.end <= 0) continue;
        out.push_back(t);
    }
    return !out.empty();
}
inline const char* gradeWord(int g) { return g >= 3 ? "Big" : g == 2 ? "Moderate" : g == 1 ? "Light" : "No stops"; }
struct Run { int mbo = -1; double mboX = -1;   // (1.4.0) the order feed's grade of this run (-1 = no feed) and its stop lots / the market's size
             bool ok = false; int dir = 0; std::string name, key; long long t = 0; double x = -1, atrD = 0, adrD = -1, hb = -1; int lv = 0; bool isExt = false, back = false, absorbed = false; double ext = 0; };

inline double mean(const std::vector<double>& v) { double s = 0; for (double x : v) s += x; return v.empty() ? 0 : s / v.size(); }
// the attackers on candle j x the mean of the NORM_N candles before (d +1 = a push under a low: sellers; -1 over a high: buyers)
inline double attX(const std::vector<Cdl>& C, int j, int d) {
    if (j < 0 || j >= (int)C.size()) return -1;
    auto at = [&](int q) -> long long { return d > 0 ? C[(size_t)q].sell : C[(size_t)q].buy; };
    if (at(j) < 0) return -1;
    std::vector<double> v; for (int q = std::max(0, j - NORM_N); q < j; ++q) if (at(q) >= 0) v.push_back((double)at(q));
    if ((int)v.size() < NORM_MIN) return -1;
    const double m = mean(v); return m > 0 ? at(j) / m : -1;
}
// the defenders' market orders on candle j x the mean of the NORM_N candles before (d +1 = after a run under a low: buyers)
inline double defX(const std::vector<Cdl>& C, int j, int d) { return attX(C, j, -d); }
inline double atr(const std::vector<Cdl>& C, int k) {
    std::vector<double> v; for (int q = std::max(0, k - ATR_N); q < k; ++q) v.push_back(C[(size_t)q].h - C[(size_t)q].l);
    return (int)v.size() >= 5 ? mean(v) : 0;
}
// minutes after midnight of a candle's START
inline int startMin(long long tEnd, int spb) { const long long s = tEnd - spb; return (int)((s - floorDay(s) * 86400) / 60); }

// every push of the session's RTH so far (closed candles + the forming one last) -> the latest one with a burst >= minX
// C: this session's candles from its 17:00 start (the 20 / 14 candles before the RTH open give the norms); tick > 0
// (1.3.0) the most recent swing low (d > 0) / high (d < 0) confirmed before candle k: SWING_K candles each side, all before k; NaN = none
inline double lastSwing(const std::vector<Cdl>& C, int k, int d) {
    for (int j = k - 1 - SWING_K; j >= SWING_K; --j) {
        bool ok = true;
        for (int q = j - SWING_K; q <= j + SWING_K && ok; ++q) {   // >= the candles before, strictly beyond the candles after (a flat run is no swing)
            if (q == j) continue;
            ok = d > 0 ? (q < j ? C[(size_t)j].l <= C[(size_t)q].l : C[(size_t)j].l < C[(size_t)q].l) : (q < j ? C[(size_t)j].h >= C[(size_t)q].h : C[(size_t)j].h > C[(size_t)q].h);
        }
        if (ok) return d > 0 ? C[(size_t)j].l : C[(size_t)j].h;
    }
    return std::numeric_limits<double>::quiet_NaN();
}
inline Run latest(const std::vector<Cdl>& C, const std::vector<Lv>& L, const std::string& m, int spb, double tick, double minX, double maxAdr = -1, double adr = -1,
                  double* rthHi = nullptr, double* rthLo = nullptr, const std::vector<Stop>* feed = nullptr) {
    Run best; if (C.size() < 3 || !(tick > 0) || spb <= 0) return best;
    int o, c; rth(m, o, c);
    std::vector<int> R; for (int k = 0; k < (int)C.size(); ++k) { const int sm = startMin(C[(size_t)k].t, spb); if (sm >= o && sm + spb / 60 <= c) R.push_back(k); }
    if (R.empty()) return best;
    double hi = -1e300, lo = 1e300; for (int k : R) { hi = std::max(hi, C[(size_t)k].h); lo = std::min(lo, C[(size_t)k].l); }
    if (rthHi) *rthHi = hi;
    if (rthLo) *rthLo = lo;
    const int last = R.back();
    for (int d : { -1, 1 }) {
        struct Pu { Run r; double px = 0; int k = 0; };
        std::map<int, Pu> push;    // extreme candle -> push (its level = the one nearest the extreme)
        std::map<int, int> nlv;
        std::map<std::string, double> used;   // (1.4.0, Rassul 2026-12-06 09:44-09:45 "the SR Lon lo was already swept on the move lower", "how can you have stops below a level that is already ran ?") level -> the farthest price went past it: the stops up to there are filled, so a later push is a stop run only if it goes BEYOND that (else a re-test)
        std::set<std::string> broken;   // (1.2.0) levels that broke earlier this session (no close back within RECLAIM_N candles): no more pushes
        for (int k : R) {
            if (k < 1) continue;
            for (const Lv& v : L) {
                if (v.side != d) continue;
                if (broken.count(v.name)) continue;
                const double px = v.px;
                const bool through = d < 0 ? C[(size_t)k].h >= px + 2 * tick - 1e-12 : C[(size_t)k].l <= px - 2 * tick + 1e-12;
                const bool prev = d < 0 ? C[(size_t)k - 1].h < px + tick * 0.5 : C[(size_t)k - 1].l > px - tick * 0.5;
                if (!through || !prev) continue;
                const double a0 = atr(C, k); double run = d < 0 ? C[(size_t)k].h : C[(size_t)k].l; int end = k;
                for (int j = k; j <= last && j < k + PUSH_CAP; ++j) {
                    end = j; run = d < 0 ? std::max(run, C[(size_t)j].h) : std::min(run, C[(size_t)j].l);
                    if (j > k + 2) { bool back = true; for (int q = j - 2; q <= j; ++q) if (d < 0 ? !(C[(size_t)q].c < px) : !(C[(size_t)q].c > px)) back = false; if (back) break; }
                    if (a0 > 0 && j > k && (d < 0 ? run - C[(size_t)j].c : C[(size_t)j].c - run) >= a0) break;
                }
                int p = k; for (int j = k; j <= end; ++j) if (d < 0 ? C[(size_t)j].h > C[(size_t)p].h : C[(size_t)j].l < C[(size_t)p].l) p = j;
                const double ext = d < 0 ? C[(size_t)p].h : C[(size_t)p].l;
                {   // (1.4.0) re-push: only beyond the farthest earlier reach (1+ tick); the reach grows either way
                    auto ui = used.find(v.name); const bool again = ui != used.end();
                    const bool beyond = !again || (d < 0 ? ext >= ui->second + tick - 1e-12 : ext <= ui->second - tick + 1e-12);
                    if (!again) used[v.name] = ext; else if (d < 0 ? ext > ui->second : ext < ui->second) ui->second = ext;
                    if (!beyond) continue;
                }
                {   // (1.2.0) closed back across within RECLAIM_N candles of the extreme? if not (and that is decided), the level broke
                    bool b3 = false; for (int q = p; q <= std::min(last, p + RECLAIM_N); ++q) if (d < 0 ? C[(size_t)q].c < px : C[(size_t)q].c > px) { b3 = true; break; }
                    if (!b3 && p + RECLAIM_N <= last) broken.insert(v.name);
                }
                double mx = -1; for (int j = k; j <= p; ++j) mx = std::max(mx, attX(C, j, d));
                nlv[p] += 1;
                auto it = push.find(p);
                const double before = it == push.end() ? -1.0 : it->second.r.x;
                if (it == push.end() || std::fabs(ext - px) < std::fabs(ext - it->second.px)) {
                    Pu u; u.px = px; u.k = k; Run& r = u.r; r.ok = true; r.dir = d < 0 ? -1 : 1; r.name = v.name; r.key = v.key; r.t = C[(size_t)p].t; r.ext = ext;
                    r.x = std::max(mx, before);
                    push[p] = u;
                } else it->second.r.x = std::max(before, mx);
            }
        }
        for (auto& kv : push) {
            Run r = kv.second.r; r.lv = nlv[kv.first];
            const double a = atr(C, kv.first); r.atrD = a > 0 ? std::fabs(r.ext - kv.second.px) / a : 0;
            r.isExt = std::fabs(r.ext - (d < 0 ? hi : lo)) <= tick * 1.01;
            const double px = kv.second.px;
            r.adrD = adr > 0 ? std::fabs(r.ext - px) / adr : -1;
            for (int j = kv.first; j <= std::min(last, kv.first + RECLAIM_N); ++j) if (d < 0 ? C[(size_t)j].c < px : C[(size_t)j].c > px) { r.back = true; break; }   // (1.2.0) within RECLAIM_N candles
            for (int j = kv.first + 1; j <= std::min(last, kv.first + 3); ++j) r.hb = std::max(r.hb, defX(C, j, d < 0 ? -1 : 1));
            r.absorbed = attX(C, kv.first, d < 0 ? -1 : 1) >= 2.0 && (d < 0 ? C[(size_t)kv.first].c < px : C[(size_t)kv.first].c > px);
            const bool deepOk = !(maxAdr > 0 && adr > 0) || r.adrD <= maxAdr;
            const double sw = lastSwing(C, kv.second.k, d > 0 ? 1 : -1);   // (1.3.0) the stops sit beyond the last swing low / high: the push must run it
            const bool ran = std::isfinite(sw) && (d < 0 ? r.ext >= sw + tick - 1e-12 : r.ext <= sw - tick + 1e-12);
            bool stopsOk = true;
            if (feed && !feed->empty()) {   // (1.4.0) the order feed decides: stops went through THIS level (a re-push: beyond the earlier reach - the engine's floor), around the push
                const int side = d < 0 ? 1 : -1; int g = 0; double gx = -1; const Pu& u = kv.second;
                const long long t0 = C[(size_t)u.k].t - 2LL * spb, t1 = r.t + spb;
                for (const Stop& s : *feed) if (s.side == side && s.end >= t0 && s.end <= t1 && std::fabs(s.px - px) <= 2 * tick + 1e-9 && s.grade >= g) {
                    g = s.grade; gx = s.thr > 0 ? (double)s.lots / (double)s.thr : -1; }
                r.mbo = g; r.mboX = gx; stopsOk = g >= 1;
            }
            const bool burstOk = (feed && !feed->empty()) ? true : r.x >= minX;   // (1.4.0) with the feed the stops replace the volume burst
            if (ran && r.back && burstOk && stopsOk && deepOk && (!best.ok || r.t > best.t)) best = r;   // (1.2.0) a stop run = it closed back across (else a breakdown / breakout)
        }
    }
    return best;
}

// ---- the nightly's line ------------------------------------------------------------------------------------------------------------
struct Par { double minX = MIN_X_DEFAULT, maxAdr = -1, adr = -1; std::string adrSess; bool tuned = false; };
inline bool num(const std::string& t, double& v) { if (t.empty() || t.size() > 12) return false; char* e = nullptr; v = std::strtod(t.c_str(), &e); return e && *e == 0 && std::isfinite(v); }
inline std::vector<std::string> split(const std::string& s, char d) { std::vector<std::string> f; size_t a = 0; for (;;) { const size_t c = s.find(d, a); if (c == std::string::npos) { f.push_back(s.substr(a)); break; } f.push_back(s.substr(a, c - a)); a = c + 1; } return f; }
// strict: VERSION,1 first, MARKET must match, MIN_X 1.0 - 6.0, MAX_ADR 0.05 - 1.0, ADR > 0 with its session; anything else = compiled
inline bool parse(const std::vector<std::string>& lines, const std::string& market, Par& P, std::string& why) {
    Par Q; bool ver = false, mk = false, mx = false;
    for (std::string ln : lines) {
        if (!ln.empty() && ln.back() == '\r') ln.pop_back();
        if (ln.empty() || ln[0] == '#') continue;
        const std::vector<std::string> f = split(ln, ',');
        if (!ver) { if (f.size() == 2 && f[0] == "VERSION" && f[1] == "1") { ver = true; continue; } why = "no VERSION,1"; return false; }
        if (f[0] == "MARKET") { if (f.size() != 2 || f[1] != market) { why = "wrong market"; return false; } mk = true; }
        else if (f[0] == "MIN_X") { double v; if (f.size() != 2 || !num(f[1], v) || v < 1.0 || v > 6.0) { why = "MIN_X out of band"; return false; } Q.minX = v; mx = true; }
        else if (f[0] == "MAX_ADR") { double v; if (f.size() != 2 || !num(f[1], v) || v < 0.05 || v > 1.0) { why = "MAX_ADR out of band"; return false; } Q.maxAdr = v; }
        else if (f[0] == "ADR") { double v; if (f.size() != 3 || !num(f[1], v) || !(v > 0) || f[2].size() != 10) { why = "bad ADR row"; return false; } Q.adr = v; Q.adrSess = f[2]; }
        else if (f[0] == "ASOF") {}
        else { why = "unknown row " + f[0]; return false; }
    }
    if (!ver || !mk || !mx) { why = "missing rows"; return false; }
    Q.tuned = true; P = Q; return true;
}

// ---- the shared line: "<ms>|<sess>|<dir>|<name>|<t>|<x>|<adrD>|<lv>|<back>|<isExt>|<hb>|<abs>" (dir 0 = no run yet; adrD / hb -1 = unknown)
struct Line { int bv = -1; double vth = -1;   // (1.7.0) the stop-run candle's BVMax (99 = 99+) and VolTH, -1 = not sent
    int mbo = -1; double mboX = -1;   // (1.4.0)
              int src = 0;                        // (1.5.0) 0 = this header's rule, 1 = a Stop Spike SR, 2 = SRc (it confirmed itself)
              std::string mkt; long long ms = -1, sess = 0, t = 0; int dir = 0, lv = 0; std::string name; double x = -1, adrD = -1, hb = -1; bool back = false, isExt = false, absorbed = false; };
inline std::string clean(const std::string& s) { std::string o; for (char c : s) { if (o.size() >= 12) break; if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '%' || c == '?') o += c; } return o; }
inline std::string encode(long long ms, long long sess, const Run& r) {
    char b[200];
    if (!r.ok) { std::snprintf(b, sizeof b, "%lld|%lld|0||0|-1|-1|0|0|0|-1|0|-1|-1", ms, sess); return b; }
    std::snprintf(b, sizeof b, "%lld|%lld|%d|%s|%lld|%.2f|%.3f|%d|%d|%d|%.2f|%d|%d|%.2f", ms, sess, r.dir, clean(r.name).c_str(), r.t, r.x, r.adrD, r.lv, r.back ? 1 : 0,
                  r.isExt ? 1 : 0, r.hb, r.absorbed ? 1 : 0, r.mbo, r.mboX);
    return b;
}
inline bool toLL(const std::string& s, long long& v) { if (s.empty() || s.size() > 20) return false; char* e = nullptr; v = std::strtoll(s.c_str(), &e, 10); return e && *e == 0; }
inline bool decode(const std::string& mkt, const std::string& v, long long nowMs, Line& L) {
    if (v.size() > 300) return false;
    const std::vector<std::string> f = split(v, '|'); if (f.size() != 12 && f.size() != 14 && f.size() != 15 && f.size() != 16 && f.size() != 17) return false;   // (1.7.0) 16 = + BVMax, 17 = + VolTH   // (1.4.0) 14 = with the order feed's grade; (1.5.0) 15 = + the Stop Spike source
    Line N; N.mkt = mkt; long long d = 0, lv = 0, ie = 0, bk = 0, ab = 0;     // built aside: a refused value leaves L as it was
    if (!toLL(f[0], N.ms) || !toLL(f[1], N.sess) || !toLL(f[2], d) || !toLL(f[4], N.t) || !toLL(f[7], lv) || !toLL(f[8], bk) || !toLL(f[9], ie) || !toLL(f[11], ab)) return false;
    if (d < -1 || d > 1 || lv < 0 || lv > 50 || (ie != 0 && ie != 1) || (bk != 0 && bk != 1) || (ab != 0 && ab != 1)) return false;
    if (!num(f[5], N.x) || !num(f[6], N.adrD) || !num(f[10], N.hb)) return false;
    if (nowMs >= N.ms && nowMs - N.ms > FRESH_MS) return false;
    if (f.size() >= 14) { long long g = -1; double gx = -1; if (!toLL(f[12], g) || g < -1 || g > 3 || !num(f[13], gx)) return false; N.mbo = (int)g; N.mboX = gx; }
    if (f.size() >= 16) { long long bv = 0; if (!toLL(f[15], bv) || bv < -1 || bv > 99) return false; N.bv = (int)bv; }
    if (f.size() == 17) { double vt = -1; if (!num(f[16], vt) || vt < -1 || vt > 999) return false; N.vth = vt; }
    if (f.size() >= 15) { long long sc = 0; if (!toLL(f[14], sc) || sc < 1 || sc > 2) return false; N.src = (int)sc; }
    N.dir = (int)d; N.lv = (int)lv; N.isExt = ie == 1; N.back = bk == 1; N.absorbed = ab == 1; N.name = f[3];
    L = N; return true;
}
// the session a local time belongs to: days start at 17:00
inline long long sessionOf(long long t) { const long long d = floorDay(t), mod = t - d * 86400; return mod >= 17 * 3600 ? d + 1 : d; }
// a day number -> "YYYY-MM-DD" (civil from days)
inline std::string dateOf(long long z) {
    z += 719468; const long long era = (z >= 0 ? z : z - 146096) / 146097; const unsigned doe = (unsigned)(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; long long y = (long long)yoe + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153, d = doy - (153 * mp + 2) / 5 + 1, m = mp < 10 ? mp + 3 : mp - 9;
    y += m <= 2; char b[48]; std::snprintf(b, sizeof b, "%04lld-%02u-%02u", y, m, d); return b;
}
// the RTH open price: the first candle starting at / after the stats' open (0 = none yet)
inline double rthOpen(const std::vector<Cdl>& C, const std::string& m, int spb) {
    int o, c; rth(m, o, c);
    for (const Cdl& x : C) { const int sm = startMin(x.t, spb); if (sm >= o && sm + spb / 60 <= c) return x.o; }
    return 0;
}

// ---- the box ----------------------------------------------------------------------------------------------------------------------
struct Item { int k = 0; int x0 = 0, y0 = 0, x1 = 0, y1 = 0; unsigned col = 0; std::string s; int dir = 0; };   // k 0 fill, 1 bold text, 2 plain text, 3 frame, 4 arrow, 5 big bold text
struct Layout { int l = 0, t = 0, w = 0, h = 0; std::vector<Item> items; };
typedef std::function<int(const std::string&, int)> TextW;   // (text, style 1 bold / 2 plain / 5 big)
inline std::string clock12(long long t) {
    const long long d = floorDay(t); const int mn = (int)((t - d * 86400) / 60); int h = mn / 60; const int m = mn % 60; const bool pm = h >= 12; h %= 12; if (h == 0) h = 12;
    char b[24]; std::snprintf(b, sizeof b, "%d:%02d %s", h, m, pm ? "PM" : "AM"); return b;
}
// (1.1.0, Rassul 2026-12-05 22:16-22:24 CT "make this more compact , put the level below and time below", "call stop run SR", his sketch
// "ES ONL / 12:09", "i like this" (tile B), "put the arrow to the right and justify pfl with the arrow more to the right", "about 10% narrower",
// "build") a TILE per market: the market big on the left, the level right-justified with the arrow after it, the time under them, then
// "SR 1.9x \xB7 No HB"; a market with no run (or no line) = its name only, dimmed, one thin row. Header "SR".
struct Row { std::string mkt, l1, l2, l3; int dir = 0; bool none = true; long long t = 0; };   // (1.7.0) t = the run candle's time (sorting)   // l1 = the level, l2 = the time, l3 = "SR 1.9x \xB7 HB 1.6x"
inline std::vector<Row> rows(const std::vector<Line>& lines, long long clock) {
    std::vector<Row> out;
    for (const char* m : ORDER) {
        const Line* f = nullptr; for (const Line& L : lines) if (L.mkt == m) f = &L;
        Row r; r.mkt = label(m);
        if (!f) { r.l1 = "-"; out.push_back(r); continue; }   // (1.0.4) a fresh line counts whatever the clock's session (the last session on a weekend)
        if (f->dir == 0 || (clock > 0 && clock - f->t > SR_MAX_S)) { r.l1 = "no SR yet"; out.push_back(r); continue; }   // (1.6.0) older than 90 minutes = none
        r.none = false; r.dir = f->dir; r.t = f->t;
        r.l1 = f->name; r.l2 = clock12(f->t);
        char b[64];
        if (f->src >= 1 && f->bv >= 0) {   // (1.7.0, Rassul 11:58-11:59 "get rid of SR or SRc and add the bvmax value instead", "replace the bottom line with the BVMax value") line 3 = "BVMax 35" / "BVMax 99+"
            // (1.7.1, Rassul 12:28 "for the SR leave the magnitude and add the BVMax value", "to save space just use BVM"): "Light 0.8x \xB7 BVM 35" (no SR / SRc, no VolTH)
            char mg[32] = "";
            if (f->mbo >= 1 && f->mboX >= 10) std::snprintf(mg, sizeof mg, "%s 10x+ \xB7 ", gradeWord(f->mbo));
            else if (f->mbo >= 1 && f->mboX >= 0) std::snprintf(mg, sizeof mg, "%s %.1fx \xB7 ", gradeWord(f->mbo), f->mboX);
            else if (f->mbo >= 1) std::snprintf(mg, sizeof mg, "%s \xB7 ", gradeWord(f->mbo));
            if (f->bv >= 99) std::snprintf(b, sizeof b, "%sBVM 99+", mg); else std::snprintf(b, sizeof b, "%sBVM %d", mg, f->bv);
            r.l3 = b; out.push_back(r); continue; }
        if (f->src >= 1) {   // (1.5.0) a Stop Spike stop run: "SRc \xB7 Big 9.6x" (no hit-back read: the pane's own box has the rest)
            if (f->mbo >= 1 && f->mboX >= 10) std::snprintf(b, sizeof b, "%s \xB7 %s 10x+", f->src == 2 ? "SRc" : "SR", gradeWord(f->mbo));   // = the pane's read box (ratios capped at 10x+)
            else if (f->mbo >= 1 && f->mboX >= 0) std::snprintf(b, sizeof b, "%s \xB7 %s %.1fx", f->src == 2 ? "SRc" : "SR", gradeWord(f->mbo), f->mboX);
            else std::snprintf(b, sizeof b, "%s", f->src == 2 ? "SRc" : "SR");
            r.l3 = b; out.push_back(r); continue; }
        if (f->mbo >= 1 && f->mboX >= 0) std::snprintf(b, sizeof b, "%s %.1fx \xB7 ", gradeWord(f->mbo), std::min(99.9, f->mboX));   // (1.4.0) the stops from the order feed
        else if (f->mbo >= 1) std::snprintf(b, sizeof b, "%s \xB7 ", gradeWord(f->mbo));
        else std::snprintf(b, sizeof b, "SR %.1fx \xB7 ", std::min(99.9, f->x));
        r.l3 = b;
        if (f->hb >= HB_MIN) { char h[32]; std::snprintf(h, sizeof h, "HB %.1fx", std::min(99.9, f->hb)); r.l3 += h; }
        else r.l3 += f->hb < 0 ? "HB ?" : "No HB";
        out.push_back(r);
    }
    // (1.7.0) the newest stop run on top; the markets with none keep the usual order below them
    std::stable_sort(out.begin(), out.end(), [](const Row& a, const Row& b) { if (a.none != b.none) return !a.none; return !a.none && a.t > b.t; });
    return out;
}
// the box at (x0, y0): header "SR", one tile per market (a run: 3 lines; none: 1 thin line)
inline Layout layout(const std::vector<Row>& R, int x0, int y0, int maxH, int lineH, const TextW& tw) {
    Layout Lo; if (R.empty() || lineH < 8) return Lo;
    const int pad = 3, ip = 1, aw = std::max(6, lineH / 2), bigH = lineH + 5, tileH = bigH + 2 * lineH + 2, thinH = lineH + 3, gap = 2, cp = 4;
    int textW = tw("SR", 1);
    for (const Row& r : R) {
        if (r.none) { textW = std::max(textW, tw(r.mkt, 1)); continue; }
        textW = std::max(textW, tw(r.l2, 1) + 8 + tw(r.l1, 1) + 4 + aw);   // (1.1.1) line 1: the time left, the level + arrow right
        textW = std::max(textW, tw(r.mkt, 5)); textW = std::max(textW, tw(r.l3, 2)); }
    const int w = ip + cp + textW + cp + ip;
    int h = pad + lineH + 2; for (const Row& r : R) h += (r.none ? thinH : tileH) + gap; h += pad - gap;
    if (h > maxH) return Lo;
    Lo.l = x0; Lo.t = y0; Lo.w = w; Lo.h = h;
    Lo.items.push_back(Item{ 3, x0, y0, x0 + w, y0 + h, C_EDGE, "", 0 });
    Lo.items.push_back(Item{ 1, x0 + (w - tw("SR", 1)) / 2, y0 + pad, x0 + w, y0 + pad + lineH, C_TXT, "SR", 0 });
    int y = y0 + pad + lineH + 2;
    const int L = x0 + ip + cp, Rr = x0 + w - ip - cp;
    for (const Row& r : R) {
        if (r.none) {
            Lo.items.push_back(Item{ 0, x0 + ip, y, x0 + w - ip, y + thinH, C_NONE, "", 0 });
            Lo.items.push_back(Item{ 1, L, y + 1, L + tw(r.mkt, 1), y + 1 + lineH, C_DIM, r.mkt, 0 });
            y += thinH + gap; continue; }
        Lo.items.push_back(Item{ 0, x0 + ip, y, x0 + w - ip, y + tileH, r.dir > 0 ? C_UP : C_DN, "", 0 });
        // (1.1.1, Rassul 2026-12-06 07:42 "swap time and the name of the market") line 1: the time left, the level right-justified with the
        // arrow after it; line 2: the market big, centred
        Lo.items.push_back(Item{ 1, L, y + 1, L + tw(r.l2, 1), y + 1 + lineH, C_WHITE, r.l2, 0 });
        Lo.items.push_back(Item{ 4, Rr - aw, y + 4, Rr, y + lineH - 1, C_WHITE, "", r.dir > 0 ? 1 : -1 });   // the arrow at the right edge
        const int lw = tw(r.l1, 1); Lo.items.push_back(Item{ 1, Rr - aw - 4 - lw, y + 1, Rr - aw - 4, y + 1 + lineH, C_WHITE, r.l1, 0 });   // the level, right-justified against it
        const int c = (x0 + x0 + w) / 2, wm = tw(r.mkt, 5); Lo.items.push_back(Item{ 5, c - wm / 2, y + lineH, c - wm / 2 + wm, y + lineH + bigH, C_WHITE, r.mkt, 0 });
        const int w3 = tw(r.l3, 2); Lo.items.push_back(Item{ 2, c - w3 / 2, y + bigH + lineH + 1, c - w3 / 2 + w3, y + bigH + 2 * lineH + 1, C_WHITE, r.l3, 0 });
        y += tileH + gap;
    }
    return Lo;
}

// (1.0.4) only the markets that have a line (their 3-minute chart is open)
inline std::vector<Row> rowsWith(const std::vector<Row>& R) { std::vector<Row> o; for (const Row& r : R) if (r.l1 != "-") o.push_back(r); return o; }

} // namespace srh
