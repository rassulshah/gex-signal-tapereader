// LiqProfileLogic.h 1.0.0 (2026-12-09 18:40 CT) -- lsLiqProfile, the Rly LIQUIDITY PROFILE. Everything except the SDK calls.
// Rassul 2026-12-09: "create a mockup of a liquidity profile that profiles the Rly, the idea is to use it to confirm if liquidity is still
// there. meaning block profile shows where the volume was and the liquidity will show if the buyers are still there and will have a Lpoc";
// "use the biggest bid" (big resting orders, not all liquidity); "i want a similr look to the block profile in terms of a ratio"; "now the
// other rules like 38% retracement"; "remove the liquidity above 38% retracement"; "move the proviel unter the rly high"; "remove the
// liquidity less than 1.5"; "draw a slight gray line from the rly(cob) to its origin" ... "directly under the rly high pivot"; "the purple can
// be transparent"; "connect it to the line"; "get rid of the lpoc line"; 18:40 "build"; 19:04 "double thcek ... independent review .. then
// build". Mockup: liq-markets.html v10 (18 examples). Independent review 19:10 CT: 14 findings, all fixed before the first install (below).
//
// WHAT it shows, for every Block Profile drawing on the chart (lsBlockProfile's file lsFlexLevels\BlockProfile\<MKT>-<spb>.txt, point 1 =
// the origin, point 2 = the Rly high / Cob low):
//   - the SAME 12 boxes as the Block Profile (point 1 -> point 2), only those from the origin up to the box holding the 38.2% retracement
//     (boxes 0..7);
//   - per box: the BIG RESTING orders on the defending side (a Rly = bids, a Cob down = offers) during the pullback, from the later of the two
//     points' candle ENDs to now (frozen once a later candle trades through the origin): lots x seconds of every big order, counted from the
//     moment it had rested >= 30 s at its price (a fill or a size change never restarts that clock - review #1: the bid being hit is the one
//     that defends), divided by the zone's average box = the RATIO (2.7x);
//   - only boxes at >= 1.5x are drawn (faded violet, behind the candles, hanging right off a grey line under point 2's candle);
//   - LPoc = the first box at >= 1.5x counting from the origin: a gold outline (no line).
// BIG = one order of >= BIG_LOTS lots (per market, from the MBO size percentiles of 2026-12-07: ES 25, NQ 5, CL 10, GC 10, HG 5, 6E 20,
// NG 10), overridable by the nightly in lsFlexLevels\LRA-LiqProfile-<MKT>.csv. Only an ORDER-BY-ORDER feed can tell one 25-lot order from
// 25 one-lots, time each order and see it filled or pulled - so the data exists only from the moment the indicator is on a chart; every big
// order is recorded to lsFlexLevels\LiqProfile\<root>-<contract>-<spb>-<yyyymmdd>.csv so a restart keeps it (open orders included, review #2).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace lqp {

