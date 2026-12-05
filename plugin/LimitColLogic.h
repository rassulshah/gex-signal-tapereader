// LimitColLogic.h 1.1.0 (2026-12-04 21:02 CT, Limit Profile 2.86.0) - + LMT CHANGE: per candle, per row, the resting size added minus pulled
// (end of the candle minus its start, fills added back: an order that traded was not pulled), F = lots filled there (Rassul 2026-12-04 20:16 "ok show
// change", 20:18 "lets keep the lmt change and move limits behind opt vol", mockup cob-steps.html). Counted from every resting order (no 30 s rule:
// an order placed late in the candle and still there was added).
// was: LimitColLogic.h 1.0.0 (2026-12-04) - the Limit Profile's two LIMIT-ORDER columns and the shared row / intensity rules (Limit Profile 2.85.0)
// Rassul 2026-12-04 15:14-16:55 CT: "how can I also have a limit profile ... it shouldn't be too cpu and memory intensive because there are a lot
// of pulling orders", "multiple ticks together", "should it be limit orders added instead just like options volume added", "color by intensity",
// "the numbers inside too. lesser number can be more gray", order "limit since rly and opt since rly as the first two columns", "go"
// (mockup claude.ai/artifact/W6XtYRZq364bvj4AZ5bTeC).
//   LIMITS          every resting order that has rested RESTED_MS (30 s) or more: bids green below price, offers red above
//   LMT SINCE RLY   the same, only orders that started resting after the Rly high (placed - or moved - since the high, still there)
// Counted per tick once every COUNT_MS (5 s) from the chart's own order-by-order book (no copy of the book is kept), within +-SPAN ticks of the
// last price; grouped into screen rows at draw time (rows of 1, 2, 4, 5, 8, 10 ... ticks, each row at least one text line tall, aligned to round
// prices); a row holding both sides shows the bigger side. Ratio = the row / the median row of its side; intensity tiers 1.0x / 1.5x / 2.0x.
// SDK-free; tests_lqz/t_lmc.cpp.
#pragma once
#include <algorithm>
#include <climits>
#include <cmath>
#include <string>
#include <vector>

