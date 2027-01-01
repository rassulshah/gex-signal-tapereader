/********************************************************************************
 *  BlockProfile.cpp  --  Investor/RT RTX extension  lsBlockProfile "Block Profile" (a DRAWING TOOL on the price chart)  1.0.0  (2026-12-08)
 *
 *  Rassul 2026-12-08 05:40 CT "i want to create a box profile tool which allows me to select two points and profile them and also have the
 *    poc with the rules now that it follows"; 05:42 "i think the drawing tool is the best idea. i should also be allowed to adjust either
 *    point moving it left or right, up or down, modifying it as it want"; 05:46 "build". Mockup: block-profile-tool.html.
 *
 *  ADD it once to the PRICE pane of a chart (it draws nothing until a tool is drawn). Then:
 *    - draw: IRT's drawing tools list "Block Profile" (a line tool) - drag from point 1 (the start, the column sits on its candle) to point 2;
 *    - adjust: drag a point's white handle (left / right = candle, up / down = price) or the middle handle (both points);
 *    - delete: Shift+click a handle.
 *  Each tool: 12 boxes between the two prices of the volume the candles between the points traded (IRT volume at price), the Price Wave block
 *  profile rules and P (BlockProfileLogic.h -> SweepCobLogic.h). Saved per market + bar size: lsFlexLevels\BlockProfile\<MKT>-<spb>.txt.
 *  First live run: every mouse / drawing-tool event is logged (lsFlexLevels\BlockProfile\events.txt, first 400) - IRT's drawing-tool events
 *  are not used by any other plugin yet, so the log shows what IRT really sends.
 *  No settings. Never touches orders.
 ********************************************************************************/
#ifndef NOMINMAX
#define NOMINMAX
#endif
#if defined(_WIN32)
#include <windows.h>     // BEFORE irtsdk.h
#include <direct.h>
#endif
#include "irtsdk.h"
#ifdef far
#undef far
#endif
#ifdef near
#undef near
#endif
#ifndef SWC_WB_DRAW
#define SWC_WB_DRAW 1           // (1.6.3, 2027-01-01) the drawn tool keeps its boxes: Price Wave 2.76.0 switched off those of its AUTOMATIC profiles only ("for the automated block profile , lets remove the blocks for now")
#endif
#include "BlockProfileLogic.h"
#include "BannerBoard.h"   // (1.3.0) the LPoc from the Liquidity column (LRA_LWT_ / LRA_LWU_)
#include "PaneCursor.h"
#include "HostSlot.h"
#define LSPERF_PLUGIN "BlockProfile"
#include "PerfGuard.h"
#include "SettingsGuard.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include <sys/stat.h>
#if defined(_MSC_VER)
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")   // (1.6.0) the tool's own window
#endif
#if defined(_WIN32)
#define BPT_SEP "\\"
#else
#define BPT_SEP "/"
#endif

#define BPT_VERSION "1.6.3"   // (1.6.3) its boxes stay (SWC_WB_DRAW)   // was "1.6.2": (1.6.2, Rassul 2026-12-29 19:13 CT "i see the vpoc but no lpoc", 19:47 "its still not displayed", 19:49 "go", 19:51 "bascially when you show the vpoc , show the lpoc") the drawn profiles' LPoc as Price Wave 2.60.0's: live, and the most smaller orders when there is no big one // (1.6.1, 2026-12-29, the independent review Rassul asked for 10:08 CT) the 13 px round a point really take the mouse (Windows lets a press through where a layered window is fully see-through); a move is kept when the chart closes with the button down
// was #define BPT_VERSION "1.6.0"   // (1.6.0, Rassul 2026-12-28 18:01 CT "the handleing of the endpoints as i move and drag them for the bpoc needs to be better"): the 17:59 log: IRT sends the mouse moves while the button is down (187 in one drag, the profile rebuilt 102 times) but paints nothing (0 - 1 draws) and runs no timer (0) until it is up. Now the profile under the mouse is drawn by the tool's own see-through window over the chart: it takes the press itself, so IRT never enters that state, and it repaints at every step
// was #define BPT_VERSION "1.5.0"   // (1.5.0, Rassul 2026-12-28 16:46 CT "the block profile waits for you to release the mouse button when adjusting it instead of changing as you select and start moving the point ... it should work like the manual profile that irt has and adjust and give the new display as i am dragging"): while a handle is held the boxes and the POC are rebuilt at every candle / tick the mouse reaches (IRT's mouse moves, a 30 ms timer and every redraw, whichever comes)
// was #define BPT_VERSION "1.4.2"   // (1.4.2, Rassul 2026-12-26 20:31 CT) SweepCobLogic 2.31.0: an LPoc whose orders were pulled keeps its line up to that candle, none comes after price passed the origin; (1.4.1, the review Rassul asked for 2026-12-26 16:23 CT) lines and labels end at the last candle on the screen when scrolled back, and start right of the Options Profile's columns
// was #define BPT_VERSION "1.4.0"   // (1.4.0) (Rassul 2026-12-26 14:52 CT "now lets also add the target liquidity also", 14:59 "two target liquidity 1 should be nearby and the other shoudl be up to 1.68", 15:02 "make the tgt liquidity blue and on the left , where the lie nsarts it can say T1  and for the second trarget it can say T2"): each drawn profile's target lines T1 / T2 too
// was #define BPT_VERSION "1.3.0"   // (1.3.0, Rassul 2026-12-26 13:29 CT "i also want you to update the block profile tool  to also show the lpoc as well") on a 3-minute chart each drawn profile's LPoc line, purple: the price with the most big orders resting, past the 50% up to point 1; it ends at the first candle that reaches it, as the POC line
// was #define BPT_VERSION "1.2.3"   // (1.2.3, 2026-12-09 10:12 CT: the dragged handle takes the candle under the mouse x - IRT keeps the press candle on mouse-up)
// was BPT_VERSION "1.2.2"   // (1.2.2, 19:16 CT Rassul "can you select and modify an endpoint .. im trying to modify but i cant": IRT sends no drag event, so a press on a handle grabs it, it follows the mouse and lands on the release); (1.2.1) (1.2.1, 19:05 CT) 3-hour+: only the latest drawing is kept (bpt::oneOnly); (1.2.0) (1.2.0, 2026-12-08 17:08 CT) an overlapping new drawing replaces the old one (bpt::overlaps); on a 3-hour+ chart the boxes show the ratio only, P the price only, and P's line has no 1-hour cap (swc View.htf / Engine.htfMode); (1.1.4, 2026-12-08 12:45 CT) P from the first highlighted box from the origin (SweepCobLogic 1.71.0 wavePocPick); (1.0.2, 06:36 CT Rassul "i drew it here but its not being displayed": IRT sends the drawn line as type 0) = bpt::VERSION = the setVersion literal (1.0.1, 2026-12-08 06:10 CT review "double check its design, do code review and check for memory leaks, errors")
#define BPT_NAME "BlockProfile"
#define BPT_RIGHT 2   // the SDK's kRightClick (E_MOUSE_CLICK flags)
static const int NEAR_IN = 16, NEAR_OUT = 13;   // (1.6.0) the mouse this close to a point = its profile goes to the tool's own window; that window takes the mouse this close to a point
static const int DRAG_MS = 50;         // (1.5.0) while a handle is held: the mouse is looked at this often
static const long long DRAG_LP_MS = 400;   // (1.5.0) the LPoc / T1 / T2 of a moving profile are asked for when the mouse rests this long
static const size_t VAP_KEEP = 3000;   // candles kept in the volume-at-price cache

