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
#include <string>
#include <vector>

namespace lvr {

static const char* const VERSION = "1.2.0";   // 1.2.0 (2026-12-10 Rassul "mention how many contracts in the box , levels etc."): the lots filled and the trace (absorbed / held / broke / pulled) in the read
// was static const char* const VERSION = "1.1.0";   // 1.1.0: price's point of view, pullback -> target -> levels, options confluence, review fixes
// was static const char* const VERSION = "1.0.0";

enum Col { WHITE = 0, GREEN = 1, RED = 2, GREY = 3 };
struct Line { int col = WHITE; std::string text; };

struct In {
    std::vector<pfb::Level> lv; std::vector<pfb::Opt> op; std::vector<pfb::Liq> lq;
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

// ---- the read ----------------------------------------------------------------------------------------------------------------------
inline Out build(const In& in) {
    Out R;
    if (!std::isfinite(in.px) || !(in.tick > 0) || !(in.box > 0)) { R.why = "waiting for price"; return R; }
    const int d = decimals(in.tick); const double px = in.px, pad = in.box;
    auto rng = [&](double lo, double hi) { return hi - lo < in.box * 0.6 ? fmtP(lo, d) : fmtP(lo, d) + "-" + fmtP(hi, d); };
    auto lvlTxt = [](const At& a) { std::string lv; for (const std::string& s : a.lvls) lv += (lv.empty() ? "" : "/") + s; return lv; };
    auto describe = [&](const At& a) { std::vector<std::string> p; p.push_back(liqTxt(a.liq)); p.push_back(optTxt(a.opt, d)); return joinAnd(p); };   // the levels are in the zone's name
    const pfb::Wave& W = in.wave;
    if (in.waveOn && (W.dir == 1 || W.dir == -1) && !W.frozen && std::isfinite(W.org) && std::isfinite(W.ext)) {
        R.mode = 1; const bool up = W.dir > 0;
        const int pbCol = up ? GREEN : RED, tgCol = up ? RED : GREEN;   // Rly: the pullback bids are support, the target offers resistance
        // 1 the pullback liquidity
        const pfb::Box* pb = nullptr;
        for (const pfb::Box& b : W.pb) { if (b.gold && !boxGone(b)) pb = &b; }
        if (!pb) for (const pfb::Box& b : W.pb) { if (!boxGone(b) && (!pb || b.ratio > pb->ratio)) pb = &b; }   // (1.2.0) a broken / pulled box is no longer the pullback's liquidity
        if (!pb) for (const pfb::Box& b : W.pb) { if (!pb || b.ratio > pb->ratio) pb = &b; }
        int pbN = 0; double entry = NAN;
        if (pb) {
            const At a = at(in, pb->lo, pb->hi, pad, up ? 'B' : 'A');
            std::vector<std::string> p; p.push_back(std::string(up ? "bids " : "offers ") + fmtX(pb->ratio) + boxWord(*pb, " holding"));
            p.push_back(optTxt(a.opt, d)); p.push_back(lvlTxt(a));
            pbN = 1 + (optCounts(a.opt) ? 1 : 0) + (a.lvls.empty() ? 0 : 1);
            const std::string str = pbN >= 3 ? "strong" : pbN == 2 ? "good" : "weak";
            const bool gone = boxGone(*pb);   // (review #5) a broken / pulled box: only "went through", never an entry
            const bool inside = !gone && px >= pb->lo && px <= pb->hi, beyond = gone || (up ? px < pb->lo : px > pb->hi);
            Line L; L.col = pbCol;
            if (inside) L.text = "Price is testing " + rng(pb->lo, pb->hi) + ": " + joinAnd(p) + " - " + str + (up ? " buy zone?" : " sell zone?");
            else if (beyond) L.text = "Price went through " + rng(pb->lo, pb->hi) + " (" + joinAnd(p) + ") - the pullback is getting deep?";
            else L.text = std::string("Price is ") + (up ? "pulling back" : "bouncing") + " toward " + rng(pb->lo, pb->hi) + ": " + joinAnd(p) + " - " + str + (up ? " buy zone?" : " sell zone?");
            R.lines.push_back(L);
            if (!beyond) entry = up ? pb->hi : pb->lo;
        }
        // 2 the target liquidity
        const pfb::Box* tg = nullptr;
        auto ahead = [&](const pfb::Box& b) { return up ? b.lo > px : b.hi < px; };   // (re-check) only target liquidity still ahead of price
        for (const pfb::Box& b : W.tg) { if (b.gold && ahead(b) && !boxGone(b)) tg = &b; }
        if (!tg) for (const pfb::Box& b : W.tg) { if (ahead(b) && !boxGone(b) && (!tg || b.ratio > tg->ratio)) tg = &b; }
        double tNear = NAN;
        if (tg) {
            const At a = at(in, tg->lo, tg->hi, pad, up ? 'A' : 'B');
            std::vector<std::string> p; p.push_back(std::string(up ? "offers " : "bids ") + fmtX(tg->ratio) + boxWord(*tg, ""));
            p.push_back(optTxt(a.opt, d)); p.push_back(lvlTxt(a));
            Line L; L.col = tgCol; L.text = std::string(pb ? "Then price" : "Price") + " targets " + rng(tg->lo, tg->hi) + ": " + joinAnd(p) + " - likely to stall there?";
            R.lines.push_back(L); tNear = up ? tg->lo : tg->hi;
        }
        // 3 the level liquidity on the way (between price and the target)
        const double far = std::isfinite(tNear) ? tNear : (up ? 1e300 : -1e300);
        const std::vector<Zone> Z = zones(in); std::vector<const Zone*> way;
        for (const Zone& z : Z) { const bool between = up ? (z.lo > px && z.hi < far) : (z.hi < px && z.lo > far); if (between && meaningful(z)) way.push_back(&z); }
        if (!up) std::reverse(way.begin(), way.end());
        std::string t; double t1 = NAN;
        for (size_t i = 0; i < way.size() && i < 2; ++i) {
            const Zone& z = *way[i]; const At a = at(in, z.lo, z.hi, pad, up ? 'A' : 'B');
            const bool weak = a.liq ? a.liq->state == "pulled" : (a.opt && a.opt->state == "Quiet");   // big orders decide first, options when there are none
            const bool firm = a.liq ? a.liq->state != "pulled" : (a.opt && a.opt->state == "Build");
            std::vector<std::string> p; p.push_back(liqTxt(a.liq)); p.push_back(optTxt(a.opt, d));
            const std::string what = joinAnd(p);
            t += (t.empty() ? std::string("On the way: ") : std::string("; ")) + rng(z.lo, z.hi) + " " + z.name + (what.empty() ? std::string() : ", " + what)
                 + (weak ? " - likely to give way" : firm ? (up ? " - may slow it" : " - may slow the drop") : "");
            if (!std::isfinite(t1) && !weak) t1 = up ? z.lo : z.hi;   // (re-check) never take profit at a level that is likely to give way
        }
        if (!t.empty()) { Line L; L.col = tgCol; L.text = t + "."; R.lines.push_back(L); }
        // 4 the plan: only from a good+ pullback zone and a reward of 1R or more
        if (pb && pbN >= 2 && std::isfinite(entry)) {
            const double stop = up ? W.org - in.box : W.org + in.box; const double T1 = std::isfinite(t1) ? t1 : tNear;
            if (std::isfinite(T1) && (up ? (T1 > entry && entry > stop) : (T1 < entry && entry < stop))) {
                const double r = std::fabs(T1 - entry) / std::fabs(entry - stop);
                if (r >= 1.0 && r <= 8.0) {   // (re-check) a reward over 8R means the stop or target is not meaningful
                    char rb[24]; std::snprintf(rb, sizeof rb, "%.1fR", r);
                    Line L; L.col = up ? GREEN : RED;
                    L.text = std::string("Plan: ") + (up ? "buy " : "sell ") + fmtP(entry, d) + ", stop " + fmtP(stop, d) + ", take profit " + fmtP(T1, d)
                             + (std::isfinite(tNear) && std::fabs(tNear - T1) > in.box ? " then " + fmtP(tNear, d) : std::string()) + " (" + rb + ")?";
                    R.lines.push_back(L);
                }
            }
        }
    } else {
        // no live Rly / Cob: the nearest meaningful level liquidity in the way price is moving, then what comes next
        R.mode = 2;
        const std::vector<Zone> Z = zones(in); std::vector<const Zone*> upz, dnz; const Zone* in0 = nullptr;   // (sides: zones above price are resistance, below support)
        for (const Zone& z : Z) {
            if (!meaningful(z)) continue;
            if (px >= z.lo - in.box * 0.25 && px <= z.hi + in.box * 0.25) { if (!in0) in0 = &z; continue; }
            (z.lo > px ? upz : dnz).push_back(&z);
        }
        std::reverse(dnz.begin(), dnz.end());
        int mv = 0;
        if (in.closes.size() >= 2) { const double a = in.closes.front(), b = in.closes.back(); if (b - a > in.box * 0.5) mv = 1; else if (a - b > in.box * 0.5) mv = -1; }
        const Zone* f = in0; int fside = 0;   // +1 the focus is resistance (price under it / moving up into it), -1 support
        if (!f) {
            if (mv > 0 && !upz.empty()) { f = upz[0]; fside = 1; }
            else if (mv < 0 && !dnz.empty()) { f = dnz[0]; fside = -1; }
            else if (!upz.empty() && (dnz.empty() || upz[0]->lo - px <= px - dnz[0]->hi)) { f = upz[0]; fside = 1; }
            else if (!dnz.empty()) { f = dnz[0]; fside = -1; }
        } else {   // (re-check) price inside the zone: support if the big orders there are bids (or price came down into it), resistance if offers
            const At a0 = at(in, f->lo, f->hi, pad, 0);
            fside = a0.liq ? (a0.liq->side == 'B' ? -1 : 1) : mv > 0 ? 1 : mv < 0 ? -1 : (px >= (f->lo + f->hi) / 2 ? -1 : 1);
        }
        if (f) {
            const At a = at(in, f->lo, f->hi, pad, fside > 0 ? 'A' : 'B');   // offers at resistance, bids at support
            const bool weak = a.liq ? a.liq->state == "pulled" : (a.opt && a.opt->state == "Quiet");   // big orders decide first, options when there are none
            const bool firm = a.liq ? a.liq->state != "pulled" : (a.opt && a.opt->state == "Build");
            const std::string what = describe(a);
            const std::string verdict = weak ? "likely to break?" : firm ? (fside > 0 ? "likely to stall there?" : "likely to hold?") : "watch the reaction";
            const std::string where = rng(f->lo, f->hi) + " " + f->name;
            Line L; L.col = fside > 0 ? RED : GREEN;
            L.text = std::string(f == in0 ? "Price is testing " : mv > 0 ? "Price is moving up toward " : mv < 0 ? "Price is moving down toward " : "Price is near ") + where
                     + (what.empty() ? std::string() : ", where " + what) + " - " + verdict;
            R.lines.push_back(L);
            const std::vector<const Zone*>& beyond = fside > 0 ? upz : dnz; const std::vector<const Zone*>& back = fside > 0 ? dnz : upz;
            const Zone* nb = nullptr;
            for (const Zone* z : beyond) { if (z != f && (fside > 0 ? z->lo > f->hi : z->hi < f->lo)) { nb = z; break; } }
            if (!nb) { for (const Zone& z : Z) { if (fside > 0 ? z.lo > f->hi : z.hi < f->lo) { if (!nb || (fside > 0 ? z.lo < nb->lo : z.hi > nb->hi)) nb = &z; } } }   // no meaningful one: the next key level
            if (nb) { const std::string w = describe(at(in, nb->lo, nb->hi, pad, 0)); Line M; M.col = fside > 0 ? RED : GREEN;
                M.text = "If it breaks, price targets " + rng(nb->lo, nb->hi) + " " + nb->name + (w.empty() ? std::string() : ": " + w) + "."; R.lines.push_back(M); }
            const Zone* hb = nullptr;
            for (const Zone* z : back) { if (z != f) { hb = z; break; } }
            if (hb) { const std::string w = describe(at(in, hb->lo, hb->hi, pad, 0)); Line M; M.col = fside > 0 ? GREEN : RED;
                M.text = std::string("If it holds, price likely ") + (fside > 0 ? "falls back to " : "bounces to ") + rng(hb->lo, hb->hi) + " " + hb->name + (w.empty() ? std::string() : ": " + w) + "."; R.lines.push_back(M); }
        }
    }
    // the stops: the nearest key high above the session high / key low under the session low; opR / opS when there is none
    {
        const double sh = std::isfinite(in.shi) ? std::max(in.shi, px) : px, sl = std::isfinite(in.slo) ? std::min(in.slo, px) : px;
        const pfb::Level* h = nullptr; const pfb::Level* l = nullptr;
        for (const pfb::Level& x : in.lv) {
            if (!std::isfinite(x.px)) continue;
            if (x.px > sh && tokIs(x.name, true) && (!h || x.px < h->px)) h = &x;
            if (x.px < sl && tokIs(x.name, false) && (!l || x.px > l->px)) l = &x;
        }
        std::string hs = h ? fmtP(h->px, d) + " " + best(h->name) : std::string(), ls = l ? fmtP(l->px, d) + " " + best(l->name) : std::string();
        if (hs.empty()) for (const pfb::Opt& o : in.op) { if (o.role == "opR" && o.px > sh) hs = fmtP(o.px, d) + " opR"; }
        if (ls.empty()) for (const pfb::Opt& o : in.op) { if (o.role == "opS" && o.px < sl) ls = fmtP(o.px, d) + " opS"; }
        if (!hs.empty() || !ls.empty()) {
            Line L; L.col = WHITE;
            L.text = "Stops sit " + (hs.empty() ? std::string() : "above " + hs + " (new high)") + (!hs.empty() && !ls.empty() ? " and " : "") + (ls.empty() ? std::string() : "under " + ls + " (new low)") + ".";
            R.lines.push_back(L);
        }
    }
    if (R.lines.empty()) { R.why = "no meaningful liquidity near price yet"; return R; }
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
