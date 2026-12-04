// LimitColLogic.h 1.0.0 (2026-12-04) - the Limit Profile's two LIMIT-ORDER columns and the shared row / intensity rules (Limit Profile 2.85.0)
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
#include <cmath>
#include <string>
#include <vector>

namespace lmc {

static const char* const VERSION = "1.0.0";
static const long long RESTED_MS = 30000, COUNT_MS = 5000, SPAN = 400;   // 30 s resting, a count every 5 s, +-400 ticks of price

struct Counts {
    long long base = 0;                                   // tick of index 0
    std::vector<long long> all[2], add[2];                // [side 0 bid / 1 ask][tick - base]
    long long lastMs = -1, orders = 0, used = 0;          // when counted, orders seen / counted
    bool addOk = false;                                   // the "since" time is known and the book is older than it
    void clear() { for (int s = 0; s < 2; ++s) { all[s].clear(); add[s].clear(); } base = 0; lastMs = -1; orders = used = 0; addOk = false; }
};

// one counting pass: begin(), add() for each live order, nothing kept but the per-tick sums (vectors reused - no allocation after the first pass)
inline void begin(Counts& C, long long lastTick, long long nowMs, bool addOk)
{
    C.base = lastTick - SPAN; const size_t n = (size_t)(2 * SPAN + 1);
    for (int s = 0; s < 2; ++s) { C.all[s].assign(n, 0); C.add[s].assign(n, 0); }
    C.lastMs = nowMs; C.orders = C.used = 0; C.addOk = addOk;
}
inline void add(Counts& C, int side, long long px, long long sz, long long tRest, long long nowMs, long long sinceMs)
{
    ++C.orders; if (side < 0 || side > 1 || sz <= 0) return;
    if (nowMs - tRest < RESTED_MS) return;                // flashing / just-placed / just-moved orders never count
    const long long i = px - C.base; if (i < 0 || i >= (long long)C.all[side].size()) return;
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

}  // namespace lmc
