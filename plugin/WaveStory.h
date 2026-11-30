// WaveStory.h 1.0.0 (2026-11-30) - the reads of the Price Wave (lsSweepCob) and Wave Volume (lsZzoCombo) panes. SDK-free, no state.
// Rassul 2026-11-30 06:24-07:32 CT: "add both reads to the right so they dont interfere with the size of the bars", "i want something
// meaningfull and not too general", "maybe have a Trend line which measures supply and demand waves", "a break line which makes it very
// obvkous that there is breakout supply or demand", "consider shortening , levels etc", "key price levels as context", "everythign
// should be live changes", "ok build". Facts with numbers only - no trade idea (study of 2026-11-30: none of these lines predicted
// direction; research-artifacts wave_read_study RESULTS.md).
//   TREND      the last 3 up waves against the last 3 down waves (the wave in progress counts): who is ahead and by how much, and
//              whether the gap is widening / narrowing / steady against the reading one wave earlier. Inside 1.2x = even.
//   EVENT      Price Wave only, one line by priority: BREAK (1.8x distance, 1.5x volume for its time of day, took out the previous swing or a key level;
//              stays until half of it is retraced) > failed break / retest > swept / broke / testing a level > shortening of the thrust, high to high, with the
//              effort of the last push (merged with a level that is near) > near a level.
//   FLOW       Wave Volume only: the stop bursts the stop-run journal recorded inside the wave (his SR grades), a run at a named level,
//              a climax. Nothing when the journal does not cover the wave.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace wvs {

static const char* const VERSION = "1.1.0";   // 1.1.0 (2026-11-30, Rassul 07:53-07:55 CT "it must measure wave progress made in terms of highs ... took a lot of volume to make ... only marginally higher that a prior new high", "keep the shortening line, the effort guages how much volume was required for it. if it is a lot then there is an effort but little reward", 08:20 "go"): Shortening = each new high (low) adds a fifth less than the one before, high to high, with the volume the last push took; "near" a level = a quarter of a normal wave (was a half); "Broke above / below"
// was VERSION = "1.0.0";
static const int TREND_N = 3;
static const double EVEN_X = 1.2;                 // inside this = even
static const double BRK_DR = 1.8, BRK_VX = 1.5;   // a break: distance ratio, volume against normal for the time of day (replay of 3 sessions x 7 markets: 2.0 left most regular-hours sessions with no break at all, 1.5 gives 1 - 8 a session)
static const double BRIGHT_VX = 2.0;              // Wave Volume: a bright block
static const double ZONE_X = 0.15, NEAR_X = 0.25;  // a level's zone / "near", in normal wave sizes
static const double LIGHT_PB = 1.0 / 3.0;         // his Lvp line: a pullback with a third of the prior wave's volume
static const double SHORT_X = 0.8;                // shortening: each new high adds at most this share of what the one before added
static const double NO_EFFORT_VX = 0.8;           // a push on under this volume (x normal for the time of day) = no effort
static const double BURST_MIN = 1.0;              // a stop burst worth a word (his SR mark: Moderate and up)

struct W { int dir = 0; double x = 0; };   // a wave's side and its ratio (distance or volume), oldest first, the wave in progress last
struct Trend { bool ok = false; int side = 0, chg = 0; double ratio = 0, up = 0, dn = 0; };   // chg -1 narrowing, 0 steady, 1 widening, 2 flipped

