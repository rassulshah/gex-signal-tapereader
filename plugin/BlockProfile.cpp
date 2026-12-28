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
#endif
#if defined(_WIN32)
#define BPT_SEP "\\"
#else
#define BPT_SEP "/"
#endif

#define BPT_VERSION "1.5.0"   // (1.5.0, Rassul 2026-12-28 16:46 CT "the block profile waits for you to release the mouse button when adjusting it instead of changing as you select and start moving the point ... it should work like the manual profile that irt has and adjust and give the new display as i am dragging"): while a handle is held the boxes and the POC are rebuilt at every candle / tick the mouse reaches (IRT's mouse moves, a 30 ms timer and every redraw, whichever comes)
// was #define BPT_VERSION "1.4.2"   // (1.4.2, Rassul 2026-12-26 20:31 CT) SweepCobLogic 2.31.0: an LPoc whose orders were pulled keeps its line up to that candle, none comes after price passed the origin; (1.4.1, the review Rassul asked for 2026-12-26 16:23 CT) lines and labels end at the last candle on the screen when scrolled back, and start right of the Options Profile's columns
// was #define BPT_VERSION "1.4.0"   // (1.4.0) (Rassul 2026-12-26 14:52 CT "now lets also add the target liquidity also", 14:59 "two target liquidity 1 should be nearby and the other shoudl be up to 1.68", 15:02 "make the tgt liquidity blue and on the left , where the lie nsarts it can say T1  and for the second trarget it can say T2"): each drawn profile's target lines T1 / T2 too
// was #define BPT_VERSION "1.3.0"   // (1.3.0, Rassul 2026-12-26 13:29 CT "i also want you to update the block profile tool  to also show the lpoc as well") on a 3-minute chart each drawn profile's LPoc line, purple: the price with the most big orders resting, past the 50% up to point 1; it ends at the first candle that reaches it, as the POC line
// was #define BPT_VERSION "1.2.3"   // (1.2.3, 2026-12-09 10:12 CT: the dragged handle takes the candle under the mouse x - IRT keeps the press candle on mouse-up)
// was BPT_VERSION "1.2.2"   // (1.2.2, 19:16 CT Rassul "can you select and modify an endpoint .. im trying to modify but i cant": IRT sends no drag event, so a press on a handle grabs it, it follows the mouse and lands on the release); (1.2.1) (1.2.1, 19:05 CT) 3-hour+: only the latest drawing is kept (bpt::oneOnly); (1.2.0) (1.2.0, 2026-12-08 17:08 CT) an overlapping new drawing replaces the old one (bpt::overlaps); on a 3-hour+ chart the boxes show the ratio only, P the price only, and P's line has no 1-hour cap (swc View.htf / Engine.htfMode); (1.1.4, 2026-12-08 12:45 CT) P from the first highlighted box from the origin (SweepCobLogic 1.71.0 wavePocPick); (1.0.2, 06:36 CT Rassul "i drew it here but its not being displayed": IRT sends the drawn line as type 0) = bpt::VERSION = the setVersion literal (1.0.1, 2026-12-08 06:10 CT review "double check its design, do code review and check for memory leaks, errors")
#define BPT_NAME "BlockProfile"
#define BPT_RIGHT 2   // the SDK's kRightClick (E_MOUSE_CLICK flags)
static const int DRAG_MS = 30;         // (1.5.0) while a handle is held: the mouse is looked at this often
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
    void clear() { BPState* S = slot_.get(this, false); if (S) dragTimer(*S, false); if (S && !S->lwKey.empty()) { try { bb::bbSet(S->lwKey, std::string()); } catch (...) {} S->lwKey.clear(); } slot_.release(this); }   // (1.3.0) its list goes with it
    void pump();
    bool identify(BPState& S);
    void feed(BPState& S);
    void load(BPState& S, bool force);
    void save(BPState& S);
    void profiles(BPState& S, bool canRead = true);   // (1.5.0) canRead = false: from the timer / draw - only candles whose volume is already in the cache
    bool readVap(BPState& S, RTARRAYP& vap, int j, std::vector<std::pair<double, double> >& one);
    void dragStart(BPState& S); void dragTimer(BPState& S, bool on); bool follow(BPState& S, bool canRead); bool moveTo(BPState& S, int h, int v, bool canRead);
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
    std::string txt; if (st < 0 || !bptRead(S.path, txt)) { if (force) S.tools.clear(); return; }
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
    for (size_t k = 0; k < S.cache.size(); ++k) { swc::WavePoc& P = S.cache[k].P; swc::WavePoc& q = Q[k]; if (q.te <= 0) { P.lpPx = P.tg[0].px = P.tg[1].px = 0; continue; } swc::waveLp(S.D, q, M, atr); P.lpPx = q.lpPx; P.lpLots = q.lpLots; P.lpEnd = q.lpEnd; P.lpWhy = q.lpWhy; }
    for (int g = 0; g < 2; ++g) { if (!bb::bbGet(bb::key(g ? "LRA_LT2_" : "LRA_LT1_", S.sym, S.spb, S.chart), v)) v.clear(); if (!swc::decLw(v, ms, 86400000LL, M, why)) M.clear();   // (1.4.0) T1, T2
        for (size_t k = 0; k < S.cache.size(); ++k) if (Q[k].te > 0) { swc::waveTg(S.D, Q[k], M, atr, g); S.cache[k].P.tg[g] = Q[k].tg[g]; } }
}

