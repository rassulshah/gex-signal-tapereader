// LevelsReadLogic.h - the LEVELS READ (lsLevelsRead): price targeting liquidity, from the three profiles' shared records (ProfileBoard.h)
// 2026-12-10 Rassul 08:06 "a complete levels read ... levels, liquidity and options data ... liquidity targets, support and resistance,
// entry and target and hod lod liquidity targets ... coordinate the 3 profiles"; 08:29 "if price is in a rally or cob, it should be looking
// first at pullback liquidity, then target liquidity, then levels liquidity otherwise it should be focused on levels liquidity that is closest
// to price and meaningful, depending on the reaction to that it should then focus on the next closest liquidity and if price is going near or
// away from it"; 08:30 "combine this also with options vol ... see if its building"; 08:35 "write it from the perspective of price and if
// there is no rally or cob, dont mention that, only mention meaningful information"; 08:38 "use standard font, green for liquidity at support
// and red for liquidity at resistance"; 08:39 "ok build". Mockup levels-read.html v0.4. SDK-free; every call keeps its "?" until proven.
#pragma once
#include "ProfileBoard.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace lvr {

static const char* const VERSION = "1.3.1";   // 1.3.1 (2026-12-10 independent review + Rassul "the profiles must be accurate so the read is accurate"): the stop runs are read on the Stop Spike's clock, a run is fresh for 8 candles (it is posted up to 3 candles after the SR candle), price targets the NEAREST box with 2.0x+ (else the biggest), options vote only within 2 boxes of the zone, level names matched across spellings (AsiaLO = ALO), a pullback entry's first profit is the wave's extreme
// was static const char* const VERSION = "1.3.0";   // 1.3.0 (2026-12-10 11:08 Rassul "i want the read to answer these questions as a starting point. 1) what level is price targeting 2) Is there liquidity there? 3) Are stops there? 4) Is there options support, resistance or activity there? 5) Is price likely to continue or reverse? for example, Price is targeting a 61% retracement with <heavy, light, moderate> pullback liquidity at <price level>"; 11:34 "yes to all"): one line per question + the plan (mockup levels-read v0.6)
// was static const char* const VERSION = "1.2.0";   // 1.2.0 (2026-12-10 Rassul "mention how many contracts in the box , levels etc."): the lots filled and the trace (absorbed / held / broke / pulled) in the read
// was static const char* const VERSION = "1.1.0";   // 1.1.0: price's point of view, pullback -> target -> levels, options confluence, review fixes
// was static const char* const VERSION = "1.0.0";

enum Col { WHITE = 0, GREEN = 1, RED = 2, GREY = 3, LIME = 4 };   // (1.3.0) LIME = an options support (as the opS bar)
struct Line { int col = WHITE; std::string text; };

// (1.3.1, review M13 / O2) a profile record "<ms>|..." is used while at most 10 min old: IRT does not redraw a quiet chart, so its profiles post
// less often than every 30 s; an older one (a profile removed or stuck) is not used
inline bool fresh(const std::string& v, long long nowMs, long long maxMs = 600000) {
    const size_t b = v.find('|'); if (b == std::string::npos || b == 0 || b > 19) return false;
    const std::string h = v.substr(0, b); char* e = nullptr; const long long ms = std::strtoll(h.c_str(), &e, 10); if (!e || *e) return false;   // (h kept alive: e points into it)
    return nowMs >= ms && nowMs - ms <= maxMs; }
// (1.3.0) the Stop Spike's latest confirmed stop run of this session (LRA_SSP_<MKT>, the SR column's line)
struct StopRun { bool ok = false; int dir = 0; std::string name; long long t = 0; double x = -1; int mag = 0; };   // dir +1 = sell stops under a low were taken, -1 = buy stops over a high; t = the SR candle's end (local s); mag 1 / 2 / 3 = light / moderate / big
inline bool decStopRun(const std::string& v, long long nowMs, long long session, StopRun& R) {
    R = StopRun(); if (v.empty() || v.size() > 300) return false;
    std::vector<std::string> f; size_t a = 0; for (;;) { const size_t b = v.find('|', a); f.push_back(v.substr(a, b == std::string::npos ? std::string::npos : b - a)); if (b == std::string::npos) break; a = b + 1; }
    if (f.size() < 12) return false;
    auto ll = [](const std::string& x, long long& o) { if (x.empty() || x.size() > 20) return false; char* e = nullptr; o = std::strtoll(x.c_str(), &e, 10); return e && *e == 0; };
    long long ms = 0, ses = 0, d = 0, t = 0, g = 0;
    if (!ll(f[0], ms) || !ll(f[1], ses) || !ll(f[2], d) || !ll(f[4], t)) return false;
    if (nowMs >= ms && nowMs - ms > 15 * 60 * 1000) return false;   // the Stop Spike stopped posting
    if (d != 1 && d != -1) return false;                              // no confirmed run this session
    if (session >= 0 && ses != session) return false;
    char* e = nullptr; const double x = std::strtod(f[5].c_str(), &e); if (!e || *e || !std::isfinite(x)) return false;
    if (f.size() >= 14 && ll(f[12], g) && g >= 1 && g <= 3) R.mag = (int)g; else R.mag = x >= 4 ? 3 : x >= 2 ? 2 : 1;
    R.ok = true; R.dir = (int)d; R.name = f[3]; R.t = t; R.x = x; return true;
}

