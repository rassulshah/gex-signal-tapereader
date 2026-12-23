// LevelsProfLogic.h 1.1.0 (2026-12-22, Limit Profile 2.99.0; 1.0.0 = 2026-12-21, 2.98.0; with the independent review REVIEW-298 fixes and his 18:01 picks) - THE LEVELS PROFILE: the Key Levels column redrawn as the Options Profile
// mirrored, with the key levels on it.
// Rassul 2026-12-21 16:30 CT "i want to redesign the levels profile so it is similar to the options profile but with key levels", 16:31 "make
// the lqiudity profile 25%smaller and this options key levels profile bigger 25%", 16:57 "lets start by just making it look like the options
// profile without key levels and then we will add step by step", 16:59 "the options profiel has the ps and cr badges and the amounts facing
// price so you need to do the same", 17:01 "get rid of the level like 7420 because we will use the price axis , so move the levels provile to
// the right of liquidity", 17:02 "the bars should be facing price", 17:06 "ok now add the key levels", 17:11 "this looks correct ... build"
// (mockup levels-profile-step2.html); his picks 17:20: PS / CR on every qualifying level (the 2.97.0 rule; one of each since 1.1.0) and V>OI only on
// the PS / CR rows.
// 1.1.0 (Rassul 2026-12-22 09:29 CT "there should be 1 put support and 1 cr and then they are mentioned in the read on top"): the host passes the
// one PS and the one CR (kol::walls); each gets its badge on its strike row when that is on screen, and both are ALWAYS named in the read on
// top: "PS PFL 7350 7.3x - 34.8 pts" (its key level when one is within a strike step, the strike, the ratio, the distance of the strike).
//   column   [L, R] right of the Liquidity column, left of the price axis (the Limit Profile's Key Levels slot)
//   header   a dot (green = MenthorQ grid fresh) + "Levels" centred, "MenthorQ <grid time>" under it
//   rows     every MenthorQ strike whose price (strike + the chart's contract offset) is inside the band: from price outward (left to right)
//            [key level names][PS / CR badge (one of each, 1.1.0), ratio under it][tags][amount][bars <- anchored at the right edge, pointing toward price].
//            No strike number - the price axis shows it.
//   bars     calls above the row, puts below; dark = open interest (the bar's base), bright = traded today (the tip); one scale for the column
//   amount   the side the strike is on: puts (green) at / below price, calls (red) above
//   tags     mOI on the strike with the most open interest on each side (puts below price, calls above), mV the same for today's volume, both on
//            one strike = "mV,OI"; line 2: mG on the strike with the biggest net
//            GEX (max gamma). (V>OI until 2026-12-22: true on nearly every strike with 0DTE volume)
//   names    each key level sits on ONE strike row: its PS / CR strike when it has one (KeyOptLogic), else the nearest strike (a tie goes to
//            the strike with more interest on the level's side); the PS / CR owner first, then the nearest to the strike, then the higher.
//            Name badges never overlap: one that would is moved down (the host's tick links it to its true price).
//   fallback the host keeps the 2.97.0 badge column when this returns !ok: no grid, no price, a column under MIN_W, no room, or no strike
//            on screen (zoomed in between two strikes)
//   density  as the Options Profile: rows under 26 px apart = no ratio under the badge and one tag; under 14 px = text only on rows that
//            carry a level, a PS / CR or mOI
// SDK-free: the host passes its y mapping (chart price -> pixel) and text width; tests_lqz/t_lvp.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "KeyOptLogic.h"

