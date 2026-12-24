// SweepDiv.h 1.0.0 (2026-12-01) - SDK-free engine of lsMFI and lsMOM: an oscillator (Money Flow Index or Momentum) whose line turns green /
// red on a sweep that the oscillator diverges from.
// Rassul 2026-12-01 18:23 CT "create an mfi indicator (money flow index) like the one in irt with the attached pic settings. when the market
// sweeps but the indicator diverges bullish , make it green and red when its vice versa"; 18:34 "it cannot go higher for high to high comparison
// and vice versa"; 18:36 "just make the indicator green from the first pivot to the second"; 18:38 "color as long as the divergence exists until
// the close of the reclaim"; 18:39 / 18:45 "get rid of the grey lines"; 18:41 "indicator didnt go beyond the lowest point since the pivot level
// was made so it is a diversion"; 18:42 "the color starts from the lowest point"; 18:44 "we will add a trend filter . for the current time , use
// the color of the latest diverstion"; 19:01 "also do the same with a momentum indicator with these settings"; 19:18 "build both".
// Mockups mfi-mockup.html v9 / mom-mockup.html v1.
//
// THE OSCILLATORS (his IRT settings)
//   MFI  Money Flow Index 5 (typical price (H+L+C)/3 x volume, up / down vs the candle before), simple smoothing 2. Axis 0 - 100.
//   MOM  Momentum 5 on the close: close - the close 5 candles back, no smoothing. Axis = the visible range.
// THE SWEEP (as his Sw rule)
//   swings = the 3-bar High / Low ZigZag (a leg turns when a candle takes out the 3 before it); a candle takes out a swing low = its low
//   under it (high over a swing high). The last 3 swings of that side are looked at (an older one only if beyond every newer one), each
//   only on its FIRST break.
// THE DIVERGENCE (bullish; bearish = mirror)
//   ref = the oscillator's LOWEST value from the candle before the swing up to the candle before the sweep. The sweep candle's value must be
//   ref + GAP or more (MFI GAP 5 points; MOM GAP = 10% of the mean |MOM| of the 20 candles before). MFI: a ref of 5 or less is "pinned"
//   (the next reading cannot go below it) - no divergence (95+ for highs).
//   It holds while every candle from the sweep on stays ref + GAP or more, up to the RECLAIM: a candle of the defender's colour (green)
//   closing back above the swing within 3 candles of the sweep (the sweep candle included); (1.1.0, 20:05 CT) a red close under the swing
//   before it no longer cancels it.
//   TREND (18:44): bullish only when the 50 SMA of the closes before the sweep is above the 100 SMA; bearish only when below - OFF since
//   1.1.0 (USE_TREND false, Rassul 20:05 CT "im not using the trend right now").
//   A candle that takes out several swings: the first of them that gives a divergence + reclaim (newest first).
// (1.5.0) THE CONTEXT (Rassul 2026-12-03 19:31-19:37 CT) - replaces the VWAP rules of 1.2.0-1.4.0: GREEN only when both pivot candles (the
//   swept swing low's and the new low's) close ABOVE the session VWAP, or the market is pulling back after a bullish Price Wave Rly (until an
//   opposite Rly or a trade under that Rly's origin); RED = mirror (both closes below the VWAP, or the pullback of a bearish Rly). No gap: the
//   oscillator only has to be beyond its ref (a higher low / lower high).
// THE LINE: blue; the stretch from the ref candle to the reclaim candle green (bullish) / red (bearish); where two stretches overlap the
//   later decision wins. A sweep still waiting for its reclaim colours LIVE from the ref candle to the last candle; decided at the reclaim
//   candle's close (recorded, never changed); dropped (back to blue) when it fails. No reference lines, no text on the chart, (1.8.0) lsMFI settings
//   per indicator: smoothing Simple / Exponential / None and its period (default Simple 2), line colour (default blue) - OscCfg.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "SessionVWAPLogic.h"   // (1.2.0) the session VWAP, the same arithmetic as lsSessionVWAP
#include "SweepCobLogic.h"      // (1.5.0) the Price Wave Rly (swc::rlyOf) for the pullback context

