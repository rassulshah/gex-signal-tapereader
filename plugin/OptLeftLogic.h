// OptLeftLogic.h 1.2.0 (2026-12-20, lsOptionsProfile 2.0.0 / 2.1.0) - THE OPTIONS PROFILE ON THE LEFT of the price pane, for Price Wave's newest
// Rly / Cob / BO (or BD / bearish Cob).
// Rassul 2026-12-20 12:34 CT "im thinking of having a seperate options profile on the left side of the chart that will have the CR and PS bades
// and info", 15:38 "the mixed colors bright and dim doesnt' make sense , just use one color t zone needs to be tigher", 15:41 "extend zone",
// 15:54 "just remove we will just keep it simple" (no reads in the header), 15:57 "A. keep as is", 16:05 "switch to Max OI ... just use Vol>OI",
// 16:07 "split the volume green bar by oi number in dark green", 16:10 "mOI and V>Oi", "mG", 16:14 "regarding put support it looks valid position",
// 17:35 "can you build the option profile we have so far ?" (mockup put-support-options.html, View 1).
//   header   "Options" / "since <the wave's extreme candle, h:mm AM>"
//   rows     every strike inside the wave (origin .. extreme, up to 0.25 ATR past either end): two bars, calls above (dark red = open interest,
//            red = traded today), puts below (dark green = open interest, green = traded today), one scale for the whole profile; the number
//            = the support side's interest (open interest + traded today: puts in an up wave, calls in a down wave)
//   tags     mOI = the most open interest of the support side in the wave; V>OI = traded today on that side more than its open interest;
//            mG = the biggest |net GEX|; at most two per row
//   badges   up wave:   PS = the strongest put interest (OI + today) at / below price; CR = the most calls ADDED since the extreme above price (5+)
//            down wave: CR = the strongest call interest at / above price; PS = the most puts ADDED since the extreme below price (5+)
//   zone     up wave: PS .. PS + 0.5 ATR; down wave: CR - 0.5 ATR .. CR (the host extends it from the extreme candle to the last candle or the
//            first close through it)
// Data: the dealer file's OVK / OVH / OVP rows (ovl::Hist) + its OVOP / OVOC / OVG rows (dealer_irt file rows 2.6: the newest grid's put /
// call open interest and net GEX per strike). SDK-free; tests_optprofile/t_olp.cpp.
#pragma once
#include "OptVolLogic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace olp {

static const char* const VERSION = "1.2.0";   // (1.2.0, the independent review of 2.1.0) the read's lines in regular weight with a width limit (Item maxW: the host trims what
// still does not fit), the status in bold within the column; layout's t0min: the column starts under the Event Calendar box when that box sits at the pane's top-left
// was VERSION "1.1.0";   // (1.1.0, 2026-12-20 22:48 / 22:54 CT Rassul "put this read at the top , below the ready line", "put the IV line first") HeadRead: the status line (dot + text) and the read lines (OptFlowLogic) under the title
// was VERSION "1.0.1";   // (1.0.1, 2026-12-20 22:31 CT Rassul "make the put support more transparent") C_ZONE_PUT / C_ZONE_CALL: the zone fill, 30% of the badge colour, drawn translucent
// was VERSION "1.0.0";   // + the independent review fixes (HOD / LOD keep-out of the whole column, short ground without data, dense rows, all-zero OI)
static const double PAD_ATR = 0.25;            // a strike up to 0.25 ATR past the wave's ends is in the profile
static const double ZONE_ATR = 0.5;            // the zone's height
static const double CR_MIN = 5;                // contracts added since the extreme for the added-side badge
static const long long SNAP_MAX_LAG_S = 15 * 60;   // the OI / GEX snapshot may lag the newest volume row by up to 15 min

struct Snap { bool ok = false; long long t = 0; std::vector<double> putOI, callOI, gex; };