inline bool sums(const std::vector<W>& w, size_t n, double& up, double& dn) {
    int a = 0, b = 0; up = dn = 0;
    for (size_t k = std::min(n, w.size()); k-- > 0 && (a < TREND_N || b < TREND_N);) {
        if (!(w[k].x > 0) || !std::isfinite(w[k].x)) continue;
        if (w[k].dir > 0 && a < TREND_N) { up += w[k].x; ++a; } else if (w[k].dir < 0 && b < TREND_N) { dn += w[k].x; ++b; } }
    return a == TREND_N && b == TREND_N && up > 0 && dn > 0;
}
inline Trend trend(const std::vector<W>& w) {
    Trend t; if (!sums(w, w.size(), t.up, t.dn)) return t;
    t.ok = true; const double L = std::log(t.up / t.dn), E = std::log(EVEN_X);
    t.side = L >= E ? 1 : L <= -E ? -1 : 0; t.ratio = std::exp(std::fabs(L));
    double pu = 0, pd = 0;
    if (t.side != 0 && !w.empty() && sums(w, w.size() - 1, pu, pd)) { const double P = std::log(pu / pd);
        if (P * L < 0 && std::fabs(P) >= E) t.chg = 2;
        else if (std::fabs(L) > std::fabs(P) * 1.1 + 0.02) t.chg = 1;
        else if (std::fabs(L) < std::fabs(P) * 0.9 - 0.02) t.chg = -1; }
    return t;
}
inline std::string num1(double v) { char b[32]; std::snprintf(b, sizeof b, "%.1f", v); return b; }
// fmt 0 = ratios (one decimal), 1 = ticks (whole numbers, the unit named once), 2 = lots (1,234 -> "1.2k")
inline std::string amount(double v, int fmt) {
    char b[32];
    if (fmt == 1) std::snprintf(b, sizeof b, "%.0f", v);
    else if (fmt == 2) { if (v >= 999500) std::snprintf(b, sizeof b, "%.1fM", v / 1e6); else if (v >= 10000) std::snprintf(b, sizeof b, "%.0fk", v / 1e3); else if (v >= 1000) std::snprintf(b, sizeof b, "%.1fk", v / 1e3); else std::snprintf(b, sizeof b, "%.0f", v); }
    else std::snprintf(b, sizeof b, "%.1f", v);
    return b;
}
// (replay 2026-11-30) the Trend compares the waves' own SIZE - ticks travelled, lots traded - not their ratios: a ratio is each side
// against its own normal, so on a trend day the leading side's ratios shrink and the ratios would call the other side ahead
inline std::string trendText(const Trend& t, int fmt = 0) {
    if (!t.ok) return std::string();
    const std::string u = fmt == 1 ? " ticks" : "";
    if (t.side == 0) return "Trend: even (up " + amount(t.up, fmt) + " v down " + amount(t.dn, fmt) + u + ").";
    const std::string who = t.side > 0 ? "buyers " : "sellers ";
    const std::string of = t.side > 0 ? "up " + amount(t.up, fmt) + " v down " + amount(t.dn, fmt) : "down " + amount(t.dn, fmt) + " v up " + amount(t.up, fmt);
    return "Trend: " + who + num1(t.ratio) + "x (" + of + u + "), " + (t.chg == 2 ? "flipped" : t.chg == 1 ? "widening" : t.chg == -1 ? "narrowing" : "steady") + ".";
}

// ---- the Price Wave event line -------------------------------------------------------------------------------------------------
struct PW { int dir = 0; double dr = 0, vx = 0, origin = 0, ext = 0, close = 0; bool live = false; long long t = 0; };   // close = the close that judged it (its confirming bar; the newest close for the last wave); t = its pivot bar END, local seconds
struct Lv { std::string name; double px = 0; };
struct Ev { int kind = 0, side = 0; std::string text; };   // kind 0 none, 1 BREAK (on the coloured bar), 2 level, 3 shortening, 4 near

