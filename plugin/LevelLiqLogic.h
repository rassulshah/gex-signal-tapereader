// LevelLiqLogic.h 1.0.0 (2026-12-10) -- the LIQUIDITY PROFILE's level strip (lsLiqProfile 1.2.0): big resting orders at and around the key
// levels, between the Options Profile (Opt Vol) and the Levels profile (Key Levels), each node tied to its level by a connector, plus a 2-line read.
// Rassul 2026-12-10: 05:35 "i want to see the purple nodes associated with the levels ... liquidity that can be stops and possibly identify
// significant reactions at levels or even become hod lod", 05:47 2.0x away from levels / 1.5x at the level's own box, 05:49 node states (filled /
// refilled / broken / pulled), 05:51 "this shouldnt impact the pullback or target liquiddity", 05:52 "move it to the center between the keylevels
// and the options profile", 05:53-05:57 narrow strip, state word first, offer labels on top / bid labels below, a subtle connector to its level,
// 06:00-06:02 a read below the header like Opt Vol (ALO / AHI / LLO / LHI, Abs / Def), 06:07 "this really should be called the liquidity profile",
// 06:10 "ensure that the profiles have understanding of each other" (ProfileBoard.h). Mockup claude.ai/artifact/8Nt2yF84jQic43eKruhfRc v0.14.
// The orders come from lqp::Tracker (the same big-order tracker as the Rly pullback / target boxes - one order-book reader per chart, nothing
// counted twice, the Rly boxes untouched). SDK-free; tests_lvq/t_lvq.cpp.
//   node       = the big orders of one side in one price box (round prices, BOX ticks per market) over the last WIN_S (1 h), as lot-seconds;
//                ratio = the box / the average box of its side within SPAN boxes of price
//   shown      = ratio >= SHOW_X (2.0x), or >= LEVEL_X (1.5x) for a box tied to a key level (the level's box and the REACH boxes beyond it:
//                offers at / above a level, bids at / below it)
//   states     = pulled (big orders cancelled in the last 10 min >= what still rests), filled (big orders traded in the last 30 min, none left,
//                price not through it - kept hollow for the session as the retest line), refilled (traded and new big orders rest again),
//                new (what rests started in the last 15 min), broken (filled and then traded through by a box: removed, its level tagged broken)
//   read       = the nearest level above price and below it, the verdict from its own nodes: runs (pulled), Abs (filled, price turned), Def
//                (refilled), stall (offers resting above), hold (bids resting below), broken, no liq; "?" until the nightly proves the word for
//                the market (LRA-LevelLiq-<MKT>.csv PROVEN).
#pragma once
#include "LiqProfileLogic.h"
#include "ProfileBoard.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace lvq {

static const char* const VERSION = "1.3.0";   // 1.3.0 (Rassul 2026-12-17 05:16 CT "are you looking for iqudity the way you look for it now for levels liquidity", answer "Column's way + 0.2 ADR"): Result.all = every node in the span (not only the shown ones) for the column's LRA_LQB_ post to lsSessionCandles; nothing else changed
// was static const char* const VERSION = "1.2.1";   // 1.2.1 (review L2): pulled lots net out only the lots that came back
// was static const char* const VERSION = "1.2.0";   // 1.2.0 (2026-12-10 independent review): refilled = orders that arrived after the last fill; a fill beats a pull only with as many lots; a pull before the newest arrival does not count; a reclaimed level is no longer "broken"; reloaded-unheard orders and followed remainders are not resting liquidity
// was static const char* const VERSION = "1.1.1";   // 1.1.1: a kept (older) filled node keeps its lots
// was static const char* const VERSION = "1.1.0";   // 1.1.0 (2026-12-10): Group.filled (lots) for the strip label and the Levels Read
// was static const char* const VERSION = "1.0.0";
enum St { RESTING = 0, PULLED = 1, FILLED = 2, REFILLED = 3, NEWN = 4, BROKEN = 5 };
inline const char* stWord(int s) { static const char* const W[] = { "", "pulled", "filled", "refilled", "new", "broken" }; return (s >= 0 && s <= 5) ? W[s] : ""; }
enum Verdict { V_NONE = 0, V_RUNS, V_ABS, V_DEF, V_STALL, V_HOLD, V_BROKEN };
inline const char* vWord(int v) { static const char* const W[] = { "no liq", "runs", "Abs", "Def", "stall", "hold", "broken" }; return (v >= 0 && v <= 6) ? W[v] : ""; }

