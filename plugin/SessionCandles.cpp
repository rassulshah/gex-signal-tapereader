/********************************************************************************
 *  SessionCandles.cpp  --  Investor/RT RTX extension  lsSessionCandles  "Session Candles"  1.7.0  (2026-12-27)
 *  gex-build reads the version from this line:  p->setVersion("2.0.0")
 *
 *  2.0.0 (Rassul 2026-12-28 13:25 CT "how is the bar still red on the session .. something is off"): the Day candle is drawn on to 4:00 PM CT on every
 *  market (it stopped at the end of the day session: copper 12:00); 13:29 "dont show the poc and other levels for the current session until it ends":
 *  the running Day's DPoc / LPoc come when its candle has ended.
 *  1.9.0 (Rassul 2026-12-28 11:42 CT "lets simplify the session charts, remove the liquidity targets", 12:00 "yes"): no Target box at the top, no orange
 *  Target line, no lots at the session highs / lows; the candles use the room the box had. The bridge's lines: APoc / LnPoc / DPoc and the LPoc only.
 *  1.7.0 (Rassul 2026-12-27 11:52-12:43 CT, mockup crude_liquidity_amount_on_top.html): THE LIQUIDITY LINES - the big stacks of resting orders near today's
 *  key levels as purple lines across the session's candles, all from the prior day's end, the level's name touching the start and the lots on top of the
 *  line ("ALO", "39"); swept = a white dot on the candle that reached it, pulled = an X, still resting = to the last candle. Worked out by the bridge from the
 *  exchange's orders (analytics\lra\liq_lines.py -> lsFlexLevels\LRA-RestLines-<MKT>.csv, LiqLines.h), so IRT need not be open overnight. While they are drawn
 *  the old liquidity words and zones (1.1.0-1.5.0) are not. The margin code of 1.6.0 is gone.
 *
 *  1.6.0 (Rassul 2026-12-26 12:02 CT "why is there so much black space between the candle and the end of the chart ?", 18:40 "go with empty space"): in a
 *  window with "session" in its name and no column of ours the chart's right margin is set to what is needed: 40 px, or the zones and their words.
 *  Set once each time the need changes, so a margin he changes by hand stays.
 *
 *  1.5.1 (Rassul 2026-12-22 09:17-09:28 CT "on the ssession chart when i hover over a prior session candle the price level is not shown on the other
 *  charts like the ltf", "i should see something like a cross hair or highlight on the 3 min chart ltf"): while the mouse rests in this pane a 500 ms
 *  clock posts its price again (IRT sends no event for a still mouse), so Price Wave 2.15.0's line - which now looks 5 times a second itself -
 *  stays until the mouse leaves.
 *  1.5.0 (Rassul 2026-12-21 18:38 CT "didnt we agree to have tha actual liquidity like the liquidity in the liqudidyt column instead of saying
 *  stops" - his 6E session window said Stops on every level: it is its own 5-min chart and has no Liquidity column; 18:40 "when i move the
 *  mouse on 3m ltf , it shows on the session chart , but not vice versa"; 18:41 "yes", mockup session-candles-1.5.0-mockup.html): the resting
 *  orders come from the Liquidity column of ANY chart of the same symbol when this chart has none (the freshest LRA_LQB_<symbol>_* post on the
 *  banner board, looked up at most every 5 s); a level beyond the book says "beyond book" (grey), no book at all = no label - never "Stops";
 *  the price under the mouse here goes on the banner board, LRA_XHS_<market> = "<steady ms>|<price>", and Price Wave 2.14.0 draws it on the
 *  3-minute / 3-hour / daily chart (the other way round from 1.3.3).
 *  1.4.0 (Rassul 2026-12-19 18:38 / 19:32 / 21:19 CT "just use target", 17:46 / 21:20 "liquidity labels - yes"): the read is one Target line - the nearest
 *  level with stops in the direction of Price Wave's hourly colour (LRA_ALN1_<MKT>), its distance and liquidity (Above / Below when the hourly is unknown
 *  or flat) - with the line / zone of that level only; each ended session's untaken high / low reads the liquidity beyond it instead of "Stops".
 *  1.3.4 (Rassul 08:12 "the current session shouldn't indicate stops until it ends"; his session candles are in their own chart window): no Stops
 *  on the running session; calc (every tick) redraws this chart when Price Wave posts a new mouse price, so the 1.3.3 line follows the mouse.
 *
 *  1.3.3 (Rassul 2026-12-18 06:40 "i dont see the horizontal line showing me the price on the session chart"): IRT still does not draw its linked
 *  price line in this pane (1.3.2 did not change that). Price Wave 2.7.3 posts the price under the mouse on its price chart (LRA_XHP_<market>);
 *  this pane draws a line at it with the price on the axis while it is under 1.5 s old.
 *
 *  1.3.2 (Rassul 10:19 "when i put my mouse on the htf 3 hr chart , i see a horizontal price line on the 3hr , but i dont see this on the session
 *  charts", 10:20 "go !"): INSTRUMENT_SCALE - the pane is on the instrument's price scale, so IRT treats it as a price pane (its linked price line
 *  from another chart of the market, its own crosshair and price tag). scale() / setMinMaxDrawPrice stay (used if IRT still asks).
 *  1.3.1 (Rassul 09:08 "the chart doesn't respond to the x axis, you only implemented the y axis", -> "it should be like it is for the price chart",
 *  09:11 "i dont see the current price on the y axis , i cannot put the chart highlighter on the current session candle"; mockup
 *  session-candles-time-axis): each session candle spans its own candles on IRT's time axis (getVisibleBars + PNT::set of its first / last candle
 *  in view), so zoom, scroll and IRT's highlighter work as on the price chart; the axis fits the candles in view; texts by priority, none over
 *  another text or a candle (zoomed out the dates go first); the zones in the chart's right margin (130 px needed); DRAW_IN_SCALE moved to
 *  setExtendedFlags (1.3.0 set it in setFlags: no price tags in the axis). No visible candles from IRT = the 1.3.0 columns.
 *  1.3.0 (Rassul 07:48 "the candles dont respond to the scale", "i also dont see the chart highlighter and cross hairs", "it needs to act more like
 *  a chart", "there should be price indicated on the axis like on any regular chart", 07:57 "mouse scroll should work like a chart", "I want to see
 *  the levels liquidity above or below the session highs and lows that is in the read", 08:04 "Build"; mockup session-candles-1.3): the candles
 *  are placed by IRT's own price axis (getVerticalDrawPosition; setMinMaxDrawPrice fits its autoscale), so dragging / scrolling the axis moves them;
 *  no price labels of our own; the last price on the axis (the newest candle's colour) with a thin line; a crosshair (a line at the mouse with its
 *  price on the axis, a line down, the candle under it highlighted); the pane shows the sessions up to the chart's last visible candle (scroll
 *  back = older sessions, no read); each read level's liquidity zone right of the newest candle (amber level line, red offers / green bids out to
 *  0.2 ADR, darker = heavier, the biggest wall a bar, past the column's reach outlined; the read's words inside).
 *
 *  1.2.0 (Rassul 2026-12-17 05:16 CT "are you looking for iqudity the way you look for it now for levels liquidity" -> "Column's way + 0.2
 *  ADR"): the liquidity is measured the way the Liquidity column's level rows measure it - each box's big orders over the last hour as
 *  lot-seconds / the average box of its side, the zone's biggest resting box gives the word - over the level's own box and the boxes BEYOND
 *  it out to 0.2 ADR (offers at / above a high, bids at / below a low), plus "filled N (30 min)" / "pulled N (10 min)" by the level
 *  strip's box rule: "DH 7,058.50 · Heavy 120 offers (3.4x)?  ·  filled 60 (30 min)", "DL 6,948.75 · no big bids  ·  pulled 80 (10 min)".
 *  Needs lsLiquidityColumn 1.9.0+ (an older column's post: "old Liquidity column (needs 1.9.0+)" in the status).
 *
 *  1.1.0 (Rassul 21:41 "arent you going to indicate the liquidity around those levels", 21:42 "describe its amount , so i know if its alot or a
 *  little", 21:46 "keep it simple , above below", "ok.. build", 21:47 "are you giving .2 ADR allowance for liquidity so it is not exactly at the
 *  level"): the Above / Below lines end with the big orders resting within 0.2 ADR of the level (offers above, bids below) and how much that is
 *  against the book's usual amount in that width: "LH 26,424.25 · Light 10 offers (1.3x)?", "no big offers", "beyond the book". The orders come
 *  from the Liquidity column on the same chart (lsLiquidityColumn 1.8.0+, LRA_LQB_); without it the lines show the level only.
 *
 *  Rassul 2026-12-16 17:09-18:58 CT (mockup session-candles v16; see SessionCandlesLogic.h for every quote), 20:15 "go", 20:24 "i already said
 *  go": its OWN PANE under a 3-minute chart - one candle per session (Asia 5 PM - 2 AM, London 2 AM - the RTH open, Day the RTH), the last 5
 *  trading days in a row from the left; its letter inside (A / L / D, white; beside a thin body), the name under it and the date under the Day;
 *  above a candle the earlier sessions whose HIGH it went past ("DH>LH", a second one on the line under it: "AH"), below it the LOWS it went
 *  under ("DL<LL"); from the prior day only PDH / PDL; "Stops" over / under a high / low no later session has taken yet. No grid, no lines.
 *  THE COB LEVELS READ at the top centre of the pane (18:37 "create a read that is simple first by indicating which levels still have stops
 *  upto the prior day", 18:38 "how put this on the center top of the chart", 18:57 "keep the read simple to only indicate the level(s) to look
 *  for , for a cob", 20:52 "i had asked for a read to be on the session chart right ?"): "Cob levels Â· ES Â· 4:00 PM", "Above  DH 7,058.50",
 *  "Below  DL 6,948.75" - the nearest level that still has its stops above and below price (the prior day's PDH / PDL and today's finished
 *  sessions' highs / lows); the candles sit under it.
 *  No settings. Never touches orders.
 *  FILE  lsFlexLevels\SessionCandles.status-<MKT>-<spb>.txt   version, sessions with their labels, the read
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
#include "SessionCandlesLogic.h"
#include "LiqLines.h"        // (1.7.0)
#include "MarketKey.h"
#include "HostSlot.h"
#include "BannerBoard.h"     // (1.1.0) the Liquidity column's resting orders (LRA_LQB_)
#include "AlignRead.h"       // (1.4.0) Price Wave's hourly colour (LRA_ALN1_<MKT>) for the Target
#ifndef LSPERF_PLUGIN
  #define LSPERF_PLUGIN "SessionCandles"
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
#define SSN_SEP "\\"
#else
#define SSN_SEP "/"
#endif
#define SSN_NAME "SessionCandles"
#define SSN_CLASS LsSessionCandles
static const int SSN_MAX_BARS = 4000;          // 3-minute: about 9 trading days (5 shown + the look-back)
static const int SSN_MAX_SPB = 1800;           // an intraday chart of 30 minutes or less

static long long ssnMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static std::string ssnFlex() { const char* up = std::getenv("USERPROFILE"); return up && *up ? std::string(up) + SSN_SEP "InvestorRT" SSN_SEP "rtx" SSN_SEP "lsFlexLevels" : std::string(); }
static bool ssnPublish(const std::string& path, const std::string& text) {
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
static short ssnC(int v) { return (short)(v < -32000 ? -32000 : v > 32000 ? 32000 : v); }
#if !defined(_WIN32)
extern char** environ;
#endif
// (1.5.0) the banner board entries (name, value) whose name starts with prefix (the board is this process's environment; at most 64)
static std::vector<std::pair<std::string, std::string> > ssnBoardWith(const std::string& prefix) {
    std::vector<std::pair<std::string, std::string> > out;
#if defined(_WIN32)
    LPCH env = ::GetEnvironmentStringsA(); if (!env) return out;
    for (const char* p = env; *p && out.size() < 64; p += std::strlen(p) + 1) {
        if (std::strncmp(p, prefix.c_str(), prefix.size()) != 0) continue;
        const char* eq = std::strchr(p + 1, '='); if (!eq) continue;
        out.push_back(std::make_pair(std::string(p, (size_t)(eq - p)), std::string(eq + 1))); }
    ::FreeEnvironmentStringsA(env);
#else
    for (char** e = environ; e && *e && out.size() < 64; ++e) { const char* p = *e;
        if (std::strncmp(p, prefix.c_str(), prefix.size()) != 0) continue;
        const char* eq = std::strchr(p + 1, '='); if (!eq) continue;
        out.push_back(std::make_pair(std::string(p, (size_t)(eq - p)), std::string(eq + 1))); }
#endif
    return out; }
// (1.5.0) the market part of the board keys LRA_XHP_ / LRA_XHS_ (the letters and digits of the market code, as 1.3.4)
static std::string ssnMk(const std::string& mkt) { std::string mk; for (const char* c = mkt.c_str(); *c && mk.size() < 12; ++c) if ((*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9')) mk += *c; return mk; }

struct SSNState {
    std::string mkt, sym; int spb = 0; double tick = 0; long long tickKey = 0; bool keyed = false; ssn::Rth rth; bool intraday = false;
    std::vector<ssn::Bar> B; std::vector<RTDATE> raw; int off = 0;   // the closed candles fed (chart index = off + i)
    ssn::Bar form; bool haveForm = false;                            // the forming candle
    std::vector<ssn::Bar> all; std::vector<ssn::Sess> S; ssn::Read R; // closed + forming: the sessions and the read
    size_t calcN = 0; ssn::Bar calcForm; bool calcHad = false; bool fresh = false;
    std::string statusPath, statusBody; long long statusCk = -1; int drawn = 0, shown = 0; std::string place = "not drawn yet";
    int paneH = 300, paneW = 1200;                                   // the pane's size at the last draw (scale() makes no SDK call)
    size_t statusN = 0;                                              // (review L4) the closed candles at the last status write
    ssn::Book book; long long bookMs = -100000; double adr = 0; size_t adrN = (size_t)-1;   // (1.1.0) the Liquidity column's orders, the ADR
    int msH = -1, msV = -1; float msPx = 0; long long msMs = -100000;   // (1.3.0) the mouse in this pane (crosshair), its time
    bool xhOk = false;   // (1.3.3) the price line from Price Wave's chart (LRA_XHP_) drawn on the last draw
    long long xhSeen = -1, xhPollMs = -100000;   // (1.3.4) the last LRA_XHP_ post seen by calc, when calc last looked
    std::string lqbKey, bookSrc = "this chart"; long long lqbScanMs = -100000;   // (1.5.0) another chart's Liquidity column post (its key), where the book came from, the last look-up
    void* msWnd = nullptr; int msDx = 0, msDy = 0, pnL = 0, pnT = 0, pnR = 0, pnB = 0; int xtId = 0; bool xtOn = false, xtTried = false;   // (1.5.1) the window and the screen offset of the last mouse event, the pane; the 500 ms clock
    float xsPx = 0; long long xsMs = -100000;   // (1.5.0) the last mouse price posted for Price Wave (LRA_XHS_)
    bool live = true; int shownS = 0;                                   // (1.3.0) the view ends at the newest candle; the sessions drawn (up to the last visible candle)
    int hrDir = 0;                                                      // (1.4.0) Price Wave's hourly colour at the last read (LRA_ALN1_), 0 = none
    lln::Reader liq; SSNState() { liq.ses = true; } lln::Plan liqPlan; std::string liqWhy = "not read yet"; long long nowT = 0;   // (1.7.0) the liquidity lines: the bridge's file, what is on the pane, why not
    bool timeMode = true; int margin = 0;                               // (1.3.1) the candles on IRT's time axis (false: getVisibleBars failed - the 1.3.0 columns); the right margin in px
};

class SSN_CLASS : public cppExtension {
public:
    SS_SAFE_DIALOG(SSN_CLASS, SSN_NAME)
    SSN_CLASS() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    virtual int scale(int iStartBar, int iEndBar, double* dMin, double* dMax);
    virtual int mouse(RTX_EVENT* e);
    virtual int timer(RTX_EVENT* e);   // (1.5.1)
    static std::map<int, SSNState*>& xsTimers() { static std::map<int, SSNState*> m; return m; }
    void xsStart(SSNState& S); void xsStop(SSNState& S);
    HostSlot<SSNState> slot_;
    void clear();
    void pump();
    void xhPoll();   // (1.3.4) a new mouse price from Price Wave's chart (LRA_XHP_): this chart redraws
    bool identify(SSNState& S);
    void feed(SSNState& S);
    bool compute(SSNState& S);
    void status(SSNState& S, long long now);
    void liquidity(SSNState& S, bool force);
    long long localSec(RTDATE d);
};

void SSN_CLASS::clear() { SSNState* S = slot_.get(this, false); if (S) xsStop(*S); slot_.release(this); }   // (1.5.1) the clock stops before the state goes
int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
int cppExtension::done(void) { static_cast<SSN_CLASS*>(this)->clear(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<SSN_CLASS*>(this)->clear(); return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); SSN_CLASS* me = static_cast<SSN_CLASS*>(this); try { me->pump(); me->xhPoll(); } catch (...) {} return RTX_OK; }

long long SSN_CLASS::localSec(RTDATE d) {          // the chart's local wall clock (Central) in seconds
    struct tm t; std::memset(&t, 0, sizeof t);
    if (!getLocaltime(d, &t) || t.tm_mon < 0 || t.tm_mon > 11 || t.tm_mday < 1 || t.tm_mday > 31) return 0;
    long long y = t.tm_year + 1900; const unsigned m = (unsigned)t.tm_mon + 1, dd = (unsigned)t.tm_mday;
    y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dd - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long long days = era * 146097 + (long long)doe - 719468;
    return days * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
}

bool SSN_CLASS::identify(SSNState& S) {
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); std::string mkt = rs ? rs : "";
    for (char& c : mkt) if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = '_';
    const char* sy = getSymbol(); const std::string sym = sy ? sy : "";
    int spb = getSecondsPerBar(); if (spb < 0) spb = 0;
    double tick = (double)getProperty(SYM_TICKINCR);
    if (!std::isfinite(tick) || !(tick > 0) || tick >= 1000 || mkt.empty() || spb <= 0) return false;
    { const int dec = ssn::decimalsOf(std::round(tick * 1e8) / 1e8); const double p = std::pow(10.0, dec); tick = std::round(tick * p) / p; }   // 0.0099999998 -> 0.01
    if (!(tick > 0)) return false;
    const long long tk = std::llround(tick * 1e9);
    if (!S.keyed || mkt != S.mkt || sym != S.sym || spb != S.spb || tk != S.tickKey) {
        xsStop(S); S = SSNState();   /* (1.5.1 review) the clock stops before its state is wiped (another symbol / bar size), then starts again */ S.mkt = mkt; S.sym = sym; S.spb = spb; S.tick = tick; S.tickKey = tk; S.keyed = true; S.rth = ssn::rthOf(mkt); S.intraday = spb <= SSN_MAX_SPB;
        const std::string d = ssnFlex();
        S.statusPath = d.empty() ? std::string() : d + SSN_SEP SSN_NAME ".status-" + mkey::norm(mkt) + "-" + std::to_string(spb) + ".txt";
    }
    return true;
}