inline int digits(double tick) { int d = 0; double t = tick; while (d < 6 && std::fabs(t - std::round(t)) > 1e-9) { t *= 10; ++d; } return d; }
inline std::string px(double v, double tick) { char b[40]; std::snprintf(b, sizeof b, "%.*f", digits(tick), v); return b; }
inline long ticksOf(double a, double tick) { return tick > 0 ? std::lround(std::fabs(a) / tick) : 0; }
inline std::string clock12(long long t) {
    long long d = t / 86400; if (t < 0 && t % 86400) --d; const int mn = (int)((t - d * 86400) / 60); int h = mn / 60; const int m = mn % 60; const bool pm = h >= 12; h %= 12; if (h == 0) h = 12;
    char b[24]; std::snprintf(b, sizeof b, "%d:%02d %s", h, m, pm ? "PM" : "AM"); return b;
}
struct LS { int st = 0; const Lv* lv = nullptr; double over = 0; };   // st 1 near, 2 testing, 3 swept (through, closed back), 4 broke (closed beyond)
inline LS levelOf(const PW& w, const std::vector<Lv>& L, double unit) {
    LS b; if (!(unit > 0) || w.dir == 0) return b;
    const double z = ZONE_X * unit, nr = NEAR_X * unit; int br = 0; double bd = 1e300;
    for (const Lv& l : L) {
        if (!std::isfinite(l.px) || (l.px - w.origin) * w.dir < z) continue;   // the level is ahead of where the wave began
        const double over = (w.ext - l.px) * w.dir; int st = 0;
        if (over > 0) st = (w.close - l.px) * w.dir > 0 ? 4 : 3; else if (-over <= z) st = 2; else if (-over <= nr) st = 1; else continue;
        const int rk = st >= 3 ? 3 : st; const double d = std::fabs(over);
        if (rk > br || (rk == br && d < bd)) { br = rk; bd = d; b.st = st; b.lv = &l; b.over = over; } }
    return b;
}
inline bool isBreak(const std::vector<PW>& w, size_t i, const std::vector<Lv>& L, double unit, const Lv*& through) {
    through = nullptr; const PW& a = w[i];
    if (!(a.dr >= BRK_DR - 1e-9) || !(a.vx >= BRK_VX - 1e-9)) return false;
    const LS s = levelOf(a, L, unit); if (s.st == 4) { through = s.lv; return true; }
    return i >= 2 && w[i - 2].dir == a.dir && (a.ext - w[i - 2].ext) * a.dir > 0;   // it took out the previous swing
}
// (1.1.0) the thrust of a side, high to high (low to low): what each of its last three pushes ADDED beyond the swing extreme before it,
// oldest first. A wave in progress counts once it is beyond the extreme before it. shorter = every push made a new extreme and each
// added at most SHORT_X of what the one before added. vx = the volume the last push took (x normal for the time of day; 0 = unknown).
struct Thrust { bool ok = false, shorter = false; double g[3] = { 0, 0, 0 }; double vx = 0; const PW* last = nullptr; };
inline Thrust thrustOf(const std::vector<PW>& w, int dir) {
    Thrust t; std::vector<const PW*> v;
    for (size_t k = w.size(); k-- > 0 && v.size() < 5;) if (w[k].dir == dir) v.push_back(&w[k]);   // newest first
    if (v.size() >= 2 && v[0]->live && (v[0]->ext - v[1]->ext) * dir <= 0) v.erase(v.begin());      // not a push yet
    if (v.size() < 4) return t;
    t.g[2] = (v[0]->ext - v[1]->ext) * dir; t.g[1] = (v[1]->ext - v[2]->ext) * dir; t.g[0] = (v[2]->ext - v[3]->ext) * dir;
    t.ok = true; t.vx = v[0]->vx; t.last = v[0];
    t.shorter = t.g[0] > 0 && t.g[1] > 0 && t.g[2] > 0 && t.g[1] <= SHORT_X * t.g[0] && t.g[2] <= SHORT_X * t.g[1];
    return t;
}
inline std::string thrustText(const Thrust& t, int dir, double tick, const LS& s) {
    std::string out = s.st >= 1 && s.st <= 2 && s.lv ? "Shortening into " + s.lv->name + " " + px(s.lv->px, tick) + ": " : std::string("Shortening: ");
    char b[96]; const char sg = dir > 0 ? '+' : '-';
    std::snprintf(b, sizeof b, "%s %c%ld, %c%ld, %c%ld", dir > 0 ? "highs" : "lows", sg, ticksOf(t.g[0], tick), sg, ticksOf(t.g[1], tick), sg, ticksOf(t.g[2], tick)); out += b;
    if (t.vx > 0) { out += "; push " + num1(t.vx) + "x"; if (t.vx >= BRK_VX - 1e-9) out += " - effort, little reward"; else if (t.vx < NO_EFFORT_VX) out += " - no effort"; }
    return out + ".";
}
// w: oldest first, the wave in progress last; L: the key levels known now; unit: a normal wave's size in price; tick: the market's tick
inline Ev eventOf(const std::vector<PW>& w, const std::vector<Lv>& L, double unit, double tick) {
    Ev e; const size_t n = w.size(); if (n == 0) return e;
    for (size_t back = 0; back < 3 && back < n; ++back) {   // 1. a break, until half of it is retraced
        const size_t i = n - 1 - back; const Lv* th = nullptr; if (!isBreak(w, i, L, unit, th)) continue;
        const PW& a = w[i]; const double size = std::fabs(a.ext - a.origin); double ret = 0;
        for (size_t j = i + 1; j < n; ++j) if (w[j].dir != a.dir) ret = std::max(ret, (a.ext - w[j].ext) * a.dir);
        if (size > 0 && ret > 0.5 * size) continue;
        e.kind = 1; e.side = a.dir;
        e.text = std::string("BREAK  ") + (a.dir > 0 ? "demand: up " : "supply: down ") + num1(a.dr) +
                 (th ? " through " + th->name + " " + px(th->px, tick) : std::string(a.dir > 0 ? ", new high" : ", new low") + (a.live ? "" : " " + clock12(a.t))) + ".";
        return e; }
    const PW& a = w[n - 1];
    if (n >= 2 && w[n - 2].dir == -a.dir) {   // 2. the wave before broke a level and this one came back to it
        const PW& p = w[n - 2]; const LS s = levelOf(p, L, unit);
        if (s.st == 4 && s.lv) { const double d = (a.ext - s.lv->px) * p.dir;
            if (d < 0 && (a.close - s.lv->px) * p.dir < 0) { e.kind = 2; e.side = a.dir; e.text = "Failed break of " + s.lv->name + " " + px(s.lv->px, tick) + "."; return e; }
            if (d <= ZONE_X * unit) { e.kind = 2; e.side = p.dir; e.text = "Retest of " + s.lv->name + " " + px(s.lv->px, tick) + ": holding."; return e; } } }
    const LS s = levelOf(a, L, unit);
    const std::string way = a.dir > 0 ? "up " : "down ";
    if (s.st == 3) { e.kind = 2; e.side = -a.dir;
        e.text = "Swept " + s.lv->name + " " + px(s.lv->px, tick) + " by " + std::to_string(ticksOf(s.over, tick)) + " ticks, closed back " + (a.dir > 0 ? "below." : "above."); return e; }
    if (s.st == 4) { e.kind = 2; e.side = a.dir; e.text = std::string("Broke ") + (a.dir > 0 ? "above " : "below ") + s.lv->name + " " + px(s.lv->px, tick) + ": " + way + num1(a.dr) + "."; return e; }
    for (int pass = 0; pass < 2; ++pass) {   // the side of the newest wave first, then the side it is pulling back against
        const int d = pass == 0 ? a.dir : -a.dir; const Thrust t = thrustOf(w, d);
        if (t.ok && t.shorter) { e.kind = 3; e.side = -d; e.text = thrustText(t, d, tick, t.last ? levelOf(*t.last, L, unit) : LS()); return e; } }
    if (s.st == 2) { e.kind = 2; e.side = 0; e.text = "Testing " + s.lv->name + " " + px(s.lv->px, tick) + "."; return e; }
    if (s.st == 1) { e.kind = 4; e.side = 0; e.text = "Near " + s.lv->name + " " + px(s.lv->px, tick) + " (" + std::to_string(ticksOf(s.over, tick)) + " ticks)."; return e; }
    return e;
}

