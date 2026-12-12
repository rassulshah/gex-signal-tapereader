/********************************************************************************
 *  LiquidityColumn.cpp  --  Investor/RT RTX extension  lsLiquidityColumn  "Liquidity Profile (column)"  1.0.0  (2026-12-11)
 *
 *  Rassul 2026-12-11 18:36 CT "identify the liquidity poc in the liquidity profile, using the same rules we use for the volume poc",
 *  18:54 "can you draw the liquidity profile to the right ?", 18:56 "the liquidity profile should be pointed toward price",
 *  19:03 "i have liq profile alredy , create liquidityprofile indicator, make sure you check the design , code, memory leaks , error ,
 *  mistakes" (mockup claude.ai/artifact/NphHm56yUNySHD2fcxszxT: "Copper pullbacks v0.4", the old Liq Profile kept, "its own slot left of
 *  Opt Vol"), 19:08 "go.. make sure you do a qulaity check and independent quality review and check".
 *
 *  ADD it to the PRICE pane of a chart that has the Limit Profile (2.94.0+) and the Liq Profile (lsLiqProfile 1.6.0+). It draws nothing
 *  of its own data: lsLiqProfile profiles the latest Rly / Cob (Price Wave's, else the latest Block Profile drawing) and publishes the
 *  record (board key LRA_LCD_, LiqColumnLogic.h); this indicator reads it and draws, in the slot the Limit Profile reserves for it LEFT of
 *  the Options Profile's Opt Vol column (LRA_LCW_ -> LRA_LCR_):
 *    - three header lines: "< Liquidity", "Up 8:15 PM" (the extreme candle's time; "broken" once a candle traded through the origin) and
 *      "LPoc 5.5725" (violet; the price is never put beside the line, so it can never sit on a bar)
 *    - the zone's boxes at 1.5x+ (origin to the 38.2% retracement) as violet bars at their prices, anchored at the column's right edge and
 *      pointing LEFT toward price, length by ratio, the ratio left of each bar; a thin grey line at the right edge from the origin to the
 *      extreme; a box price has reached and lsLiqProfile has decided is drawn as its trace there: an outline (green / red when it held,
 *      grey when it broke), "A 2.6x" left of it (the letter and the ratio frozen at the touch, as lsLiqProfile's trace) and the lots inside the
 *      outline when they fit ("410 F", "300 pulled", "no MBO")
 *    - the LPoc (the volume-P rules on the liquidity, LiqColumnLogic.h view()) as a violet line from the extreme candle to the price area's
 *      right edge (it stops before a BIG / Delta column; with none it reaches the column)
 *    - "MBO nn% of pullback" when the order feed covered under 80% of the window
 *  No slot (no Limit Profile 2.94.0, or no room): nothing is drawn. No settings. Never touches orders. No order feed of its own.
 *  Status: lsFlexLevels\LiquidityColumn.status-<symbol>-<chart>-<spb>.txt (every 30 s).
 *  Independent review 2026-12-11 (before the first install), fixed: the LPoc jump is the volume P's (> 1.75x, swc::WB_JUMP) with its fallback
 *  (20,000-wave parity test with wavePocPick); decided boxes shown as lsLiqProfile's traces (frozen ratio, letter, lots); the record cleared when
 *  lsLiqProfile can no longer identify the chart; Price Wave's wave = its matching drawing; the Limit Profile drops the column BEFORE publishing
 *  its width on a squeezed chart; the LPoc line stops before a BIG / Delta column; the MBO line has its own row; a 10-min record age.
 ********************************************************************************/
#ifndef NOMINMAX
#define NOMINMAX
#endif
#if defined(_WIN32)
#include <windows.h>     // BEFORE irtsdk.h
#endif
#include "irtsdk.h"
#ifdef far
#undef far
#endif
#ifdef near
#undef near
#endif
#include "LiqColumnLogic.h"
#include "BannerBoard.h"
#include "ColumnBoard.h"   // the price area's right edge (the LPoc line never crosses another indicator's column)
#include "HostSlot.h"
#define LSPERF_PLUGIN "LiquidityColumn"
#include "PerfGuard.h"
#include "SettingsGuard.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <string>
#include <vector>