struct Params {
    double showX = 2.0, levelX = 1.5;
    long long winS = 3600, pullS = 600, fillS = 1800, newS = 900;
    int reach = 3, span = 60, boxTicks = 4;   // (review) kept at 3: the approved mockup ties the 6E 1.0796 bids (3 boxes under ALO) to ALO
    bool proven[7] = { false, false, false, false, false, false, false };   // by Verdict: the word drawn without "?"
};
// the box per market in ticks (round prices): ES 1 pt, NQ 5 pts, CL 5 c, GC $1, HG 0.005, NG 0.005, 6E 0.0002 (the mockup's boxes)
inline int boxTicksFor(const std::string& mkt) {
    if (mkt == "ES" || mkt == "MES") return 4;
    if (mkt == "NQ" || mkt == "MNQ") return 20;
    if (mkt == "CL" || mkt == "MCL") return 5;
    if (mkt == "GC" || mkt == "MGC") return 10;
    if (mkt == "HG") return 10;
    if (mkt == "NG") return 5;
    if (mkt == "EU" || mkt == "6E" || mkt == "M6E") return 4;
    return 4;
}
// short level names for the narrow read (Rassul 06:02 "abbreviate AsiaLo to ALO etc.. same for london")
inline std::string shortName(const std::string& n) {
    std::string a = n.substr(0, n.find_first_of("/+ ,"));
    if (a == "AsiaLO") return "ALO";
    if (a == "AsiaHI") return "AHI";
    if (a == "LonLO") return "LLO";
    if (a == "LonHI") return "LHI";
    return a;
}

struct Node { int side = 0; long long box = 0; double lo = 0, hi = 0, lotSec = 0, ratio = 0; long long live = 0, pulled = 0, filled = 0, fresh = 0;
              long long lastFill = 0, newest = 0, afterFill = 0, firstPull = 0, reArr = 0;   // (1.4.0 review L2) the first pull's time, lots that arrived after it   // (1.2.0) the last fill's time, the newest live order's arrival, lots that arrived after the last fill
              int st = RESTING; int lvl = -1; bool shown = false, kept = false; };
struct Group { int side = 0, st = RESTING, lvl = -1; double lo = 0, hi = 0, ratio = 0; bool top = false; long long filled = 0; };   // (1.3.0) filled = lots traded against its nodes (last 30 min)
struct Kept { int side = 0; long long box = 0; double ratio = 0; long long t = 0; int lvl = -1; long long filled = 0; };   // (1.1.1) filled = the most lots seen filled there
struct Memory {                                   // per chart, for the session: the filled nodes (the retest lines) and the broken levels
    long long session = -1; std::map<std::pair<int, long long>, Kept> filled; std::map<std::string, long long> broken;
    void reset(long long s) { session = s; filled.clear(); broken.clear(); }
};
struct Result {
    bool ok = false; double bs = 0; std::vector<Node> nodes; std::vector<Group> groups; std::vector<pfb::Level> levels;
    std::vector<Node> all; long long t = 0;   // (1.3.0) every node in the span with its live ratio / pulled / filled / state (shown or not; offers then bids, price low to high); t = the build time (chart s)
    int lvlAbove = -1, lvlBelow = -1, vAbove = V_NONE, vBelow = V_NONE; std::string read[2]; bool readOk[2] = { false, false };
};

// the level a node is tied to: the nearest key level whose box is the node's box or up to `reach` boxes BEYOND it (offers at / above, bids at / below)
inline int levelOf(const std::vector<pfb::Level>& L, int side, long long box, double bs, int reach) {
    int best = -1; long long bd = reach + 1;
    for (size_t i = 0; i < L.size(); ++i) { const long long lb = (long long)std::floor(L[i].px / bs + 1e-9), d = side == 0 ? box - lb : lb - box;   // side 0 = offers (lqp)
        if (d >= 0 && d <= reach && d < bd) { bd = d; best = (int)i; } }
    return best;
}