// closed candles in order, each once; a changed history (first stamp moved, fewer candles) = start again; the forming candle kept apart
void SSN_CLASS::feed(SSNState& S) {
    const long n = getBarCount(); if (n < 2) { S.haveForm = false; return; }
    RTARRAYI times(barDateTime); RTARRAY op(barOpen), hi(barHigh), lo(barLow), cl(barClose);
    if ((long)times.count < n || (long)op.count < n || (long)hi.count < n || (long)lo.count < n || (long)cl.count < n) { S.haveForm = false; return; }
    const int closed = (int)n - 1;
    const int fed = (int)S.raw.size();
    if (fed > 0) { const int lastIdx = S.off + fed - 1;
        if (lastIdx >= closed || (RTDATE)times[lastIdx] != S.raw.back() || (RTDATE)times[S.off] != S.raw.front()) { S.B.clear(); S.raw.clear(); S.calcN = 0; } }
    if (S.raw.empty()) S.off = std::max(0, closed - SSN_MAX_BARS);
    auto bar = [&](int i) { ssn::Bar b; b.t = localSec((RTDATE)times[i]); b.o = op[i]; b.h = hi[i]; b.l = lo[i]; b.c = cl[i]; return b; };   // a broken candle is skipped by the logic
    for (int i = S.off + (int)S.raw.size(); i < closed; ++i) { S.B.push_back(bar(i)); S.raw.push_back((RTDATE)times[i]); }
    if ((int)S.B.size() > SSN_MAX_BARS + 500) { const int cut = (int)S.B.size() - SSN_MAX_BARS; S.B.erase(S.B.begin(), S.B.begin() + cut); S.raw.erase(S.raw.begin(), S.raw.begin() + cut); S.off += cut; S.calcN = 0; }
    S.form = bar(closed); S.haveForm = true;
}