// one OVOP / OVOC / OVG line into N (aligned with H.k); returns false when the line is one of them but unusable (N keeps what it had)
inline bool parseSnapLine(Snap& N, const ovl::Hist& H, const std::string& ln)
{
    int which = -1;
    if (ln.compare(0, 5, "OVOP|") == 0) which = 0; else if (ln.compare(0, 5, "OVOC|") == 0) which = 1; else if (ln.compare(0, 4, "OVG|") == 0) which = 2;
    if (which < 0) return true;
    const size_t s0 = which == 2 ? 4 : 5;
    const size_t a = ln.find('|', s0); if (a == std::string::npos) return false;
    const size_t b = ln.find('|', a + 1); if (b == std::string::npos) return false;
    char* e = nullptr; const std::string sodS = ln.substr(s0, a - s0); const long long sod = std::strtoll(sodS.c_str(), &e, 10);
    if (sodS.empty() || !e || *e || sod < 0 || sod >= 86400) return false;
    int y = 0, mo = 0, d = 0; if (std::sscanf(ln.substr(a + 1, b - a - 1).c_str(), "%d-%d-%d", &y, &mo, &d) != 3 || y < 2000 || mo < 1 || mo > 12 || d < 1 || d > 31) return false;
    std::vector<double> v; if (!ovl::splitNums(ln.substr(b + 1), v, ovl::MAX_K) || H.k.empty() || v.size() != H.k.size()) return false;
    if (which < 2) for (double x : v) if (x < 0) return false;
    const long long key = ovl::ctKey(y, mo, d, sod);
    if (key != N.t) { N = Snap(); N.t = key; }
    (which == 0 ? N.putOI : which == 1 ? N.callOI : N.gex).swap(v);
    N.ok = N.putOI.size() == H.k.size() && N.callOI.size() == H.k.size();
    return true;
}

struct Row {
    double k = 0, px = 0;                       // strike (MenthorQ) and its chart price (contract offset applied)
    double putOI = 0, callOI = 0, putVol = 0, callVol = 0, gex = 0, putAdd = 0, callAdd = 0;
    bool mOI = false, vOI = false, mG = false;
};
struct Out {
    bool ok = false; std::string why = "not built";
    int dir = 0; long long tExt = 0; bool oiOk = false;
    std::vector<Row> rows;                      // price order (low to high)
    int ps = -1, cr = -1, oiMax = -1, gMax = -1;
    bool zone = false; double zLo = 0, zHi = 0;
    double mx = 0;                              // the bar scale: the biggest put or call interest in the profile
};
inline double putInt(const Row& r) { return r.putOI + r.putVol; }
inline double callInt(const Row& r) { return r.callOI + r.callVol; }
// the number at the row: the support side's interest
inline double sideInt(const Row& r, int dir) { return dir < 0 ? callInt(r) : putInt(r); }