static const char* const VERSION = "1.3.5";   // 1.3.5 (10:54 Rassul "why does it say pulled .. didn't it break ? didnt they take the liquidity"): a big order price traded through with no FILL / DEL heard counts as FILLED there (it cannot have rested through the trade); the host's held -> broken re-check counts the lots taken during the break
// was static const char* const VERSION = "1.3.4";   // 1.3.4: the host draws the boxes see-through
// was static const char* const VERSION = "1.3.3";   // 1.3.3: a fill on the line between two boxes counts once (half-open boxes, as boxOf)
// was static const char* const VERSION = "1.3.2";   // 1.3.2: host latch fixes (re-check review)
// was static const char* const VERSION = "1.3.1";   // 1.3.1: trace label "A 2.6x 410 F"
// was static const char* const VERSION = "1.3.0";   // 1.3.0 (2026-12-10 09:2x Rassul "when price goes throught liquidity it just disappears , there should be some trace ... use a letter", "keep it faded , transparent", "not take up space to the right ... going left", "mention how many contracts"): judge() - the trace letter A / H / B / P and the lots filled at the touch
// was static const char* const VERSION = "1.2.3";   // 1.2.3: one key level per target box (bestKey)
// was static const char* const VERSION = "1.2.2";   // 1.2.2: the host shares the current wave (LRA_PFP_)
// was static const char* const VERSION = "1.2.1";   // 1.2.1 (2026-12-10 Rassul "there is no pullback , target or levels liquidity .. fix it"): the host also profiles Price Wave's latest Rly / Cob
// was static const char* const VERSION = "1.2.0";   // 1.2.0 (2026-12-10): the Tracker also keeps the recent PULLS of big orders (memory only) for the level strip (LevelLiqLogic.h)
// was static const char* const VERSION = "1.1.0";   // 1.1.0 (2026-12-09 22:31-22:37 CT, Rassul "draw the purple boxes above the rly or cob for targetting upto 1.68 extention", "not dashes and extra lines", "keep the extention amount and any key level sweep in the purple node", "build"): TARGET boxes beyond point 2 - the big resting orders on the TARGET side (offers above a Rly high, bids below a Cob low) out to the 1.68 extension, ratio vs the average target box, 1.5x+ shown, the biggest outlined gold, inside: the box's extension (1.21) and any key level in it
// was static const char* const VERSION = "1.0.0";
enum Act { NEW = 0, MOD = 1, DEL = 2, FILL = 3 };
static const int BOXES = 12;
static const int ZONE_TOP = 7;              // the box holding the 38.2% retracement: floor(0.618 x 12)
static const double SHOW_X = 1.5;           // boxes drawn at >= 1.5x the zone's average box; the LPoc = the first from the origin
static const long long MIN_REST_S = 30;     // a big order counts once it rested this long at its price
static const long long MAX_AGE_S = 8 * 3600;   // (review #3) an order not heard of for 8 h is dropped (a missed DEL)
static const size_t LIVE_CAP = 20000;       // big orders tracked at once (the oldest evicted past it - review #10)
static const size_t SEG_CAP = 200000;       // closed big-order pieces kept (about a week of big orders)
static const size_t PULL_CAP = 20000;      // (1.2.0) recent pulls kept (the level strip looks back 10 min)
static const long long REOPEN_S = 1800;     // (review #2) open orders saved at an unload are taken back only if saved <= 30 min ago

inline long long bigLotsFor(const std::string& mkt) {
    if (mkt == "ES") return 25;
    if (mkt == "NQ") return 5;
    if (mkt == "CL") return 10;
    if (mkt == "GC") return 10;
    if (mkt == "HG") return 5;
    if (mkt == "EU") return 20;
    if (mkt == "NG") return 10;
    return 10;
}

struct Ev { int action = -1; int side = -1; double px = 0; long long size = 0; long long id = 0; long long t = 0; };   // side 1 bid, 0 offer; t local sec
// a piece of a big order's life at ONE price and ONE size: t0..t1, the order resting at that price since `since` (counts from since + 30 s)
struct Seg { long long t0 = 0, t1 = 0, since = 0; int side = 0; double px = 0; long long size = 0; };
struct Fill { long long t = 0; int side = 0; double px = 0; long long lots = 0; };
struct Open { int side = 0; double px = 0; long long size = 0; long long since = 0, t0 = 0; };   // since = at this price; t0 = this size