// the sessions and the read: again only when a candle closed or the forming candle changed
bool SSN_CLASS::compute(SSNState& S) {
    const bool same = S.calcN == S.B.size() && S.calcHad == S.haveForm && (!S.haveForm || (S.form.h == S.calcForm.h && S.form.l == S.calcForm.l && S.form.t == S.calcForm.t && S.form.c == S.calcForm.c && S.form.o == S.calcForm.o));
    if (same) return false;
    S.all = S.B; if (S.haveForm) S.all.push_back(S.form);
    if (S.intraday) { S.S = ssn::sessions(S.all, S.rth, S.spb); S.R = ssn::cobLevels(S.all, S.S, S.tick); }
    else { S.S.clear(); S.R = ssn::Read(); S.R.why = "needs an intraday chart (30 minutes or less)"; }
    S.calcN = S.B.size(); S.calcHad = S.haveForm; S.calcForm = S.form; S.fresh = true;
    return true;
}

void SSN_CLASS::status(SSNState& S, long long now) {
    if (S.statusPath.empty()) return;
    // (review L4) on a closed candle; the forming candle's changes at most every 30 s
    if (S.statusCk >= 0 && now - S.statusCk < 30000 && now >= S.statusCk && (!S.fresh || S.calcN == S.statusN)) return;
    if (S.statusCk >= 0 && now - S.statusCk < 2000 && now >= S.statusCk) return;                // never more than every 2 s
    S.statusCk = now; S.fresh = false; S.statusN = S.calcN;
    const std::string head = std::string("ls" SSN_NAME " ") + ssn::VERSION + (S.intraday ? std::string() : std::string(" - needs an intraday chart (30 minutes or less)"));
    char rth[64]; std::snprintf(rth, sizeof rth, "RTH,%d:%02d-%d:%02d\n", S.rth.open / 60, S.rth.open % 60, S.rth.close / 60, S.rth.close % 60);
    char bk[480]; std::snprintf(bk, sizeof bk, "BOOK,%s,%d boxes,from %s,ADR %.6g (liquidity counted at a level and out to 0.2 ADR = %.6g beyond it, the column's level-row ratio)\n", S.book.why.c_str(), (int)S.book.b.size(), S.bookSrc.c_str(), S.adr, ssn::LIQ_ADR * S.adr);
    const std::string body = ssn::statusText(head, mkey::norm(S.mkt), S.spb, S.S, S.R, S.tick) + rth + bk + "DRAWN," + std::to_string(S.drawn) + " (sessions shown " + std::to_string(S.shown) + "; " + S.place + ")\n" + lln::statusText(S.liq, S.liqWhy, S.liqPlan);
    if (body == S.statusBody) return;
    S.statusBody = body; ssnPublish(S.statusPath, body);
}

