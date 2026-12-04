#ifndef LS_LIQZONE_LOGIC_H
#define LS_LIQZONE_LOGIC_H
// LiqZoneLogic.h 1.3.0 (2026-12-02 21:21 CT, lsLimitProfile 2.76.0) -- see V13 below; 1.2.0 (2026-12-02 night, lsLimitProfile 2.75.0) -- see V12 below; 1.0.0 (2026-12-02, lsLimitProfile 2.73.0) -- the ENT / EXIT liquidity zones of the Limit Profile.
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
// V12 (1.2.0, Rassul 2026-12-02 20:57 CT "ok.. build . review and refine in the process. see if the time the liquidity is there makes it a good
// level for entry and/or exit also"; 20-day review of 233 turns from the CME order files, claude.ai/artifact/5SEveCd7XHTHo4A6FmdKz1, mockup
// claude.ai/artifact/RymonSxGEWLfmHZPdFc4uB): "2x the bands behind" sat at the turn no more often than chance in CL / GC / 6E / NG, so per market:
//   ENT   entRule 1 = the BIGGEST band of FRESH orders (rested 3 min .. P.freshMaxMs = 60 min) between the depth line and the origin; old orders
//         (60 min+) are not where pullbacks turned (4-15% at the turn vs 15-60% a few bands further). entRule 2 = no size box, iceberg only (NG);
//         3 = none (6E). Shown only once the pullback reached P.entDepth (ES 0.618, GC / HG / NG 0.382, CL any); never new ones inside a release
//         window (ctx.news, NewsWindow.h) or after P.entCutoffMin (GC / 6E 10:45). Goes SOLID when the market's read at the turn confirms it:
//         entConfirm 1 CL = defending orders filled there (real trading), 2 ES = sellers / buyers ran out (little traded there, then a 3-min close
//         back on the right side), 3 NG = iceberg, 4 HG = fresh orders stacking there (>= the zone's lots), 0 = a 3-min close back on the right side.
//   EXIT  exitRule 1 = the biggest band in reach (ES, HG, CL "?"), 2 = the biggest band of OLD orders (60 min+; 6E "?"), 0 = the 2x rule (GC, NG).
// One ENT and one EXIT zone (rules 1 / 2). Label: line 1 "ENT 1.8x" = its lots vs the median band in reach; line 2 = rested time.
// Replayed on the 20 days (refine step): the biggest fresh band sat at the turn CL 12 / 28, HG 9 / 15, GC 6 / 20 (GC 10 broken), ES 2 / 4 - the box
// marks where the liquidity is, the market's read decides it; so every size ENT shows "?" until the nightly proves it (ENT_TEST,0); NG's iceberg
// ENT (11 / 15) shows without "?".
// V13 (1.3.0, Rassul 2026-12-02 21:21 CT "i think this is good .. build .. you can further test and refine as part of the nightly process"; Mon 11-30 /
// Tue 12-01 check claude.ai/artifact/AfPrf6Z5qKzi7tvNaYG1H4): the biggest band in reach sat at the real wave end 7 / 41 times, past it 19 / 41 (price
// stopped short) and before it 8 / 41. So the EXIT is now the NEAREST qualifying band from price (P.exitPick 1): rules 1 / 2 = the first band
// >= 1.3x the median band in reach (6E: old orders), rule 0 = the first band >= P.ratioX (GC / NG 2x) - one zone. The old pick (the biggest) is
// kept as a SHADOW: record event 'S' (never drawn) each time it changes - always the pick NOT drawn, so the nightly (liq_zones 1.3.0) can keep
// scoring nearest vs biggest on both halves of the days and writes EXIT_PICK,0 (or back to 1) when one proves better.
namespace lqz {
// V14 (1.4.0, 2026-12-02 23:33 CT, Rassul "build" on the ES 12-01 mockup claude.ai/artifact/Df85Jd7SiYaWnZ2EXS9eDj; "i dont want bands, the entry and exit
// liquidity should be in the liquidity profile"; "identify entry of at least 38% retracement and up to 2 potential spots after a rly signal";
// "after the market starts pulling back you are to identify an exit level"; "i dont want too much computation power used for the profile"):
// ONE PRICE each, no bands. ENT rule 4 = S1 the biggest price 38.2-61.8% back, S2 the biggest price 61.8% back .. 15% past the origin (10 days,
// 960 Rlys: S1 34% turned vs 21% chance, 4x+ 78%); read once when the pullback starts and again once per closed 3-min candle (never per tick).
// EXIT rule 4 = the nearest price of EXIT_X (2.0) x the median price or more, beyond the pullback's extreme (up to the Rly extreme + 1.5 Rly sizes),
// V14d (2026-12-03 08:44 CT): EXIT rule 6 = E1 / E2, the two biggest prices (2.0x+ the median) beyond the Rly extreme up to the 200% extension, read once at the
// confirmed pullback, E1 = the nearer; each goes on a 3-min close beyond it. Rules 4 / 5 stay for the nightly to compare.
// V14c (2026-12-03 08:37 CT): the spots are named Lm1 / Lm2 and stay after the pullback ends - until the next Rly (or the same Rly's new extreme) or a 3-min close back beyond the origin.
// V14b: a spot shows only at 2.0x+ and is frozen once shown (read again per closed candle only while none shows).
// read ONCE when the pullback is confirmed (lsSweepCobZig 1.25.0 LRA_PBA_ fields 7-8) and frozen (26% turned vs 8% chance; GC 37/9, NG 35/12,
// CL 26/8, HG 26/8, ES 10/7 = "?"); EXIT rule 5 = the retest of the Rly's extreme (6E: 27% vs 17%). An EXIT goes on a 3-min close beyond it, a
// close back beyond the origin, an opposite Rly, or the next confirmed pullback's EXIT.
static const char* const VERSION = "1.5.1";   // V15b (2026-12-04 12:17 CT, Rassul "you are supposed to have values for vol, liq and gamma! you have nothing for gold"): a Rly still in play but first seen after its pullback ended (IRT restarted) gets its one read
// was static const char* const VERSION = "1.5.0";   // V15 (Rassul 2026-12-04 06:41-07:00 CT): ONE entry spot = the biggest resting level from the 38.2% retracement to the Rly origin; EXIT E1 / E2 kept (2 biggest, Rly extreme .. 200%); no minimum on either (was 5 nodes, 2.0x); the badge is price over ratio (lsLimitProfile 2.81.0 draws it)
// was VERSION = "1.4.0";   // V14 above
// was VERSION = "1.3.0";   // V13 above
// was VERSION = "1.2.0";   // V12 above
// was VERSION = "1.1.0";   // 1.1.0 (2026-12-02 18:13-18:36 CT "look for at least 2 entry spots, 1 that is at least 38% retracement and another one all the way down to around the origin, both may be around the breakout(s), and one more that could potentially be around vwap"; "the pullbacks have a tendency to retrace 38% or more and test at least a breakout bar, if not go even deeper"; "ok build"): ENT searched in 3 slots - 1 = 38.2-61.8% back, 2 = 61.8% back to the origin (bands at a broken pivot first), 3 = VWAP +-0.25 ATR when it lies inside the pullback; the best zone per slot (at most 3); nothing drawn for a slot without liquidity
// was VERSION = "1.0.0";

struct Params {
    double vwapAtr = 0.25;   // (1.1.0) slot 3 = VWAP +- this x ATR
    int band = 8; double ratioX = 2.0; long long minAgeMs = 180000; double iceX = 3.0; double reachAtr = 6.0; long long removeMs = 30000;
    int behind = 8; int maxExit = 2, maxEnt = 3; double areaLo = 0.382, areaHi = 0.618; int insideSkip = 2; int quoteMoves = 2; int approach = 3;
    long long stepMs = 5000; long long iceMinLots = 0;   // 0 = none beyond the ratio
    int entRule = 0, exitRule = 0, entConfirm = 0; double entDepth = 0.382; long long freshMaxMs = 3600000, oldMinMs = 3600000; int entCutoffMin = 0;
    bool exitTest = false, entTest = false, iceOn = true;   // V12: per market (forMarket); Test = shown with "?" (not proven yet)
    double exitX = 2.0, spotMinX = 2.0;   // V14b (23:42 CT "i dont want too much noise and constant updates"): a spot shows only at 2.0x+ (was 1.0)   // V14: EXIT rule 4 = the nearest price >= exitX x the median; ENT rule 4 spots shown at >= spotMinX x the median
    int exitPick = 1;   // V13: 1 = the nearest qualifying EXIT band, 0 = the biggest (the nightly may switch it: EXIT_PICK)
};
// per-market defaults (ticks): one band = about 2 points ES, 5 NQ, 0.08 CL, 1.0 GC, 0.004 HG, 0.008 NG, 0.0004 6E. The nightly (lra.liq_learn)
// may replace them through lsFlexLevels\LRA-LiqZone-<MKT>.csv (parseParams); the 3-min rest floor is never lowered.
inline Params forMarketV13(const std::string& m) {   // V14: the band rules (kept for tests and for the nightly to compare)
    Params p;
    if (m == "ES") p.band = 8; else if (m == "NQ") p.band = 20; else if (m == "CL") p.band = 8; else if (m == "GC") p.band = 10;
    else if (m == "HG") p.band = 8; else if (m == "NG") p.band = 8; else if (m == "EU" || m == "6E") p.band = 8;
    // V12 (20 days, 11-05 .. 12-01): ES worked 7 / 7 at 62%+, ran-out sellers 8 / 14 vs heavy 0 / 4; CL shallow ok, fills 8 / 14 vs thin 0 / 8;
    // GC before 10:45 14 / 26 vs 0 / 2; HG stacking 6 / 10 vs 3 / 12; NG iceberg 11 / 15 vs 4 / 10; 6E: size never marked the turn
    if (m == "ES") { p.entRule = 1; p.entDepth = 0.618; p.entConfirm = 2; p.entTest = true; p.exitRule = 1; p.iceOn = false; p.maxExit = 1; }
    else if (m == "CL") { p.entRule = 1; p.entDepth = 0.0; p.entConfirm = 1; p.entTest = true; p.exitRule = 1; p.exitTest = true; p.iceOn = false; p.maxExit = 1; }
    else if (m == "GC") { p.entRule = 1; p.entDepth = 0.382; p.entConfirm = 0; p.entTest = true; p.entCutoffMin = 645; p.exitRule = 0; p.iceOn = true; }
    else if (m == "HG") { p.entRule = 1; p.entDepth = 0.382; p.entConfirm = 4; p.entTest = true; p.exitRule = 1; p.iceOn = true; p.maxExit = 1; }
    else if (m == "NG") { p.entRule = 2; p.entDepth = 0.382; p.entConfirm = 3; p.exitRule = 0; p.ratioX = 2.0; }
    else if (m == "EU" || m == "6E") { p.entRule = 3; p.entCutoffMin = 645; p.exitRule = 2; p.exitTest = true; p.iceOn = false; p.maxExit = 1; }
    else if (m == "NQ") { p.entRule = 1; p.entDepth = 0.382; p.entConfirm = 2; p.entTest = true; p.exitRule = 1; p.exitTest = true; p.iceOn = false; p.maxExit = 1; }
    return p;
}
inline Params forMarket(const std::string& m) {
    Params p = forMarketV13(m);
    // V14: one price each for every market (the band rules above stay for the nightly to compare / switch back through ENT_RULE / EXIT_RULE)
    p.entRule = 4; p.entTest = !(m == "CL" || m == "GC" || m == "HG" || m == "NG");   // S1 beat chance in CL GC HG NG; ES / 6E / NQ not yet ("?")
    p.exitRule = 6; p.exitTest = true; p.maxEnt = 2;   // V14d (Rassul 2026-12-03 08:40-08:44 CT "for exit you can use 2 levels, the most amount of liquidity above the rally ... call it E1 and E2", "lets update to 200", "just build"): E1 / E2 = the two biggest prices beyond the Rly extreme up to the 200% extension, every market, "?" until tested
    // was p.exitRule = (m == "EU" || m == "6E") ? 5 : 4; p.exitTest = (m == "ES" || m == "NQ"); p.maxEnt = 2;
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
        else if (k == "ICE_MIN" && x >= 0 && x <= 100000) { p.iceMinLots = (long long)x; ++n; }
        else if (k == "ENT_RULE" && x >= 0 && x <= 4 && x == std::floor(x)) { p.entRule = (int)x; ++n; }   // V12: the nightly can switch a market's rule (V14: + 4 one price)
        else if (k == "EXIT_RULE" && x >= 0 && x <= 6 && x == std::floor(x)) { p.exitRule = (int)x; ++n; }   // V14: + 4 nearest price, 5 retest of the extreme
        else if (k == "EXIT_X" && x >= 1.3 && x <= 6) { p.exitX = x; ++n; }
        else if (k == "SPOT_MIN_X" && x >= 0 && x <= 6) { p.spotMinX = x; ++n; }
        else if (k == "ENT_CONFIRM" && x >= 0 && x <= 4 && x == std::floor(x)) { p.entConfirm = (int)x; ++n; }
        else if (k == "ENT_DEPTH" && x >= 0 && x <= 0.9) { p.entDepth = x; ++n; }
        else if (k == "FRESH_MAX_S" && x >= 600 && x <= 14400) { p.freshMaxMs = (long long)(x * 1000); ++n; }
        else if (k == "OLD_MIN_S" && x >= 600 && x <= 28800) { p.oldMinMs = (long long)(x * 1000); ++n; }
        else if (k == "ENT_CUTOFF_MIN" && x >= 0 && x <= 960 && x == std::floor(x)) { p.entCutoffMin = (int)x; ++n; }
        else if (k == "EXIT_TEST" && (x == 0 || x == 1)) { p.exitTest = x == 1; ++n; }
        else if (k == "ENT_TEST" && (x == 0 || x == 1)) { p.entTest = x == 1; ++n; }
        else if (k == "EXIT_PICK" && (x == 0 || x == 1)) { p.exitPick = (int)x; ++n; } }
    return n;
}