// ---- the big-order tracker ------------------------------------------------------------------------------------------------------------
// Only orders of >= big lots are kept. A NEW / MOD to >= big opens one; a size change or a FILL closes the current PIECE (the lots x time
// at the old size) and goes on with the new size, keeping `since` (the time at this price); a new price restarts `since`; a DEL, or a size
// under big, ends it. Pieces that cannot count (the order never reached MIN_REST_S at that price) are not kept. Records for the day file are
// queued in `out`.
class Tracker {
public:
    long long big = 10, minRest = MIN_REST_S;
    std::unordered_map<long long, Open> live;
    std::vector<Seg> segs; std::vector<Fill> fills, pulls; std::vector<std::string> out;   // (1.2.0) pulls = big orders cancelled / moved away / cut under big (lots, at the old price; memory only, not in the day file)
    long long events = 0, bad = 0, opened = 0, dropShort = 0, evicted = 0, stale = 0, through = 0, throughLots = 0;
    bool sorted = true;
    void onEvent(const Ev& e) {
        ++events;
        if (e.action < NEW || e.action > FILL || e.size < 0 || e.size > 10000000 || !std::isfinite(e.px) || e.t <= 0) { ++bad; return; }
        auto it = live.find(e.id);
        switch (e.action) {
        case NEW:
            if (it != live.end()) { piece(it->second, e.t); live.erase(it); }
            if (e.size >= big && (e.side == 0 || e.side == 1)) start(e.id, e.side, e.px, e.size, e.t, e.t);
            break;
        case MOD:
            if (it != live.end()) {
                Open& o = it->second; if (e.px == o.px && e.size == o.size) break;
                piece(o, e.t);
                if (e.size < big) { addPull(e.t, o.side, o.px, o.size); live.erase(it); break; }
                if (e.px != o.px) { if (!(pullBox > 0) || std::floor(e.px / pullBox + 1e-9) != std::floor(o.px / pullBox + 1e-9)) addPull(e.t, o.side, o.px, o.size); o.since = e.t; }   // (1.2.0 review) a re-price inside its own box is not a pull                 // a new price: the rest clock starts again
                o.px = e.px; o.size = e.size; o.t0 = e.t;        // same price, new size: the clock keeps running (iceberg / refill)
            } else if (e.size >= big && (e.side == 0 || e.side == 1)) start(e.id, e.side, e.px, e.size, e.t, e.t);
            break;
        case DEL: if (it != live.end()) { piece(it->second, e.t); addPull(e.t, it->second.side, it->second.px, it->second.size); live.erase(it); } break;
        case FILL:
            if (it != live.end()) {
                Open& o = it->second; const long long lots = std::min(o.size, e.size);
                if (lots > 0) { Fill f; f.t = e.t; f.side = o.side; f.px = o.px; f.lots = lots; addFill(f, true); }
                piece(o, e.t);
                if (o.size - lots >= big) { o.size -= lots; o.t0 = e.t; } else live.erase(it);   // the rest keeps its rest clock
            }
            break;
        }
    }
    // (review #3) a bid price traded below (an offer above) cannot still be resting: the DEL was missed - end it there
    void tradedThrough(double lo, double hi, long long t) {
        for (auto it = live.begin(); it != live.end();) { const Open& o = it->second;
            if ((o.side == 1 && lo < o.px) || (o.side == 0 && hi > o.px)) {   // (1.3.5) price traded through it: it was taken (the FILL was not heard)
                piece(o, t); Fill f; f.t = t; f.side = o.side; f.px = o.px; f.lots = o.size; addFill(f, true); throughLots += o.size;
                it = live.erase(it); ++through; } else ++it; }
    }
    // (review #3) the feed went silent (reconnect) or an order was not heard of for MAX_AGE_S: end what is open at `t`
    void endAll(long long t) { for (const auto& kv : live) piece(kv.second, t); live.clear(); }
    void dropStale(long long now) {
        for (auto it = live.begin(); it != live.end();) { if (now - it->second.t0 > MAX_AGE_S) { piece(it->second, it->second.t0 + MAX_AGE_S); it = live.erase(it); ++stale; } else ++it; }
    }
    // (review #2) the open orders as records (written at an unload, taken back on the next load)
    void openLines(long long now, std::vector<std::string>& o) const {
        for (const auto& kv : live) { const Open& x = kv.second; char b[200];
            std::snprintf(b, sizeof b, "O|%lld|%lld|%lld|%lld|%d|%.10g|%lld", kv.first, now, x.since, x.t0, x.side, x.px, x.size); o.push_back(b); }
    }
    // the pieces of the open orders up to `now` (an unload): recorded so the time they rested is kept
    void closeOpenPieces(long long now) { for (auto& kv : live) { piece(kv.second, now); kv.second.t0 = now; } }
    void reopen(long long id, const Open& o) { if (live.size() < LIVE_CAP) live[id] = o; }
    void addSeg(const Seg& s, bool rec) {
        if (segs.size() >= SEG_CAP) segs.erase(segs.begin(), segs.begin() + (std::ptrdiff_t)(SEG_CAP / 4));
        if (!segs.empty() && s.t1 < segs.back().t1) sorted = false;
        segs.push_back(s); if (rec) out.push_back(segLine(s)); }
    void addFill(const Fill& f, bool rec) { if (fills.size() >= SEG_CAP) fills.erase(fills.begin(), fills.begin() + (std::ptrdiff_t)(SEG_CAP / 4)); fills.push_back(f); if (rec) out.push_back(fillLine(f)); }
    double pullBox = 0;   // (1.2.0 review) the level strip's box size (price); 0 = every re-price counts
    void addPull(long long t, int side, double px, long long lots) { if (pulls.size() >= PULL_CAP) pulls.erase(pulls.begin(), pulls.begin() + (std::ptrdiff_t)(PULL_CAP / 4)); Fill f; f.t = t; f.side = side; f.px = px; f.lots = lots; pulls.push_back(f); }
    void sortSegs() { if (!sorted) { std::stable_sort(segs.begin(), segs.end(), [](const Seg& a, const Seg& b) { return a.t1 < b.t1; }); sorted = true; } }
    static std::string segLine(const Seg& s) { char b[180]; std::snprintf(b, sizeof b, "S|%lld|%lld|%d|%.10g|%lld|%lld", s.t0, s.t1, s.side, s.px, s.size, s.since); return b; }
    static std::string fillLine(const Fill& f) { char b[128]; std::snprintf(b, sizeof b, "F|%lld|%d|%.10g|%lld", f.t, f.side, f.px, f.lots); return b; }
private:
    void start(long long id, int side, double px, long long size, long long since, long long t0) {
        if (live.size() >= LIVE_CAP) {   // (review #10) evict the oldest, never everything
            auto old = live.begin(); for (auto it = live.begin(); it != live.end(); ++it) if (it->second.t0 < old->second.t0) old = it;
            piece(old->second, t0); live.erase(old); ++evicted; }
        Open o; o.side = side; o.px = px; o.size = size; o.since = since; o.t0 = t0; live[id] = o; ++opened;
    }
    void piece(const Open& o, long long t) {
        if (t <= o.t0 || t - o.since < minRest) { ++dropShort; return; }   // never reached the rest time at this price by t: nothing counts
        Seg s; s.t0 = o.t0; s.t1 = t; s.since = o.since; s.side = o.side; s.px = o.px; s.size = o.size; addSeg(s, true);
    }
};

