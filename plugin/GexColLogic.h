// GexColLogic.h 1.0.0 - SDK-free logic of the Limit Profile's GEX column (lsLimitProfile 2.79.0).
// Rassul 2026-12-03 09:14-09:40 CT: "similar to the liq column lets add another column that shows the abs gex", "2 gex levels for entries
// and 2 for exits with same rules like liq", "call it GE1 and GE2 and GT1 and GT2 for the targets", "lets just stick with net gex for now",
// mockup claude.ai/artifact/8ztLbPr8G7eENxspWg9Kch v12 ("put the amount ... inside the bar", "put the ratio outside the bar", "make the
// amount black", "make the ratios italic", "make them slightly bigger"), 09:40 "ok. build".
// The column: one bar per MenthorQ strike (net GEX per strike from LRA-Dealer-<MKT>.csv NODE rows), length = |GEX|, red = negative (dealers
// short gamma), green = positive. The marks use the Lm / E rules of LiqZoneLogic V14 on |net GEX| instead of resting lots:
//   GE1 = the biggest |GEX| strike 38.2-61.8% back; GE2 = the biggest 61.8% back .. 15% past the origin (ratio vs the median strike of
//         38.2% .. 115%); shown at 2.0x+; read when the pullback runs (again per closed candle until one shows), then frozen; they stay
//         until the next Rly (a new context id) or a 3-min close back beyond the origin; one goes on a close through it.
//   GT1 / GT2 = the two biggest |GEX| strikes beyond the Rly extreme up to the 200% extension, 2.0x+ the median strike there, read once
//         when the pullback is confirmed (GT1 = the nearer); each goes on a 3-min close beyond it.
// The bars' values follow the file (every ~5 min); the marks are frozen when read. Nothing here runs per tick: the host calls
// update() when the dealer file or the context changed, and onBarClose() once per closed candle.
#pragma once
#include <vector>
#include <string>
#include <cmath>
#include <cstdio>
#include <algorithm>