// (1.1.0) once a second: the Liquidity column's resting orders (LRA_LQB_ of this chart) and the liquidity at the read's Above / Below levels
void SSN_CLASS::liquidity(SSNState& S, bool force) {
    const long long ms = ssnMs(); if (!force && ms - S.bookMs < 1000 && ms >= S.bookMs) return;
    S.bookMs = ms;
    { const char* sy = getSymbol(); const char* cl = getChartLabel(); std::string v;
      if (!sy || !cl || !bb::bbGet(bb::key("LRA_LQB_", sy, S.spb, cl), v)) v.clear();
      if (!v.empty()) { S.bookSrc = "this chart"; S.lqbKey.clear(); }
      else if (sy) {   // (1.5.0) none here (his session window): the Liquidity column of another chart of this symbol (the 3-minute chart)
          const std::string pre = ssn::bookPrefix(sy);
          if (!S.lqbKey.empty()) { long long st = -1;   // the post found before, while it stays fresh
              if (!(bb::bbGet(S.lqbKey, v) && (st = bb::stampOf(v)) >= 0 && ms >= st && ms - st <= ssn::BOOK_MAX_AGE_MS)) v.clear(); }
          if (v.empty() && (ms - S.lqbScanMs >= 5000 || ms < S.lqbScanMs)) {
              S.lqbScanMs = ms; std::string k;
              if (ssn::pickBook(ssnBoardWith(pre), pre, k, v)) S.lqbKey = k; else { S.lqbKey.clear(); v.clear(); } }
          S.bookSrc = v.empty() ? std::string("none") : std::string("the Liquidity column of another ") + sy + " chart (" + std::to_string(ssn::spbOfKey(S.lqbKey, pre)) + " s)"; }
      if (!ssn::decBook(v, ms, S.book) && S.book.why == "no post") S.book.why = "no Liquidity column 1.9.0+ on any chart of this symbol"; }
    if (S.adrN != S.S.size()) { S.adr = ssn::adrOf(S.S); S.adrN = S.S.size(); }
    ssn::Read& R = S.R; R.upL = ssn::Liq(); R.dnL = ssn::Liq(); R.sesL.clear();
    if (!R.ok) return;
    if (R.up) R.upL = ssn::liqAt(S.book, R.up->px, true, S.adr);    // (1.2.0) the column's level-row measure, the far side out to 0.2 ADR
    if (R.dn) R.dnL = ssn::liqAt(S.book, R.dn->px, false, S.adr);
    // (1.4.0, Rassul 21:20 CT "liquidity labels - yes") each ended session's untaken high / low: the liquidity beyond it (shown instead of "Stops")
    if (S.book.ok) for (size_t i = 0; i < S.S.size(); ++i) { const ssn::Sess& s = S.S[i]; if (!s.done) continue;
        for (int hi = 0; hi < 2; ++hi) if (ssn::untaken(S.S, (int)i, hi == 1, S.tick)) R.sesL[ssn::sesKey(s.t1, hi == 1)] = ssn::liqAt(S.book, hi ? s.h : s.l, hi == 1, S.adr); }
    // (1.4.0, Rassul 19:32 CT "just use target") Price Wave's hourly colour now (LRA_ALN1_<MKT>, under 10 minutes old): the Target that way; none = Above / Below
    {   std::string mk; for (char c : mkey::norm(S.mkt)) if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) mk += c;
        std::string v; aln::Tl T; int dir = 0;
        if (!mk.empty() && bb::bbGet("LRA_ALN1_" + mk, v) && aln::decode(v, ms, 600000, T)) dir = T.hNow;
        S.hrDir = dir; ssn::setTarget(R, dir); }
}