// H = the volume rows; N = the newest OI / GEX snapshot; tExt = the wave's extreme candle (ovl::ctKey, Central); off = chart - MenthorQ;
// dir +1 up / -1 down; org / ext = the wave's origin / extreme (chart prices); atr = ATR(13) of the chart; price = the last price
inline Out build(const ovl::Hist& H, const Snap& N, long long tExt, double off, int dir, double org, double ext, double atr, double price)
{
    Out o;
    if (!H.ok()) { o.why = "no options volume in the dealer file"; return o; }
    if (dir == 0 || tExt <= 0 || !std::isfinite(org) || !std::isfinite(ext) || !(org > 0) || !(ext > 0)) { o.why = "no Price Wave wave"; return o; }
    if (!std::isfinite(price) || !(price > 0)) { o.why = "no price"; return o; }
    if (!std::isfinite(atr) || !(atr > 0)) { o.why = "no ATR"; return o; }
    const size_t n = H.v.size() - 1;
    if (H.p.size() != H.v.size() || H.p[n].size() != H.k.size()) { o.why = "the dealer file has no puts split (OVP rows)"; return o; }
    int b = -1; for (int i = (int)H.t.size() - 1; i >= 0; --i) if (H.t[(size_t)i] <= tExt) { b = i; break; }
    const bool baseOk = b >= 0 && H.p[(size_t)b].size() == H.k.size();
    o.dir = dir; o.tExt = tExt;
    o.oiOk = N.ok && N.putOI.size() == H.k.size() && std::llabs(N.t - H.t[n]) <= SNAP_MAX_LAG_S;
    if (o.oiOk) { double sum = 0; for (size_t i = 0; i < N.putOI.size(); ++i) sum += N.putOI[i] + N.callOI[i]; if (!(sum > 0)) o.oiOk = false; }   // (review) an all-zero snapshot = no OI
    const double pad = PAD_ATR * atr, lo = std::min(org, ext) - pad, hi = std::max(org, ext) + pad;
    for (size_t i = 0; i < H.k.size(); ++i) {
        const double px = H.k[i] + off; if (px < lo - 1e-9 || px > hi + 1e-9) continue;
        Row r; r.k = H.k[i]; r.px = px;
        r.putVol = std::max(0.0, H.p[n][i]); r.callVol = std::max(0.0, H.v[n][i] - H.p[n][i]);
        if (baseOk) { r.putAdd = std::max(0.0, r.putVol - std::max(0.0, H.p[(size_t)b][i])); r.callAdd = std::max(0.0, r.callVol - std::max(0.0, H.v[(size_t)b][i] - H.p[(size_t)b][i])); }
        if (o.oiOk) { r.putOI = N.putOI[i]; r.callOI = N.callOI[i]; if (N.gex.size() == H.k.size() && std::isfinite(N.gex[i])) r.gex = N.gex[i]; }
        o.rows.push_back(r);
    }
    if (o.rows.empty()) { o.why = "no strikes inside the wave"; return o; }
    double bi = 0, ba = 0, bo = 0, bg = 0;
    for (size_t i = 0; i < o.rows.size(); ++i) {
        const Row& r = o.rows[i];
        o.mx = std::max(o.mx, std::max(putInt(r), callInt(r)));
        if (dir > 0) {
            if (r.px <= price + 1e-9 && putInt(r) > bi) { bi = putInt(r); o.ps = (int)i; }
            if (r.px > price + 1e-9 && r.callAdd >= CR_MIN && r.callAdd > ba) { ba = r.callAdd; o.cr = (int)i; }
        } else {
            if (r.px >= price - 1e-9 && callInt(r) > bi) { bi = callInt(r); o.cr = (int)i; }
            if (r.px < price - 1e-9 && r.putAdd >= CR_MIN && r.putAdd > ba) { ba = r.putAdd; o.ps = (int)i; }
        }
        const double oi = dir > 0 ? r.putOI : r.callOI; if (oi > bo) { bo = oi; o.oiMax = (int)i; }
        if (std::fabs(r.gex) > bg) { bg = std::fabs(r.gex); o.gMax = (int)i; }
    }
    for (size_t i = 0; i < o.rows.size(); ++i) {
        Row& r = o.rows[i];
        r.mOI = (int)i == o.oiMax && o.oiOk;
        r.vOI = o.oiOk && (dir > 0 ? r.putVol > r.putOI : r.callVol > r.callOI);
        r.mG = (int)i == o.gMax && o.oiOk;
    }
    const int key = dir > 0 ? o.ps : o.cr;
    if (key >= 0) { const double k = o.rows[(size_t)key].px; o.zone = true; o.zLo = dir > 0 ? k : k - ZONE_ATR * atr; o.zHi = dir > 0 ? k + ZONE_ATR * atr : k; }
    o.ok = true; o.why.clear();
    return o;
}

// the zone's end: the first candle after the extreme that CLOSES through it (up wave: under zLo; down wave: over zHi), else -1 (to the last candle).
// closes may start at the extreme (iExt = 0) - the host passes only the candles from the extreme on
inline int zoneEnd(const std::vector<double>& closes, int iExt, const Out& o)
{
    if (!o.zone || iExt < 0) return -1;
    for (int i = iExt + 1; i < (int)closes.size(); ++i) { const double c = closes[(size_t)i]; if (!std::isfinite(c)) continue;
        if (o.dir > 0 ? c < o.zLo - 1e-9 : c > o.zHi + 1e-9) return i; }
    return -1;
}

inline std::string clock12(long long key) { const long long s = ((key % 86400) + 86400) % 86400; int h = (int)(s / 3600), m = (int)(s % 3600 / 60);
    const char* ap = h >= 12 ? "PM" : "AM"; h %= 12; if (h == 0) h = 12; char b[16]; std::snprintf(b, sizeof b, "%d:%02d %s", h, m, ap); return b; }