#pragma comment(lib, "kernel32.lib")

#define LQC_VERSION "1.0.0"   // = lqc::VERSION = the setVersion literal (gex-build reads it)
#define LQC_NAME "LiquidityColumn"
static const int COL_W = 130;                 // the width asked from the Limit Profile (it accepts 90..240)
static const long long REC_MAX_AGE_MS = 600000; // lsLiqProfile re-stamps the record once a second while it calcs or draws; 10 min older = it stopped
                                                // (review: generous, so a first paint after a quiet spell, drawn before lsLiqProfile's, never says "stopped")
static const unsigned C_VIOLET = 0x006A55B8, C_VIOLET_DIM = 0x00403560, C_LPOC = 0x00A78BFA, C_RATIO = 0x00C4B5FD,
                      C_HEAD = 0x00E6E8EC, C_MUT = 0x008A909C, C_SEP = 0x002C313D, C_LINE = 0x004B5563,
                      C_TR_G = 0x0019703F, C_TR_R = 0x008E2B2B, C_TR_X = 0x004B505C, C_TX_G = 0x0022C55E, C_TX_R = 0x00EF4444, C_TAG = 0x009CA3AF;   // lsLiqProfile's trace colours

static std::string lqcFlexDir() { const char* up = getenv("USERPROFILE"); return std::string(up ? up : "C:") + "\\InvestorRT\\rtx\\lsFlexLevels\\"; }
static long long lqcNowMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static short lqcS(int v) { return (short)(v < -32000 ? -32000 : v > 32000 ? 32000 : v); }
// local wall-clock seconds on lsLiqProfile's scale (days from 1970 x 86400 + h:m:s of the bar's local time) - the record's t2 uses it
static long long lqcDays(long long y, unsigned m, unsigned d) {
    y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long long)doe - 719468;
}
static long long lqcFromTm(const struct tm& t) { return lqcDays(t.tm_year + 1900, (unsigned)t.tm_mon + 1, (unsigned)t.tm_mday) * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec; }

struct LCState {
    std::string sym, chart, symKey; long spb = 0;
    cb::Peers peers;                                   // the other columns (BIG / Delta) between the price area and this slot
    long long boardMs = -100000, statusMs = -100000;
    double tick = 0; int dec = 2;
    // the record
    std::string recWhy = "not read yet"; bool recOk = false; lqc::Col col; lqc::View view; std::string recLast; long long recAgeMs = -1;
    // the extreme candle (cached per record time / bar count / newest bar)
    long long i2T = -1; long i2N = -1; long long i2Last = -1; long i2 = -1;
    // what was drawn
    std::string place = "not drawn yet"; int boxes = 0, labelsSkipped = 0; bool lpocDrawn = false; std::string lpocWhy = "-";
    long long draws = 0;
};