namespace lvp {

static const char* const VERSION = "1.1.2";   // (1.1.2, Rassul 2026-12-23 10:24 CT, his ES chart, 7391: a red "62.7k" beside a longer green bar) the number = the longer bar, in its colour, as the Options Profile (a PS / CR badge keeps its own side). was "1.1.1", was "1.0.0"
static const int PROF_W = 150;      // the mirrored Options Profile part (badge, tags, amount, bars) at full width
static const int MIN_W = 220;       // narrower than this: the host keeps the 2.97.0 badge column (review 1.2: under ~215 px most names do not fit)
static const int BAR_W = 44, BAR_H = 6, BADGE_W = 22, HEAD_H = 40;
static const unsigned C_PUT_OI = 0x00166534, C_PUT = 0x0022C55E, C_CALL_OI = 0x007F1D1D, C_CALL = 0x00EF4444, C_TXT = 0x00E6E8EB,
                      C_MUT = 0x009AA3AD, C_AMBER = 0x00EAB308, C_BADGE_TXT_G = 0x00101A10, C_BADGE_TXT_R = 0x001A0B0B;

struct Lvl {                        // one shown key-level row of the host (already merged / named)
    std::string name;               // compact badge text ("PFH+", "AsiaHI")
    double px = std::nan("");       // the level's chart price
    bool chip = false;              // (1.1.0) it names the PS or the CR: it sits on that strike's row, first
    double chipK = std::nan("");    // that strike (MenthorQ's terms)
    bool key = true;                // a key level (filled chip) - placed before the gamma / volume outlines on a shared row
};
struct Item { int k = 0; int l = 0, t = 0, r = 0, b = 0; unsigned col = 0, fill = 0; bool bold = false; int fs = 10; int align = 0; std::string s; };   // k: 0 fill, 1 text (align 0 left / 1 right / 2 centre, l,t = anchor, t = middle), 2 line
// a level's name badge: left x, middle y, width. merged = its name is inside another badge's "+" (the host draws no chip for it but keeps
// its line, tick and record); plus = this badge ends with "+" (more levels on its row); tickX = where the tick from its true price ends
struct Pos { bool on = false; int x = 0, y = 0, w = 0; int row = -1; bool moved = false, merged = false, plus = false; int tickX = 0; };
struct In {
    const kol::Grid* G = nullptr;
    double off = 0;                 // chart price - MenthorQ price
    double last = std::nan("");     // the last chart price
    int L = 0, R = 0, top = 0, bot = 0;   // the column and the band under the IRT title row
    int fs = 10, kf = 9, bh = 16;   // profile text pt, name badge pt, badge height
    std::string gridTime;           // "2:33 PM"
    int upRows = 0, dnRows = 0;     // edge-marker rows the host draws at the band's top / bottom (bh + 2 each)
    std::vector<std::pair<std::string, unsigned> > head;   // extra read lines under the title (text, colour)
    kol::Chip ps, cr;               // (1.1.0) the one PS and the one CR (kol::walls; .on = false: none) - badges and the header's read lines
    std::string psName, crName;     // (1.1.0) the key level that names each ("PFL", "LonHI+"; "" = none within a strike step)
    bool stale = false;             // (review 1.4) the grid is not fresh: the profile stays, the dot is amber (no PS / CR - the host passes none)
    int dec = 2;                    // price decimals (the distance text)
    int maxPush = 1000000;          // (review 1.3) a name moved further than this from its row is merged into the badge above it ("+")
};
struct Out {
    bool ok = false; std::string why;
    std::vector<Item> items; std::vector<Pos> pos;
    int rows = 0, rowsText = 0, hidden = 0, moved = 0, ps = 0, cr = 0, voi = 0, moi = 0, mv = 0, mg = 0, namesCut = 0;
    int bandTop = 0, bandBot = 0, upY = 0, dnY = 0; double mx = 0; int gap = 0;
};

inline std::string ratioText(double r) { char b[24]; std::snprintf(b, sizeof b, "%.1fx", std::floor(r * 10.0 + 0.5) / 10.0); return b; }
inline std::string amountText(double v)   // = ovl::amountText: "153k" from 100,000 up (SPX: 2026-12-22 15:46, "153.3k" ran into the tags), "17.8k" from 10,000, "4,486" below
{
    char b[32]; const long long n = (long long)std::llround(v);
    if (n >= 999500) { std::snprintf(b, sizeof b, "%.1fM", (double)n / 1000000.0); return b; }
    if (n >= 99950) { std::snprintf(b, sizeof b, "%.0fk", (double)n / 1000.0); return b; }
    if (n >= 10000) { std::snprintf(b, sizeof b, "%.1fk", (double)n / 1000.0); return b; }
    if (n >= 1000) { std::snprintf(b, sizeof b, "%lld,%03lld", n / 1000, n % 1000); return b; }
    std::snprintf(b, sizeof b, "%lld", n < 0 ? 0 : n); return b;
}
// a merged name for the badge: the first name, "+" when more ("PFH/PDH/VAH/PWH" -> "PFH+"); more chips on the row add the "+" too
inline std::string shortName(const std::string& first, bool moreChips)
{
    std::string t = first; const size_t sl = t.find('/');
    if (sl != std::string::npos) return t.substr(0, sl) + "+";
    return moreChips ? t + "+" : t;
}

// yOf(chart price) -> pixel; tw(text, pt, bold) -> pixels
template <class Y, class TW>
Out layout(const In& in, const std::vector<Lvl>& lv, Y yOf, TW tw)
{
    Out o; o.pos.assign(lv.size(), Pos());
    const int W = in.R - in.L;
    if (!in.G || !in.G->ok()) { o.why = "no grid"; return o; }
    if (W < MIN_W) { o.why = "column too narrow"; return o; }
    if (!std::isfinite(in.last) || !(in.last > 0) || !std::isfinite(in.off)) { o.why = "no price"; return o; }
    const kol::Grid& G = *in.G; const size_t n = G.k.size();
    const double lastM = in.last - in.off;   // price in MenthorQ's terms
    auto add = [&](int k, int l, int t, int r, int b, unsigned col, unsigned fill, bool bold, int fs, int al, const std::string& s) {
        Item it; it.k = k; it.l = l; it.t = t; it.r = r; it.b = b; it.col = col; it.fill = fill; it.bold = bold; it.fs = fs; it.align = al; it.s = s; o.items.push_back(it); };
    // header: dot + "Levels" centred, "MenthorQ <time>" under it
    const int cx = (in.L + in.R) / 2, ty = in.top + 9, sy = in.top + 26;
    {   const int tw0 = tw("Levels", in.fs + 1, true);
        const int dl = cx - tw0 / 2 - 14; const unsigned dot = in.stale ? C_AMBER : C_PUT; add(0, dl, ty - 4, dl + 8, ty + 4, dot, dot, false, in.fs, 0, "");
        add(1, cx, ty, 0, 0, C_TXT, 0, true, in.fs + 1, 2, "Levels");
        add(1, cx, sy, 0, 0, C_MUT, 0, false, in.fs, 2, (G.src.empty() ? std::string("MenthorQ") : G.src) + " " + in.gridTime); }   // (2026-12-22) "SPX 2:41 PM" when the numbers are the SPX chain's (NQ: NDX)
    int headH = HEAD_H;
    std::vector<std::pair<std::string, unsigned> > head;
    for (int sd = 0; sd < 2; ++sd) {   // (1.1.0) the read on top: the PS, then the CR - always, on screen or not
        const kol::Chip& c = sd == 0 ? in.ps : in.cr; if (!c.on || !std::isfinite(c.k)) continue;
        const std::string nm = sd == 0 ? in.psName : in.crName, a0 = sd == 0 ? "PS " : "CR ", rt = ratioText(c.ratio), kt = kol::strikeText(c.k);
        char d[48]; std::snprintf(d, sizeof d, " \xB7 %.*f pts", std::max(0, std::min(6, in.dec)), std::fabs(c.k + in.off - in.last));
        std::string t = a0 + (nm.empty() ? std::string() : nm + " ") + kt + " " + rt + d;
        if (tw(t, in.fs, false) > W - 12) t = a0 + (nm.empty() ? kt : nm) + " " + rt + d;   // too long: the name without the strike
        if (tw(t, in.fs, false) > W - 12) t = a0 + kt + " " + rt;
        head.push_back(std::make_pair(t, sd == 0 ? C_PUT : C_CALL)); }
    for (const std::pair<std::string, unsigned>& h : in.head) head.push_back(h);
    if (!head.empty()) {   // the read lines, left-aligned, a rule under them (as the Options Profile)
        int y = in.top + HEAD_H + 2;
        for (const std::pair<std::string, unsigned>& h : head) { add(1, in.L + 6, y, 0, 0, h.second, 0, false, in.fs, 0, h.first); y += 19; }
        add(2, in.L + 4, y - 6, in.R - 4, y - 6, 0x003A4350, 0, false, in.fs, 0, ""); headH = y - in.top + 2; }
    const int rowH = in.bh + 2;
    o.bandTop = in.top + headH + in.upRows * rowH; o.bandBot = in.bot - in.dnRows * rowH;
    o.upY = in.top + headH + rowH / 2; o.dnY = in.bot - rowH / 2;
    if (o.bandBot - o.bandTop < 30) { o.why = "no room"; o.items.clear(); return o; }
    // the strikes in the band
    struct Row { size_t i; int y; double putOI, putV, callOI, callV, putI, callI; bool below; };
    std::vector<Row> rows;
    for (size_t i = 0; i < n; ++i) {
        const double px = G.k[i] + in.off; const int y = yOf(px);
        if (y - 14 < o.bandTop || y + 22 > o.bandBot) continue;   // (review minor) room for the two-tag stack and the ratio under the badge
        Row r; r.i = i; r.y = y; r.putOI = std::max(0.0, G.oiP[i]); r.putV = std::max(0.0, G.put[i]); r.callOI = std::max(0.0, G.oiC[i]);
        r.callV = std::max(0.0, G.vol[i] - G.put[i]); r.putI = r.putOI + r.putV; r.callI = r.callOI + r.callV; r.below = G.k[i] <= lastM; rows.push_back(r);
    }
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.y < b.y; });   // top first
    if (rows.empty()) { o.why = "no strike on screen"; o.items.clear(); return o; }   // (zoomed in between two strikes) the host keeps the 2.97.0 badges
    int gap = 1000; for (size_t i = 1; i < rows.size(); ++i) gap = std::min(gap, std::abs(rows[i].y - rows[i - 1].y));
    o.gap = gap;
    const int h = std::max(2, std::min(BAR_H, gap / 2 - 1));
    const bool oneTag = gap < 26, keyOnly = gap < 14;
    double mx = 0; for (const Row& r : rows) mx = std::max(mx, std::max(r.putI, r.callI)); o.mx = mx;
    // mOI: the most open interest on each side
    long moiP = -1, moiC = -1, mvP = -1, mvC = -1;   // mvP / mvC: (2026-12-22 16:02 "lets use mG, mV and mOI") the most volume today, puts below / calls above
    for (size_t j = 0; j < rows.size(); ++j) { const Row& r = rows[j];
        if (r.below) { if (r.putV > 0 && (mvP < 0 || r.putV > rows[(size_t)mvP].putV)) mvP = (long)j; } else if (r.callV > 0 && (mvC < 0 || r.callV > rows[(size_t)mvC].callV)) mvC = (long)j;
        if (r.below) { if (r.putOI > 0 && (moiP < 0 || r.putOI > rows[(size_t)moiP].putOI)) moiP = (long)j; }
        else if (r.callOI > 0 && (moiC < 0 || r.callOI > rows[(size_t)moiC].callOI)) moiC = (long)j; }
    // (2026-12-22, Rassul 15:58 "we considered mG which is max gamma right ?") mG: the strike on screen with the biggest net GEX, either sign
    long mgJ = -1; if (G.gex.size() == n) for (size_t j = 0; j < rows.size(); ++j) { const double q = std::fabs(G.gex[rows[j].i]); if (std::isfinite(q) && q > 0 && (mgJ < 0 || q > std::fabs(G.gex[rows[(size_t)mgJ].i]))) mgJ = (long)j; }
    // each level -> its strike row
    double step = 0; for (size_t i = 1; i < n; ++i) { const double d = G.k[i] - G.k[i - 1]; if (d > 0 && (step <= 0 || d < step)) step = d; }
    const double eps = step > 0 ? step * 1e-6 : 1e-9;
    std::vector<long> rowOf(lv.size(), -1);
    for (size_t L = 0; L < lv.size(); ++L) {
        const Lvl& x = lv[L]; if (!std::isfinite(x.px)) continue;
        long best = -1;
        if (x.chip && std::isfinite(x.chipK)) for (size_t j = 0; j < rows.size(); ++j) if (std::fabs(G.k[rows[j].i] - x.chipK) <= eps) { best = (long)j; break; }
        if (best < 0) {
            const double m = x.px - in.off; const bool ps = x.px <= in.last;
            for (size_t j = 0; j < rows.size(); ++j) {
                if (best < 0) { best = (long)j; continue; }
                const double d = std::fabs(G.k[rows[j].i] - m), db = std::fabs(G.k[rows[(size_t)best].i] - m);
                const double ij = ps ? rows[j].putI : rows[j].callI, ib = ps ? rows[(size_t)best].putI : rows[(size_t)best].callI;
                if (d < db - eps || (std::fabs(d - db) <= eps && ij > ib)) best = (long)j; } }
        rowOf[L] = best;
    }
    // per row: the PS / CR (its owner) and the names in order
    std::vector<long> chipOf(rows.size(), -1); std::vector<std::vector<size_t> > names(rows.size());
    for (size_t L = 0; L < lv.size(); ++L) { if (rowOf[L] < 0) continue; const size_t j = (size_t)rowOf[L]; names[j].push_back(L);
        if (lv[L].chip && chipOf[j] < 0 && std::isfinite(lv[L].chipK) && std::fabs(G.k[rows[j].i] - lv[L].chipK) <= eps) chipOf[j] = (long)L; }
    std::vector<const kol::Chip*> wallOf(rows.size(), nullptr);   // (1.1.0) the PS / CR strike's row
    for (size_t j = 0; j < rows.size(); ++j) { if (in.ps.on && std::fabs(G.k[rows[j].i] - in.ps.k) <= eps) wallOf[j] = &in.ps; else if (in.cr.on && std::fabs(G.k[rows[j].i] - in.cr.k) <= eps) wallOf[j] = &in.cr; }
    for (size_t j = 0; j < rows.size(); ++j) {
        const double kp = G.k[rows[j].i] + in.off; const long ow = chipOf[j];
        std::stable_sort(names[j].begin(), names[j].end(), [&](size_t a, size_t b) {
            if ((long)a == ow || (long)b == ow) return (long)a == ow && (long)b != ow;
            if (lv[a].key != lv[b].key) return lv[a].key;   // (review 1.1) the key levels before the gamma / volume outlines
            const double da = std::fabs(lv[a].px - kp), db = std::fabs(lv[b].px - kp);
            if (std::fabs(da - db) > 1e-9) return da < db;
            return lv[a].px > lv[b].px; }); }
    // geometry (left to right, from price outward): names [L+4, xP-4) | badge [xP, xP+BADGE_W] | tags | amount (right-aligned) | bars <- R-6
    int profW = std::min(PROF_W, W - 4), nw = W - profW;
    if (nw < 40) { nw = std::min(40, W / 3); profW = W - nw; }
    const int xP = in.L + nw, bL = xP, bR = xP + BADGE_W, tagX = bR + 1;   // (1.1.1) was + 4: IRT draws left text about 4 px further right
    const int barR = in.R - 6, barW = std::max(20, std::min(BAR_W, profW - (BADGE_W + 4 + 30 + 4 + 36 + 6 + 6)));
    const int amtR = barR - barW - 5;
    // the rows
    for (size_t j = 0; j < rows.size(); ++j) {
        const Row& r = rows[j]; const int y = r.y; const kol::Chip* wl = wallOf[j];
        const bool moiRow = (long)j == moiP || (long)j == moiC, mvRow = (long)j == mvP || (long)j == mvC, mgRow = (long)j == mgJ, keyRow = wl || moiRow || mvRow || mgRow || !names[j].empty();
        const bool txt = !keyOnly || keyRow; ++o.rows; if (txt) ++o.rowsText;
        const double m = mx > 0 ? mx : 1.0;
        const int wcO = (int)std::lround(barW * r.callOI / m), wcV = (int)std::lround(barW * r.callV / m), wpO = (int)std::lround(barW * r.putOI / m), wpV = (int)std::lround(barW * r.putV / m);
        if (wcO > 0) add(0, barR - wcO, y - h - 1, barR, y - 1, C_CALL_OI, C_CALL_OI, false, in.fs, 0, "");   // (review minor) no zero-width boxes
        if (wcV > 0) add(0, barR - wcO - wcV, y - h - 1, barR - wcO, y - 1, C_CALL, C_CALL, false, in.fs, 0, "");
        if (wpO > 0) add(0, barR - wpO, y + 1, barR, y + h + 1, C_PUT_OI, C_PUT_OI, false, in.fs, 0, "");
        if (wpV > 0) add(0, barR - wpO - wpV, y + 1, barR - wpO, y + h + 1, C_PUT, C_PUT, false, in.fs, 0, "");
        if (!txt) continue;
        const bool putSide = wl ? wl->ps : r.putI != r.callI ? r.putI > r.callI : r.below;   // (1.1.2) the longer bar; (1.1.0) a PS / CR row shows its own side's amount (it keeps its side within 0.2 step of price)
        const size_t amtAt = o.items.size(); const double amt = putSide ? r.putI : r.callI;
        add(1, amtR, y + (putSide ? 3 : -3), 0, 0, putSide ? C_PUT : C_CALL, 0, false, in.fs, 1, amountText(amt));
        std::vector<std::string> tg; if (wl && kol::vOverOi(*wl)) ++o.voi;   // (2026-12-22) V>OI: counted for the status file, no longer drawn (true nearly everywhere)
        if (moiRow || mvRow) tg.push_back(moiRow && mvRow ? "mV,OI" : mvRow ? "mV" : "mOI");
        o.moi += moiRow; o.mv += mvRow;
        if (mgRow) { tg.push_back("mG"); ++o.mg; }
        if (oneTag && tg.size() > 1) tg.resize(1);
        int tgR = 0; for (const std::string& q : tg) tgR = std::max(tgR, tagX + tw(q, in.fs, false));
        if (tgR > 0 && amt >= 1000 && tgR + 8 > amtR - tw(o.items[amtAt].s, in.fs, false)) {   // (2026-12-22) "45.9k" beside a wide tag: "46k"; (1.1.1, Rassul 2026-12-23 08:57 his NQ chart: "1,207" ran into "mV,OI") "1.2k"
            char b[32]; std::snprintf(b, sizeof b, amt >= 999500 ? "%.0fM" : amt < 9950 ? "%.1fk" : "%.0fk", amt / (amt >= 999500 ? 1000000.0 : 1000.0)); o.items[amtAt].s = b; }
        if (tg.size() == 1) add(1, tagX, y, 0, 0, C_TXT, 0, false, in.fs, 0, tg[0]);
        else if (tg.size() == 2) { add(1, tagX, y - 6, 0, 0, C_TXT, 0, false, in.fs, 0, tg[0]); add(1, tagX, y + 7, 0, 0, C_TXT, 0, false, in.fs, 0, tg[1]); }
        if (wl) { const kol::Chip& c = *wl; const unsigned cc = c.ps ? C_PUT : C_CALL;
            add(0, bL, y - 8, bR, y + 7, cc, cc, false, in.fs, 0, "");
            add(1, (bL + bR) / 2, y, 0, 0, c.ps ? C_BADGE_TXT_G : C_BADGE_TXT_R, 0, true, in.fs, 2, c.ps ? "PS" : "CR");
            if (!oneTag) add(1, (bL + bR) / 2, y + 16, 0, 0, cc, 0, true, in.fs, 2, ratioText(c.ratio));
            if (c.ps) ++o.ps; else ++o.cr; }
    }
    // the names: on their row, never overlapping, NEVER dropped (review 1.1): a name that does not fit goes into the last badge's "+" (as
    // "ONL+" in 2.96.0) - its line, tick and record stay; a row that would move more than maxPush below itself (review 1.3) or past the band
    // joins the badge above it the same way
    const int nL = in.L + 4, nR = xP - 4, plusW = tw("+", in.kf, true); int prevB = -1000000; long lastL = -1;
    auto mergeInto = [&](size_t L, long into) { const Pos& q = o.pos[(size_t)into]; Pos& p = o.pos[L]; p = q; p.merged = true; p.plus = false; p.moved = true;
        Pos& d = o.pos[(size_t)into]; if (!d.plus) { d.plus = true; if (lv[(size_t)into].name.empty() || lv[(size_t)into].name.back() != '+') d.w += plusW; }
        if (d.x + d.w > nR) { d.w = std::max(0, nR - d.x); }
        ++o.namesCut; };
    for (size_t j = 0; j < rows.size(); ++j) {
        if (names[j].empty()) continue;
        int t = rows[j].y - in.bh / 2; bool mv = false;
        if (t < prevB + 1) { t = prevB + 1; mv = true; }
        if (lastL >= 0 && (t + in.bh > o.bandBot || t - (rows[j].y - in.bh / 2) > in.maxPush)) { for (size_t L : names[j]) mergeInto(L, lastL); continue; }
        if (t + in.bh > o.bandBot) { for (size_t L : names[j]) { (void)L; ++o.hidden; } continue; }   // the first row cannot fit at all
        std::vector<int> w(names[j].size()); for (size_t q = 0; q < names[j].size(); ++q) w[q] = tw(lv[names[j][q]].name, in.kf, true) + 8;
        size_t k = 0; int x = nL;   // how many fit whole; with any left over, the last one kept needs room for its "+"
        while (k < w.size() && x + w[k] <= nR) { x += w[k] + 3; ++k; }
        if (k < w.size()) { while (k > 1) { int e = nL; for (size_t q = 0; q < k; ++q) e += w[q] + (q + 1 < k ? 3 : 0); if (e + plusW <= nR) break; --k; } if (k == 0) k = 1; }
        x = nL;
        for (size_t q = 0; q < names[j].size(); ++q) { const size_t L = names[j][q];
            if (q < k) { Pos& p = o.pos[L]; p.on = true; p.x = x; p.y = t + in.bh / 2; p.w = std::min(w[q], nR - x); p.row = (int)j; p.moved = mv; p.tickX = nL; if (mv) ++o.moved; x += w[q] + 3; lastL = (long)L; }
            else mergeInto(L, (long)names[j][k - 1]); }
        if (k < names[j].size()) { Pos& d = o.pos[names[j][k - 1]]; if (d.x + d.w > nR) d.w = nR - d.x; }
        prevB = t + in.bh;
    }
    o.ok = true; o.why = "ok";
    return o;
}

}   // namespace lvp