// (1.3.4, Rassul 2026-12-18 08:12 CT screenshot: the session candles in their own chart window "Session CL") IRT redraws this window only for
// its own ticks / mouse, not when the mouse moves on the 3-minute chart; calc comes with every tick of the market, so it looks at Price Wave's
// mouse post (LRA_XHP_<market>, at most every 40 ms): a new post -> this chart redraws (the line follows); the line it drew got older than 1.5 s
// -> one more redraw (it goes)
void SSN_CLASS::xhPoll() {
    SSNState* S = slot_.get(this, false); if (!S || !S->keyed) return;
    const long long now = ssnMs(); if (now - S->xhPollMs < 40 && now >= S->xhPollMs) return;
    S->xhPollMs = now;
    std::string mk; for (const char* c = S->mkt.c_str(); *c && mk.size() < 12; ++c) if ((*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9')) mk += *c;
    std::string xv; long long xm = -1;
    if (!mk.empty() && bb::bbGet("LRA_XHP_" + mk, xv) && xv.size() < 64) { const size_t bar = xv.find('|'); if (bar == std::string::npos || !bb::num(xv.substr(0, bar), xm)) xm = -1; }
    if (xm >= 0 && xm != S->xhSeen) { S->xhSeen = xm; if (now >= xm && now - xm < 1500) invalidateChart(false); return; }
    if (S->xhOk && (xm < 0 || now - xm >= 1500)) invalidateChart(false);
}

void SSN_CLASS::pump() {
    SSNState* S = slot_.get(this, true); if (!S) return;
    if (!identify(*S)) return;
    xsStart(*S);   // (1.5.1)
    { const std::string d = ssnFlex(); if (S->intraday && !d.empty() && S->liq.poll(d + SSN_SEP "LRA-SessLines-" + mkey::norm(S->mkt) + ".csv", mkey::norm(S->mkt), ssnMs())) invalidateChart(false); }   // (1.7.0)
    feed(*S); const bool changed = compute(*S); liquidity(*S, changed); status(*S, ssnMs());   // a new read gets its liquidity at once
}

// (1.3.0, Rassul 07:57 "mouse scroll should work like a chart") the sessions up to the chart's last visible candle: scrolled back = the sessions that
// had started by then (live = false: no read, no zones); at the newest candle = all of them
static size_t ssnUpTo(const SSNState& S, long long endBar, bool& live) {
    live = true; const long long newest = (long long)S.off + (long long)S.raw.size();   // the forming candle's index
    if (endBar < 0 || endBar >= newest || S.raw.empty() || endBar < S.off) return S.S.size();
    live = false; const long long tEnd = S.B[(size_t)(endBar - S.off)].t;
    size_t n = 0; while (n < S.S.size() && S.S[n].t0 < tEnd) ++n;
    return std::max<size_t>(n, 1); }
// (1.3.1) a session's first and last candle as chart indexes (S.all: chart index = off + i, the forming candle last)
static bool ssnBarsOf(const SSNState& S, const ssn::Sess& s, long long& b0, long long& b1) {
    auto lb = [&](long long t) { size_t lo = 0, hi = S.all.size(); while (lo < hi) { const size_t m = (lo + hi) / 2; if (S.all[m].t < t) lo = m + 1; else hi = m; } return lo; };
    const size_t i0 = lb(s.t0 + S.spb), e = lb(ssn::drawnEnd(s) + 1); if (e == 0 || i0 >= e) return false;
    b0 = (long long)S.off + (long long)i0; b1 = (long long)S.off + (long long)e - 1; return true; }
// (1.3.1) the sessions (of the first m) with a candle between chart indexes a and b: the axis fits them
static std::vector<ssn::Sess> ssnInView(const SSNState& S, size_t m, long long a, long long b) {
    std::vector<ssn::Sess> V; for (size_t i = 0; i < m && i < S.S.size(); ++i) { long long b0 = 0, b1 = 0; if (ssnBarsOf(S, S.S[i], b0, b1) && b1 >= a && b0 <= b) V.push_back(S.S[i]); }
    return V; }
// (1.7.0) the liquidity lines near these sessions (within 40% of their range beyond it) get room on the axis too, as if a candle reached them
static std::vector<ssn::Sess> ssnWithLines(const SSNState& S, std::vector<ssn::Sess> V) {
    if (V.empty() || !S.timeMode || !S.live || !lln::whyNot(S.liq.f, S.sym, S.all.empty() ? 0 : S.all.back().t, S.nowT).empty()) return V;
    ssn::Sess f = V.back(); double lo = 1e300, hi = -1e300; for (const ssn::Sess& s : V) { lo = std::min(lo, ssn::drawnL(s)); hi = std::max(hi, ssn::drawnH(s)); }
    const double sp = 0.4 * (hi - lo); f.l = lo; f.h = hi; const long long ta = V.front().t0, tb = ssn::drawnEnd(V.back()); for (const lln::Line& q : S.liq.f.L) if (!ssn::ownOfRunning(S.S, S.rth, q.t0, S.nowT) && q.t1 > ta && q.t0 <= tb && q.px >= lo - sp && q.px <= hi + sp) { f.l = std::min(f.l, q.px); f.h = std::max(f.h, q.px); }
    V.push_back(f); return V; }
// the pane's own price axis: the shown sessions' range with room for the labels (1.3.0: the candles follow the axis IRT draws, so a scroll or a
// drag of the axis moves them)
int SSN_CLASS::scale(int iStartBar, int iEndBar, double* dMin, double* dMax) {
    double lo = 0, hi = 1;
    SSNState* S = slot_.get(this, false);
    if (S && S->keyed && !S->S.empty()) { try { bool lv = true; const size_t m = ssnUpTo(*S, iEndBar, lv);
        ssn::Range g; if (S->timeMode) { const std::vector<ssn::Sess> V = ssnWithLines(*S, ssnInView(*S, m, iStartBar, iEndBar)); g = ssn::rangeOf(V, 0, S->paneH, lv); }   // (1.3.1) the candles in view, as the price chart's autoscale
        else { const std::vector<ssn::Sess> V(S->S.begin(), S->S.begin() + (long)m); g = ssn::rangeOf(V, ssn::shownFrom(V, S->paneW), S->paneH, lv); }
        if (g.ok) { lo = g.lo; hi = g.hi; } } catch (...) {} }
    if (dMin) *dMin = lo;
    if (dMax) *dMax = hi;
    return RTX_OK;
}

// (1.5.1) the window under the screen cursor and where it is; false = not known (no Windows cursor)
#if defined(_WIN32)
#if defined(_MSC_VER)
#pragma comment(lib, "user32.lib")
#endif
static bool ssnCursor(void*& w, int& sx, int& sy) { POINT p; if (!GetCursorPos(&p)) return false; w = (void*)WindowFromPoint(p); sx = (int)p.x; sy = (int)p.y; return w != nullptr; }
#elif defined(SSN_TEST_CURSOR)
extern void* ssnTestWnd; extern int ssnTestX, ssnTestY;
static bool ssnCursor(void*& w, int& sx, int& sy) { w = ssnTestWnd; sx = ssnTestX; sy = ssnTestY; return w != nullptr; }
#else
static bool ssnCursor(void*&, int&, int&) { return false; }
#endif
void SSN_CLASS::xsStart(SSNState& S) {   // once per chart state
    if (S.xtTried || S.xtOn || !S.keyed || !S.intraday) return;
    S.xtTried = true; int id = 6200 + (int)(((uintptr_t)&S >> 4) % 700); while (xsTimers().count(id)) ++id;
    if (createTimer(id, 500) == RTX_OK) { S.xtId = id; S.xtOn = true; xsTimers()[id] = &S; } }
void SSN_CLASS::xsStop(SSNState& S) { if (S.xtOn) { destroyTimer(S.xtId); S.xtOn = false; } if (S.xtId) xsTimers().erase(S.xtId); S.xtId = 0; }
// the mouse rests in this pane (the same window under the cursor, the cursor inside the pane): its price is posted again with a new time; no redraw here
int SSN_CLASS::timer(RTX_EVENT* e) {
    if (!e) return RTX_FAIL;
    const std::map<int, SSNState*>::const_iterator it = xsTimers().find(e->v.timer.id); if (it == xsTimers().end() || !it->second) return RTX_FAIL;   // not ours
    try { SSNState& S = *it->second; const long long now = ssnMs();
        if (!S.msWnd || S.msMs <= 0 || now - S.msMs < 400 || !(S.msPx > 0) || !std::isfinite(S.msPx)) return RTX_OK;
        void* w = nullptr; int sx = 0, sy = 0; if (!ssnCursor(w, sx, sy)) return RTX_OK;
        const int h = sx - S.msDx, v = sy - S.msDy;
        if (w != S.msWnd || h < S.pnL || h > S.pnR || v < S.pnT || v > S.pnB || std::abs(h - S.msH) > 3 || std::abs(v - S.msV) > 3) { S.msWnd = nullptr; return RTX_OK; }   // it left (a later event starts again)
        const std::string mk = ssnMk(S.mkt); if (mk.empty()) return RTX_OK;
        char b[48]; std::snprintf(b, sizeof b, "%.10g", (double)S.msPx); bb::bbSet("LRA_XHS_" + mk, std::to_string(now) + "|" + b); S.xsPx = S.msPx; S.xsMs = now; S.msMs = now; } catch (...) {}
    return RTX_OK; }

// (1.3.0, Rassul 07:48 "i also dont see the chart highlighter and cross hairs") the mouse in this pane: the crosshair and the candle under it (a
// redraw when it moved 2 px); the event is never used up (RTX_FAIL), so IRT's own scroll / zoom / drag keep working
int SSN_CLASS::mouse(RTX_EVENT* e) {
    if (!e || (e->type != E_MOUSE_MOVE && e->type != E_MOUSE_HOVER)) return RTX_FAIL;
    SSNState* S = slot_.get(this, false); if (!S) return RTX_FAIL;
    const int h = e->v.mouse.h, v = e->v.mouse.v; const bool moved = std::abs(h - S->msH) >= 2 || std::abs(v - S->msV) >= 2 || ssnMs() - S->msMs > 1000;
    S->msH = h; S->msV = v; S->msPx = e->v.mouse.price; S->msMs = ssnMs();
    { void* w = nullptr; int sx = 0, sy = 0; if (ssnCursor(w, sx, sy)) { S->msWnd = w; S->msDx = sx - h; S->msDy = sy - v; } else S->msWnd = nullptr; }   // (1.5.1) for the clock
    if (moved) invalidateChart(false);
    // (1.5.0, Rassul 18:40 "when i move the mouse on 3m ltf , it shows on the session chart , but not vice versa") the price under the mouse here
    // for Price Wave's price charts: LRA_XHS_<market> = "<steady ms>|<price>" (on a half-tick move after 500 ms, or a 2-tick move after 50 ms)
    try { const float px = S->msPx; const std::string mk = ssnMk(S->mkt); const long long ms = S->msMs; const double tk = S->tick > 0 ? S->tick : 0.0;
        if (std::isfinite(px) && px > 0 && !mk.empty()) {
            const bool same = std::fabs(px - S->xsPx) < (tk > 0 ? tk * 0.5 : 1e-9) && ms - S->xsMs < 500 && ms >= S->xsMs;
            const bool soon = ms - S->xsMs < 50 && ms >= S->xsMs && std::fabs(px - S->xsPx) < (tk > 0 ? 2 * tk : 1e-9);
            if (!same && !soon) { char b[48]; std::snprintf(b, sizeof b, "%.10g", (double)px); bb::bbSet("LRA_XHS_" + mk, std::to_string(ms) + "|" + b); S->xsPx = px; S->xsMs = ms; } } } catch (...) {}
    return RTX_FAIL;
}

int SSN_CLASS::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    SSNState* S = slot_.get(this, false);
    if (!S || !S->keyed) return RTX_OK;                                  // draw never reads bars
    try {
        RCT pane; pane.getPaneRect(false);
        FONT fp; fp.id = HELVETICA; fp.size = 10; fp.style = PLAIN; FONT fb; fb.id = HELVETICA; fb.size = 10; fb.style = BOLD;
        auto textW = [this, &fb](const std::string& s) { setFont(fb); return (int)getTextWidth(s.c_str(), -1); };
        auto exec = [&](const std::vector<ssn::Prim>& P) { int k = 0;
            for (const ssn::Prim& p : P) {
                if (p.k == 0) { RCT r; r.set(ssnC(p.x0), ssnC(p.y0), ssnC(p.x1 + 1), ssnC(p.y1 + 1)); r.draw(0, (COLOR)p.col, (COLOR)p.col, DRAW_OPAQUE, PAT_SOLID); ++k; }
                else if (p.k == 3) { setPen((COLOR)p.col, 1, P_SOLID); RCT r; r.set(ssnC(p.x0), ssnC(p.y0), ssnC(p.x1), ssnC(p.y1)); r.draw(1, (COLOR)p.col, (COLOR)ssn::C_BACK, DRAW_OPAQUE, PAT_SOLID); ++k; }
                else if (p.k == 1) { setFont(p.bold ? fb : fp); setTextColor((COLOR)p.col); RCT r; r.set(ssnC(p.x0), ssnC(p.y0), ssnC(p.x1 + 2), ssnC(p.y1)); r.drawText(p.s.c_str(), false, false); ++k; }
                else if (p.k == 4) { setPen((COLOR)p.col, 1, P_SOLID); CBRUSH br((COLOR)p.col, PAT_SOLID); br.set(); RCT r; r.set(ssnC(p.x0), ssnC(p.y0), ssnC(p.x1 + 1), ssnC(p.y1 + 1)); r.drawOval(DRAW_OPAQUE); ++k; }   // (1.7.0) a swept line's dot
                else if (p.k == 2) { setPen((COLOR)p.col, 1, P_SOLID); PNT a; a.h = ssnC(p.x0); a.v = ssnC(p.y0); a.setDrawPosition(); PNT b; b.h = ssnC(p.x1); b.v = ssnC(p.y1); b.drawLineTo(); ++k; } }
            return k; };
        ssn::View v; v.l = pane.left; v.t = pane.top; v.r = pane.right; v.b = pane.bottom; v.tick = S->tick; v.dec = ssn::decimalsOf(S->tick);
        S->pnL = pane.left; S->pnT = pane.top; S->pnR = pane.right; S->pnB = pane.bottom;   // (1.5.1)
        S->paneH = std::max(60, (int)pane.bottom - (int)pane.top); S->paneW = std::max(60, (int)pane.right - (int)pane.left);
        if (!S->intraday) { std::vector<ssn::Prim> P; ssn::Prim q; q.k = 1; q.x0 = v.l + 8; q.y0 = v.t + 6; q.s = "Session Candles: add it to a 3-minute chart"; q.x1 = q.x0 + textW(q.s); q.y1 = q.y0 + 12; q.col = ssn::C_MUT; P.push_back(q);
            S->drawn = exec(P); S->place = "not intraday"; return RTX_OK; }
        // (1.3.0) the sessions up to the last visible candle; IRT's axis maps the prices; the crosshair while the mouse moved in the last 1.5 s
        int vb0 = -1, vb1 = -1; if (getVisibleBars(&vb0, &vb1) != RTX_OK || vb0 < 0 || vb1 < vb0) vb0 = vb1 = -1;
        const int ppb = (int)getPixelsPerBar(); S->timeMode = vb1 >= 0 && ppb > 0 && ppb < 400;   // (1.3.1) IRT's time axis
        bool live = true; const size_t m = ssnUpTo(*S, vb1, live); S->live = live; S->shownS = (int)m;
        const std::vector<ssn::Sess> VS(S->S.begin(), S->S.begin() + (long)m);
        { const ssn::Range g = S->timeMode ? ssn::rangeOf(ssnWithLines(*S, ssnInView(*S, m, vb0, vb1)), 0, S->paneH, live) : ssn::rangeOf(VS, ssn::shownFrom(VS, S->paneW), S->paneH, live); if (g.ok) setMinMaxDrawPrice((float)g.lo, (float)g.hi); }   // the axis' autoscale fits the candles (in view)
        const long long nowMs = ssnMs(); const bool cross = S->msMs > 0 && nowMs - S->msMs < 1500 && S->msH >= pane.left && S->msH <= pane.right && S->msV >= pane.top && S->msV <= pane.bottom;
        ssn::Chart ch; ch.Y = [this](double p) { return (int)getVerticalDrawPosition((float)p); }; ch.hiX = cross ? S->msH : -1; ch.zones = live;
        // (1.3.1, Rassul 09:08 "the chart doesn't respond to the x axis") each session over its own candles: IRT places the first and the last candle
        // in view (the part out of view is counted on in bar widths), so zoom, scroll and IRT's highlighter work as on the price chart
        if (S->timeMode) ch.XS = [this, S, vb0, vb1, ppb](const ssn::Sess& s, int& xa, int& xb) {
            long long b0 = 0, b1 = 0; if (!ssnBarsOf(*S, s, b0, b1) || b1 < vb0 || b0 > vb1) return false;
            const long long c0 = std::max<long long>(b0, vb0), c1 = std::min<long long>(b1, vb1);
            PNT a; a.set((int)c0, (float)s.h, kBarCenter); PNT b; b.set((int)c1, (float)s.h, kBarCenter);
            const long long l = (long long)a.h - ppb / 2 - (c0 - b0) * ppb, r = (long long)b.h + (ppb - ppb / 2) + (b1 - c1) * ppb;
            xa = (int)std::max(-30000LL, std::min(30000LL, l)); xb = (int)std::max(-30000LL, std::min(30000LL, r)); return true; };
        if (S->timeMode && !S->all.empty()) { PNT e; e.set(vb1, 0.0f, kBarCenter); S->margin = (int)pane.right - ((int)e.h + ppb / 2); } else S->margin = 0;
        ssn::Read R = S->R; R.adr = S->adr;
        // (1.7.0) the lines of the finished sessions (LiqLines.h): the start = the first candle after the session's close, a swept line ends on the candle that swept it, the others at their time
        std::vector<ssn::Area> kept; lln::In li; S->liqPlan = lln::Plan();
        S->liqWhy = !S->timeMode ? std::string("no time axis") : lln::whyNot(S->liq.f, S->sym, S->all.empty() ? 0 : S->all.back().t, S->nowT = localSec(currentDate()));
        if (S->liqWhy.empty()) {
            li.pane = lln::Rect{ pane.left, pane.top, pane.right, pane.bottom }; li.Y = ch.Y; li.W = textW; li.th = ssn::TEXT_H + 1;
            auto barX = [this, S, vb0, vb1, ppb, pane](long long t) { size_t lo = 0, hi = S->all.size(); while (lo < hi) { const size_t k = (lo + hi) / 2; if (S->all[k].t < t) lo = k + 1; else hi = k; }
                const long long i = (long long)S->off + (long long)std::min(lo, S->all.size() - 1), c = std::max<long long>(vb0, std::min<long long>(vb1, i)); PNT q; q.set((int)c, 0.0f, kBarCenter); return (int)std::max(-30000LL, std::min(30000LL, lln::outOfView((long long)q.h + (i - c) * ppb, i, vb0, vb1, pane.left, pane.right))); };
            const long long tF = S->all.front().t; li.X0 = [S, barX, ppb, tF](const lln::Line& q) { const long long t0 = ssn::lineStart(S->S, q.t0); return t0 < tF ? -30000 : t0 >= S->all.back().t ? barX(t0) + ppb - ppb / 2 : barX(t0 + 1) - ppb / 2; };   // the first candle after the close
            li.X1 = [S, &ch, barX, pane](const lln::Line& q) { if (q.end == 1) for (const ssn::Sess& s : S->S) if (q.t1 > s.t0 && q.t1 <= ssn::drawnEnd(s) + S->spb) { int a = 0, b = 0; return ch.XS(s, a, b) ? ssn::midOf(a, b, pane.left, pane.right) : barX(q.t1); }
                return barX(q.t1) + (q.end ? 0 : q.t1 + 2 * S->spb < S->all.back().t ? 0 : 10); };
            std::vector<lln::Line> LL; for (const lln::Line& q : S->liq.f.L) { if (ssn::ownOfRunning(S->S, S->rth, q.t0, S->nowT)) continue; const long long t0 = ssn::lineStart(S->S, q.t0); if (t0 == q.t0 || !q.end || q.t1 > t0) LL.push_back(q); }   // (2.0.0) a Day's own line that ended inside its longer candle: not drawn
            S->liqPlan = lln::plan(LL, li);
            for (const lln::Prim& q : lln::lines(S->liqPlan)) { ssn::Prim o; o.k = q.k == 3 ? 4 : q.k; o.x0 = q.x0; o.y0 = q.y0; o.x1 = q.x1; o.y1 = q.y1; o.col = q.col; ch.under.push_back(o); }
            for (const lln::Rect& q : lln::rects(S->liqPlan)) ch.keep.push_back(ssn::Area{ q.l, q.t, q.r, q.b });
            ch.liq = !S->liqPlan.rows.empty(); ch.kept = &kept; }   // the old liquidity words go only while a line is there
        int shown = 0; ssn::Box bx; const std::vector<ssn::Prim> P = ssn::layout(VS, v, textW, &shown, live ? &R : nullptr, mkey::norm(S->mkt), &bx, &ch);
        S->drawn = exec(P); S->shown = shown;
        if (!S->liqPlan.rows.empty()) { std::vector<lln::Rect> busy; for (const ssn::Area& q : kept) busy.push_back(lln::Rect{ q.l, q.t, q.r, q.b });
            std::vector<ssn::Prim> N; for (const lln::Prim& q : lln::names(S->liqPlan, li, busy)) { ssn::Prim o; o.k = q.k; o.x0 = q.x0; o.y0 = q.y0; o.x1 = q.x1; o.y1 = q.y1; o.col = q.col; o.s = q.s; o.bold = true; N.push_back(o); }
            S->drawn += exec(N); }   // (1.7.0) their names and lots
        // (1.3.0, Rassul 07:48 "there should be price indicated on the axis like on any regular chart") the last price on the axis (in the newest
        // candle's colour), and the crosshair: a line at the mouse with its price on the axis, a line down through the candle under it
        { RCT sc; sc.getScaleRect(); const int dec = ssn::decimalsOf(S->tick);
          auto tag = [&](double price, unsigned col) { const int y = (int)getVerticalDrawPosition((float)price); if (y < pane.top + 6 || y > pane.bottom - 6 || sc.right - sc.left < 20) return;
              RCT r; r.set(ssnC(sc.left + 1), ssnC(y - 7), ssnC(sc.right - 1), ssnC(y + 8)); r.draw(0, (COLOR)col, (COLOR)col, DRAW_OPAQUE, PAT_SOLID);
              setFont(fb); setTextColor((COLOR)ssn::C_WHITE); RCT t; t.set(ssnC(sc.left + 4), ssnC(y - 7), ssnC(sc.right - 1), ssnC(y + 8)); t.drawText(ssn::px(price, dec).c_str(), false, false); };
          if (live && !VS.empty() && !S->all.empty()) { const ssn::Sess& ls = VS.back(); tag(S->all.back().c, ls.c >= ls.o ? ssn::C_UP : ssn::C_DN); }
          if (cross) { setPen((COLOR)ssn::mix(ssn::C_TEXT, ssn::C_BACK, 0.45), 1, P_SOLID);
              { PNT a; a.h = ssnC(pane.left); a.v = ssnC(S->msV); a.setDrawPosition(); PNT b; b.h = ssnC(pane.right); b.v = ssnC(S->msV); b.drawLineTo(); }
              { PNT a; a.h = ssnC(S->msH); a.v = ssnC(pane.top); a.setDrawPosition(); PNT b; b.h = ssnC(S->msH); b.v = ssnC(pane.bottom); b.drawLineTo(); }
              if (std::isfinite(S->msPx) && S->msPx > 0) tag(S->msPx, 0x00475569); }
          // (1.3.3, Rassul 2026-12-18 06:40 CT "when i have the crosshairs on irt witht he chart highlihter on the 3 min chart i can see the horizontal
          // line showiing me the price but i dont see the horizontal line showing me the price on the session chart , so there is a sync issues withe
          // the y axis") IRT draws its linked price line only in price panes, not here (1.3.2's INSTRUMENT_SCALE did not change that): Price Wave
          // 2.7.3 posts the price under the mouse on its price chart (3-minute / 3-hour / daily, the same market) on the banner board
          // (LRA_XHP_<market> = "<steady ms>|<price>"); while it is under 1.5 s old and the mouse is not in this pane: a line at that price across
          // the pane with the price on the axis, as the crosshair
          else { std::string mk; for (const char* c = S->mkt.c_str(); *c && mk.size() < 12; ++c) if ((*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9')) mk += *c;
              std::string xv; double xp = 0; long long xm = -1;
              if (!mk.empty() && bb::bbGet("LRA_XHP_" + mk, xv) && xv.size() < 64) { const size_t bar = xv.find('|');
                  if (bar != std::string::npos && bb::num(xv.substr(0, bar), xm)) { char* e = nullptr; const std::string ps = xv.substr(bar + 1); xp = std::strtod(ps.c_str(), &e); if (!e || *e || !std::isfinite(xp)) xp = 0; } }
              S->xhOk = xp > 0 && xm >= 0 && nowMs >= xm && nowMs - xm < 1500;
              if (S->xhOk) { const int y = (int)getVerticalDrawPosition((float)xp);
                  if (y > pane.top && y < pane.bottom) { setPen((COLOR)ssn::mix(ssn::C_TEXT, ssn::C_BACK, 0.45), 1, P_SOLID);
                      PNT a; a.h = ssnC(pane.left); a.v = ssnC(y); a.setDrawPosition(); PNT b; b.h = ssnC(pane.right); b.v = ssnC(y); b.drawLineTo();
                      tag(xp, 0x00475569); } } } } S->place = P.empty() ? std::string("pane too small / no sessions") : std::string("own pane, ") + (S->timeMode ? "time axis, right margin " + std::to_string(S->margin) + " px" : std::string("columns (no visible candles from IRT)")) + (!ssn::READ_ON ? std::string(", no read box (1.9.0)") : bx.ok ? ", read top centre " + std::to_string(bx.l) + "-" + std::to_string(bx.r) : std::string(", no read (") + (S->R.ok ? "no room" : S->R.why) + ")");
    } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    SSN_CLASS* p = new SSN_CLASS();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | NO_UI | TRACK_MOUSE | INSTRUMENT_SCALE);   // its own pane, draws itself; no settings; (1.3.0) the mouse for the crosshair (never used up); (1.3.2) the instrument's price scale: IRT's linked price line from his other charts
    p->setExtendedFlags(DRAW_IN_SCALE);                 // (1.3.1, Rassul 09:11 "i dont see the current price on the y axis") the price tags in the axis: an EXTENDED flag (1.3.0 put it in setFlags, where bit 4 is "array 4 is a signal")
    p->setDescription("LRA Session Candles v1.4.0 - its own pane under an intraday chart: one candle per session, over its own candles (Asia 5 PM - 2 AM, London 2 AM - the RTH open, Day the RTH), the last 5 trading days; A / L / D inside, the name and the Day's date under it; above a candle the earlier sessions whose high it went past (DH>LH, a second one under it), below it the lows (DL<LL); from the prior day only PDH / PDL; Stops = a high / low no later session has taken yet; at its top centre the Cob levels read: the nearest level that still has its stops above and below price, with the big orders resting at it and out to 0.2 ADR beyond it, measured as the Liquidity column's level rows (Light / Moderate / Heavy / Very Heavy by the biggest box's last-hour ratio), and filled / pulled lots (from the Liquidity column 1.9.0+ on the same chart). No settings.");
    p->setVersion("2.0.0");   // = ssn::VERSION (gex-build reads SessionCandles.cpp's line 2)
    return p;
}