inline Result build(const lqp::Tracker& T, const std::vector<pfb::Level>& levels, double last, double tick, long long now, long long session,
                    const Params& P, Memory& M) {
    Result R; if (!(tick > 0) || !std::isfinite(last) || last <= 0 || now <= 0 || P.boxTicks < 1) return R;
    if (M.session != session) M.reset(session);
    const double bs = tick * P.boxTicks; R.bs = bs; R.levels = levels; R.t = now;
    const long long lastBox = (long long)std::floor(last / bs + 1e-9), w0 = now - P.winS;
    std::map<std::pair<int, long long>, Node> N;
    auto nodeAt = [&](int side, double px) -> Node* { const long long b = (long long)std::floor(px / bs + 1e-9);
        if (b < lastBox - P.span || b > lastBox + P.span) return nullptr;
        Node& x = N[std::make_pair(side, b)]; x.side = side; x.box = b; x.lo = (double)b * bs; x.hi = x.lo + bs; return &x; };
    auto from = std::lower_bound(T.segs.begin(), T.segs.end(), w0, [](const lqp::Seg& s, long long w) { return s.t1 < w; });
    for (auto it = from; it != T.segs.end(); ++it) { const lqp::Seg& s = *it;
        const long long x0 = std::max(std::max(s.t0, s.since + T.minRest), w0), x1 = std::min(s.t1, now); if (x1 <= x0) continue;
        if (Node* x = nodeAt(s.side, s.px)) x->lotSec += (double)s.size * (double)(x1 - x0); }
    for (auto it = T.fills.rbegin(); it != T.fills.rend() && it->t >= now - P.fillS; ++it) if (it->t <= now) { if (Node* x = nodeAt(it->side, it->px)) { x->filled += it->lots; x->lastFill = std::max(x->lastFill, it->t); } }
    for (const auto& kv : T.live) { const lqp::Open& o = kv.second; if (!o.conf || o.remnant) continue; Node* x = nodeAt(o.side, o.px); if (!x) continue;   // (1.2.0 LiqProfile 1.4.0) not reloaded-unheard / followed remainders
        const long long x0 = std::max(std::max(o.t0, o.since + T.minRest), w0); if (now > x0) x->lotSec += (double)o.size * (double)(now - x0);
        x->live += o.size; if (o.since >= now - P.newS) x->fresh += o.size;
        x->newest = std::max(x->newest, o.since); if (x->lastFill > 0 && o.since > x->lastFill) x->afterFill += o.size; }
    // (1.2.0, review M8) an order moved out of the box and back is not "pulled"; (1.4.0 review L2) only the lots that came back are netted out
    // (was: every pull before the newest arrival dropped - a 500-lot wall pulled then one new 25-lot order read "not pulled")
    for (auto it = T.pulls.rbegin(); it != T.pulls.rend() && it->t >= now - P.pullS; ++it) if (it->t <= now) { if (Node* x = nodeAt(it->side, it->px)) { x->pulled += it->lots; x->firstPull = x->firstPull ? std::min(x->firstPull, it->t) : it->t; } }
    for (const auto& kv : T.live) { const lqp::Open& o = kv.second; if (!o.conf || o.remnant) continue; Node* x = nodeAt(o.side, o.px); if (x && x->firstPull && o.since > x->firstPull) x->reArr += o.size; }
    for (auto& kv : N) { Node& x = kv.second; x.pulled = std::max(0LL, x.pulled - x.reArr); }
    // ratios per side: the box / the average box of that side that holds any big orders in the window
    double sum[2] = { 0, 0 }; int cnt[2] = { 0, 0 };
    for (const auto& kv : N) if (kv.second.lotSec > 0) { sum[kv.second.side] += kv.second.lotSec; ++cnt[kv.second.side]; }
    for (auto& kv : N) { Node& x = kv.second; const double avg = cnt[x.side] ? sum[x.side] / cnt[x.side] : 0;
        x.ratio = avg > 0 ? x.lotSec / avg : 0; x.lvl = levelOf(levels, x.side, x.box, bs, P.reach);
        const bool through = x.side == 0 ? last >= x.hi + bs : last < x.lo - bs;   // offers: price a box above them; bids: a box below
        // (1.2.0, review M6 / M7) refilled = big orders that ARRIVED after the last fill (not the ones there all along); a fill wins over a pull
        // only when as many lots were filled as pulled
        const long long refill = x.lastFill > 0 ? x.afterFill : 0;
        if (x.filled > 0 && x.filled >= x.pulled) x.st = refill >= T.big ? REFILLED : through ? BROKEN : FILLED;
        else if (x.pulled > 0 && x.pulled >= x.live) x.st = PULLED;
        else if (x.filled > 0) x.st = refill >= T.big ? REFILLED : through ? BROKEN : FILLED;
        else if (x.live >= T.big && x.fresh * 10 >= x.live * 8 && x.ratio >= P.showX) x.st = NEWN;
        else x.st = RESTING;
        if (x.st == BROKEN && x.lvl >= 0 && x.ratio >= P.levelX) M.broken[levels[(size_t)x.lvl].name] = now; }   // (review) filled and traded through between two builds
    // (1.3.0) every node of the span with its LIVE values (last-hour ratio, 10-min pulled, 30-min filled, state) - taken before the session
    // memory below lifts a kept node's ratio / filled (review M1: the Session Candles read wants the last hour, not a fill hours old)
    R.all.reserve(N.size()); for (const auto& kv : N) R.all.push_back(kv.second);
    // the session memory: a filled node stays (hollow, its ratio when it was filled) until price trades a box through it
    for (auto& kv : N) { Node& x = kv.second; if (x.st == FILLED && x.ratio >= (x.lvl >= 0 ? P.levelX : P.showX)) { Kept k; k.side = x.side; k.box = x.box; k.ratio = x.ratio; k.t = now; k.lvl = x.lvl;
        auto o = M.filled.find(kv.first); k.filled = std::max(x.filled, o != M.filled.end() ? o->second.filled : 0LL); M.filled[kv.first] = k; } }
    for (auto it = M.filled.begin(); it != M.filled.end();) { const Kept& k = it->second; const double lo = (double)k.box * bs, hi = lo + bs;
        const bool through = k.side == 0 ? last >= hi + bs : last < lo - bs;
        if (through) { const int li = levelOf(levels, k.side, k.box, bs, P.reach); if (li >= 0) M.broken[levels[(size_t)li].name] = now;
            auto n = N.find(it->first); if (n != N.end()) n->second.st = BROKEN; it = M.filled.erase(it); continue; }
        auto n = N.find(it->first);
        if (n == N.end()) { if (k.box >= lastBox - P.span && k.box <= lastBox + P.span) { Node x; x.side = k.side; x.box = k.box; x.lo = lo; x.hi = hi; x.ratio = k.ratio; x.filled = k.filled; x.st = FILLED; x.kept = true;
                x.lvl = levelOf(levels, k.side, k.box, bs, P.reach); N[it->first] = x; } }
        else if (n->second.st == RESTING || n->second.st == PULLED || n->second.st == FILLED) { n->second.st = FILLED; n->second.ratio = std::max(n->second.ratio, k.ratio); n->second.filled = std::max(n->second.filled, k.filled); n->second.kept = true; }
        ++it; }
    // shown: 2.0x, 1.5x at a level; a broken node never
    for (auto& kv : N) { Node& x = kv.second; x.shown = x.st != BROKEN && x.ratio >= (x.lvl >= 0 ? P.levelX : P.showX); if (x.shown) R.nodes.push_back(x); }
    // groups: neighbouring boxes of one side, one state and one level merged (one label each), price high to low
    std::sort(R.nodes.begin(), R.nodes.end(), [](const Node& a, const Node& b) { return a.lo > b.lo || (a.lo == b.lo && a.side < b.side); });
    for (const Node& x : R.nodes) {
        if (!R.groups.empty()) { Group& g = R.groups.back();
            if (g.side == x.side && g.st == x.st && g.lvl == x.lvl && std::fabs(g.lo - x.hi) < bs * 0.01) { g.lo = x.lo; g.ratio = std::max(g.ratio, x.ratio); g.filled += x.filled; continue; } }
        Group g; g.side = x.side; g.st = x.st; g.lvl = x.lvl; g.lo = x.lo; g.hi = x.hi; g.ratio = x.ratio; g.filled = x.filled; R.groups.push_back(g); }
    { double best = 0; size_t bi = R.groups.size();
      for (size_t i = 0; i < R.groups.size(); ++i) if (R.groups[i].st != PULLED && R.groups[i].ratio > best) { best = R.groups[i].ratio; bi = i; }
      if (bi < R.groups.size()) R.groups[bi].top = true; }
    // the read: the nearest level above price and below it
    for (size_t i = 0; i < levels.size(); ++i) { const double px = levels[i].px;
        if (px > last && (R.lvlAbove < 0 || px < levels[(size_t)R.lvlAbove].px)) R.lvlAbove = (int)i;
        if (px <= last && (R.lvlBelow < 0 || px > levels[(size_t)R.lvlBelow].px)) R.lvlBelow = (int)i; }
    auto verdict = [&](int li, bool above) -> int {
        if (li < 0) return V_NONE;
        if (M.broken.count(levels[(size_t)li].name)) {   // (1.2.0, review L4) reclaimed: new orders (or a refill) at the level again clear "broken"
            const long long lb0 = (long long)std::floor(levels[(size_t)li].px / bs + 1e-9); bool back = false;
            for (const Group& g : R.groups) if (g.lvl == li && g.side == (above ? 0 : 1) && (g.st == NEWN || g.st == REFILLED) && (long long)std::floor((g.lo + g.hi) / 2 / bs) >= lb0 - P.reach - 1 && (long long)std::floor((g.lo + g.hi) / 2 / bs) <= lb0 + P.reach + 1) back = true;
            if (back) M.broken.erase(levels[(size_t)li].name); else return V_BROKEN; }
        const int want = above ? 0 : 1; int best = -1;   // priority: filled > pulled > refilled > resting / new
        static const int PR[] = { 1, 3, 4, 2, 1, 0 };
        const long long lb = (long long)std::floor(levels[(size_t)li].px / bs + 1e-9);   // (review) two levels in one box share its nodes
        for (const Group& g : R.groups) if (g.lvl >= 0 && (size_t)g.lvl < levels.size() && (g.lvl == li || (long long)std::floor(levels[(size_t)g.lvl].px / bs + 1e-9) == lb) && g.side == want && (best < 0 || PR[g.st] > PR[best])) best = g.st;
        if (best < 0) return V_NONE;
        if (best == FILLED) return V_ABS;
        if (best == PULLED) return V_RUNS;
        if (best == REFILLED) return V_DEF;
        return above ? V_STALL : V_HOLD; };
    R.vAbove = verdict(R.lvlAbove, true); R.vBelow = verdict(R.lvlBelow, false);
    for (int k = 0; k < 2; ++k) { const int li = k == 0 ? R.lvlAbove : R.lvlBelow, v = k == 0 ? R.vAbove : R.vBelow; if (li < 0) continue;
        R.readOk[k] = true; R.read[k] = shortName(levels[(size_t)li].name) + " \xB7 " + vWord(v) + ((v == V_NONE || v == V_BROKEN || P.proven[v]) ? "" : "?"); }
    R.ok = true; return R;
}

