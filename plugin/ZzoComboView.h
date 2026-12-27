// ZzoComboView.h  (3.0.0, 2026-11-15 Rassul "make sure you build the new cob finder indicator": with an XRead (CobCheck.h, the 3-hour-sweep CoBs of
//   lsCobSignal + the checklist) the Cob / Lvp tags and the read box come from it - rows Cob | Lvl | Check | Lvp | Warn | Win; without one, as 2.9.5)
// ZzoComboView.h  (2.3.0, 2026-11-12: + the CoB finder's Cob / Lvp tags from ZzoCobFinder.h; the old CoB-after-sweep tag is logged only)
// ZzoComboView.h - lsZzoCombo 2.1.1 (2026-11-03, Rassul "build it all"): the wave COUNT is drawn INSIDE the wave's bars - centred on the
//   wave's second-to-last bar, just below that bar's top, white with a 1 px black outline (reads on green or red); a bar too short for the
//   text gets it just above its top (moved above the ratio label if they would touch). The ratio label is unchanged.
// was 2.1.0 (2026-11-03 14:00 CT, Rassul 13:59-14:03): waves from the 3-bar High/Low ZigZag (ZzoDeltaLogic.h
//   COMBO_REV_BARS); the count compares the wave's volume ratio (the ramp height) with PRIOR waves of its own colour only; "weak" is no
//   longer drawn ("remove weak"); the count is drawn one bar further LEFT ("move the count 1 more to the left": its right edge = the
//   wave's last bar's right edge - one bar width). The ratio label stays centred on the wave's last bar.
// was 2.0.1 (2026-11-03 09:20 CT: labels and tags drawn after every column - the next wave's columns covered
//   the "weak" tag on Rassul's ES chart at 08:33) 2.0.0 (2026-11-03, Rassul "build" after the ZZO Combo Mockup v19): the drawing of ZZO Combo, SDK-free
// (tests_zzodelta/test_zzocombo.cpp). One row in its own pane:
//   - a volume RAMP per wave: one column per bar, height = the wave's running volume / the median volume of the last 5 same-way waves
//     ("wave on top"), green up waves / red down waves; the forming wave darker with a white top edge (it repaints with every tick)
//   - waves of 2.0x+ volume: the ratio above the peak ("3.2x") and the COUNT (2.1.1: inside the second-to-last bar, below its top; was
//     right-justified against the wave's right edge in the top quarter) ("12" = the biggest wave of its colour in the last 12 of its colour; 0 hidden; "50+" cap)
//   - tags at the bottom centre of the wave, stacked up: Cmx / AR / ST, CoB (2.1.0: weak not drawn), and "Ab 4.9" (absorption with a heavy extreme and its
//     effort / result) in the colour of the side that wins the turn - only where the market's showAb is on (ES at build)
//   - tags only on completed waves (a wave completes when its bar closes and the next bar confirms the pivot)
//   - every tag box has a dark 1 px edge (readable on a ramp of its own colour)
//   - short pane: below 70 px no ratio labels, below 50 px no counts; tags always (when a tag fits)
#ifndef ZZO_COMBO_VIEW_H
#define ZZO_COMBO_VIEW_H
#include "ZzoDeltaLogic.h"
#include "WaveRead.h"       // (3.1.0) the wave read: verdict, wave, two behaviour lines + the numbers (SDK-free, tests_wave)
#include "WaveStory.h"      // (3.4.0) the read right of the last candle: this wave, Trend, order flow (SDK-free)
#include "SplitText.h"      // (3.2.0) the split read: verdict + sentences left, numbers right (SDK-free)
#include "ZzoCobFinder.h"   // (2.3.0) the CoB finder: Cob / Lvp tags

