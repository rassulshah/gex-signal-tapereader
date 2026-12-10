// LevelsReadLogic.h - the LEVELS READ (lsLevelsRead): one plan from the three profiles' shared records (ProfileBoard.h)
// 2026-12-10 08:06 CT Rassul: "instead of having a momentum read, i want a complete levels read here looking at levels, liquidity and options
// data (when available) to determine liquidity targets, potential support and resistance, entry and target and hod lod liquidity targets ...
// you must coordinate the 3 profiles together to help determine what price is targeting now and eventually"; 08:21 "build it, then quality check it".
// SDK-free. Zones = key levels (K), options levels (O) and big resting-order nodes (L) within 2 boxes of each other; strength = how many
// sources agree (pulled orders do not count and make the zone a "runs?" target). Direction = Price Wave's latest Rly / Cob. Every call
// keeps its "?" until the nightly scoring proves it per market.
#pragma once
#include "ProfileBoard.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace lvr {

static const char* const VERSION = "1.0.0";

enum Col { WHITE = 0, GREEN = 1, RED = 2, GREY = 3 };
enum Kind { K_DIR = 0, K_RES, K_SUP, K_ENT, K_HL };
struct Line { int kind = K_DIR; int col = WHITE; std::string text; };

struct Item { char src = 'K'; std::string name; double px = 0; bool pulled = false; };
struct Zone { double lo = 0, hi = 0; std::vector<Item> it; int score = 0; bool pulled = false; };

struct In {
    std::vector<pfb::Level> lv; std::vector<pfb::Opt> op; std::vector<pfb::Liq> lq;
    double px = NAN, tick = 0, box = 0;   // box = the level strip's box (price); zones merge within 2 boxes
    int dir = 0;                          // +1 Rly, -1 Cob, 0 none
    double shi = NAN, slo = NAN;          // the session's high / low so far
};
struct Out { bool ok = false; std::vector<Zone> zones; std::vector<Line> lines; std::string why; };

inline int decimals(double tick) { int d = 0; double t = tick; while (d < 6 && std::fabs(t - std::round(t)) > 1e-9) { t *= 10; ++d; } return d; }
inline std::string fmtP(double v, int d) { char b[48]; std::snprintf(b, sizeof b, "%.*f", d, v); return b; }
inline std::string first(const std::string& n) { const size_t s = n.find('/'); return s == std::string::npos ? n : n.substr(0, s); }
inline std::string upper(std::string s) { for (char& c : s) if (c >= 'a' && c <= 'z') c = (char)(c - 32); return s; }
inline bool endsWith(const std::string& s, const char* e) { const std::string x(e); return s.size() >= x.size() && s.compare(s.size() - x.size(), x.size(), x) == 0; }
// a key HIGH (stops above it) / a key LOW (stops under it), by any of its merged names ("PFH/PDH/R1")
inline bool tokIs(const std::string& name, bool high) {
    size_t a = 0;
    for (;;) { const size_t b = name.find('/', a); const std::string t = upper(name.substr(a, b == std::string::npos ? std::string::npos : b - a));
        if (!endsWith(t, "POC")) {
            if (high && (endsWith(t, "HI") || endsWith(t, "VAH") || endsWith(t, "R1") || (t.size() >= 2 && t.back() == 'H'))) return true;
            if (!high && (endsWith(t, "LO") || endsWith(t, "VAL") || endsWith(t, "S1") || (t.size() >= 2 && t.back() == 'L'))) return true; }
        if (b == std::string::npos) return false;
        a = b + 1; }
}