struct In {
    std::vector<pfb::Level> lv; std::vector<pfb::Opt> op; std::vector<pfb::Liq> lq;
    StopRun sr;                              // (1.3.0) the latest stop run (Stop Spike)
    long long now = 0; long spb = 180;       // (1.3.0) the last candle's end (local s, the Stop Spike's clock) and the candle length
    pfb::Wave wave; bool waveOn = false;     // the Liquidity Profile's current wave, and Price Wave says it is live (not failed)
    double px = NAN, tick = 0, box = 0;      // box = the level strip's box (price)
    double shi = NAN, slo = NAN;             // the session's high / low so far
    std::vector<double> closes;              // the last closes, oldest first (the reaction)
};
struct Out { bool ok = false; int mode = 0; std::vector<Line> lines; std::string why; };   // mode 1 = a Rly / Cob, 2 = levels

// ---- helpers ------------------------------------------------------------------------------------------------------------------------
inline int decimals(double tick) {   // IRT's tick is a float: round it first (0.1f = 0.100000001)
    if (!(tick > 0)) return 2;
    double t = std::round(tick * 1e6) / 1e6; int d = 0;
    while (d < 6 && std::fabs(t - std::round(t)) > 1e-6) { t *= 10; ++d; }
    return d;
}
inline std::string fmtP(double v, int d) { char b[48]; std::snprintf(b, sizeof b, "%.*f", d, v); return b; }
inline std::string fmtX(double r) { char b[24]; std::snprintf(b, sizeof b, "%.1fx", r); return b; }
inline std::string fmtLots(long long n) { char b[24]; if (n >= 10000) std::snprintf(b, sizeof b, "%.0fk", n / 1000.0); else if (n >= 1000) std::snprintf(b, sizeof b, "%.1fk", n / 1000.0); else std::snprintf(b, sizeof b, "%lld", n); return b; }
// (1.2.0) a box's state in words: its trace letter (A absorbed / H held / B broke / P pulled), else the lots filled so far
inline std::string boxWord(const pfb::Box& b, const char* live) {
    const std::string f = b.filled > 0 ? ", " + fmtLots(b.filled) + " filled" : std::string();
    switch (b.st) { case 'A': return " absorbed" + f; case 'H': return " held" + f; case 'B': return " broke" + f; case 'P': return " were pulled"; default: break; }
    return b.filled > 0 ? std::string(" filling") + f : std::string(live);
}
inline bool boxGone(const pfb::Box& b) { return b.st == 'B' || b.st == 'P'; }
inline std::string first(const std::string& n) { const size_t s = n.find('/'); return s == std::string::npos ? n : n.substr(0, s); }
inline std::string upper(std::string s) { for (char& c : s) if (c >= 'a' && c <= 'z') c = (char)(c - 32); return s; }
inline bool endsWith(const std::string& s, const char* e) { const std::string x(e); return s.size() >= x.size() && s.compare(s.size() - x.size(), x.size(), x) == 0; }
// a key HIGH (stops above it) / a key LOW (stops under it); HVL, POCs and VWAPs are neither
inline bool tokHL(const std::string& t0, bool high) {
    const std::string t = upper(t0);
    if (t.empty() || t == "HVL" || endsWith(t, "POC") || t.find("VWAP") != std::string::npos) return false;
    if (high) {
        if (endsWith(t, "HI") || endsWith(t, "VAH")) return true;
        if (t.size() == 2 && t[0] == 'R' && t[1] >= '1' && t[1] <= '9') return true;
        static const char* H[] = { "PDH", "ONH", "PWH", "PFH", "PHRH", "CWH", "PMH", "AHI", "LHI", "IBH", "RTHH", "WH", "MH" };
        for (const char* h : H) { if (t == h) return true; }
        return false;
    }
    if (endsWith(t, "LO") || endsWith(t, "VAL")) return true;
    if (t.size() == 2 && t[0] == 'S' && t[1] >= '1' && t[1] <= '9') return true;
    static const char* L[] = { "PDL", "ONL", "PWL", "PFL", "PHRL", "CWL", "PML", "ALO", "LLO", "IBL", "RTHL", "WL", "ML" };
    for (const char* l : L) { if (t == l) return true; }
    return false;
}
inline bool tokIs(const std::string& name, bool high) {   // any of its merged names ("PFH/PDH/R1")
    size_t a = 0;
    for (;;) {
        const size_t b = name.find('/', a);
        if (tokHL(name.substr(a, b == std::string::npos ? std::string::npos : b - a), high)) return true;
        if (b == std::string::npos) return false;
        a = b + 1;
    }
}
// (09:22 "when it mentions multiple levels, just mention 1, you know the order right?") his order: overnight, London, Asia, day (prior day, prior
// full session), week, then prior hour; then the volume / other levels; one name per place
inline int rank(const std::string& t0) {
    const std::string t = upper(t0);
    static const char* const R[] = { "ONH", "ONL", "LONHI", "LONLO", "ASIAHI", "ASIALO", "AHI", "ALO", "LHI", "LLO", "PDH", "PDL", "PFH", "PFL", "PWH", "PWL", "PHRH", "PHRL" };
    for (int i = 0; i < (int)(sizeof R / sizeof R[0]); ++i) { if (t == R[i]) return i / 2; }
    if (t == "VAH" || t == "VAL" || t == "DPOC" || t == "WPOC") return 20;
    return 30;
}
// (1.3.1) one spelling per level for matching (the Stop Spike says AsiaLO / LonHI, the Limit Profile may say ALO / LHI)
inline std::string canon(const std::string& t0) { const std::string t = upper(t0);
    return t == "ASIAHI" ? "AHI" : t == "ASIALO" ? "ALO" : t == "LONHI" ? "LHI" : t == "LONLO" ? "LLO" : t; }