namespace zzd {

static const int COUNT_PAD = 2;                  // (2.1.1) px between the bar's top and the count text inside it
static const unsigned long OUTLINE = 0x000000;  // (2.1.1) the count's 1 px outline
static const bool SHOW_WAVE_TAGS = false;   // (2.9.4) Cmx / AR / ST / Ab tags of a wave: logged, not drawn
struct ComboScene { std::vector<Prim> p; int cols = 0, ratios = 0, counts = 0, countsIn = 0, countsAbove = 0, countsDropped = 0, ab = 0, cmx = 0, ar = 0, st = 0, cob = 0, weak = 0, lvp = 0, cob2 = 0, cb = 0, sr = 0, boxRows = 0, boxL = 0, boxT = 0, boxR = 0, boxB = 0; double hi = 0; std::vector<std::pair<std::string, std::string>> box; };

inline std::string countText(const Wave& w) { if (w.cntCap) return std::to_string(CNT_CAP) + "+"; return std::to_string(w.cnt); }

// (2.4.0, Rassul 2026-11-12 11:27 "I want a read box on the left of the indicator pane", 11:35 "try to reuse rows like lvp/hrly so it
// doesn't take up too much vertical space", 11:38 "in the Lvl you can add SR+ in the beginning") the read box: the newest Cob / Cob2 of
// the session. Rows by importance: Cob | Lvl | Q "4/6" (2.5.1, Rassul 12:26 "get rid of count because i already see it on the wave, and keep Q and label it like 4/6") | Lvp / Hr | Hold. Fixed width; rows that do not fit a short pane drop from
// the bottom; under title + 2 rows no box (the plain title as before).
inline std::string clock12(long long t) {
    const long long d = floorDiv(t, 86400); const int mn = (int)((t - d * 86400) / 60); int h = mn / 60; const int m = mn % 60; const bool pm = h >= 12; h = h % 12; if (h == 0) h = 12;
    char b[24]; std::snprintf(b, sizeof b, "%d:%02d %s", h, m, pm ? "PM" : "AM"); return b;
}
inline std::string lvShort(int mask, int dir, int maxN = 3) {
    std::string t; int n = 0; for (int i = 0; i < zcf::NLV && n < maxN; ++i) if (mask & (1 << i)) { t += " "; t += dir > 0 ? zcf::LV_LO[i] : zcf::LV_HI[i]; ++n; }
    return n ? "SR+" + t : "-";
}
inline std::vector<std::pair<std::string, std::string>> readRows(const zcf::Read& R) {
    std::vector<std::pair<std::string, std::string>> r;
    if (!R.any) { r.push_back({ "Cob", "-" }); r.push_back({ "Lvl", "-" }); r.push_back({ "Q / Rng", "-" }); r.push_back({ "Lvp / Hr", "-" }); r.push_back({ "Hold", "-" }); r.push_back({ "Warn", "-" }); return r; }
    char b[48];
    r.push_back({ R.kind == 2 ? "Cob2" : "Cob", std::string(R.dir > 0 ? "Up " : "Dn ") + clock12(R.tCf) });
    r.push_back({ "Lvl", lvShort(R.lv, R.dir) });
    if (R.q < 0) std::snprintf(b, sizeof b, "-"); else std::snprintf(b, sizeof b, "%d%%", (100 * R.q + zcf::Q_MAX / 2) / zcf::Q_MAX);   // (2.8.1) quality as a percentage of its 6 points
    { char g[24]; if (R.rng < 0) std::snprintf(g, sizeof g, "-"); else std::snprintf(g, sizeof g, "%d.%d", R.rng / 100, (R.rng % 100) / 10);   // (2.8.0) day range used, in ADRs
      r.push_back({ "Q / Rng", std::string(b) + " / " + g }); }
    r.push_back({ "Lvp / Hr", std::string(R.lvpSt == 1 ? "yes" : R.lvpSt == 2 ? "no" : "wait") + " / " + (R.hr ? "yes" : "no") });
    std::snprintf(b, sizeof b, "%d%%", R.hold); r.push_back({ "Hold", b });
    std::snprintf(b, sizeof b, "Warn (%d)", zcf::warnCount(R.warn)); r.push_back({ b, zcf::warnText(R.warn) });   // (2.9.0) the warnings it carries; red at WARN_RED
    return r;
}

// (3.0.0) the read of the 3-hour-sweep CoBs, handed in by the host (built from CobCheck.h): tags by (the wave's pivot bar END, the wave's
// direction) -> the CoB's side; rows = label, value, colour (0 white, 1 up, 2 down)
struct XRead { std::string flow;   /* (3.4.0) the order-flow line of the newest waves, built by the host from the stop-run journal ("" = none) */ int pick = -1;   /* (3.1.0) the engine bar under the mouse (-1 = none): the wave read is about its wave */ int readX = -1;   /* (3.0.1, Rassul 2026-11-16 10:58 CT "move others reads to the right") the x just right of the last candle when it is on screen, else -1 = the left edge */ bool on = false, any = false; int dir = 0; std::vector<std::pair<std::string, std::string>> rows; std::vector<int> col;
    std::map<std::pair<long long, int>, int> cob, lvp; };
inline ComboScene layoutCombo(const Engine& E, const std::vector<Wave>& waves, long long formVol, const View& v, const std::string& head, const zcf::Finder* cf0 = nullptr, const XRead* xr = nullptr) {
    const bool xon = xr && xr->on; const zcf::Finder* cf = xon ? nullptr : cf0;   // (3.0.0) with an XRead nothing of the old finder is drawn
    ComboScene S; const Colours C;
    const unsigned long upLive = 0x15803D, downLive = 0xB91C1C, white = 0xFFFFFF;
    const int TH = v.textH, H = v.b - v.t;
    const int top = v.t + TH + 4, bot = v.b - 2;
    const bool showRatio = H >= 50, showCount = H >= 50;   // (3.8.1, Rassul 2026-12-26 19:01 CT "its messed up", the gold chart: a 66 px pane had no ratios) was 70 for the ratio; its row is kept free above the tallest block
    const int nB = (int)E.B.size();
    const double half = std::max(0.5, v.bw * 0.5);
    auto volAt = [&](int i) { return i < nB ? (double)E.B[(size_t)i].vol : (double)formVol; };   // the forming bar = index nB
    // (3.0.2, Rassul 2026-11-16 15:03 CT "are you sure you are correctly calculating wave volume. i compared it to irt zzo using volume since last pivot")
    // the column HEIGHT = the wave's running VOLUME itself (lots since the pivot, as IRT's ZZO draws it), scaled to the tallest visible wave -
    // was the running volume / the median of the last 5 same-way waves, capped at 4x, which drew a 72k up-wave TALLER than a 153k down-wave.
    // The ratio (3.9x) and the count stay as the labels.
    double hi = 0.0;
    for (const Wave& w : waves) {
        if (!w.hasV || w.e < v.first || w.s > v.last) continue;
        double run = 0; for (int i = w.s; i <= w.e; ++i) { run += volAt(i); if (i >= v.first && i <= v.last) hi = std::max(hi, run); }
    }
    if (!(hi > 0)) hi = 1.0;
    S.hi = hi;
    const int span = std::max(1, bot - top - TH - 2);   // leave a text row above the tallest ramp for the ratio label
    auto Y = [&](double r) { return bot - (int)std::lround(std::min(r, hi) / hi * span); };
    { Prim p; p.k = Prim::FILL; p.x0 = v.l; p.x1 = v.r; p.y0 = p.y1 = bot; p.col = C.zero; S.p.push_back(p); }
    // (2.7.0) the stop-run bars of the visible Cobs / Cob2s: bar time -> the Cob's direction
    std::map<long long, int> srAt;
    if (cf) for (const Wave& w : waves) { if (w.live || w.e < 0 || (size_t)w.e >= E.B.size()) continue; if (const zcf::Tag* tg = cf->find(E.B[(size_t)w.e].t, w.dir)) if (tg->tSr && (tg->cob || (tg->cob2 && zcf::SHOW_COB2))) srAt[tg->tSr] = tg->cob ? tg->cob : tg->cob2; }
    std::vector<Prim> over;   // (2.0.1) every label and tag, drawn after ALL columns so a neighbouring wave never covers them
    std::vector<std::vector<std::pair<int, int>>> levels;
    std::vector<Prim> rlab;   // (3.4.0) the ratio labels placed so far: a label that would touch one is not drawn
    for (const Wave& w : waves) {
        if (!w.hasV || w.e < v.first || w.s > v.last) continue;
        const bool up = w.dir > 0; const unsigned long col = w.live ? (up ? upLive : downLive) : (up ? C.up : C.down);
        double run = 0; int yPeak = bot;
        // (2.6.0) the Cob bar of this wave (zcf::Finder, decided with the Cob / Cob2): "CB" in a box of the wave's colour over its column;
        long long tCb = 0; if (cf && !w.live && w.e >= 0 && (size_t)w.e < E.B.size()) { if (const zcf::Tag* tg = cf->find(E.B[(size_t)w.e].t, w.dir)) tCb = tg->tCb; }
        for (int i = w.s; i <= w.e; ++i) {
            run += volAt(i);
            if (i < v.first || i > v.last) continue;
            const double xc = v.X(i); const int y = Y(run);
            if (i >= 0 && i < nB) {
                const long long tb = E.B[(size_t)i].t;
                // (2.7.2, Rassul 2026-11-12 13:02 "Cb and sr should only be on the price chart") counted for the status file, NOT drawn in the
                // pane: lsZzoComboMarks draws them on the candles
                if (tCb && tb == tCb) ++S.cb;
                if (srAt.count(tb)) ++S.sr;
            }
            (void)xc; yPeak = std::min(yPeak, y);
        }
        const double Vr = w.medV > 0 ? (double)w.vol / w.medV : 0.0;
        {   // (3.4.0, Rassul 2026-11-30 06:21 CT "draw the wave as a histogram like the sweep cob", 07:15 "the intensity should be reflected in
            // the color like it is ofr the price waves and everythign should be live changes") ONE flat block per wave, as tall as the wave's
            // volume so far; bright at wvs::BRIGHT_VX (2.0x) and over, dim under it - the wave in progress by the same rule
            (void)col; const bool bright = std::floor(Vr * 10 + 0.5) / 10 >= wvs::BRIGHT_VX - 1e-9;   /* (3.8.0) as printed */
            Prim p; p.k = Prim::FILL; p.x0 = std::max(v.l, ci(v.X(std::max(w.s, v.first)) - half)); p.x1 = std::min(v.r, std::max(p.x0, ci(v.X(std::min(w.e, v.last)) + half) - 1));
            p.y0 = std::min(yPeak, bot - 1); p.y1 = bot - 1; p.col = up ? (bright ? C.up : 0x14532DUL) : (bright ? C.down : 0x7F1D1DUL);
            if (p.x1 >= p.x0) { S.p.push_back(p); ++S.cols; }
        }
        const double xm = (v.X(std::max(w.s, v.first)) + v.X(std::min(w.e, v.last))) / 2.0;   // its visible centre
        const bool keyW = Vr >= CNT_MIN_VOL;
        if (Vr > 0 && w.e >= v.first && w.s <= v.last) {
            Prim rp; bool hasRp = false;   // the ratio label's box (the count never sits on it)
            if (showRatio) {   // (3.4.0, Rassul 07:15 CT "the ratio of the volume wave should be centered like it is for the price waves") every wave's ratio, centred over its block: white on a bright block, grey on a dim one (a dim one only when its block is wide enough)
                char b[24]; std::snprintf(b, sizeof b, "%.1fx", Vr); const std::string t = b; const int tw = v.textW(t);
                const double wid = v.X(std::min(w.e, v.last)) - v.X(std::max(w.s, v.first)) + 2.0 * half;
                if (keyW || tw + 2 <= wid) {
                    int x0 = ci(xm - tw / 2.0); x0 = std::max(v.l + 1, std::min(x0, v.r - 1 - tw));
                    Prim p; p.k = Prim::TEXT; p.x0 = x0; p.x1 = x0 + tw; p.y1 = std::max(yPeak - 1, top + TH); p.y0 = p.y1 - TH; p.col = std::floor(Vr * 10 + 0.5) / 10 >= wvs::BRIGHT_VX - 1e-9 ? white : 0x9CA3AFUL; p.text = t;
                    bool clash = false; for (const Prim& q : rlab) if (p.x0 <= q.x1 + 2 && q.x0 <= p.x1 + 2 && p.y0 < q.y1 && q.y0 < p.y1) { clash = true; break; }
                    if (!clash) { rlab.push_back(p); rp = p; hasRp = true; } }   // (3.8.1) drawn at the end, where no count or tag stands
            }
            if (keyW && w.e <= v.last && showCount && w.cnt > 0) {
                // (2.1.1, Rassul 2026-11-03) the count INSIDE the wave: centred on the wave's second-to-last bar, just below that bar's top,
                // white with a 1 px black outline; a bar too short for the text gets it just above its top (never on the ratio label)
                const int k = std::max(w.s, w.e - 1);
                const int yK = yPeak;   // (3.4.0) the block's top
                const std::string t = countText(w); const int tw = v.textW(t);
                int x0 = ci(v.X(k) - tw / 2.0); x0 = std::max(v.l + 1, std::min(x0, v.r - 1 - tw));
                Prim p; p.k = Prim::TEXT; p.x0 = x0; p.x1 = x0 + tw; p.col = white; p.text = t;
                bool ok = true, inside = true;
                p.y0 = yK + COUNT_PAD; p.y1 = p.y0 + TH;
                if (p.y1 > bot - 1) {   // too short: just above the bar's top
                    inside = false; p.y1 = yK - 1; p.y0 = p.y1 - TH;
                    if (hasRp && p.x0 <= rp.x1 + 1 && rp.x0 <= p.x1 + 1 && p.y0 <= rp.y1 && rp.y0 <= p.y1) { if (rp.y0 - 1 - TH >= top) { p.y1 = rp.y0 - 1; p.y0 = p.y1 - TH; } }   // above the ratio label; (3.8.1) no room there = in its place (the ratio goes)
                    if (p.y0 < top) ok = false;
                }
                if (ok) {
                    static const int OX[8] = { -1, 0, 1, -1, 1, -1, 0, 1 }, OY[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };
                    for (int o = 0; o < 8; ++o) { Prim q = p; q.x0 += OX[o]; q.x1 += OX[o]; q.y0 += OY[o]; q.y1 += OY[o]; q.col = OUTLINE; over.push_back(q); }   // 1 px black outline
                    over.push_back(p); ++S.counts; if (inside) ++S.countsIn; else ++S.countsAbove;
                } else ++S.countsDropped;
            }
        }
        if (w.live && !xon) continue;   // (3.5.0) with the live CoB read (xon) a live wave carries its live Cob / Lvp tag too; else tags only once the wave is complete
        std::vector<std::pair<std::string, unsigned long>> tags;
        // (2.9.4, Rassul 2026-11-12 20:37 "the cob reader has AB and other signals, it should only have cobs and lvp") Cmx / AR / ST / Ab
        // are still decided and written to the status file, but no longer drawn: the pane's tags are Cob and Lvp only.
        if (SHOW_WAVE_TAGS && w.cmx) tags.push_back({ "Cmx", up ? C.up : C.down });
        if (SHOW_WAVE_TAGS && w.cob) tags.push_back({ "AR", up ? C.up : C.down });
        if (SHOW_WAVE_TAGS && w.st) tags.push_back({ "ST", up ? C.down : C.up });          // the side expected to take over
        // (2.3.0, Rassul 2026-11-12 CoB finder) the old "CoB after a sweep" tag (cobTag 1) is no longer drawn (status file only); "Cob" and
        // "Lvp" come from zcf::Finder, decided once when the wave completed. Lvp takes its Cob's colour.
        if (xon && w.e >= 0 && (size_t)w.e < E.B.size()) { const std::pair<long long, int> key(E.B[(size_t)w.e].t, w.dir);
            const auto a = xr->cob.find(key); if (a != xr->cob.end()) tags.push_back({ "Cob", a->second > 0 ? C.up : C.down });
            const auto b = xr->lvp.find(key); if (b != xr->lvp.end()) tags.push_back({ "Lvp", b->second > 0 ? C.up : C.down }); }
        if (cf && w.e >= 0 && (size_t)w.e < E.B.size()) { if (const zcf::Tag* tg = cf->find(E.B[(size_t)w.e].t, w.dir)) {
            if (tg->cob) tags.push_back({ "Cob", tg->cob > 0 ? C.up : C.down });
            if (tg->cob2 && zcf::SHOW_COB2) tags.push_back({ "Cob2", tg->cob2 > 0 ? C.up : C.down });
            if (tg->lvp) { const zcf::Tag* par = cf->find(tg->tCob, tg->lvp); if (zcf::SHOW_COB2 || (par && par->cob)) tags.push_back({ "Lvp", tg->lvp > 0 ? C.up : C.down }); } } }   // (2.9.3) the Lvp of a Cob2 is not drawn
        // (2.1.0, Rassul 14:02 CT "remove weak") cobTag 2 = weak stays in the status file only, never drawn
        double er = 0;
        if (SHOW_WAVE_TAGS && E.showAb && abHeavy(w) && effortResult(w, er)) { char b[24]; std::snprintf(b, sizeof b, "Ab %.1f", er); tags.push_back({ b, up ? C.down : C.up }); }   // winner's colour
        int lvl = 0;
        for (const auto& tg : tags) {
            const int aw = v.textW(tg.first) + 6; int ax = ci(xm - aw / 2.0); ax = std::max(v.l + 1, std::min(ax, v.r - 1 - aw));
            // the lowest free level for this box (never on top of a neighbour's tag)
            for (;; ++lvl) {
                if ((int)levels.size() <= lvl) levels.resize((size_t)lvl + 1);
                bool clash = false; for (const auto& r : levels[(size_t)lvl]) if (!(ax + aw + 1 < r.first || ax > r.second + 1)) { clash = true; break; }
                if (!clash) break;
            }
            Prim bx; bx.k = Prim::FILL; bx.x0 = ax; bx.x1 = ax + aw; bx.y1 = bot - 2 - lvl * (TH + 2); bx.y0 = bx.y1 - TH; bx.col = tg.second;
            if (bx.y0 < top) break;   // no room left in a short pane
            levels[(size_t)lvl].push_back({ ax, ax + aw });
            { Prim o = bx; o.x0 -= 1; o.x1 += 1; o.y0 -= 1; o.y1 += 1; o.col = 0x0B1220; over.push_back(o); }   // dark edge: readable on a ramp of the same colour
            over.push_back(bx); Prim tx; tx.k = Prim::TEXT; tx.x0 = ax + 3; tx.x1 = ax + aw - 3; tx.y0 = bx.y0; tx.y1 = bx.y1; tx.col = white; tx.text = tg.first; over.push_back(tx);
            const std::string& n = tg.first;
            if (n.rfind("Ab", 0) == 0) ++S.ab; else if (n == "Cmx") ++S.cmx; else if (n == "AR") ++S.ar; else if (n == "ST") ++S.st; else if (n == "Cob") ++S.cob; else if (n == "Cob2") ++S.cob2; else if (n == "Lvp") ++S.lvp; else ++S.weak;
            ++lvl;
        }
    }
    {   std::vector<Prim> rs; for (const Prim& r : rlab) { bool hit = false; for (const Prim& q : over) if (r.x0 < q.x1 && q.x0 < r.x1 && r.y0 < q.y1 && q.y0 < r.y1) { hit = true; break; } if (!hit) rs.push_back(r); }   // (3.8.1 review) a count or a Cob / Lvp tag keeps its place, the ratio under it is left out
        S.ratios = (int)rs.size(); S.p.insert(S.p.end(), rs.begin(), rs.end()); }
    S.p.insert(S.p.end(), over.begin(), over.end());
    bool boxed = false;
    if (xon) {   // (3.1.0, Rassul 2026-11-17 06:07-07:02 CT; mockup claude.ai/artifact/3GEqJ61mb24wNyuSvNz2JM) THE WAVE READ, right of the last candle, no frame and
        // no version text ("this space is very valuable"): four lines (verdict / wave / two behaviours), then the numbers beside them. It is about the wave
        // under the mouse, else the last finished wave. The 3.0.0 checklist rows are folded into the "Cob" row.
        std::vector<wvr::W> ws; ws.reserve(waves.size()); int pickW = -1;
        for (size_t k = 0; k < waves.size(); ++k) { const Wave& w = waves[k]; wvr::W q; q.dir = w.dir; q.vol = w.vol; q.volX = w.hasV && w.medV > 0 ? (double)w.vol / w.medV : 0; q.cnt = w.cnt; q.cntCap = w.cntCap; q.live = w.live;
            q.size = w.size; q.sizeX = w.hasS && w.medS > 0 ? (double)w.size / w.medS : 0; q.ab = w.ab != 0; q.cmx = w.cmx; ws.push_back(q);
            if (xr->pick >= 0 && xr->pick >= w.s && xr->pick <= w.e) pickW = (int)k; }
        std::string cobLine; if (xr->any) for (const auto& r : xr->rows) { if (r.second.empty() || r.second == "-") continue; cobLine += (cobLine.empty() ? "" : "  ") + r.second; }
        const wvr::Out o = wvr::toPlain(wvr::read(ws, pickW, cobLine));   // (3.3.0, Rassul 21:15-21:17 CT "more human readable and simplified", "lets do this") three plain lines (+ the Cob line), no numbers
        if (xr->readX >= 0 && xr->readX < v.r - 60) {   // (3.4.0, Rassul 2026-11-30 06:24 CT "add both reads to the right so they dont interfere with the size of the bars", 07:07 the Wave Volume read, 07:32 "ok build") right of the last candle ONLY: this wave against the one before it, the Trend of the volume waves, the order flow, the Cob line - facts, live (WaveStory.h)
            const int rx = xr->readX, room = v.r - 4 - rx, rh2 = TH + 2; int yy = v.t + 1;
            auto put2 = [&](const std::string& lab, const std::string& s0, unsigned long colr) { const std::string s = wvs::fit(s0, room, v.textW); if (s.empty() || yy + TH > v.b) return;
                Prim q; q.k = Prim::TEXT; q.x0 = rx; q.x1 = rx + v.textW(s); q.y0 = yy; q.y1 = yy + TH; q.col = colr; q.text = s; S.p.push_back(q); S.box.push_back(std::make_pair(lab, s)); yy += rh2; };
            const Wave* nw = nullptr; const Wave* pw = nullptr;
            for (size_t k = waves.size(); k-- > 0;) { const Wave& w = waves[k]; if (!w.hasV || !(w.medV > 0)) continue; if (!nw) nw = &w; else if (w.dir != nw->dir) { pw = &w; break; } }
            std::vector<wvs::W> tw2; for (const Wave& w : waves) if (w.hasV && w.vol > 0) { wvs::W x; x.dir = w.dir; x.x = (double)w.vol; tw2.push_back(x); }   // the Trend is on the lots themselves
            const wvs::Trend tr = wvs::trend(tw2);
            if (tr.ok) put2("trend", wvs::trendText(tr, 2), tr.side > 0 ? C.up : tr.side < 0 ? C.down : white);   // (3.4.2, Rassul 2026-11-30 20:01 CT "put trend as the first line") the Trend first, then this wave
            if (nw) put2("wave", wvs::waveLine(nw->dir, (double)nw->vol / nw->medV, nw->cnt, nw->cntCap, CNT_CAP, nw->live, (double)nw->vol, pw ? (double)pw->vol : 0.0), white);
            if (!xr->flow.empty()) put2("flow", xr->flow, white);
            if (!cobLine.empty()) put2("cob", "Cob: " + cobLine, white);
            S.boxRows = (int)S.box.size(); S.boxL = rx; S.boxT = v.t + 1; S.boxR = v.r; S.boxB = yy;
        }
        if (false && o.ok) {   // (3.4.0) the 3.2.0 - 3.3.3 read (verdict + sentences + numbers) is not drawn any more   // (3.2.0, Rassul 2026-11-17 08:35-08:44 CT "a split with the left having a verdict and human readable explanation and the right side to have the
            // data points") LEFT: the verdict line, then plain-English sentences word-wrapped; RIGHT: the numbers (Wave / Pullback / Last 3 / Cob)
            const int rh = TH + 2, y0 = v.t + 1, fit = (H - 2) / rh;
            const unsigned long vc = o.verdict == 1 ? C.up : o.verdict == -1 ? C.down : o.verdict == 2 ? white : C.grey;
            const int headW = v.textW(o.head) + (o.why.empty() ? 0 : 6 + v.textW(o.why));
            // (3.2.1, his 09:32 CT screenshot: the numbers were missing) the Cob row's text can be long - it does not size the column, it is cut to the room left
            int wk = 0, wa2 = 0, wb2 = 0, wc2 = 0; for (const wvr::Row& r : o.rows) { wk = std::max(wk, v.textW(r.lab)); if (r.lab != "Cob") wa2 = std::max(wa2, v.textW(r.a)); wb2 = std::max(wb2, v.textW(r.b)); wc2 = std::max(wc2, v.textW(r.c)); }
            const int dataW = o.rows.empty() ? 0 : wk + 12 + wa2 + 14 + wb2 + (wc2 > 0 ? 14 + wc2 : 0);
            const bool atRead = xr->readX >= 0 && xr->readX < v.r; const int x0 = atRead ? xr->readX : v.l + 2;
            spt::Cols cl = spt::cols(v.r - x0 - 4, atRead ? dataW : 0, headW); bool third = wc2 > 0;
            // (3.2.1, his 09:35 CT screenshot: the numbers were missing - about 440 px of room) no room for the third column (biggest in / light / Up 3.3x):
            // the numbers without it; the sentences already say it
            if (atRead && !cl.dataOn && wc2 > 0) { const spt::Cols c2 = spt::cols(v.r - x0 - 4, wk + 12 + wa2 + 14 + wb2, headW); if (c2.dataOn) { cl = c2; third = false; } }
            if (fit >= 1 && cl.leftW > 0) {
                boxed = true;
                auto put = [&](const std::string& t, int x, int y, unsigned long col) { if (t.empty()) return 0; Prim q; q.k = Prim::TEXT; q.x0 = x; q.x1 = x + v.textW(t); q.y0 = y; q.y1 = y + TH; q.col = col; q.text = t; S.p.push_back(q); return v.textW(t); };
                // (3.3.3, Rassul 2026-11-30 06:05 CT "can you remove the read on the left for now") READ_LEFT false: the verdict + sentences are not drawn; the layout and the numbers stay
                const bool READ_LEFT = false;
                if (READ_LEFT) { const int wa = put(o.head, x0, y0, vc); if (!o.why.empty()) put(o.why, x0 + wa + 6, y0, white); }
                if (READ_LEFT) S.box.push_back(std::make_pair(std::string("line 1"), o.head + (o.why.empty() ? std::string() : " " + o.why)));
                const std::vector<std::string> EX = spt::wrap(o.ex, cl.leftW, fit - 1, [&](const std::string& q) { return v.textW(q); });
                for (size_t i = 0; i < EX.size(); ++i) { if (!READ_LEFT) break; put(EX[i], x0, y0 + (int)(i + 1) * rh, white); S.box.push_back(std::make_pair(std::string("line ") + std::to_string(i + 2), EX[i])); }
                const int nl = 1 + (int)EX.size();
                if (cl.dataOn) {
                    const int xb = x0 + cl.leftW + spt::GAP, ca = xb + wk + 12, cbx = ca + wa2 + 14, cc = cbx + wb2 + 14;
                    auto colOf = [&](int c) -> unsigned long { return c == 1 ? C.up : c == -1 ? C.down : c == 2 ? C.grey : white; };
                    { Prim e; e.k = Prim::FILL; e.x0 = xb - 13; e.x1 = xb - 13; e.y0 = y0 + 2; e.y1 = std::min(v.b - 3, y0 + std::max(nl, std::min(fit, (int)o.rows.size())) * rh); e.col = 0x374151; S.p.push_back(e); }
                    for (size_t i = 0; i < o.rows.size() && (int)i < fit; ++i) { const wvr::Row& r = o.rows[i]; const int y = y0 + (int)i * rh;
                        std::string ra = r.a; if (r.lab == "Cob") { const int room = v.r - 4 - ca; while (!ra.empty() && v.textW(ra) > room) { ra.pop_back(); while (!ra.empty() && ra.back() == ' ') ra.pop_back(); if (v.textW(ra + "...") <= room) { ra += "..."; break; } } }
                        put(r.lab, xb, y, C.grey); put(ra, ca, y, colOf(r.ca)); put(r.b, cbx, y, colOf(r.cb)); if (third) put(r.c, cc, y, colOf(r.cc));
                        S.box.push_back(std::make_pair(r.lab, r.a + (r.b.empty() ? std::string() : " " + r.b) + (r.c.empty() ? std::string() : " " + r.c))); }
                }
                S.boxRows = nl; S.boxL = x0; S.boxT = y0; S.boxR = x0 + cl.leftW; S.boxB = y0 + nl * rh;
            }
        }
    }
    if (!xon && cf && cf->ok) {
        const zcf::Read R = cf->read(); const std::vector<std::pair<std::string, std::string>> rows = readRows(R);
        const int rh = TH + 2, kw = v.textW("Lvp / Hr"), vw = std::max(v.textW("SR+ AsiaHI LonHI DPoc"), v.textW("Rng 1st Deep Q Hr")), bw = std::max(kw + vw + 22, v.textW(head) + 12);
        const int x0 = v.l + 2, y0 = v.t + 1, fit = std::min((int)rows.size(), (H - 4 - (TH + 4)) / rh);
        if (fit >= 2 && x0 + bw < v.r) {
            boxed = true; const int y1 = y0 + TH + 4 + fit * rh + 2;
            Prim e; e.k = Prim::FILL; e.x0 = x0; e.x1 = x0 + bw; e.y0 = y0; e.y1 = y1; e.col = 0x6B7280; S.p.push_back(e);
            Prim f = e; f.x0 += 1; f.x1 -= 1; f.y0 += 1; f.y1 -= 1; f.col = 0x0B0F17; S.p.push_back(f);
            const int hw = v.textW(head);
            { Prim p; p.k = Prim::TEXT; p.x0 = x0 + (bw - hw) / 2; p.x1 = p.x0 + hw; p.y0 = y0 + 2; p.y1 = p.y0 + TH; p.col = white; p.text = head; S.p.push_back(p); }
            for (int i = 0; i < fit; ++i) {
                const int y = y0 + TH + 4 + i * rh; const int w2 = v.textW(rows[(size_t)i].second);
                Prim k; k.k = Prim::TEXT; k.x0 = x0 + 6; k.x1 = k.x0 + v.textW(rows[(size_t)i].first); k.y0 = y; k.y1 = y + TH; k.col = C.grey; k.text = rows[(size_t)i].first; S.p.push_back(k);
                Prim q; q.k = Prim::TEXT; q.x1 = x0 + bw - 6; q.x0 = q.x1 - w2; q.y0 = y; q.y1 = y + TH; q.text = rows[(size_t)i].second;
                q.col = (i == 0 && R.any) ? (R.dir > 0 ? C.up : C.down) : (R.any && rows[(size_t)i].first.rfind("Warn", 0) == 0 && zcf::warnCount(R.warn) >= zcf::WARN_RED) ? C.down : white; S.p.push_back(q);
                S.box.push_back(rows[(size_t)i]);
            }
            S.boxRows = fit; S.boxL = x0; S.boxT = y0; S.boxR = x0 + bw; S.boxB = y1;
        }
    }
    if (!boxed) { Prim p; p.k = Prim::TEXT; p.x0 = v.l + 4; p.y0 = v.t + 2; p.x1 = p.x0 + v.textW(head); p.y1 = p.y0 + TH; p.col = C.grey; p.text = head; S.p.push_back(p); }
    return S;
}

inline std::string comboStatus(const Engine& E, const std::string& mkt, int spb, const std::string& vap) {
    std::string s = std::string("lsZzoCombo ") + zcf::COMBO_VERSION + " (engine " + VERSION + ")\nMARKET," + mkt + "," + std::to_string(spb) +
        "\nZIGZAG," + std::to_string(E.revBars) + "-bar reversal, High/Low (IRT ZIGZAG Min Price Change = " + std::to_string(E.revBars) + " bars)" +
        "\nSHOW_AB," + (E.showAb ? "on" : "off - logged only until the nightly proves it here") +
        "\nRULES,volume ramp per wave = the lots since the pivot (3.0.2: the height is the volume itself); the label = that volume vs the mean of the last 20 same-way waves of the same session (3.8.0: Asia / London / day / after the close); ratio + count on 2.0x+ waves (count = its volume ratio beats the last N waves of its colour in a row, cap 50; weak logged, not drawn); Ab = absorption rule + pivot extreme 2 ticks >= 4% of the bar, shown with effort / result\n" +
        "BARS," + std::to_string(E.B.size()) + ",no VAP " + std::to_string(E.noVap) + ",VAP " + vap + "\n";
    int n = 0;
    for (size_t k = E.W.size(); k-- > 0 && n < 30; ++n) {
        const Wave& w = E.W[k]; if (w.s < 0) break;
        double er = 0; const bool hasEr = effortResult(w, er);
        char b[320]; std::snprintf(b, sizeof b, "WAVE,%lld,%s,lots %lld,vol %s,count %s,E/R %s,extreme %s%s%s%s%s%s%s\n", E.B[(size_t)w.e].t, w.dir > 0 ? "UP" : "DN", (long long)w.vol, volText(w).c_str(),
            countText(w).c_str(), hasEr ? (std::to_string((int)std::lround(er * 10) / 10) + "." + std::to_string((int)std::lround(er * 10) % 10)).c_str() : "-",
            w.xsh < 0 ? "-" : (std::to_string((int)std::lround(w.xsh * 1000) / 10) + "." + std::to_string((int)std::lround(w.xsh * 1000) % 10) + "%").c_str(),
            w.ab ? (abHeavy(w) ? ",Ab" : ",Ab? (logged)") : "", w.cmx ? ",Cmx" : "", w.cob ? ",AR" : "", w.st ? ",ST" : "", w.cobTag == 1 ? ",CoB after sweep (logged)" : "", w.cobTag == 2 ? ",weak" : "");
        s += b;
    }
    return s;
}
}  // namespace zzd
#endif