inline std::vector<Zone> zones(const In& in) {
    std::vector<Item> it;
    for (const pfb::Level& l : in.lv) if (std::isfinite(l.px) && !l.name.empty()) { Item x; x.src = 'K'; x.name = l.name; x.px = l.px; it.push_back(x); }
    for (const pfb::Opt& o : in.op) if (std::isfinite(o.px) && !o.role.empty()) { Item x; x.src = 'O'; x.name = o.role + (o.state.empty() || o.state == "-" ? std::string() : " " + o.state); x.px = o.px; it.push_back(x); }
    for (const pfb::Liq& q : in.lq) { if (!std::isfinite(q.lo) || !std::isfinite(q.hi)) continue;
        Item x; x.src = 'L'; x.pulled = q.state == "pulled"; char rb[24]; std::snprintf(rb, sizeof rb, "%.1fx", q.ratio);
        x.name = std::string(q.side == 'A' ? "offers " : "bids ") + rb + (q.state.empty() ? std::string() : " " + q.state); x.px = (q.lo + q.hi) / 2; it.push_back(x); }
    std::stable_sort(it.begin(), it.end(), [](const Item& a, const Item& b) { return a.px < b.px; });
    std::vector<Zone> Z; const double gap = in.box > 0 ? 2 * in.box : 0;
    for (const Item& x : it) {
        if (!Z.empty() && x.px - Z.back().hi <= gap + 1e-12) { Z.back().hi = x.px; Z.back().it.push_back(x); }
        else { Zone z; z.lo = z.hi = x.px; z.it.push_back(x); Z.push_back(z); }
    }
    for (Zone& z : Z) { bool k = false, o = false, l = false;
        for (const Item& x : z.it) { if (x.src == 'K') k = true; else if (x.src == 'O') o = true; else if (x.pulled) z.pulled = true; else l = true; }
        z.score = (k ? 1 : 0) + (o ? 1 : 0) + (l ? 1 : 0); }
    return Z;
}


