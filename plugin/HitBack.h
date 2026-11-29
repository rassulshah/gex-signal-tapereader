// HitBack.h (1.1.0, 2026-11-28; 1.0.0 the same day) - SDK-free rules of the Reversal Read pane's two halves (lsRevRead 0.49.0), the SAME
// rules the SEHWAT study pages use (level-reversal-analytics swat/seq5.py + examples.py; checked against the study candle by candle,
// tests_hitback/t_hb2.cpp on 52 ES sessions).
// Rassul 2026-11-28: 19:12 CT "whay are you not checking everything like i told you" (the pane showed 4.8x where the model gave no letter);
// 19:24 "isn't thee a minimum threshold . 1.2 is not it"; 19:29 "these bars are huge . why didn't you color them"; 19:32 "go.. also check the
// code .. make sure the design and implementation is correct without memory leaks"; 20:17 "Go. Finish up the model so I can restart irt and
// check the hod lod for multiple markets this week".
// ONE YARDSTICK PER HALF - a bar AT THE LINE = the model's rule is met; under it the bar is grey and has no number:
//   TOP    market (delta) and limit (bids net added - offers net added) vs the NORMAL FOR THAT TIME OF DAY: the mean |value| at the same clock
//          time (+-1 candle) on the earlier sessions (the nearest 10 with data, 9+ values); a ratio label at the market's threshold (Par.tod =
//          the study's HL size). Too little history = the 14-candle height as before, no label.
//   BOTTOM the HIT BACK: from the candle of the RTH session's running low (high), the defender's big orders SINCE THAT LOW (HIGH) PRINTED
//          against the pushing side's, at each candle close for 8 candles. The rule (the H letter) = 2x the pushing side AND the market's
//          size (Par.hLots). Bar height = min(ratio / 2, lots / size) - a big ratio on few lots is a SHORT bar; the line = 1.0. Coloured
//          (green = buyers hit back at the low, red = sellers at the high) with its ratio when met, and "H" once, on the first candle that
//          meets it. Decided on closed candles; never changes afterwards.
// The lots come from the order feed (Rec.hbC / hbLo / hbHi, live only - IRT has no order-by-order history) and are kept per candle in
// lsFlexLevels\RevRead\hb-<MKT>-<spb>.txt ("stamp|buy|sell|buy after the low|sell after the low|buy after the high|sell after the high";
// 1.0.0 lines "stamp|buy|sell" still load, without a hit-back bar on their candle as an extreme).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace hbk {
static const char* const VERSION = "1.2.0";   // 1.2.0 (2026-11-28, Rassul 20:25 CT "The indicator should be self learning and adapting"): Par carries the H ratio and the SR mark's minimum; tune() reads the nightly's LRA-RevReadTune-<MKT>.csv (lra.revread_review) - strict, inside bands around the compiled values, all or nothing
static const int NORM_N = 14;
static const double LABEL_X = 1.9;
static const size_t KEEP = 6000, TRIM_AT = 8000;   // file lines kept / the size that triggers a rewrite
static const int H_CANDLES = 8, H_EARLY = 3;
static const double H_RATIO = 2.0, H_FULL = 2.5;   // the rule's ratio; the score drawn at full height
static const int TOD_SESSIONS = 10, TOD_MIN_N = 9, TOD_DAYS_BACK = 21;