inline std::string strikeText(double k) { char b[24]; if (std::fabs(k - std::round(k)) < 1e-6) std::snprintf(b, sizeof b, "%.0f", k); else { std::snprintf(b, sizeof b, "%.4f", k); std::string s = b; while (!s.empty() && s.back() == '0') s.pop_back(); if (!s.empty() && s.back() == '.') s.pop_back(); return s; } return b; }
inline std::string priceText(double v, int dec) { char b[32]; std::snprintf(b, sizeof b, "%.*f", dec < 0 ? 2 : dec, v); return b; }
inline std::string tags(const Row& r) { std::string s; int n = 0; auto add = [&](const char* t) { if (n >= 2) return; s += (s.empty() ? "" : "\n"); s += t; ++n; };
    if (r.mOI) add("mOI");
    if (r.vOI) add("V>OI");
    if (r.mG) add("mG");
    return s; }

// ---- the column's drawing (SDK-free) ------------------------------------------------------------------------------------------------
static const int COL_W = 190, TITLE_H = 22, BAR_W = 44, BAR_H = 6;
static const unsigned C_ZONE_PUT = 0x000A3B1C, C_ZONE_CALL = 0x00481414;   // (1.0.1) the zone fill (translucent): 30% of C_PUT / C_CALL, so the candles show through
static const unsigned C_PUT_OI = 0x00166534, C_PUT = 0x0022C55E, C_CALL_OI = 0x007F1D1D, C_CALL = 0x00EF4444, C_TXT = 0x00E6E8EB, C_MUT = 0x009AA3AD,
                      C_SEP = 0x003A4350, C_BADGE_TXT_G = 0x00101A10, C_BADGE_TXT_R = 0x001A0B0B;
