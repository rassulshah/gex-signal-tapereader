// ColOptLogic.h 1.0.0 (2026-12-18 19:05 CT, lsLiquidityColumn 1.12.0) - PUT SUPPORT / CALL RESISTANCE IN THE LIQUIDITY COLUMN.
// Rassul 2026-12-18 18:36 CT "is it possible to have the put support and call resistance also in the liqudiity column profile  so i dont need
// another profile column .. show mockup", 18:37 "the idea is to only show the put suppor and call resistance.. so for example , if there is a
// breakout wave or a rly , i want  to know where the put support is", 18:56 "make the cr and ps more compact and it can be justified on the left
// side of the liquidity profile", 19:01 "just keep PS and CR with the level on top and the ratio and number below", 19:05 "build"
// (mockup liquidity-column-ps-cr-mockup.html v3); 19:15 "move the ratio to the left and make sure it and the ps and cr badges are aligne to the left,
// no black space" (v4: line 2 starts under the badge, flush left in the column).
//   PS = the strike inside the column's wave (origin .. extreme, up to pad past the extreme) with the most options volume ADDED since the wave's
//        extreme candle, at or below price; CR = the same above price (the Limit Profile's rule: ovl::added / ovl::pickStrike, OptVolLogic 1.1.0).
//   Two lines each: the level on top; below it the RATIO (pace: that side's contracts per minute over the last 5+ min of grids vs the 5+ min
//   before, ovl::sideRead) and the NUMBER (contracts added since the extreme: puts for PS, calls for CR; calls + puts when the file has no
//   puts split). The ratio is in the badge's colour when that side is Building (1.2x+ and 60%+ of the strike's new volume), grey otherwise.
// SDK-free; tests_liqprofile/t_colopt.cpp.
#pragma once
#include "OptVolLogic.h"
#include <cmath>
#include <cstdio>
#include <string>

namespace lqo {

static const char* const VERSION = "1.0.0";
static const double PAD_ATR = 0.25;          // a strike up to 0.25 ATR past the extreme still counts (the Limit Profile's PS_PAD_ATR)
static const long long STALE_S = 30 * 60;    // the newest grid 30+ min old: nothing drawn (the Limit Profile hides its options columns then)

struct Pick {
    bool ok = false;          // a strike was picked
    double px = 0;            // its price on this chart (the contract offset applied)
    long long lots = 0;       // contracts added since the extreme on its side (puts for PS, calls for CR); all of them when not split
    bool split = false;       // the file has the puts part (OVP rows) for the rows used
    bool paceOk = false;      // the pace was measured (10+ min of grids)
    double pace = 0;          // that side's pace ratio (ovl::sideRead, rounded to 0.1)
    bool building = false;    // 1.2x+ and 60%+ of the strike's new volume on its side
};
struct Out {
    bool ok = false; std::string why = "not built";
    Pick ps, cr;
};

// H = the dealer file's options volume rows; tExt = the wave's extreme candle (ovl::ctKey, Central); off = the contract offset (chart - MenthorQ);
// dir +1 up / -1 down; org / ext = the wave's origin and extreme (chart prices); pad = how far past the extreme a strike still counts (price);
// price = the chart's last price
inline Out build(const ovl::Hist& H, long long tExt, double off, int dir, double org, double ext, double pad, double price)
{
    Out o;
    if (!H.ok()) { o.why = "no options volume in the dealer file"; return o; }
    if (dir == 0 || tExt <= 0 || !std::isfinite(org) || !std::isfinite(ext) || !(org > 0) || !(ext > 0)) { o.why = "no wave"; return o; }
    if (!std::isfinite(price) || !(price > 0)) { o.why = "no price"; return o; }
    if (!std::isfinite(pad) || pad < 0) pad = 0;
    const ovl::Col A = ovl::added(H, tExt, off);
    if (!A.ok || !A.why.empty()) { o.why = A.why.empty() ? std::string("no options volume") : A.why; return o; }
    const double extPad = dir > 0 ? ext + pad : ext - pad;
    auto fill = [&](int i, bool puts) {
        Pick p; if (i < 0 || (size_t)i >= A.bars.size()) return p;
        const ovl::SideRead r = ovl::sideRead(H, (size_t)i, tExt, puts);
        p.ok = true; p.px = A.bars[(size_t)i].px; p.split = r.ok && r.split;
        p.lots = (long long)std::llround(p.split ? r.side : A.bars[(size_t)i].val);
        p.paceOk = r.ok && r.split && r.why.empty();
        p.pace = p.paceOk ? r.pace : 0;
        p.building = p.paceOk && r.word > 0;
        return p; };
    o.ps = fill(ovl::pickStrike(A, price, org, extPad, true), true);
    o.cr = fill(ovl::pickStrike(A, price, org, extPad, false), false);
    o.ok = o.ps.ok || o.cr.ok; o.why = o.ok ? std::string() : std::string("no options added inside the wave since the extreme");
    return o;
}

// the second line: "1.2x +225" ("+225" alone before the pace is measured)
inline std::string ratioText(const Pick& p) { if (!p.paceOk) return std::string(); char b[24]; std::snprintf(b, sizeof b, "%.1fx", p.pace); return b; }
inline std::string lotsText(const Pick& p) { return "+" + std::to_string(p.lots < 0 ? 0 : p.lots); }
inline std::string line2(const Pick& p) { const std::string r = ratioText(p); return r.empty() ? lotsText(p) : r + " " + lotsText(p); }
// the status line part: "PS 7350.00 1.2x +225 Building"
inline std::string statusText(const char* nm, const Pick& p, int dec)
{
    if (!p.ok) return std::string(nm) + " none";
    char b[48]; std::snprintf(b, sizeof b, "%.*f", dec < 0 ? 2 : dec, p.px);
    return std::string(nm) + " " + b + " " + line2(p) + (p.building ? " Building" : p.paceOk ? "" : " (pace needs 10+ min of grids)") + (p.split ? "" : " (no puts split: calls + puts)");
}

}  // namespace lqo