void BlockProfile::pump() {
    BPState* S = slot_.get(this, true); if (!S) return;
    if (!identify(*S)) return;
    feed(*S); load(*S, false);
    if (S->drag && !bptLeftDown()) endDrag(*S, true);   // the button went up where IRT sent us nothing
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
    if (!S.drag) return; S.drag = false; dragTimer(S, false); S.liveT = 0; S.liveVap.clear(); S.lwMs = -100000;   // (1.5.0) the final LPoc / T1 / T2 at once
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
    dragTimer(S, true);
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
        if (!S.drag) { dragTimer(S, false); return RTX_OK; }
        if (!bptLeftDown()) { invalidateChart(false); return RTX_OK; }   // let go: IRT's mouse-up, else the next calc / draw, lands it
        const bool m = follow(S, false); const long long ms = bptMs();
        if (m || (S.movedMs > 0 && ms - S.movedMs > DRAG_LP_MS && ms - S.lwMs > DRAG_LP_MS && ms - S.movedMs < 5000)) { invalidateChart(false); }   // resting: the LPoc / T1 / T2 come with the draw
    } catch (...) {}
    return RTX_OK;
}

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
                    bpt::addTool(S->tools, t, (long long)std::max(60, S->spb));   // (1.0.3)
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
            if (t.t1 != t.t2 && std::fabs(t.p2 - t.p1) >= S->tick * 2) { S->tools[(size_t)g.k] = t; S->cache.clear(); save(*S); profiles(*S); invalidateChart(false); }
            return RTX_OK;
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
                S->tools.erase(S->tools.begin() + g.k); S->cache.clear(); save(*S); invalidateChart(false); return RTX_OK; }
            if (ev->v.drawtool.sFlags & BPT_RIGHT) return RTX_OK;   // (1.5.0) the right button never grabs
            logEvent(*S, ev, x, y, "grab");
            S->drag = true; S->dk = g.k; S->dw = g.w; S->dBar0 = p.iBarNumber; S->dPx0 = p.price; S->dOrig = S->tools[(size_t)g.k];
            S->dI1 = bpt::barAtOrBefore(S->T, S->dOrig.t1); S->dI2 = bpt::barAtOrBefore(S->T, S->dOrig.t2);
            {   int sx = 0, sy = 0; const int slack = 12 + (S->xs.size() > 1 ? std::abs(S->xs[1] - S->xs[0]) : 0);   // (1.5.0) no move seen yet, or the chart window moved since: the pressed point gives the offset
                if (pc::cursorPos(sx, sy) && (!S->offOk || std::abs(sx - S->offX - x) > slack || std::abs(sy - S->offY - y) > slack)) { S->offX = sx - x; S->offY = sy - y; S->offOk = true; } }
            dragStart(*S);
            return RTX_OK;   // ours: IRT does not pan the chart for it
        }
        // 4. (1.2.2) while a handle is held: follow the mouse; let go: the tool lands there (saved, profile rebuilt)
        if ((ev->type == E_MOUSE_MOVE || ev->type == E_MOUSE_UP) && S->drag) {
            // (1.2.3, 2026-12-09 10:12 CT Rassul "i cannot move the block profile especially left and right": the 10:11 ES log shows IRT's mouse-up
            //  keeps the PRESS candle (bar 21 for drops at x 84 / 112 / 162 / 182) while the price follows - the candle now comes from the
            //  mouse x against the candles of the last draw; IRT's bar only when the x map is missing)
            long bar = barAtX(*S, (int)ev->v.mouse.h); if (bar < 0) bar = ev->v.mouse.bar;
            const double px = (double)ev->v.mouse.price;   // the price follows the mouse correctly (log)
            if (S->dk < 0 || S->dk >= (int)S->tools.size()) { S->drag = false; dragTimer(*S, false); return RTX_FAIL; }
            if (ev->type == E_MOUSE_MOVE) { ++S->nMove; if (moveTo(*S, ev->v.mouse.h, ev->v.mouse.v, true)) invalidateChart(false); return RTX_OK; }   // (1.5.0) the profile with it, not only the point
            if (bar >= 0 && bar < n && std::isfinite(px) && px > 0) {
                bpt::Tool t = bpt::dragged(S->dOrig, S->dw, S->T, S->dI1, S->dI2, S->dBar0, S->dPx0, (int)bar, px, S->tick); anchor(t);
                if (t.t1 != t.t2 && std::fabs(t.p2 - t.p1) >= S->tick * 2) S->tools[(size_t)S->dk] = t; }
            if (ev->type == E_MOUSE_UP) { { char u[160]; std::snprintf(u, sizeof u, "drop (moves %ld timer %ld draws %ld rebuilt %ld, longest %.1f ms)", S->nMove, S->nTimer, S->nDraw, S->nBuild, S->msBuild); logEvent(*S, ev, ev->v.mouse.h, ev->v.mouse.v, u); }
                if (S->spb >= 10800) { const bpt::Tool keep = S->tools[(size_t)S->dk]; S->tools.assign(1, keep); }   // 3-hour+: the one tool
                S->cache.clear(); endDrag(*S, true, false); profiles(*S); }
            invalidateChart(false); return RTX_OK;
        }
    } catch (...) {}
    return RTX_FAIL;
}