class LiquidityColumn : public cppExtension {
public:
    SS_SAFE_DIALOG(LiquidityColumn, LQC_NAME)
    LiquidityColumn() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    HostSlot<LCState> slot_;
    void clear() { LCState* S = slot_.get(this, false); if (S) unboard(*S); slot_.release(this); }
    void unboard(LCState& S) { if (!S.sym.empty()) bb::bbSet(bb::key("LRA_LCW_", S.sym, S.spb, S.chart), std::string()); }
    void pump();
    void identify(LCState& S);
    void board(LCState& S, long long now);
    void readRecord(LCState& S, long long now);
    long extremeBar(LCState& S);
    void status(LCState& S, long long now);
    long long localSec(RTDATE d) { struct tm t; std::memset(&t, 0, sizeof t); if (!getLocaltime(d, &t) || t.tm_mon < 0 || t.tm_mon > 11 || t.tm_mday < 1 || t.tm_mday > 31) return 0; return lqcFromTm(t); }
    int textW(const char* s, int sz, bool bold) { FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f); return (int)getTextWidth(s, -1); }
    void text(int x, int y, const char* s, unsigned col, int sz, bool bold, int align)   // align 0 left, 1 right, 2 centre; y = the text's middle
    {
        FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f); setTextColor((COLOR)col);
        const int yy = y - (int)(sz * 0.45f + 0.5f); RCT rc;
        if (align == 1) { rc.set(lqcS(x - 400), lqcS(yy - sz), lqcS(x), lqcS(yy + sz)); rc.drawText(s, false, true); }
        else if (align == 2) { rc.set(lqcS(x - 300), lqcS(yy - sz), lqcS(x + 300), lqcS(yy + sz)); rc.drawText(s, true, false); }
        else { rc.set(lqcS(x), lqcS(yy - sz), lqcS(x + 600), lqcS(yy + sz)); rc.drawText(s, false, false); }
    }
    std::string fit(std::string t, int sz, bool bold, int avail) {   // too wide: the last words go, then letters
        while (!t.empty() && textW(t.c_str(), sz, bold) > avail) { const size_t k = t.rfind(' '); if (k == std::string::npos || k == 0) t.pop_back(); else t.erase(k); }
        return t; }
    void box(int l, int t, int r, int b, unsigned fill) { RCT rc; rc.set(lqcS(l), lqcS(t), lqcS(r), lqcS(b)); setPen((COLOR)fill, 1, P_SOLID); rc.draw(0, (COLOR)fill, (COLOR)fill, DRAW_OPAQUE, PAT_SOLID); }
    void seg(int x1, int y1, int x2, int y2, unsigned col, int w) { setPen((COLOR)col, (short)w, P_SOLID); PNT a; a.set(0, 0.0f); a.h = lqcS(x1); a.v = lqcS(y1); a.setDrawPosition(); PNT b; b.set(0, 0.0f); b.h = lqcS(x2); b.v = lqcS(y2); b.drawLineTo(); }
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
int cppExtension::done(void) { LiquidityColumn* me = static_cast<LiquidityColumn*>(this); try { me->clear(); } catch (...) {} return RTX_OK; }
int cppExtension::destroy(void) { LiquidityColumn* me = static_cast<LiquidityColumn*>(this); try { me->clear(); } catch (...) {} return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); LiquidityColumn* me = static_cast<LiquidityColumn*>(this); try { me->pump(); } catch (...) {} return RTX_OK; }

// this chart's symbol / bar size / label (the board keys); a change clears the old width request and the cached record
void LiquidityColumn::identify(LCState& S)
{
    const char* sy = getSymbol(); const char* cl = getChartLabel(); long spb = getSecondsPerBar(); if (spb < 0) spb = 0;
    const std::string sym = sy ? sy : "", chart = cl ? cl : "";
    if (sym != S.sym || spb != S.spb || chart != S.chart) {
        unboard(S);
        LCState fresh; fresh.draws = S.draws; S = fresh;
        S.sym = sym; S.spb = spb; S.chart = chart;
        for (char c : sym) if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) S.symKey += c;
        if (S.symKey.empty()) S.symKey = "X";
        std::string ck; for (char c : chart) if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) ck += c;   // (review) two charts of one symbol: two files
        if (!ck.empty()) S.symKey += "-" + ck.substr(0, 24);
    }
    const double tick = (double)getProperty(SYM_TICKINCR);
    if (std::isfinite(tick) && tick > 0 && tick < 1000 && tick != S.tick) { S.tick = tick; S.dec = lqc::decimalsOf(tick); }
}