// ---- the day file ---------------------------------------------------------------------------------------------------------------------
// "S|t0|t1|side|price|lots|since" a piece of a big order; "F|t|side|price|lots" lots filled from a big order; "H|t" the feed was alive in that
// minute (coverage); "O|id|saved|since|t0|side|price|lots" an order still resting when the indicator unloaded. Strict: a bad line is skipped.
inline bool parseLine(const std::string& l, Seg& s, Fill& f, long long& h, int& kind, long long* oid = nullptr, Open* op = nullptr, long long* saved = nullptr) {
    kind = 0; if (l.size() < 3 || l[1] != '|') return false;
    const char* p = l.c_str() + 2; char* q = nullptr;
    auto num = [&](long long& v, bool last) { v = std::strtoll(p, &q, 10); if (q == p || (last ? *q != 0 : *q != '|')) return false; p = q + 1; return true; };
    auto dbl = [&](double& v, bool last) { v = std::strtod(p, &q); if (q == p || (last ? *q != 0 : *q != '|')) return false; p = q + 1; return true; };
    if (l[0] == 'S') {
        long long side = 0;
        if (!num(s.t0, false) || !num(s.t1, false) || !num(side, false) || !dbl(s.px, false)) return false;
        s.size = std::strtoll(p, &q, 10); if (q == p) return false;
        if (*q == '|') { p = q + 1; if (!num(s.since, true)) return false; } else if (*q) return false; else s.since = s.t0 - MIN_REST_S;   // an old line: counted whole
        s.side = (int)side;
        if (s.t0 <= 0 || s.t1 < s.t0 || (s.side != 0 && s.side != 1) || !std::isfinite(s.px) || !(s.px > 0) || s.size <= 0) return false;
        kind = 1; return true;
    }
    if (l[0] == 'F') {
        long long side = 0;
        if (!num(f.t, false) || !num(side, false) || !dbl(f.px, false) || !num(f.lots, true)) return false;
        f.side = (int)side;
        if (f.t <= 0 || (f.side != 0 && f.side != 1) || !std::isfinite(f.px) || !(f.px > 0) || f.lots <= 0) return false;
        kind = 2; return true;
    }
    if (l[0] == 'H') { if (!num(h, true) || h <= 0) return false; kind = 3; return true; }
    if (l[0] == 'O') {
        long long id = 0, sv = 0, side = 0; Open o;
        if (!num(id, false) || !num(sv, false) || !num(o.since, false) || !num(o.t0, false) || !num(side, false) || !dbl(o.px, false) || !num(o.size, true)) return false;
        o.side = (int)side;
        if (sv <= 0 || o.since <= 0 || o.t0 < o.since || (o.side != 0 && o.side != 1) || !std::isfinite(o.px) || !(o.px > 0) || o.size <= 0) return false;
        if (oid) *oid = id;
        if (op) *op = o;
        if (saved) *saved = sv;
        kind = 4; return true;
    }
    return false;
}

// (review #9) the market is shut: the 16:00-17:00 CT daily halt, Friday 16:00 to Sunday 17:00 (local seconds on the chart's CT clock)
inline bool marketShut(long long minute) {
    const long long day = minute >= 0 ? minute / 1440 : (minute - 1439) / 1440; const int mod = (int)(minute - day * 1440);
    const int wd = (int)(((day % 7) + 7 + 4) % 7);   // 1970-01-01 = Thursday (4); 0 = Sunday
    if (mod >= 960 && mod < 1020) return true;
    if (wd == 6) return true;                         // Saturday
    if (wd == 5 && mod >= 960) return true;           // Friday after 16:00
    if (wd == 0 && mod < 1020) return true;           // Sunday before 17:00
    return false;
}