struct Ctx { long long pext = 0; bool pconf = false;   // V14: the pullback's extreme and whether it is confirmed (the next wave started)
    int dir = 0; long long org = 0, ext = 0; long long id = 0; bool active = false; std::vector<long long> bo; long long vwap = 0; int ctMin = -1; bool news = false; };   // V12: ctMin = minute of the day (CT), news = inside a release window   // (1.1.0) bo = the pivots the Rly / Cob broke, vwap = the session VWAP (ticks, 0 = none)   // the latest Rly / Cob (ticks); active = its pullback runs
struct Ord { int side; long long px, sz, tRest; int recentMoves; };
struct Book { long long bid = 0, ask = 0; double atr = 0; long long last = 0; std::vector<Ord> orders; };   // inside bid / offer (ticks), ATR (ticks)
enum Kind { EXIT = 1, ENT = 2 };
struct Zone {
    int kind = 0, side = 0, slot = 0; long long lo = 0, hi = 0; double ratio = 0; long long ageMs = 0; bool held = false, ice = false; long long absorbMs = 0;
    long long firstMs = 0, weakSince = -1, lots = 0, lotsTouch = -1, fillTouch = 0, cxlNear = 0; bool touched = false;
    bool confirmed = false, test = false, thin = true; long long fill0 = -1;
    long long fail = 0; int dir = 0; bool retest = false;   // V14: a 3-min close beyond fail (the Rly's origin) ends the EXIT; dir = its Rly; retest = rule 5   // V12: confirmed = the market's read at the turn (solid); test = "?" (not proven)
    bool solid() const { return held || ice || confirmed; }
    std::string line1() const { char b[32];
        if (retest) std::snprintf(b, sizeof b, "EXIT%s", test ? "?" : "");
        else if (kind == EXIT && slot >= 1 && lo == hi) std::snprintf(b, sizeof b, "E%d %.1fx%s", slot, ratio, test ? "?" : "");   // V14d: E1 / E2
        else if (kind == ENT && slot >= 1 && lo == hi) std::snprintf(b, sizeof b, "Lm%d %.1fx%s", slot, ratio, test ? "?" : "");   // V14: one price = a spot (V14c: named Lm1 / Lm2, Rassul 08:37 CT "so call it Lm1 and Lm2")
        else std::snprintf(b, sizeof b, "%s %.1fx%s", kind == EXIT ? "EXIT" : "ENT", ratio, test ? "?" : "");
        return b; }
    std::string line2() const { if (retest) return "retest"; const long long ms = ice ? absorbMs : ageMs; std::string t = timeText(ms); return ice ? "ice " + t : held ? "held " + t : t; }
    static std::string timeText(long long ms) { const long long m = std::max(0LL, ms / 60000); char b[32]; if (m < 60) std::snprintf(b, sizeof b, "%lldm", m); else std::snprintf(b, sizeof b, "%lldh", m / 60); return b; }
};
struct Event { long long tMs; char what; Zone z; };   // A appear, H held, I ice, C confirmed (V12), X gone, S shadow EXIT = the biggest band, not drawn (V13) (for the record / the nightly)