// the width request for the Limit Profile ("<ms>|<px>"), at most once a second, from calc and draw (a quiet chart keeps its slot)
void LiquidityColumn::board(LCState& S, long long now)
{
    if (S.sym.empty() || S.spb <= 0) return;
    if (now - S.boardMs < 1000 && now >= S.boardMs) return;
    S.boardMs = now;
    bb::bbSet(bb::key("LRA_LCW_", S.sym, S.spb, S.chart), std::to_string(now) + "|" + std::to_string(COL_W));
}

// lsLiqProfile's record for this chart: strict, fresh (30 s), decoded only when its text changes
void LiquidityColumn::readRecord(LCState& S, long long now)
{
    std::string v;
    if (S.sym.empty() || !bb::bbGet(bb::key("LRA_LCD_", S.sym, S.spb, S.chart), v) || v.empty()) {
        std::string lv; const bool liqOn = !S.sym.empty() && bb::bbGet(bb::key("LRA_LVW_", S.sym, S.spb, S.chart), lv) && !lv.empty();
        S.recOk = false; S.recLast.clear(); S.recAgeMs = -1; S.recWhy = liqOn ? "no Rly / Cob" : "no Liq Profile"; return; }
    {   const size_t b = v.find('|'); long long ms = -1;   // the age first (cheap): the text changes every second (the stamp)
        if (b == std::string::npos || !lqc::numL(v.substr(0, b), ms) || ms < 0) { S.recOk = false; S.recWhy = "bad record"; return; }
        S.recAgeMs = now >= ms ? now - ms : -1;
        if (now < ms || now - ms > REC_MAX_AGE_MS) { S.recOk = false; S.recWhy = "Liq Profile stopped"; return; } }
    const std::string body = v.substr(v.find('|'));   // everything but the stamp: decode only when the wave / boxes change
    if (S.recOk && body == S.recLast) return;
    lqc::Col c; std::string why;
    if (!lqc::dec(v, now, REC_MAX_AGE_MS, c, why)) { S.recOk = false; S.recLast.clear(); S.recWhy = "bad record: " + why; return; }
    S.col = c; S.view = lqc::view(c); S.recOk = S.view.ok; S.recLast = body; S.recWhy = S.recOk ? "ok" : "view";
}

// the extreme candle's index (the newest candle at or before the record's t2), cached per t2 / bar count / newest bar time
long LiquidityColumn::extremeBar(LCState& S)
{
    const long n = getBarCount(); if (n < 1 || !S.recOk) return -1;
    RTARRAYI times(barDateTime); if ((long)times.count < n) return -1;
    const long long last = (long long)times[n - 1];
    if (S.i2T == S.col.t2 && S.i2N == n && S.i2Last == last) return S.i2;
    S.i2T = S.col.t2; S.i2N = n; S.i2Last = last;
    S.i2 = lqc::barBack(n, S.col.t2, [&](long i) { return localSec((RTDATE)times[i]); });
    return S.i2;
}