// colours as 0x00RRGGBB (the host converts to IRT's COLOR)
// (1.1.0) the read under the title: a status line with a dot, then up to 3 lines (text, colour)
struct HeadRead { bool on = false; unsigned dot = 0, statusCol = 0; std::string status; std::vector<std::pair<std::string, unsigned> > lines; };
static const int READ_LH = 18;                  // (1.1.0) one read line
inline int readH(const HeadRead* hr) { return hr && hr->on ? READ_LH * (1 + (int)hr->lines.size()) + 8 : 0; }
static const unsigned C_AMBER = 0x00EAB308;
struct Item { int k = 0; int l = 0, t = 0, r = 0, b = 0; std::string s; unsigned col = 0, fill = 0; bool bold = false; int fs = 10; int align = 0; int maxW = 0; };   // (1.2.0) maxW > 0: the host trims a text wider than this (px)   // k 0 rect, 1 text (align 0 left, 1 right, 2 centre), 2 line
struct Draw { bool ok = false; int l = 0, r = 0, shown = 0, hidden = 0; std::vector<Item> items; std::string why; };
// L = the column's left edge (the pane's left + 1); top / bot = the pane; yOf(price) = the chart's y; keep(l, t, r, b) = false when that
// rectangle would sit on something that must stay visible (the HOD / LOD table: rows and header are skipped there); bgParts(l, t, r, b)
// = the pieces of a fill that may be painted (the host cuts the table out; default: the whole rectangle)
inline Draw layout(const Out& o, const std::function<int(double)>& yOf, const std::function<bool(int, int, int, int)>& keep, int L, int top, int bot, unsigned bg,
                   const std::string& noData, int fs = 10,
                   const std::function<std::vector<std::vector<int> >(int, int, int, int)>& bgParts = std::function<std::vector<std::vector<int> >(int, int, int, int)>(),
                   const HeadRead* hr = nullptr, int t0min = 0)
{
    Draw d; d.l = L; d.r = L + COL_W;
    const int t0 = std::max(top + TITLE_H, t0min);   // the IRT title row stays clear; (1.2.0) t0min: under the Event Calendar box
    const int rh = readH(hr);       // (1.1.0) the read block's height (0 = none)
    if (bot - t0 < 80 + rh) { d.why = "pane too short"; return d; }
    const bool full = o.ok && noData.empty();   // (review) no data / nothing built: only the header's ground, never a tall empty panel
    const int gb = full ? bot : t0 + 36 + rh;
    {   std::vector<std::vector<int> > P; if (bgParts) P = bgParts(L, t0, L + COL_W, gb); else P.push_back(std::vector<int>{ L, t0, L + COL_W, gb });
        for (const std::vector<int>& q : P) { if (q.size() != 4 || q[2] <= q[0] || q[3] <= q[1]) continue; Item bgI; bgI.k = 0; bgI.l = q[0]; bgI.t = q[1]; bgI.r = q[2]; bgI.b = q[3]; bgI.col = bg; bgI.fill = bg; d.items.push_back(bgI); }
        if (full) { std::vector<std::vector<int> > S2; if (bgParts) S2 = bgParts(L + COL_W, t0, L + COL_W + 1, bot); else S2.push_back(std::vector<int>{ L + COL_W, t0, L + COL_W + 1, bot });
            for (const std::vector<int>& q : S2) { if (q.size() != 4 || q[3] <= q[1]) continue; Item sep; sep.k = 2; sep.l = L + COL_W; sep.t = q[1]; sep.r = L + COL_W; sep.b = q[3] - 1; sep.col = C_SEP; d.items.push_back(sep); } } }
    auto text = [&](int x, int y, const std::string& s, unsigned c, bool bold, int al, int f, int mw = 0) { Item it; it.k = 1; it.l = x; it.t = y; it.s = s; it.col = c; it.bold = bold; it.align = al; it.fs = f; it.maxW = mw; d.items.push_back(it); };
    auto rect = [&](int l, int t, int r, int b, unsigned c) { if (r <= l || b <= t) return; Item it; it.k = 0; it.l = l; it.t = t; it.r = r; it.b = b; it.col = c; it.fill = c; d.items.push_back(it); };
    const int cx = L + COL_W / 2;
    const bool hdr = keep(L, t0, L + COL_W, t0 + 36 + rh);   // (review) the header (and the read) never paint on the HOD / LOD table
    if (hdr) text(cx, t0 + 9, "Options", C_TXT, true, 2, fs + 1);
    // (1.1.0) the read: the status line (a dot + text) and the lines, under "since ..."; a thin rule under them
    auto readBlock = [&]() {
        if (!hdr || rh == 0) return;
        int y = t0 + 36 + READ_LH / 2;
        rect(L + 8, y - 4, L + 16, y + 4, hr->dot); text(L + 21, y, hr->status, hr->statusCol, true, 0, fs, COL_W - 23);
        for (const auto& ln : hr->lines) { y += READ_LH; text(L + 6, y, ln.first, ln.second, false, 0, fs, COL_W - 8); }   // (1.2.0) regular weight: "Calls bought 9.9x+ · Building ?" fits
        Item rule; rule.k = 2; rule.l = L; rule.t = t0 + 36 + rh - 3; rule.r = L + COL_W - 1; rule.b = rule.t; rule.col = C_SEP; d.items.push_back(rule); };
    if (!full) { if (hdr) text(cx, t0 + 26, noData.empty() ? o.why : noData, C_MUT, false, 2, fs); readBlock(); d.ok = true; return d; }
    if (hdr) text(cx, t0 + 26, "since " + clock12(o.tExt), C_MUT, false, 2, fs);
    readBlock();
    const int rowTop = t0 + 44 + rh, rowBot = bot - 6;
    // the visible rows and their spacing
    std::vector<std::pair<int, int> > vis;
    for (size_t i = 0; i < o.rows.size(); ++i) { const int y = yOf(o.rows[i].px); if (y < rowTop || y > rowBot) { ++d.hidden; continue; }
        if (!keep(L, y - 14, L + COL_W, y + 14)) { ++d.hidden; continue; } vis.push_back(std::make_pair(y, (int)i)); }   // (review) +-14: two-line tags and the badge
    int gap = 1000; for (size_t i = 1; i < vis.size(); ++i) gap = std::min(gap, std::abs(vis[i].first - vis[i - 1].first));
    const int h = std::max(2, std::min(BAR_H, gap / 2 - 1));
    const int bx = L + 6, numX = bx + BAR_W + 6, tagR = L + COL_W - 63, badgeL = L + COL_W - 60, badgeR = L + COL_W - 38, strikeR = L + COL_W - 4;
    // (review) close rows: under 26 px apart one tag at most; under 14 px text only on the PS / CR / mOI / mG rows
    const bool oneTag = gap < 26, keyOnly = gap < 14;
    for (const auto& v : vis) {
        const Row& r = o.rows[(size_t)v.second]; const int y = v.first, i = v.second;
        const bool keyRow = i == o.ps || i == o.cr || i == o.oiMax || i == o.gMax, txt = !keyOnly || keyRow;
        const double mx = o.mx > 0 ? o.mx : 1;
        const int wcO = (int)std::lround(BAR_W * r.callOI / mx), wcV = (int)std::lround(BAR_W * r.callVol / mx), wpO = (int)std::lround(BAR_W * r.putOI / mx), wpV = (int)std::lround(BAR_W * r.putVol / mx);
        rect(bx, y - h - 1, bx + wcO, y - 1, C_CALL_OI); rect(bx + wcO, y - h - 1, bx + wcO + wcV, y - 1, C_CALL);
        rect(bx, y + 1, bx + wpO, y + h + 1, C_PUT_OI); rect(bx + wpO, y + 1, bx + wpO + wpV, y + h + 1, C_PUT);
        if (txt) text(numX, y + (o.dir > 0 ? 3 : -3), ovl::amountText(sideInt(r, o.dir)), o.dir > 0 ? C_PUT : C_CALL, false, 0, fs);
        std::string tg = txt ? tags(r) : std::string();
        if (oneTag) { const size_t nl0 = tg.find('\n'); if (nl0 != std::string::npos) tg.erase(nl0); }
        if (!tg.empty()) { const size_t nl = tg.find('\n');
            if (nl == std::string::npos) text(tagR, y, tg, C_TXT, false, 1, fs);
            else { text(tagR, y - 6, tg.substr(0, nl), C_TXT, false, 1, fs); text(tagR, y + 7, tg.substr(nl + 1), C_TXT, false, 1, fs); } }
        if (i == o.ps || i == o.cr) { const bool ps = i == o.ps; Item bx2; bx2.k = 0; bx2.l = badgeL; bx2.t = y - 8; bx2.r = badgeR; bx2.b = y + 7; bx2.col = ps ? C_PUT : C_CALL; bx2.fill = bx2.col; d.items.push_back(bx2);
            text((badgeL + badgeR) / 2, y, ps ? "PS" : "CR", ps ? C_BADGE_TXT_G : C_BADGE_TXT_R, true, 2, fs); }
        if (txt) text(strikeR, y, strikeText(r.k), C_MUT, false, 1, fs);
        ++d.shown;
    }
    d.ok = true; return d;
}