namespace lmc {

static const char* const VERSION = "1.1.0";
static const long long RESTED_MS = 30000, COUNT_MS = 5000, SPAN = 400;   // 30 s resting, a count every 5 s, +-400 ticks of price

struct Counts {
    long long base = 0;                                   // tick of index 0
    std::vector<long long> all[2], add[2];                // [side 0 bid / 1 ask][tick - base]
    std::vector<long long> raw[2];                        // (1.1.0) every resting order, no 30 s rule (the Lmt change snapshots)
    long long lastMs = -1, orders = 0, used = 0;          // when counted, orders seen / counted
    bool addOk = false;                                   // the "since" time is known and the book is older than it
    void clear() { for (int s = 0; s < 2; ++s) { all[s].clear(); add[s].clear(); raw[s].clear(); } base = 0; lastMs = -1; orders = used = 0; addOk = false; }
};

// one counting pass: begin(), add() for each live order, nothing kept but the per-tick sums (vectors reused - no allocation after the first pass)
inline void begin(Counts& C, long long lastTick, long long nowMs, bool addOk)
{
    C.base = lastTick - SPAN; const size_t n = (size_t)(2 * SPAN + 1);
    for (int s = 0; s < 2; ++s) { C.all[s].assign(n, 0); C.add[s].assign(n, 0); C.raw[s].assign(n, 0); }
    C.lastMs = nowMs; C.orders = C.used = 0; C.addOk = addOk;
}
inline void add(Counts& C, int side, long long px, long long sz, long long tRest, long long nowMs, long long sinceMs)
{
    ++C.orders; if (side < 0 || side > 1 || sz <= 0) return;
    const long long i = px - C.base; if (i < 0 || i >= (long long)C.all[side].size()) return;
    C.raw[side][(size_t)i] += sz;                         // (1.1.0) the Lmt change snapshot counts every resting order
    if (nowMs - tRest < RESTED_MS) return;                // flashing / just-placed / just-moved orders never count
    C.all[side][(size_t)i] += sz; ++C.used;
    if (C.addOk && tRest >= sinceMs) C.add[side][(size_t)i] += sz;
}

struct Row { long long lo = 0; int ticks = 1; int side = 0; long long val = 0; double ratio = 0; bool top = false; };

// the ticks per screen row: the smallest step whose height fits a text line
inline int ticksPerRow(double pxPerTick, int minPx)
{
    static const int S[] = { 1, 2, 4, 5, 8, 10, 16, 20, 25, 40, 50, 100, 200, 400 };
    for (int s : S) if (s * pxPerTick >= minPx) return s;
    return 400;
}
inline double medianPos(std::vector<long long> v)
{
    v.erase(std::remove_if(v.begin(), v.end(), [](long long q) { return q <= 0; }), v.end()); if (v.empty()) return 0;
    std::sort(v.begin(), v.end()); const size_t n = v.size(); return n % 2 ? (double)v[n / 2] : 0.5 * ((double)v[n / 2 - 1] + (double)v[n / 2]);
}
// the rows between loTick and hiTick (the visible prices), from all (added = false) or add (added = true)
inline std::vector<Row> rows(const Counts& C, bool added, long long loTick, long long hiTick, int tpr)
{
    std::vector<Row> R; if (tpr < 1 || C.all[0].empty() || (added && !C.addOk)) return R;
    const std::vector<long long>* src = added ? C.add : C.all;
    const long long a = std::max(loTick, C.base), b = std::min(hiTick, C.base + (long long)C.all[0].size() - 1); if (a > b) return R;
    long long r0 = a >= 0 ? a / tpr * tpr : -((-a + tpr - 1) / tpr) * tpr;   // rows start on multiples of tpr ticks = round prices
    for (long long r = r0; r <= b; r += tpr) {
        long long v[2] = { 0, 0 };
        for (long long t = std::max(r, a); t < r + tpr && t <= b; ++t) for (int s = 0; s < 2; ++s) v[s] += src[s][(size_t)(t - C.base)];
        if (v[0] <= 0 && v[1] <= 0) continue;
        Row x; x.lo = r; x.ticks = tpr; x.side = v[1] > v[0] ? 1 : 0; x.val = std::max(v[0], v[1]); R.push_back(x);
    }
    for (int s = 0; s < 2; ++s) {
        std::vector<long long> vs; for (const Row& x : R) if (x.side == s) vs.push_back(x.val);
        const double med = medianPos(vs); long long best = 0; size_t bi = R.size();
        for (size_t i = 0; i < R.size(); ++i) if (R[i].side == s) { R[i].ratio = med > 0 ? (double)R[i].val / med : 0; if (R[i].val > best) { best = R[i].val; bi = i; } }
        if (bi < R.size()) R[bi].top = true;
    }
    return R;
}

// ---- the intensity rules shared by all four columns (Rassul 16:26 "color by intensity", 16:28 "the numbers inside too") ----
inline int tier(double ratio) { return ratio < 1.0 ? 0 : ratio < 1.5 ? 1 : ratio < 2.0 ? 2 : 3; }
inline unsigned blend(unsigned fg, unsigned bg, int t)   // 0x00RRGGBB; tier 0..3 = 28 / 50 / 75 / 100 % of the colour over the chart ground
{
    static const int P[] = { 28, 50, 75, 100 }; const int p = P[std::max(0, std::min(3, t))];
    unsigned out = 0; for (int sh = 0; sh <= 16; sh += 8) { const int f = (int)((fg >> sh) & 0xFF), b = (int)((bg >> sh) & 0xFF); out |= (unsigned)((b + (f - b) * p / 100) & 0xFF) << sh; }
    return out;
}
inline unsigned textColour(int t) { static const unsigned C[] = { 0x006B7280, 0x00A1A1AA, 0x00E5E7EB, 0x00FFFFFF }; return C[std::max(0, std::min(3, t))]; }

// ---- (1.1.0) LMT CHANGE ----
// a snapshot of the book (every resting order) and the cumulative fills per tick, taken when a candle starts; the candle's change = the snapshot at
// its end minus the one at its start, the fills between them added back
struct Snap { long long base = 0, barT = 0; std::vector<long long> raw[2], fill[2]; bool ok = false; };
template <class FillAt> inline void snap(Snap& S, const Counts& C, long long barT, FillAt fillAt)
{
    S.ok = false; if (C.raw[0].empty()) return; S.base = C.base; S.barT = barT;
    for (int s = 0; s < 2; ++s) { S.raw[s] = C.raw[s]; S.fill[s].assign(C.raw[s].size(), 0); for (size_t i = 0; i < S.fill[s].size(); ++i) S.fill[s][i] = fillAt(s, C.base + (long long)i); }
    S.ok = true;
}
struct Chg { long long base = 0, barT = 0; std::vector<long long> net[2], fill[2]; bool ok = false; };   // net = added - pulled, fill = lots filled, per tick
inline Chg diff(const Snap& a, const Snap& b)   // a = the candle's start, b = its end
{
    Chg c; if (!a.ok || !b.ok) return c; c.base = b.base; c.barT = a.barT; const size_t n = b.raw[0].size();
    for (int s = 0; s < 2; ++s) { c.net[s].assign(n, 0); c.fill[s].assign(n, 0);
        for (size_t i = 0; i < n; ++i) { const long long t = b.base + (long long)i, j = t - a.base; if (j < 0 || j >= (long long)a.raw[s].size()) continue;   // only ticks both snapshots saw
            const long long f = std::max(0LL, b.fill[s][i] - a.fill[s][(size_t)j]); c.fill[s][i] = f; c.net[s][i] = b.raw[s][i] - a.raw[s][(size_t)j] + f; } }
    c.ok = true; return c;
}
struct CRow { long long lo = 0; int ticks = 1, side = 0; long long net = 0, fill = 0; };
// one side's rows (tpr ticks, on round prices) between loTick and hiTick; rows with no change left out
inline std::vector<CRow> chgRows(const Chg& c, int side, long long loTick, long long hiTick, int tpr)
{
    std::vector<CRow> R; if (!c.ok || tpr < 1 || side < 0 || side > 1 || c.net[side].empty()) return R;
    const long long a = std::max(loTick, c.base), b = std::min(hiTick, c.base + (long long)c.net[side].size() - 1); if (a > b) return R;
    const long long r0 = a >= 0 ? a / tpr * tpr : -((-a + tpr - 1) / tpr) * tpr;
    for (long long r = r0; r <= b; r += tpr) { CRow x; x.lo = r; x.ticks = tpr; x.side = side;
        for (long long t = std::max(r, a); t < r + tpr && t <= b; ++t) { x.net += c.net[side][(size_t)(t - c.base)]; x.fill += c.fill[side][(size_t)(t - c.base)]; }
        if (x.net != 0 || x.fill != 0) R.push_back(x); }
    return R;
}
// the column: per row the side with the bigger change (|net|)
inline std::vector<CRow> chgColumn(const Chg& c, long long loTick, long long hiTick, int tpr)
{
    std::vector<CRow> B = chgRows(c, 0, loTick, hiTick, tpr), A = chgRows(c, 1, loTick, hiTick, tpr), R;
    size_t i = 0, j = 0;
    while (i < B.size() || j < A.size()) {
        if (j >= A.size() || (i < B.size() && B[i].lo < A[j].lo)) { R.push_back(B[i++]); continue; }
        if (i >= B.size() || A[j].lo < B[i].lo) { R.push_back(A[j++]); continue; }
        R.push_back(std::llabs(A[j].net) > std::llabs(B[i].net) ? A[j] : B[i]); ++i; ++j; }
    return R;
}
// the biggest added row of a side in a candle (0 = none): the "normal biggest row" the Limits box measures against
inline long long biggestAdded(const Chg& c, int side, int tpr)
{
    long long m = 0; for (const CRow& x : chgRows(c, side, LLONG_MIN / 4, LLONG_MAX / 4, tpr)) m = std::max(m, x.net); return m;
}

}  // namespace lmc