namespace gxc {
static const char* const VERSION = "1.2.0";   // 1.2.0 (2026-12-04 06:41-07:00 CT, Rassul "the 1 biggest liquidity level at or below 38% to 0%, i want the same for the gamma", "the badge should just have the price on one line and the ratio on the next line", "same with the exits", "lets use 2 biggest in case i want to use 2 targets to scale out", "no [minimum] since they are the biggest nodes anyway, and this will ensure you display them everytime there is a rally"): ONE entry (the biggest node 38.2% .. 100% back), 2 exits, no minimum; the same engine serves the Vol column (setFallback: the prior session when the current one has too few nodes in a range)
// was VERSION = "1.1.0";   // 1.1.0 (2026-12-03 11:06-11:50 CT, Rassul "lets use abs gex", "you dont need to use decimals", "lets make showing the profile not the default so the default will be like the lm badge with a ratio", "go"): sizes and the GE / GT picks use MenthorQ's ABSOLUTE GEX per strike (Strike.abs, NODEX rows; |net| when absent), the net sign still gives the colour; amounts as whole numbers ("62M")
struct Strike { double px = 0, gex = 0, abs = 0;   // gex = net GEX (the colour), abs = absolute GEX (the size); abs 0 = unknown -> |net|
    double size() const { return abs > 0 ? abs : std::fabs(gex); } };
struct Ctx { int dir = 0; double org = 0, ext = 0, pext = 0; bool pconf = false, active = false; long long id = 0; };
enum Kind { GE = 0, GT = 1 };
struct Mark { int kind = GE, slot = 1; double px = 0, gex = 0, size = 0, ratio = 0; int dir = 0; double fail = 0;
    std::string label() const { char b[8]; std::snprintf(b, sizeof b, "%s%d", kind == GE ? "GE" : "GT", slot); return b; }
    std::string ratioText() const { char b[16]; std::snprintf(b, sizeof b, "%.1fx", ratio); return b; } };

inline double medianAbs(const std::vector<Strike>& v) {
    std::vector<double> a; for (const Strike& s : v) a.push_back(s.size()); if (a.empty()) return 0; std::sort(a.begin(), a.end());
    return a.size() % 2 ? a[a.size() / 2] : 0.5 * (a[a.size() / 2 - 1] + a[a.size() / 2]); }
inline std::string priceText(double px, double tick) {   // 1.2.0: the badge's line 1 (as many decimals as the tick needs)
    int d = 0; if (tick > 0) { double t = tick; while (d < 6 && std::fabs(t - std::round(t)) > 1e-9) { t *= 10; ++d; } }
    char b[32]; std::snprintf(b, sizeof b, "%.*f", d, px); return b; }
inline std::string amountText(double g) { char b[16]; const double a = std::fabs(g);
    if (a >= 1e9) std::snprintf(b, sizeof b, "%.1fB", a / 1e9); else if (a >= 1e6) std::snprintf(b, sizeof b, "%.0fM", a / 1e6);
    else if (a >= 1e3) std::snprintf(b, sizeof b, "%.0fK", a / 1e3); else std::snprintf(b, sizeof b, "%.0f", a);
    return b; }

class Engine {
public:
    double minX = 0.0; int minStrikes = 1;   // 1.2.0: no minimum (was 2.0x / 3 strikes) - the biggest nodes always show on a Rly
    int fbMin = 3;                            // 1.2.0: fewer nodes than this in a range -> read the fallback set (Vol: this session + the prior one)
    void setStrikes(const std::vector<Strike>& s) { S = s; std::sort(S.begin(), S.end(), [](const Strike& a, const Strike& b) { return a.px < b.px; }); }
    void setFallback(const std::vector<Strike>& s) { F = s; std::sort(F.begin(), F.end(), [](const Strike& a, const Strike& b) { return a.px < b.px; }); }
    const std::vector<Strike>& strikes() const { return S; }
    // the Rly context (same as the Liq strip's, prices in points); a new id or direction drops the old marks
    void setContext(const Ctx& c) {
        if (c.id != ctx.id || c.dir != ctx.dir) { ge.clear(); geFound = false; geBar = -1; if (c.dir != ctx.dir) { gt.clear(); gtId = -1; } }
        ctx = c; }
    // reads that are due: GE while the pullback runs (until found), GT once per Rly when its pullback is confirmed
    bool due() const { return geDue() || gtDue(); }
    void update() {
        const double span = std::fabs(ctx.ext - ctx.org); if (ctx.dir == 0 || span <= 0 || S.empty()) return;
        if (geDue()) { geBar = bars; readGE(span); if (!ge.empty()) geFound = true; }
        if (gtDue()) { gtId = ctx.id; readGT(span); } }
    void onBarClose(double c) { ++bars;
        auto gone = [&](const Mark& m) { const bool through = m.kind == GE ? (m.dir > 0 ? c < m.px : c > m.px) : (m.dir > 0 ? c > m.px : c < m.px);
            const bool failed = m.dir > 0 ? c < m.fail : c > m.fail; return through || failed; };
        ge.erase(std::remove_if(ge.begin(), ge.end(), gone), ge.end()); gt.erase(std::remove_if(gt.begin(), gt.end(), gone), gt.end()); }
    std::vector<Mark> marks() const { std::vector<Mark> v = ge; v.insert(v.end(), gt.begin(), gt.end()); return v; }
    const Mark* markAt(double px, double tol) const { for (const Mark& m : ge) if (std::fabs(m.px - px) <= tol) return &m; for (const Mark& m : gt) if (std::fabs(m.px - px) <= tol) return &m; return nullptr; }
    long long reads = 0;
private:
    std::vector<Strike> S, F; Ctx ctx; std::vector<Mark> ge, gt; bool geFound = false; long long geBar = -1, bars = 0, gtId = -1;
    bool geDue() const { return ctx.active && ctx.dir != 0 && !geFound && geBar != bars; }
    bool gtDue() const { return ctx.dir != 0 && ctx.pconf && ctx.id != gtId; }
    static std::vector<Strike> pick(const std::vector<Strike>& X, double lo, double hi) { std::vector<Strike> v; for (const Strike& s : X) if (s.px >= lo - 1e-9 && s.px <= hi + 1e-9 && s.size() > 0) v.push_back(s); return v; }
    std::vector<Strike> within(double lo, double hi) const { std::vector<Strike> v = pick(S, lo, hi); if ((int)v.size() < fbMin && !F.empty()) { std::vector<Strike> w = pick(F, lo, hi); if (w.size() > v.size()) v.swap(w); } return v; }
    // 1.2.0: ONE entry = the biggest node from the 38.2% retracement to the Rly's origin (100%), ratio vs the median node there
    void readGE(double span) { ++reads; ge.clear();
        auto at = [&](double f) { return ctx.ext - ctx.dir * f * span; };
        const double a = at(0.382), c = at(1.0);
        const std::vector<Strike> all = within(std::min(a, c), std::max(a, c));
        if ((int)all.size() < minStrikes) return;
        const double med = medianAbs(all); if (med <= 0) return;
        const Strike* best = nullptr;
        for (const Strike& s : all) if (!best || s.size() > best->size()) best = &s;
        if (best && best->size() >= minX * med - 1e-9) { Mark m; m.kind = GE; m.slot = 1; m.px = best->px; m.gex = best->gex; m.size = best->size(); m.ratio = best->size() / med; m.dir = ctx.dir; m.fail = ctx.org; ge.push_back(m); } }
    void readGT(double span) { ++reads; gt.clear();
        const double far = ctx.org + ctx.dir * 2.0 * span;
        std::vector<Strike> v; for (const Strike& s : within(std::min(ctx.ext, far), std::max(ctx.ext, far))) if ((s.px - ctx.ext) * ctx.dir > 1e-9) v.push_back(s);
        if ((int)v.size() < minStrikes) return;
        const double med = medianAbs(v); if (med <= 0) return;
        std::stable_sort(v.begin(), v.end(), [](const Strike& a, const Strike& b) { return a.size() > b.size(); });
        for (size_t q = 0; q < v.size() && gt.size() < 2; ++q) { if (v[q].size() < minX * med - 1e-9) break;
            Mark m; m.kind = GT; m.px = v[q].px; m.gex = v[q].gex; m.size = v[q].size(); m.ratio = v[q].size() / med; m.dir = ctx.dir; m.fail = ctx.org; gt.push_back(m); }
        std::stable_sort(gt.begin(), gt.end(), [&](const Mark& a, const Mark& b) { return (a.px - ctx.ext) * ctx.dir < (b.px - ctx.ext) * ctx.dir; });
        for (size_t q = 0; q < gt.size(); ++q) gt[q].slot = (int)q + 1; }
};
}  // namespace gxc