void LiquidityColumn::status(LCState& S, long long now)
{
    if (now - S.statusMs < 30000 && now >= S.statusMs) return;
    S.statusMs = now;
    if (S.sym.empty()) return;
    const std::string p = lqcFlexDir() + "LiquidityColumn.status-" + S.symKey + "-" + std::to_string(S.spb) + ".txt", tmp = p + ".tmp";
    {   std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (!f) return;
        const lqc::Col& c = S.col; const lqc::View& w = S.view;
        f << "VERSION,lsLiquidityColumn " << LQC_VERSION << ",LiqColumnLogic " << lqc::VERSION << "\n"
          << "CHART," << S.sym << "," << S.spb << "," << S.chart << ",tick " << lqc::num(S.tick) << ",decimals " << S.dec << "\n"
          << "PLACE," << S.place << "\n"
          << "RECORD," << S.recWhy << ",age ms " << S.recAgeMs << "\n";
        if (S.recOk) {
            f << "WAVE," << (c.dir > 0 ? "up" : "down") << ",origin " << lqc::num(c.org) << ",extreme " << lqc::num(c.ext) << ",t2 " << lqc::hm12(c.t2)
              << ",bar " << S.i2 << (c.frozen ? ",broken" : "") << ",cover " << lqc::num(c.cover) << ",minBox " << lqc::num(c.minBox) << "\n" << "BOXES";
            for (int i = 0; i < lqc::ZONE; ++i) { f << ","; if (c.st[i]) f << c.st[i] << " " << lqc::num(c.tr[i]) << " (live " << lqc::num(w.ratio[i]) << ")"; else f << lqc::num(w.ratio[i]); f << (w.shown[i] ? "*" : "") << (w.hl[i] ? "h" : ""); }
            f << "\n" << "LPOC," << (std::isfinite(w.lpoc) ? lqc::priceText(w.lpoc, S.dec) + " box " + std::to_string(w.lbox) + (w.fallback ? std::string(" (no highlighted box: the busiest price to the 50%)") : " (first highlighted " + std::to_string(w.first) + ")") : std::string("none")) << ",drawn " << (S.lpocDrawn ? "yes" : S.lpocWhy) << "\n";
        }
        f << "DRAWN,boxes " << S.boxes << ",labels skipped " << S.labelsSkipped << ",draws " << S.draws << ",slots made " << hostSlotMade() << "\n";
        f.flush(); if (!f) { f.close(); std::remove(tmp.c_str()); return; } }
    std::remove(p.c_str()); if (std::rename(tmp.c_str(), p.c_str()) != 0) std::remove(tmp.c_str());
}

void LiquidityColumn::pump()
{
    LCState* S = slot_.get(this, true); if (!S) return;
    identify(*S);
    const long long now = lqcNowMs();
    board(*S, now);
    readRecord(*S, now);
    status(*S, now);
}