// the status line
inline std::string statusText(const Out& o, int dec)
{
    if (!o.ok) return "not built: " + o.why;
    std::string s = std::string(o.dir > 0 ? "up" : "down") + " wave, since " + clock12(o.tExt) + ", strikes " + std::to_string(o.rows.size()) + (o.oiOk ? "" : " (no OI snapshot: bars = traded today only)");
    auto one = [&](const char* nm, int i, bool interest) { if (i < 0) { s += std::string(", ") + nm + " none"; return; } const Row& r = o.rows[(size_t)i];
        char b[96]; std::snprintf(b, sizeof b, ", %s %s (%s %.0f)", nm, strikeText(r.k).c_str(), interest ? "interest" : "added", interest ? (nm[0] == 'P' ? putInt(r) : callInt(r)) : (nm[0] == 'P' ? r.putAdd : r.callAdd)); s += b; };
    one("PS", o.ps, o.dir > 0); one("CR", o.cr, o.dir < 0);
    if (o.oiMax >= 0) s += ", mOI " + strikeText(o.rows[(size_t)o.oiMax].k);
    if (o.gMax >= 0) s += ", mG " + strikeText(o.rows[(size_t)o.gMax].k);
    if (o.zone) s += ", zone " + priceText(o.zLo, dec) + " - " + priceText(o.zHi, dec);
    return s;
}

}  // namespace olp