// ---- the profile of one drawing ------------------------------------------------------------------------------------------------------
struct Bar { long long t = 0; double h = 0, l = 0, c = 0; };   // END local seconds; (1.3.0) c = close
struct Profile {
    bool ok = false; int dir = 0;                        // +1 Rly (bids), -1 Cob down (offers)
    double org = 0, ext = 0, bs = 0;
    long long w0 = 0, w1 = 0; bool frozen = false;       // the pullback window; frozen = a candle traded through the origin
    double lotSec[BOXES] = {0}; double ratio[BOXES] = {0}; long long filled[BOXES] = {0};
    int lpoc = -1; int shown = 0;
    double cover = 0;                                     // share of the window's OPEN-market minutes with the order feed alive (0..1)
    double boxLo(int i) const { const double a = org + dir * i * bs, b = org + dir * (i + 1) * bs; return std::min(a, b); }
    double boxHi(int i) const { const double a = org + dir * i * bs, b = org + dir * (i + 1) * bs; return std::max(a, b); }
};
// the window end: now, or the END of the first candle after w0 that traded through the origin (that pullback failed: frozen there)
inline long long windowEnd(const std::vector<Bar>& B, long long w0, double org, int dir, long long now, bool& frozen) {
    frozen = false;
    for (const Bar& b : B) { if (b.t <= w0) continue; if (b.t > now) break;
        if ((dir > 0 && b.l < org) || (dir < 0 && b.h > org)) { frozen = true; return b.t; } }
    return now;
}
inline int boxOf(double px, double org, int dir, double bs) {
    if (!(bs > 0)) return -1;
    const double d = (px - org) * dir;
    if (d < 0) return -1;
    int i = (int)std::floor(d / bs + 1e-9); return i >= BOXES ? -1 : i;
}
// p1 / t1 = point 1 (origin), p2 / t2 = point 2 (Rly high / Cob low); `heart` = minutes (t / 60) with the feed alive. The segments must be
// sorted by t1 (Tracker::sortSegs): the pieces that ended before the window are skipped by a binary search (review #6).
inline Profile build(const Tracker& T, double p1, long long t1, double p2, long long t2, const std::vector<Bar>& B, long long now,
                     const std::set<long long>& heart) {
    Profile P; if (!std::isfinite(p1) || !std::isfinite(p2) || p1 == p2 || t2 <= 0) return P;
    P.dir = p2 > p1 ? 1 : -1; P.org = p1; P.ext = p2; P.bs = std::fabs(p2 - p1) / BOXES;
    const int side = P.dir > 0 ? 1 : 0;
    P.w0 = std::max(t1, t2); if (now <= P.w0) return P;   // (review #12) after both points, even if point 2 was dragged left of point 1
    P.w1 = windowEnd(B, P.w0, p1, P.dir, now, P.frozen); if (P.w1 <= P.w0) return P;
    auto add = [&](long long a, long long b, long long since, double px, long long size) {
        const long long x0 = std::max(std::max(a, since + T.minRest), P.w0), x1 = std::min(b, P.w1); if (x1 <= x0) return;
        const int i = boxOf(px, P.org, P.dir, P.bs); if (i < 0 || i > ZONE_TOP) return;
        P.lotSec[i] += (double)size * (double)(x1 - x0); };
    auto from = std::lower_bound(T.segs.begin(), T.segs.end(), P.w0, [](const Seg& s, long long w) { return s.t1 < w; });
    for (auto it = from; it != T.segs.end(); ++it) { const Seg& s = *it; if (s.t0 >= P.w1) continue; if (s.side == side) add(s.t0, s.t1, s.since, s.px, s.size); }
    for (const auto& kv : T.live) { const Open& o = kv.second; if (o.side == side) add(o.t0, now, o.since, o.px, o.size); }
    for (const Fill& f : T.fills) { if (f.side != side || f.t < P.w0 || f.t > P.w1) continue; const int i = boxOf(f.px, P.org, P.dir, P.bs); if (i >= 0 && i <= ZONE_TOP) P.filled[i] += f.lots; }
    double sum = 0; for (int i = 0; i <= ZONE_TOP; ++i) sum += P.lotSec[i];
    const double avg = sum / (ZONE_TOP + 1);
    for (int i = 0; i <= ZONE_TOP; ++i) { P.ratio[i] = avg > 0 ? std::floor(P.lotSec[i] / avg * 10 + 0.5) / 10 : 0; if (P.ratio[i] >= SHOW_X) { ++P.shown; if (P.lpoc < 0) P.lpoc = i; } }
    long long mins = 0, alive = 0; for (long long m = P.w0 / 60; m <= (P.w1 - 1) / 60; ++m) { if (marketShut(m)) continue; ++mins; if (heart.count(m)) ++alive; }
    P.cover = mins > 0 ? (double)alive / (double)mins : 1;
    P.ok = true; return P;
}
inline std::string ratioText(double r) { char b[24]; std::snprintf(b, sizeof b, "%.1fx", r); return b; }