namespace swd {
static const char* const VERSION = "1.8.2";   // (1.8.2, 2026-12-24) the pullback context follows Price Wave 2.17.7's Rly: the daily and the 3-hour chip its way (worked out on the pane's own candles). was "1.8.1"   // (1.8.1, 2026-12-23) the pullback context follows Price Wave 2.16.0's simple Rly (over the last swing, a close past the VWAP, printed ratio 1.0+). was "1.8.0"   // (1.8.0, Rassul 2026-12-13 03:19 CT "update the mfi indicator so that it can accept different settings", settings picked: smoothing type + period, line colour; "this is just a setting on an indicator just like any setting for any indicator . you can have multiple indicators with different settting for any chart") OscCfg: the MFI smoothing (Simple / Exponential / None, period 1-50; default Simple 2 = every earlier version) and the line colour, per indicator; cfgTag keys the record files when the smoothing is not the default; parseParms decodes IRT's own per-indicator set (getParameters)
// was static const char* const VERSION = "1.7.0";   // (1.7.0, Rassul 2026-12-05 11:30-11:31 CT "when any type of pullback is occurring and there is a momentum divergence color the indicator ... a test of the origin or another type of test where there is a divergence", "go") pullback divergence: per Price Wave pullback (Pb / Tst / Tbo / Toi, LRA_PBW_), the line from the previous same-side pivot to the pullback's pivot turns red (a pullback UP whose high reaches the earlier high while the oscillator peak is lower) / green (mirror), on candles not already coloured
// was static const char* const VERSION = "1.6.0";   // (1.6.0, Rassul 2026-12-04 12:01-12:04 CT) wave dots: the MFI extreme against each Price Wave Rly / Cob wave (waveDots)
// was VERSION = "1.5.0";   // (1.5.0, Rassul 2026-12-03 19:31-19:37 CT "the exception is when both closes for both pivots are above the vwap", "if there is a bear rally and the market is pulling back look for red divergence , same if both pivot closes are below vwap and vice versa", "this should be green because mfi didnt make a lower low and both pivot closes are above vwap", "ok build") THE CONTEXT RULE replaces the reclaim-VWAP rule: green when BOTH pivot candles (the swept swing and the new low) close above the session VWAP OR the market is pulling back after a bullish Price Wave Rly; red = mirror. No gap: any higher MFI low (lower high) counts; the record file is SWD|2 (decisions under the old rules are dropped)
// was VERSION = "1.4.0";   // (1.4.0, Rassul 2026-12-01 21:40-21:41 CT "its just that the green will only occur if the close is above the vwap and vice versa", "a") the ONLY VWAP rule: the reclaim candle closes above the session VWAP (green) / below it (red); the sweep candle no longer has to reach across the VWAP (1.2.0 rule off)
// was VERSION "1.3.0";   // (1.3.0, Rassul 2026-12-01 21:35 CT "lets also require the reclaim to be above the vwap for exhaustion (green bullish) and vice versa") the reclaim candle must also CLOSE above the session VWAP (bullish) / below it (bearish); a close back across the swing on the wrong side of the VWAP is no reclaim - the window keeps looking
// was VERSION "1.2.0";   // (1.2.0, Rassul 2026-12-01 21:18 CT "the green divergence will only show if the high of the sweep is above session vwap and vice versa") VWAP filter: a bullish sweep candle's HIGH above the session VWAP (a bearish one's LOW below it), the same session VWAP as lsSessionVWAP (SessionVWAPLogic.h: RTH in the day session, the overnight VWAP overnight, frozen RTH after the close)
// was VERSION "1.1.0";   // (1.1.0, Rassul 2026-12-01 20:05 CT "im not using the trend right now .. it should show the diversion once the close reclaims the level, which the green bar did") no trend filter (USE_TREND false); a red close under the swing before the reclaim no longer cancels it - the reclaim (a green close back above within 3) decides
static const unsigned C_BLUE = 0x003D8BFF, C_GREEN = 0x0026C35A, C_RED = 0x00E04848;   // IRT COLOR = 0x00RRGGBB
enum Kind { MFI = 0, MOM = 1 };
static const int MFI_N = 5, MFI_SM = 2, MOM_N = 5, ZZ = 3, SWINGS = 3, RECLAIM = 3, SMA_F = 50, SMA_S = 100, GAP_N = 20;
static const double MFI_GAP = 0.0, MFI_PIN_LO = 5.0, MFI_PIN_HI = 95.0, MOM_GAP_X = 0.0;   // (1.5.0) no gap ("didnt make a lower low"): strictly beyond the ref (was 5 points / 10% of mean |MOM|)
static const int MAX_BARS = 3000;
static const bool USE_TREND = false;
static const bool USE_VWAP = true;    // (1.5.0) the session VWAP is needed for the pivot-close rule
static const bool USE_RECLAIM_VWAP = false;   // (1.5.0) the 1.3.0 / 1.4.0 rule (the reclaim candle closes on the right side of the VWAP) - off, replaced by the context rule
static const bool USE_VWAP_SWEEP = false;   // (1.4.0) the 1.2.0 sweep-candle rule (high above / low below the VWAP), off (Rassul 21:40 CT)   // (1.1.0) the 50 / 100 SMA filter, off for now (Rassul 20:05 CT)

struct Bar { long long t = 0; double o = 0, h = 0, l = 0, c = 0, v = 0; long days = 0; int endSec = -1; };   // (1.2.0) days / endSec = the bar END in Central (civil day, second of day) for the session VWAP; endSec < 0 = unknown
struct Piv { int bar = 0, side = 0, conf = 0; double px = 0; };          // side -1 = low, +1 = high; conf = the candle that confirmed it
struct Div { long long tRef = 0, tRec = 0; int dir = 0; };              // decided: green (+1) / red (-1) from tRef's candle to tRec's
struct Live { bool ok = false; int iRef = -1, dir = 0; };               // a sweep waiting for its reclaim

inline bool fin(double x) { return std::isfinite(x); }

// (1.8.0) the oscillator's settings, per indicator (lsMFI's settings window): the MFI smoothing and the line colour. Momentum ignores them.
enum SmType { SM_SIMPLE = 0, SM_EXP = 1, SM_NONE = 2 };
static const int SM_N_MIN = 1, SM_N_MAX = 50;
struct OscCfg { int type = SM_SIMPLE; int n = MFI_SM; unsigned col = C_BLUE; };
inline bool sameCalc(const OscCfg& a, const OscCfg& b) { return a.type == b.type && (a.type == SM_NONE || a.n == b.n); }
// the record / status file suffix: "" for the default smoothing (Simple 2 - the files every earlier version wrote), else "-s3", "-e5", "-n"
inline std::string cfgTag(const OscCfg& c) {
    if (c.type == SM_SIMPLE && c.n == MFI_SM) return std::string();
    if (c.type == SM_NONE) return "-n";
    return std::string(c.type == SM_EXP ? "-e" : "-s") + std::to_string(c.n);
}
inline std::string cfgText(const OscCfg& c) {
    char b[96]; std::snprintf(b, sizeof b, "%s %d,line %06X", c.type == SM_EXP ? "exponential" : c.type == SM_NONE ? "none" : "simple", c.type == SM_NONE ? 1 : c.n, (unsigned)(c.col & 0xFFFFFFu));
    return b;
}
// (1.8.0) IRT's own parameter set of the indicator (getParameters, template PARM_TEMPLATE): rows "Smoothing period" (int), "Line colour"
// (COLOR, 0x00RRGGBB), "Smoothing" (list index, short). In that order the three fields sit at bytes 0 / 4 / 8 whether IRT packs the struct
// or aligns it (no padding between them), so the decode does not depend on how IRT lays it out.
static const char* const PARM_TEMPLATE = "IUS";
inline std::string parmDefaults() { char b[64]; std::snprintf(b, sizeof b, "%d,%u,%d", MFI_SM, (unsigned)C_BLUE, (int)SM_SIMPLE); return b; }
// raw = the bytes IRT filled (at least 10); false = not a real set (why = the reason): a blank / unfilled copy (all zero) has period 0
inline bool parseParms(const unsigned char* raw, size_t len, OscCfg& out, std::string& why) {
    if (!raw || len < 10) { why = "short set"; return false; }
    int n = 0; unsigned col = 0; short type = 0;
    std::memcpy(&n, raw, 4); std::memcpy(&col, raw + 4, 4); std::memcpy(&type, raw + 8, 2);
    if (n < SM_N_MIN || n > SM_N_MAX) { why = "smoothing period out of range (" + std::to_string(n) + ")"; return false; }
    if (type < SM_SIMPLE || type > SM_NONE) { why = "smoothing type out of range (" + std::to_string((int)type) + ")"; return false; }
    out.type = type; out.n = n; out.col = col & 0xFFFFFFu; why = "ok"; return true;   // (review) a colour's top byte is ignored (0x00RRGGBB), the smoothing kept
}

// the oscillator over B (NaN where not defined yet)
inline std::vector<double> osc(const std::vector<Bar>& B, int kind, const OscCfg& cfg = OscCfg()) {
    const size_t n = B.size(); std::vector<double> out(n, NAN);
    if (kind == MOM) { for (size_t i = MOM_N; i < n; ++i) out[i] = B[i].c - B[i - MOM_N].c; return out; }
    std::vector<double> raw(n, NAN);
    for (size_t i = MFI_N; i < n; ++i) {
        double pos = 0, neg = 0;
        for (size_t j = i - MFI_N + 1; j <= i; ++j) {
            const double tp = (B[j].h + B[j].l + B[j].c) / 3.0, tp0 = (B[j - 1].h + B[j - 1].l + B[j - 1].c) / 3.0, f = tp * std::max(0.0, B[j].v);
            if (tp > tp0) pos += f; else if (tp < tp0) neg += f;
        }
        raw[i] = neg <= 0 ? 100.0 : 100.0 - 100.0 / (1.0 + pos / neg);   // no down flow = 100 (as IRT)
    }
    // (1.8.0) the smoothing of the indicator's settings (default Simple 2 = the earlier fixed rule, byte for byte)
    const int N = std::max(SM_N_MIN, std::min(SM_N_MAX, cfg.n));
    if (cfg.type == SM_NONE || N == 1) return raw;
    if (cfg.type == SM_EXP) {   // EMA, alpha 2 / (N + 1), seeded with the simple average of the first N CONSECUTIVE readings (a gap restarts the seed)
        const double a = 2.0 / (N + 1.0); double e = 0, sum = 0; int seeded = 0;
        for (size_t i = 0; i < n; ++i) {
            if (!fin(raw[i])) { if (seeded < N) { seeded = 0; sum = 0; } continue; }
            if (seeded < N) { sum += raw[i]; if (++seeded == N) { e = sum / N; out[i] = e; } continue; }
            e = a * raw[i] + (1.0 - a) * e; out[i] = e;
        }
        return out;
    }
    for (size_t i = 0; i < n; ++i) { if (i + 1 < (size_t)N) continue; double s = 0; bool ok = true; for (size_t j = i + 1 - N; j <= i; ++j) { if (!fin(raw[j])) { ok = false; break; } s += raw[j]; } if (ok) out[i] = s / N; }
    return out;
}

// the 3-bar High / Low ZigZag pivots, each with the candle that confirmed it
inline std::vector<Piv> pivots(const std::vector<Bar>& B) {
    std::vector<Piv> P; const int n = (int)B.size(); if (n < 2) return P;
    int d = B[1].h >= B[0].h ? 1 : -1, ext = 0;
    for (int j = 1; j < n; ++j) {
        if (d > 0) {
            if (B[j].h > B[ext].h) ext = j;
            else if (j >= ZZ && j != ext) { double m = B[j - 1].l; for (int q = 2; q <= ZZ; ++q) m = std::min(m, B[j - q].l);
                if (B[j].l < m) { Piv p; p.bar = ext; p.side = 1; p.conf = j; p.px = B[ext].h; P.push_back(p); ext = j; d = -1; } }
        } else {
            if (B[j].l < B[ext].l) ext = j;
            else if (j >= ZZ && j != ext) { double m = B[j - 1].h; for (int q = 2; q <= ZZ; ++q) m = std::max(m, B[j - q].h);
                if (B[j].h > m) { Piv p; p.bar = ext; p.side = -1; p.conf = j; p.px = B[ext].l; P.push_back(p); ext = j; d = 1; } }
        }
    }
    return P;
}

struct Result { std::vector<Div> decided; Live live; };

// (1.2.0) the session VWAP of every candle (0 = none): lsSessionVWAP's arithmetic - RTH VWAP in the day session (frozen after the close),
// the overnight VWAP overnight. openMin < 0 or unknown bar times = all 0 (the filter then lets nothing through)
inline std::vector<double> sessionVwap(const std::vector<Bar>& B, int per, int openMin, int closeMin) {
    const size_t n = B.size(); std::vector<double> V(n, 0.0); if (openMin < 0 || per <= 0) return V;
    std::vector<svl::Bar> S(n); for (size_t i = 0; i < n; ++i) { if (B[i].endSec < 0) return V; S[i].days = B[i].days; S[i].endSec = B[i].endSec; S[i].h = (float)B[i].h; S[i].l = (float)B[i].l; S[i].c = (float)B[i].c; S[i].v = B[i].v; }
    std::vector<float> out; svl::run(S, per, openMin, closeMin, out);
    for (size_t i = 0; i < n; ++i) { const svl::Cls c = svl::classify(S[i].days, S[i].endSec, per, openMin, closeMin);
        const float v = c.kind == svl::ON ? out[i * 11 + 5] : (c.kind == svl::RTH || c.kind == svl::POST) ? out[i * 11] : 0.0f; V[i] = v > 0 ? (double)v : 0.0; }
    return V;
}

// (1.5.0) THE RLY CONTEXT per candle: +1 = the market is pulling back after a bullish Price Wave Rly (the same waves / rlyOf as lsSweepCobZig,
// confirmed waves only - known on that candle, never later), -1 = after a bearish Rly, 0 = none. It starts on the candle that confirmed the
// Rly (the pullback's first) and ends at an opposite Rly or when a candle trades past the Rly's origin (bullish: under its origin low).
inline std::vector<int> rlyContext(const std::vector<Bar>& B, int per, const std::string& mkt) {
    const int n = (int)B.size(); std::vector<int> out(n, 0); if (n < 3) return out;
    swc::Engine E; E.setMarket(mkt, 0.25, per > 0 ? per : 180);   // the tick only matters for level sweeps, not for the Rly
    for (const Bar& b : B) { swc::Bar x; x.t = b.t; x.o = b.o; x.h = b.h; x.l = b.l; x.c = b.c; x.v = b.v; E.addBar(x); }
    struct R { int conf, dir; double org; }; std::vector<R> rl;
    for (size_t k = 0; k < E.W.size(); ++k) { const swc::Wave& w = E.W[k]; if (w.conf < 0 || w.conf >= n || w.s < 0 || w.s >= n) continue;
        bool vw = false; for (int i = w.s + 1; i <= std::min(w.conf, w.e + swc::VWAP_AFTER) && !vw; ++i) { const double v = (size_t)i < E.VW.size() ? E.VW[(size_t)i] : 0; vw = v > 0 && (w.dir > 0 ? E.B[(size_t)i].c > v : E.B[(size_t)i].c < v); }   // (1.8.1) as Price Wave 2.16.0: a close past the Session VWAP, known by the confirming candle
        if (vw && swc::rlyOf(E, k)) { R r; r.conf = w.conf; r.dir = w.dir; r.org = w.dir > 0 ? B[(size_t)w.s].l : B[(size_t)w.s].h; rl.push_back(r); } }
    std::stable_sort(rl.begin(), rl.end(), [](const R& a, const R& b) { return a.conf < b.conf; });
    size_t q = 0; int dir = 0; double org = 0;
    for (int i = 0; i < n; ++i) {
        while (q < rl.size() && rl[q].conf <= i) { dir = rl[q].dir; org = rl[q].org; ++q; }   // the newest Rly wins (an opposite one ends the old)
        if (dir > 0 && B[(size_t)i].l < org) dir = 0; else if (dir < 0 && B[(size_t)i].h > org) dir = 0;
        out[(size_t)i] = dir; }
    return out;
}

// every sweep of the closed candles B (the last one included); candles after a sweep are read only up to its reclaim
// (review 2026-12-07) fromI: the first sweep candle looked at (default 1 = all). The host's live run (twice a second, forming candle) passes
// n - 1 - RECLAIM: a decision or a waiting window that involves the last candle can only start that close to the end, so the answer for the
// last candle is the same as the full walk (t_swd: liveWindow) at a fraction of the cost
inline Result run(const std::vector<Bar>& B, int kind, int per = 0, int openMin = -1, int closeMin = -1, const std::string& mkt = std::string(), int fromI = 1, const OscCfg& cfg = OscCfg()) {   // (1.8.0) + the smoothing
    Result R; const int n = (int)B.size(); if (n < SMA_S + 2) return R;
    const std::vector<double> VW = USE_VWAP ? sessionVwap(B, per, openMin, closeMin) : std::vector<double>();
    const std::vector<double> I = osc(B, kind, cfg); const std::vector<Piv> PV = pivots(B);
    const std::vector<int> RC = rlyContext(B, per, mkt);   // (1.5.0)
    std::vector<double> cs(n + 1, 0.0); for (int i = 0; i < n; ++i) cs[i + 1] = cs[i] + B[i].c;
    for (int side = -1; side <= 1; side += 2) {
        std::vector<Piv> piv; for (const Piv& p : PV) if (p.side == side) piv.push_back(p);
        size_t pc = 0; std::vector<Piv> known;                            // swings confirmed before candle i
        for (int i = 1; i < n; ++i) {
            while (pc < piv.size() && piv[pc].conf < i) known.push_back(piv[pc++]);
            if (i < fromI) continue;
            if (known.empty()) continue;
            std::vector<const Piv*> P; for (size_t q = known.size(); q-- > 0 && (int)P.size() < SWINGS;) P.push_back(&known[q]);
            const int dir = -side;                                        // a swing low taken out -> bullish
            if (i < SMA_S) continue;
            const bool up = (cs[i] - cs[i - SMA_F]) / SMA_F > (cs[i] - cs[i - SMA_S]) / SMA_S;
            const bool withTrend = !USE_TREND || (dir > 0 ? up : !up);
            for (size_t q = 0; q < P.size(); ++q) {
                const Piv& p = *P[q]; const double px = p.px; bool elig = true;
                for (size_t z = 0; z < q && elig; ++z) elig = side < 0 ? px < P[z]->px : px > P[z]->px;
                if (!elig) continue;
                auto beyond = [&](int j) { return side < 0 ? B[j].l < px : B[j].h > px; };
                if (!beyond(i)) continue;
                bool firstBreak = true; for (int j = p.bar + 1; j < i && firstBreak; ++j) if (beyond(j)) firstBreak = false;
                if (!firstBreak) continue;
                if (!withTrend || !fin(I[i])) continue;
                if (USE_VWAP_SWEEP && !(VW[i] > 0 && (dir > 0 ? B[i].h > VW[i] : B[i].l < VW[i]))) continue;   // (1.2.0) the sweep candle reaches across the session VWAP
                double ref = NAN; int iRef = -1;
                for (int j = std::max(0, p.bar - 1); j < i; ++j) if (fin(I[j]) && (!fin(ref) || (dir > 0 ? I[j] < ref : I[j] > ref))) { ref = I[j]; iRef = j; }
                if (iRef < 0) continue;
                double gap = MFI_GAP;
                if (kind == MFI) { if (dir > 0 ? ref <= MFI_PIN_LO : ref >= MFI_PIN_HI) continue; }
                else { double s = 0; int c = 0; for (int j = std::max(0, i - GAP_N); j < i; ++j) if (fin(I[j])) { s += std::fabs(I[j]); ++c; } gap = c ? MOM_GAP_X * s / c : 0.0; }
                auto holds = [&](int j) { return fin(I[j]) && (gap > 0 ? (dir > 0 ? I[j] >= ref + gap - 1e-12 : I[j] <= ref - gap + 1e-12) : (dir > 0 ? I[j] > ref + 1e-9 : I[j] < ref - 1e-9)); };   // (1.5.0) gap 0 = strictly higher (lower)
                // (1.5.0) THE CONTEXT (decided at candle j, from candles up to j only): both pivot candles - the swept swing's and the new
                // extreme's (the lowest low / highest high from the sweep to j) - close on the colour's side of the session VWAP, or the market
                // is pulling back after a same-way Rly (the context on the sweep candle or on j)
                auto ctxOk = [&](int j) {
                    if (RC[(size_t)i] == dir || RC[(size_t)j] == dir) return true;
                    int x = i; for (int z = i + 1; z <= j; ++z) if (dir > 0 ? B[z].l < B[x].l : B[z].h > B[x].h) x = z;
                    auto side = [&](int z) { return VW.size() == B.size() && VW[z] > 0 && (dir > 0 ? B[z].c > VW[z] : B[z].c < VW[z]); };
                    return side(p.bar) && side(x); };
                int rec = -1; bool open = false;
                for (int j = i; j < n && j <= i + RECLAIM; ++j) {
                    if (!holds(j)) break;                                     // (1.1.0) an attacker close beyond no longer ends it
                    const bool back = dir > 0 ? (B[j].c > px && B[j].c > B[j].o) : (B[j].c < px && B[j].c < B[j].o);
                    const bool vwOk = !USE_RECLAIM_VWAP || (VW[j] > 0 && (dir > 0 ? B[j].c > VW[j] : B[j].c < VW[j]));   // (1.3.0, off since 1.5.0) the reclaim closes on the right side of the session VWAP
                    if (back && vwOk && ctxOk(j)) { rec = j; break; }
                    if (j == n - 1 && j < i + RECLAIM && ctxOk(j)) open = true;   // the window is still open on the last closed candle (1.5.0: and the context holds now)
                }
                if (rec >= 0) { Div d; d.tRef = B[iRef].t; d.tRec = B[rec].t; d.dir = dir; R.decided.push_back(d); break; }
                if (open) { if (!R.live.ok || iRef > R.live.iRef) { R.live.ok = true; R.live.iRef = iRef; R.live.dir = dir; } break; }   // (1.1.0) still waiting: the older swings wait too (same answer on every later candle - no repaint)
            }
        }
    }
    // (1.1.0) two sweeps reclaimed on the same candle in the same direction = ONE stretch, from the earliest ref (deterministic: the record
    // key is tRec + dir, so the same answer on every later candle)
    std::sort(R.decided.begin(), R.decided.end(), [](const Div& a, const Div& b) { return a.tRec != b.tRec ? a.tRec < b.tRec : a.dir != b.dir ? a.dir < b.dir : a.tRef < b.tRef; });
    std::vector<Div> u; for (const Div& d : R.decided) if (u.empty() || u.back().tRec != d.tRec || u.back().dir != d.dir) u.push_back(d);
    R.decided.swap(u);
    return R;
}

// the colour of every candle 0..n-1 (0 = blue): decided stretches in decision order (later wins), then the live one
inline std::vector<int> colours(const std::vector<Bar>& B, const std::map<long long, Div>& rec, const Live& live) {
    const int n = (int)B.size(); std::vector<int> col(n, 0);
    std::map<long long, int> at; for (int i = 0; i < n; ++i) at[B[i].t] = i;
    std::vector<Div> D; for (const auto& kv : rec) D.push_back(kv.second);
    std::sort(D.begin(), D.end(), [](const Div& a, const Div& b) { return a.tRec < b.tRec; });
    for (const Div& d : D) { auto a = at.find(d.tRef), b = at.find(d.tRec); if (a == at.end() || b == at.end()) continue; for (int i = a->second; i <= b->second; ++i) col[i] = d.dir; }
    if (live.ok && live.iRef >= 0 && live.iRef < n) for (int i = live.iRef; i < n; ++i) col[i] = live.dir;
    return col;
}

// ---- the record: lsFlexLevels\<Name>\dv-<MKT>-<spb>.txt   "SWD|1|<MKT>|<spb>" then "<tRef>|<tRec>|<dir>" ----
inline std::string dvText(const std::string& mkt, int spb, const std::map<long long, Div>& D) {
    std::string s = "SWD|2|" + mkt + "|" + std::to_string(spb) + "\n";
    for (const auto& kv : D) s += std::to_string(kv.second.tRef) + "|" + std::to_string(kv.second.tRec) + "|" + std::to_string(kv.second.dir) + "\n";
    return s;
}
inline bool num(const std::string& t, long long& v) { if (t.empty() || t.size() > 18) return false; char* e = nullptr; const long long x = std::strtoll(t.c_str(), &e, 10); if (!e || *e) return false; v = x; return true; }
inline int dvParse(const std::string& txt, const std::string& mkt, int spb, std::map<long long, Div>& out) {
    size_t a = 0; bool head = false; int n = 0;
    while (a < txt.size()) {
        size_t e = txt.find('\n', a); if (e == std::string::npos) e = txt.size();
        std::string l = txt.substr(a, e - a); a = e + 1; if (!l.empty() && l.back() == '\r') l.pop_back(); if (l.empty()) continue;
        if (!head) { if (l != "SWD|2|" + mkt + "|" + std::to_string(spb)) return -1; head = true; continue; }
        const size_t p1 = l.find('|'), p2 = p1 == std::string::npos ? p1 : l.find('|', p1 + 1); if (p2 == std::string::npos) continue;
        long long t1 = 0, t2 = 0, d = 0; if (!num(l.substr(0, p1), t1) || !num(l.substr(p1 + 1, p2 - p1 - 1), t2) || !num(l.substr(p2 + 1), d) || t1 <= 0 || t2 < t1 || (d != 1 && d != -1)) continue;
        Div x; x.tRef = t1; x.tRec = t2; x.dir = (int)d; out[t2 * 2 + (d > 0 ? 1 : 0)] = x; ++n;
    }
    return head ? n : -1;
}
inline long long dvKey(const Div& d) { return d.tRec * 2 + (d.dir > 0 ? 1 : 0); }

// ---- (1.6.0, Rassul 2026-12-04 12:01-12:04 CT "place a dot on the highest point of the mfi in the rly or cob wave", "for bearish, find the highest,
// for bullsh, the lowest") WAVE DOTS: per Price Wave Rly / Cob wave (lsSweepCobZig's live view, shared as LRA_RLW_ "<ms>|<start t>,<extreme t>,<side>;..."),
// the candle from the wave's start to its extreme where the oscillator is highest (a bearish wave) / lowest (a bullish wave). Repaints with the wave.
struct WDot { int i = -1; int dir = 0; };
static const long long RLW_FRESH_MS = 60000;
// the shared text -> waves (start t, extreme t, side); false = missing / stale / garbled
struct RlWave { long long ts = 0, te = 0; int dir = 0; };
inline bool parseRlw(const std::string& s, long long nowMs, std::vector<RlWave>& out) {
    out.clear(); if (s.empty() || s.size() > 8192) return false; const size_t bar = s.find('|'); if (bar == std::string::npos) return false;
    long long ms = 0; if (!num(s.substr(0, bar), ms) || ms < 0 || (nowMs >= 0 && (nowMs < ms || nowMs - ms > RLW_FRESH_MS))) return false;
    size_t p = bar + 1;
    while (p < s.size()) { size_t e = s.find(';', p); if (e == std::string::npos) e = s.size();
        const std::string it = s.substr(p, e - p); p = e + 1; if (it.empty()) continue;
        const size_t c1 = it.find(','), c2 = c1 == std::string::npos ? c1 : it.find(',', c1 + 1); if (c2 == std::string::npos) return false;
        RlWave w; long long d = 0; if (!num(it.substr(0, c1), w.ts) || !num(it.substr(c1 + 1, c2 - c1 - 1), w.te) || !num(it.substr(c2 + 1), d) || (d != 1 && d != -1) || w.te < w.ts) return false;
        w.dir = (int)d; out.push_back(w); if (out.size() > 60) return false; }
    return true;
}
inline std::vector<WDot> waveDots(const std::vector<Bar>& B, const std::vector<double>& I, const std::vector<RlWave>& W) {
    std::vector<WDot> out; const int n = (int)B.size(); if (n < 2 || (int)I.size() != n) return out;
    auto at = [&](long long t) { int lo = 0, hi = n - 1; while (lo < hi) { const int m = (lo + hi) / 2; if (B[(size_t)m].t < t) lo = m + 1; else hi = m; } return B[(size_t)lo].t == t ? lo : -1; };
    for (const RlWave& w : W) { const int a = at(w.ts), b = at(w.te); if (a < 0 || b < a) continue;
        int best = -1; for (int i = a; i <= b; ++i) { if (!fin(I[(size_t)i])) continue; if (best < 0 || (w.dir < 0 ? I[(size_t)i] > I[(size_t)best] : I[(size_t)i] < I[(size_t)best])) best = i; }
        if (best >= 0) { WDot d; d.i = best; d.dir = w.dir; out.push_back(d); } }
    return out;
}

// ---- (1.7.0) PULLBACK DIVERGENCE: lsSweepCobZig 1.49.0 shares its pullbacks as LRA_PBW_ "<ms>|<previous same-side pivot t>,<pullback pivot t>,<pullback dir>;..."
// (chart times, newest 60). A pullback UP (dir +1) diverges when its high reaches the earlier high (within PBD_TOL of the drop between them) while the
// oscillator's peak around its pivot (the candle either side) is LOWER than the peak around the earlier pivot: the candles between them turn red
// (sellers' side - the Rly down should go on). Mirror green. Candles a sweep divergence already coloured keep their colour.
static const double PBD_TOL = 0.10;
struct PbWave { long long tPrev = 0, tPiv = 0; int dir = 0; };
inline bool parsePbw(const std::string& s, long long nowMs, std::vector<PbWave>& out) {
    out.clear(); if (s.empty() || s.size() > 8192) return false; const size_t bar = s.find('|'); if (bar == std::string::npos) return false;
    long long ms = 0; if (!num(s.substr(0, bar), ms) || ms < 0 || (nowMs >= 0 && (nowMs < ms || nowMs - ms > RLW_FRESH_MS))) return false;
    size_t p = bar + 1;
    while (p < s.size()) { size_t e = s.find(';', p); if (e == std::string::npos) e = s.size();
        const std::string it = s.substr(p, e - p); p = e + 1; if (it.empty()) continue;
        const size_t c1 = it.find(','), c2 = c1 == std::string::npos ? c1 : it.find(',', c1 + 1); if (c2 == std::string::npos) return false;
        PbWave w; long long d = 0; if (!num(it.substr(0, c1), w.tPrev) || !num(it.substr(c1 + 1, c2 - c1 - 1), w.tPiv) || !num(it.substr(c2 + 1), d) || (d != 1 && d != -1) || w.tPiv <= w.tPrev) return false;
        w.dir = (int)d; out.push_back(w); if (out.size() > 60) return false; }
    return true;
}
// the stretches [a, b] and their colour (-1 red for a pullback up, +1 green for a pullback down)
struct PbDiv { int a = -1, b = -1, col = 0; };
inline std::vector<PbDiv> pullDiv(const std::vector<Bar>& B, const std::vector<double>& I, const std::vector<PbWave>& W) {
    std::vector<PbDiv> out; const int n = (int)B.size(); if (n < 3 || (int)I.size() != n) return out;
    auto at = [&](long long t) { int lo = 0, hi = n - 1; while (lo < hi) { const int m = (lo + hi) / 2; if (B[(size_t)m].t < t) lo = m + 1; else hi = m; } return B[(size_t)lo].t == t ? lo : -1; };
    auto peak = [&](int i, bool hi) { double best = NAN; for (int j = std::max(0, i - 1); j <= std::min(n - 1, i + 1); ++j) { if (!fin(I[(size_t)j])) continue; if (!fin(best) || (hi ? I[(size_t)j] > best : I[(size_t)j] < best)) best = I[(size_t)j]; } return best; };
    for (const PbWave& w : W) { const int a = at(w.tPrev), b = at(w.tPiv); if (a < 0 || b <= a) continue;
        const bool up = w.dir > 0;
        double mid = up ? 1e300 : -1e300; for (int i = a; i <= b; ++i) mid = up ? std::min(mid, B[(size_t)i].l) : std::max(mid, B[(size_t)i].h);
        const double pa = up ? B[(size_t)a].h : B[(size_t)a].l, pb = up ? B[(size_t)b].h : B[(size_t)b].l, tol = PBD_TOL * std::fabs(pa - mid);
        if (up ? pb < pa - tol : pb > pa + tol) continue;                           // the pullback did not reach the earlier extreme
        const double oa = peak(a, up), ob = peak(b, up); if (!fin(oa) || !fin(ob)) continue;
        if (up ? !(ob < oa) : !(ob > oa)) continue;                                  // no divergence
        PbDiv d; d.a = a; d.b = b; d.col = up ? -1 : 1; out.push_back(d); }
    return out;
}
inline void applyPullDiv(std::vector<int>& col, const std::vector<PbDiv>& D) {
    for (const PbDiv& d : D) for (int i = d.a + 1; i <= d.b && i < (int)col.size(); ++i) if (col[(size_t)i] == 0) col[(size_t)i] = d.col;
}

// ---- layout: the line in the pane, one segment per candle pair, in that candle's colour ----
struct Seg { int x0 = 0, y0 = 0, x1 = 0, y1 = 0; unsigned col = C_BLUE; int width = 1; };
struct View { int l = 0, t = 0, r = 0, b = 0, first = 0, last = -1; std::function<double(int)> X; };
inline std::vector<Seg> layout(const std::vector<double>& I, const std::vector<int>& col, int kind, const View& v, unsigned base = C_BLUE) {   // (1.8.0) base = the line colour
    std::vector<Seg> S; const int n = (int)I.size(); if (v.r - v.l < 10 || v.b - v.t < 10 || n < 2) return S;
    const int a = std::max(1, v.first), b = std::min(n - 1, v.last); if (b < a) return S;
    double lo = 0, hi = 100;
    if (kind == MOM) { bool any = false; for (int i = a - 1; i <= b; ++i) if (fin(I[i])) { if (!any) { lo = hi = I[i]; any = true; } lo = std::min(lo, I[i]); hi = std::max(hi, I[i]); }
        if (!any) { return S; }
        if (hi - lo < 1e-12) { hi += 1; lo -= 1; }
        const double pad = (hi - lo) * 0.06; hi += pad; lo -= pad; }
    auto Y = [&](double x) { return v.t + (int)std::lround((hi - x) / (hi - lo) * (double)(v.b - v.t)); };
    for (int i = a; i <= b; ++i) {
        if (!fin(I[i]) || !fin(I[i - 1])) continue;
        Seg s; s.x0 = (int)std::lround(v.X(i - 1)); s.x1 = (int)std::lround(v.X(i)); s.y0 = Y(I[i - 1]); s.y1 = Y(I[i]);
        const int c = i < (int)col.size() ? col[i] : 0; s.col = c > 0 ? C_GREEN : c < 0 ? C_RED : (base & 0xFFFFFFu); s.width = c ? 2 : 1; S.push_back(s);
    }
    return S;
}

inline std::string statusText(const std::string& name, const std::string& mkt, const std::string& sym, int spb, int bars, size_t recorded, const Live& live, int segs) {
    char b[400]; std::snprintf(b, sizeof b, "VERSION,%s\nENGINE,SweepDiv %s\nMARKET,%s\nSYMBOL,%s\nSPB,%d\nBARS,%d\nRECORDED,%zu\nLIVE,%d\nSEGMENTS,%d\nRULES,swing taken out (3-bar ZigZag, 3 back) + oscillator beyond its extreme since the swing by the gap, held to a defender-colour reclaim within 3, with the 50 / 100 SMA trend\n",
        name.c_str(), VERSION, mkt.c_str(), sym.c_str(), spb, bars, recorded, live.ok ? live.dir : 0, segs);
    return b;
}
}  // namespace swd