// ---- Wave Volume ---------------------------------------------------------------------------------------------------------------
// line 1: this wave against the one before it ("Up wave 3.8x, count 7 = 1.0x the down wave."; a third or less = his light pullback)
inline std::string waveLine(int dir, double vx, int cnt, bool cntCap, int capN, bool live, double vol, double prevVol) {
    if (dir == 0 || !(vx > 0)) return std::string();
    std::string t = std::string(dir > 0 ? "Up wave " : "Down wave ") + num1(vx) + "x";
    if (cnt > 0) t += ", count " + (cntCap ? std::to_string(capN) + "+" : std::to_string(cnt));
    if (prevVol > 0 && vol > 0) { const double sh = vol / prevVol; char b[48]; std::snprintf(b, sizeof b, " = %.*fx the %s wave", sh < 0.95 ? 2 : 1, sh, dir > 0 ? "down" : "up"); t += b;
        if (sh <= LIGHT_PB + 1e-9) t += " (0.33) - light"; }
    return t + (live ? " so far." : ".");
}
inline const char* grade(double x) { return x >= 4.0 ? "Huge" : x >= 2.5 ? "Big" : x >= 1.5 ? "Strong" : x >= 1.0 ? "Moderate" : "Light"; }
// the order-flow line of one wave: maxX = the biggest stop burst on the wave's own side inside it (x normal), n = candles with a burst of
// BURST_MIN+, run = a run at a named level ("" = none), cmx = a climax wave, covered = the journal has the wave's candles
inline std::string flowLine(int dir, bool live, double maxX, int n, const std::string& run, bool cmx, bool covered) {
    const bool burst = covered && maxX >= BURST_MIN; if (!burst && !cmx && run.empty()) return std::string();
    std::string t = std::string(live ? "This " : "Last ") + (dir > 0 ? "up wave: " : "down wave: "); bool any = false;
    if (burst) { t += std::string("stops ") + grade(maxX) + " " + num1(maxX) + "x" + (n > 1 ? " (" + std::to_string(n) + " bursts)" : ""); any = true; }
    if (!run.empty()) { t += std::string(any ? ", " : "") + "run at " + run; any = true; }
    if (cmx) t += std::string(any ? ", " : "") + "climax";
    return t + ".";
}
// a line cut to the room it has (never past the pane's edge)
template <class TW> inline std::string fit(std::string s, int room, TW textW) {
    if (room <= 0) return std::string();
    if (textW(s) <= room) return s;
    while (!s.empty() && textW(s + "...") > room) s.pop_back();
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s.empty() ? s : s + "...";
}

}   // namespace wvs