struct Par { long long big = 0, hLots = 0; double tod = 0; double hRatio = H_RATIO, srMin = 1.0; bool ok() const { return big > 0 && hLots > 0 && tod > 0 && hRatio > 0; } };   // (1.2.0) hRatio = the H rule's ratio, srMin = the SR mark's minimum (x a typical run)
// per market, from the 333-session study (2026-11-28): big = the big order, hLots = the H size, tod = the label / HL threshold
inline Par parFor(const std::string& m) {
    Par p;
    if (m == "ES") { p.big = 56; p.hLots = 1039; p.tod = 2.07; }
    else if (m == "NQ") { p.big = 27; p.hLots = 489; p.tod = 2.14; }
    else if (m == "CL") { p.big = 50; p.hLots = 135; p.tod = 2.13; }
    else if (m == "GC") { p.big = 30; p.hLots = 88; p.tod = 2.79; }
    else if (m == "HG") { p.big = 30; p.hLots = 30; p.tod = 3.45; }
    else if (m == "NG") { p.big = 50; p.hLots = 100; p.tod = 2.43; }
    else if (m == "EU" || m == "6E") { p.big = 123; p.hLots = 133; p.tod = 2.74; }
    return p;
}
// the RTH window of a market in minutes of the day, Central (the study's windows): [open, close)
inline bool rthFor(const std::string& m, int& o, int& c) {
    if (m == "ES" || m == "NQ") { o = 510; c = 900; return true; }
    if (m == "CL" || m == "NG") { o = 480; c = 810; return true; }
    if (m == "GC") { o = 440; c = 750; return true; }
    if (m == "HG") { o = 430; c = 720; return true; }
    if (m == "EU" || m == "6E") { o = 440; c = 840; return true; }
    return false;
}

// one candle's big-order lots: b / s = the whole candle (buys / sells), lb / ls = after its LOW printed, hb / hs = after its HIGH printed
struct V { long long b = 0, s = 0, lb = 0, ls = 0, hb = 0, hs = 0; bool ext = false; };   // ext = the after-low / after-high lots are known
typedef std::map<long long, V> Store;   // candle stamp -> its lots

// one file line "stamp|buy|sell" (1.0.0) or "stamp|buy|sell|lb|ls|hb|hs" (strict: digits only, sane sizes); false = not a line
inline bool parse(const std::string& ln, long long& k, V& v) {
    if (ln.empty() || ln.size() > 128) return false;
    long long f[7]; int n = 0; size_t a = 0;
    while (true) { const size_t b = ln.find('|', a); const std::string t = ln.substr(a, b == std::string::npos ? std::string::npos : b - a);
        if (n >= 7 || t.empty() || t.size() > 15) return false;
        for (char c : t) { if (c < '0' || c > '9') return false; }
        f[n++] = std::strtoll(t.c_str(), nullptr, 10);
        if (b == std::string::npos) break;
        a = b + 1; }
    if (n != 3 && n != 7) return false;
    if (f[0] <= 0) return false;
    for (int i = 1; i < n; ++i) { if (f[i] > 10000000) return false; }
    V o; o.b = f[1]; o.s = f[2];
    if (n == 7) { o.lb = f[3]; o.ls = f[4]; o.hb = f[5]; o.hs = f[6]; o.ext = true;
        if (o.lb > o.b || o.hb > o.b || o.ls > o.s || o.hs > o.s) return false; }
    k = f[0]; v = o; return true;
}
inline std::string line(long long k, const V& v) {
    std::string o = std::to_string(k) + "|" + std::to_string(v.b) + "|" + std::to_string(v.s);
    if (v.ext) o += "|" + std::to_string(v.lb) + "|" + std::to_string(v.ls) + "|" + std::to_string(v.hb) + "|" + std::to_string(v.hs);
    return o + "\n";
}
// the file's text -> the store (newest KEEP candles); bad lines skipped and counted
inline Store load(const std::string& text, long long* bad = nullptr, size_t* lines = nullptr) {
    Store m; std::istringstream in(text); std::string ln; long long nb = 0; size_t n = 0;
    while (std::getline(in, ln)) {
        if (!ln.empty() && ln.back() == '\r') ln.pop_back();
        if (ln.empty()) continue;
        ++n; long long k; V v;
        if (parse(ln, k, v)) m[k] = v; else ++nb;
    }
    while (m.size() > KEEP) m.erase(m.begin());
    if (bad) *bad = nb;
    if (lines) *lines = n;
    return m;
}
inline std::string dump(const Store& m) { std::string o; for (const auto& kv : m) o += line(kv.first, kv.second); return o; }