// ---- the per-market params file (the nightly's): VERSION|1, MARKET|ES, BIG_LOTS|25, MIN_REST_S|30 ------------------------------------
inline bool parseParams(const std::string& txt, const std::string& mkt, long long& big, long long& minRest, std::string& why) {
    bool ver = false, mk = false; long long b = -1, r = -1; size_t i = 0;
    while (i < txt.size()) { size_t e = txt.find('\n', i); if (e == std::string::npos) e = txt.size(); std::string l = txt.substr(i, e - i); i = e + 1;
        if (!l.empty() && l.back() == '\r') l.pop_back();
        const size_t bar = l.find('|'); if (bar == std::string::npos) continue;
        const std::string k = l.substr(0, bar), v = l.substr(bar + 1); char* q = nullptr; const long long n = std::strtoll(v.c_str(), &q, 10); const bool num = q && q != v.c_str() && !*q;
        if (k == "VERSION") ver = num && n == 1; else if (k == "MARKET") mk = v == mkt;
        else if (k == "BIG_LOTS" && num && n >= 1 && n <= 5000) b = n; else if (k == "MIN_REST_S" && num && n >= 1 && n <= 3600) r = n; }
    if (!ver) { why = "params: no VERSION|1"; return false; }
    if (!mk) { why = "params: wrong MARKET"; return false; }
    if (b > 0) big = b;
    if (r > 0) minRest = r;
    why = "params loaded"; return true;
}

// event time (review #4 / #5): IRT's own stamp (the bars' clock) when it is within 5 s of the estimated chart time, else that estimate;
// never earlier than the last event (IRT re-sends some resting orders with their old times after a re-subscription - MboRecord 1.2.0)
inline long long eventTime(long long stamp, long long chartNow, long long last) {
    long long t = (stamp > 0 && stamp >= chartNow - 5 && stamp <= chartNow + 5) ? stamp : chartNow;
    return t < last ? last : t;
}


