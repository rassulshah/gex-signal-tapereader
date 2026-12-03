#ifndef LS_LIQZONE_LOGIC_H
#define LS_LIQZONE_LOGIC_H
// LiqZoneLogic.h 1.0.0 (2026-12-02, lsLimitProfile 2.73.0) -- the ENT / EXIT liquidity zones of the Limit Profile.
// Rassul 2026-12-02 15:25-15:45 CT: "i want to identify possible liquidity levels to exit ... not something that is too noisy and be able to
// detect actual real levels without it being too processor intensive"; "also use at least 3 min because i use a 3 min chart"; "the other thing is
// for entries especially after a rally ... a pullback area and if there is any significant liquidity / limit orders, i should know .. you may also
// need to check levels based on time because it may be icebergs"; "add the time of how long the order was there also"; "make it more compact and
// put the time and ice ... on the next line"; "build". Mockup claude.ai/artifact/QGSGyGdSJUEat8kwTwpUQR (ES 11-30, real MBO).
// SDK-free, C++11, no files, no clocks of its own. Fed from the Limit Profile's own order feed (TopBook.h) once per evaluation.
//
// BANDS   the book is grouped into bands of P.band ticks (per market). A band's REAL lots = orders resting there P.minAgeMs (3 min, never less)
//         or longer that did not re-price twice in the quote window (market-maker quotes), at least P.insideSkip ticks from the inside.
//         Its AGE = the lots-weighted time those orders have rested.
// EXIT    the side price is heading (offers above after a bullish Rly / Cob, bids below after a bearish one), within P.reachAtr x ATR:
//         a band whose real lots are >= P.ratioX x the median of the P.behind bands behind it (further from price) is a zone; at most
//         P.maxExit (2), the highest ratio first. FADED until tested; HELD (solid) once price traded into it, more traded there than it showed
//         when price arrived, and no 3-min candle closed beyond it.
// ENT     only while the Rly / Cob's pullback runs (lsSweepCobZig's LRA_PBA_): the bands overlapping the 38.2 - 61.8% retracement, on the
//         Rly's side (bids for a bullish one). DISPLAYED = the same ratio rule against the bands behind it (faded); ICE = sellers hit it
//         P.iceX (3x) or more of the most it ever showed since the pullback began, while price held (no 3-min close below) -> solid,
//         "ice" + how long it has been absorbing. At most P.maxEnt (2).
// GONE    a zone whose real lots fall below 0.75 x the rule, or that lost half its lots by cancels while price was within 3 ticks (pulled), is
//         removed P.removeMs (30 s) later unless it comes back; a 3-min close beyond it (EXIT) / below it (ENT) removes it at once; ENT zones go
//         when the pullback ends.
// LOAD    one pass over the order table per step (bounded by TopBook's MAX_ORDERS), every P.stepMs (5 s); drawing reuses the last result.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <initializer_list>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
namespace lqz {
static const char* const VERSION = "1.1.0";   // 1.1.0 (2026-12-02 18:13-18:36 CT "look for at least 2 entry spots, 1 that is at least 38% retracement and another one all the way down to around the origin, both may be around the breakout(s), and one more that could potentially be around vwap"; "the pullbacks have a tendency to retrace 38% or more and test at least a breakout bar, if not go even deeper"; "ok build"): ENT searched in 3 slots - 1 = 38.2-61.8% back, 2 = 61.8% back to the origin (bands at a broken pivot first), 3 = VWAP +-0.25 ATR when it lies inside the pullback; the best zone per slot (at most 3); nothing drawn for a slot without liquidity
// was VERSION = "1.0.0";

struct Params {
    double vwapAtr = 0.25;   // (1.1.0) slot 3 = VWAP +- this x ATR
    int band = 8; double ratioX = 2.0; long long minAgeMs = 180000; double iceX = 3.0; double reachAtr = 6.0; long long removeMs = 30000;
    int behind = 8; int maxExit = 2, maxEnt = 3; double areaLo = 0.382, areaHi = 0.618; int insideSkip = 2; int quoteMoves = 2; int approach = 3;
    long long stepMs = 5000; long long iceMinLots = 0;   // 0 = none beyond the ratio
};
// per-market defaults (ticks): one band = about 2 points ES, 5 NQ, 0.08 CL, 1.0 GC, 0.004 HG, 0.008 NG, 0.0004 6E. The nightly (lra.liq_learn)
// may replace them through lsFlexLevels\LRA-LiqZone-<MKT>.csv (parseParams); the 3-min rest floor is never lowered.
inline Params forMarket(const std::string& m) {
    Params p;
    if (m == "ES") p.band = 8; else if (m == "NQ") p.band = 20; else if (m == "CL") p.band = 8; else if (m == "GC") p.band = 10;
    else if (m == "HG") p.band = 8; else if (m == "NG") p.band = 8; else if (m == "EU" || m == "6E") p.band = 8;
    return p;
}
// "key,value" lines (# comments); unknown keys ignored, out-of-range values refused (the default stays). Returns how many values were taken.
inline int parseParams(const std::string& text, Params& p) {
    int n = 0; size_t a = 0;
    while (a < text.size()) { size_t e = text.find('\n', a); if (e == std::string::npos) e = text.size(); std::string ln = text.substr(a, e - a); a = e + 1;
        while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back();
        if (ln.empty() || ln[0] == '#') continue;
        const size_t c = ln.find(','); if (c == std::string::npos) continue; const std::string k = ln.substr(0, c), v = ln.substr(c + 1);
        char* end = nullptr; const double x = std::strtod(v.c_str(), &end); if (!end || *end != 0 || !std::isfinite(x)) continue;
        if (k == "BAND" && x >= 2 && x <= 200) { p.band = (int)x; ++n; }
        else if (k == "RATIO" && x >= 1.3 && x <= 5) { p.ratioX = x; ++n; }
        else if (k == "MIN_AGE_S" && x >= 180 && x <= 3600) { p.minAgeMs = (long long)(x * 1000); ++n; }   // never under 3 min (his 3-min chart)
        else if (k == "ICE" && x >= 1.5 && x <= 10) { p.iceX = x; ++n; }
        else if (k == "REACH_ATR" && x >= 2 && x <= 20) { p.reachAtr = x; ++n; }
        else if (k == "ICE_MIN" && x >= 0 && x <= 100000) { p.iceMinLots = (long long)x; ++n; } }
    return n;
}

struct Ctx { int dir = 0; long long org = 0, ext = 0; long long id = 0; bool active = false; std::vector<long long> bo; long long vwap = 0; };   // (1.1.0) bo = the pivots the Rly / Cob broke, vwap = the session VWAP (ticks, 0 = none)   // the latest Rly / Cob (ticks); active = its pullback runs
struct Ord { int side; long long px, sz, tRest; int recentMoves; };
struct Book { long long bid = 0, ask = 0; double atr = 0; long long last = 0; std::vector<Ord> orders; };   // inside bid / offer (ticks), ATR (ticks)
enum Kind { EXIT = 1, ENT = 2 };
struct Zone {
    int kind = 0, side = 0, slot = 0; long long lo = 0, hi = 0; double ratio = 0; long long ageMs = 0; bool held = false, ice = false; long long absorbMs = 0;
    long long firstMs = 0, weakSince = -1, lots = 0, lotsTouch = -1, fillTouch = 0, cxlNear = 0; bool touched = false;
    std::string line1() const { char b[32]; std::snprintf(b, sizeof b, "%s %.1fx", kind == EXIT ? "EXIT" : "ENT", ratio); return b; }
    std::string line2() const { const long long ms = ice ? absorbMs : ageMs; std::string t = timeText(ms); return ice ? "ice " + t : held ? "held " + t : t; }
    static std::string timeText(long long ms) { const long long m = std::max(0LL, ms / 60000); char b[32]; if (m < 60) std::snprintf(b, sizeof b, "%lldm", m); else std::snprintf(b, sizeof b, "%lldh", m / 60); return b; }
};
struct Event { long long tMs; char what; Zone z; };   // A appear, H held, I ice, X gone (for the record / the nightly)

class Engine {
public:
    Params P;
    void setParams(const Params& p) { P = p; if (P.minAgeMs < 180000) P.minAgeMs = 180000; if (P.band < 1) P.band = 1; }
    void setContext(const Ctx& c) {
        if (c.id != ctx.id || c.dir != ctx.dir) { ent.clear(); iceTrack.clear(); }
        if (!c.active) ent.clear();
        ctx = c;
    }
    // a 3-min candle closed (ticks): EXIT zones beyond which it closed and ENT zones below which it closed are gone
    void onBarClose(long long tMs, long long c) {
        auto beyond = [&](const Zone& z) { return z.kind == EXIT ? (z.side == 1 ? c > z.hi : c < z.lo) : (z.side == 0 ? c < z.lo : c > z.hi); };
        for (std::vector<Zone>* V : { &exitZ, &ent }) for (size_t i = 0; i < V->size();) { if (beyond((*V)[i])) { ev.push_back(Event{ tMs, 'X', (*V)[i] }); V->erase(V->begin() + (long)i); } else ++i; }
        lastClose = c;
    }
    // fillAt(side, px) / cxlAt(side, px): TopBook's cumulative filled / cancelled lots at a price
    template <class FillFn, class CxlFn> void step(long long now, const Book& B, FillFn fillAt, CxlFn cxlAt) {
        if (lastStep >= 0 && now - lastStep < P.stepMs && now >= lastStep) return;
        lastStep = now; ++steps;
        if (B.bid <= 0 || B.ask <= 0 || B.ask < B.bid) return;
        const double atr = B.atr > 0 ? B.atr : 20.0; const long long reach = std::max<long long>(4LL * P.band, (long long)std::llround(P.reachAtr * atr));
        // the bands: real lots and their lots-weighted age, per side; and every lot shown (any age) for the ice rule
        std::map<long long, Agg> A[2];
        long long entReach = 0;   // (1.1.0) the ENT slots reach down to the origin / VWAP, which can lie beyond the EXIT reach
        if (ctx.active && ctx.dir != 0) { const long long ins = ctx.dir > 0 ? B.bid : B.ask; entReach = std::max(std::llabs(ins - ctx.org), ctx.vwap > 0 ? std::llabs(ins - ctx.vwap) : 0LL) + 2LL * P.band + (long long)std::llround(P.vwapAtr * atr); }
        const long long aggReach = std::max(reach, entReach) + (long long)P.behind * P.band;
        for (const Ord& o : B.orders) { if ((o.side != 0 && o.side != 1) || o.sz <= 0) continue;
            const long long ins = o.side == 0 ? B.bid : B.ask, d = o.side == 0 ? ins - o.px : o.px - ins;
            if (d < 0 || d > aggReach) continue;
            Agg& g = A[o.side][bandOf(o.px)]; g.all += o.sz;
            if (d < P.insideSkip || o.recentMoves >= P.quoteMoves || now - o.tRest < P.minAgeMs) continue;
            g.real += o.sz; g.ageSum += (double)o.sz * (double)(now - o.tRest); }
        // ---- EXIT: the side price is heading
        if (ctx.dir != 0) {
            const int s = ctx.dir > 0 ? 1 : 0; std::vector<Zone> cand;
            for (const auto& kv : A[s]) { const long long b = kv.first; const Agg& g = kv.second; if (g.real <= 0) continue;
                const long long lo = b * P.band, hi = lo + P.band - 1, ins = s == 1 ? B.ask : B.bid, d = s == 1 ? lo - ins : ins - hi;
                if (d > reach || (s == 1 ? hi < ins + P.insideSkip : lo > ins - P.insideSkip)) continue;
                const double r = ratioBehind(A[s], b, s == 1 ? +1 : -1); if (r < P.ratioX) continue;
                Zone z; z.kind = EXIT; z.side = s; z.lo = lo; z.hi = hi; z.ratio = r; z.lots = g.real; z.ageMs = (long long)(g.ageSum / (double)g.real); cand.push_back(z); }
            std::stable_sort(cand.begin(), cand.end(), [](const Zone& a, const Zone& b) { return a.ratio > b.ratio; });
            if ((int)cand.size() > P.maxExit) cand.resize((size_t)P.maxExit);
            merge(exitZ, cand, A[s], now, B, fillAt, cxlAt, P.maxExit);
        } else { for (const Zone& z : exitZ) ev.push_back(Event{ now, 'X', z }); exitZ.clear(); }
        // ---- ENT (1.1.0): three slots on the Rly / Cob's side - 1 = 38.2-61.8% back, 2 = 61.8% back to the origin (bands at a broken pivot
        // first: pullbacks tend to test a breakout bar), 3 = VWAP +- P.vwapAtr x ATR when VWAP lies inside the pullback; the best zone per slot
        if (ctx.active && ctx.dir != 0 && ctx.ext != ctx.org) {
            const int s = ctx.dir > 0 ? 0 : 1; const double span = (double)(ctx.ext - ctx.org);
            auto at = [&](double f) { return (long long)std::llround((double)ctx.ext - f * span); };
            struct Slot { int id; long long lo, hi; };
            std::vector<Slot> slots;
            { const long long a = at(P.areaLo), b = at(P.areaHi); slots.push_back(Slot{ 1, std::min(a, b), std::max(a, b) }); }
            { const long long a = at(P.areaHi), b = ctx.org; slots.push_back(Slot{ 2, std::min(a, b), std::max(a, b) }); }
            if (ctx.vwap > 0 && (ctx.dir > 0 ? (ctx.vwap > ctx.org && ctx.vwap < ctx.ext) : (ctx.vwap < ctx.org && ctx.vwap > ctx.ext))) {
                const long long w = std::max<long long>(1, (long long)std::llround(P.vwapAtr * atr)); slots.push_back(Slot{ 3, ctx.vwap - w, ctx.vwap + w }); }
            auto nearBo = [&](long long lo, long long hi) { for (long long v : ctx.bo) if (v >= lo - P.band && v <= hi + P.band) return true; return false; };
            std::vector<Zone> cand;
            for (const Slot& sl : slots) {
                std::vector<Zone> sc;
                for (long long b = bandOf(sl.lo); b <= bandOf(sl.hi); ++b) {
                    const long long lo = b * P.band, hi = lo + P.band - 1; auto it = A[s].find(b); const Agg g = it == A[s].end() ? Agg() : it->second;
                    IceT& t = iceTrack[b]; long long fills = 0; for (long long px = lo; px <= hi; ++px) fills += fillAt(s, px);
                    if (t.seen != steps) { t.seen = steps;   // a band shared by two slots is tracked once per step
                        if (!t.init) { t.init = true; t.fill0 = fills; }
                        t.maxShown = std::max(t.maxShown, g.all);
                        const long long sold0 = fills - t.fill0; if (sold0 > t.lastSold && t.firstFillMs < 0) t.firstFillMs = now; t.lastSold = sold0; }
                    const long long sold = fills - t.fill0;
                    const bool holding = lastClose == 0 || (s == 0 ? lastClose >= lo : lastClose <= hi);
                    Zone z; z.kind = ENT; z.side = s; z.lo = lo; z.hi = hi; z.slot = sl.id;
                    if (holding && t.maxShown > 0 && sold >= (long long)std::ceil(P.iceX * (double)t.maxShown) && sold >= P.iceMinLots) {
                        z.ice = true; z.ratio = (double)sold / (double)t.maxShown; z.absorbMs = t.firstFillMs >= 0 ? now - t.firstFillMs : 0; z.lots = sold; sc.push_back(z); continue; }
                    if (g.real <= 0) continue;
                    const double r = ratioBehind(A[s], b, s == 1 ? +1 : -1); if (r < P.ratioX) continue;
                    z.ratio = r; z.lots = g.real; z.ageMs = (long long)(g.ageSum / (double)g.real); sc.push_back(z); }
                const bool boFirst = sl.id == 2;
                std::stable_sort(sc.begin(), sc.end(), [&](const Zone& a, const Zone& b) {
                    if (a.ice != b.ice) return a.ice;
                    if (boFirst) { const bool na = nearBo(a.lo, a.hi), nb2 = nearBo(b.lo, b.hi); if (na != nb2) return na; }
                    return a.ratio > b.ratio; });
                for (const Zone& z : sc) { bool dup = false; for (const Zone& q : cand) if (q.lo == z.lo) dup = true; if (!dup) { cand.push_back(z); break; } } }
            if ((int)cand.size() > P.maxEnt) cand.resize((size_t)P.maxEnt);
            merge(ent, cand, A[s], now, B, fillAt, cxlAt, P.maxEnt);
        } else if (!ent.empty()) { for (const Zone& z : ent) ev.push_back(Event{ now, 'X', z }); ent.clear(); }
    }
    bool due(long long now) const { return lastStep < 0 || now - lastStep >= P.stepMs || now < lastStep; }
    std::vector<Zone> shown() const { std::vector<Zone> v = exitZ; v.insert(v.end(), ent.begin(), ent.end()); return v; }
    std::vector<Event> takeEvents() { std::vector<Event> v; v.swap(ev); return v; }
    void reset() { exitZ.clear(); ent.clear(); iceTrack.clear(); ev.clear(); lastStep = -1; lastClose = 0; ctx = Ctx(); }
    long long steps = 0;
    const Ctx& context() const { return ctx; }
private:
    struct Agg { long long real = 0, all = 0; double ageSum = 0; };
    struct IceT { bool init = false; long long fill0 = 0, maxShown = 0, firstFillMs = -1, lastSold = 0, seen = -1; };
    Ctx ctx; std::vector<Zone> exitZ, ent; std::map<long long, IceT> iceTrack; std::vector<Event> ev; long long lastStep = -1, lastClose = 0;
    long long bandOf(long long px) const { return px >= 0 ? px / P.band : -((-px + P.band - 1) / P.band); }
    // the band's real lots against the median of the P.behind bands behind it (dir +1 = higher prices behind an offer band, -1 = lower)
    double ratioBehind(const std::map<long long, Agg>& M, long long b, int dir) const {
        auto it = M.find(b); if (it == M.end() || it->second.real <= 0) return 0;
        std::vector<long long> v; for (int k = 1; k <= P.behind; ++k) { auto j = M.find(b + dir * k); v.push_back(j == M.end() ? 0 : j->second.real); }
        std::vector<long long> nzv; for (long long x : v) if (x > 0) nzv.push_back(x);
        if (nzv.size() < 3) return 0;   // too thin a book behind it to judge
        v.swap(nzv); std::sort(v.begin(), v.end());   // (1.1.0) the median of the bands that HAVE real orders: empty bands at the book's edge no longer make an ordinary band look big
        const double med = v.size() % 2 ? (double)v[v.size() / 2] : 0.5 * (double)(v[v.size() / 2 - 1] + v[v.size() / 2]);
        return med > 0 ? (double)it->second.real / med : 0; }
    // keep shown zones steady: a zone already shown stays (updated) while it still qualifies; one that stops qualifying waits P.removeMs;
    // pulled (half its lots cancelled while price was within P.approach ticks) waits the same; new zones fill free slots
    template <class FillFn, class CxlFn> void merge(std::vector<Zone>& cur, const std::vector<Zone>& cand, const std::map<long long, Agg>&, long long now, const Book& B, FillFn fillAt, CxlFn cxlAt, int maxN) {
        std::vector<Zone> out;
        for (Zone z : cur) {
            const Zone* c = nullptr; for (const Zone& q : cand) if (q.lo == z.lo && q.side == z.side) c = &q;
            const long long ins = z.side == 1 ? B.ask : B.bid, d = z.side == 1 ? z.lo - ins : ins - z.hi;
            long long fl = 0, cx = 0; for (long long px = z.lo; px <= z.hi; ++px) { fl += fillAt(z.side, px); cx += cxlAt(z.side, px); }
            if (!z.touched && d <= 0) { z.touched = true; z.lotsTouch = z.lots; z.fillTouch = fl; }
            if (z.kind == EXIT && z.touched && !z.held && z.lotsTouch > 0 && fl - z.fillTouch >= z.lotsTouch) { z.held = true; ev.push_back(Event{ now, 'H', z }); }
            bool pulled = false; if (d <= P.approach && d > 0) { if (z.cxlNear == 0) z.cxlNear = cx; else if (z.lots > 0 && cx - z.cxlNear >= z.lots / 2) pulled = true; } else z.cxlNear = 0;
            if (c && !pulled) { const bool wasIce = z.ice; z.ratio = c->ratio; z.lots = c->lots; z.ageMs = c->ageMs; z.ice = c->ice; z.absorbMs = c->absorbMs; z.slot = c->slot; z.weakSince = -1; if (z.ice && !wasIce) ev.push_back(Event{ now, 'I', z }); out.push_back(z); continue; }
            if (z.ice && !pulled) { out.push_back(z); continue; }   // an ice zone stays until a close below / the pullback ends
            if (z.weakSince < 0) z.weakSince = now;
            if (now - z.weakSince < P.removeMs) { out.push_back(z); continue; }
            ev.push_back(Event{ now, 'X', z }); }
        for (const Zone& q : cand) { if ((int)out.size() >= maxN) break; bool have = false; for (const Zone& z : out) if (z.lo == q.lo && z.side == q.side) have = true;
            if (have) continue;
            Zone z = q; z.firstMs = now; out.push_back(z); ev.push_back(Event{ now, q.ice ? 'I' : 'A', z }); }
        cur.swap(out);
    }
};
// the record line for the nightly: Z|ct_s|what|kind|side|lo|hi|ratio|age_s|held|ice|absorb_s|lots|ctx_dir|ctx_org|ctx_ext|slot (1.1.0: 0 EXIT, 1-3 ENT)
inline std::string recLine(long long ctS, const Event& e, const Ctx& c, double tick, int (*dec)(double)) {
    (void)dec; char b[300];
    std::snprintf(b, sizeof b, "Z|%lld|%c|%s|%d|%.8g|%.8g|%.2f|%lld|%d|%d|%lld|%lld|%d|%.8g|%.8g|%d", ctS, e.what, e.z.kind == EXIT ? "EXIT" : "ENT", e.z.side == 0 ? 1 : -1,
                  (double)e.z.lo * tick, (double)(e.z.hi + 1) * tick, e.z.ratio, e.z.ageMs / 1000, e.z.held ? 1 : 0, e.z.ice ? 1 : 0, e.z.absorbMs / 1000, e.z.lots, c.dir, (double)c.org * tick, (double)c.ext * tick, e.z.slot);
    return b;
}
} // namespace lqz
#endif
