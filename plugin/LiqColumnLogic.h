// LiqColumnLogic.h - the Liquidity Profile column (lsLiquidityColumn): the record lsLiqProfile publishes for the column and the column's
// boxes and LPoc. SDK-free; tests_liqprofile/t_lqc.cpp.
//
// Rassul 2026-12-11 18:36 CT "identify the liquidity poc in the liquidity profile, using the same rules we use for the volume poc",
// 18:47 "show the liquidity profile at the time", 18:54 "draw the liquidity profile to the right", 18:56 "the liquidity profile should be
// pointed toward price", 19:03 "create liquidityprofile indicator ... check the design, code, memory leaks, errors, mistakes", 19:08 "go"
// (mockup claude.ai/artifact/NphHm56yUNySHD2fcxszxT, own slot left of the Options Profile's Opt Vol column, the old Liq Profile kept).
//
// WHAT (the latest Rly / Cob that lsLiqProfile profiles - Price Wave's, else the latest Block Profile drawing):
//   - the same 12 boxes as the Block Profile, origin -> Rly high / Cob low; the pullback zone = boxes 0..7 (origin to the 38.2% retracement)
//   - per box: the big resting orders on the defending side (bids after an up wave, offers after a down wave) from the extreme candle on,
//     as PEAK LOTS (LiqProfile 1.9.0: the most lots resting there at one time, an order counting after 30 s at its price, the session's
//     big size; until 1.8.0 lots x seconds)
//   - ratio = the box / the bigger of the zone's average box and the normal box (norm, the nightly's), rounded to 0.1 (exactly as
//     lsLiqProfile, so the two never disagree); no ratio under minBox (one big order); shown = 1.5x+
//   - (1.1.0) the BIGGEST box (most peak lots, at least one big order) is always shown, under 1.5x too, with its own ratio
//   - a box price has reached and lsLiqProfile has decided (A absorbed, H held, B broke / taken, P broke / pulled, ? feed dark) is shown as
//     lsLiqProfile draws its trace: the ratio frozen at the touch, the letter and the lots ("A 2.6x 410 F") - never the live ratio after it
//   - LPoc = THE VOLUME-P RULES (lsSweepCob wavePocPick 1.84.1) applied to that liquidity: going up from the origin (down for a down wave), the
//     first HIGHLIGHTED box in the lower half (boxes 0..5) - highlighted = shown (1.5x+, the ratio on screen) or a jump GREATER than 1.75x the
//     box below it (toward the origin; swc::WB_JUMP) - and the busiest single price in that box or the box above it, never past the 50%
//     retracement; no highlighted box in the lower half = the busiest single price from the origin to the 50% (the volume P's fallback), if it
//     holds at least one big order (minBox)
//   - (1.1.0, Rassul 2026-12-12 11:0x CT "if lpoc i greater than 80% retracement , look for next lpoc higher but at or below 50%", asked again
//     2026-12-13 19:55 "did you implement the 80% retracement rule"): an LPoc deeper than the 80% retracement moves to the next highlighted box
//     higher in the lower half (its busiest price, or the box above's, as the main rule) at or below the 50% retracement; none = it stays
//     (tested on the volume P Dec 12, 7 markets ~650 Rlys each: price reached P 16-20% -> 20-24% of Rlys, held about the same)
// The record (board key LRA_LCD_): "<ms>|<dir>|<org>|<ext>|<t2>|<frozen>|<cover>|<minBox>|<ls x8 ;>|<bestPx x8 ;>|<bestLs x8 ;>|<trace x8 ;>|<norm>"
//   (1.1.0: + "|<norm>" when there is a normal box; a record without it = norm 0)
//   t2 = the extreme candle's END (local seconds, lsLiqProfile's clock); bestPx / bestLs = the busiest single price of each box that lies
//   at or below the 50% retracement (0 = none); trace = "<letter code>:<frozen ratio>:<filled>:<pulled>" (code 0 = not decided).
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace lqc {

static const char* const VERSION = "1.1.0";   // 1.1.0 (2026-12-13 19:45 CT Rassul "Peak lots", 19:42 "how can this be 3.4 x"): ls / bl are PEAK LOTS (LiqProfile 1.9.0),
//   minBox = one big order, + the record's 13th field `norm` (the normal box; the ratio's divisor = max(zone average, norm); a 12-field record = norm 0)
// was static const char* const VERSION = "1.0.0";   // 1.0.0 (2026-12-11 19:08 CT Rassul "go")
static const int ZONE = 8;          // boxes 0..7 = lsLiqProfile's ZONE_TOP + 1
static const int BOXES = 12;        // the Block Profile's boxes (the box size)
static const int HALF = 6;          // boxes 0..5 lie wholly at or below the 50% retracement
static const double SHOW_X = 1.5;   // a box drawn at 1.5x+ the zone's average box (lsLiqProfile's SHOW_X)
static const double JUMP_X = 1.75;  // a box highlighted as a jump when GREATER than 1.75x the box below it (the volume P's cyan rule, swc::WB_JUMP 1.70.3)
static const size_t MAX_LEN = 2000; // a record longer than this is refused

struct Col {
    int dir = 0;                     // +1 up (bids), -1 down (offers)
    double org = 0, ext = 0;         // the origin and the extreme
    long long t2 = 0;                // the extreme candle's END, local seconds
    bool frozen = false;             // a candle traded through the origin: the window stopped there
    double cover = 1;                // share of the window's open-market minutes the order feed was alive (0..1)
    double minBox = 0;               // the peak lots a box needs for a ratio (one big order)
    double norm = 0;                 // (1.1.0) the normal box (peak lots) of the market and session; 0 = none
    double ls[ZONE] = {0};           // (1.1.0) PEAK lots per box (LiqProfile 1.9.0; was lots x seconds)
    double bp[ZONE] = {0};           // the busiest single price of the box at / below the 50% (0 = none)
    double bl[ZONE] = {0};           // its peak lots
    char st[ZONE] = {0};             // lsLiqProfile's decided trace letter: A / H / B / P / ? (0 = not decided, the live box)
    double tr[ZONE] = {0};           // the trace's ratio, frozen when price reached the box
    long long fl[ZONE] = {0}, pl[ZONE] = {0};   // the trace's lots filled / pulled
};

struct View {
    bool ok = false;
    double ratio[ZONE] = {0};        // the live ratio
    double disp[ZONE] = {0};         // the ratio on screen: the frozen trace ratio for a decided box, else the live one
    bool shown[ZONE] = {false};      // drawn: a decided box (its trace), or a live box at 1.5x+
    bool hl[ZONE] = {false};         // highlighted for the LPoc rule: shown, or a 1.9x+ jump over the box below
    int first = -1;                  // the first highlighted box in the lower half (-1 = none)
    int lbox = -1;                   // the box the LPoc price is in (first or first + 1; any lower-half box for the fallback)
    bool fallback = false;           // the LPoc came from the no-highlighted-box rule
    double lpoc = NAN;               // the LPoc price (NAN = none)
    double lpoc0 = NAN;              // (1.1.0) the LPoc before the 80% rule moved it (NAN = not moved)
    double maxRatio = 0;             // the biggest shown ratio (bar lengths)
    int nShown = 0;
    int big = -1;                    // (1.1.0) the biggest box (most peak lots, >= minBox; a tie = nearer the origin): always shown
};

inline double boxSize(const Col& c) { return std::fabs(c.ext - c.org) / BOXES; }
// (1.1.0) the retracement of a price: 0 at the extreme, 1 at the origin
inline double retraceOf(const Col& c, double px) { const double w = c.ext - c.org; return w != 0 ? (c.ext - px) / w : 0; }
inline double boxLo(const Col& c, int i) { const double bs = boxSize(c), a = c.org + c.dir * i * bs, b = c.org + c.dir * (i + 1) * bs; return a < b ? a : b; }
inline double boxHi(const Col& c, int i) { const double bs = boxSize(c), a = c.org + c.dir * i * bs, b = c.org + c.dir * (i + 1) * bs; return a > b ? a : b; }
// the share of the wave from the origin (0 = origin, 1 = the extreme) of a price
inline double fracOf(const Col& c, double px) { const double r = std::fabs(c.ext - c.org); return r > 0 ? (px - c.org) * c.dir / r : NAN; }
// at or below the 50% retracement, with lsLiqProfile build()'s own tolerance (so a price it kept is never dropped here)
inline bool atOrBelowHalf(const Col& c, double px) { return (px - c.org) * c.dir <= 0.5 * std::fabs(c.ext - c.org) + 1e-9 * std::fabs(c.org); }

inline std::string num(double v) { char b[40]; std::snprintf(b, sizeof b, "%.17g", v); return b; }   // exact round trip
inline bool numD(const std::string& s, double& v) {
    if (s.empty() || s.size() > 32) return false;
    char* e = nullptr; v = std::strtod(s.c_str(), &e); return e && *e == '\0' && std::isfinite(v);
}
inline bool numL(const std::string& s, long long& v) {
    if (s.empty() || s.size() > 20) return false;
    char* e = nullptr; v = std::strtoll(s.c_str(), &e, 10); return e && *e == '\0';
}
inline std::vector<std::string> split(const std::string& s, char d, size_t maxParts) {
    std::vector<std::string> f; size_t a = 0;
    for (;;) {
        if (f.size() + 1 >= maxParts) { f.push_back(s.substr(a)); break; }
        const size_t c = s.find(d, a);
        f.push_back(s.substr(a, c == std::string::npos ? std::string::npos : c - a));
        if (c == std::string::npos) break;
        a = c + 1;
    }
    return f;
}
inline std::string list(const double* v) { std::string o; for (int i = 0; i < ZONE; ++i) { if (i) o += ';'; o += num(v[i]); } return o; }
inline bool unlist(const std::string& s, double* v, bool nonNeg) {
    const std::vector<std::string> f = split(s, ';', ZONE + 1); if ((int)f.size() != ZONE) return false;
    for (int i = 0; i < ZONE; ++i) { double x = 0; if (!numD(f[(size_t)i], x) || (nonNeg && x < 0)) return false; v[i] = x; }
    return true;
}

inline bool letterOk(int code) { return code == 0 || code == 'A' || code == 'H' || code == 'B' || code == 'P' || code == '?'; }
inline std::string traces(const Col& c) {
    std::string o; for (int i = 0; i < ZONE; ++i) { if (i) o += ';'; o += std::to_string((int)(unsigned char)c.st[i]) + ":" + num(c.tr[i]) + ":" + std::to_string(c.fl[i]) + ":" + std::to_string(c.pl[i]); }
    return o;
}
inline bool untraces(const std::string& s, Col& c) {
    const std::vector<std::string> f = split(s, ';', ZONE + 1); if ((int)f.size() != ZONE) return false;
    for (int i = 0; i < ZONE; ++i) {
        const std::vector<std::string> g = split(f[(size_t)i], ':', 5); if (g.size() != 4) return false;
        long long code = -1, fl = -1, pl = -1; double r = -1;
        if (!numL(g[0], code) || !letterOk((int)code) || !numD(g[1], r) || r < 0 || !numL(g[2], fl) || fl < 0 || !numL(g[3], pl) || pl < 0) return false;
        c.st[i] = (char)code; c.tr[i] = code ? r : 0; c.fl[i] = code ? fl : 0; c.pl[i] = code ? pl : 0;
    }
    return true;
}
inline std::string enc(long long ms, const Col& c) {
    return std::to_string(ms) + "|" + std::to_string(c.dir) + "|" + num(c.org) + "|" + num(c.ext) + "|" + std::to_string(c.t2) + "|" +
           (c.frozen ? "1" : "0") + "|" + num(c.cover) + "|" + num(c.minBox) + "|" + list(c.ls) + "|" + list(c.bp) + "|" + list(c.bl) + "|" + traces(c) + (c.norm > 0 ? "|" + num(c.norm) : std::string());   // (1.1.0) the 13th field only with a normal box
}
// strict: any malformed field = refused with the reason; nowMs >= 0 also checks the age (maxAgeMs); a clock that went back = refused
inline bool dec(const std::string& s, long long nowMs, long long maxAgeMs, Col& out, std::string& why) {
    out = Col(); why.clear();
    if (s.empty()) { why = "empty"; return false; }
    if (s.size() > MAX_LEN) { why = "too long"; return false; }
    const std::vector<std::string> f = split(s, '|', 14);
    if (f.size() != 12 && f.size() != 13) { why = "fields"; return false; }
    long long ms = -1, dir = 0, t2 = 0, fr = -1; Col c;
    if (!numL(f[0], ms) || ms < 0) { why = "stamp"; return false; }
    if (nowMs >= 0 && (nowMs < ms || nowMs - ms > maxAgeMs)) { why = "stale"; return false; }
    if (!numL(f[1], dir) || (dir != 1 && dir != -1)) { why = "direction"; return false; }
    if (!numD(f[2], c.org) || !numD(f[3], c.ext) || !(c.org > 0) || !(c.ext > 0) || (dir > 0 ? !(c.ext > c.org) : !(c.ext < c.org))) { why = "prices"; return false; }
    if (!numL(f[4], t2) || t2 <= 0) { why = "time"; return false; }
    if (!numL(f[5], fr) || (fr != 0 && fr != 1)) { why = "frozen"; return false; }
    if (!numD(f[6], c.cover) || c.cover < 0 || c.cover > 1) { why = "cover"; return false; }
    if (!numD(f[7], c.minBox) || c.minBox < 0) { why = "minBox"; return false; }
    if (!unlist(f[8], c.ls, true) || !unlist(f[9], c.bp, true) || !unlist(f[10], c.bl, true)) { why = "boxes"; return false; }
    if (!untraces(f[11], c)) { why = "traces"; return false; }
    if (f.size() == 13 && (!numD(f[12], c.norm) || c.norm < 0)) { why = "norm"; return false; }
    c.dir = (int)dir; c.t2 = t2; c.frozen = fr == 1;
    for (int i = 0; i < ZONE; ++i) {   // a best price must lie in its own box and at / below the 50%; else it is dropped (never trusted)
        if (c.bp[i] == 0 && c.bl[i] == 0) continue;
        const bool inBox = c.bp[i] >= boxLo(c, i) - 1e-9 * c.org && c.bp[i] <= boxHi(c, i) + 1e-9 * c.org;
        if (!(c.bp[i] > 0) || !(c.bl[i] > 0) || !inBox || !atOrBelowHalf(c, c.bp[i])) { c.bp[i] = 0; c.bl[i] = 0; }
    }
    out = c; return true;
}

inline double round1(double x) { return std::floor(x * 10 + 0.5) / 10; }

inline View view(const Col& c) {
    View v; if (c.dir != 1 && c.dir != -1) return v;
    double sum = 0; for (int i = 0; i < ZONE; ++i) sum += c.ls[i];
    const double avg = std::max(sum / ZONE, c.norm);   // (1.1.0) the bigger of the zone average and the normal box
    for (int i = 0; i < ZONE; ++i) {
        v.ratio[i] = avg > 0 && c.ls[i] > 0 && c.ls[i] >= c.minBox ? std::max(0.1, round1(c.ls[i] / avg)) : 0;   // as lsLiqProfile: real size first, never 0.0x
        if (v.ratio[i] > 0 && (v.big < 0 || c.ls[i] > c.ls[v.big])) v.big = i; }   // (1.1.0) = lqp::Profile::big
    for (int i = 0; i < ZONE; ++i) {
        v.disp[i] = c.st[i] ? c.tr[i] : v.ratio[i];
        v.shown[i] = c.st[i] != 0 || v.ratio[i] >= SHOW_X || i == v.big;   // as lsLiqProfile: a decided box keeps its trace, a live box shows at 1.5x+; (1.1.0) the biggest always
        if (v.shown[i]) { ++v.nShown; if (v.disp[i] > v.maxRatio) v.maxRatio = v.disp[i]; }
        const bool jump = i > 0 && c.ls[i - 1] > 0 && c.ls[i] > 0 && c.ls[i] >= c.minBox && c.ls[i] > JUMP_X * c.ls[i - 1] + 1e-9 * c.ls[i - 1];
        v.hl[i] = v.disp[i] >= SHOW_X || jump;   // the ratio on screen, or the jump
    }
    for (int i = 0; i < HALF; ++i) if (v.hl[i]) { v.first = i; break; }
    if (v.first >= 0) {
        double best = 0;
        for (int j = v.first; j <= v.first + 1 && j < ZONE; ++j) {
            if (!(c.bl[j] > best) || !(c.bp[j] > 0)) continue;
            if (!atOrBelowHalf(c, c.bp[j])) continue;
            best = c.bl[j]; v.lpoc = c.bp[j]; v.lbox = j;
        }
        // (1.1.0) the 80% rule: deeper than the 80% retracement -> the next highlighted box higher, still at or below the 50%
        // (review L11) the first highlighted box higher whose pick is no deeper than 80%; none = the first one at least shallower than the LPoc
        if (std::isfinite(v.lpoc) && retraceOf(c, v.lpoc) > 0.80 + 1e-9) {
            double p1 = NAN, p2 = NAN; int b1 = -1, b2 = -1;
            for (int i = v.first + 1; i < HALF && !std::isfinite(p1); ++i) {
                if (!v.hl[i]) continue;
                double best = 0, px = NAN; int bx = -1;
                for (int j = i; j <= i + 1 && j < ZONE; ++j) {
                    if (!(c.bl[j] > best) || !(c.bp[j] > 0) || !atOrBelowHalf(c, c.bp[j])) continue;
                    best = c.bl[j]; px = c.bp[j]; bx = j; }
                if (!std::isfinite(px) || px == v.lpoc || !(retraceOf(c, px) < retraceOf(c, v.lpoc)) || retraceOf(c, px) < 0.5 - 1e-9) continue;
                if (retraceOf(c, px) <= 0.80 + 1e-9) { p1 = px; b1 = bx; } else if (!std::isfinite(p2)) { p2 = px; b2 = bx; }
            }
            if (std::isfinite(p1) || std::isfinite(p2)) { v.lpoc0 = v.lpoc; v.lpoc = std::isfinite(p1) ? p1 : p2; v.lbox = std::isfinite(p1) ? b1 : b2; }
        }
    } else {   // the volume P's fallback: the busiest single price from the origin to the 50%, with real size
        double best = 0;
        for (int j = 0; j < ZONE; ++j) {
            if (!(c.bl[j] > best) || !(c.bp[j] > 0) || c.bl[j] < c.minBox || !atOrBelowHalf(c, c.bp[j])) continue;
            best = c.bl[j]; v.lpoc = c.bp[j]; v.lbox = j; v.fallback = true;
        }
    }
    v.ok = true; return v;
}

// the bar length of a shown box: its ratio over the biggest shown ratio, of the room (at least 4 px, never more than the room)
inline int barLen(double ratio, double maxRatio, int room) {
    if (room < 4) return room > 0 ? room : 0;
    if (!(maxRatio > 0) || !(ratio > 0)) return 4;
    const double f = ratio / maxRatio; const int w = (int)std::lround((f > 1 ? 1 : f) * room);
    return w < 4 ? 4 : w > room ? room : w;
}
// the market's price decimals from its tick (0.25 -> 2, 0.0005 -> 4, 0.00005 -> 5, 1 -> 0); 2 when the tick is unusable
inline int decimalsOf(double tick) {
    if (!std::isfinite(tick) || !(tick > 0)) return 2;
    double m = 1; for (int d = 0; d <= 6; ++d, m *= 10) { const double x = tick * m; if (std::fabs(x - std::floor(x + 0.5)) < 1e-6 * (x > 1 ? x : 1)) return d; }
    return 6;
}
// the newest candle at or before a time (times ascending); -1 = none. Searches back from the newest candle: the extreme candle is recent
template <class TimeOf> inline long barBack(long n, long long t, TimeOf timeOf) {
    for (long i = n - 1; i >= 0; --i) { const long long ti = timeOf(i); if (ti > 0 && ti <= t) return i; }
    return -1;
}
// 12-hour Central time of a local-seconds stamp ("8:15 PM")
inline std::string hm12(long long localSec) {
    const long long s = ((localSec % 86400) + 86400) % 86400; int h = (int)(s / 3600); const int m = (int)(s / 60 % 60);
    const char* ap = h >= 12 ? "PM" : "AM"; h %= 12; if (h == 0) h = 12;
    char b[16]; std::snprintf(b, sizeof b, "%d:%02d %s", h, m, ap); return b;
}
// the LPoc label: "LPoc 5.5725" with the market's decimals
inline std::string priceText(double px, int dec) { char b[40]; std::snprintf(b, sizeof b, "%.*f", dec < 0 ? 0 : dec > 6 ? 6 : dec, px); return b; }

}   // namespace lqc