// ---- (1.1.0) the TARGET boxes beyond point 2 ------------------------------------------------------------------------------------------
// Boxes of the same height (the wave / 12) from point 2 outward: box i spans the extension 1 + i/12 .. 1 + (i+1)/12 of the wave measured
// from the origin, TGT_BOXES of them (to 1.667, the 1.68 extension). The big orders resting on the TARGET side - offers
// above a Rly high, bids below a Cob low - from point 2's candle on, lots x seconds per box like the pullback boxes; frozen when a candle
// trades back through the origin (the wave failed, as the pullback boxes) or trades past the last box (the targets are used up).
static const int TGT_BOXES = 8;
struct Targets {
    bool ok = false; int dir = 0; double base = 0, bs = 0;
    long long w0 = 0, w1 = 0; bool frozen = false;
    double lotSec[TGT_BOXES] = {0}; double ratio[TGT_BOXES] = {0}; long long filled[TGT_BOXES] = {0};
    int top = -1, shown = 0;                              // top = the biggest box at SHOW_X+ (outlined gold)
    double boxLo(int i) const { const double a = base + dir * i * bs, b = base + dir * (i + 1) * bs; return std::min(a, b); }
    double boxHi(int i) const { const double a = base + dir * i * bs, b = base + dir * (i + 1) * bs; return std::max(a, b); }
    static double extOf(int i) { return 1.0 + (i + 0.5) / BOXES; }
    int boxOf(double px) const { if (!(bs > 0)) return -1; const double d = (px - base) * dir; if (d < 0) return -1; const int i = (int)std::floor(d / bs + 1e-9); return i < TGT_BOXES ? i : -1; }   // (review 2) the same box rule as the orders, both directions
};
inline Targets buildTargets(const Tracker& T, double p1, long long t1, double p2, long long t2, const std::vector<Bar>& B, long long now) {
    Targets P; if (!std::isfinite(p1) || !std::isfinite(p2) || p1 == p2 || t2 <= 0) return P;
    P.dir = p2 > p1 ? 1 : -1; P.base = p2; P.bs = std::fabs(p2 - p1) / BOXES;
    const int side = P.dir > 0 ? 0 : 1;                  // a Rly: the offers above; a Cob: the bids below (side 1 = bids, as build())
    P.w0 = std::max(t1, t2); if (now <= P.w0) return P;
    P.w1 = now;
    long long prevEnd = P.w0;
    for (const Bar& b : B) { if (b.t <= P.w0) { prevEnd = std::max(prevEnd, b.t); continue; } if (b.t > now) break;
        if ((P.dir > 0 && (b.l < p1 || b.h > p2)) || (P.dir < 0 && (b.h > p1 || b.l < p2))) { P.frozen = true; P.w1 = prevEnd; break; }   // (review 2) ends at that candle's START (= the nightly): the orders the run itself lifted do not count
        prevEnd = b.t; }   // (review) the boxes are what was resting when the run past point 2 started (= the nightly score); a trade through the origin ends them too
    if (P.w1 <= P.w0) return P;
    auto boxT = [&](double px) { const double d = (px - P.base) * P.dir; if (d < 0) return -1; const int i = (int)std::floor(d / P.bs + 1e-9); return i >= TGT_BOXES ? -1 : i; };
    auto add = [&](long long a, long long b, long long since, double px, long long size) {
        const long long x0 = std::max(std::max(a, since + T.minRest), P.w0), x1 = std::min(b, P.w1); if (x1 <= x0) return;
        const int i = boxT(px); if (i < 0) return; P.lotSec[i] += (double)size * (double)(x1 - x0); };
    auto from = std::lower_bound(T.segs.begin(), T.segs.end(), P.w0, [](const Seg& s, long long w) { return s.t1 < w; });
    for (auto it = from; it != T.segs.end(); ++it) { const Seg& s = *it; if (s.t0 >= P.w1) continue; if (s.side == side) add(s.t0, s.t1, s.since, s.px, s.size); }
    for (const auto& kv : T.live) { const Open& o = kv.second; if (o.side == side) add(o.t0, now, o.since, o.px, o.size); }
    for (const Fill& f : T.fills) { if (f.side != side || f.t < P.w0 || f.t > P.w1) continue; const int i = boxT(f.px); if (i >= 0) P.filled[i] += f.lots; }
    double sum = 0; for (int i = 0; i < TGT_BOXES; ++i) sum += P.lotSec[i];
    const double avg = sum / TGT_BOXES; double best = 0;
    for (int i = 0; i < TGT_BOXES; ++i) { const double raw = avg > 0 ? P.lotSec[i] / avg : 0;
        P.ratio[i] = std::floor(raw * 10 + 0.5) / 10;
        if (raw >= SHOW_X) { ++P.shown; if (raw > best) { best = raw; P.top = i; } }    // (review) the 1.5x test and the biggest on the unrounded ratio (= the nightly)
        else P.ratio[i] = std::min(P.ratio[i], SHOW_X - 0.1); }                       // a 1.46x box is not drawn and never reads "1.5x"
    P.ok = true; return P;
}
// (1.1.0) the key PRICE levels inside a box (never gamma / MenthorQ levels): the names of a level line that are key levels, e.g. "PFH/PDH/R1" -> "PFH PDH"
inline std::string keyNames(const std::string& name) {
    static const char* const K[] = { "PDH", "PDL", "PFH", "PFL", "ONH", "ONL", "LonHI", "LonLO", "AsiaHI", "AsiaLO", "AHI", "ALO", "PWH", "PWL", "PhrH", "PhrL" };
    std::string out; size_t a = 0;
    while (a <= name.size()) { size_t b = name.find_first_of("/+ ,", a); if (b == std::string::npos) b = name.size();
        const std::string t = name.substr(a, b - a);
        for (const char* k : K) if (t == k) { if (out.find(t) == std::string::npos) { if (!out.empty()) out += ' '; out += t; } break; }
        a = b + 1; }
    return out;
}