static long long bptMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static short bptC(int v) { return (short)(v < -32000 ? -32000 : v > 32000 ? 32000 : v); }
static bool bptShift() {
#if defined(_WIN32)
    return (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
#else
    return false;
#endif
}
#if defined(BPT_TEST_MOUSE)
extern bool bptTestDown;   // the tests' mouse button (the cursor: PC_TEST_CURSOR)
#endif
static bool bptLeftDown() {
#if defined(BPT_TEST_MOUSE)
    return bptTestDown;
#elif defined(_WIN32)
    return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
#else
    return false;
#endif
}
static std::string bptDir() {
    const char* up = std::getenv("USERPROFILE"); if (!up || !*up) return std::string();
    return std::string(up) + BPT_SEP "InvestorRT" BPT_SEP "rtx" BPT_SEP "lsFlexLevels" BPT_SEP "BlockProfile";
}
static void bptMkdir(const std::string& d) {
    if (d.empty()) return;
    const std::string parent = d.substr(0, d.find_last_of("\\/"));
#if defined(_WIN32)
    _mkdir(parent.c_str()); _mkdir(d.c_str());
#else
    std::string c = "mkdir -p '" + d + "'"; (void)c;
#endif
}
static long long bptStamp(const std::string& p) { struct stat st; if (p.empty() || stat(p.c_str(), &st) != 0) return -1; return (long long)st.st_mtime * 1000003LL + (long long)st.st_size; }
static bool bptRead(const std::string& p, std::string& out) {
    out.clear(); FILE* f = std::fopen(p.c_str(), "rb"); if (!f) return false; char b[4096]; size_t n;
    while ((n = std::fread(b, 1, sizeof b, f)) > 0) { out.append(b, n); if (out.size() > 64 * 1024) break; }
    std::fclose(f); return true;
}
static bool bptWrite(const std::string& path, const std::string& text) {   // .tmp -> old to .bak -> rename -> restore .bak on failure
    const std::string tmp = path + ".tmp", bak = path + ".bak";
    FILE* f = std::fopen(tmp.c_str(), "wb"); if (!f) return false;
    const bool w = std::fwrite(text.data(), 1, text.size(), f) == text.size(); const bool fl = std::fflush(f) == 0; std::fclose(f);
    if (!w || !fl) { std::remove(tmp.c_str()); return false; }
    std::remove(bak.c_str()); const bool had = std::rename(path.c_str(), bak.c_str()) == 0;
    if (std::rename(tmp.c_str(), path.c_str()) != 0) { if (had) std::rename(bak.c_str(), path.c_str()); std::remove(tmp.c_str()); return false; }
    return true;
}

// (1.6.0) THE TOOL'S OWN WINDOW: a see-through window over the chart, as big as what it shows, never activated; it takes the mouse only near a point (WM_NCHITTEST) - everything else falls through to IRT.
// Win32 only (its own bitmap, nothing of IRT's is written); no SDK call is ever made from its messages. Elsewhere (the Linux tests) a stand-in that keeps what would be shown.
struct BPState;
struct OvMark { int x = 0, y = 0, r = 4; bool hot = false; };
struct BpWin {
    bool on = false; int ox = 0, oy = 0;   // the chart pane's drawing origin on the screen
#if defined(_WIN32) && !defined(BPT_TEST_MOUSE)
    HWND w = NULL, chart = NULL; HINSTANCE inst = NULL; char cls[64]; bool reg = false; HDC dc = NULL; HBITMAP bmp = NULL, old = NULL; unsigned* bits = NULL; int cw = 0, ch = 0; HFONT fB = NULL, fP = NULL; int fpx = 0;
#else
    std::vector<swc::Prim> P; std::vector<OvMark> M; long paints = 0; static bool& allow() { static bool a = false; return a; }
#endif
    BpWin() {}
    ~BpWin() { close(); }
    bool open(BPState* S, int ox_, int oy_);
    void paint(const std::vector<swc::Prim>& P, const std::vector<OvMark>& M, int L, int T, int R, int B, unsigned bg, int fontPx);
    int textW(const std::string& s, int fontPx);
    bool chartVisible() const; bool cursorOnIt() const; void hold(bool on_); void hide(); void close();
private:
    BpWin(const BpWin&); BpWin& operator=(const BpWin&);
};
struct BPCache { bpt::Tool t; long n = -1; long long ms = 0; bool failed = false; swc::WavePoc P; int i1 = -1, i2 = -1; };
struct BPState {
    bool keyed = false; std::string mkt; int spb = 0; double tick = 0; long long tickKey = 0;
    std::string sym; bool rollDirty = true; int hidden = 0;   // (1.1.0) the chart's contract; tools of another contract not placeable yet
    std::string path; long long stamp = -2; long long stampMs = -100000;
    std::vector<bpt::Tool> tools;
    swc::Engine D; std::vector<long long> T; long n = 0; RTDATE lastRaw = 0; double lastC = 0;   // every candle (closed + forming), END local seconds
    std::vector<BPCache> cache;
    std::map<long long, std::vector<std::pair<double, double> > > vapAt;   // (1.0.1 review) closed candles' volume at price by END time, read once (a drag re-reads nothing); at most VAP_KEEP
    std::vector<bpt::Hand> hand;                         // from the last draw: the handles on the screen
    bool ymap = false; double y0 = 0, y1 = 0, q0 = 0, q1 = 0;   // two prices and their y (the inverse of getVerticalDrawPosition)
    int first = 0; std::vector<int> xs;                  // the visible candles' x
    pc::Tracker cur;
    bool drag = false; int dk = -1, dw = 0, dBar0 = 0; double dPx0 = 0; bpt::Tool dOrig; int dI1 = -1, dI2 = -1;
    // (1.5.0) the mouse while a handle is held: screen - pane offset (from IRT's own mouse events), the timer, the last change, the forming candle's volume read at the press, counts for the log
    bool offOk = false; int offX = 0, offY = 0; int tmId = 0; bool tmOn = false; long long movedMs = -100000;
    long long liveT = 0; std::vector<std::pair<double, double> > liveVap; long nMove = 0, nTimer = 0, nDraw = 0, nBuild = 0; double msBuild = 0;
    int logged = 0;
    // (1.6.0) the tool's own window: which profile it shows (IRT's draw leaves that one out), the chart's picture of the last draw, the press
    BpWin win; class BlockProfile* self = nullptr; int hov = -1; bool own = false, moved = false, ovClose = false, wantUnhover = false, wantRedraw = false; int gdx = 0, gdy = 0, prX = 0, prY = 0; long drawN = 0, ovDraw = 0; long long lastDrawMs = 0, ovCloseMs = 0, wantMs = 0;
    struct Vw { int l = 0, t = 0, r = 0, b = 0, first = 0, last = 0, bw = 8, lastX = 0, xl = -32000, xr = 32000; bool htf = false, ok = false; } vw; unsigned bg = 0; int fontPx = 0; std::vector<swc::Prim> othersPlaced;
    std::string chart; long long lwMs = -100000; std::string lwKey;   // (1.3.0) the exchange with the Liquidity column
};

class BlockProfile : public cppExtension {
public:
    SS_SAFE_DIALOG(BlockProfile, BPT_NAME)
    BlockProfile() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    virtual int mouse(RTX_EVENT* ev);
    virtual int timer(RTX_EVENT* ev);   // (1.5.0)
    HostSlot<BPState> slot_;
    void clear() { BPState* S = slot_.get(this, false); if (S) { S->win.close(); dragTimer(*S, false); if (S->drag && S->moved) { try { save(*S); } catch (...) {} } } if (S && !S->lwKey.empty()) { try { bb::bbSet(S->lwKey, std::string()); } catch (...) {} S->lwKey.clear(); } slot_.release(this); }   // (1.3.0) its list goes with it
    void pump();
    bool identify(BPState& S);
    void feed(BPState& S);
    void load(BPState& S, bool force);
    void save(BPState& S);
    void profiles(BPState& S, bool canRead = true);   // (1.5.0) canRead = false: from the timer / draw - only candles whose volume is already in the cache
    bool readVap(BPState& S, RTARRAYP& vap, int j, std::vector<std::pair<double, double> >& one);
    void dragStart(BPState& S); void dragTimer(BPState& S, bool on); bool follow(BPState& S, bool canRead); bool moveTo(BPState& S, int h, int v, bool canRead);
    // (1.6.0) the tool's own window
    bool hover(BPState& S, int k); void unhover(BPState& S); void ovDrop(BPState& S); void ovRender(BPState& S); void ovWatch(BPState& S); void ovSane(BPState& S);
    int ovNear(const BPState& S, int x, int y, int rad) const; bool ovDown(BPState& S, int x, int y, bool shift); void ovMove(BPState& S, int x, int y); void ovUp(BPState& S); void logLine(BPState& S, const std::string& what);
    static std::map<int, BPState*>& timers() { static std::map<int, BPState*> m; return m; }
    long long localSec(RTDATE d);
    int barAtX(const BPState& S, int x) const;
    double priceAtY(const BPState& S, int y) const;
    void logEvent(BPState& S, const RTX_EVENT* ev, int h, int v, const char* what);
    void endDrag(BPState& S, bool keep, bool redraw = true);
    void roll(BPState& S);
    void lpStep(BPState& S);   // (1.3.0)
    double closeAt(const BPState& S, long long t) const;
    bool pixOf(const BPState& S, int bar, double px, int& x, int& y) const;
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) {
    setParameterVersion(1);
    setDrawingTool("Block Profile", TOOL_LINE);   // the line tool in IRT's drawing tools: drag point 1 -> point 2
    return RTX_OK;
}
int cppExtension::done(void) { static_cast<BlockProfile*>(this)->clear(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<BlockProfile*>(this)->clear(); return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); BlockProfile* me = static_cast<BlockProfile*>(this); try { me->pump(); } catch (...) {} return RTX_OK; }

long long BlockProfile::localSec(RTDATE d) {
    struct tm t; std::memset(&t, 0, sizeof t);
    if (!getLocaltime(d, &t) || t.tm_mon < 0 || t.tm_mon > 11 || t.tm_mday < 1 || t.tm_mday > 31) return 0;
    long long y = t.tm_year + 1900; const unsigned m = (unsigned)t.tm_mon + 1, dd = (unsigned)t.tm_mday;
    y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dd - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long long days = era * 146097 + (long long)doe - 719468;
    return days * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
}

bool BlockProfile::identify(BPState& S) {
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); std::string mkt = rs ? rs : "";
    for (char& c : mkt) if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = '_';
    int spb = getSecondsPerBar(); if (spb < 0) spb = 0;
    const double tick = (double)getProperty(SYM_TICKINCR);
    if (!std::isfinite(tick) || !(tick > 0) || tick >= 1000 || mkt.empty() || spb <= 0) return false;
    const long long tk = std::llround(tick * 1e9);
    { const char* sy = getSymbol(); const std::string sym = sy ? sy : ""; if (sym != S.sym) { S.sym = sym; S.rollDirty = true; S.n = 0; S.vapAt.clear(); S.cache.clear(); } }   // (1.4.0 review) + the candles and their volume read again: the new contract can have the same candle times
          // (1.1.0) the contract (ESZ6 -> ESH7 at the roll)
    if (!S.keyed || mkt != S.mkt || spb != S.spb || tk != S.tickKey) {
        S.mkt = mkt; S.spb = spb; S.tick = tick; S.tickKey = tk; S.keyed = true;
        const std::string d = bptDir(); S.path = d.empty() ? std::string() : d + BPT_SEP + mkt + "-" + std::to_string(spb) + ".txt";
        S.tools.clear(); S.cache.clear(); S.vapAt.clear(); S.hand.clear(); S.stamp = -2; S.n = 0; S.T.clear(); S.D = swc::Engine(); S.drag = false;
        S.D.perSec = spb; S.D.htfMode = true;   // (1.2.0) the 3-hour+ rules (Engine::htf = perSec >= 10800): P's line without the 1-hour cap
        load(S, true);
    }
    return true;
}

void BlockProfile::load(BPState& S, bool force) {
    const long long now = bptMs(); if (!force && now - S.stampMs < 2000 && now >= S.stampMs) return; S.stampMs = now;
    if (S.drag) return;   // never under the hand
    const long long st = bptStamp(S.path); if (st == S.stamp) return; S.stamp = st;
    std::string txt; if (st < 0 || !bptRead(S.path, txt)) { if (force) { ovDrop(S); S.tools.clear(); } return; }
    ovDrop(S);   // (1.6.0) another list of profiles
    const std::vector<bpt::Tool> raw = bpt::parse(txt);
    S.tools = bpt::dedupe(raw, (long long)std::max(60, S.spb)); S.cache.clear();   // (1.0.3) repeats on the same candles merged (the latest kept)
    if (S.spb >= 10800) bpt::oneOnly(S.tools);   // (1.2.1) 3-hour+: the latest drawing only
    if (S.tools.size() != raw.size()) save(S);
}
void BlockProfile::save(BPState& S) {
    if (S.path.empty()) return; bptMkdir(bptDir());
    if (bptWrite(S.path, bpt::fmt(S.tools))) S.stamp = bptStamp(S.path);
}