// ---- the hit back ------------------------------------------------------------------------------------------------------------------------
struct Cx { bool ok = false; long long h = 0, l = 0; int sess = 0; bool ord = false; V v; };   // sess = RTH session id (0 = outside RTH); ord = lots known
struct HBar { bool on = false; int dir = 0; int ext = -1; int age = 0; long long def = 0, push = 0; double ratio = 0, score = 0; bool met = false, mark = false, late = false; };
struct HPair { HBar lo, hi; };   // lo = since the running LOW (buyers defend, dir +1); hi = since the running HIGH (sellers defend, dir -1)
inline double hScore(long long def, long long push, const Par& P, double* ratio = nullptr) {
    const double r = (double)def / (double)std::max(1LL, push); if (ratio) *ratio = r;
    return (P.hLots > 0 && P.hRatio > 0) ? std::min(r / P.hRatio, (double)def / (double)P.hLots) : 0.0;
}
// one bar pair per candle; candles outside RTH, without prices, or whose window lacks the lots get no bar. C in time order.
inline std::vector<HPair> hitBack(const std::vector<Cx>& C, const Par& P) {
    std::vector<HPair> out(C.size());
    if (!P.ok()) return out;
    int eL = -1, eH = -1, sess = 0; bool markL = false, markH = false;
    for (int j = 0; j < (int)C.size(); ++j) {
        const Cx& c = C[(size_t)j];
        if (!c.ok || c.sess == 0) continue;
        if (c.sess != sess) { sess = c.sess; eL = eH = -1; markL = markH = false; }
        if (eL < 0 || c.l < C[(size_t)eL].l) { eL = j; markL = false; }
        if (eH < 0 || c.h > C[(size_t)eH].h) { eH = j; markH = false; }
        for (int w = 0; w < 2; ++w) {
            const int e = w == 0 ? eL : eH; HBar& b = w == 0 ? out[(size_t)j].lo : out[(size_t)j].hi; bool& marked = w == 0 ? markL : markH;
            if (e < 0 || j - e > H_CANDLES) continue;
            const Cx& x = C[(size_t)e]; if (!x.ord || !x.v.ext) continue;
            long long def = w == 0 ? x.v.lb : x.v.hs, push = w == 0 ? x.v.ls : x.v.hb; bool all = true;
            for (int q = e + 1; q <= j; ++q) { const Cx& a = C[(size_t)q]; if (!a.ok || !a.ord || a.sess != sess) { all = false; break; } def += w == 0 ? a.v.b : a.v.s; push += w == 0 ? a.v.s : a.v.b; }
            if (!all) continue;
            b.on = true; b.dir = w == 0 ? 1 : -1; b.ext = e; b.age = j - e; b.def = def; b.push = push; b.score = hScore(def, push, P, &b.ratio);
            b.met = (double)def >= P.hRatio * (double)std::max(1LL, push) && def >= P.hLots;   // = the study: cb >= 2 * max(ck, 1) and cb >= the size
            if (b.met && !marked) { b.mark = true; b.late = b.age > H_EARLY; marked = true; }
        }
    }
    return out;
}

// ---- the time-of-day normal ---------------------------------------------------------------------------------------------------------------
// Vm = the signed value of closed candles by END stamp (local seconds). The normal of stamp k = the mean |value| at k - d days (+-1 candle)
// over the nearest TOD_SESSIONS earlier days that have any of the three, TOD_MIN_N values needed; 0 = not enough history.
inline double todNormal(const std::map<long long, long long>& Vm, long long k, int spb, int* nOut = nullptr) {
    double sum = 0; int n = 0, sess = 0;
    for (int d = 1; d <= TOD_DAYS_BACK && sess < TOD_SESSIONS; ++d) { bool any = false;
        for (int o = -1; o <= 1; ++o) { const std::map<long long, long long>::const_iterator it = Vm.find(k - (long long)d * 86400 + (long long)o * spb); if (it == Vm.end()) continue; sum += (double)std::llabs(it->second); ++n; any = true; }
        if (any) ++sess; }
    if (nOut) *nOut = n;
    return n >= TOD_MIN_N && sum > 0 ? sum / n : 0.0;
}