inline bool nameHas(const std::string& merged, const std::string& name) {   // "ONL/AsiaLO" has "ALO"
    if (name.empty()) return false;
    const std::string c = canon(name); size_t a = 0;
    for (;;) { const size_t e = merged.find('/', a); if (canon(merged.substr(a, e == std::string::npos ? std::string::npos : e - a)) == c) return true; if (e == std::string::npos) return false; a = e + 1; } }
inline std::string best(const std::string& merged) {   // "ONL/AsiaLO" -> "ONL"
    std::string b; int br = 1000; size_t a = 0;
    for (;;) { const size_t e = merged.find('/', a); const std::string t = merged.substr(a, e == std::string::npos ? std::string::npos : e - a);
        if (!t.empty() && rank(t) < br) { br = rank(t); b = t; }
        if (e == std::string::npos) break;
        a = e + 1; }
    return b;
}
inline std::string joinAnd(const std::vector<std::string>& p0) {
    std::vector<std::string> p; for (const std::string& s : p0) { if (!s.empty()) p.push_back(s); }
    std::string o; for (size_t i = 0; i < p.size(); ++i) o += (i == 0 ? "" : i + 1 == p.size() ? " and " : ", ") + p[i];
    return o;
}

// ---- what sits at a price range ---------------------------------------------------------------------------------------------------
struct At { const pfb::Opt* opt = nullptr; std::vector<std::string> lvls; const pfb::Liq* liq = nullptr; };
inline At at(const In& in, double lo, double hi, double pad, char wantSide /* 'A' offers / 'B' bids / 0 any */) {
    At a; double bestO = -1, bestL = -1;
    for (const pfb::Opt& o : in.op) { if (std::isfinite(o.px) && o.px >= lo - pad && o.px <= hi + pad && o.ratio > bestO) { bestO = o.ratio; a.opt = &o; } }
    for (const pfb::Level& l : in.lv) {
        if (!std::isfinite(l.px) || l.px < lo - pad || l.px > hi + pad) continue;
        const std::string n = best(l.name);
        if (a.lvls.empty()) a.lvls.push_back(n); else if (rank(n) < rank(a.lvls[0])) a.lvls[0] = n;   // one level, the best in his order
    }
    for (const pfb::Liq& q : in.lq) {
        if (!std::isfinite(q.lo) || !std::isfinite(q.hi) || q.hi < lo - pad || q.lo > hi + pad || (wantSide && q.side != wantSide)) continue;
        if (q.ratio > bestL) { bestL = q.ratio; a.liq = &q; }
    }
    return a;
}
inline bool optCounts(const pfb::Opt* o) { return o && (o->state == "Build" || o->state == "Hold" || o->state == "-" || o->state.empty()); }
inline std::string optTxt(const pfb::Opt* o, int d) {
    if (!o) return std::string();
    std::string ks = fmtP(o->px, d > 2 ? 2 : d);
    if (ks.find('.') != std::string::npos) { while (ks.back() == '0') ks.pop_back(); if (ks.back() == '.') ks.pop_back(); }
    const std::string w = o->state == "Build" ? " building" : o->state == "Hold" ? " holding" : o->state == "Quiet" ? " quiet" : "";
    return "options " + ks + w + (o->cp.empty() ? std::string() : " (" + o->cp + ")");
}
inline std::string liqWord(const std::string& st) {
    return st == "pulled" ? "were pulled" : st == "filled" ? "filled" : st == "refilled" ? "refilling" : st == "new" ? "new" : "resting";
}
inline std::string liqTxt(const pfb::Liq* q) {
    if (!q) return std::string();
    const std::string h = std::string(q->side == 'A' ? "offers " : "bids ") + fmtX(q->ratio);
    if (q->filled > 0 && q->state == "filled") return h + ", " + fmtLots(q->filled) + " filled";            // (1.2.0) the lots
    if (q->filled > 0 && q->state == "refilled") return h + " refilling, " + fmtLots(q->filled) + " filled";
    return h + " " + liqWord(q->state); }
inline bool liqCounts(const pfb::Liq* q) { return q && q->state != "pulled"; }