// every candle (closed + the forming one); the history copied again only when it changed (a new candle, another start)
void BlockProfile::feed(BPState& S) {
    const long n = getBarCount(); if (n < 3) return;
    RTARRAYI times(barDateTime); RTARRAY op(barOpen), hi(barHigh), lo(barLow), cl(barClose); RTARRAYI vo(barVolume);
    if ((long)times.count < n || (long)op.count < n || (long)hi.count < n || (long)lo.count < n || (long)cl.count < n) return;
    const bool haveVol = (long)vo.count >= n;
    const RTDATE last = (RTDATE)times[n - 1];
    if (n == S.n && last == S.lastRaw && (double)cl[n - 1] == S.lastC) return;
    const bool full = n != S.n || last != S.lastRaw || S.T.size() != (size_t)n;
    if (full) { S.T.assign((size_t)n, 0); S.D.B.assign((size_t)n, swc::Bar()); S.cache.clear(); }   // (1.0.1) every profile rebuilt on a new candle / history (the volume cache stays: keyed by time)
    const long from = full ? 0 : n - 1;
    for (long i = from; i < n; ++i) { swc::Bar b; b.t = localSec((RTDATE)times[i]); b.o = op[i]; b.h = hi[i]; b.l = lo[i]; b.c = cl[i]; b.v = haveVol ? (double)vo[i] : 0;
        if (!std::isfinite(b.h) || !std::isfinite(b.l) || !std::isfinite(b.c) || !std::isfinite(b.o)) { b.h = b.l = b.o = b.c = i > 0 ? S.D.B[(size_t)i - 1].c : 0; }
        if (b.h < b.l) std::swap(b.h, b.l);
        S.D.B[(size_t)i] = b; S.T[(size_t)i] = b.t; }
    S.n = n; S.lastRaw = last; S.lastC = (double)cl[n - 1];
    if (full) S.rollDirty = true;
    if (S.rollDirty) roll(S);
}
// (1.1.0) the contract roll: a tool of another contract moves by the difference of its two candles' closes (bpt::rollTo); one whose candles are
// not in this history stays hidden (and is tried again on the next history); a tool without the anchor gets this contract's closes
double BlockProfile::closeAt(const BPState& S, long long t) const { const int i = bpt::barAtOrBefore(S.T, t); return i >= 0 && S.T[(size_t)i] == t ? S.D.B[(size_t)i].c : 0; }
void BlockProfile::roll(BPState& S) {
    S.rollDirty = false; if (S.sym.empty() || S.T.empty()) return; bool ch = false; int hid = 0;
    for (bpt::Tool& t : S.tools) {
        if (t.sym == S.sym && t.c1 > 0 && t.c2 > 0) continue;
        if (t.sym == S.sym) { const double a = closeAt(S, t.t1), b = closeAt(S, t.t2); if (a > 0 && b > 0) { t.c1 = a; t.c2 = b; ch = true; } continue; }
        const int r = bpt::rollTo(t, S.sym, closeAt(S, t.t1), closeAt(S, t.t2), S.tick);
        if (r > 0) ch = true; else if (r < 0) ++hid; }
    S.hidden = hid;
    if (ch) { S.cache.clear(); save(S); }
}
bool BlockProfile::pixOf(const BPState& S, int bar, double px, int& x, int& y) const {
    if (S.xs.empty() || !S.ymap || S.q1 == S.q0) return false; const int i = bar - S.first; if (i < 0 || i >= (int)S.xs.size()) return false;
    x = S.xs[(size_t)i]; y = (int)std::lround(S.y0 + (px - S.q0) * (S.y1 - S.y0) / (S.q1 - S.q0)); return true;
}