inline Out build(const In& in) {
    Out R;
    if (!std::isfinite(in.px) || !(in.tick > 0)) { R.why = "no price / tick"; return R; }
    R.zones = zones(in);
    if (R.zones.empty()) { R.why = "no levels yet (Limit Profile / key-level files)"; return R; }
    const int d = decimals(in.tick); const double px = in.px;
    std::vector<const Zone*> up, dn;
    for (const Zone& z : R.zones) { if (z.lo > px) up.push_back(&z); else if (z.hi < px) dn.push_back(&z); }
    std::reverse(dn.begin(), dn.end());   // nearest first
    auto rng = [&](const Zone& z) { return z.hi - z.lo < in.box * 0.6 ? fmtP(z.lo, d) : fmtP(z.lo, d) + "-" + fmtP(z.hi, d); };
    auto nm = [&](const Zone& z) { for (const Item& x : z.it) if (x.src == 'K') return first(x.name); return z.it.front().name; };
    auto at = [&](const Zone& z) { return rng(z) + " " + nm(z); };
    // in words: key levels by name, "options OPoc building", "big bids 2.4x", "big offers 2.1x pulled"
    auto human = [](const Item& x) -> std::string {
        if (x.src == 'K') return first(x.name);
        if (x.src == 'O') { const size_t sp = x.name.find(' '); std::string r = x.name.substr(0, sp), st = sp == std::string::npos ? std::string() : upper(x.name.substr(sp + 1));
            const char* w = st == "BUILD" ? " building" : st == "HOLD" ? " holding" : st == "CUT" ? " cut" : st == "ADD" ? " adding" : "";
            return "options " + r + w; }
        std::string n = x.name; const size_t sp = n.find(' '); return "big " + n.substr(0, sp) + n.substr(sp); };
    auto names = [&](const Zone& z) { std::string s; const char order[3] = { 'K', 'O', 'L' };   // key levels first, then options, then orders
        for (int k = 0; k < 3; ++k) { int c = 0; for (const Item& x : z.it) if (x.src == order[k] && c < (k == 0 ? 2 : 1)) { ++c; s += (s.empty() ? "" : ", ") + human(x); } }
        return s; };
    auto why = [&](const Zone& z) -> std::string {
        if (z.score >= 3) return "strong: 3 agree";
        if (z.score == 2) return "good: 2 agree";
        return z.pulled ? "weak: orders pulled" : "weak: 1 source"; };
    auto best = [](const std::vector<const Zone*>& v) { const Zone* b = nullptr;
        for (size_t i = 0; i < v.size() && i < 3; ++i) { if (!b || v[i]->score > b->score) b = v[i]; }
        return b; };
    const Zone* res = best(up); const Zone* sup = best(dn);
    // 1 direction: where price heads now, then
    { Line L; L.kind = K_DIR;
        if (in.dir != 0) { const std::vector<const Zone*>& t = in.dir > 0 ? up : dn; L.col = in.dir > 0 ? GREEN : RED;
            L.text = in.dir > 0 ? "Buyers in control (Rly). " : "Sellers in control (Cob). ";
            if (t.empty()) L.text += "No level ahead";
            else { L.text += "Next " + at(*t[0]) + (t[0]->pulled ? " - likely breaks?" : " - likely stalls?");
                if (t.size() > 1) L.text += " Then " + at(*t[1]); } }
        else { L.col = WHITE; L.text = "No clear direction.";
            if (!up.empty()) L.text += " Above " + at(*up[0]) + ".";
            if (!dn.empty()) L.text += " Below " + at(*dn[0]) + "."; }
        R.lines.push_back(L); }
    if (res) { Line L; L.kind = K_RES; L.col = RED; L.text = "Ceiling " + rng(*res) + ": " + names(*res) + " (" + why(*res) + ")"; R.lines.push_back(L); }
    if (sup) { Line L; L.kind = K_SUP; L.col = GREEN; L.text = "Floor " + rng(*sup) + ": " + names(*sup) + " (" + why(*sup) + ")"; R.lines.push_back(L); }
    // entry / stop / targets: with the wave, from the strongest zone behind price
    if (in.dir != 0 && res && sup && in.box > 0) {
        const bool lng = in.dir > 0; const std::vector<const Zone*>& t = lng ? up : dn;
        const double e = lng ? sup->hi : res->lo, s = lng ? sup->lo - 2 * in.box : res->hi + 2 * in.box;
        if (!t.empty() && std::fabs(e - s) > 1e-12) {
            const double t1 = lng ? t[0]->lo : t[0]->hi; const double r = std::fabs(t1 - e) / std::fabs(e - s);
            Line L; L.kind = K_ENT; L.col = lng ? GREEN : RED; char rb[24]; std::snprintf(rb, sizeof rb, "%.1fR", r);
            L.text = std::string(lng ? "Plan: buy a pullback to " : "Plan: sell a bounce to ") + fmtP(e, d) + ", stop " + fmtP(s, d) + ", take profit " + fmtP(t1, d);
            if (t.size() > 1) L.text += " then " + fmtP(lng ? t[1]->lo : t[1]->hi, d);
            L.text += " (" + std::string(rb) + ")?"; R.lines.push_back(L); } }
    // HOD / LOD liquidity: the nearest key high above the session high / key low under the session low (where the stops sit); opR / opS if none
    { const double sh = std::isfinite(in.shi) ? in.shi : px, sl = std::isfinite(in.slo) ? in.slo : px;
        const pfb::Level* h = nullptr; const pfb::Level* l = nullptr;
        for (const pfb::Level& x : in.lv) { if (!std::isfinite(x.px)) continue;
            if (x.px > sh && tokIs(x.name, true) && (!h || x.px < h->px)) h = &x;
            if (x.px < sl && tokIs(x.name, false) && (!l || x.px > l->px)) l = &x; }
        std::string hs = h ? fmtP(h->px, d) + " " + first(h->name) : std::string(), ls = l ? fmtP(l->px, d) + " " + first(l->name) : std::string();
        if (hs.empty()) for (const pfb::Opt& o : in.op) if (o.role == "opR" && o.px > sh) hs = fmtP(o.px, d) + " opR";
        if (ls.empty()) for (const pfb::Opt& o : in.op) if (o.role == "opS" && o.px < sl) ls = fmtP(o.px, d) + " opS";
        Line L; L.kind = K_HL; L.col = WHITE;
        L.text = "Stops to run: " + (hs.empty() ? std::string("none above the high") : "above " + hs + " (new high)") + ", " + (ls.empty() ? std::string("none under the low") : "under " + ls + " (new low)");
        R.lines.push_back(L); }
    R.ok = true; return R;
}

}  // namespace lvr