// ---- level zones (key levels + options strikes + level liquidity, within 2 boxes, at most 4 boxes wide) ----------------------------
struct Zone { double lo = 0, hi = 0; int score = 0; bool pulled = false, big = false; std::string name; };
inline std::vector<Zone> zones(const In& in) {
    struct It { double px; char src; std::string name; bool pulled; double ratio; };
    std::vector<It> it;
    for (const pfb::Level& l : in.lv) { if (std::isfinite(l.px) && !l.name.empty()) it.push_back({ l.px, 'K', best(l.name), false, 0.0 }); }
    for (const pfb::Opt& o : in.op) { if (std::isfinite(o.px) && optCounts(&o)) it.push_back({ o.px, 'O', o.role == "S" ? std::string("options") : o.role, false, o.ratio }); }
    for (const pfb::Liq& q : in.lq) {
        if (!std::isfinite(q.lo) || !std::isfinite(q.hi)) continue;
        const double mid = in.tick > 0 ? std::round((q.lo + q.hi) / 2 / in.tick) * in.tick : (q.lo + q.hi) / 2;   // (re-check) on the tick
        it.push_back({ mid, 'L', q.level.empty() ? std::string(q.side == 'A' ? "offers" : "bids") : best(q.level), q.state == "pulled", q.ratio });
    }
    std::stable_sort(it.begin(), it.end(), [](const It& a, const It& b) { return a.px < b.px; });
    std::vector<Zone> Z; std::vector<std::vector<It> > M; const double gap = 2 * in.box, cap = 4 * in.box;
    for (const It& x : it) {
        if (!Z.empty() && x.px - Z.back().hi <= gap + 1e-12 && x.px - Z.back().lo <= cap + 1e-12) { Z.back().hi = x.px; M.back().push_back(x); }
        else { Zone z; z.lo = z.hi = x.px; Z.push_back(z); M.push_back(std::vector<It>(1, x)); }
    }
    for (size_t i = 0; i < Z.size(); ++i) {
        bool k = false, o = false, l = false, zk = false; Zone& z = Z[i];
        for (const It& x : M[i]) {
            if (x.src == 'K') { k = true; if (z.name.empty() || zk == false || rank(x.name) < rank(z.name)) z.name = x.name; zk = true; }
            else if (x.src == 'O') o = true;
            else if (x.pulled) z.pulled = true;
            else { l = true; if (x.ratio >= 2.0) z.big = true; }
        }
        if (z.name.empty()) z.name = M[i].front().name;
        z.score = (k ? 1 : 0) + (o ? 1 : 0) + (l ? 1 : 0);
    }
    return Z;
}
inline bool meaningful(const Zone& z) { return z.score >= 2 || z.big || z.pulled; }

// ---- the read (1.3.0): the 5 questions -------------------------------------------------------------------------------------------
// 1 what is price targeting + 2 the liquidity there (one line), 3 stops, 4 options, 5 continue or reverse, then the plan
inline std::string magWord(double r) { return r >= 3.0 ? "heavy" : r >= 2.0 ? "moderate" : r >= 1.5 ? "light" : ""; }
inline std::string hhmm(long long t) {   // local seconds -> "10:36 AM"
    long long m = ((t % 86400) + 86400) % 86400 / 60; const int h = (int)(m / 60), mi = (int)(m % 60);
    char b[16]; std::snprintf(b, sizeof b, "%d:%02d %s", h % 12 == 0 ? 12 : h % 12, mi, h < 12 ? "AM" : "PM"); return b; }
inline std::string retTxt(double r) {   // 0.62 -> "62%", snapped to 38 / 50 / 62 / 79 within 3 points
    const double F[4] = { 0.382, 0.5, 0.618, 0.786 }; for (double f : F) { if (std::fabs(r - f) <= 0.03) { char b[8]; std::snprintf(b, sizeof b, "%.0f%%", f * 100 + 1e-9); return b; } }
    char b[8]; std::snprintf(b, sizeof b, "%.0f%%", r * 100); return b; }
inline std::string extTxt(double e) {   // 1.124 -> "1.12", snapped to 1.27 / 1.62
    if (std::fabs(e - 1.272) <= 0.02) return "1.27";
    if (std::fabs(e - 1.618) <= 0.02) return "1.62";
    char b[12]; std::snprintf(b, sizeof b, "%.2f", e); return b; }
// the target: where price is heading and what rests there
struct Tgt { bool ok = false; double lo = 0, hi = 0; bool res = false;   // res = resistance (above price / offers), else support
             bool inside = false; std::string where;                       // "the 62% retracement at 7132.92-7136.33 (PFL)"
             double ratio = 0; std::string state; long long filled = 0; bool gone = false, pulled = false, firm = false, haveLiq = false;
             int kind = 0; };                                              // 1 pullback box, 2 target box, 3 level zone