// what this profile publishes for the other two (ProfileBoard.h LRA_PFQ_)
inline std::vector<pfb::Liq> board(const Result& R) {
    std::vector<pfb::Liq> v;
    for (const Group& g : R.groups) { pfb::Liq q; q.side = g.side == 0 ? 'A' : 'B'; q.lo = g.lo; q.hi = g.hi; q.ratio = g.ratio; q.state = g.st == RESTING ? "rest" : stWord(g.st); q.filled = g.filled;
        q.level = (g.lvl >= 0 && (size_t)g.lvl < R.levels.size()) ? R.levels[(size_t)g.lvl].name : std::string(); v.push_back(q); }
    return v;
}

// LRA-LevelLiq-<MKT>.csv from the nightly: VERSION|1, MARKET|<m>, SHOW_X|2.0, LEVEL_X|1.5, PROVEN|runs,Abs ... (strict; garbled = defaults + why)
inline bool parseParams(const std::string& txt, const std::string& mkt, Params& P, std::string& why) {
    Params Q = P; bool ver = false, mk = false; size_t a = 0;
    while (a < txt.size()) { size_t e = txt.find('\n', a); if (e == std::string::npos) e = txt.size(); std::string l = txt.substr(a, e - a); a = e + 1;
        while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back();
        if (l.empty() || l[0] == '#') continue;
        const size_t b = l.find('|'); if (b == std::string::npos) { why = "garbled line"; return false; }
        const std::string k = l.substr(0, b), v = l.substr(b + 1); double d = 0;
        if (k == "VERSION") { ver = v == "1"; if (!ver) { why = "unknown VERSION"; return false; } }
        else if (k == "MARKET") { mk = v == mkt; if (!mk) { why = "file is for " + v; return false; } }
        else if (k == "SHOW_X") { if (!pfb::toD(v, d) || d < 1.0 || d > 5.0) { why = "bad SHOW_X"; return false; } Q.showX = d; }
        else if (k == "LEVEL_X") { if (!pfb::toD(v, d) || d < 1.0 || d > 5.0) { why = "bad LEVEL_X"; return false; } Q.levelX = d; }
        else if (k == "PROVEN") { for (int i = 0; i < 7; ++i) Q.proven[i] = false;
            for (const std::string& w : pfb::split(v, ',')) for (int i = 1; i <= 5; ++i) if (w == vWord(i)) Q.proven[i] = true; } }
    if (!ver || !mk) { why = "no VERSION / MARKET"; return false; }
    Q.levelX = std::min(Q.levelX, Q.showX); P = Q; why = "nightly params"; return true;
}

}  // namespace lvq