class Engine {
public:
    Params P;
    void setParams(const Params& p) { P = p; if (P.minAgeMs < 180000) P.minAgeMs = 180000; if (P.band < 1) P.band = 1; }
    void setContext(const Ctx& c) {
        if (c.id != ctx.id || c.dir != ctx.dir) { ent.clear(); iceTrack.clear(); }
        if (!c.active && P.entRule != 4) ent.clear();   // V14c: Lm1 / Lm2 stay after the pullback ends (until the next Rly or a close back beyond the origin)
        ctx = c;
    }
    // a 3-min candle closed (ticks): EXIT zones beyond which it closed and ENT zones below which it closed are gone
    void onBarClose(long long tMs, long long c) {
        auto beyond = [&](const Zone& z) { return z.kind == EXIT ? (z.side == 1 ? c > z.hi : c < z.lo) : (z.side == 0 ? c < z.lo : c > z.hi); };
        auto failed = [&](const Zone& z) { return z.fail > 0 && (z.dir > 0 ? c < z.fail : c > z.fail); };   // V14: back beyond the Rly's origin
        for (std::vector<Zone>* V : { &exitZ, &ent }) for (size_t i = 0; i < V->size();) { if (beyond((*V)[i]) || failed((*V)[i])) { ev.push_back(Event{ tMs, 'X', (*V)[i] }); V->erase(V->begin() + (long)i); } else ++i; }
        // V12: ENT confirmed by a 3-min close back on the right side after price traded into it (rule 0), and for ES (rule 2) only when little traded there
        for (Zone& z : ent) if (!z.confirmed && z.touched && (P.entConfirm == 0 || (P.entConfirm == 2 && z.thin))) {
            const bool right = z.side == 0 ? c > z.hi : c < z.lo; if (right) { z.confirmed = true; ev.push_back(Event{ tMs, 'C', z }); } }
        lastClose = c; ++barN;
    }
    // fillAt(side, px) / cxlAt(side, px): TopBook's cumulative filled / cancelled lots at a price
    template <class FillFn, class CxlFn> void step(long long now, const Book& B, FillFn fillAt, CxlFn cxlAt) {
        if (lastStep >= 0 && now - lastStep < P.stepMs && now >= lastStep) return;
        lastStep = now; ++steps;
        if (B.bid <= 0 || B.ask <= 0 || B.ask < B.bid) return;
        const double atr = B.atr > 0 ? B.atr : 20.0; const long long reach = std::max<long long>(4LL * P.band, (long long)std::llround(P.reachAtr * atr));
        if (P.exitRule >= 4 || P.entRule == 4) { onePrice(now, B); if (P.exitRule >= 4 && P.entRule == 4) return; }   // V14: one price each (no bands)
        // the bands: real lots and their lots-weighted age, per side; and every lot shown (any age) for the ice rule
        std::map<long long, Agg> A[2];
        long long entReach = 0;   // (1.1.0) the ENT slots reach down to the origin / VWAP, which can lie beyond the EXIT reach
        if (ctx.active && ctx.dir != 0) { const long long ins = ctx.dir > 0 ? B.bid : B.ask; entReach = std::max(std::llabs(ins - ctx.org), ctx.vwap > 0 ? std::llabs(ins - ctx.vwap) : 0LL) + 2LL * P.band + (long long)std::llround(P.vwapAtr * atr); }
        const long long aggReach = std::max(reach, entReach) + (long long)P.behind * P.band;
        for (const Ord& o : B.orders) { if ((o.side != 0 && o.side != 1) || o.sz <= 0) continue;
            const long long ins = o.side == 0 ? B.bid : B.ask, d = o.side == 0 ? ins - o.px : o.px - ins;
            if (d < 0 || d > aggReach) continue;
            Agg& g = A[o.side][bandOf(o.px)]; g.all += o.sz;
            if (d < P.insideSkip || o.recentMoves >= P.quoteMoves) continue;
            const long long age = now - o.tRest;
            if (age < P.minAgeMs) { g.newl += o.sz; continue; }   // V12: fresh orders still under 3 min (the HG stacking read)
            g.real += o.sz; g.ageSum += (double)o.sz * (double)age;
            if (age <= P.freshMaxMs) { g.fresh += o.sz; g.freshAge += (double)o.sz * (double)age; }   // V12: entries = fresh orders
            if (age >= P.oldMinMs) { g.old += o.sz; g.oldAge += (double)o.sz * (double)age; } }    // V12: exits (6E) = old orders
        // ---- EXIT: the side price is heading
        if (P.exitRule >= 4) {   // V14: done in onePrice()
        } else if (ctx.dir != 0 && (P.exitRule == 1 || P.exitRule == 2)) {   // V12: the biggest (old) band in reach, one zone
            const int s = ctx.dir > 0 ? 1 : 0; std::vector<Zone> cand; std::vector<long long> all; struct Bd { long long b, L, d; const Agg* g; }; std::vector<Bd> in;
            for (const auto& kv : A[s]) { const long long b = kv.first; const Agg& g = kv.second; const long long L = P.exitRule == 2 ? g.old : g.real; if (L <= 0) continue;
                const long long lo = b * P.band, hi = lo + P.band - 1, ins = s == 1 ? B.ask : B.bid, d = s == 1 ? lo - ins : ins - hi;
                if (d > reach || (s == 1 ? hi < ins + P.insideSkip : lo > ins - P.insideSkip)) continue;
                all.push_back(L); in.push_back(Bd{ b, L, d, &g }); }
            if (all.size() >= 3) { std::sort(all.begin(), all.end()); const double med = all.size() % 2 ? (double)all[all.size() / 2] : 0.5 * (double)(all[all.size() / 2 - 1] + all[all.size() / 2]);
                auto mkZ = [&](const Bd& x) { Zone z; z.kind = EXIT; z.side = s; z.lo = x.b * P.band; z.hi = z.lo + P.band - 1; z.ratio = med > 0 ? (double)x.L / med : 0; z.lots = x.L; z.test = P.exitTest;
                    z.ageMs = P.exitRule == 2 ? (long long)(x.g->oldAge / (double)x.L) : (long long)(x.g->ageSum / (double)x.g->real); return z; };
                const Bd* big = nullptr; const Bd* nearest = nullptr;   // V13: the biggest band (shadow) and the nearest band >= 1.3x (drawn)
                for (const Bd& x : in) { if (!big || x.L > big->L) big = &x; if (med > 0 && (double)x.L / med >= 1.3 && (!nearest || x.d < nearest->d)) nearest = &x; }
                const Bd* pick = P.exitPick == 1 ? nearest : (big && med > 0 && (double)big->L / med >= 1.3 ? big : nullptr);
                if (pick) cand.push_back(mkZ(*pick));
                const Bd* other = P.exitPick == 1 ? (big && med > 0 && (double)big->L / med >= 1.3 ? big : nullptr) : nearest;   // the pick NOT drawn = the shadow
                if (other && !ctx.news) shadow(now, mkZ(*other)); }
            if (!ctx.news) merge(exitZ, cand, A[s], now, B, fillAt, cxlAt, 1);
        } else if (ctx.dir != 0 && P.exitRule == 3) { for (const Zone& z : exitZ) ev.push_back(Event{ now, 'X', z }); exitZ.clear();
        } else if (ctx.dir != 0) {
            const int s = ctx.dir > 0 ? 1 : 0; std::vector<Zone> cand;
            for (const auto& kv : A[s]) { const long long b = kv.first; const Agg& g = kv.second; if (g.real <= 0) continue;
                const long long lo = b * P.band, hi = lo + P.band - 1, ins = s == 1 ? B.ask : B.bid, d = s == 1 ? lo - ins : ins - hi;
                if (d > reach || (s == 1 ? hi < ins + P.insideSkip : lo > ins - P.insideSkip)) continue;
                const double r = ratioBehind(A[s], b, s == 1 ? +1 : -1); if (r < P.ratioX) continue;
                Zone z; z.kind = EXIT; z.side = s; z.lo = lo; z.hi = hi; z.ratio = r; z.lots = g.real; z.ageMs = (long long)(g.ageSum / (double)g.real); cand.push_back(z); }
            std::stable_sort(cand.begin(), cand.end(), [](const Zone& a, const Zone& b) { return a.ratio > b.ratio; });
            int keep = P.maxExit;
            { const long long ins = s == 1 ? B.ask : B.bid; Zone strongest; const bool any = !cand.empty(); if (any) strongest = cand[0];
              std::vector<Zone> byNear = cand; std::stable_sort(byNear.begin(), byNear.end(), [&](const Zone& a, const Zone& b) { return (s == 1 ? a.lo - ins : ins - a.hi) < (s == 1 ? b.lo - ins : ins - b.hi); });
              if (P.exitPick == 1) { cand = byNear; keep = 1; if (any && !ctx.news) shadow(now, strongest); }   // V13: the nearest 2x band, one zone; the strongest = shadow
              else if (any && !ctx.news) shadow(now, byNear[0]); }                                                // EXIT_PICK,0: the strongest drawn, the nearest = shadow
            if ((int)cand.size() > keep) cand.resize((size_t)keep);
            for (Zone& z : cand) z.test = P.exitTest;
            if (!ctx.news) merge(exitZ, cand, A[s], now, B, fillAt, cxlAt, keep);
        } else { for (const Zone& z : exitZ) ev.push_back(Event{ now, 'X', z }); exitZ.clear(); }
        // ---- ENT (1.1.0): three slots on the Rly / Cob's side - 1 = 38.2-61.8% back, 2 = 61.8% back to the origin (bands at a broken pivot
        // first: pullbacks tend to test a breakout bar), 3 = VWAP +- P.vwapAtr x ATR when VWAP lies inside the pullback; the best zone per slot
        if (P.entRule == 4) {   // V14: done in onePrice()
        } else if (ctx.active && ctx.dir != 0 && ctx.ext != ctx.org && P.entRule != 0) { entV12(now, B, A, atr, fillAt, cxlAt);
        } else if (ctx.active && ctx.dir != 0 && ctx.ext != ctx.org) {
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
            if (!ctx.news) merge(ent, cand, A[s], now, B, fillAt, cxlAt, P.maxEnt);
        } else if (!ent.empty()) { for (const Zone& z : ent) ev.push_back(Event{ now, 'X', z }); ent.clear(); }
    }
    // V14: whether the next step will walk the book (the host copies the orders only then - otherwise a step costs next to nothing)
    bool needsBook() const {
        if (!(P.exitRule >= 4 && P.entRule == 4)) return true;   // a band rule walks the book every step
        const long long span = std::llabs(ctx.ext - ctx.org);
        const bool ex = ctx.dir != 0 && ctx.pconf && ctx.pext > 0 && span > 0 && ctx.id != exCtx && !ctx.news;
        const bool en = (ctx.active || ctx.id != entCtx) /* V15b: a Rly first seen after its pullback ended gets its one read */ && ctx.dir != 0 && span > 0 && !ctx.news && !(P.entCutoffMin > 0 && ctx.ctMin >= P.entCutoffMin) && !(ctx.id == entCtx && (barN == entBar || entFound));
        return ex || en; }
    bool due(long long now) const { return lastStep < 0 || now - lastStep >= P.stepMs || now < lastStep; }
    std::vector<Zone> shown() const { std::vector<Zone> v = exitZ; v.insert(v.end(), ent.begin(), ent.end()); return v; }
    std::vector<Event> takeEvents() { std::vector<Event> v; v.swap(ev); return v; }
    void reset() { exitZ.clear(); ent.clear(); iceTrack.clear(); ev.clear(); lastStep = -1; lastClose = 0; ctx = Ctx(); shadowLo = -1; shadowSide = -1; exCtx = -1; entCtx = -1; entBar = -1; scans = 0; entFound = false; }
    long long scans = 0;   // V14: how many times the book was walked for a one-price read (once per pullback start / confirm / closed candle)
    long long steps = 0;
    const Ctx& context() const { return ctx; }
private:
    struct Agg { long long real = 0, all = 0, fresh = 0, old = 0, newl = 0; double ageSum = 0, freshAge = 0, oldAge = 0; };
    struct IceT { bool init = false; long long fill0 = 0, maxShown = 0, firstFillMs = -1, lastSold = 0, seen = -1; };
    Ctx ctx; std::vector<Zone> exitZ, ent; std::map<long long, IceT> iceTrack; std::vector<Event> ev; long long lastStep = -1, lastClose = 0;
    long long shadowLo = -1; int shadowSide = -1; long long shadowCtx = -1;   // V13: the last shadow recorded (one 'S' line per new biggest band)
    void shadow(long long now, const Zone& z) { if (z.lo == shadowLo && z.side == shadowSide && ctx.id == shadowCtx) return; shadowLo = z.lo; shadowSide = z.side; shadowCtx = ctx.id; Zone q = z; q.firstMs = now; ev.push_back(Event{ now, 'S', q }); }
    long long exCtx = -1, entCtx = -1, entBar = -1, barN = 0; bool entFound = false;   // V14: the Rly whose EXIT / spots were read, the closed-candle count at the last spot read
    // V14 ONE PRICE: the resting lots per price on one side between lo and hi (orders resting P.minAgeMs+, not being moved), lots-weighted age
    struct Node { long long px, lots; double ageSum; };
    std::vector<Node> nodes(long long now, const Book& B, int s, long long lo, long long hi) { ++scans;
        std::map<long long, Node> M;
        for (const Ord& o : B.orders) { if (o.side != s || o.sz <= 0 || o.px < lo || o.px > hi || o.recentMoves >= P.quoteMoves) continue;
            const long long age = now - o.tRest; if (age < P.minAgeMs) continue;
            Node& n = M[o.px]; n.px = o.px; n.lots += o.sz; n.ageSum += (double)o.sz * (double)age; }
        std::vector<Node> v; v.reserve(M.size()); for (const auto& kv : M) v.push_back(kv.second); return v; }
    static double medianOf(const std::vector<Node>& v) { std::vector<long long> a; for (const Node& n : v) a.push_back(n.lots); if (a.empty()) return 0; std::sort(a.begin(), a.end());
        return a.size() % 2 ? (double)a[a.size() / 2] : 0.5 * (double)(a[a.size() / 2 - 1] + a[a.size() / 2]); }
    void dropAll(std::vector<Zone>& V, long long now) { for (const Zone& z : V) ev.push_back(Event{ now, 'X', z }); V.clear(); }
    void onePrice(long long now, const Book& B) {
        const long long span = std::llabs(ctx.ext - ctx.org);
        // EXIT: an opposite Rly ends it; read once per Rly when its pullback is confirmed, then frozen
        if (P.exitRule >= 4) {
            if (!exitZ.empty() && ctx.dir != 0 && exitZ[0].dir != ctx.dir) dropAll(exitZ, now);
            if (ctx.dir != 0 && ctx.pconf && ctx.pext > 0 && span > 0 && ctx.id != exCtx && !ctx.news) { exCtx = ctx.id;
                const int s = ctx.dir > 0 ? 1 : 0; Zone z; bool ok = false;
                std::vector<Zone> two;   // V14d rule 6: E1 / E2
                if (P.exitRule == 6) { const long long far = ctx.org + ctx.dir * 2 * span, lo = ctx.dir > 0 ? ctx.ext + 1 : far, hi = ctx.dir > 0 ? far : ctx.ext - 1;
                    std::vector<Node> v = nodes(now, B, s, std::min(lo, hi), std::max(lo, hi));
                    if (!v.empty()) { const double med = medianOf(v);   // V15 (Rassul 2026-12-04 06:59 CT "no [minimum] since they are the biggest nodes anyway"): no minimum (was 5 nodes, spotMinX)
                        std::stable_sort(v.begin(), v.end(), [](const Node& a, const Node& b) { return a.lots > b.lots; });
                        for (size_t q = 0; q < v.size() && two.size() < 2; ++q) { const Node& n = v[q]; if (med <= 0) break;
                            Zone e; e.lo = e.hi = n.px; e.ratio = (double)n.lots / med; e.lots = n.lots; e.ageMs = (long long)(n.ageSum / (double)n.lots); two.push_back(e); }
                        std::stable_sort(two.begin(), two.end(), [&](const Zone& a, const Zone& b) { return (a.lo - ctx.ext) * ctx.dir < (b.lo - ctx.ext) * ctx.dir; });   // E1 = the nearer
                        for (size_t q = 0; q < two.size(); ++q) two[q].slot = (int)q + 1; }
                    ok = !two.empty(); }
                else if (P.exitRule == 5) { z.lo = z.hi = ctx.ext; z.retest = true; ok = (ctx.ext - ctx.pext) * ctx.dir > 0; }
                else { const long long far = ctx.ext + ctx.dir * (span + span / 2), lo = ctx.dir > 0 ? ctx.pext + 1 : far, hi = ctx.dir > 0 ? far : ctx.pext - 1;
                    const std::vector<Node> v = nodes(now, B, s, std::min(lo, hi), std::max(lo, hi));
                    if (v.size() >= 5) { const double med = medianOf(v); const Node* best = nullptr;
                        for (const Node& n : v) if (med > 0 && (double)n.lots >= P.exitX * med - 1e-9 && (!best || (n.px - ctx.pext) * ctx.dir < (best->px - ctx.pext) * ctx.dir)) best = &n;
                        if (best) { z.lo = z.hi = best->px; z.ratio = (double)best->lots / med; z.lots = best->lots; z.ageMs = (long long)(best->ageSum / (double)best->lots); ok = true; } } }
                if (two.empty() && ok) two.push_back(z);
                if (ok) { dropAll(exitZ, now); for (Zone e : two) { e.kind = EXIT; e.side = s; e.dir = ctx.dir; e.fail = ctx.org; e.test = P.exitTest; e.firstMs = now; exitZ.push_back(e); ev.push_back(Event{ now, 'A', e }); } } } }
        // ENT S1 / S2: while the pullback runs; read when it starts and once per closed 3-min candle after
        if (P.entRule == 4) {
            if (!(ctx.dir != 0 && span > 0) || ctx.news || (P.entCutoffMin > 0 && ctx.ctMin >= P.entCutoffMin)) { if (!ent.empty()) dropAll(ent, now); return; }
            if (!ctx.active && ctx.id == entCtx) return;   // V15b (2026-12-04 12:17 CT, GC after a restart: nothing shown) a Rly seen for the FIRST time after its pullback ended (a restart) is read once; V14c (Rassul 08:37 CT "keep it until the next rally or as long as the current rly is still in play"): the pullback ended - Lm1 / Lm2 stay, no new read
            if (ctx.id == entCtx && (barN == entBar || entFound)) return;   // V14b: frozen once a spot is shown (no updates during the pullback)
            if (ctx.id != entCtx) entFound = false;
            entCtx = ctx.id; entBar = barN;
            const int s = ctx.dir > 0 ? 0 : 1; const double sp = (double)span;
            auto at = [&](double f) { return ctx.ext - ctx.dir * (long long)std::llround(f * sp); };
            const long long a1 = at(0.382), b2 = at(1.0);   // V15 (Rassul 2026-12-04 06:41-06:51 CT "the 1 biggest liquidity level at or below 38% to 0%", "between a 38 to 100% retracement"): ONE spot, 38.2% .. the origin (was Lm1 38.2-61.8% + Lm2 61.8-115%)
            const std::vector<Node> v = nodes(now, B, s, std::min(a1, b2), std::max(a1, b2));
            std::vector<Zone> cand;
            if (!v.empty()) { const double med = medianOf(v);   // V15: no minimum (was 5 nodes and spotMinX x the median)
                for (int slot = 1; slot <= 1; ++slot) { const Node* best = nullptr;
                    for (const Node& n : v) { const double r = (double)(ctx.ext - n.px) * ctx.dir / sp;
                        if (r >= 0.382 - 1e-9 && r <= 1.0 + 1e-9) if (!best || n.lots > best->lots) best = &n; }
                    if (best && med > 0) { Zone z; z.kind = ENT; z.side = s; z.slot = slot; z.lo = z.hi = best->px; z.ratio = (double)best->lots / med;
                        z.lots = best->lots; z.ageMs = (long long)(best->ageSum / (double)best->lots); z.test = P.entTest; z.dir = ctx.dir; z.fail = ctx.org; cand.push_back(z); } } }
            std::vector<Zone> out;   // keep a spot that did not move (no new 'A' line); record the changes
            for (const Zone& z : ent) { bool keep = false; for (const Zone& q : cand) if (q.slot == z.slot && q.lo == z.lo) keep = true; if (!keep) ev.push_back(Event{ now, 'X', z }); }
            for (Zone q : cand) { bool had = false; for (const Zone& z : ent) if (q.slot == z.slot && q.lo == z.lo) { had = true; q.firstMs = z.firstMs; }
                if (!had) { q.firstMs = now; ev.push_back(Event{ now, 'A', q }); } out.push_back(q); }
            ent.swap(out); if (!cand.empty()) entFound = true; }
    }
    long long bandOf(long long px) const { return px >= 0 ? px / P.band : -((-px + P.band - 1) / P.band); }
    // V12 ENT: shown once the pullback reached P.entDepth; rule 1 = the biggest band of fresh orders between the depth line and the origin (one zone),
    // rule 2 = iceberg only (sold >= P.iceX x the most shown while holding), rule 3 = none. No new ones in a release window or after the cutoff.
    template <class FillFn, class CxlFn> void entV12(long long now, const Book& B, std::map<long long, Agg>* A, double atr, FillFn fillAt, CxlFn cxlAt) {
        (void)atr; const int s = ctx.dir > 0 ? 0 : 1; const double span = (double)(ctx.ext - ctx.org);
        if (P.entRule == 3) { for (const Zone& z : ent) ev.push_back(Event{ now, 'X', z }); ent.clear(); return; }
        const long long ins = s == 0 ? B.bid : B.ask; const double retr = (double)(ctx.ext - ins) / span;   // 0 at the extreme, 1 at the origin
        const bool gateOk = retr >= P.entDepth - 1e-9 && !ctx.news && !(P.entCutoffMin > 0 && ctx.ctMin >= P.entCutoffMin);
        const double f0 = P.entDepth > 0 ? P.entDepth : 0.15;
        const long long aPx = (long long)std::llround((double)ctx.ext - f0 * span), lo = std::min(aPx, ctx.org) - P.band, hi = std::max(aPx, ctx.org) + P.band;
        std::vector<Zone> cand;
        if (gateOk) {
            std::vector<long long> all; long long bestB = 0, bestL = 0; const Agg* best = nullptr; std::vector<Zone> iceC;
            for (long long b = bandOf(lo); b <= bandOf(hi); ++b) { auto it = A[s].find(b); const Agg g = it == A[s].end() ? Agg() : it->second;
                const long long blo = b * P.band, bhi = blo + P.band - 1;
                if (P.entRule == 2 || P.iceOn) {   // iceberg (NG only; GC / HG too since 12-01: their best shorts were icebergs, 2 / 3 each over 20 days)
                    IceT& t = iceTrack[b]; long long fills = 0; for (long long px = blo; px <= bhi; ++px) fills += fillAt(s, px);
                    if (t.seen != steps) { t.seen = steps; if (!t.init) { t.init = true; t.fill0 = fills; } t.maxShown = std::max(t.maxShown, g.all);
                        const long long sold0 = fills - t.fill0; if (sold0 > t.lastSold && t.firstFillMs < 0) t.firstFillMs = now; t.lastSold = sold0; }
                    const long long sold = fills - t.fill0; const bool holding = lastClose == 0 || (s == 0 ? lastClose >= blo : lastClose <= bhi);
                    if (holding && t.maxShown > 0 && sold >= (long long)std::ceil(P.iceX * (double)t.maxShown) && sold >= P.iceMinLots) {
                        Zone z; z.kind = ENT; z.side = s; z.lo = blo; z.hi = bhi; z.ice = true; z.ratio = (double)sold / (double)t.maxShown; z.absorbMs = t.firstFillMs >= 0 ? now - t.firstFillMs : 0; z.lots = sold; z.test = P.entTest;
                        z.slot = slotOf(blo, bhi, span); z.test = P.entRule == 2 ? P.entTest : false; iceC.push_back(z); }
                    if (P.entRule == 2) continue; }
                if (g.fresh <= 0) continue;
                all.push_back(g.fresh); if (g.fresh > bestL) { bestL = g.fresh; bestB = b; best = &it->second; } }
            if (P.entRule == 1 && best && all.size() >= 3) { std::sort(all.begin(), all.end());
                const double med = all.size() % 2 ? (double)all[all.size() / 2] : 0.5 * (double)(all[all.size() / 2 - 1] + all[all.size() / 2]); const double r = med > 0 ? (double)bestL / med : 0;
                if (r >= 1.3) { Zone z; z.kind = ENT; z.side = s; z.lo = bestB * P.band; z.hi = z.lo + P.band - 1; z.ratio = r; z.lots = bestL; z.ageMs = (long long)(best->freshAge / (double)bestL);
                    z.test = P.entTest; z.slot = slotOf(z.lo, z.hi, span); cand.push_back(z); } }
            if (!iceC.empty()) { std::stable_sort(iceC.begin(), iceC.end(), [](const Zone& a, const Zone& b) { return a.ratio > b.ratio; }); cand.assign(1, iceC[0]); }   // an iceberg beats size
            if (!cand.empty() && cand[0].ice) for (size_t i = 0; i < ent.size();) { if (!ent[i].ice) { ev.push_back(Event{ now, 'X', ent[i] }); ent.erase(ent.begin() + (long)i); } else ++i; }   // an iceberg replaces a size box at once
            merge(ent, cand, A[s], now, B, fillAt, cxlAt, 1);
        } else if (!ent.empty()) { std::vector<Zone> none; merge(ent, none, A[s], now, B, fillAt, cxlAt, 1); }   // shown ones age out as before
    }
    int slotOf(long long lo, long long hi, double span) const { const double m = 0.5 * (double)(lo + hi), r = ((double)ctx.ext - m) / span; return r >= 0.618 ? 2 : r >= 0.382 ? 1 : 0; }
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
    template <class FillFn, class CxlFn> void merge(std::vector<Zone>& cur, const std::vector<Zone>& cand, const std::map<long long, Agg>& M, long long now, const Book& B, FillFn fillAt, CxlFn cxlAt, int maxN) {
        std::vector<Zone> out;
        for (Zone z : cur) {
            const Zone* c = nullptr; for (const Zone& q : cand) if (q.lo == z.lo && q.side == z.side) c = &q;
            const long long ins = z.side == 1 ? B.ask : B.bid, d = z.side == 1 ? z.lo - ins : ins - z.hi;
            long long fl = 0, cx = 0; for (long long px = z.lo; px <= z.hi; ++px) { fl += fillAt(z.side, px); cx += cxlAt(z.side, px); }
            if (!z.touched && d <= 0) { z.touched = true; z.lotsTouch = z.lots; z.fillTouch = fl; }
            if (z.kind == EXIT && z.touched && !z.held && z.lotsTouch > 0 && fl - z.fillTouch >= z.lotsTouch) { z.held = true; ev.push_back(Event{ now, 'H', z }); }
            if (z.kind == ENT && z.touched && !z.confirmed && !z.ice) {   // V12: the market's read at the turn
                const long long traded = fl - z.fillTouch, half = std::max<long long>(1, z.lotsTouch / 2);
                if (P.entConfirm == 1 && traded >= half) { z.confirmed = true; ev.push_back(Event{ now, 'C', z }); }   // CL: real trading, the defenders got filled
                if (P.entConfirm == 2 && traded > half) z.thin = false;                                                // ES: heavy selling there = no
                if (P.entConfirm == 4) { long long nw = 0; for (long long b = bandOf(z.lo) - 1; b <= bandOf(z.lo) + 1; ++b) { auto j = M.find(b); if (j != M.end()) nw += j->second.newl; }
                    if (nw >= std::max<long long>(1, z.lots)) { z.confirmed = true; ev.push_back(Event{ now, 'C', z }); } } }   // HG: fresh orders stacking
            bool pulled = false; if (d <= P.approach && d > 0) { if (z.cxlNear == 0) z.cxlNear = cx; else if (z.lots > 0 && cx - z.cxlNear >= z.lots / 2) pulled = true; } else z.cxlNear = 0;
            if (c && !pulled) { const bool wasIce = z.ice; z.ratio = c->ratio; z.lots = c->lots; z.ageMs = c->ageMs; z.ice = c->ice || z.ice; z.absorbMs = c->absorbMs; z.slot = c->slot; z.test = c->test; z.weakSince = -1; if (z.ice && !wasIce) ev.push_back(Event{ now, 'I', z }); out.push_back(z); continue; }
            if ((z.ice || z.confirmed) && !pulled) { out.push_back(z); continue; }   // an ice / confirmed zone stays until a close beyond it / the pullback ends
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
// V12: + |confirmed|test|rule (ENT: the market's entRule; EXIT: its exitRule)
// V13: + |pick (EXIT: 1 nearest, 0 biggest; ENT: -1)
inline std::string recLine(long long ctS, const Event& e, const Ctx& c, double tick, int (*dec)(double), int rule = -1, int pick = -1) {
    (void)dec; char b[320];
    std::snprintf(b, sizeof b, "Z|%lld|%c|%s|%d|%.8g|%.8g|%.2f|%lld|%d|%d|%lld|%lld|%d|%.8g|%.8g|%d|%d|%d|%d|%d", ctS, e.what, e.z.kind == EXIT ? "EXIT" : "ENT", e.z.side == 0 ? 1 : -1,
                  (double)e.z.lo * tick, (double)(e.z.hi + 1) * tick, e.z.ratio, e.z.ageMs / 1000, e.z.held ? 1 : 0, e.z.ice ? 1 : 0, e.z.absorbMs / 1000, e.z.lots, c.dir, (double)c.org * tick, (double)c.ext * tick, e.z.slot, e.z.confirmed ? 1 : 0, e.z.test ? 1 : 0, rule, pick);
    return b;
}
} // namespace lqz
#endif