int LiquidityColumn::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    LCState* S = slot_.get(this, false);
    if (!S || S->sym.empty()) return RTX_OK;   // draw never creates the state
    try {
        ++S->draws; S->boxes = 0; S->labelsSkipped = 0; S->lpocDrawn = false; S->lpocWhy = "-";
        const long long now = lqcNowMs();
        board(*S, now);            // a quiet chart (no ticks) keeps its slot
        readRecord(*S, now);       // and its record age is checked on every paint
        RCT pane; pane.getPaneRect(false);
        const int top = (int)pane.top, bot = (int)pane.bottom;
        // the slot the Limit Profile reserved LEFT of the Options Profile (it clears it when it has no room or is removed): none = nothing drawn
        bb::Rect R; std::string v;
        const bool slot = bb::bbGet(bb::key("LRA_LCR_", S->sym, S->spb, S->chart), v) && bb::decBanner(v, -1, R) && R.r - R.l >= 90 && R.l > (int)pane.left && R.r <= (int)pane.right + 1;
        if (!slot) { S->place = "no slot (no Limit Profile 2.94.0+ or no room): nothing drawn"; return RTX_OK; }
        S->place = "Limit Profile slot " + std::to_string(R.l) + "-" + std::to_string(R.r);
        const int L = R.l, Rt = R.r, W = Rt - L, zf = 10, th = zf + 4;
        const unsigned bg = (unsigned)getBackgroundColor();
        box(L, top, Rt, bot, bg);
        seg(L, top, L, bot, C_SEP, 1);
        text(L + W / 2, top + 4 + th / 2, "< Liquidity", C_HEAD, zf, true, 2);
        const int y2 = top + 4 + th + th / 2, y3 = y2 + th, yTop = top + 3 * th + 8;
        if (!S->recOk) { text(L + W / 2, y2, fit(S->recWhy, zf, false, W - 6).c_str(), C_MUT, zf, false, 2); return RTX_OK; }
        const lqc::Col& c = S->col; const lqc::View& w = S->view;
        {   std::string h2 = std::string(c.dir > 0 ? "Up " : "Down ") + lqc::hm12(c.t2) + (c.frozen ? " broken" : "");
            text(L + W / 2, y2, fit(h2, zf, false, W - 6).c_str(), C_MUT, zf, false, 2);
            if (std::isfinite(w.lpoc)) text(L + W / 2, y3, fit("LPoc " + lqc::priceText(w.lpoc, S->dec), zf, true, W - 6).c_str(), C_LPOC, zf, true, 2); }
        const bool lowCover = c.cover < 0.8;
        const int yBot = lowCover ? bot - th - 4 : bot;   // (review) the cover line has its own row: no bar under it
        if (lowCover) { char cb2[48]; std::snprintf(cb2, sizeof cb2, "MBO %d%% of pullback", (int)std::lround(c.cover * 100));
            text(L + W / 2, bot - 2 - th / 2, fit(cb2, zf, false, W - 6).c_str(), C_MUT, zf, false, 2); }
        auto Y = [this](double px) { return (int)getVerticalDrawPosition((float)px); };
        // the grey line at the right edge from the origin to the extreme
        {   const int ya = Y(c.ext), yb = Y(c.org); const int a = std::max(yTop, std::min(ya, yb)), b = std::min(yBot, std::max(ya, yb));
            if (b > a) seg(Rt - 3, a, Rt - 3, b, C_LINE, 1); }
        // the boxes: a live box at 1.5x+ = a violet bar anchored at the right edge, pointing left toward price, the ratio left of it; a decided box =
        // lsLiqProfile's trace (outline green / red when it held, grey when it broke; "A 2.6x 410 F", the ratio frozen at the touch)
        struct Used { int l, t, r, b; };
        std::vector<Used> used; used.reserve(lqc::ZONE * 2 + 2);
        auto clash = [&used](const Used& u) { for (const Used& q : used) if (u.l < q.r && q.l < u.r && u.t < q.b && q.t < u.b) return true; return false; };
        const int xR = Rt - 6, room = std::max(0, W - 52);
        const unsigned fill = c.frozen ? C_VIOLET_DIM : C_VIOLET;
        for (int i = 0; i < lqc::ZONE; ++i) {
            if (!w.shown[i]) continue;
            const int ya = Y(lqc::boxHi(c, i)), yb = Y(lqc::boxLo(c, i));
            if (std::max(ya, yb) < yTop || std::min(ya, yb) > yBot) continue;
            int t0 = std::max(yTop, std::min(ya, yb)) + 1, t1 = std::min(yBot, std::max(ya, yb)) - 1; if (t1 < t0) t1 = t0;
            const int len = lqc::barLen(w.disp[i], w.maxRatio, room); if (len < 1) continue;
            const int x0 = xR - len;
            const char st = c.st[i];
            unsigned ink = c.frozen ? C_MUT : C_RATIO;
            std::string lab; { char rb[24]; std::snprintf(rb, sizeof rb, "%.1fx", w.disp[i]); lab = rb; }
            const int ym = (t0 + t1) / 2;
            if (st) {   // the trace, as lsLiqProfile's drawTraces: the outline, the letter + frozen ratio left of it, the lots inside it when they fit
                const bool won = st == 'A' || st == 'H', sup = c.dir > 0;
                const unsigned oc = !won ? C_TR_X : sup ? C_TR_G : C_TR_R; ink = !won ? C_TAG : sup ? C_TX_G : C_TX_R;
                RCT r; r.set(lqcS(x0), lqcS(t0), lqcS(xR), lqcS(t1 + 1)); setPen((COLOR)oc, 1, P_SOLID); r.draw(1, (COLOR)oc, (COLOR)oc, DRAW_OPAQUE, PAT_HOLLOW);
                lab = std::string(1, st) + " " + lab;
                std::string lots;
                if (st == '?') lots = "no MBO";
                else if (st == 'P') { if (c.pl[i] > 0) lots = std::to_string(c.pl[i]) + " pulled"; else if (c.fl[i] > 0) lots = std::to_string(c.fl[i]) + " F"; }
                else if (c.fl[i] > 0) lots = std::to_string(c.fl[i]) + " F";
                if (!lots.empty()) { const int lw = textW(lots.c_str(), zf, false);
                    if (t1 + 1 - t0 >= 12 && lw + 6 <= xR - x0) text(xR - 3, ym, lots.c_str(), ink, zf, false, 1); else ++S->labelsSkipped; }
            } else box(x0, t0, xR, t1 + 1, fill);
            used.push_back(Used{ x0, t0, xR, t1 + 1 }); ++S->boxes;
            {   const int tw = textW(lab.c_str(), zf, true);
                const Used u{ x0 - 3 - tw, ym - 7, x0 - 2, ym + 7 };
                if (u.l < L + 2 || u.t < yTop || u.b > yBot || clash(u)) ++S->labelsSkipped;
                else { used.push_back(u); text(x0 - 3, ym, lab.c_str(), ink, zf, true, 1); } }
        }
        // the LPoc: a violet line from the extreme candle to the price area's right edge (left of a BIG / Delta column; with none, the column)
        if (std::isfinite(w.lpoc)) {
            const int yl = Y(w.lpoc);
            if (yl < top || yl > bot) S->lpocWhy = "off the pane";
            else {
                int xe = L - 1;
                {   RCT scale; scale.getScaleRect(); int axisR = (int)pane.right; if (scale.left > pane.left && scale.left < pane.right && scale.right >= scale.left) axisR = scale.left - 2;
                    S->peers.step(S->sym, S->spb, S->chart, now, 0u);
                    cb::In in; in.paneL = pane.left; in.paneT = pane.top; in.paneB = pane.bottom; in.axisR = axisR;
                    in.levels = S->peers.on[cb::LEVELS]; in.levelsW = S->peers.w[cb::LEVELS]; in.delta = S->peers.on[cb::DELTA]; in.deltaW = S->peers.w[cb::DELTA];
                    in.dealer = S->peers.on[cb::DEALER]; in.dealerW = S->peers.w[cb::DEALER]; in.big = S->peers.on[cb::BIG]; in.bigW = S->peers.w[cb::BIG];
                    const cb::Layout Lc = cb::layout(in);
                    if (Lc.ok && Lc.margin > 0) { if (in.delta && Lc.delta.w() > 0) xe = std::min(xe, Lc.delta.l - 1); if (in.big && Lc.big.w() > 0) xe = std::min(xe, Lc.big.l - 1); } }
                const long i2 = extremeBar(*S);
                int xs = i2 >= 0 ? [&]() { PNT p; p.set((int)i2, 0.0f, kBarCenter); return (int)p.h; }() : (int)pane.left + 1;   // no extreme candle on the chart: from the left edge
                xs = std::max((int)pane.left + 1, std::min(xs, xe));
                if (xe - xs > 1) { seg(xs, yl, xe, yl, C_LPOC, 2); S->lpocDrawn = true; } else S->lpocWhy = "no room left of the columns";
            }
        } else S->lpocWhy = w.first >= 0 ? "no single price at / below the 50% in the box or the box above" : "no highlighted box and no single price with real size";
    } catch (...) {}
    try { status(*S, lqcNowMs()); } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    LiquidityColumn* p = new LiquidityColumn();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE);
    p->setDescription("LRA Liquidity Profile (column) - the latest Rly / Cob's big resting orders per box (1.5x+, origin to the 38.2%) pointing toward price, and the LPoc (the volume-P rules on the liquidity); needs the Liq Profile and the Limit Profile on the chart; sits left of the Options Profile.");
    p->setVersion("1.0.0");   // = LQC_VERSION (gex-build reads this literal)
    return p;
}