int BlockProfile::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    BPState* S = slot_.get(this, false);
    if (!S || !S->keyed || S->T.size() < 3) return RTX_OK;   // draw never reads bars
    try {
        if (S->drag && !bptLeftDown()) endDrag(*S, true, false);   // (1.0.1) no invalidate from inside draw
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
        if (S->drag) follow(*S, false);   // (1.5.0) this redraw shows the point under the mouse now
        S->hand.assign(S->tools.size(), bpt::Hand());
        try { lpStep(*S); } catch (...) {}   // (1.3.0) a quiet chart: from draw too
        std::vector<swc::Prim> placed;   // (1.3.0) every profile's texts and POC lines: the LPoc labels keep clear of them
        int xl = -32000; if (S->spb == 180) for (const char* k : { "LRA_OPC_", "LRA_OWC_" }) { std::string q; bb::Rect o; if (bb::bbGet(bb::key(k, S->sym, S->spb, S->chart), q) && !q.empty() && bb::decBanner(q, -1, o) && o.r > o.l && o.b > o.t && o.l <= std::max(xl, L) + 40) xl = std::max(xl, o.r + 1); }   // right of the Options Profile's columns
        const int xr = ve < (int)n - 1 ? std::min(R, (int)std::lround(v.X(ve)) + v.bw / 2 + 1) : R;   // (1.4.1 review) scrolled back: up to the last candle on the screen, as Price Wave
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
                paint(P); placed.insert(placed.end(), P.begin(), P.end()); }
            // the tool's line and its three handles (white): point 1, point 2, the middle
            const int ax = (int)std::lround(v.X(i1)), ay = (int)std::lround(v.Y(t.p1)), bx = (int)std::lround(v.X(i2)), by = (int)std::lround(v.Y(t.p2));
            auto in = [&](int x, int y) { return x >= L && x <= R && y >= T && y <= Bt; };   // (1.0.1 review) never paint over another pane
            if (!in(ax, ay) && !in(bx, by)) continue;
            setPen((COLOR)0x00E5E7EB, 1, P_DASH); { PNT a; a.h = bptC(ax); a.v = bptC(ay); a.setDrawPosition(); PNT b; b.h = bptC(bx); b.v = bptC(by); b.drawLineTo(); }
            auto box = [&](int x, int y, int r) { setPen((COLOR)0x00000000, 1, P_SOLID); RCT q; q.set(bptC(x - r), bptC(y - r), bptC(x + r + 1), bptC(y + r + 1)); q.draw(0, (COLOR)0x00000000, (COLOR)0x00FFFFFF, DRAW_OPAQUE, PAT_SOLID); };
            if (in(ax, ay)) box(ax, ay, 4); if (in(bx, by)) box(bx, by, 4); if (in((ax + bx) / 2, (ay + by) / 2)) box((ax + bx) / 2, (ay + by) / 2, 3);
            bpt::Hand& hd = S->hand[k]; hd.ok = true; hd.a.x = ax; hd.a.y = ay; hd.b.x = bx; hd.b.y = by; hd.m.x = (ax + bx) / 2; hd.m.y = (ay + by) / 2; }
        // (1.3.0) the LPoc lines, over the profiles
        swc::WpList LL; for (size_t k = S->tools.size(); k-- > 0;) if (k < S->cache.size() && S->cache[k].P.ok && S->cache[k].P.lpPx > 0 && bpt::sameTool(S->cache[k].t, S->tools[k])) LL.push_back(&S->cache[k].P);
        if (!LL.empty()) { const std::vector<swc::Prim> Lq = swc::lpocLayoutAll(LL, v, S->tick, placed); paint(Lq); placed.insert(placed.end(), Lq.begin(), Lq.end()); }
        LL.clear(); for (size_t k = S->tools.size(); k-- > 0;) if (k < S->cache.size() && S->cache[k].P.ok && (S->cache[k].P.tg[0].px > 0 || S->cache[k].P.tg[1].px > 0) && bpt::sameTool(S->cache[k].t, S->tools[k])) LL.push_back(&S->cache[k].P);
        if (!LL.empty()) paint(swc::tgtLayoutAll(LL, v, S->tick, placed, xl));   // (1.4.0) the targets
    } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    BlockProfile* p = new BlockProfile();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE | VAP_REQUIRED | TRACK_MOUSE | DRAWING_TOOL);
    p->setDescription("LRA Block Profile - a drawing tool: drag from point 1 to point 2; 12 boxes of the volume traded between the two prices, green / red at 1.5x+ the average box, cyan at a 1.9x+ jump, P with its line, and on a 3-minute chart the LPoc (the most big orders resting past the 50%) with its purple line and the targets T1 / T2 (the most big orders resting past point 2, up to 1.27 and 1.68 of the move) in blue. Drag a handle to move a point, Shift+click a handle to delete. Add once to the price pane.");
    p->setVersion("1.5.0");   // = BPT_VERSION = bpt::VERSION (gex-build reads this literal)
    return p;
}