// ---- the nightly's tuned thresholds (1.2.0) -------------------------------------------------------------------------------------------------
// lra.revread_review scores the pane's signals at every RTH pivot each night, challenges each threshold on a grid, judges the winner on
// sessions that did not choose it and writes lsFlexLevels\LRA-RevReadTune-<MKT>.csv:  VERSION,1 / MARKET,<MKT> / SR_MIN,x / H_RATIO,x /
// H_LOTS,n / TOD_X,x / ASOF,date.  STRICT: VERSION first, MARKET must match, every number a full finite token inside its band around the
// compiled value (SR_MIN 0.5 - 2.5, H_RATIO 1.5 - 3, H_LOTS 0.5x - 2x, TOD_X 0.8x - 1.3x), all four present - else NOTHING is applied and
// why says what was wrong. P comes in as parFor(market) and leaves tuned (true) or untouched (false).
static const double TUNE_SR_LO = 0.5, TUNE_SR_HI = 2.5, TUNE_HR_LO = 1.5, TUNE_HR_HI = 3.0, TUNE_HL_LO = 0.5, TUNE_HL_HI = 2.0, TUNE_TOD_LO = 0.8, TUNE_TOD_HI = 1.3;
inline bool tuneNum(const std::string& t, double& v) {
    if (t.empty() || t.size() > 24) return false;
    for (char c : t) { if (!((c >= '0' && c <= '9') || c == '.')) return false; }
    char* e = nullptr; v = std::strtod(t.c_str(), &e); return e && *e == 0 && std::isfinite(v);
}
inline bool tune(const std::vector<std::string>& L, const std::string& market, Par& P, std::string& why) {
    const Par D = P; why.clear();
    if (!D.ok()) { why = "no compiled values for the market"; return false; }
    if (L.empty()) { why = "no file"; return false; }
    if (L.size() > 32) { why = "too many lines"; return false; }
    double sr = -1, hr = -1, hl = -1, td = -1; bool ver = false, mk = false; int n = 0;
    const std::string want = market == "6E" ? std::string("EU") : market;
    for (std::string ln : L) {
        while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back();
        if (ln.empty()) continue;
        if (ln.size() > 64) { why = "line too long"; return false; }
        const size_t c = ln.find(','); if (c == std::string::npos || ln.find(',', c + 1) != std::string::npos) { why = "bad line"; return false; }
        const std::string k = ln.substr(0, c), v = ln.substr(c + 1); double x = 0;
        if (n++ == 0) { if (k != "VERSION" || v != "1") { why = "VERSION,1 must come first"; return false; } ver = true; continue; }
        if (k == "MARKET") { if (v != want && !(v == "6E" && want == "EU")) { why = "another market's file"; return false; } mk = true; }
        else if (k == "ASOF") { if (v.size() > 16) { why = "bad ASOF"; return false; } }
        else if (k == "SR_MIN" || k == "H_RATIO" || k == "H_LOTS" || k == "TOD_X") {
            if (!tuneNum(v, x)) { why = k + " is not a number"; return false; }
            double& slot = k == "SR_MIN" ? sr : k == "H_RATIO" ? hr : k == "H_LOTS" ? hl : td;
            if (slot >= 0) { why = k + " twice"; return false; }
            slot = x; }
        else { why = "unknown key " + k.substr(0, 16); return false; }
    }
    if (!ver || !mk) { why = "no MARKET line"; return false; }
    if (sr < 0 || hr < 0 || hl < 0 || td < 0) { why = "a value is missing"; return false; }
    const double e = 1e-9;
    if (sr < TUNE_SR_LO - e || sr > TUNE_SR_HI + e) { why = "SR_MIN outside 0.5 - 2.5"; return false; }
    if (hr < TUNE_HR_LO - e || hr > TUNE_HR_HI + e) { why = "H_RATIO outside 1.5 - 3"; return false; }
    if (hl < TUNE_HL_LO * (double)D.hLots - 1 || hl > TUNE_HL_HI * (double)D.hLots + 1 || hl < 1) { why = "H_LOTS outside 0.5x - 2x the compiled size"; return false; }
    if (td < TUNE_TOD_LO * D.tod - 0.006 || td > TUNE_TOD_HI * D.tod + 0.006) { why = "TOD_X outside 0.8x - 1.3x the compiled value"; return false; }
    P.srMin = sr; P.hRatio = hr; P.hLots = (long long)std::llround(hl); P.tod = td;
    return true;
}
} // namespace hbk