inline std::string liqLine(const Tgt& T) {   // the liquidity clause after the target, with its connector
    const std::string who = T.res ? "offers" : "bids";
    if (!T.haveLiq || T.ratio < 1.5) return " - no big orders seen there";
    const std::string h = magWord(T.ratio) + " " + who + " (" + fmtX(T.ratio) + ")";
    const std::string f = T.filled > 0 ? " (" + fmtLots(T.filled) + " filled)" : std::string();
    if (T.state == "pulled") return ", where " + h + " are being pulled";
    if (T.state == "taken") return ", where " + h + " are being taken" + f;
    if (T.state == "broke") return ", where price went through " + h + f;
    if (T.state == "absorbed") return " with " + h + " that absorbed price" + f;
    if (T.state == "held") return " with " + h + " that held";
    if (T.state == "refilling") return " with " + h + " refilling" + f;
    return " with " + h + " resting there";
}

inline Out build(const In& in) {
    Out R;
    if (!std::isfinite(in.px) || !(in.tick > 0) || !(in.box > 0)) { R.why = "waiting for price"; return R; }
    const int d = decimals(in.tick); const double px = in.px, pad = in.box;
    auto rng = [&](double lo, double hi) { return hi - lo < in.box * 0.6 ? fmtP(lo, d) : fmtP(lo, d) + "-" + fmtP(hi, d); };
    int mv = 0;   // the reaction: the last closes
    if (in.closes.size() >= 2) { const double a = in.closes.front(), b = in.closes.back(); if (b - a > in.box * 0.5) mv = 1; else if (a - b > in.box * 0.5) mv = -1; }
    // (1.3.0) a stop run the Stop Spike confirmed in the last 5 candles: price is expected to turn - it now targets the other way
    // (1.3.1) counted from the SR candle + 3: the run is only posted once its pivot is decided (up to 3 candles after)
    const bool srFresh = in.sr.ok && in.now > 0 && in.now >= in.sr.t && in.now - in.sr.t <= 8LL * (in.spb > 0 ? in.spb : 180);
    if (srFresh) mv = in.sr.dir;
    Tgt T;
    auto fromBox = [&](const pfb::Box& b, bool res, int kind, const std::string& where) {
        T = Tgt(); T.ok = true; T.lo = b.lo; T.hi = b.hi; T.res = res; T.kind = kind; T.where = where; T.ratio = b.ratio; T.haveLiq = true; T.filled = b.filled;
        T.inside = px >= b.lo && px <= b.hi;
        switch (b.st) { case 'A': T.state = "absorbed"; T.firm = true; break; case 'H': T.state = "held"; T.firm = true; break;
                        case 'B': T.state = "broke"; T.gone = true; break; case 'P': T.state = "pulled"; T.gone = T.pulled = true; break;
                        default: T.state = b.filled > 0 ? "taken" : "resting"; T.firm = b.filled == 0 || b.ratio >= 2.0; }
    };
    const pfb::Wave& W = in.wave;
    const bool wave = in.waveOn && (W.dir == 1 || W.dir == -1) && !W.frozen && std::isfinite(W.org) && std::isfinite(W.ext) && std::fabs(W.org - W.ext) > 0;
    if (wave) {
        R.mode = 1; const bool up = W.dir > 0; const double span = std::fabs(W.org - W.ext);
        auto lvlIn = [&](double lo, double hi) { const At a = at(in, lo, hi, pad * 0.5, 0); return a.lvls.empty() ? std::string() : " (" + a.lvls[0] + ")"; };
        // the pullback box price is in / heading to (between price and the origin), else the target box beyond the extreme ahead
        const pfb::Box* pbIn = nullptr; const pfb::Box* pbAhead = nullptr; const pfb::Box* tgAhead = nullptr;
        // (1.3.1, review M12) price meets the NEAREST box with 2.0x+ first (price hunts the next liquidity); none -> the biggest (gold first)
        auto pick = [](const pfb::Box*& cur, const pfb::Box& b, double dist, double& curD) {
            const bool heavy = b.ratio >= 2.0, curHeavy = cur && cur->ratio >= 2.0;
            if (!cur || (heavy && !curHeavy) || (heavy && curHeavy && dist < curD) || (!heavy && !curHeavy && ((b.gold && !cur->gold) || (b.gold == cur->gold && b.ratio > cur->ratio)))) { cur = &b; curD = dist; } };
        double dPb = 0, dTg = 0;
        for (const pfb::Box& b : W.pb) { if (boxGone(b)) continue;
            if (px >= b.lo && px <= b.hi) pbIn = &b;
            const bool ahead = up ? b.hi < px : b.lo > px;   // a Rly pulls back DOWN to its bids, a Cob bounces UP to its offers
            if (ahead) pick(pbAhead, b, up ? px - b.hi : b.lo - px, dPb); }
        for (const pfb::Box& b : W.tg) { if (boxGone(b)) continue;
            const bool ahead = up ? b.lo > px : b.hi < px;
            if (ahead) pick(tgAhead, b, up ? b.lo - px : px - b.hi, dTg); }
        const bool pulling = mv == -W.dir || (mv == 0 && (up ? px < W.ext : px > W.ext) && !tgAhead);   // moving back toward the origin
        auto pbWhere = [&](const pfb::Box& b) { return "the " + retTxt(std::fabs((b.lo + b.hi) / 2 - W.ext) / span) + " retracement at " + rng(b.lo, b.hi) + lvlIn(b.lo, b.hi); };
        auto tgWhere = [&](const pfb::Box& b) { const double e = b.ext > 0 ? b.ext : std::fabs(W.org - (b.lo + b.hi) / 2) / span; return "the " + extTxt(e) + " extension at " + rng(b.lo, b.hi) + lvlIn(b.lo, b.hi); };
        if (pbIn) fromBox(*pbIn, !up, 1, pbWhere(*pbIn));
        else if (pbAhead && (pulling || !tgAhead)) fromBox(*pbAhead, !up, 1, pbWhere(*pbAhead));
        else if (tgAhead) fromBox(*tgAhead, up, 2, tgWhere(*tgAhead));
    }
    if (!T.ok) {
        // no live Rly / Cob (or nothing left in it): the nearest meaningful level zone the way price is moving
        R.mode = wave ? 1 : 2;
        const std::vector<Zone> Z = zones(in); std::vector<const Zone*> upz, dnz; const Zone* in0 = nullptr;
        for (const Zone& z : Z) { if (!meaningful(z)) continue;
            if (px >= z.lo - in.box * 0.25 && px <= z.hi + in.box * 0.25) { if (!in0) in0 = &z; continue; }
            (z.lo > px ? upz : dnz).push_back(&z); }
        std::reverse(dnz.begin(), dnz.end());
        if (!in0 && upz.empty() && dnz.empty()) {   // (1.3.0) nothing meaningful: still name the nearest level / options level
            for (const Zone& z : Z) { if (px >= z.lo - in.box * 0.25 && px <= z.hi + in.box * 0.25) { if (!in0) in0 = &z; continue; } (z.lo > px ? upz : dnz).push_back(&z); }
            std::sort(dnz.begin(), dnz.end(), [](const Zone* x, const Zone* y) { return x->hi > y->hi; }); }
        const Zone* f = in0; int fs = 0;
        if (!f) { if (mv > 0 && !upz.empty()) { f = upz[0]; fs = 1; } else if (mv < 0 && !dnz.empty()) { f = dnz[0]; fs = -1; }
                  else if (!upz.empty() && (dnz.empty() || upz[0]->lo - px <= px - dnz[0]->hi)) { f = upz[0]; fs = 1; } else if (!dnz.empty()) { f = dnz[0]; fs = -1; } }
        else { const At a0 = at(in, f->lo, f->hi, pad, 0); fs = a0.liq ? (a0.liq->side == 'B' ? -1 : 1) : mv > 0 ? 1 : mv < 0 ? -1 : (px >= (f->lo + f->hi) / 2 ? -1 : 1); }
        if (f) {
            T = Tgt(); T.ok = true; T.lo = f->lo; T.hi = f->hi; T.res = fs > 0; T.kind = 3; T.inside = f == in0; T.where = rng(f->lo, f->hi) + " " + f->name;
            const At a = at(in, f->lo, f->hi, pad, T.res ? 'A' : 'B');
            if (a.liq) { T.haveLiq = true; T.ratio = a.liq->ratio; T.filled = a.liq->filled;
                const std::string& st = a.liq->state;
                T.state = st == "pulled" ? "pulled" : st == "filled" ? "taken" : st == "refilled" ? "refilling" : st == "broken" ? "broke" : "resting";
                T.pulled = st == "pulled"; T.gone = st == "broken"; T.firm = !T.pulled && !T.gone; }
        }
    }
    if (!T.ok) { R.why = "no meaningful liquidity near price yet"; return R; }
    const int colRes = RED, colSup = GREEN;
    // 1 + 2: the target and its liquidity
    { Line L; L.col = T.res ? colRes : colSup;
      L.text = std::string(T.inside ? "Price is testing " : "Price is targeting ") + T.where + liqLine(T) + ".";
      R.lines.push_back(L); }
    // 3: stops - where they likely sit beyond the target (not run yet), and the latest run the Stop Spike called
    std::string likely; double likelyPx = NAN;
    {   const double sh = std::isfinite(in.shi) ? std::max(in.shi, px) : px, sl = std::isfinite(in.slo) ? std::min(in.slo, px) : px;
        if (wave && T.kind == 1 && T.res == (W.dir < 0)) {   // a Cob bouncing to its offers: buy stops above its start (a Rly: sell stops under its start)
            likelyPx = W.org; likely = std::string(T.res ? "buy stops likely above " : "sell stops likely under ") + fmtP(W.org, d) + (W.dir < 0 ? " (the Cob's start)" : " (the Rly's start)") + " - not run";
        } else {
            const pfb::Level* h = nullptr; const pfb::Level* l = nullptr;
            for (const pfb::Level& x : in.lv) { if (!std::isfinite(x.px)) continue;
                if (T.res && x.px > sh && x.px >= T.lo - pad && tokIs(x.name, true) && (!h || x.px < h->px)) h = &x;
                if (!T.res && x.px < sl && x.px <= T.hi + pad && tokIs(x.name, false) && (!l || x.px > l->px)) l = &x; }
            if (T.res && h) { likelyPx = h->px; likely = "buy stops likely above " + fmtP(h->px, d) + " " + best(h->name); }
            if (!T.res && l) { likelyPx = l->px; likely = "sell stops likely under " + fmtP(l->px, d) + " " + best(l->name); }
            if (likely.empty()) for (const pfb::Opt& o : in.op) {   // no key level beyond: the options level (a round strike)
                if (T.res && o.role == "opR" && o.px > sh && (!std::isfinite(likelyPx) || o.px < likelyPx)) { likelyPx = o.px; likely = "buy stops likely above " + fmtP(o.px, d) + " (opR)"; }
                if (!T.res && o.role == "opS" && o.px < sl && (!std::isfinite(likelyPx) || o.px > likelyPx)) { likelyPx = o.px; likely = "sell stops likely under " + fmtP(o.px, d) + " (opS)"; } }
            if (!likely.empty()) likely += " - not run";
        }
        // (the stops of the latest run were AT the target only when its level sits in / just beyond the zone)
        std::string taken;
        if (in.sr.ok) {
            static const char* const M[4] = { "", "light", "moderate", "big" };
            const char* mw = M[in.sr.mag >= 1 && in.sr.mag <= 3 ? in.sr.mag : 1];
            taken = std::string(in.sr.dir > 0 ? "sell stops under " : "buy stops above ") + (in.sr.name.empty() ? std::string("the low") : in.sr.name) + " were taken at " + hhmm(in.sr.t)
                    + " (" + mw + ", " + fmtX(std::max(0.0, in.sr.x)) + ")";
        }
        if (!likely.empty() || !taken.empty()) { Line L; L.col = WHITE;
            L.text = "Stops: " + likely + (!likely.empty() && !taken.empty() ? "; " : "") + taken + "."; R.lines.push_back(L); }
    }
    // 4: options at / next to the target (else the nearest one just beyond it)
    const pfb::Opt* ot = nullptr;
    {   double bestR = -1;
        for (const pfb::Opt& o : in.op) { if (!std::isfinite(o.px)) continue;
            if (o.px >= T.lo - 2 * pad && o.px <= T.hi + 2 * pad && o.ratio > bestR) { bestR = o.ratio; ot = &o; } }
        if (!ot) { double bd = 1e300;
            for (const pfb::Opt& o : in.op) { if (!std::isfinite(o.px) || o.role == "S") continue; const double dd = T.res ? o.px - T.hi : T.lo - o.px;
                if (dd > 0 && dd < bd && dd <= 15 * pad) { bd = dd; ot = &o; } } }
        if (ot) {
            std::string ks = fmtP(ot->px, d > 2 ? 2 : d); if (ks.find('.') != std::string::npos) { while (ks.back() == '0') ks.pop_back(); if (ks.back() == '.') ks.pop_back(); }
            const std::string role = ot->role == "S" ? std::string("strike") : ot->role;
            const bool inZone = ot->px >= T.lo - pad * 0.5 && ot->px <= T.hi + pad * 0.5;
            const bool near = ot->px >= T.lo - 2 * pad && ot->px <= T.hi + 2 * pad;
            const std::string pos = inZone ? " in the zone" : ot->px > T.hi ? (near ? " just above the zone" : " above the zone") : (near ? " just under the zone" : " under the zone");
            const bool sup = ot->px < px; const std::string what = ot->state == "Quiet" ? " - little activity" : sup ? " - support" : " - resistance";
            Line L; L.col = ot->state == "Quiet" ? WHITE : sup ? LIME : RED;
            L.text = "Options: " + ks + " " + role + (ot->state.empty() || ot->state == "-" ? std::string() : " " + ot->state) + (ot->cp.empty() ? std::string() : " (" + ot->cp + ")")
                     + ", " + fmtX(ot->ratio) + " volume" + pos + what + ".";
            R.lines.push_back(L);
        }
    }
    // 5: continue or reverse
    bool reverse = false;
    {   int rev = 0, cont = 0; std::vector<std::string> why, whyC;
        if (T.haveLiq && T.ratio >= 1.5) {
            if (T.firm) { rev += T.ratio >= 3.0 ? 2 : 1; why.push_back(magWord(T.ratio) + (T.res ? " offers" : " bids")); }
            if (T.pulled || T.gone) { cont += 2; whyC.push_back(T.res ? "offers pulled" : "bids pulled"); }
            if (T.state == "taken") { cont += 1; whyC.push_back(std::string(T.res ? "offers" : "bids") + " being taken"); }
        } else { cont += 1; whyC.push_back("no big orders there"); }
        { const At a = at(in, T.lo, T.hi, pad * 0.5, 0); if (!a.lvls.empty()) { rev += 1; why.push_back(a.lvls[0]); } }
        if (ot && optCounts(ot) && ot->px >= T.lo - 3 * pad && ot->px <= T.hi + 3 * pad) { rev += 1; why.push_back(std::string("options ") + (ot->px < px ? "support" : "resistance")); }   // (1.3.1, M11) at / just past the zone only (3 boxes, as the stops)
        if (ot && ot->state == "Quiet") { cont += 1; whyC.push_back("options quiet"); }
        bool runHere = false;   // the stops AT this target were already run: the run's level (by name) in the zone or just beyond it
        if (in.sr.ok && ((T.res && in.sr.dir < 0) || (!T.res && in.sr.dir > 0)))
            for (const pfb::Level& x : in.lv) { if (!std::isfinite(x.px) || in.sr.name.empty()) continue;
                const bool hit = nameHas(x.name, in.sr.name);   // (1.3.1) AsiaLO = ALO
                if (hit && (T.res ? x.px >= T.lo - pad && x.px <= T.hi + 3 * pad : x.px <= T.hi + pad && x.px >= T.lo - 3 * pad)) runHere = true; }
        if (runHere) { rev += 1; why.push_back("stops already run"); }
        else if (std::isfinite(likelyPx) && std::fabs(likelyPx - (T.res ? T.hi : T.lo)) <= 3 * pad) { cont += 1; whyC.push_back("stops just beyond"); }
        Line L; const std::string zone = rng(T.lo, T.hi);
        if (rev >= cont + 2) { reverse = true; L.col = T.res ? colRes : colSup;
            L.text = std::string("Likely to reverse ") + (T.res ? "down" : "up") + " from " + zone + "? " + joinAnd(why) + "."; }
        else if (cont >= rev + 1) { L.col = T.res ? colSup : colRes;
            const bool beyondZ = std::isfinite(likelyPx) && (likelyPx < T.lo - pad * 0.5 || likelyPx > T.hi + pad * 0.5);
            L.text = std::string("Likely to go through ") + zone + (beyondZ ? " to the stops at " + fmtP(likelyPx, d) : std::string()) + "? " + joinAnd(whyC) + "."; }
        else { L.col = WHITE;
            L.text = "Could go either way at " + zone + ": " + (why.empty() ? std::string("nothing holding it") : joinAnd(why)) + " vs " + (whyC.empty() ? std::string("nothing pushing through") : joinAnd(whyC)) + " - watch the reaction?"; }
        R.lines.push_back(L);
    }
    // the plan: only when a reversal is likely, from the zone's near edge, stop beyond the zone and the stops, target the next firm liquidity back the other way
    if (reverse) {
        const bool buy = !T.res; const double entry = buy ? T.hi : T.lo;
        double far = buy ? T.lo : T.hi;
        if (std::isfinite(likelyPx) && (buy ? likelyPx < far : likelyPx > far) && std::fabs(likelyPx - far) <= 3 * pad) far = likelyPx;   // past the stop pool
        if (wave && T.kind == 1) far = buy ? std::min(far, W.org) : std::max(far, W.org);   // a pullback entry: the wave's start is the line
        const double stop = buy ? far - in.box : far + in.box;
        double tp = NAN;
        if (wave && T.kind == 1 && (buy ? W.ext > entry : W.ext < entry)) tp = W.ext;   // (1.3.1) a pullback entry: the wave's extreme first (his PB Rev T1)
        if (wave && !std::isfinite(tp)) { for (const pfb::Box& b : (T.kind == 1 ? W.tg : W.pb)) { if (boxGone(b) || b.ratio < 2.0) continue; const double e = buy ? b.lo : b.hi;
                        if ((buy ? e > entry : e < entry) && (!std::isfinite(tp) || (buy ? e < tp : e > tp))) tp = e; } }
        if (!std::isfinite(tp)) { for (const Zone& z : zones(in)) { if (!meaningful(z)) continue; const double e = buy ? z.lo : z.hi;
                                      if ((buy ? e > entry + pad : e < entry - pad) && (!std::isfinite(tp) || (buy ? e < tp : e > tp))) tp = e; } }
        if (std::isfinite(tp) && (buy ? (tp > entry && entry > stop) : (tp < entry && entry < stop))) {
            const double r = std::fabs(tp - entry) / std::fabs(entry - stop);
            if (r >= 1.0 && r <= 8.0) { char rb[24]; std::snprintf(rb, sizeof rb, "%.1fR", r); Line L; L.col = buy ? colSup : colRes;
                L.text = std::string("Plan: ") + (buy ? "buy " : "sell ") + fmtP(entry, d) + ", stop " + fmtP(stop, d) + ", take profit " + fmtP(tp, d) + " (" + rb + ")?";
                R.lines.push_back(L); }
        }
    }
    R.ok = true; return R;
}

// word-wrap a line to a width (measure = the host's text width); at most maxRows rows, the last one cut with ".."
template <class W> inline std::vector<std::string> wrap(const std::string& s, int width, int maxRows, W measure) {
    std::vector<std::string> rows; std::string cur; size_t i = 0;
    while (i < s.size()) {
        size_t j = s.find(' ', i); if (j == std::string::npos) j = s.size();
        const std::string word = s.substr(i, j - i); const std::string tryS = cur.empty() ? word : cur + " " + word;
        if (cur.empty() || measure(tryS) <= width) cur = tryS; else { rows.push_back(cur); cur = word; }
        i = j + 1;
    }
    if (!cur.empty()) rows.push_back(cur);
    if (maxRows > 0 && (int)rows.size() > maxRows) {
        rows.resize((size_t)maxRows); std::string& l = rows.back();
        while (!l.empty() && measure(l + "..") > width) l.pop_back();
        l += "..";
    }
    return rows;
}

}  // namespace lvr