// IRT's volume at price, behind an exception guard (no C++ object with a destructor in these frames - MSVC C2712)
static int bptVapStats(cppExtension::RTARRAYP* vap, int bar, cppExtension::BARSTATISTICS* st)
{
#if defined(_MSC_VER)
    __try {
#endif
        if (!vap || !st || bar < 0) return -2;
        std::memset(st, 0, sizeof(*st));
        if (vap->getBarStatistics(bar, *st) != RTX_OK) return -2;
        return st->prices < 0 ? -2 : st->prices;
#if defined(_MSC_VER)
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#endif
}
static int bptVapRows(cppExtension::RTARRAYP* vap, int bar, cppExtension::VOLPROFILE* rows, int count)
{
#if defined(_MSC_VER)
    __try {
#endif
        if (!vap || count < 0 || (count > 0 && !rows)) return -2;
        for (int i = 0; i < count; ++i) { std::memset(&rows[i], 0, sizeof(rows[i])); if (vap->getVolumeProfile(bar, i, rows[i]) != RTX_OK) return -2; }
        return count;
#if defined(_MSC_VER)
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#endif
}

// each tool's profile: rebuilt when the tool moved or a new candle came; a tool that reaches the forming candle, or whose volume at price was not
// loaded yet, at most every 2 s. (1.0.1 review) closed candles' volume at price is read once and kept (vapAt), so a drag only adds the arithmetic;
// a candle with no trades (0 price rows) is an empty candle, not a failure.
// one candle's volume at price; false = not loaded in IRT yet
bool BlockProfile::readVap(BPState& S, RTARRAYP& vap, int j, std::vector<std::pair<double, double> >& one) {
    one.clear(); cppExtension::BARSTATISTICS st; const int nr = bptVapStats(&vap, j, &st); if (nr < 0 || nr > 4000) return false;
    if (nr > 0) { std::vector<cppExtension::VOLPROFILE> rows((size_t)nr); if (bptVapRows(&vap, j, &rows[0], nr) != nr) return false;
        for (int i = 0; i < nr; ++i) { const double px = (double)rows[(size_t)i].price, vv = (double)rows[(size_t)i].totalVolume;
            if (std::isfinite(px) && px > 0 && std::isfinite(vv) && vv > 0) one.push_back(std::make_pair(px, vv)); } }
    return !(one.empty() && S.D.B[(size_t)j].v > 0);   // (1.1.0) it traded but IRT has no volume at price for it yet = not loaded (not an empty candle)
}
void BlockProfile::profiles(BPState& S, bool canRead) {
    if (S.T.empty()) return;
    S.cache.resize(S.tools.size());
    std::unique_ptr<RTARRAYP> vap; const long long now = bptMs(); const int nB = (int)S.T.size();
    for (size_t k = 0; k < S.tools.size(); ++k) { const bpt::Tool& t = S.tools[k]; BPCache& c = S.cache[k];
        if (!t.sym.empty() && !S.sym.empty() && t.sym != S.sym) { c.t = t; c.P = swc::WavePoc(); c.P.why = "another contract"; continue; }   // (1.1.0) not placeable on this contract
        const int i1 = bpt::barAtOrBefore(S.T, t.t1), i2 = bpt::barAtOrBefore(S.T, t.t2);
        const bool live = std::max(i1, i2) >= nB - 1;
        if (bpt::sameTool(c.t, t) && (c.n == S.n || c.failed) && ((!live && !c.failed) || now - c.ms < 2000)) continue;
        if (!canRead) { if (!S.drag || (int)k != S.dk) continue;   // (1.5.0) the timer / draw: the held tool only, and only when every candle's volume is here
            bool have = i1 >= 0 && i2 >= 0; for (int j = std::min(i1, i2); have && j <= std::max(i1, i2); ++j) have = j < nB - 1 ? S.vapAt.count(S.T[(size_t)j]) > 0 : S.liveT == S.T[(size_t)j]; if (!have) continue; }
        if (!S.drag) S.lwMs = -100000;   // (1.3.0 review) a rebuilt profile gets its LPoc back in this pass   // (1.5.0) not while it is moved
        c.t = t; c.n = S.n; c.ms = now; c.i1 = i1; c.i2 = i2; c.failed = false; c.P = swc::WavePoc();
        if (i1 < 0 || i2 < 0 || std::abs(i2 - i1) > 600) { c.P.why = "points outside the history / too far apart"; continue; }
        std::map<long long, double> acc; bool ok = true;
        for (int j = std::min(i1, i2); j <= std::max(i1, i2) && ok; ++j) {
            const bool closed = j < nB - 1; const long long tj = S.T[(size_t)j];
            if (closed) { const auto it = S.vapAt.find(tj); if (it != S.vapAt.end()) { for (const auto& r : it->second) acc[(long long)std::llround(r.first / S.tick)] += r.second; continue; } }
            else if (!canRead) { for (const auto& r : S.liveVap) acc[(long long)std::llround(r.first / S.tick)] += r.second; continue; }   // (1.5.0) the forming candle as it was at the press
            if (!canRead) { ok = false; break; }
            std::vector<std::pair<double, double> > one; if (!vap) vap.reset(new RTARRAYP(barVolumeProfile));
            if (!readVap(S, *vap, j, one)) { ok = false; break; }
            for (const auto& r : one) acc[(long long)std::llround(r.first / S.tick)] += r.second;
            if (closed) { if (S.vapAt.size() >= VAP_KEEP) S.vapAt.erase(S.vapAt.begin()); S.vapAt[tj].swap(one); } }
        if (!ok) { c.P.why = "volume at price not loaded yet"; c.failed = true; continue; }   // retried after 2 s
        std::vector<std::pair<double, double> > R; R.reserve(acc.size()); for (const auto& q : acc) R.push_back(std::make_pair((double)q.first * S.tick, q.second));
        c.P = bpt::build(S.D, t, i1, i2, R, S.tick); }
}

// (1.3.0) the LPoc of each drawn profile: the list to the Liquidity column (LRA_LWT_) and its answer (LRA_LWU_), at most once a second, from calc and draw; the
// same record, rule and line end as Price Wave's (swc::encLw, decLw, waveLp). A profile drawn right to left has its candles the other way round in the list.
void BlockProfile::lpStep(BPState& S) {
    if (S.spb != 180 || S.sym.empty() || S.T.size() < 3) return;
    const long long ms = bptMs(); if (S.drag && ms - S.movedMs < DRAG_LP_MS && ms >= S.movedMs) return;   // (1.5.0) moving: not a new wave for the column at every step
    if (ms - S.lwMs < (S.drag ? DRAG_LP_MS : 1000) && ms >= S.lwMs) return; S.lwMs = ms;
    { const char* cl = getChartLabel(); S.chart = cl ? cl : ""; }
    const std::string kq = bb::key("LRA_LWT_", S.sym, S.spb, S.chart); if (!S.lwKey.empty() && S.lwKey != kq) bb::bbSet(S.lwKey, std::string());
    S.lwKey = kq; std::vector<swc::WavePoc> Q(S.cache.size()); swc::WpList L;
    for (size_t k = 0; k < S.cache.size(); ++k) { const swc::WavePoc& P = S.cache[k].P; if (!P.ok || P.ts <= 0 || P.te <= 0 || P.ts == P.te) continue; swc::WavePoc& q = Q[k]; q.ts = std::min(P.ts, P.te); q.te = std::max(P.ts, P.te); q.dir = P.dir; q.org = P.org; q.ext = P.ext; q.e = P.e; L.push_back(&q); }
    if (L.empty()) { bb::bbSet(kq, std::string()); return; }
    bb::bbSet(kq, swc::encLw(ms, L));
    std::string v, why; if (!bb::bbGet(bb::key("LRA_LWU_", S.sym, S.spb, S.chart), v)) v.clear();
    swc::LwMap M; if (!swc::decLw(v, ms, 86400000LL, M, why)) M.clear();
    const std::vector<double> atr = swc::wilderAtr(S.D, swc::WP_ATR_N);
    for (size_t k = 0; k < S.cache.size(); ++k) { swc::WavePoc& P = S.cache[k].P; swc::WavePoc& q = Q[k]; if (q.te <= 0) { P.lpPx = P.tg[0].px = P.tg[1].px = 0; continue; } swc::waveLp(S.D, q, M, atr); P.lpPx = q.lpPx; P.lpLots = q.lpLots; P.lpEnd = q.lpEnd; P.lpWhy = q.lpWhy; P.lpWeak = q.lpWeak; }
    for (int g = 0; g < 2; ++g) { if (!bb::bbGet(bb::key(g ? "LRA_LT2_" : "LRA_LT1_", S.sym, S.spb, S.chart), v)) v.clear(); if (!swc::decLw(v, ms, 86400000LL, M, why)) M.clear();   // (1.4.0) T1, T2
        for (size_t k = 0; k < S.cache.size(); ++k) if (Q[k].te > 0) { swc::waveTg(S.D, Q[k], M, atr, g); S.cache[k].P.tg[g] = Q[k].tg[g]; } }
}

void BlockProfile::pump() {
    BPState* S = slot_.get(this, true); if (!S) return;
    if (!identify(*S)) return;
    feed(*S); load(*S, false);
    if (S->drag && !S->own && !bptLeftDown()) endDrag(*S, true);   // the button went up where IRT sent us nothing
    S->self = this; ovSane(*S); dragTimer(*S, !S->tools.empty()); if (S->wantUnhover) unhover(*S);   // (1.6.0) the timer runs while there is a profile
    profiles(*S);
    try { lpStep(*S); } catch (...) {}   // (1.3.0)
}

int BlockProfile::barAtX(const BPState& S, int x) const {
    int best = -1, bd = 1 << 30; for (size_t i = 0; i < S.xs.size(); ++i) { const int d = std::abs(S.xs[i] - x); if (d < bd) { bd = d; best = S.first + (int)i; } }
    return best;
}
double BlockProfile::priceAtY(const BPState& S, int y) const {
    if (!S.ymap || S.y1 == S.y0) return 0; return S.q0 + (double)(y - S.y0) * (S.q1 - S.q0) / (S.y1 - S.y0);
}
void BlockProfile::logEvent(BPState& S, const RTX_EVENT* ev, int h, int v, const char* what) {
    if (S.logged >= 400 || !ev) return; ++S.logged;
    const std::string d = bptDir(); if (d.empty()) return; bptMkdir(d);
    FILE* f = std::fopen((d + BPT_SEP "events.txt").c_str(), "ab"); if (!f) return;
    const time_t now = std::time(nullptr); char tb[32]; std::strftime(tb, sizeof tb, "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    std::fprintf(f, "%s %s type %d %s at %d,%d | mouse h %d v %d shift %d ctl %d bar %ld px %.6g | tool type %d shift %d ctl %d flags %d from bar %d px %.6g to bar %d px %.6g\r\n",
        tb, S.mkt.c_str(), ev->type, what, h, v, (int)ev->v.mouse.h, (int)ev->v.mouse.v, (int)ev->v.mouse.shift, (int)ev->v.mouse.control, (long)ev->v.mouse.bar, (double)ev->v.mouse.price,
        (int)ev->v.drawtool.type, (int)ev->v.drawtool.shift, (int)ev->v.drawtool.control, (int)ev->v.drawtool.sFlags,
        ev->v.drawtool.where.line.from.iBarNumber, (double)ev->v.drawtool.where.line.from.price, ev->v.drawtool.where.line.to.iBarNumber, (double)ev->v.drawtool.where.line.to.price);
    std::fclose(f);
}
void BlockProfile::endDrag(BPState& S, bool keep, bool redraw) {
    if (!S.drag) return; S.drag = false; S.own = false; S.lwMs = -100000;   // (1.5.0) the final LPoc / T1 / T2 at once
    if (!keep && S.dk >= 0 && S.dk < (int)S.tools.size()) S.tools[(size_t)S.dk] = S.dOrig;
    save(S); if (redraw) invalidateChart(false);
}

// (1.5.0) A HANDLE IS HELD. IRT sends the press and the release for sure; the moves between them may come or not, and calc / draw come only with ticks. So the cursor itself is read
// at every IRT mouse move, by a 30 ms IRT timer that runs only while the button is down, and in every draw; a change of candle or tick rebuilds the held profile and asks for a redraw.
void BlockProfile::dragStart(BPState& S) {   // at the press: the volume of every candle on the screen and of the tool, so the moves read nothing from IRT
    S.nMove = S.nTimer = S.nDraw = S.nBuild = 0; S.msBuild = 0; S.movedMs = -100000; S.liveT = 0; S.liveVap.clear();
    const int nB = (int)S.T.size(); if (nB < 2) return;
    int lo = std::min(S.dI1, S.dI2), hi = std::max(S.dI1, S.dI2); if (!S.xs.empty()) { lo = std::min(lo, S.first); hi = std::max(hi, S.first + (int)S.xs.size() - 1); }
    lo = std::max(0, std::max(lo, hi - 1200)); hi = std::min(hi, nB - 1);
    try { RTARRAYP vap(barVolumeProfile); std::vector<std::pair<double, double> > one; const long long t0 = bptMs();
        if (readVap(S, vap, nB - 1, one)) { S.liveVap = one; S.liveT = S.T[(size_t)nB - 1]; }
        for (int j = std::min(hi, nB - 2); j >= lo; --j) { const long long tj = S.T[(size_t)j]; if (S.vapAt.count(tj)) continue; if (bptMs() - t0 > 150) break;
            if (!readVap(S, vap, j, one)) continue; if (S.vapAt.size() >= VAP_KEEP) S.vapAt.erase(S.vapAt.begin()); S.vapAt[tj] = one; } } catch (...) {}
}
void BlockProfile::dragTimer(BPState& S, bool on) {
    if (on) { if (S.tmOn) return; int id = 7400 + (int)(((uintptr_t)&S >> 4) % 700); while (timers().count(id)) ++id;
        if (createTimer(id, DRAG_MS) == RTX_OK) { S.tmId = id; S.tmOn = true; timers()[id] = &S; } }
    else { if (S.tmOn) { destroyTimer(S.tmId); S.tmOn = false; } if (S.tmId) timers().erase(S.tmId); S.tmId = 0; }
}
// the held handle to the pane point (h, v): true = another candle or tick than before (the profile rebuilt when its candles are here)
bool BlockProfile::moveTo(BPState& S, int h, int v, bool canRead) {
    if (!S.drag || S.dk < 0 || S.dk >= (int)S.tools.size()) return false;
    if (S.cur.pane.ok()) v = std::max(S.cur.pane.t, std::min(S.cur.pane.b - 1, v));
    const int bar = barAtX(S, h); const double px = priceAtY(S, v); if (bar < 0 || bar >= (int)S.T.size() || !std::isfinite(px) || !(px > 0)) return false;
    bpt::Tool t = bpt::dragged(S.dOrig, S.dw, S.T, S.dI1, S.dI2, S.dBar0, S.dPx0, bar, px, S.tick); t.sym = S.sym; t.c1 = closeAt(S, t.t1); t.c2 = closeAt(S, t.t2);
    if (t.t1 == t.t2 || std::fabs(t.p2 - t.p1) < S.tick * 2 || bpt::sameTool(t, S.tools[(size_t)S.dk])) return false;
    S.tools[(size_t)S.dk] = t; S.movedMs = bptMs(); ++S.nBuild;
    const auto a = std::chrono::steady_clock::now(); profiles(S, canRead); S.msBuild = std::max(S.msBuild, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count());
    return true;
}
bool BlockProfile::follow(BPState& S, bool canRead) {   // where the cursor is now
    int sx = 0, sy = 0; if (!S.drag || !S.offOk || !bptLeftDown() || !pc::cursorPos(sx, sy)) return false;
    return moveTo(S, sx - S.offX, sy - S.offY, canRead);
}
int BlockProfile::timer(RTX_EVENT* ev) {
    if (!ev) return RTX_FAIL;
    const std::map<int, BPState*>::const_iterator it = timers().find(ev->v.timer.id); if (it == timers().end() || !it->second) return RTX_FAIL;   // not ours
    try { BPState& S = *it->second; ++S.nTimer;
        if (S.tools.empty()) { dragTimer(S, false); return RTX_OK; }
        if (S.wantUnhover) unhover(S); ovWatch(S);
        if (S.wantRedraw) { S.wantRedraw = false; invalidateChart(false); return RTX_OK; }
        if (!S.drag && S.hov < 0) return RTX_OK;
        if (S.drag && !S.own && !bptLeftDown()) { invalidateChart(false); return RTX_OK; }   // let go: IRT's mouse-up, else the next calc / draw, lands it
        const bool m = S.drag && !S.own && follow(S, false); if (m) ovRender(S); const long long ms = bptMs();
        if (m || (S.movedMs > 0 && ms - S.movedMs > DRAG_LP_MS && ms - S.lwMs > DRAG_LP_MS && ms - S.movedMs < 5000)) { invalidateChart(false); }   // resting: the LPoc / T1 / T2 come with the draw
    } catch (...) {}
    return RTX_OK;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------------------
// (1.6.0) THE TOOL'S OWN WINDOW. The mouse comes near a point -> that profile is shown by this window (same boxes, lines, words) and IRT's next draw leaves it out -> the press lands on this window -> every move
// rebuilds the profile and repaints this window -> let go: saved. The mouse leaves -> IRT's draw shows the profile again, then the window goes. Its messages never call the SDK: what needs IRT (a redraw) is left as a
// flag for the next IRT call (the 50 ms timer, a mouse event, calc, draw).
int BlockProfile::ovNear(const BPState& S, int x, int y, int rad) const {
    int best = -1; long long bd = (long long)rad * rad + 1;
    for (size_t k = 0; k < S.hand.size() && k < S.tools.size(); ++k) { if (!S.hand[k].ok) continue; const bpt::Handle* H[3] = { &S.hand[k].a, &S.hand[k].b, &S.hand[k].m };
        for (int w = 0; w < 3; ++w) { const long long dx = H[w]->x - x, dy = H[w]->y - y, d = dx * dx + dy * dy; if (d < bd || (d == bd && (int)k == S.hov)) { bd = d; best = (int)k; } } }
    return best;
}
bool BlockProfile::hover(BPState& S, int k) {   // from IRT's mouse call only (it reads volume at price)
    if (k < 0 || k >= (int)S.tools.size() || !S.vw.ok || !S.offOk || S.T.empty()) return false;
    S.dI1 = bpt::barAtOrBefore(S.T, S.tools[(size_t)k].t1); S.dI2 = bpt::barAtOrBefore(S.T, S.tools[(size_t)k].t2); if (S.dI1 < 0 || S.dI2 < 0) return false;
    if (!S.drag) dragStart(S);
    S.self = this; if (!S.win.on && !S.win.open(&S, S.offX, S.offY)) return false;
    S.hov = k; S.ovClose = false; S.wantUnhover = false; ovRender(S); invalidateChart(false); return true;
}
void BlockProfile::unhover(BPState& S) {
    S.wantUnhover = false; if (S.drag) return; S.hov = -1; if (S.win.on) { S.ovClose = true; S.ovDraw = S.drawN; S.ovCloseMs = bptMs(); } invalidateChart(false);
}
void BlockProfile::ovDrop(BPState& S) { S.hov = -1; S.wantUnhover = false; S.ovClose = false; S.own = false; S.drag = false; S.win.close(); }
void BlockProfile::ovSane(BPState& S) {   // a point held by a window that is not there any more: it stays where it is
    if (S.drag && S.own && (!S.win.on || S.hov < 0)) { S.drag = false; S.own = false; S.win.hold(false); S.wantRedraw = true; S.lwMs = -100000; if (S.moved) save(S); }
}
void BlockProfile::ovWatch(BPState& S) {   // the window goes when IRT shows the profile again, the chart is gone or the mouse is elsewhere
    ovSane(S); if (!S.win.on) return; const long long ms = bptMs(); if (S.drag) S.ovClose = false;
    if (!S.win.chartVisible()) { if (S.drag && S.own) ovUp(S); S.hov = -1; S.wantUnhover = false; S.ovClose = false; S.win.close(); return; }
    if (S.ovClose) { if ((S.drawN > S.ovDraw && ms - S.lastDrawMs >= 30) || ms - S.ovCloseMs > 1500) { S.ovClose = false; S.win.close(); } return; }
    if (S.drag) { if (S.own && !bptLeftDown()) ovUp(S); return; }   // its button-up got lost
    if (S.hov < 0) { S.win.close(); return; }
    int sx = 0, sy = 0; const bool ok = pc::cursorPos(sx, sy) && S.win.cursorOnIt() && ovNear(S, sx - S.win.ox, sy - S.win.oy, NEAR_IN + 2) == S.hov;
    if (ok) { S.wantUnhover = false; return; }
    if (!S.wantUnhover) { S.wantUnhover = true; S.wantMs = ms; } else if (ms - S.wantMs > 1500) { S.wantUnhover = false; S.hov = -1; S.win.close(); }   // IRT never came back to us: the next draw shows it
}
// what the window shows: the layout of draw(), with the last draw's candles and price scale (no SDK call)
void BlockProfile::ovRender(BPState& S) {
    if (!S.win.on || S.hov < 0 || S.hov >= (int)S.tools.size() || !S.vw.ok || S.xs.empty() || !S.ymap) return;
    const BPState::Vw& q = S.vw; swc::View v; v.l = q.l; v.t = q.t; v.r = q.r; v.b = q.b; v.first = q.first; v.last = q.last; v.bw = q.bw; v.htf = q.htf; v.lastX = q.lastX; v.textH = 14;
    const int px = S.fontPx > 0 ? S.fontPx : 13; const double step = S.xs.size() > 1 ? (double)(S.xs.back() - S.xs.front()) / (double)(S.xs.size() - 1) : (double)q.bw;
    v.X = [&S, step](int j) { const int i = j - S.first, n = (int)S.xs.size(); return i < 0 ? S.xs.front() + i * step : i >= n ? S.xs.back() + (i - n + 1) * step : (double)S.xs[(size_t)i]; };
    v.Y = [&S](double p) { return S.y0 + (p - S.q0) * (S.y1 - S.y0) / (S.q1 - S.q0); };
    v.textW = [&S, px](const std::string& s) { return S.win.textW(s, px); };
    const size_t k = (size_t)S.hov; const bpt::Tool& t = S.tools[k]; const int i1 = bpt::barAtOrBefore(S.T, t.t1), i2 = bpt::barAtOrBefore(S.T, t.t2); if (i1 < 0 || i2 < 0) return;
    std::vector<swc::Prim> P, out;
    if (k < S.cache.size() && S.cache[k].P.ok && (bpt::sameTool(S.cache[k].t, t) || S.drag)) { swc::WavePoc& W = S.cache[k].P; P = swc::wavePocLayout(W, v, S.tick);
        if (W.lpPx > 0 || W.tg[0].px > 0 || W.tg[1].px > 0) { std::vector<swc::Prim> placed = S.othersPlaced; placed.insert(placed.end(), P.begin(), P.end()); swc::WpList L(1, &W);
            if (W.lpPx > 0) { const std::vector<swc::Prim> a = swc::lpocLayoutAll(L, v, S.tick, placed); P.insert(P.end(), a.begin(), a.end()); placed.insert(placed.end(), a.begin(), a.end()); }
            if (W.tg[0].px > 0 || W.tg[1].px > 0) { const std::vector<swc::Prim> a = swc::tgtLayoutAll(L, v, S.tick, placed, q.xl); P.insert(P.end(), a.begin(), a.end()); } } }
    const int R = q.r, xr = q.xr, xl = q.xl;
    for (swc::Prim p : P) {   // = draw()'s own limits
        if (p.k == 2 && !p.thin && p.y0 == p.y1 && !swc::clipX(p, xl, 32000)) continue; if (p.k == 1 && p.x0 < xl && (p.s.find("POC") != std::string::npos || p.s.find("Poc") != std::string::npos)) continue;
        if (xr < R && (p.k == 2 ? !swc::clipX(p, -32000, xr) : std::min(p.x0, p.x1) >= xr || (p.k == 1 && std::max(p.x0, p.x1) > xr))) continue;
        if (p.k == 1 && (p.y0 < q.t || p.y1 > q.b || p.x0 < q.l || p.x1 > q.r)) continue; out.push_back(p); }
    const int ax = (int)std::lround(v.X(i1)), ay = (int)std::lround(v.Y(t.p1)), bx = (int)std::lround(v.X(i2)), by = (int)std::lround(v.Y(t.p2)); const auto in = [&](int x, int y) { return x >= q.l && x <= q.r && y >= q.t && y <= q.b; };
    if (in(ax, ay) || in(bx, by)) { swc::Prim l; l.k = 2; l.thin = true; l.dash = true; l.x0 = ax; l.y0 = ay; l.x1 = bx; l.y1 = by; l.col = 0x00E5E7EB; out.push_back(l); }
    std::vector<OvMark> M; const int mx = (ax + bx) / 2, my = (ay + by) / 2; for (int w = 3; w >= 1; --w) { OvMark m; m.x = w == 1 ? ax : w == 2 ? bx : mx; m.y = w == 1 ? ay : w == 2 ? by : my; m.r = w == 3 ? 4 : 5; m.hot = S.drag && S.dw == w; if (m.hot) ++m.r; if (in(m.x, m.y)) M.push_back(m); }
    if (S.hov < (int)S.hand.size()) { bpt::Hand& h = S.hand[k]; h.ok = true; h.a.x = ax; h.a.y = ay; h.b.x = bx; h.b.y = by; h.m.x = mx; h.m.y = my; }   // the points where they are now
    S.win.paint(out, M, q.l, q.t, q.r, q.b, S.bg, px);
}
// the press on this window at the pane point (x, y): Shift = delete, else hold the point; false = not on a point
bool BlockProfile::ovDown(BPState& S, int x, int y, bool shift) {
    if (S.hov < 0 || S.hov >= (int)S.hand.size() || S.hov >= (int)S.tools.size() || S.drag || S.T.empty()) return false;
    std::vector<bpt::Hand> H(1, S.hand[(size_t)S.hov]); const bpt::Handle* hs[3] = { &H[0].a, &H[0].b, &H[0].m }; int w = 0; long long bd = (long long)NEAR_IN * NEAR_IN + 1;
    for (int i = 0; i < 3; ++i) { const long long dx = hs[i]->x - x, dy = hs[i]->y - y, d = dx * dx + dy * dy; if (d < bd) { bd = d; w = i + 1; } } if (!w || !H[0].ok) return false;
    const size_t k = (size_t)S.hov;
    if (shift) { logLine(S, "delete (own window)"); if (S.cache.size() == S.tools.size()) S.cache.erase(S.cache.begin() + k); else S.cache.clear(); S.tools.erase(S.tools.begin() + k); save(S); S.hov = -1; S.hand.clear(); S.ovClose = false; S.wantRedraw = true; S.win.hide(); return true; }
    S.dOrig = S.tools[k]; S.dk = (int)k; S.dw = w; S.dI1 = bpt::barAtOrBefore(S.T, S.dOrig.t1); S.dI2 = bpt::barAtOrBefore(S.T, S.dOrig.t2);
    S.gdx = x - hs[w - 1]->x; S.gdy = y - hs[w - 1]->y; S.prX = x; S.prY = y; S.moved = false; S.dBar0 = barAtX(S, hs[w - 1]->x); S.dPx0 = priceAtY(S, hs[w - 1]->y);   // the point stays where it is under the mouse: no jump at the press
    S.nMove = S.nDraw = S.nTimer = S.nBuild = 0; S.msBuild = 0; S.ovDraw = S.drawN; S.drag = true; S.own = true; S.wantUnhover = false; S.ovClose = false; S.win.hold(true); ovRender(S); return true;
}
void BlockProfile::ovMove(BPState& S, int x, int y) {
    if (!S.drag || !S.own) return; ++S.nMove; if (!S.moved && std::abs(x - S.prX) <= 1 && std::abs(y - S.prY) <= 1) return; S.moved = true;
    if (moveTo(S, x - S.gdx, y - S.gdy, false)) { S.wantRedraw = false; ovRender(S); }
}
void BlockProfile::ovUp(BPState& S) {
    if (!S.drag || !S.own) { S.win.hold(false); return; }
    { char u[200]; std::snprintf(u, sizeof u, "drop (own window) point %d: moves %ld rebuilt %ld, longest %.1f ms, IRT draws %ld timer %ld", S.dw, S.nMove, S.nBuild, S.msBuild, S.drawN - S.ovDraw, S.nTimer); logLine(S, u); }
    S.drag = false; S.own = false; S.win.hold(false); S.lwMs = -100000; S.wantRedraw = true;
    if (S.spb >= 10800 && S.dk >= 0 && S.dk < (int)S.tools.size() && S.tools.size() > 1) { const bpt::Tool keep = S.tools[(size_t)S.dk]; S.tools.assign(1, keep); if (S.dk < (int)S.cache.size()) { const BPCache c = S.cache[(size_t)S.dk]; S.cache.assign(1, c); } else S.cache.clear(); if (S.dk < (int)S.hand.size()) { const bpt::Hand h = S.hand[(size_t)S.dk]; S.hand.assign(1, h); } S.hov = 0; S.dk = 0; }   // 3-hour+: the one tool
    if (S.moved) save(S); ovRender(S);
}
void BlockProfile::logLine(BPState& S, const std::string& what) {
    if (S.logged >= 400) return; ++S.logged; const std::string d = bptDir(); if (d.empty()) return; bptMkdir(d); FILE* f = std::fopen((d + BPT_SEP "events.txt").c_str(), "ab"); if (!f) return;
    const time_t now = std::time(nullptr); char tb[32]; std::strftime(tb, sizeof tb, "%Y-%m-%d %H:%M:%S", std::localtime(&now)); std::fprintf(f, "%s %s %s\r\n", tb, S.mkt.c_str(), what.c_str()); std::fclose(f);
}

#if defined(_WIN32) && !defined(BPT_TEST_MOUSE)
static COLORREF bptRef(unsigned c) { return RGB((c >> 16) & 255, (c >> 8) & 255, c & 255); }   // IRT's COLOR is 0xRRGGBB
static LRESULT CALLBACK bptWndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    BPState* S = (BPState*)GetWindowLongPtrA(w, GWLP_USERDATA); BlockProfile* B = S ? S->self : NULL; if (!S || !B || S->win.w != w) return DefWindowProcA(w, m, wp, lp);
    try {
        POINT c; c.x = c.y = 0; GetCursorPos(&c); const int x = (int)c.x - S->win.ox, y = (int)c.y - S->win.oy;
        switch (m) {
        case WM_NCHITTEST: if (S->drag) return HTCLIENT; if ((GetAsyncKeyState(VK_RBUTTON) & 0x8000) || (GetAsyncKeyState(VK_MBUTTON) & 0x8000)) return HTTRANSPARENT; return S->hov >= 0 && !S->ovClose && B->ovNear(*S, x, y, NEAR_OUT) == S->hov ? HTCLIENT : HTTRANSPARENT;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_SETCURSOR: SetCursor(LoadCursorA(NULL, (LPCSTR)(S->drag ? IDC_SIZEALL : IDC_HAND))); return TRUE;
        case WM_LBUTTONDOWN: B->ovDown(*S, x, y, (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0); return 0;
        case WM_MOUSEMOVE: if (S->drag && !(wp & MK_LBUTTON) && !bptLeftDown()) B->ovUp(*S); else B->ovMove(*S, x, y); return 0;
        case WM_LBUTTONUP: B->ovMove(*S, x, y); B->ovUp(*S); return 0;
        case WM_CAPTURECHANGED: case WM_CANCELMODE: if (S->drag && S->own) B->ovUp(*S); return 0;
        case WM_TIMER: B->ovWatch(*S); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_NCDESTROY: S->win.w = NULL; S->win.on = false; S->hov = -1; S->drag = false; S->own = false; SetWindowLongPtrA(w, GWLP_USERDATA, 0); break;   // IRT's window went and took it along
        default: break; }
    } catch (...) {}
    return DefWindowProcA(w, m, wp, lp);
}
bool BpWin::open(BPState* S, int ox_, int oy_) {
    if (on) return true; POINT c; if (!GetCursorPos(&c)) return false; HWND h = WindowFromPoint(c); if (!h || GetWindowThreadProcessId(h, NULL) != GetCurrentThreadId()) return false;   // the mouse passes through to windows of the same thread only
    POINT o; o.x = o.y = 0; if (!ClientToScreen(h, &o)) return false; ox = std::abs(ox_ - (int)o.x) <= 3 ? (int)o.x : ox_; oy = std::abs(oy_ - (int)o.y) <= 3 ? (int)o.y : oy_;   // IRT's mouse coordinates start at the window's corner; the event and the cursor can be a pixel apart
    if (reg) { UnregisterClassA(cls, inst); reg = false; } static unsigned serial = 0; std::snprintf(cls, sizeof cls, "LraBlockProfile_%p_%u", (void*)this, ++serial); inst = NULL;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)(void*)&bptWndProc, &inst);
    WNDCLASSA k; std::memset(&k, 0, sizeof k); k.lpfnWndProc = bptWndProc; k.hInstance = inst; k.lpszClassName = cls; if (!RegisterClassA(&k)) return false; reg = true;
    chart = h; w = CreateWindowExA(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, cls, "", WS_POPUP, ox, oy, 1, 1, GetAncestor(h, GA_ROOT), NULL, inst, NULL);
    if (!w) { UnregisterClassA(cls, inst); reg = false; chart = NULL; return false; }
    SetWindowLongPtrA(w, GWLP_USERDATA, (LONG_PTR)S); SetTimer(w, 1, 40, NULL); on = true; return true;
}
int BpWin::textW(const std::string& s, int px) {
    HDC d = GetDC(NULL); if (!d) return (int)s.size() * 7; HFONT f = CreateFontA(-px, 0, 0, 0, FW_BOLD, 0, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, "Arial"); HGDIOBJ o = SelectObject(d, f);
    SIZE z; z.cx = z.cy = 0; GetTextExtentPoint32A(d, s.c_str(), (int)s.size(), &z); SelectObject(d, o); DeleteObject(f); ReleaseDC(NULL, d); return (int)z.cx;
}
void BpWin::paint(const std::vector<swc::Prim>& P, const std::vector<OvMark>& M, int L, int T, int R, int B, unsigned bg, int px) {
    if (!on || !w) return; int x0 = 1 << 30, y0 = 1 << 30, x1 = -(1 << 30), y1 = -(1 << 30); const auto add = [&](int a, int b, int c, int d) { x0 = std::min(x0, std::min(a, c)); y0 = std::min(y0, std::min(b, d)); x1 = std::max(x1, std::max(a, c)); y1 = std::max(y1, std::max(b, d)); };
    for (const swc::Prim& p : P) add(p.x0, p.y0, p.x1, p.y1); for (const OvMark& m : M) add(m.x - NEAR_OUT, m.y - NEAR_OUT, m.x + NEAR_OUT, m.y + NEAR_OUT);   // (1.6.1) + the room that takes the mouse
    x0 = std::max(L, x0 - 2); y0 = std::max(T, y0 - 2); x1 = std::min(R, x1 + 3); y1 = std::min(B, y1 + 3); if (x1 <= x0 || y1 <= y0) { ShowWindow(w, SW_HIDE); return; }
    const int W = x1 - x0, H = y1 - y0; HDC sc = GetDC(NULL); if (!sc) return;
    if (!dc) dc = CreateCompatibleDC(sc);
    if (W > cw || H > ch) { if (bmp) { SelectObject(dc, old); DeleteObject(bmp); bmp = NULL; } cw = std::max(cw, W + 64); ch = std::max(ch, H + 64); BITMAPINFO bi; std::memset(&bi, 0, sizeof bi); bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth = cw; bi.bmiHeader.biHeight = -ch; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        void* bv = NULL; bmp = CreateDIBSection(sc, &bi, DIB_RGB_COLORS, &bv, NULL, 0); bits = (unsigned*)bv; if (!bmp) { cw = ch = 0; ReleaseDC(NULL, sc); return; } old = (HBITMAP)SelectObject(dc, bmp); }
    if (px != fpx || !fB) { if (fB) DeleteObject(fB); if (fP) DeleteObject(fP); fpx = px; fB = CreateFontA(-px, 0, 0, 0, FW_BOLD, 0, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, "Arial"); fP = CreateFontA(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, "Arial"); }
    const COLORREF key = bptRef((bg & 0x00FFFFFFu) ^ 1u);   // see-through = the chart's ground one step off: the letters' soft edges blend into the chart
    SetViewportOrgEx(dc, 0, 0, NULL); { RECT r; r.left = 0; r.top = 0; r.right = W; r.bottom = H; HBRUSH b = CreateSolidBrush(key); FillRect(dc, &r, b); DeleteObject(b); }
    SetViewportOrgEx(dc, -x0, -y0, NULL); SetBkMode(dc, TRANSPARENT); const HGDIOBJ of = SelectObject(dc, fP);
    const auto line = [&](int a, int b, int c, int d, unsigned col, int wd, bool dash) { HPEN n = CreatePen(dash ? PS_DASH : PS_SOLID, dash ? 1 : wd, bptRef(col)); HGDIOBJ o = SelectObject(dc, n); MoveToEx(dc, a, b, NULL); LineTo(dc, c, d); SelectObject(dc, o); DeleteObject(n); };
    for (const swc::Prim& p : P) {
        if (p.k == 0) { RECT r; r.left = std::max(L, std::min(p.x0, p.x1)); r.right = std::min(R, std::max(p.x0, p.x1)) + 1; r.top = std::max(T, std::min(p.y0, p.y1)); r.bottom = std::min(B, std::max(p.y0, p.y1)) + 1; if (r.right > r.left && r.bottom > r.top) { HBRUSH b = CreateSolidBrush(bptRef(p.col)); FillRect(dc, &r, b); DeleteObject(b); } }
        else if (p.k == 2) line(p.x0, p.y0, p.x1, p.y1, p.col, p.thin ? 1 : 2, p.dash);
        else if (p.k == 1) { SelectObject(dc, p.plain ? fP : fB); SetTextColor(dc, bptRef(p.col)); RECT r; r.left = p.x0; r.top = p.y0; r.right = p.x1 + 1; r.bottom = p.y1; DrawTextA(dc, p.s.c_str(), (int)p.s.size(), &r, DT_SINGLELINE | DT_VCENTER | DT_NOCLIP | DT_NOPREFIX | (p.ctr ? DT_CENTER : DT_LEFT)); } }
    for (const OvMark& m : M) { HBRUSH b = CreateSolidBrush(bptRef(m.hot ? 0x0022D3EE : 0x00FFFFFF)); HPEN n = CreatePen(PS_SOLID, 1, RGB(1, 1, 1)); HGDIOBJ o1 = SelectObject(dc, b), o2 = SelectObject(dc, n); Rectangle(dc, m.x - m.r, m.y - m.r, m.x + m.r + 1, m.y + m.r + 1); SelectObject(dc, o1); SelectObject(dc, o2); DeleteObject(b); DeleteObject(n); }
    SelectObject(dc, of); SetViewportOrgEx(dc, 0, 0, NULL); GdiFlush();
    POINT d; d.x = ox + x0; d.y = oy + y0; SIZE z; z.cx = W; z.cy = H; POINT s0; s0.x = s0.y = 0; 
    if (bits) { const unsigned kv = (bg & 0x00FFFFFFu) ^ 1u; for (int y = 0; y < H; ++y) { unsigned* q = bits + (size_t)y * cw; for (int x = 0; x < W; ++x) { const unsigned c = q[x] & 0x00FFFFFFu; q[x] = c == kv ? 0u : (c | 0xFF000000u); } }   // what nothing was drawn on is see-through, the rest solid
        for (const OvMark& m : M) for (int y = std::max(0, m.y - y0 - NEAR_OUT); y <= std::min(H - 1, m.y - y0 + NEAR_OUT); ++y) { unsigned* q = bits + (size_t)y * cw; for (int x = std::max(0, m.x - x0 - NEAR_OUT); x <= std::min(W - 1, m.x - x0 + NEAR_OUT); ++x) if (!q[x]) q[x] = 0x01000000u; } }   // (1.6.1) round each point: 1 of 255, not to be seen, but the press comes to this window
    BLENDFUNCTION bf; bf.BlendOp = AC_SRC_OVER; bf.BlendFlags = 0; bf.SourceConstantAlpha = 255; bf.AlphaFormat = AC_SRC_ALPHA; UpdateLayeredWindow(w, sc, &d, &z, dc, &s0, 0, &bf, ULW_ALPHA); ReleaseDC(NULL, sc);
    const HWND top = GetWindow(w, GW_OWNER), pv = top ? GetWindow(top, GW_HWNDPREV) : NULL; const bool vis = IsWindowVisible(w) != 0;   // shown just over IRT's window, not over other programs'
#if defined(BPT_TEST_RAISE)
    (void)pv; (void)vis; SetWindowPos(w, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_SHOWWINDOW);   // the test's screen loses the order of owned windows
#else
    if (!vis || pv != w) SetWindowPos(w, pv && pv != w ? pv : HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_SHOWWINDOW);
#endif
}
bool BpWin::chartVisible() const { return chart && IsWindow(chart) && IsWindowVisible(chart); }
bool BpWin::cursorOnIt() const { POINT c; if (!GetCursorPos(&c)) return false; const HWND h = WindowFromPoint(c); return h == w || h == chart; }
void BpWin::hold(bool h) { if (!w) return; if (h) SetCapture(w); else if (GetCapture() == w) ReleaseCapture(); }
void BpWin::hide() { if (w) ShowWindow(w, SW_HIDE); }
void BpWin::close() {
    on = false; const HWND h = w; w = NULL; chart = NULL; if (h) { SetWindowLongPtrA(h, GWLP_USERDATA, 0); KillTimer(h, 1); DestroyWindow(h); } if (reg) { UnregisterClassA(cls, inst); reg = false; }
    if (bmp) { SelectObject(dc, old); DeleteObject(bmp); bmp = NULL; bits = NULL; } if (dc) { DeleteDC(dc); dc = NULL; } if (fB) { DeleteObject(fB); fB = NULL; } if (fP) { DeleteObject(fP); fP = NULL; } cw = ch = fpx = 0;
}
#else
bool BpWin::open(BPState*, int ox_, int oy_) { if (!allow()) return false; ox = ox_; oy = oy_; on = true; return true; }
int BpWin::textW(const std::string& s, int) { return (int)s.size() * 6; }
void BpWin::paint(const std::vector<swc::Prim>& P_, const std::vector<OvMark>& M_, int, int, int, int, unsigned, int) { P = P_; M = M_; ++paints; }
bool BpWin::chartVisible() const { return true; } bool BpWin::cursorOnIt() const { return true; } void BpWin::hold(bool) {} void BpWin::hide() {} void BpWin::close() { on = false; P.clear(); M.clear(); }
#endif

int BlockProfile::mouse(RTX_EVENT* ev) {
    if (!ev) return RTX_FAIL;
    BPState* S = slot_.get(this, false); if (!S || !S->keyed) return RTX_FAIL;
    try {
        if (ev->type == E_MOUSE_MOVE || ev->type == E_MOUSE_HOVER || ev->type == E_MOUSE_UP) { int sx = 0, sy = 0; if (pc::cursorPos(sx, sy)) { S->offX = sx - ev->v.mouse.h; S->offY = sy - ev->v.mouse.v; S->offOk = true; } }   // (1.5.0) where the pane sits on the screen
        const int n = (int)S->T.size();
        auto okPt = [&](const BARPOINT& p) { return p.iBarNumber >= 0 && p.iBarNumber < n && std::isfinite(p.price) && p.price > 0; };
        auto snap = [&](double p) { return std::round(p / S->tick) * S->tick; };
        auto anchor = [&](bpt::Tool& t) { t.sym = S->sym; t.c1 = closeAt(*S, t.t1); t.c2 = closeAt(*S, t.t2); };   // (1.1.0) the roll anchor
        // 1. a just-drawn line from IRT's drawing tool -> a new tool (the same two candles again replaces the old one)
        if (ev->type == E_DRAWING_TOOL) {
            logEvent(*S, ev, 0, 0, "drawtool");
            // (1.0.2) IRT sends the drawn line as type 0 with from / to filled in: an E_DRAWING_TOOL only comes from our own tool
            const BARPOINT& a = ev->v.drawtool.where.line.from; const BARPOINT& b = ev->v.drawtool.where.line.to;
            if (okPt(a) && okPt(b) && a.iBarNumber != b.iBarNumber) {
                bpt::Tool t; t.t1 = S->T[(size_t)a.iBarNumber]; t.t2 = S->T[(size_t)b.iBarNumber]; t.p1 = snap(a.price); t.p2 = snap(b.price); anchor(t);
                if (std::fabs(t.p2 - t.p1) >= S->tick * 2) {
                    ovDrop(*S); bpt::addTool(S->tools, t, (long long)std::max(60, S->spb));   // (1.0.3)
                    if (S->spb >= 10800) bpt::oneOnly(S->tools);   // (1.2.1) 3-hour+: a new drawing replaces the old one
                    S->cache.clear(); save(*S); profiles(*S); invalidateChart(false); }
            }
            return RTX_OK;
        }
        // 2. (1.1.0) a handle moved: IRT's drag event (press -> release, each with its candle and price; the 07:45 ES log showed it). The press
        //    must be on a handle of the last draw; point 1 / point 2 go to the release candle and price, the middle handle moves both.
        if (ev->type == E_DRAG_DROP) {
            const BARPOINT& a = ev->v.drawtool.where.line.from; const BARPOINT& b = ev->v.drawtool.where.line.to;
            int x = 0, y = 0; if (!okPt(a) || !okPt(b) || !pixOf(*S, a.iBarNumber, a.price, x, y)) return RTX_FAIL;
            const bpt::Grab g = bpt::hit(S->hand, x, y); if (g.k < 0 || g.k >= (int)S->tools.size()) return RTX_FAIL;   // not ours: IRT keeps it
            logEvent(*S, ev, x, y, "drag");
            const bpt::Tool o = S->tools[(size_t)g.k]; const int i1 = bpt::barAtOrBefore(S->T, o.t1), i2 = bpt::barAtOrBefore(S->T, o.t2);
            bpt::Tool t = bpt::dragged(o, g.w, S->T, i1, i2, a.iBarNumber, a.price, b.iBarNumber, b.price, S->tick); anchor(t);
            if (t.t1 != t.t2 && std::fabs(t.p2 - t.p1) >= S->tick * 2) { ovDrop(*S); S->tools[(size_t)g.k] = t; S->cache.clear(); save(*S); profiles(*S); invalidateChart(false); }
            return RTX_OK;
        }
        // (1.6.0) near a point, no button: its profile goes to the tool's own window, which takes the press; away from it: back to IRT's picture
        if ((ev->type == E_MOUSE_MOVE || ev->type == E_MOUSE_HOVER) && !S->drag) {
            const int k = ovNear(*S, ev->v.mouse.h, ev->v.mouse.v, NEAR_IN);
            if (k >= 0 && !bptLeftDown()) { if (k != S->hov) hover(*S, k); } else if (k < 0 && S->hov >= 0) unhover(*S);
            ovWatch(*S); return RTX_FAIL;   // IRT's too
        }
        // 3. a press on a handle: Shift = delete the tool; else (1.2.2) GRAB it - IRT sends no drag of its own (one E_DRAG_DROP in the whole
        //    log, 07:45), so the move is ours: the handle follows the mouse (E_MOUSE_MOVE) and lands where the button goes up (E_MOUSE_UP)
        if (ev->type == E_MOUSE_CLICK) {
            const BARPOINT& p = ev->v.drawtool.where.point;
            int x = 0, y = 0; if (!okPt(p) || !pixOf(*S, p.iBarNumber, p.price, x, y)) return RTX_FAIL;
            bpt::Grab g = bpt::hit(S->hand, x, y);
            if (g.k < 0 && S->offOk) { int sx = 0, sy = 0; if (pc::cursorPos(sx, sy)) { const int cx = sx - S->offX, cy = sy - S->offY; if (std::abs(cx - x) <= 12 + (S->xs.size() > 1 ? std::abs(S->xs[1] - S->xs[0]) : 0) && std::abs(cy - y) <= 12) g = bpt::hit(S->hand, cx, cy); } }   // (1.5.0) IRT gives the candle, not the pixel: on wide candles the middle handle can sit between two
            if (g.k < 0 || g.k >= (int)S->tools.size()) return RTX_FAIL;
            if (bptShift() || ev->v.drawtool.shift) {
                logEvent(*S, ev, x, y, "delete"); endDrag(*S, false, false);
                ovDrop(*S); S->tools.erase(S->tools.begin() + g.k); S->cache.clear(); save(*S); invalidateChart(false); return RTX_OK; }
            if (ev->v.drawtool.sFlags & BPT_RIGHT) return RTX_OK;   // (1.5.0) the right button never grabs
            logEvent(*S, ev, x, y, "grab");
            S->drag = true; S->dk = g.k; S->dw = g.w; S->dBar0 = p.iBarNumber; S->dPx0 = p.price; S->dOrig = S->tools[(size_t)g.k];
            S->dI1 = bpt::barAtOrBefore(S->T, S->dOrig.t1); S->dI2 = bpt::barAtOrBefore(S->T, S->dOrig.t2);
            {   int sx = 0, sy = 0; const int slack = 12 + (S->xs.size() > 1 ? std::abs(S->xs[1] - S->xs[0]) : 0);   // (1.5.0) no move seen yet, or the chart window moved since: the pressed point gives the offset
                if (pc::cursorPos(sx, sy) && (!S->offOk || std::abs(sx - S->offX - x) > slack || std::abs(sy - S->offY - y) > slack)) { S->offX = sx - x; S->offY = sy - y; S->offOk = true; } }
            dragStart(*S); if (S->hov != g.k) hover(*S, g.k); S->own = false;   // (1.6.0) IRT had the press (no move came before it): the moves are IRT's, the picture is ours
            return RTX_OK;   // ours: IRT does not pan the chart for it
        }
        // 4. (1.2.2) while a handle is held: follow the mouse; let go: the tool lands there (saved, profile rebuilt)
        if ((ev->type == E_MOUSE_MOVE || ev->type == E_MOUSE_UP) && S->drag) {
            // (1.2.3, 2026-12-09 10:12 CT Rassul "i cannot move the block profile especially left and right": the 10:11 ES log shows IRT's mouse-up
            //  keeps the PRESS candle (bar 21 for drops at x 84 / 112 / 162 / 182) while the price follows - the candle now comes from the
            //  mouse x against the candles of the last draw; IRT's bar only when the x map is missing)
            long bar = barAtX(*S, (int)ev->v.mouse.h); if (bar < 0) bar = ev->v.mouse.bar;
            const double px = (double)ev->v.mouse.price;   // the price follows the mouse correctly (log)
            if (S->dk < 0 || S->dk >= (int)S->tools.size()) { S->drag = false; return RTX_FAIL; }
            if (ev->type == E_MOUSE_MOVE) { ++S->nMove; if (moveTo(*S, ev->v.mouse.h, ev->v.mouse.v, true)) { ovRender(*S); invalidateChart(false); } return RTX_OK; }   // (1.5.0) the profile with it, not only the point
            if (bar >= 0 && bar < n && std::isfinite(px) && px > 0) {
                bpt::Tool t = bpt::dragged(S->dOrig, S->dw, S->T, S->dI1, S->dI2, S->dBar0, S->dPx0, (int)bar, px, S->tick); anchor(t);
                if (t.t1 != t.t2 && std::fabs(t.p2 - t.p1) >= S->tick * 2) S->tools[(size_t)S->dk] = t; }
            if (ev->type == E_MOUSE_UP) { { char u[160]; std::snprintf(u, sizeof u, "drop (moves %ld timer %ld draws %ld rebuilt %ld, longest %.1f ms)", S->nMove, S->nTimer, S->nDraw, S->nBuild, S->msBuild); logEvent(*S, ev, ev->v.mouse.h, ev->v.mouse.v, u); }
                if (S->spb >= 10800) { const bpt::Tool keep = S->tools[(size_t)S->dk]; S->tools.assign(1, keep); }   // 3-hour+: the one tool
                S->cache.clear(); endDrag(*S, true, false); profiles(*S); if (S->hov >= (int)S->tools.size()) S->hov = S->tools.empty() ? -1 : 0; ovRender(*S); }
            invalidateChart(false); return RTX_OK;
        }
    } catch (...) {}
    return RTX_FAIL;
}

int BlockProfile::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    BPState* S = slot_.get(this, false);
    if (!S || !S->keyed || S->T.size() < 3) return RTX_OK;   // draw never reads bars
    try {
        if (S->drag && !S->own && !bptLeftDown()) endDrag(*S, true, false);   // (1.0.1) no invalidate from inside draw
        ++S->drawN; ovSane(*S); if (S->wantUnhover && !S->drag) { S->wantUnhover = false; S->hov = -1; S->ovClose = S->win.on; S->ovDraw = S->drawN - 1; S->ovCloseMs = bptMs(); }   // (1.6.0) this draw shows it again
        if (S->drag) ++S->nDraw;
        const long n = getBarCount(); if (n < 3) return RTX_OK;
        int vs = 0, ve = (int)n - 1; if (getVisibleBars(&vs, &ve) != RTX_OK) { vs = 0; ve = (int)n - 1; }
        RCT pane; pane.getPaneRect(false);
        S->cur.pane.l = pane.left; S->cur.pane.t = pane.top; S->cur.pane.r = pane.right; S->cur.pane.b = pane.bottom;
        swc::View v; v.l = pane.left; v.t = pane.top; v.r = pane.right; v.b = pane.bottom;
        v.first = vs; v.last = ve; v.bw = std::max(1, (int)getPixelsPerBar());
        v.htf = S->spb >= 10800;   // (1.2.0) Rassul "i only wnat the ratio on htf": compact boxes (ratio only), P price only
        v.X = [](int j) { PNT p; p.set(j, 0.0f, kBarCenter); return (double)p.h; };
        v.Y = [this](double px) { return (double)getVerticalDrawPosition((float)px); };
        FONT fb; fb.id = HELVETICA; fb.size = 10; fb.style = BOLD; FONT fp = fb; fp.style = PLAIN;
        v.textW = [this, &fb](const std::string& s) { setFont(fb); return (int)getTextWidth(s.c_str(), -1); };
        v.textH = 14;
        { PNT p; p.set((int)n - 1, 0.0f, kBarCenter); v.lastX = std::min((int)pane.right, (int)p.h + v.bw / 2 + 1); }
        // the screen mapping the mouse uses: the visible candles' x, two prices' y
        S->first = vs; S->xs.clear(); for (int j = vs; j <= ve && j < (int)n; ++j) S->xs.push_back((int)std::lround(v.X(j)));
        { const double c = S->D.B.empty() ? 0 : S->D.B.back().c; S->q0 = c; S->q1 = c + 200 * S->tick; S->y0 = v.Y(S->q0); S->y1 = v.Y(S->q1); S->ymap = S->y1 != S->y0 && c > 0; }
        const int L = pane.left, T = pane.top, R = pane.right, Bt = pane.bottom;
        if (S->drag && !S->own) follow(*S, false);   // (1.5.0) this redraw shows the point under the mouse now
        S->hand.assign(S->tools.size(), bpt::Hand());
        try { lpStep(*S); } catch (...) {}   // (1.3.0) a quiet chart: from draw too
        std::vector<swc::Prim> placed;   // (1.3.0) every profile's texts and POC lines: the LPoc labels keep clear of them
        int xl = -32000; if (S->spb == 180) for (const char* k : { "LRA_OPC_", "LRA_OWC_" }) { std::string q; bb::Rect o; if (bb::bbGet(bb::key(k, S->sym, S->spb, S->chart), q) && !q.empty() && bb::decBanner(q, -1, o) && o.r > o.l && o.b > o.t && o.l <= std::max(xl, L) + 40) xl = std::max(xl, o.r + 1); }   // right of the Options Profile's columns
        const int xr = ve < (int)n - 1 ? std::min(R, (int)std::lround(v.X(ve)) + v.bw / 2 + 1) : R;   // (1.4.1 review) scrolled back: up to the last candle on the screen, as Price Wave
        S->vw.l = L; S->vw.t = T; S->vw.r = R; S->vw.b = Bt; S->vw.first = vs; S->vw.last = ve; S->vw.bw = v.bw; S->vw.lastX = v.lastX; S->vw.xl = xl; S->vw.xr = xr; S->vw.htf = v.htf; S->vw.ok = true; S->bg = (unsigned)getBackgroundColor();   // (1.6.0) for the tool's own window
        if (S->fontPx <= 0 && S->win.on) { setFont(fb); const std::string s = "0123456789% POC 3610.25 x"; const int w0 = (int)getTextWidth(s.c_str(), -1); int bd = 1 << 30; for (int px = 9; px <= 26; ++px) { const int d = std::abs(S->win.textW(s, px) - w0); if (d < bd) { bd = d; S->fontPx = px; } } }   // its letters as wide as IRT's
        const auto paint = [&](const std::vector<swc::Prim>& P) {
                for (swc::Prim p : P) {
                    if (p.k == 2 && !p.thin && p.y0 == p.y1 && !swc::clipX(p, xl, 32000)) continue; if (p.k == 1 && p.x0 < xl && (p.s.find("POC") != std::string::npos || p.s.find("Poc") != std::string::npos)) continue;   // the POC / LPoc lines and labels: never under those columns
                    if (xr < R && (p.k == 2 ? !swc::clipX(p, -32000, xr) : std::min(p.x0, p.x1) >= xr || (p.k == 1 && std::max(p.x0, p.x1) > xr))) continue;
                    if (p.k == 0) { const int x0 = std::max(L, std::min(p.x0, p.x1)), x1 = std::min(R, std::max(p.x0, p.x1)), y0 = std::max(T, std::min(p.y0, p.y1)), y1 = std::min(Bt, std::max(p.y0, p.y1));
                        if (x1 < x0 || y1 < y0) continue; setPen((COLOR)p.col, 1, P_SOLID);
                        RCT r; r.set(bptC(x0), bptC(y0), bptC(x1 + 1), bptC(y1 + 1)); r.draw(0, (COLOR)p.col, (COLOR)p.col, DRAW_OPAQUE, PAT_SOLID); }
                    else if (p.k == 2) { setPen((COLOR)p.col, p.thin ? 1 : 2, p.dash ? P_DASH : P_SOLID);
                        PNT a; a.h = bptC(p.x0); a.v = bptC(p.y0); a.setDrawPosition(); PNT b; b.h = bptC(p.x1); b.v = bptC(p.y1); b.drawLineTo(); }
                    else if (p.k == 1) { if (p.y0 < T || p.y1 > Bt || p.x0 < L || p.x1 > R) continue; setFont(p.plain ? fp : fb); setTextColor((COLOR)p.col);
                        RCT r; r.set(bptC(p.x0), bptC(p.y0), bptC(p.x1 + 1), bptC(p.y1)); r.drawText(p.s.c_str(), p.ctr, false); } } 
        };
        for (size_t k = 0; k < S->tools.size(); ++k) { const bpt::Tool& t = S->tools[k];
            if (!t.sym.empty() && !S->sym.empty() && t.sym != S->sym) continue;   // (1.1.0) another contract, not placeable here
            const int i1 = bpt::barAtOrBefore(S->T, t.t1), i2 = bpt::barAtOrBefore(S->T, t.t2); if (i1 < 0 || i2 < 0) continue;
            if (k < S->cache.size() && S->cache[k].failed && bpt::sameTool(S->cache[k].t, t)) {   // (1.1.0) volume at price not loaded yet: a grey tag, no boxes
                const int tx = (int)std::lround(v.X(std::min(i1, i2))), ty = (int)std::lround(v.Y(std::max(t.p1, t.p2))) - 16;
                if (tx > L && tx + 60 < R && ty > T && ty + 14 < Bt) { setFont(fp); setTextColor((COLOR)0x009CA3AF); RCT r; r.set(bptC(tx), bptC(ty), bptC(tx + 60), bptC(ty + 14)); r.drawText("no VAP", false, false); } }
            if (k < S->cache.size() && S->cache[k].P.ok && (bpt::sameTool(S->cache[k].t, t) || (S->drag && (int)k == S->dk))) {   // (1.5.0) held and its candles still loading: the last one stays
                const std::vector<swc::Prim> P = swc::wavePocLayout(S->cache[k].P, v, S->tick);
                if (!((int)k == S->hov && S->win.on)) paint(P); placed.insert(placed.end(), P.begin(), P.end()); }
            // the tool's line and its three handles (white): point 1, point 2, the middle
            const bool ours = (int)k == S->hov && S->win.on;   // (1.6.0) shown by the tool's own window
            const int ax = (int)std::lround(v.X(i1)), ay = (int)std::lround(v.Y(t.p1)), bx = (int)std::lround(v.X(i2)), by = (int)std::lround(v.Y(t.p2));
            auto in = [&](int x, int y) { return x >= L && x <= R && y >= T && y <= Bt; };   // (1.0.1 review) never paint over another pane
            if (!in(ax, ay) && !in(bx, by)) continue;
            if (!ours) { setPen((COLOR)0x00E5E7EB, 1, P_DASH); { PNT a; a.h = bptC(ax); a.v = bptC(ay); a.setDrawPosition(); PNT b; b.h = bptC(bx); b.v = bptC(by); b.drawLineTo(); }
            auto box = [&](int x, int y, int r) { setPen((COLOR)0x00000000, 1, P_SOLID); RCT q; q.set(bptC(x - r), bptC(y - r), bptC(x + r + 1), bptC(y + r + 1)); q.draw(0, (COLOR)0x00000000, (COLOR)0x00FFFFFF, DRAW_OPAQUE, PAT_SOLID); };
            if (in(ax, ay)) box(ax, ay, 4); if (in(bx, by)) box(bx, by, 4); if (in((ax + bx) / 2, (ay + by) / 2)) box((ax + bx) / 2, (ay + by) / 2, 3); }
            bpt::Hand& hd = S->hand[k]; hd.ok = true; hd.a.x = ax; hd.a.y = ay; hd.b.x = bx; hd.b.y = by; hd.m.x = (ax + bx) / 2; hd.m.y = (ay + by) / 2; }
        // (1.3.0) the LPoc lines, over the profiles
        S->othersPlaced = placed; const int skip = S->win.on ? S->hov : -1;   // (1.6.0)
        swc::WpList LL; for (size_t k = S->tools.size(); k-- > 0;) if ((int)k != skip && k < S->cache.size() && S->cache[k].P.ok && S->cache[k].P.lpPx > 0 && bpt::sameTool(S->cache[k].t, S->tools[k])) LL.push_back(&S->cache[k].P);
        if (!LL.empty()) { const std::vector<swc::Prim> Lq = swc::lpocLayoutAll(LL, v, S->tick, placed); paint(Lq); placed.insert(placed.end(), Lq.begin(), Lq.end()); }
        LL.clear(); for (size_t k = S->tools.size(); k-- > 0;) if ((int)k != skip && k < S->cache.size() && S->cache[k].P.ok && (S->cache[k].P.tg[0].px > 0 || S->cache[k].P.tg[1].px > 0) && bpt::sameTool(S->cache[k].t, S->tools[k])) LL.push_back(&S->cache[k].P);
        if (!LL.empty()) paint(swc::tgtLayoutAll(LL, v, S->tick, placed, xl));   // (1.4.0) the targets
        S->lastDrawMs = bptMs(); if (S->win.on && S->hov >= 0) ovRender(*S);   // (1.6.0) the chart moved or a new reading: its picture with it
    } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    BlockProfile* p = new BlockProfile();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE | VAP_REQUIRED | TRACK_MOUSE | DRAWING_TOOL);
    p->setDescription("LRA Block Profile - a drawing tool: drag from point 1 to point 2; 12 boxes of the volume traded between the two prices, green / red at 1.5x+ the average box, cyan at a 1.9x+ jump, P with its line, and on a 3-minute chart the LPoc (the most big orders resting past the 50%) with its purple line and the targets T1 / T2 (the most big orders resting past point 2, up to 1.27 and 1.68 of the move) in blue. Drag a handle to move a point, Shift+click a handle to delete. Add once to the price pane.");
    p->setVersion("1.6.3");   // = BPT_VERSION = bpt::VERSION (gex-build reads this literal)
    return p;
}