// (1.2.3, Rassul 2026-12-10 09:22 "when it mentions multiple levels, just mention 1, you know the order right?" - his 12-08 order "overnight,
// lon, asia, day, week", key levels before prior-hour ones): the one key level to name out of several
inline int keyRank(const std::string& t) {
    static const char* const R[] = { "ONH", "ONL", "LonHI", "LonLO", "AsiaHI", "AsiaLO", "AHI", "ALO", "PDH", "PDL", "PFH", "PFL", "PWH", "PWL", "PhrH", "PhrL" };
    for (int i = 0; i < (int)(sizeof R / sizeof R[0]); ++i) { if (t == R[i]) return i / 2; }
    return 99;
}
inline std::string bestKey(const std::string& names) {   // names separated by spaces, '/', '+' or ','
    std::string best; int br = 1000; size_t a = 0;
    while (a <= names.size()) { size_t b = names.find_first_of("/+ ,", a); if (b == std::string::npos) b = names.size();
        const std::string t = names.substr(a, b - a); const int r = keyRank(t);
        if (!t.empty() && r < br) { br = r; best = t; }
        a = b + 1; }
    return best;
}

// ---- (1.3.0) the TRACE of a box price has reached --------------------------------------------------------------------------------------
// support = the orders hold price up (bids under price: a Rly's pullback boxes, a Cob's target boxes); else resistance (offers above).
// From the first candle after w0 that reaches the box (support: low <= box top; resistance: high >= box bottom), the first close:
//   back away from the box (support: close > top) = TURNED: A (absorbed) when big-order lots traded there and it turned within TURN_BARS
//   candles of the touch (the touch candle counts as 0), else H (held);
//   through the box (support: close < bottom) = BROKE: B when lots traded there first, P (pulled) when nothing traded (the orders left).
// Not decided yet (touched, no close beyond either edge) = st 0 with touch set. Lots = fills on the box's side inside the box from the
// touch candle's start to the deciding candle's end (or now). Fills are kept in time order (eventTime never goes back).
static const int TURN_BARS = 3;
struct Trace { char st = 0; int touch = -1, bar = -1; long long filled = 0; double ratio = 0; };   // ratio = the box's ratio when it was decided (the host latches it)
// edge (1.3.3): +1 = [lo, hi), -1 = (lo, hi] - the same half-open box as boxOf() for a wave of that direction, so a fill on the line
// between two boxes counts in one of them only; 0 = both ends
inline long long fillsIn(const std::vector<Fill>& F, int side, double lo, double hi, long long a, long long b, int edge = 0) {
    long long n = 0; if (b < a) return 0;
    auto it = std::lower_bound(F.begin(), F.end(), a, [](const Fill& f, long long t) { return f.t < t; });
    const double eps = (hi - lo) * 1e-6;
    for (; it != F.end() && it->t <= b; ++it) { if (it->side != side || it->t <= a) continue;
        const bool in = edge > 0 ? (it->px >= lo - eps && it->px < hi - eps) : edge < 0 ? (it->px > lo + eps && it->px <= hi + eps) : (it->px >= lo - eps && it->px <= hi + eps);
        if (in) n += it->lots; }
    return n;
}
inline Trace judge(const std::vector<Bar>& B, double lo, double hi, bool support, long long w0, const std::vector<Fill>& F, long long now, int edge = 0) {
    Trace R; if (!(hi >= lo) || !std::isfinite(lo) || !std::isfinite(hi)) return R;
    const int side = support ? 1 : 0; const int n = (int)B.size();
    int j = (int)(std::upper_bound(B.begin(), B.end(), w0, [](long long w, const Bar& b) { return w < b.t; }) - B.begin());
    for (; j < n; ++j) { if (B[(size_t)j].t > now) return R; if (support ? B[(size_t)j].l <= hi : B[(size_t)j].h >= lo) break; }
    if (j >= n) return R;
    R.touch = j; const long long a = j > 0 ? B[(size_t)j - 1].t : B[(size_t)j].t - 60;
    for (int k = j; k < n; ++k) { const Bar& b = B[(size_t)k]; if (b.t > now) break;
        const bool turned = support ? b.c > hi : b.c < lo, broke = support ? b.c < lo : b.c > hi;
        if (!turned && !broke) continue;
        R.bar = k; R.filled = fillsIn(F, side, lo, hi, a, b.t, edge);
        R.st = turned ? (R.filled > 0 && k - j <= TURN_BARS ? 'A' : 'H') : (R.filled > 0 ? 'B' : 'P');
        return R; }
    R.filled = fillsIn(F, side, lo, hi, a, now, edge); return R;
}
inline std::string lotsText(long long n) { char b[24]; if (n >= 10000) std::snprintf(b, sizeof b, "%.0fk", n / 1000.0); else if (n >= 1000) std::snprintf(b, sizeof b, "%.1fk", n / 1000.0); else std::snprintf(b, sizeof b, "%lld", n); return b; }

}  // namespace lqp
