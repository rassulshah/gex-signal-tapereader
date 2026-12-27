/********************************************************************************
 *  Sot.cpp  --  Investor/RT RTX extension  lsSOT  "SOT" (shortening of thrust)  1.4.0  (2026-12-27 05:38 CT: the Momentum line green over 0, red under it; 1.3.1 2026-12-23 08:18 CT: shortening / lengthening only against a consecutive thrust; 1.3.0 2026-12-18 09:18 CT "update the momentum to be 30 period instead of 40 period": Momentum 30 (3-candle average, grey, 1 px); 1.2.1 2026-12-14 20:44 CT "on the sot indicator, get rid of the 80 period and go back to having 40 period in gray": Momentum 40 only, grey, 1 px; 1.2.0 2026-12-14 19:20-19:23 CT "also add 80 period momentum in red and turn the existing 40 momentum green", "make bot lines thinner", "build": Momentum 40 green + Momentum 80 red, 1 px; 1.1.0 2026-12-14 11:49-11:53 CT "add a momentum 40 period on it also in darkgray", "use 3 period smoothing", "build": Momentum 40, 3-candle simple average, a dark grey line on its own scale sharing the zero line - SotLogic.h; 1.0.2 13:02 CT "remove the ratios on top of the sot bars"; 1.0.1 12:50 CT "also for the sot line create a subtle gray 0 line")
 *
 *  Rassul 2026-12-13 04:43 CT "create an indicator called sot . it is the combination of 2 existing indicators" (his RTL custom indicators
 *  sot_highs_wave and sot_Lows_wave), 04:50 "i updated sot lows wave to be consistent with sot highs wave to use upto 3 waves", 04:55 "just
 *  build me the indicator". Its own pane: on each 3-bar High / Low ZigZag pivot that goes beyond BOTH of the 2 same-side pivots before it,
 *  a bar of how far it went beyond - up (blue) above the zero line for pivot highs, down (red) below it for pivot lows (= his two formulas
 *  added together); the last leg is dynamic as his ZigZag (1.0.2: no ratio labels on the bars; the box says shortening / lengthening); an
 *  info box right of the last candle for the candle under the mouse; (1.1.0) a Momentum 40 (3-candle average) line on its own scale; (1.2.0) green, plus Momentum 80 in red on the same scale, both 1 px; (1.2.1) Momentum 80 removed, Momentum 40 grey again, 1 px. Rules = SotLogic.h (tests_sot). Computed natively
 *  from the chart's own bars. No settings.
 *  (review before delivery) the tick snapped to its decimals (IRT hands a float); a zero / negative price candle is treated as broken; a hovered
 *  candle older than the candles kept shows no thrust; the mouse leaving is also noticed in draw (no ticks at the weekend).
 *  FILE  lsFlexLevels\Sot.status-<MKT>-<spb>.txt   version, rule, bars, pivots, MOM (30, green over 0 / red under) value, the last 10 thrusts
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
#include "SotLogic.h"
#include "PaneCursor.h"          // is the mouse inside THIS pane right now (IRT sends no event when it leaves)
#include "MarketKey.h"
#include "HostSlot.h"
#ifndef LSPERF_PLUGIN
  #define LSPERF_PLUGIN "Sot"
#endif
#include "PerfGuard.h"
#include "SettingsGuard.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <string>
#include <vector>

#if defined(_WIN32)
#define SOT_SEP "\\"
#else
#define SOT_SEP "/"
#endif

static const char* SOT_VERSION = "1.4.0";   // was 1.3.1, 1.2.1, 1.2.0 (1.1.0, 1.0.2 before)
static const int SOT_MAX_BARS = 6000;

static long long sotMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static std::string sotFlex() { const char* up = std::getenv("USERPROFILE"); return up && *up ? std::string(up) + SOT_SEP "InvestorRT" SOT_SEP "rtx" SOT_SEP "lsFlexLevels" : std::string(); }
static bool sotPublish(const std::string& path, const std::string& text) {
    const std::string tmp = path + ".tmp";
    { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (!f) return false; f.write(text.data(), (std::streamsize)text.size()); f.flush(); if (!f.good()) { f.close(); std::remove(tmp.c_str()); return false; } }
#if defined(_WIN32)
    if (::MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    std::remove(tmp.c_str()); return false;
#else
    if (std::rename(tmp.c_str(), path.c_str()) != 0) { std::remove(tmp.c_str()); return false; }
    return true;
#endif
}
static short sotC(int v) { return (short)(v < -32000 ? -32000 : v > 32000 ? 32000 : v); }

struct SOTState {
    std::string mkt, sym; int spb = 0; double tick = 0; long long tickKey = 0; bool keyed = false;
    std::vector<sot::Bar> B; std::vector<RTDATE> raw; int off = 0;   // the closed candles fed (chart index = off + i)
    sot::Bar form; bool haveForm = false;                            // the forming candle
    std::vector<sot::Bar> all; std::vector<sot::Piv> P; std::vector<sot::Th> T;   // closed + forming: the ZigZag and the thrusts (engine indexes)
    std::vector<double> mom;                                         // (1.1.0) Momentum 40 (3-candle average) per candle of `all` (live on the forming one)
    size_t calcN = 0; sot::Bar calcForm; bool calcHad = false; bool fresh = false;
    std::string statusPath, statusBody; long long statusCk = -1; int drawn = 0;
    int hov = -1, hovX = -1; pc::Tracker cur;                        // the chart bar under the mouse (-1 = not in this pane)
};

class LsSOT : public cppExtension {
public:
    SS_SAFE_DIALOG(LsSOT, "SOT")             // the chart-less Add / settings copy never calls into the chart
    LsSOT() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    virtual int mouse(RTX_EVENT* ev);
    virtual int scale(int iStartBar, int iEndBar, double* dMin, double* dMax);
    void mouseLeft(SOTState& S, bool redraw = true);
    HostSlot<SOTState> slot_;
    void clear() { slot_.release(this); }
    void pump();
    bool identify(SOTState& S);
    void feed(SOTState& S);
    void compute(SOTState& S);
    void status(SOTState& S, long long now);
    long long localSec(RTDATE d);
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
int cppExtension::done(void) { static_cast<LsSOT*>(this)->clear(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<LsSOT*>(this)->clear(); return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); LsSOT* me = static_cast<LsSOT*>(this); try { me->pump(); } catch (...) {} return RTX_OK; }

long long LsSOT::localSec(RTDATE d) {              // the chart's local wall clock in seconds (the box shows the candle's time)
    struct tm t; std::memset(&t, 0, sizeof t);
    if (!getLocaltime(d, &t) || t.tm_mon < 0 || t.tm_mon > 11 || t.tm_mday < 1 || t.tm_mday > 31) return 0;
    long long y = t.tm_year + 1900; const unsigned m = (unsigned)t.tm_mon + 1, dd = (unsigned)t.tm_mday;
    y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dd - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long long days = era * 146097 + (long long)doe - 719468;
    return days * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
}

bool LsSOT::identify(SOTState& S) {
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); std::string mkt = rs ? rs : "";
    for (char& c : mkt) if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = '_';
    const char* sy = getSymbol(); const std::string sym = sy ? sy : "";
    int spb = getSecondsPerBar(); if (spb < 0) spb = 0;
    double tick = (double)getProperty(SYM_TICKINCR);
    if (!std::isfinite(tick) || !(tick > 0) || tick >= 1000 || mkt.empty() || spb <= 0) return false;
    tick = sot::cleanTick(tick);   // (review) 0.0099999998 -> 0.01
    if (!(tick > 0)) return false;
    const long long tk = std::llround(tick * 1e9);
    if (!S.keyed || mkt != S.mkt || sym != S.sym || spb != S.spb || tk != S.tickKey) {
        const int hov = S.hov, hovX = S.hovX; const pc::Tracker cur = S.cur;
        S = SOTState(); S.hov = hov; S.hovX = hovX; S.cur = cur;
        S.mkt = mkt; S.sym = sym; S.spb = spb; S.tick = tick; S.tickKey = tk; S.keyed = true;
        const std::string d = sotFlex();
        S.statusPath = d.empty() ? std::string() : d + SOT_SEP "Sot.status-" + mkey::norm(mkt) + "-" + std::to_string(spb) + ".txt";
    }
    return true;
}

// closed candles in order, each once; a changed history (first stamp moved, fewer candles) = start again; the forming candle kept apart
void LsSOT::feed(SOTState& S) {
    const long n = getBarCount(); if (n < 2) { S.haveForm = false; return; }
    RTARRAYI times(barDateTime); RTARRAY op(barOpen), hi(barHigh), lo(barLow), cl(barClose);
    if ((long)times.count < n || (long)op.count < n || (long)hi.count < n || (long)lo.count < n || (long)cl.count < n) { S.haveForm = false; return; }
    const int closed = (int)n - 1;
    const int fed = (int)S.raw.size();
    if (fed > 0) { const int lastIdx = S.off + fed - 1;
        if (lastIdx >= closed || (RTDATE)times[lastIdx] != S.raw.back() || (RTDATE)times[S.off] != S.raw.front()) { S.B.clear(); S.raw.clear(); S.calcN = 0; } }
    if (S.raw.empty()) S.off = std::max(0, closed - SOT_MAX_BARS);
    auto bar = [&](int i) { sot::Bar b; b.t = localSec((RTDATE)times[i]); b.o = op[i]; b.h = hi[i]; b.l = lo[i]; b.c = cl[i];
        if (!std::isfinite(b.h) || !std::isfinite(b.l) || !std::isfinite(b.o) || !std::isfinite(b.c) || !(b.h > 0) || !(b.l > 0) || !(b.o > 0) || !(b.c > 0)) {   // (review) broken: a flat candle at the last close
            const double p = S.B.empty() ? 0.0 : S.B.back().c; b.o = b.h = b.l = b.c = p; }
        if (b.h < b.l) std::swap(b.h, b.l);
        return b; };
    for (int i = S.off + (int)S.raw.size(); i < closed; ++i) { S.B.push_back(bar(i)); S.raw.push_back((RTDATE)times[i]); }
    // keep the window bounded: drop the oldest when far past the cap (the ZigZag restarts from the new first candle)
    if ((int)S.B.size() > SOT_MAX_BARS + 500) { const int cut = (int)S.B.size() - SOT_MAX_BARS; S.B.erase(S.B.begin(), S.B.begin() + cut); S.raw.erase(S.raw.begin(), S.raw.begin() + cut); S.off += cut; S.calcN = 0; }
    S.form = bar(closed); S.haveForm = true;
}

// the ZigZag and the thrusts over the closed candles + the forming one; again only when a candle closed or the forming candle changed
void LsSOT::compute(SOTState& S) {
    const bool same = S.calcN == S.B.size() && S.calcHad == S.haveForm && (!S.haveForm || (S.form.h == S.calcForm.h && S.form.l == S.calcForm.l && S.form.t == S.calcForm.t));
    if (same) {
        // (1.1.0 review) the forming candle's close moved inside its range: the ZigZag cannot change, Momentum's live value can - only that one
        if (S.haveForm && !S.all.empty() && S.all.size() == S.mom.size() && (S.form.c != S.calcForm.c || S.form.o != S.calcForm.o)) {
            S.all.back() = S.form; S.mom.back() = sot::momentumAt(S.all, (int)S.all.size() - 1);
            S.calcForm = S.form; S.fresh = true; }
        return;
    }
    S.all = S.B; if (S.haveForm) S.all.push_back(S.form);
    S.P = sot::pivots(S.all, true); S.T = sot::thrusts(S.P); S.mom = sot::momentum(S.all);   // (1.2.1) Momentum 40 only (1.2.0 also had Momentum 80)
    S.calcN = S.B.size(); S.calcHad = S.haveForm; S.calcForm = S.form; S.fresh = true;
}

void LsSOT::status(SOTState& S, long long now) {
    if (S.statusPath.empty()) return;
    if (S.statusCk >= 0 && now - S.statusCk < 30000 && now >= S.statusCk && !S.fresh) return;   // on a change, at most every 30 s otherwise
    if (S.statusCk >= 0 && now - S.statusCk < 2000 && now >= S.statusCk) return;                // never more than every 2 s
    S.statusCk = now; S.fresh = false;
    const std::string body = sot::statusText(std::string("SOT ") + SOT_VERSION, mkey::norm(S.mkt), S.sym, S.spb, S.all, S.P, S.T, S.tick, &S.mom) + "DRAWN," + std::to_string(S.drawn) + "\n";
    if (body == S.statusBody) return;
    S.statusBody = body; sotPublish(S.statusPath, body);
}

void LsSOT::pump() {
    SOTState* S = slot_.get(this, true); if (!S) return;
    if (!identify(*S)) return;
    feed(*S); compute(*S); status(*S, sotMs());
    mouseLeft(*S);
}

// this pane's own value axis in points: +-1.25 x the biggest thrust on the candles IRT scales (the bars use the same scale)
int LsSOT::scale(int iStartBar, int iEndBar, double* dMin, double* dMax) {
    double mx = 0;
    SOTState* S = slot_.get(this, false);
    if (S && S->keyed) { try { mx = sot::maxIn(S->T, iStartBar - S->off, iEndBar - S->off); } catch (...) { mx = 0; } }
    const double r = mx > 0 ? mx * sot::AXIS_PAD : 1.0;
    if (dMin) *dMin = -r;
    if (dMax) *dMax = r;
    return RTX_OK;
}

// the mouse: IRT sends move events only while the cursor is over this pane (TRACK_MOUSE). Where the pane sits on the screen is
// remembered so calc / draw can tell when the cursor has left (no event comes then) - the box goes back to the latest thrust.
#if defined(_WIN32)
#if defined(_MSC_VER)
#pragma comment(lib, "user32.lib")
#endif
static void* sotCursorWindow(int sx, int sy) { POINT p; p.x = sx; p.y = sy; return (void*)WindowFromPoint(p); }
#elif defined(PC_TEST_CURSOR)
static void* sotCursorWindow(int, int) { return (void*)&pc::test_ok; }   // tests: one fake chart window under the cursor
#else
static void* sotCursorWindow(int, int) { return nullptr; }
#endif
int LsSOT::mouse(RTX_EVENT* ev) {
    if (!ev || (ev->type != E_MOUSE_MOVE && ev->type != E_MOUSE_HOVER)) return RTX_FAIL;
    SOTState* S = slot_.get(this, false); if (!S || !S->keyed) return RTX_FAIL;
    try {
        int sx = 0, sy = 0; const bool ok = pc::cursorPos(sx, sy);
        S->cur.onEvent(ok ? sotCursorWindow(sx, sy) : nullptr, ok, sx, sy, (int)ev->v.mouse.h, (int)ev->v.mouse.v);
        const long n = getBarCount(); const long b = (long)ev->v.mouse.bar;
        const int hov = (ok && b >= 0 && b < n && S->cur.eventInside((int)ev->v.mouse.h, (int)ev->v.mouse.v)) ? (int)b : -1;
        const int hx = (int)ev->v.mouse.h;
        if (hov != S->hov || (hov == (int)n - 1 && hx != S->hovX)) { S->hov = hov; S->hovX = hx; invalidateChart(false); }
    } catch (...) {}
    return RTX_FAIL;   // never swallowed
}
void LsSOT::mouseLeft(SOTState& S, bool redraw) {
    if (S.hov < 0) return;
    int sx = 0, sy = 0; const bool ok = pc::cursorPos(sx, sy);
    if (!S.cur.inside(ok ? sotCursorWindow(sx, sy) : nullptr, ok, sx, sy)) { S.hov = -1; if (redraw) invalidateChart(false); }
}

int LsSOT::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    SOTState* S = slot_.get(this, false);
    if (!S || !S->keyed || S->all.empty()) return RTX_OK;                // draw never reads bars
    try {
        const long n = getBarCount(); if (n < 2) return RTX_OK;
        RCT pane; pane.getPaneRect(false);
        int vs = 0, ve = (int)n - 1; if (getVisibleBars(&vs, &ve) != RTX_OK) { vs = 0; ve = (int)n - 1; }
        sot::View v; v.l = pane.left; v.t = pane.top; v.r = pane.right; v.b = pane.bottom; v.first = vs - S->off; v.last = ve - S->off;
        v.bw = std::max(1, (int)getPixelsPerBar()); v.textH = 12;
        const int off = S->off;
        v.X = [this, off](int j) { PNT p; p.set(j + off, 0.0f, kBarCenter); return (double)p.h; };
        FONT fp; fp.id = HELVETICA; fp.size = 10; fp.style = PLAIN; FONT fb; fb.id = HELVETICA; fb.size = 10; fb.style = BOLD;
        v.textW = [this, &fb](const std::string& s) { setFont(fb); return (int)getTextWidth(s.c_str(), -1); };
        S->cur.pane.l = pane.left; S->cur.pane.t = pane.top; S->cur.pane.r = pane.right; S->cur.pane.b = pane.bottom;   // for mouseLeft
        mouseLeft(*S, false);                                              // (review) also here: with no ticks no calc comes (weekend review)
        v.readX = (int)v.X((ve >= (int)n - 1 ? (int)n - 1 : std::max(0, ve)) - off) + v.bw / 2 + 18;   // the box right of the last (visible) candle
        int pick = S->hov >= 0 ? S->hov - off : -1;                        // the candle under the mouse as an engine index
        if (S->hov >= 0 && S->hov < off) pick = -2;                        // (review) older than the candles kept: no thrust known there
        if (S->hov == (int)n - 1 && v.readX >= 0 && S->hovX > v.readX - 16) pick = -1;   // the empty space right of the last candle = the latest
        const std::vector<sot::Prim> P = sot::layout(S->all, S->T, v, pick, S->tick, &S->mom);   // (1.2.1) no Momentum 80
        S->drawn = (int)P.size();
        const int L = pane.left, T = pane.top, R = pane.right, Bt = pane.bottom;
        bool penOn = false; unsigned penCol = 0; int endH = INT_MIN, endV = INT_MIN;
        for (const sot::Prim& p : P) {
            if (p.line) {   // (1.1.0) the Momentum line: one pen, one polyline (review: a new start only where the line breaks); (1.2.0) a new pen and a new start per line colour
                const int x0 = std::max(L, std::min(R, p.x0)), x1 = std::max(L, std::min(R, p.x1)), y0 = std::max(T, std::min(Bt, p.y0)), y1 = std::max(T, std::min(Bt, p.y1));
                if (!penOn || p.col != penCol) { setPen((COLOR)p.col, (short)p.w, P_SOLID); penOn = true; penCol = p.col; endH = INT_MIN; endV = INT_MIN; }
                if (x0 != endH || y0 != endV) { PNT q0; q0.set(0, 0.0f); q0.h = sotC(x0); q0.v = sotC(y0); q0.setDrawPosition(); }
                PNT q1; q1.set(0, 0.0f); q1.h = sotC(x1); q1.v = sotC(y1); q1.drawLineTo(); endH = x1; endV = y1;
                continue;
            }
            if (penOn) { setPen((COLOR)sot::C_BOXLN, 1, P_SOLID); penOn = false; endH = INT_MIN; endV = INT_MIN; }   // (review) the line pen does not leak into the bars / box; (1.2.0) the next line starts fresh
            if (p.fill) {
                const int x0 = std::max(L, std::min(p.x0, p.x1)), x1 = std::min(R, std::max(p.x0, p.x1)), y0 = std::max(T, std::min(p.y0, p.y1)), y1 = std::min(Bt, std::max(p.y0, p.y1));
                if (x1 < x0 || y1 < y0) continue;
                RCT r; r.set(sotC(x0), sotC(y0), sotC(x1 + 1), sotC(y1 + 1)); r.draw(0, (COLOR)p.col, (COLOR)p.col, DRAW_OPAQUE, PAT_SOLID);
            } else {
                if (p.y0 < T || p.y1 > Bt || p.x0 < L || p.x1 > R) continue;
                setFont(p.bold ? fb : fp); setTextColor((COLOR)p.col);
                RCT r; r.set(sotC(p.x0), sotC(p.y0), sotC(p.x1 + 2), sotC(p.y1)); r.drawText(p.text.c_str(), false, false);
            }
        }
        if (penOn) setPen((COLOR)sot::C_BOXLN, 1, P_SOLID);
    } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    LsSOT* p = new LsSOT();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | NO_UI | TRACK_MOUSE);   // its own pane, draws itself; the mouse picks the candle the box is about; no settings
    p->setDescription("LRA SOT v1.4.0 - shortening of thrust (his sot_highs_wave + sot_Lows_wave in one pane): on each 3-bar High / Low ZigZag pivot beyond both of the 2 same-side pivots before it, a bar of how far it went beyond - blue up for pivot highs, red down for pivot lows, from a subtle grey zero line; the last leg dynamic like the ZigZag; info box for the candle under the mouse (shortening / lengthening vs the last same-side thrust); a Momentum 30 line (3-candle average, 1 px; green over 0, red under it) on its own scale sharing the zero line.");
    p->setVersion("1.4.0");   // = SOT_VERSION (gex-build reads this literal)
    return p;
}
