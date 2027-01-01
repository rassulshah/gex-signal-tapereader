/********************************************************************************
 *  SweepCob.cpp  --  Investor/RT RTX extensions  lsSweepCob "Sweep Cob" (its own pane)  and, with SWC_ZIG (SweepCobZig.cpp),
 *                    lsSweepCobZig "Sweep Cob ZigZag" (on the price chart)   1.0.0  (2026-11-29)
 *
 *  Rassul 2026-11-29 16:08-16:23 CT: "create an indictor, its purpose is to look for a cob especially when levels are swept ... lon lo or S1
 *    is swept, and an upwave occurs ... a big upwave with a significant distance ratio"; "lets use a distance ratio of 1.8 ... pullbacks ...
 *    should hold by not going below the origin of the cob and they should be small like .7 or less and that would be lvp"; "just on the
 *    indicator"; "i also need a corresponding zig zag like i am currently using"; "go".  Mockup: sweep-cob-distance-ratio.html.
 *
 *  lsSweepCob     add to its OWN pane of a 3-minute chart. One block per completed ZigZag wave, up from zero (green up-wave, red
 *                 down-wave), height = the distance ratio; a white line at 1.8x and a grey line at 0.7x; "Cob <level>" over a wave that
 *                 swept a level and is 1.8x+; "Lvp" over a pullback that holds the Cob's origin at 0.7x or less; "Fail" over a pullback
 *                 through the origin. FILE lsFlexLevels\SweepCob.status-<MKT>-<spb>.txt (on change, at most every 30 s).
 *  lsSweepCobZig  add to the PRICE pane. The same ZigZag leg by leg in its colour with the ratio at every pivot (2.4 above an up pivot,
 *                 -1.3 under a down pivot); the live leg dashed.
 *  Every rule and the layout: SweepCobLogic.h (tests_sweepcob/t_swc.cpp). Closed bars only decide; nothing decided is changed. No settings,
 *  no hovers, natively computed from the chart's own bars.
 *  1.3.0 (2026-12-02, Rassul 05:22-05:26 CT): the pane and the ZigZag draw the LIVE view (swc::liveView): the forming bar walked, the live tail
 *  split at its extreme; provisional waves, legs (dashed), ratios, Cob / Lvp / Fail repaint. The status file stays on the decided waves.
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
#include "SweepCobLogic.h"
#include "SignalBoard.h"    // (1.5.0) sb::readAll L / Z / K (keep clear), sb::publish S (our labels as drawn)
#include "ColumnBoard.h"    // (1.36.0) cb::Peers / layout: the price area's right edge (the Cob / RS boxes stay left of the Limit Profile columns)
#include "KeyLvPost.h"      // (2.21.0) the 3-minute chart's session levels for the higher time frame charts
#include "BannerBoard.h"    // (1.9.0) bb::bbSet / bbGet: the Cob box lines (LRA_CBX_<MKT>) and the calendar's rectangle (LRA_ECR_)
#include "CobBoxLogic.h"    // (1.9.0) the Cob box: every market's session relative strength + today's Cobs (tests_sweepcob/t_cbx.cpp)
#if defined(SWC_ZIG) && !defined(SWC_HTF)
#include "WarnLine.h"       // (2.34.0) wln: the warning line under the RS box - reports, the close, sudden news (tests_sweepcob/t_warn2340.cpp); EventCalLogic.h
#endif
#include "HodLodSweeps.h"   // (1.52.0) hsw::parseKeys: today's levels from the Limit Profile's LRA-KeyLevels-<MKT>.csv
static const bool SWC_SR_BADGE = false;   // (1.57.0) the old-rule SR badge on the price candles is not drawn (Rassul 2026-12-06 19:42 CT)
#include "SpikeMarks.h"      // (1.60.0) spm::Reader / marks: the Stop Spike SR / SRc / c badges from lsStopSpike's journal (tests_sweepcob/t_spm.cpp)
#include "SrBoard.h"       // (2.4.2) srb::enc: the SR badges' rectangles on the banner board (LRA_SRX_) - lsHodLod keeps off them
#include "BarStopRun.h"     // (1.96.0; 1.98.0 = BarStopRun 1.2.0, the SR candle on BV 50+ or BVMax 99+) bsr::calls: Price Wave's own SR / SRc / c when lsStopSpike is not on the chart (tests_sweepcob/t_bsr198.cpp)
#include "StopRunHL.h"     // (1.52.0) the Stop Run pane: stop runs like those that made the HOD / LOD at the stats levels (tests_sweepcob/t_srh.cpp)
#include "HostSlot.h"
#include "SettingsGuard.h"
#include <algorithm>
#include <cstdint>
#include <chrono>
#include <map>
#include <set>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#if !defined(_WIN32)
#include <sys/stat.h>
#endif
#include <string>
#include <vector>
#if defined(_WIN32)
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "kernel32.lib")
#define SWC_SEP "\\"
#else
#define SWC_SEP "/"
#endif

#if defined(SWC_DAILY) && (!defined(SWC_ZIG) || !defined(SWC_HTF))
#error "SWC_DAILY needs SWC_ZIG and SWC_HTF (PriceWaveDaily.cpp)"
#endif
#if defined(SWC_DAILY)
#define SWC_CLASS PriceWaveDaily   // (1.99.7) the daily chart: the ZigZag + 3-MA only, no volume at price
#define SWC_NAME "PriceWaveDaily"
#define SWC_HTF_ON true
#elif defined(SWC_HTF) && !defined(SWC_ZIG) && defined(SWC_HTF_VOL)
#define SWC_CLASS WaveVolumeHTF
#define SWC_NAME "WaveVolumeHTF"
#define SWC_HTF_ON true
#elif defined(SWC_HTF) && !defined(SWC_ZIG)
#define SWC_CLASS PriceWaveHTFPane
#define SWC_NAME "PriceWaveHTFPane"
#define SWC_HTF_ON true
#elif defined(SWC_HTF)
#define SWC_CLASS PriceWaveHTF
#define SWC_NAME "PriceWaveHTF"
#define SWC_HTF_ON true
#elif defined(SWC_ZIG)
#define SWC_CLASS SweepCobZig
#define SWC_NAME "SweepCobZig"
#else
#define SWC_CLASS SweepCob
#define SWC_NAME "SweepCob"
#endif
#ifndef SWC_HTF_ON
#define SWC_HTF_ON false   // (1.82.0) the normal Price Wave: never the 3-hour rules
#endif

struct SWState;
static void swcAlnFinal(SWState& S);   // (2.0.0 second review L3) the last write of the used colours + the post / writer claim released
struct SWState {
    klp::Map klv; std::string klvIn; bool klvFile = false, klvDirty = false, refeed = false; long long klvMs = -100000, klvTry = -100000, klvLd = -1; size_t klvN = 0; long klvS = 0; long long klvGen = -1;   // (2.21.0) the session levels posted / read (KeyLvPost.h)
    std::string mkt, sym; int spb = 0; double tick = 0; long long tickKey = 0; bool keyed = false, known = false;
    swc::Engine E; std::vector<RTDATE> raw; int off = 0;
    bool haveForm = false; swc::Bar formBar;
    std::string lastStatus; long long statusMs = -100000; long long statusFails = 0;
    long long tuneMs = -100000; std::string tuneWhy = "not read yet"; bool tuneOn = false;   // (1.1.0) the nightly's tuned thresholds in force
    std::set<long long> recHave; bool recLoaded = false; size_t recW = 0; std::string recPath;   // (1.6.0) the Cob record (keys = t)
    std::vector<long long> rsT; std::vector<double> rsO; double rsAdr = 0; size_t rsN = (size_t)-1; long long rsGen = -1;   // (2.59.0 review) rsGen: another market / a replay with as many candles is read again   // (1.68.0) the RS inputs (bar ends / opens) and the ADR, rebuilt once per new bar
    long long cbxMs = -100000;   // (1.9.0) the last publish of this market's Cob box line
    cb::Peers peers;   // (1.36.0) the other plugins' right-side columns on this chart
    std::map<long long, long long> pocTe;   // (1.69.1) the extreme candle each Engine::poc entry was built for (a provisional wave can move)
    bool vForce = false;   // (1.67.0) a new Wave POC (P) arrived: rebuild the live view on the next pass (pocFill)
    swc::HtfLv htl; std::string htlWhy = "not read yet"; long long htlMs = -100000;   // (1.99.3) the 3-hour chart's P / LPoc (LRA_HTL_, symbol-wide) - 3-minute charts
    std::string htlPost; long long htlPostMs = -100000; std::string htlPostSym; cb::Peers peersH;   // (1.99.3 review) the 3-hour chart's last post (re-stamped from calc: M4); the label bound (H1)
    long long pocTryMs = 0;   // (2.23.2) asking again for the POCs not loaded yet
    int vapFloor = 0; long long cpocReads = 0, cpocMiss = 0;   // (2.10.0) the oldest chart candle whose POC may be read (the reach); candle POC reads / misses (the trigger's 6th condition)
    std::map<long long, double> dl; std::vector<swc::DtMark> dt; long long dtVapMiss = 0;   // (1.99.4) each closed candle's delta (buy - sell volume, IRT's volume at price) by its end time; the delta arrows
    std::map<long long, int> dlTry; long long dlMs = -100000; bool dlFailed = false;
    std::map<long long, double> h30poc; std::map<long long, std::pair<int, int> > h30try; std::map<long long, double> h30acc; long long h30accK = LLONG_MIN; int h30accN = 0; double h30accH = 0, h30accL = 0;   /* (2.65.0) the running candle's volume at price from its closed candles (its key, how many, their high / low) */ long long h30Ms = -100000; bool h30Failed = false, h30On = true; long long h30Per = 3600; std::string bgWhy = "settings not read yet";   /* (2.12.8) default 60-min */   // (2.12.6) the 30-minute candles: each bucket's POC by bucket, (candles read, failed tries) per bucket, the last fill, the setting   // (1.99.4 review S4) failed reads per candle (given up after 10), the last fill, whether it had failures
    std::string lpcVal, lpcWhy = "not read yet"; long long lpcMs = -100000;   // (1.90.0) the Liquidity column's LPoc record (LRA_LPC_) last read
    std::set<long long> testHave, lpcHave; bool testLoaded = false; std::string testPath; long long testFails = 0, testFailMs = -100000;   // (1.90.0) the decided tests written (lsSweepCobZig)
    std::map<long long, std::pair<int, double> > tlKeep; std::set<long long> keepHave; std::string tlKeepPath; long long recArmMs = 0; bool lpcSeen = false;   // (1.90.0 review) the decided TLpocs (no repaint; reloaded from the tests file) and the
                                                                                        // time the bars were last (re)fed: no test is recorded in the first 10 s after it;
                                                                                        // lpcSeen = a live LRA_LPC_ reached this chart this session (only then are keeps applied)
    std::string tgcWhy = "not read yet"; long long tgcMs = -100000; bool tgcSeen = false;   // (1.93.0) the Liquidity column's TgPoc record (LRA_TGC_) last read; tgcSeen = a live one reached this chart this session
    std::map<long long, swc::TgKeep> tgKeep; std::set<long long> tgHave; std::string tgKeepPath; long long tgArmMs = 0;   // tgArmMs (review): the TgPoc feed arrived - no hit is kept in the first 10 s after it   // (1.93.0) the reached TgPocs (no repaint; reloaded from the tests file's TGP lines), the TGP lines written
    std::vector<float> bp; long long bpT0 = 0, bpGen = -1, bpMs = -100000, bpRetryMs = -100000; int bpLow = -1; double bpForm = 0; std::vector<std::pair<int, int> > bpMiss;   // (2.27.0) each closed candle's POC by engine index (0 none), the oldest one read, the forming candle's, the ones to ask again (index, tries)
    std::string bsgKey, swgKey; size_t swgN = 0; double swgAtr = 0; long long bsgT = 0, bsgEnd = 0;   // (2.54.0) the Signal column's and the band's posts
    std::vector<swc::BsZ> bsZ; std::map<long long, std::pair<int, std::string> > bsNm; swc::BsRec bsRec; std::string bsPath; long long bsMs = -100000, bsSeenT = 0, bsSeenMs = 0, bsT0 = 0; int bsZone = 0; bool lwSeen = false; swc::BsZ bsNow[2]; swc::BsClock bsClk; lln::Reader sessF; std::vector<spc::Pk> sess; long long sessT = -1; std::string sessWhy = "not read yet"; /* (2.58.0) */ /* (2.55.0) bsT0: the candle that ran when this chart started; bsZone / lwSeen: a CR / PS post, the Liquidity column's answers were there */ size_t bsN = (size_t)-1; int bsFails = 0;   // (2.50.0) the CR / PS zones read, each trigger's level, the record and its file
    std::string lwKey;   // (2.29.0) its wave list on the board: goes with the indicator
    long long lwMs = -100000; size_t lwN = (size_t)-1;   // (2.25.0) the LPoc of each profiled wave, from the Liquidity column
    std::map<long long, swc::WavePoc> wpAll; size_t wpAllN = (size_t)-1; long long wpTryMs = 0, wpDrawMs = -100000, wpDrawN = 0;   // (1.99.0) wpTryMs: the last retry of a profile whose volume at price was not loaded   // (1.69.0) the block profile of every Rly / Cob since the last RTH open (swc::blockWaves), by origin candle time
    swc::WavePoc wp; size_t wpBars = 0;   // (1.38.0) the Wave POC of the latest Rly / Cob (rebuilt in calc when that wave changes, retried each new bar while its volume at price is missing)
    std::map<long long, std::pair<long long, long long> > srhBS;   // (1.52.0) closed bar t -> its buy / sell volume (IRT volume at price), newest 2000
    spm::Reader ssm;   // (1.60.0) the Stop Spike journals of this market / bar size (the SR / SRc / c badges)
    srh::Run srhRun;   // (1.53.0) this market's latest Stop Run (the SR badge on the price chart)
    std::vector<spm::Mark> bsrM, bsrPrevM; std::map<long long, std::vector<spm::Mark> > bsrPast; bool bsrOn = false; size_t bsrN = (size_t)-1; long long bsrLastT = 0, bsrKeyMs = LLONG_MIN, bsrSS = LLONG_MIN; std::string bsrInfo;   // (1.96.0) BarStopRun.h: the badges when no Stop Spike journal of today exists   // (2.6.1) bsrPast: every earlier session's stop runs on the chart, by its 5 PM start, worked out once
    std::vector<std::pair<std::string, double> > srhKeys; long long srhKeyMs = -100000; srh::Par srhPar; long long srhParMs = -100000; std::string srhWhy = "not read yet";
    std::string rsbKey, rsbVal, srbKey, srbVal, ecfKey, ecfVal; long long rsbMs = -100000, srbMs = -100000, ecfMs = -100000;   // (1.54.2) the RS box / Stop Run box rectangles on the banner board (LRA_RSB_ / LRA_SRB_) so lsHodLod's Stops / Swept chips keep off them
    std::string srxKey, srxVal; long long srxMs = -100000;
#if defined(SWC_ZIG) && !defined(SWC_HTF)
    // (2.34.0) the warning line: the calendar file, this market's LRA-Warn file (each read again only when it changed, looked at every 15 s) and the lines of this second
    ecal::File wlnCal; wln::Feed wlnF; std::string wlnMkt, wlnInfo; long long wlnMs = -100000, wlnClock = -1, wlnMt[2] = { -1, -1 }, wlnSz[2] = { -1, -1 }; std::vector<wln::Line> wlnL;
#endif
    std::string srtKey, srtVal; long long srtMs = -100000;
    std::string brtKey, brtVal; long long brtMs = -100000;   // (2.62.0) LRA_BRT_
    float xsPx = 0; int xtId = 0; bool xtOn = false, xtTried = false; long long xtFires = 0;   // (2.15.0) the session chart's mouse price this chart was last redrawn for (0 = none); the 200 ms clock that looks for the session chart's mouse (calc comes only every few seconds)
    long long xsPollMs = -100000, xsInvMs = -100000; bool xsDrawn = false;   // (2.14.0) the session chart's mouse price (LRA_XHS_): the post redrawn for, the last look / redraw, a line drawn
    float xhPx = 0; long long xhMs = -100000;   // (2.7.3) the last mouse price posted (LRA_XHP_)   // (2.7.1) the SR candles on the banner board (LRA_SRT_), re-set on change or every 10 s   // (2.4.2) the SR badges' rectangles on the banner board (LRA_SRX_), re-set on change or every 10 s
    std::string cbbKey, cbbVal; long long cbbMs = -100000;   // (1.32.0) the bottom Cob box's rectangle on the banner board (LRA_CBB_), re-set on change or every 20 s
    std::map<long long, pof::FpBar> fp; std::map<long long, std::pair<std::string, std::string> > ofAt; long long ofMs = -100000; size_t ofN = 0;   // (1.47.0) footprint per closed bar (newest 3000) and the letters per bar
    pof::Book book; long long bookMs = -100000; std::string bookWhy = "not read yet"; long long bookSize = -1;   // (1.47.0) the nightly order-book letters
    long long fdK = LLONG_MIN, fpMs = -100000, pwfMs = -100000, tcK = LLONG_MIN; int fdCol = 0, fpCol = 0, tcD = 0, tcH = 0; std::string pwfKey;   // (2.0.7) the forming candle's pin (swcFormPin), the Trend row while the market is closed
    swc::AlignCache alC; long long pwrMs = -100000, pwrK = LLONG_MIN; int pwrSt = 0, m3St = 0; std::string pwrKey;   // m3St: (2.17.6) the 30-minute candles' colour (the Trend row's third arrow), once per closed candle
    aln::Tl tl; bool tlOk = false; long long alMs = -100000; int alD = 0, al3 = 0, alM3 = 0;   // (2.0.0) the 3-minute chart's rotations-in-sync timeline (its signals are judged by it; posted as LRA_ALN_<MKT>) and the Align row's colours
    std::vector<std::pair<long long, int> > stH; int hD = 0;   // (2.0.0) the 3-hour chart: each closed candle's 3-MA colour at its close (by its END time) and the daily colour now
    aln::Hist hisD, hisH; bool hisLoaded = false; std::string hisMkt, alnPosted, alnClaim; long long hisWMs = -100000; bool hisDirty = false, alnWriter = false; int hisFails = 0; long long hdS = LLONG_MIN;   // alnClaim / alnWriter: (second review M2) one writer per market; hdS: (second review L1) the 3-hour chart's session of its last daily read   // (2.0.0 review H1 / M2) the colours the signals were judged by: frozen once used, kept across replays; 3-minute charts: in lsFlexLevels\SweepCob\align-<MKT>.txt
    std::vector<std::pair<long long, int> > hisDv;   // (2.0.0 review H1) the 3-hour chart: its daily history as a sorted list (the gate's binary search)
    std::map<long long, aln::Ov> ovH; std::vector<aln::Ov> ovDv; long long ovK = LLONG_MIN;   // (2.0.5) the overrides (swc::alOverrides): the first flip of a period kept; ovDv = the 3-hour chart's days (sorted)
    aln::Reader alnR;   // (2.0.0 review M4) the Price Wave pane: the 3-minute chart's post (its Cob / Lvp tags)
    swc::HrCache hrC; swc::LegWalk h30C, h4C, dayC; int alDn = 0, al4n = 0; aln::Tl tl4; int tcM = 0, tc4 = 0; std::string phPost; aln::Tl tl1; bool tl1Ok = false; std::string aln1Posted; swc::HrReader alnR1;   // (2.12.9, Rassul 13:45 "update the 3hr rotatin to instead be the hourly") the hourly timeline the 3-minute chart's signals are judged by (posted as LRA_ALN1_<MKT> for the pane)
    long long gen = 0;   // (1.99.7 review H1) +1 at every new market / bar size / replay: the closed-candle colours are worked out again
    ~SWState() { if (!pwrKey.empty()) bb::bbSet(pwrKey, std::string()); swcAlnFinal(*this); }   // (2.0.0 review L3) + the LRA_ALN_ post   // (review L) the indicator removed: its post goes with it   // (1.99.7) the Align read's daily / 3-hour walk (3-minute charts); the last rotation post (3-hour / daily charts)
    swc::Engine V; bool vOk = false; long long vMs = -100000; size_t vN = 0; double vH = 0, vL = 0, vC = 0, vV = -1;   // (1.3.0) the live view (swc::liveView), rebuilt in calc when the bars / the forming bar changed, at most every 250 ms
};

static long long swcSteady() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }   // (1.90.0 review) = the column's lqMs clock
static long long swcMs() {
#if defined(_WIN32)
    return (long long)GetTickCount64();
#else
    return (long long)(std::clock() * 1000.0 / CLOCKS_PER_SEC);
#endif
}
static short swcC(int v) { return (short)(v < -32000 ? -32000 : v > 32000 ? 32000 : v); }
static std::string swcFlex() { const char* up = std::getenv("USERPROFILE"); return up && *up ? std::string(up) + SWC_SEP "InvestorRT" SWC_SEP "rtx" SWC_SEP "lsFlexLevels" : std::string(); }

class SWC_CLASS : public cppExtension {
public:
    SS_SAFE_DIALOG(SWC_CLASS, SWC_NAME)
    SWC_CLASS() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }          // no settings
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    virtual int mouse(RTX_EVENT* e);   // (2.7.3) the price under the mouse, for the session pane
    HostSlot<SWState> slot_;
    void clear() { SWState* S = slot_.get(this, false); if (S) { xhsStop(*S); for (std::string* k : { &S->rsbKey, &S->srbKey, &S->cbbKey, &S->ecfKey, &S->lwKey, &S->bsgKey, &S->swgKey, &S->srxKey, &S->srtKey, &S->brtKey }) if (!k->empty()) bb::bbSet(*k, std::string()); } slot_.release(this); }   // (2.15.0) the clock stops before the state goes; (2.15.2) its boxes leave the banner board
    virtual int timer(RTX_EVENT* e);   // (2.15.0)
    static std::map<int, SWState*>& xhsTimers() { static std::map<int, SWState*> m; return m; }
    void xhsStart(SWState& S); void xhsStop(SWState& S); void xhsPoll(SWState& S);
    void pump();
    bool askPocs(SWState& S);   // (2.29.0)
    bool identify(SWState& S);
    void feed(SWState& S);
    void tuneRead(SWState& S);
    void status(SWState& S);
    void record(SWState& S);
    void live(SWState& S);
    void cobBoxPublish(SWState& S);
    void alignRead(SWState& S);   // (2.0.0)
    void srhPublish(SWState& S, long long ms);
    void wavePoc(SWState& S);
    void wavePocAll(SWState& S);
    void wavePocQuiet(SWState& S);   // (2.70.1)
    void lwStep(SWState& S);   // (2.25.0)
    void bsStep(SWState& S);   // (2.50.0)
    void barPocFill(SWState& S);   // (2.27.0)
    void pocFill(SWState& S);
    void lpcRead(SWState& S);   // (1.90.0)
    void recTests(SWState& S);   // (1.90.0)
    void tlKeepSync(SWState& S);   // (1.90.0 review)
    void tgcRead(SWState& S);   // (1.93.0)
    void tgKeepSync(SWState& S);   // (1.93.0)
    void htlRead(SWState& S);   // (1.99.3)
    void deltaFill(SWState& S);   // (1.99.4)
    void h30Fill(SWState& S);   // (2.12.6)
    void bgParm(SWState& S);   // (2.65.1)
#if defined(SWC_ZIG) && !defined(SWC_HTF)
    virtual int parmsInit(unsigned int iVersion);   // (2.65.1)
#endif
    void orderFlow(SWState& S);
    void cobBoxDraw(SWState& S, const RCT& pane, int lastX);
#if defined(SWC_ZIG) && !defined(SWC_HTF)
    void warnLines(SWState& S, long long clock, long long ms);   // (2.34.0)
#endif
    long long localSec(RTDATE d);
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) {
#if defined(SWC_ZIG) && !defined(SWC_HTF)
    setParameterVersion(2);   // (2.65.1) 1 -> 2: parmsInit puts every chart saved before on "on, hourly" once
    setBoolParameter("Background candles", true);   // (2.12.8: was "30-min candles")   // (2.12.6, Rassul 2026-12-19 09:36 CT) parameter 0: the 30-minute candles behind the 3-minute ones (the first parameter: appended, no version bump)
    setListParameter("Candle period", 1, "30-min;60-min;4-hour", 0, kParmAppendSameLine);   // (2.65.0) + 4-hour   // (2.12.8, Rassul 13:29 "ok.. lets use it") default 60-min (index 1)   // (2.12.7, Rassul 11:11 CT "having an hourly option for the 3 min chart backgrond instead of 30 min") parameter 1 (appended): 30 or 60-minute candles
#else
    setParameterVersion(1);
#endif
    return RTX_OK; }
int cppExtension::done(void) { static_cast<SWC_CLASS*>(this)->clear(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<SWC_CLASS*>(this)->clear(); return RTX_OK; }
int cppExtension::calc(int) { SWC_CLASS* me = static_cast<SWC_CLASS*>(this); try { me->pump(); } catch (...) {} return RTX_OK; }

long long SWC_CLASS::localSec(RTDATE d) {
    struct tm t; std::memset(&t, 0, sizeof t);
    if (!getLocaltime(d, &t) || t.tm_mon < 0 || t.tm_mon > 11 || t.tm_mday < 1 || t.tm_mday > 31) return 0;
    long long y = t.tm_year + 1900; const unsigned m = (unsigned)t.tm_mon + 1, dd = (unsigned)t.tm_mday;
    y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dd - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long long days = era * 146097 + (long long)doe - 719468;
    return days * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
}

bool SWC_CLASS::identify(SWState& S) {
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); std::string mkt = rs ? rs : "";
    for (char& c : mkt) if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = '_';
    const char* sy = getSymbol(); const std::string sym = sy ? sy : "";
    int spb = getSecondsPerBar(); if (spb < 0) spb = 0;
#ifdef SWC_DAILY
    if (spb <= 0) spb = 86400;   // (1.99.7) a daily chart whose seconds per bar IRT does not give: a day
#endif
    double tick = (double)getProperty(SYM_TICKINCR);
    if (!std::isfinite(tick) || !(tick > 0) || tick >= 1000) return false;
    if (mkt.empty() || spb <= 0) return false;
    const long long tk = std::llround(tick * 1e9);
    if (!S.keyed || mkt != S.mkt || sym != S.sym || spb != S.spb || tk != S.tickKey) {
        swcAlnFinal(S);   // (second review L3) the old market's used colours written, its post and writer claim released
        S.tlOk = false; S.E.dhT.reset(); S.tl1Ok = false; S.tl1 = aln::Tl(); S.hrC = swc::HrCache(); S.h30C = swc::LegWalk(); S.h4C = swc::LegWalk(); S.dayC = swc::LegWalk(); S.tl4 = aln::Tl(); S.E.h4T.reset(); S.E.m3T.reset(); S.m3St = 0; S.alnR1 = swc::HrReader(); S.alMs = -100000; S.hisD.clear(); S.hisH.clear(); S.hisLoaded = false; S.hisDirty = false; S.hisDv.clear(); S.alnR = aln::Reader(); S.stH.clear(); S.hdS = LLONG_MIN; S.ovH.clear(); S.ovDv.clear(); S.ovK = LLONG_MIN;   // (2.0.0 review L1) no timeline of the old market / bar size
        S.klv.clear(); S.klvIn.clear(); S.klvFile = false; S.klvDirty = false; S.klvMs = -100000; S.klvLd = -1; S.klvTry = -100000; S.klvGen = -1; S.refeed = false; S.E.L3.reset();   // (2.21.0) another contract: its own levels
        S.mkt = mkt; S.sym = sym; S.spb = spb; S.tick = tick; S.tickKey = tk; S.keyed = true; S.htlPost.clear(); S.htlPostSym.clear(); S.dl.clear(); S.dlTry.clear(); S.dt.clear(); S.h30poc.clear(); S.h30try.clear(); S.h30acc.clear(); S.h30accK = LLONG_MIN;   /* (1.99.4) another contract / bar size: its deltas; (2.12.6) its 30-minute POCs */ S.recArmMs = swcSteady(); S.testLoaded = false; S.tlKeep.clear(); S.keepHave.clear(); S.tlKeepPath.clear(); S.lpcSeen = false;
        ++S.gen; S.E.htfMode = SWC_HTF_ON; S.known = S.E.setMarket(mkt, tick, spb); S.raw.clear(); S.off = 0; S.haveForm = false; S.lastStatus.clear(); S.vOk = false; S.recW = 0; S.recLoaded = false;
        S.bsT0 = 0; S.bsZone = 0; S.lwSeen = false; S.bsNow[0] = S.bsNow[1] = swc::BsZ(); S.bsClk = swc::BsClock(); S.sess.clear(); S.sessT = -1; S.bsZ.clear(); S.bsNm.clear(); S.bsRec.clear(); S.bsPath.clear(); S.bsMs = -100000; S.bsSeenT = 0; S.bsN = (size_t)-1; S.bsgT = S.bsgEnd = 0; S.swgN = 0; S.swgAtr = 0;   // (2.50.0; 2.54.0)
        S.wpAll.clear(); S.wpAllN = (size_t)-1; S.wp = swc::WavePoc();   // (2.28.0 review) the old contract's profiles: its candles can have the same times
        S.fp.clear(); S.ofAt.clear(); S.ofN = 0; S.ofMs = -100000; S.book = pof::Book(); S.bookSize = -1; S.bookMs = -100000;
        S.srhBS.clear(); S.srhKeys.clear(); S.srhKeyMs = -100000; S.srhPar = srh::Par(); S.srhParMs = -100000; S.srhRun = srh::Run(); S.ssm.reset(); S.bsrM.clear(); S.bsrPrevM.clear(); S.bsrPast.clear(); S.bsrOn = false; S.bsrN = (size_t)-1; S.bsrLastT = 0; S.bsrKeyMs = LLONG_MIN; S.bsrSS = LLONG_MIN; S.bsrInfo.clear();   // (1.54.1 review) another market / contract / bar size: no candle volumes, levels or stop run carried over (the volume cache is keyed by bar time, which overlaps)
        // (1.48.0 review) another market / bar size: no letters carried over (bar times overlap)
    }
    return true;
}

// (1.1.0) the nightly's tuned thresholds (lra.sweepcob_score -> lsFlexLevels\LRA-SweepCobTune-<MKT>.csv), looked at every 30 s; bounded
// read (4 KiB / 16 lines); a missing / garbled / other-market file = his defaults 1.8 / 0.7. A changed value replays the bars once.
void SWC_CLASS::tuneRead(SWState& S) {
    const long long now = swcMs(); if (now - S.tuneMs < 30000 && now >= S.tuneMs) return; S.tuneMs = now;
    double cob = swc::COB_DR, lvp = swc::LVP_DR; std::string why = "no file"; bool on = false;
    const std::string flex = swcFlex();
    if (!flex.empty() && !S.E.mkt.empty()) {
        std::ifstream f((flex + SWC_SEP "LRA-SweepCobTune-" + S.E.mkt + ".csv").c_str(), std::ios::binary);
        if (f) { std::vector<std::string> L; std::string ln; size_t bytes = 0; bool big = false;
            while (std::getline(f, ln)) { bytes += ln.size() + 1; if (bytes > 4096 || L.size() >= 16) { big = true; break; } L.push_back(ln); }
            double c = 0, l = 0;
            if (big) why = "file too big"; else if (swc::tune(L, S.E.mkt, c, l, why)) { cob = c; lvp = l; on = true; } }
    }
    S.tuneWhy = why; S.tuneOn = on;
    if (std::fabs(cob - S.E.cobDr) > 1e-9 || std::fabs(lvp - S.E.lvpDr) > 1e-9) {
        ++S.gen; S.E.cobDr = cob; S.E.lvpDr = lvp; S.E.htfMode = SWC_HTF_ON; S.known = S.E.setMarket(S.mkt, S.tick, S.spb); S.raw.clear(); S.off = 0; S.lastStatus.clear(); S.recArmMs = swcSteady(); S.vForce = true; }   // (1.94.2 review) + the live view rebuilt with the new thresholds
}

// (2.21.0) the session levels between the charts of one contract (KeyLvPost.h): the 3-minute chart posts and keeps them, a higher time frame chart reads them
#if !defined(SWC_DAILY) && (defined(SWC_HTF) || defined(SWC_ZIG))
static inline std::string swcKlvPath(const std::string& sym) { const std::string flex = swcFlex(), c = klp::clean(sym); return flex.empty() || c.empty() ? std::string() : flex + SWC_SEP "SweepCob" SWC_SEP "keylv-" + c + ".txt"; }
// 1 = read, 0 = no file, -1 = there but it cannot be opened now (try again; never write over it), -2 = garbled
static inline int swcKlvLoad(const std::string& sym, klp::Map& M) {
    M.clear(); const std::string p = swcKlvPath(sym); if (p.empty()) return -1; std::ifstream f(p.c_str(), std::ios::binary);
#if defined(_WIN32)
    if (!f) { if (::GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES) return -1; const DWORD e = ::GetLastError(); return e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND ? 0 : -1; }
#else
    if (!f) { struct stat st; return ::stat(p.c_str(), &st) == 0 ? -1 : 0; }
#endif
    std::string t; char b[4096]; while (f && t.size() <= 65536) { f.read(b, sizeof b); t.append(b, (size_t)f.gcount()); } if (f.bad()) return -1;
    return t.size() <= 65536 && klp::fileParse(t, sym, M) ? 1 : -2; }
#endif
#if defined(SWC_HTF) && !defined(SWC_DAILY)
static void swcKlvRead(SWState& S) {
    if (S.sym.empty() || S.spb < 1800 || S.spb > 14400) { S.E.L3.reset(); return; }
    const long long ms = swcSteady(); if (S.E.L3 && ms - S.klvMs < 1000 && ms >= S.klvMs) return; S.klvMs = ms; bool ch = false;
    if (!S.klvFile) { klp::Map F; const int r = swcKlvLoad(S.sym, F); S.klvFile = r != -1; if (r == 1) { klp::merge(F, S.klv); ch = klp::merge(S.klv, F); } }   // once: the days kept (this chart can be drawn before the 3-minute one after a restart)
    std::string v; if (bb::bbGet(bb::key("LRA_KLV_", S.sym, 0, std::string()), v) && v != S.klvIn) { S.klvIn = v; klp::Map M; if (klp::decode(v, M) && klp::merge(S.klv, M)) ch = true; }
    if (ch || !S.E.L3) { bool walk = false; for (const auto& s : S.E.L) { const auto a = S.klv.find(s.first); const bool h0 = S.E.L3 && S.E.L3->count(s.first), h1 = a != S.klv.end(); walk = walk || !S.E.L3 || h0 != h1 || (h1 && S.E.L3->at(s.first) != a->second); }
        S.E.L3 = std::make_shared<const klp::Map>(S.klv); S.vForce = true; if (walk && !S.raw.empty()) S.refeed = true; } }   // (review 5) walked again only when a day already on the chart changed (not for today's at the open)
#endif
#if defined(SWC_ZIG) && !defined(SWC_HTF)
static void swcKlvPost(SWState& S) {
    if (S.spb != 180 || S.sym.empty() || S.E.L.empty()) return;
    const long long ms = swcSteady(); const long last = S.E.L.rbegin()->first;
    const bool nu = S.klvGen != S.gen || S.klvN != S.E.L.size() || S.klvS != last;   // new levels (a new day session, a replay)
    bool post = nu;
    if (!S.klvFile && (S.klvLd < 0 || ms - S.klvLd >= 30000 || ms < S.klvLd)) { S.klvLd = ms; klp::Map F; const int r = swcKlvLoad(S.sym, F);   // (review 2) a file that cannot be opened now is never written over: tried again every 30 s
        if (r != -1) S.klvFile = true; if (r == 1) { klp::merge(F, S.klv); if (F != S.klv) { S.klv.swap(F); post = true; } } if (r == -2) { const std::string p = swcKlvPath(S.sym); std::remove((p + ".bad").c_str()); std::rename(p.c_str(), (p + ".bad").c_str()); } }
    if (nu) { S.klvGen = S.gen; S.klvN = S.E.L.size(); S.klvS = last; klp::Map P = klp::pick(S.E.L);
        // (review 1) a history that starts a few candles after 5 PM (KeyLevelsLogic takes 15 minutes as the open): that session's overnight high / low can miss them - not posted
        for (const auto& c0 : S.E.cls) if (c0.kind != svl::NONE) { if (c0.startSec != 17 * 3600) { const auto q = P.find(c0.sess); if (q != P.end()) { q->second.erase("ONH"); q->second.erase("ONL"); } } break; }
        if (klp::merge(S.klv, P)) S.klvDirty = true; }
    if (post) bb::bbSet(bb::key("LRA_KLV_", S.sym, 0, std::string()), klp::encode(S.klv));   // left in place when this chart closes: a finished session's levels never change
    if (S.klvFile && S.klvDirty && (ms - S.klvTry >= 30000 || ms < S.klvTry)) { S.klvTry = ms; const std::string hp = swcKlvPath(S.sym); if (hp.empty()) return;
        char tag[32]; std::snprintf(tag, sizeof tag, ".tmp%llx", (unsigned long long)(uintptr_t)&S); const std::string tmp = hp + tag; bool ok = false;
#if defined(_WIN32)
        ::CreateDirectoryA((swcFlex() + SWC_SEP "SweepCob").c_str(), nullptr);
#endif
        { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (f) { f << klp::fileText(S.sym, S.klv); f.flush(); ok = f.good(); } }
#if defined(_WIN32)
        if (ok && !::MoveFileExA(tmp.c_str(), hp.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) { ok = false; std::remove(tmp.c_str()); }
#else
        if (ok && std::rename(tmp.c_str(), hp.c_str()) != 0) { ok = false; std::remove(tmp.c_str()); }
#endif
        if (ok) S.klvDirty = false; else ++S.hisFails; } }
#endif
// closed bars in order, each once; a changed history, or more than MAX_BARS fed, = a replay of the newest KEEP_BARS
static void swcCpocHook(SWState& S, int closed);   // (2.10.0) below, after the volume-at-price readers
void SWC_CLASS::feed(SWState& S) {
    const long n = getBarCount(); if (n < 3) return;
    RTARRAYI times(barDateTime); RTARRAY op(barOpen), hi(barHigh), lo(barLow), cl(barClose); RTARRAYI vo(barVolume);
    if ((long)times.count < n || (long)op.count < n || (long)hi.count < n || (long)lo.count < n || (long)cl.count < n) return;
    const bool haveVol = (long)vo.count >= n;
    const int closed = (int)n - 1;                                       // the forming bar never decides anything
    const int fed = (int)S.raw.size();
    bool replay = false;
    if (fed > 0) { const int lastIdx = S.off + fed - 1;
        if (lastIdx >= closed || (RTDATE)times[lastIdx] != S.raw.back() || (RTDATE)times[S.off] != S.raw.front()) replay = true; }
    if (fed >= swc::MAX_BARS) replay = true;
    if (S.refeed) { S.refeed = false; replay = true; }   // (2.21.0) new session levels: the candles walked again with them
    if (replay) { ++S.gen; S.dl.clear(); S.dlTry.clear(); S.h30poc.clear(); S.h30try.clear(); S.h30acc.clear(); S.h30accK = LLONG_MIN; S.E.htfMode = SWC_HTF_ON; S.known = S.E.setMarket(S.mkt, S.tick, S.spb); S.raw.clear(); S.recArmMs = swcSteady(); S.vForce = true; }   // (1.94.2 review) the live view is rebuilt from the new bars (a replay can keep the bar count and the forming candle)
    if (S.raw.empty()) S.off = std::max(0, closed - swc::KEEP_BARS);
    auto bar = [&](int i, swc::Bar& b) {
        b.t = localSec((RTDATE)times[i]); b.o = op[i]; b.h = hi[i]; b.l = lo[i]; b.c = cl[i]; b.v = haveVol ? (double)vo[i] : 0;
        if (!std::isfinite(b.h) || !std::isfinite(b.l) || !std::isfinite(b.c) || !std::isfinite(b.o)) { b.h = b.l = b.o = b.c = S.E.B.empty() ? 0 : S.E.B.back().c; }
        if (b.h < b.l) std::swap(b.h, b.l);
    };
    int budget = 20000;                                                  // never more than one replay's worth per pass
    if (replay || S.raw.empty()) S.stH.clear();
    swcCpocHook(S, closed);   // (2.10.0) the candle-POC reader for the universal trigger's 6th condition (price-chart builds only)
    for (int i = S.off + (int)S.raw.size(); i < closed && budget-- > 0; ++i) { swc::Bar b; bar(i, b); S.E.addBar(b); S.raw.push_back((RTDATE)times[i]);
#if defined(SWC_HTF) && defined(SWC_ZIG) && !defined(SWC_DAILY)
        S.stH.push_back(std::make_pair(b.t, swc::closedMa(S.E)));   // (2.0.0) the colour this candle closed with (the 3H of its own signals)
        if (S.stH.size() > (size_t)swc::MAX_BARS + 200) S.stH.erase(S.stH.begin(), S.stH.begin() + 200);   // (review L2) as many as the engine holds
#endif
    }
#if defined(SWC_ZIG) && !defined(SWC_DAILY)
    if (askPocs(S)) S.vForce = true;
#endif
    swc::Bar fb; bar(closed, fb); S.formBar = fb; S.haveForm = true;
}

// (2.23.2) the candles that pass everything but had no POC: as lsRangeRead, every 5 s, each 60 times at most; (2.29.0) from calc and from draw
bool SWC_CLASS::askPocs(SWState& S) {
#if defined(SWC_ZIG) && !defined(SWC_DAILY)
    if (S.E.rr.pend.empty() || !S.E.cpocAt) return false;
    const long long ms = swcSteady(); if (S.pocTryMs != 0 && ms - S.pocTryMs < 5000 && ms >= S.pocTryMs) return false;
    S.pocTryMs = ms; return rgr::rePoc(S.E.rr, swc::RAcc{ S.E.B, S.E.tick, &S.E.cpocAt }, S.E.tick, S.vapFloor - S.off);
#else
    (void)S; return false;
#endif
}

// the status file (the pane only): written when its text changed, at most every 30 s; .tmp then rename
void SWC_CLASS::status(SWState& S) {
#if !defined(SWC_ZIG) && !defined(SWC_HTF)   // (1.83.0) the HTF panes: no status file (it is the 3-min pane's)
    const long long now = swcMs(); if (now - S.statusMs < 30000 && now >= S.statusMs) return;
    const std::string flex = swcFlex(); if (flex.empty() || S.mkt.empty()) return;
    int ntl = 0, ntg = 0; { const swc::Engine& D = S.vOk ? S.V : S.E; for (const swc::Wave& w : D.W) { if (w.tlpoc) ++ntl; if (w.tgp >= 0) ++ntg; } }
    const std::string text = swc::statusText(S.E, S.sym) + "TUNE," + (S.tuneOn ? "nightly file" : "defaults (" + S.tuneWhy + ")") + "\nSTATUS_WRITE_FAILS," + std::to_string(S.statusFails) + "\n"
        + "TLPOC,Liquidity column LPoc " + (S.E.lpf.dir ? std::to_string(S.E.lpf.h.size()) + " changes, origin " + std::to_string(S.E.lpf.org) + ", allowance " + std::to_string(S.E.lpf.tolAtr) + " ATR" : S.lpcWhy) + ",TLpoc badges " + std::to_string(ntl) + ",kept " + std::to_string(S.tlKeep.size()) + ",tests file fails " + std::to_string(S.testFails) + "\n"   // (1.90.0)
        + "SR_BADGES," + [&]() { std::string v; return bb::bbGet(std::string("LRA_BSR_") + S.E.mkt + "_" + std::to_string(S.spb), v) ? v : std::string("no price-chart line yet (Price Wave on the price chart publishes it)"); }() + "\n"
        + "WARN_LINE," + [&]() { std::string v; return bb::bbGet(std::string("LRA_WLN_") + S.E.mkt + "_" + std::to_string(S.spb), v) ? v : std::string("no RS box yet (Price Wave on the price chart draws it)"); }() + "\n"   // (2.34.0)
        + "BUY_SELL," + [&]() { std::string v; return bb::bbGet(std::string("LRA_BSL_") + S.E.mkt + "_" + std::to_string(S.spb), v) ? v : std::string("no price-chart line yet (Price Wave on the price chart publishes it)"); }() + "\n"   // (2.50.0)
        + "PHASE," + [&]() { std::string v; return bb::bbGet(std::string("LRA_PHC_") + S.E.mkt + "_" + std::to_string(S.spb), v) ? v : std::string("no price-chart line yet"); }() + "\n"   // (2.67.0) markdown / markup and what it is made of
        + "BACKGROUND," + [&]() { std::string v; return bb::bbGet(std::string("LRA_BGC_") + S.E.mkt + "_" + std::to_string(S.spb), v) ? v : std::string("no price-chart line yet"); }() + "\n"
        + "BACKGROUND_HTF," + [&]() { std::string v; return bb::bbGet(std::string("LRA_BGC_") + S.E.mkt + "_HTF", v) ? v : std::string("no 4-hour chart line yet"); }() + "\n"   // (2.68.0) the 4-hour chart: the daily candles   // (2.65.0) the background candles: on / off, their period, how many have a POC
        + "HTF_LEVELS,4-hour P / LPoc " + (S.htl.ok ? "P " + std::to_string(S.htl.P) + " LPoc " + std::to_string(S.htl.lpoc) + " ATR " + std::to_string(S.htl.atr) : S.htlWhy) + "\n"   // (1.99.3)
        + "TGPOC,Liquidity column TgPoc " + (S.E.tgf.dir ? std::to_string(S.E.tgf.h.size()) + " changes, origin " + std::to_string(S.E.tgf.org) : S.tgcWhy) + ",TgPoc badges " + std::to_string(ntg) + ",kept " + std::to_string(S.tgKeep.size()) + "\n";   // (1.93.0)
    S.statusMs = now; if (text == S.lastStatus) return;
    const std::string path = flex + SWC_SEP "SweepCob.status-" + S.E.mkt + "-" + std::to_string(S.spb) + ".txt", tmp = path + ".tmp";
    bool ok = false; { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (f) { f << text; f.flush(); ok = f.good(); } }
#if defined(_WIN32)
    if (ok && !::MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) { ok = false; std::remove(tmp.c_str()); }
#else
    if (ok && std::rename(tmp.c_str(), path.c_str()) != 0) { ok = false; std::remove(tmp.c_str()); }
#endif
    if (ok) S.lastStatus = text; else ++S.statusFails;
#else
    (void)S;
#endif
}

// (1.6.0) the Price Wave Cob record for the MQ Reader (swc::recLines): appended once per decided Cob, never rewritten; pane build only
void SWC_CLASS::record(SWState& S) {
#if !defined(SWC_ZIG) && !defined(SWC_HTF)   // (1.83.0) the HTF panes: no Cob record
    if (S.E.W.size() == S.recW && S.recLoaded) return;
    const std::string flex = swcFlex(); if (flex.empty() || S.mkt.empty() || S.spb <= 0) return;
    const std::string dir = flex + SWC_SEP "SweepCob", path = dir + SWC_SEP + S.E.mkt + "-" + std::to_string(S.spb) + ".csv";
    if (!S.recLoaded || path != S.recPath) { S.recHave.clear(); S.recPath = path;
#if defined(_WIN32)
        ::CreateDirectoryA(dir.c_str(), nullptr);
#endif
        std::ifstream f(path.c_str(), std::ios::binary); std::string l; int n = 0;
        while (f && std::getline(f, l) && n < 200000) { ++n; if (l.rfind("COB,", 0) == 0) S.recHave.insert(std::strtoll(l.c_str() + 4, nullptr, 10)); }
        S.recLoaded = true; }
    std::string add; std::vector<long long> keys;
    for (size_t k = S.recW < S.E.W.size() ? S.recW : 0; k < S.E.W.size(); ++k) { const swc::Wave& w = S.E.W[k]; if (!w.cob) continue;
        const std::string t = swc::recLines(S.E, w); if (t.empty()) continue; const long long key = S.E.B[(size_t)w.conf].t;
        if (S.recHave.count(key)) { continue; }
        add += t; keys.push_back(key); }
    if (!add.empty()) { std::ofstream f(path.c_str(), std::ios::binary | std::ios::app); if (f) { f << add; f.flush(); if (f.good()) S.recHave.insert(keys.begin(), keys.end()); else { ++S.statusFails; return; } } else { ++S.statusFails; return; } }
    S.recW = S.E.W.size();
#else
    (void)S;
#endif
}

// (1.3.0, Rassul 2026-12-02 05:22-05:26 CT "repaint as necessary like wave volume", "show the signals live and repaint them as needed") the
// live view drawn by the pane and the ZigZag: a copy of the engine with the forming bar walked and the live tail split at its extreme
void SWC_CLASS::live(SWState& S) {
    if (!S.haveForm || S.E.B.size() < 2) { S.vOk = false; return; }
    const long long now = swcMs(); const swc::Bar& f = S.formBar;
    const bool same = !S.vForce && S.vOk && S.vN == S.E.B.size() && S.vH == f.h && S.vL == f.l && S.vC == f.c && S.vV == f.v;   // (1.94.2 review) + the volume: the live view's volume rules (pullback limit, Tpoc / TLpoc / Tor) read the forming candle's
    if (same) return;
    if (!S.vForce && S.vOk && S.vN == S.E.B.size() && now - S.vMs < 250 && now >= S.vMs) return;   // the same bars: at most 4 times a second
    S.V = swc::liveView(S.E, &f); S.vOk = true; S.vForce = false; S.vMs = now; S.vN = S.E.B.size(); S.vH = f.h; S.vL = f.l; S.vC = f.c; S.vV = f.v;
}

// (1.9.0, Rassul 2026-12-02 11:57-12:20 CT, the Cob box) this market's line for the box on every chart: its session's up / down waves
// (ticks) and its Cobs (the live view), shared through the IRT process (no files), at most once a second; the ZigZag of a 3-minute
// chart only (one producer per market)
#ifdef SWC_ZIG
// (1.38.0) IRT's volume at price, read behind an exception guard (no C++ object with a destructor in these frames - MSVC C2712)
static int swcVapStats(cppExtension::RTARRAYP* vap, int bar, cppExtension::BARSTATISTICS* st)
{
#if defined(_MSC_VER) || (defined(__clang__) && defined(_WIN32))
    __try {
#endif
#ifdef SWC_DAILY
        (void)vap; (void)st; (void)bar; return -2;   // (1.99.7 review L) lsPriceWaveDaily never asks IRT for the volume at price
#endif
        if (!vap || !st || bar < 0) return -2;
        std::memset(st, 0, sizeof(*st));
        if (vap->getBarStatistics(bar, *st) != RTX_OK) return -2;
        return st->prices < 0 ? -2 : st->prices;
#if defined(_MSC_VER) || (defined(__clang__) && defined(_WIN32))
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#endif
}
static int swcVapRows(cppExtension::RTARRAYP* vap, int bar, cppExtension::VOLPROFILE* rows, int count)
{
#if defined(_MSC_VER) || (defined(__clang__) && defined(_WIN32))
    __try {
#endif
#ifdef SWC_DAILY
        (void)vap; (void)bar; (void)rows; (void)count; return -2;   // (1.99.7 review L)
#endif
        if (!vap || count < 0 || (count > 0 && !rows)) return -2;
        for (int i = 0; i < count; ++i) { std::memset(&rows[i], 0, sizeof(rows[i])); if (vap->getVolumeProfile(bar, i, rows[i]) != RTX_OK) return -2; }
        return count;
#if defined(_MSC_VER) || (defined(__clang__) && defined(_WIN32))
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
#endif
}
// (1.99.6, Rassul 2026-12-15 16:36 CT "why is linnsofit irt crashing.. fix it .. and check for memory leaks and see if there is any code you made that is crashing it .. and fix") THE VOLUME-AT-PRICE REACH. IRT froze twice on 12-15 (3:0x PM, 4:34 PM: every
// Rithmic connection "heartbeat quiet 43 s") while it downloaded months of ES / NQ ticks (admin\ESH7_155430_ticks.txt.bin 1.86 GB, NQH7_162727 371 MB):
// 1.99.4's delta fill asked for the volume at price of the last 600 candles - 75 days on a 3-hour chart - and IRT fetches the ticks of every candle
// asked for. Now no candle older than SWC_VAP_REACH candles is ever asked for (3-hour: 120 = 3 weeks, what the chart's profiles already use;
// 3-minute: 2000 = 4 days); such a candle counts as "not loaded" without calling IRT.
#ifdef SWC_HTF
static const int SWC_VAP_REACH = 120;
#else
static const int SWC_VAP_REACH = 2000;
#endif
static int swcVapAt(const SWState& S, int j, cppExtension::RTARRAYP* vap, cppExtension::BARSTATISTICS* st)
{   // j = the engine's candle index (the chart's = j + S.off)
    if (j < (int)S.E.B.size() - SWC_VAP_REACH) return -3;
    return swcVapStats(vap, j + S.off, st);
}
#endif
// (2.10.0, Rassul 2026-12-18 11:39 CT "for bullish , price needs to close above the poc of the candle and vice versa for bearish", 12:1x "Skip the POC
// check" when not loaded) the universal trigger's 6th condition: the engine asks for candle j's volume POC only when that candle passed the other 5
// (RangeRLogic 1.2.0); read from IRT's volume at price (BARSTATISTICS vpoc) for candles inside the reach (SWC_VAP_REACH from the last closed candle:
// 3-minute 2000, 3-hour 120 - the freeze lesson of 1.99.6), else NAN = not known = the check is skipped. Price-chart builds only (they have the
// volume at price); the panes and the daily build skip it.
static void swcCpocHook(SWState& S, int closed)
{
#if defined(SWC_ZIG) && !defined(SWC_DAILY)
    S.vapFloor = std::max(0, closed - SWC_VAP_REACH); S.E.rr.pocMust = S.spb == 180;   // (2.23.2) the 3-minute chart, as the Range pane: no POC, no trigger
    if (S.E.cpocAt) return;
    SWState* sp = &S;
    S.E.cpocAt = [sp](int j) -> double {
        const int ci = j + sp->off;
        if (j < 0 || ci < sp->vapFloor) return NAN;
        ++sp->cpocReads; cppExtension::RTARRAYP vap(barVolumeProfile); cppExtension::BARSTATISTICS st;
        if (swcVapStats(&vap, ci, &st) > 0 && std::isfinite((double)st.vpoc) && st.vpoc > 0) return (double)st.vpoc;
        ++sp->cpocMiss; return NAN; };
#else
    (void)S; (void)closed;
#endif
}
// (1.99.4) each closed candle's delta (buy - sell volume from IRT's volume at price) for the last DELTA_BARS candles, by its end time: read once per
// candle (at most 200 reads a pass; a candle whose volume at price is not loaded yet is retried on the next pass); the delta arrows read it
// (1.99.6) 3-hour: the last 40 candles (was 600 = 75 days of ticks); 3-minute: 300; 60 reads a pass; a candle not loaded is tried 3 times, a pass
// with failures waits 30 s (was 10 tries, 5 s)
#ifdef SWC_HTF
static const int SWC_DELTA_BARS = 40;
#else
static const int SWC_DELTA_BARS = 300;
#endif
void SWC_CLASS::deltaFill(SWState& S) {
#ifdef SWC_ZIG
    const int n = (int)S.E.B.size(); if (n < 2) return;
    const long long ms = swcSteady(); if (S.dlFailed && ms - S.dlMs < 30000 && ms >= S.dlMs) return;   // (review S4) after a pass with failed reads: again in 5 s
    S.dlMs = ms; S.dlFailed = false;
    const int from = std::max(0, n - SWC_DELTA_BARS);
    { const long long t0 = S.E.B[(size_t)from].t; S.dl.erase(S.dl.begin(), S.dl.lower_bound(t0)); S.dlTry.erase(S.dlTry.begin(), S.dlTry.lower_bound(t0)); }   // older candles go
    RTARRAYP vap(barVolumeProfile); int reads = 0;
    for (int i = n - 1; i >= from && reads < 60; --i) {   // the newest first
        const long long t = S.E.B[(size_t)i].t; if (S.dl.count(t)) continue;
        auto tr = S.dlTry.find(t); if (tr != S.dlTry.end() && tr->second >= 3) continue;   // (review S4) given up on this candle
        ++reads; cppExtension::BARSTATISTICS st; const int c = swcVapAt(S, i, &vap, &st);
        if (c > 0 && st.buyVolume >= 0 && st.sellVolume >= 0) { S.dl[t] = (double)st.buyVolume - (double)st.sellVolume; if (tr != S.dlTry.end()) S.dlTry.erase(tr); }
        else { ++S.dtVapMiss; ++S.dlTry[t]; S.dlFailed = true; } }
#else
    (void)S;
#endif
}
// (2.12.6, Rassul 2026-12-19 09:36 CT "include the wick and a faint white line representing the poc of the cande too") each 30-minute bucket's POC
// for swc::h30Layout: the volume at price of its closed candles summed per tick, the busiest price (ties: the one nearest the bucket's middle).
// The last SWC_H30_BUCKETS buckets (2 days of 3-minute candles, inside SWC_VAP_REACH), the newest first, at most SWC_H30_READS candle reads a
// pass, a pass a second (5 s after a failed read); a bucket is read again only when it has a new closed candle (the forming one); a bucket
// whose candles' volume at price is not loaded is tried 3 times per candle count, then left without a line. Older buckets are dropped.
#if defined(SWC_ZIG) && !defined(SWC_DAILY)   // (2.68.0) the 4-hour chart too
static const int SWC_H30_BUCKETS = 96, SWC_H30_READS = 60;
static const double lvp_BAND = 0.5;   // (2.65.0) the PS / CR zones' depth in ATR = lvp::BAND_ATR (LevelsProfLogic.h)
#endif
// (2.65.1, Rassul 2026-12-30 19:50 CT "i did but i dont see the candles") the two settings of the background candles. IRT hands the chart's copy every control blank (isBoxChecked / getListIndex are real only in the settings
// window: BUILD-LESSONS 42 / 44), so 2.12.6 - 2.65.0 read "off, 30-min" on every chart whatever was ticked. IRT keeps the values with the indicator and gives them with getParameters (as lsSessionVWAP): B = the box, S = the list's
// index. Not readable, or a chart saved before the settings existed: on, hourly
struct SwcBgParms { RTBOOL on; short per; };
#if defined(SWC_ZIG) && !defined(SWC_HTF)
int SWC_CLASS::parmsInit(unsigned int iVersion) { if (iVersion >= 2) return RTX_OK; SwcBgParms p; std::memset(&p, 0, sizeof p); p.on = 1; p.per = 1; return saveParameters(&p, sizeof p, "BS") == RTX_OK ? RTX_OK : RTX_FAIL; }   // (as LiquidityColumn 1.25.0)
#endif
void SWC_CLASS::bgParm(SWState& S) {
#if defined(SWC_ZIG) && !defined(SWC_HTF)
    SwcBgParms p; std::memset(&p, 0, sizeof p); const bool ok = getParameters(&p, sizeof p, "BS", "1,1") == RTX_OK, okB = ok && (p.on == 0 || p.on == 1), okL = ok && p.per >= 0 && p.per <= 2;   // (review) each on its own: a bad period never puts an unticked box back on
    S.h30On = okB ? p.on == 1 : true; const long long hp = !okL || p.per == 1 ? 3600 : p.per == 2 ? swc::H4_P : 1800; S.bgWhy = okB && okL ? "settings read" : okB ? "period not readable (hourly)" : okL ? "box not readable (on)" : "settings not readable (on hourly)";
    if (hp != S.h30Per) { S.h30Per = hp; S.h30poc.clear(); S.h30try.clear(); S.h30acc.clear(); S.h30accK = LLONG_MIN; S.h30Ms = -100000; }   // (review) filled again at once
#elif defined(SWC_ZIG) && !defined(SWC_DAILY)
    S.h30On = true; S.h30Per = swc::DAY_P; S.bgWhy = "no setting";   // (2.68.0) the 4-hour chart: the daily candles
#else
    (void)S;
#endif
}
void SWC_CLASS::h30Fill(SWState& S) {
#if defined(SWC_ZIG) && !defined(SWC_DAILY)
    if (!S.h30On) return;
    const int n = (int)S.E.B.size(), per = S.E.perSec > 0 ? S.E.perSec : 180; if (n < 1 || !swc::h30Chart(S.E, S.h30Per) || !(S.tick > 0)) return;
    const long long ms = swcSteady(); if (ms - S.h30Ms < (S.h30Failed ? 5000 : 1000) && ms >= S.h30Ms) return;
    S.h30Ms = ms; S.h30Failed = false;
    const int nbk = S.h30Per == swc::DAY_P ? SWC_VAP_REACH / (int)(swc::DAY_P / per) : (int)(SWC_H30_BUCKETS * 1800LL / S.h30Per);   // (2.68.0) the days the volume at price reaches (20 on the 4-hour chart)   // (2.12.7) 2 days either way (30-min 96, 60-min 48, (2.65.0) 4-hour 12 buckets)
    const auto pick = [&S](const std::map<long long, double>& acc, double hi, double lo) { const double mid = (hi + lo) / 2.0; double best = -1, bp = 0;
        for (const auto& q : acc) { const double px = (double)q.first * S.tick; if (q.second > best + 1e-9 || (std::fabs(q.second - best) <= 1e-9 && std::fabs(px - mid) < std::fabs(bp - mid))) { best = q.second; bp = px; } } return bp; };
    RTARRAYP vap(barVolumeProfile); std::vector<cppExtension::VOLPROFILE> rows; int reads = 0, buckets = 0, i = n - 1;
    while (i >= 0 && buckets < nbk) {
        const long long k = swc::h30Key(S.E.B[(size_t)i].t, per, S.h30Per); int a = i; while (a > 0 && swc::h30Key(S.E.B[(size_t)a - 1].t, per, S.h30Per) == k) --a;
        const int cnt = i - a + 1; ++buckets;
        std::pair<int, int>& tr = S.h30try[k]; if (tr.first != cnt) tr = std::make_pair(cnt, 0);
        if (tr.second < 0 || tr.second >= 30) { i = a - 1; continue; }   /* (2.68.0 review) was 3: given up 10 s after a start, before the ticks of the older days were loaded - those candles had no POC until the next reload; now 2.5 minutes, as barPocFill's 30 */   // read with this many candles (-1) / given up for this candle count
        {   if (reads >= SWC_H30_READS) break;
            std::map<long long, double> acc; bool ok = true; double hi = S.E.B[(size_t)a].h, lo = S.E.B[(size_t)a].l;
            for (int j = a; j <= i && ok; ++j) { ++reads; hi = std::max(hi, S.E.B[(size_t)j].h); lo = std::min(lo, S.E.B[(size_t)j].l);
                cppExtension::BARSTATISTICS st; const int c = swcVapAt(S, j, &vap, &st);
                if (c <= 0 || c > 4000) { ok = false; break; }
                rows.resize((size_t)c); if (swcVapRows(&vap, j + S.off, &rows[0], c) != c) { ok = false; break; }
                for (int q = 0; q < c; ++q) { const double px = (double)rows[(size_t)q].price, v = (double)rows[(size_t)q].totalVolume;
                    if (std::isfinite(px) && px > 0 && std::isfinite(v) && v > 0) acc[(long long)std::llround(px / S.tick)] += v; } }
            if (ok && !acc.empty()) { S.h30poc[k] = pick(acc, hi, lo); tr.second = -1; if (buckets == 1) { S.h30acc.swap(acc); S.h30accK = k; S.h30accN = cnt; S.h30accH = hi; S.h30accL = lo; } }
            else { ++tr.second; S.h30Failed = true; } }
        i = a - 1; }
    // (2.65.0) the running candle: its closed candles' volume and the forming one's (one read a second), so its POC moves with price as an hourly chart's does
    if (S.haveForm && S.formBar.t > S.E.B[(size_t)n - 1].t) { const swc::Bar& fb = S.formBar; const long long k = swc::h30Key(fb.t, per, S.h30Per); int a = n; while (a > 0 && swc::h30Key(S.E.B[(size_t)a - 1].t, per, S.h30Per) == k) --a;
        const int cnt = n - a; if (cnt == 0 || (S.h30accK == k && S.h30accN == cnt)) { std::map<long long, double> acc; double hi = fb.h, lo = fb.l; if (cnt) { acc = S.h30acc; hi = std::max(hi, S.h30accH); lo = std::min(lo, S.h30accL); }
            cppExtension::BARSTATISTICS st; const int c = swcVapAt(S, n, &vap, &st);
            if (c > 0 && c <= 4000) { rows.resize((size_t)c); if (swcVapRows(&vap, n + S.off, &rows[0], c) == c) for (int q = 0; q < c; ++q) { const double px = (double)rows[(size_t)q].price, v = (double)rows[(size_t)q].totalVolume; if (std::isfinite(px) && px > 0 && std::isfinite(v) && v > 0) acc[(long long)std::llround(px / S.tick)] += v; } }
            if (!acc.empty()) S.h30poc[k] = pick(acc, hi, lo); } }
    if (i >= 0 && buckets >= nbk) { const long long old = swc::h30Key(S.E.B[(size_t)i].t, per, S.h30Per);
        S.h30poc.erase(S.h30poc.begin(), S.h30poc.upper_bound(old)); S.h30try.erase(S.h30try.begin(), S.h30try.upper_bound(old)); }
#else
    (void)S;
#endif
}
// (1.38.0) the Wave POC of the latest Rly / Cob: its candles' volume at price summed per tick, the POC at or beyond the 38.2% (swc::wavePocPick); rebuilt only
// when that wave changes, retried on each new bar while a candle's volume at price is missing; its end (a close through it) followed each new bar
void SWC_CLASS::wavePoc(SWState& S) {
#ifdef SWC_ZIG
    const swc::Engine& D = S.vOk ? S.V : S.E; const int k = swc::latestRlyCob(D);
    if (k < 0 || !(S.tick > 0)) { S.wp = swc::WavePoc(); return; }
    const swc::Wave& w = D.W[(size_t)k]; const long long ts = D.B[(size_t)w.s].t, te = D.B[(size_t)w.e].t;
    if (S.wp.ts == ts && S.wp.te == te && (S.wp.ok || S.wpBars == D.B.size())) { if (S.wp.ok && S.wpBars != D.B.size()) { S.wp.endBar = swc::wavePocEnd(D, S.wp, &S.wp.endWhy); S.wpBars = D.B.size(); } return; }
    swc::WavePoc P; P.ts = ts; P.te = te; P.s = w.s; P.e = w.e; P.dir = w.dir; P.org = w.dir > 0 ? D.B[(size_t)w.s].l : D.B[(size_t)w.s].h; P.ext = w.dir > 0 ? D.B[(size_t)w.e].h : D.B[(size_t)w.e].l;
    S.wpBars = D.B.size();
    if (w.e - w.s > 400) { P.why = "wave too long"; S.wp = P; return; }
    RTARRAYP vap(barVolumeProfile); std::map<long long, double> acc; std::vector<cppExtension::VOLPROFILE> rows;
    std::vector<std::vector<std::pair<long long, double> > > pb;   // (2.12.5) each candle's volume at price, for his walk-back P
    for (int j = w.s; j <= w.e; ++j) { pb.emplace_back();
        cppExtension::BARSTATISTICS st; const int n = swcVapAt(S, j, &vap, &st);
        if (n <= 0 || n > 4000) { P.why = "volume at price not loaded yet"; S.wp = P; return; }
        rows.resize((size_t)n); if (swcVapRows(&vap, j + S.off, &rows[0], n) != n) { P.why = "volume at price not loaded yet"; S.wp = P; return; }
        for (int i = 0; i < n; ++i) { const double px = (double)rows[(size_t)i].price, v = (double)rows[(size_t)i].totalVolume;
            if (std::isfinite(px) && px > 0 && std::isfinite(v) && v > 0) { const long long tk = (long long)std::llround(px / S.tick); acc[tk] += v; pb.back().push_back(std::make_pair(tk, v)); } } }
    P.rows.reserve(acc.size()); for (const auto& q : acc) P.rows.push_back(std::make_pair((double)q.first * S.tick, q.second));
    swc::wavePocWalk(P, pb, S.tick); P.endBar = swc::wavePocEnd(D, P, &P.endWhy); S.wp = P;   // (2.12.5) his walk-back P (was wavePocPick)
#else
    (void)S;
#endif
}

// (1.47.0) the order-flow letters for the Pb / Tst / Tbo / Rly / Cob badges: for every bar a badge reads (the pullback's turn bar and the bar
// before; the Rly / Cob origin and the bars either side), the footprint letters from IRT's volume at price (closed bars cached by time,
// the forming bar read fresh) plus the nightly file's order-book letters (lsFlexLevels\SweepCob\LRA-PullOf-<MKT>.csv, looked at every 30 s,
// at most 1 MiB / 20000 lines; garbled = none, the reason in the status). At most once a second.
void SWC_CLASS::orderFlow(SWState& S) {
#ifdef SWC_ZIG
    const long long now = swcMs(); if (now - S.ofMs < 1000 && now >= S.ofMs && S.ofN == S.E.B.size()) return; S.ofMs = now; S.ofN = S.E.B.size();
    if (now - S.bookMs >= 30000 || now < S.bookMs) { S.bookMs = now;
        const std::string flex = swcFlex();
        if (!flex.empty() && !S.E.mkt.empty()) { const std::string path = flex + SWC_SEP "SweepCob" SWC_SEP "LRA-PullOf-" + S.E.mkt + ".csv";
            std::ifstream f(path.c_str(), std::ios::binary);
            if (!f) { S.book = pof::Book(); S.bookWhy = "no file"; S.bookSize = -1; }
            else { f.seekg(0, std::ios::end); const long long sz = (long long)f.tellg(); f.seekg(0);
                if (sz != S.bookSize) { std::vector<std::string> L; std::string ln; long long bytes = 0; bool big = sz > (1 << 20);
                    while (!big && std::getline(f, ln)) { bytes += (long long)ln.size() + 1; if (bytes > (1 << 20) || L.size() >= 20000) { big = true; break; } L.push_back(ln); }
                    pof::Book b; if (big) { S.book = pof::Book(); S.bookWhy = "file too big"; } else if (pof::parse(L, S.E.mkt, b)) { S.book = b; S.bookWhy = b.why; } else { S.book = pof::Book(); S.bookWhy = b.why; }
                    S.bookSize = sz; } } } }
    const swc::Engine& D = S.vOk ? S.V : S.E; const int n = (int)D.B.size(); if (n < 3 || !(S.tick > 0)) return;
    std::set<int> need;
    for (size_t k = 0; k < D.W.size(); ++k) { const swc::Wave& w = D.W[k]; if (w.e < n - 1500) continue;
        if (w.pb || w.tst || w.bkt || w.tpoc || w.tlpoc || w.toi) { need.insert(w.e - 1); need.insert(w.e); }
        if (w.rly || w.cob) { need.insert(w.s - 1); need.insert(w.s); need.insert(w.s + 1); } }
    RTARRAYP vap(barVolumeProfile); std::vector<cppExtension::VOLPROFILE> rows;
    auto fpOf = [&](int j, pof::FpBar& out) -> bool {
        if (j < 0 || j >= n) return false;
        const swc::Bar& b = D.B[(size_t)j]; const bool forming = j >= (int)S.E.B.size();
        if (!forming) { const auto it = S.fp.find(b.t); if (it != S.fp.end()) { out = it->second; return out.ok; } }
        cppExtension::BARSTATISTICS st; const int c = swcVapAt(S, j, &vap, &st);
        pof::FpBar x; x.o = b.o; x.h = b.h; x.l = b.l; x.c = b.c;
        if (c > 0 && c <= 4000) { rows.resize((size_t)c);
            if (swcVapRows(&vap, j + S.off, &rows[0], c) == c) { x.ok = true;
                for (int i = 0; i < c; ++i) { const double px = (double)rows[(size_t)i].price; const long long bu = rows[(size_t)i].buyVolume, se = rows[(size_t)i].sellVolume;
                    if (!std::isfinite(px) || px <= 0 || bu < 0 || se < 0) continue;
                    pof::Row r; r.px = px; r.buy = bu; r.sell = se; x.rows.push_back(r); x.buy += bu; x.sell += se; } } }
        if (!forming && x.ok) { S.fp[b.t] = x; while (S.fp.size() > 3000) S.fp.erase(S.fp.begin()); }
        out = x; return x.ok; };
    std::map<long long, std::pair<std::string, std::string> > at;
    for (const int j : need) { if (j < 1 || j >= n) continue; pof::FpBar cur, prev; const bool ok = fpOf(j, cur); const bool okp = fpOf(j - 1, prev);
        std::string u = ok ? pof::fpLetters(cur, okp ? &prev : nullptr, true, S.tick) : std::string(), d = ok ? pof::fpLetters(cur, okp ? &prev : nullptr, false, S.tick) : std::string();
        const auto bk = S.book.at.find(D.B[(size_t)j].t); if (bk != S.book.at.end()) { u += bk->second.first; d += bk->second.second; }
        at[D.B[(size_t)j].t] = std::make_pair(u, d); }
    S.ofAt.swap(at);
#else
    (void)S;
#endif
}
// (1.69.0, Rassul 2026-12-07 17:47-17:50 CT "the block profile should show for prior cob and rly", "day session has passed but i want to see its
// profiles of cobs and rly also", "go") THE BLOCK PROFILE OF EVERY Rly / Cob since the last RTH open (swc::blockWaves, newest 12; (2.13.6) the last 5 RTH sessions, newest 40): each built ONCE from
// IRT's volume at price when its wave is complete (rebuilt only if the wave itself changes), at most 4 new a call, a wave whose volume at price is not
// loaded yet retried on the next candle (1.99.0: and every 5 s); on each new candle its candle numbers are re-found by time and its end (P touched / closed through / 1 hour)
// followed. Waves that left the set are dropped, so it never grows.
void SWC_CLASS::wavePocAll(SWState& S) {
#ifdef SWC_ZIG
    const swc::Engine& D = S.vOk ? S.V : S.E;
    if (!(S.tick > 0) || D.B.size() < 2) { S.wpAll.clear(); return; }
    const bool newBar = S.wpAllN != D.B.size();
    // (1.99.0, the review) a profile whose volume at price was not loaded yet is retried every 5 s too (was: on the next candle only - 3 hours on a 3-hour chart)
    const long long nowMs = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    const bool retryDue = nowMs - S.wpTryMs >= 5000; bool retried = false;
    const std::vector<int> K = swc::blockWaves(D);
    std::map<long long, swc::WavePoc> keep; int made = 0, readBars = 0; RTARRAYP vap(barVolumeProfile); std::vector<cppExtension::VOLPROFILE> rows;   // (2.12.2) readBars: the candles read this update
    for (int xx = 0; xx < 2; ++xx) for (size_t zz = K.size(); zz-- > 0;) { const int k = K[zz]; const swc::Wave& w = D.W[(size_t)k]; if (swc::blockBreak(w) != (xx == 0)) continue; const long long ts = D.B[(size_t)w.s].t, te = D.B[(size_t)w.e].t;
        const auto it = S.wpAll.find(ts); const bool same = it != S.wpAll.end() && it->second.te == te;
        const bool forming = (size_t)k + 1 >= D.W.size() || w.live;   // (1.69.1) still growing / provisional: rebuilt on every new candle (its candles' volume grows)
        if (same && it->second.ok && !(forming && newBar)) { swc::WavePoc P = it->second; P.extra = !swc::blockBreak(w); P.s = w.s; P.e = w.e; if (newBar) P.endBar = swc::wavePocEnd(D, P, &P.endWhy); keep[ts] = P; continue; }
        const bool retry = same && !newBar && !it->second.ok && retryDue;
        if ((same && !newBar && !retry) || (made > 0 && readBars + (w.e - w.s + 1) > swc::WP_BUDGET_BARS) || w.e - w.s > 400) { if (it != S.wpAll.end()) (keep[ts] = it->second).extra = !swc::blockBreak(w); continue; }   // (2.12.2) a candle budget, was 4 waves
        if (retry) retried = true;
        swc::WavePoc P; P.extra = !swc::blockBreak(w); P.ts = ts; P.te = te; P.s = w.s;   // (2.69.0) extra: on the chart by its size only
        P.e = w.e; P.dir = w.dir; P.org = w.dir > 0 ? D.B[(size_t)w.s].l : D.B[(size_t)w.s].h; P.ext = w.dir > 0 ? D.B[(size_t)w.e].h : D.B[(size_t)w.e].l;
        std::map<long long, double> acc; bool ok = true; std::vector<std::vector<std::pair<long long, double> > > pb;   // (2.12.5) pb: each candle's rows
        for (int j = w.s; j <= w.e && ok; ++j) { cppExtension::BARSTATISTICS st; const int nr = swcVapAt(S, j, &vap, &st);
            if (nr <= 0 || nr > 4000) { ok = false; break; } rows.resize((size_t)nr); if (swcVapRows(&vap, j + S.off, &rows[0], nr) != nr) { ok = false; break; }
            pb.emplace_back();
            for (int i = 0; i < nr; ++i) { const double px = (double)rows[(size_t)i].price, vv = (double)rows[(size_t)i].totalVolume;
                if (std::isfinite(px) && px > 0 && std::isfinite(vv) && vv > 0) { const long long tk = (long long)std::llround(px / S.tick); acc[tk] += vv; pb.back().push_back(std::make_pair(tk, vv)); } } }
        ++made; readBars += w.e - w.s + 1;
        if (!ok) { P.why = "volume at price not loaded yet"; keep[ts] = P; continue; }
        P.rows.reserve(acc.size()); for (const auto& q : acc) P.rows.push_back(std::make_pair((double)q.first * S.tick, q.second));
        swc::wavePocWalk(P, pb, S.tick); P.endBar = swc::wavePocEnd(D, P, &P.endWhy); keep[ts] = P; }   // (2.12.5) his walk-back P
    if (newBar) S.wpDrawN = 0; S.wpAll.swap(keep); S.wpAllN = D.B.size(); if (retried) S.wpTryMs = nowMs;
#else
    (void)S;
#endif
}
// (2.70.1) a quiet or shut market: no update comes, so a profile whose volume was not loaded at the start would stay away until the next trade - from draw, every 5 s, 30 times at most a candle
void SWC_CLASS::wavePocQuiet(SWState& S) {
#if defined(SWC_ZIG) && !defined(SWC_HTF) && !defined(SWC_DAILY)
    const long long ms = swcSteady(); if (S.wpDrawN >= 30 || (ms - S.wpDrawMs < 5000 && ms >= S.wpDrawMs)) return; S.wpDrawMs = ms;
    const swc::Engine& D = S.vOk ? S.V : S.E; if (!(S.tick > 0) || D.B.size() < 2) return; bool miss = false;
    for (int k : swc::blockWaves(D)) { const auto it = S.wpAll.find(D.B[(size_t)D.W[(size_t)k].s].t); if (it == S.wpAll.end() || !it->second.ok) { miss = true; break; } }
    if (miss) { ++S.wpDrawN; wavePocAll(S); }
#else
    (void)S;
#endif
}
// (2.27.0) THE BAR POC (swc::barPocLayout): every closed candle's volume POC inside the reach (the newest 2,000), from IRT's volume at price - the new
// candle at once, the history back in passes of at most 20 ms, one not loaded yet asked again every 5 s (30 times at most); the forming candle's twice a second
void SWC_CLASS::barPocFill(SWState& S) {
#if defined(SWC_ZIG) && !defined(SWC_DAILY)
#ifdef SWC_HTF
    if (S.spb < 10800) return;   // (2.57.0) the 3-hour+ price chart (his 4-hour chart) too
#else
    if (S.spb != 180) return;
#endif
    const int n = (int)S.E.B.size(); if (n < 2) return;
    if ((int)S.bp.size() > n || S.bpT0 != S.E.B[0].t || S.bpGen != S.gen) { S.bpGen = S.gen; S.bp.clear(); S.bpMiss.clear(); S.bpLow = -1; S.bpT0 = S.E.B[0].t; S.bpForm = 0; }
    RTARRAYP vap(barVolumeProfile); const auto t0 = std::chrono::steady_clock::now(); const auto spent = [&t0]() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count(); };
    const auto ask = [&](int ci) -> double { cppExtension::BARSTATISTICS st; return swcVapStats(&vap, ci, &st) > 0 && std::isfinite((double)st.vpoc) && st.vpoc > 0 ? (double)st.vpoc : 0.0; };
    const auto put = [&](int j) { const double p = ask(j + S.off); S.bp[(size_t)j] = (float)p; if (!(p > 0) && S.bpMiss.size() < 2500) S.bpMiss.push_back(std::make_pair(j, 0)); };
    const int had = (int)S.bp.size(), low = std::max(0, n - SWC_VAP_REACH); S.bp.resize((size_t)n, 0.0f);
    if (S.bpLow < 0) S.bpLow = n; else for (int j = std::max(low, had); j < n; ++j) put(j);
    while (S.bpLow > low && spent() < 20) put(--S.bpLow);
    const long long ms = swcSteady();
    if (!S.bpMiss.empty() && (ms - S.bpRetryMs >= 5000 || ms < S.bpRetryMs)) { S.bpRetryMs = ms; std::vector<std::pair<int, int> > left;
        for (auto& q : S.bpMiss) { if (q.first < low || q.first >= n) continue; if (spent() < 30) { const double p = ask(q.first + S.off); if (p > 0) { S.bp[(size_t)q.first] = (float)p; continue; } ++q.second; } if (q.second < 30) left.push_back(q); }
        S.bpMiss.swap(left); }
    if (ms - S.bpMs >= 500 || ms < S.bpMs || had != n) { S.bpMs = ms; S.bpForm = S.haveForm ? ask(n + S.off) : 0; }
#else
    (void)S;
#endif
}
// (2.25.0) THE LPOC LINES' exchange with the Liquidity column (the 3-minute chart only), at most once a second, from calc and from draw (a quiet chart):
// the profiled waves go out (LRA_LWV_), each wave's LPoc history comes back (LRA_LWL_), then every line's price and end are worked out again
void SWC_CLASS::lwStep(SWState& S) {
#if defined(SWC_ZIG) && !defined(SWC_HTF) && !defined(SWC_DAILY)
    if (S.spb != 180 || S.sym.empty()) return;
    const long long ms = swcSteady(); if (ms - S.lwMs < 1000 && ms >= S.lwMs && S.lwN == S.wpAllN) return; S.lwMs = ms; S.lwN = S.wpAllN;
    const char* cl = getChartLabel(); const std::string ch = cl ? cl : ""; const std::string kq = bb::key("LRA_LWV_", S.sym, S.spb, ch); if (!S.lwKey.empty() && S.lwKey != kq) bb::bbSet(S.lwKey, std::string()); S.lwKey = kq; bb::bbSet(kq, swc::encLw(ms, S.wpAll));
    std::string v; if (!bb::bbGet(bb::key("LRA_LWL_", S.sym, S.spb, ch), v)) v.clear();
    swc::LwMap M; std::string why; if (!swc::decLw(v, ms, 86400000LL, M, why)) M.clear(); if (!v.empty()) S.lwSeen = true;   // (2.29.0) any age, as the Levels column: the Liquidity column clears its answers when it is removed (was 10 minutes: none on the first redraw of a quiet chart)
    const swc::Engine& D = S.vOk ? S.V : S.E; const std::vector<double> atr = swc::wilderAtr(D, swc::WP_ATR_N);
    for (auto& q : S.wpAll) swc::waveLp(D, q.second, M, atr);
    for (int k = 0; k < 2; ++k) { std::string g; if (!bb::bbGet(bb::key(k ? "LRA_LW2_" : "LRA_LW1_", S.sym, S.spb, ch), g)) g.clear(); if (!swc::decLw(g, ms, 86400000LL, M, why)) M.clear(); for (auto& q : S.wpAll) swc::waveTg(D, q.second, M, atr, k); }   // (2.28.0) T1, T2
#else
    (void)S;
#endif
}
// (1.67.0, the Tpoc) the Wave POC (P) of every completed Rly / Cob in the live view, from IRT's volume at price (the same pick as the Wave POC
// line: the biggest row between the origin and the 50% retracement) into Engine::poc by its origin candle's time; at most 4 new waves per call,
// the newest first, the last 600 bars only; a wave whose volume at price is not loaded yet is retried on the next call. A new P rebuilds the live
// view on the next pass (its Tpoc badges then show).
// (1.90.0) the Liquidity column's LPoc history for the TLpoc (LRA_LPC_ of this chart), once a second; a changed record rebuilds the live view
void SWC_CLASS::lpcRead(SWState& S) {
#if !defined(SWC_HTF) || defined(SWC_ZIG)   // (1.99.2) + lsPriceWaveHTF: the 3-hour Liquidity column's LPoc for the 3-hour TLpoc (the HTF panes: none)
    const long long ms = swcMs(); if (ms - S.lpcMs < 1000 && ms >= S.lpcMs) return; S.lpcMs = ms;
    const char* cl = getChartLabel(); std::string v;
    if (S.sym.empty() || !cl || !bb::bbGet(bb::key("LRA_LPC_", S.sym, getSecondsPerBar(), std::string(cl)), v)) v.clear();
    swc::LpFeed F; std::string why;
    if (!swc::decLp(v, swcSteady(), 600000, F, why)) F = swc::LpFeed();   // (review) the column's own clock (steady); 10 min like LRA_PBA_ (the record is tied to one wave)
    S.lpcWhy = F.dir ? std::string("live") : why;
    if (!swc::sameFeed(F, S.E.lpf)) { if (F.dir && !S.E.lpf.dir) S.recArmMs = swcSteady(); S.E.lpf = F; S.vForce = true; }   // (review) the feed arrived: 10 s before recording
    if (F.dir) S.lpcSeen = true;
#else
    (void)S;
#endif
}
// (2.50.0, Rassul 2026-12-29 05:08 / 05:09 CT) the level of each Buy / Sell (swc::bsLevel), once a second and on each new candle: the CR / PS of the chart's Options Profile (LRA_OPZ_) are kept with the candle they stood on;
// a trigger decided live goes to lsFlexLevels\SweepCob\<MKT>-<contract>-<spb>-signals.csv 5 s after its close (at the latest when the next candle closed, if a block profile's volume was not loaded yet) and is never
// worked out again: no badge changes later or after a restart. Triggers from before the oldest block profile and not in that file: none (their levels are not known)
static long long swcClockLocal();
static std::string swcBsPath(const SWState& S) {
    const std::string flex = swcFlex(); if (flex.empty() || S.E.mkt.empty() || S.spb <= 0) return ""; std::string k; for (char c : S.sym) if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) k += c;
    return flex + SWC_SEP "SweepCob" SWC_SEP + S.E.mkt + "-" + (k.empty() ? std::string("X") : k) + "-" + std::to_string(S.spb) + "-signals.csv"; }   // (2.54.0) was "-buysell.csv": decided too early and by 2.50 / 2.51's Vpoc rule; of that file only the PS / CR ones are taken (what the zones were cannot be worked out again)
static void swcBsLoad1(const std::string& path, swc::BsRec& R) {
    std::ifstream f(path.c_str(), std::ios::binary); if (!f) return; f.seekg(0, std::ios::end); const long long n = (long long)f.tellg(); if (n <= 0) return; const long long cap = 262144; f.seekg(n > cap ? n - cap : 0, std::ios::beg);
    std::string t((size_t)std::min(n, cap), '\0'); f.read(&t[0], (std::streamsize)t.size()); t.resize((size_t)f.gcount()); if (n > cap) { const size_t q = t.find('\n'); t.erase(0, q == std::string::npos ? t.size() : q + 1); } swc::bsParse(t, R); }
static void swcBsLoad(SWState& S) {
    swcBsLoad1(S.bsPath, S.bsRec); const std::string e = "-signals.csv"; if (S.bsPath.size() <= e.size()) return; swc::BsRec o; swcBsLoad1(S.bsPath.substr(0, S.bsPath.size() - e.size()) + "-buysell.csv", o);
    for (const auto& q : o) if (q.second.second == "PS" || q.second.second == "CR") S.bsRec.insert(q); }
void SWC_CLASS::bsStep(SWState& S) {
#if defined(SWC_ZIG) && !defined(SWC_HTF) && !defined(SWC_DAILY)
    if (S.sym.empty() || S.E.B.size() < 3) return; const swc::Engine& D = S.vOk ? S.V : S.E; const int n = (int)D.B.size(); if (n < 3) return;
    const long long ms = swcSteady(); if (ms - S.bsMs < 1000 && ms >= S.bsMs && S.bsN == D.B.size()) return; S.bsMs = ms; S.bsN = D.B.size();
    // tC: the END of the last closed candle (D's last one is the running one)
    const long long tL = D.B[(size_t)n - 1].t, tC = S.E.B.back().t; if (tL != S.bsSeenT) { if (S.bsSeenT) S.bsClk.opened(swcClockLocal(), tL - S.spb); else S.bsT0 = tL; S.bsSeenT = tL; S.bsSeenMs = ms; }
    const std::string path = swcBsPath(S); if (path != S.bsPath) { S.bsPath = path; S.bsRec.clear(); if (!path.empty()) swcBsLoad(S); }
    {   // (2.56.0) both PS / CR on the chart: the pullback's (LRA_OPZ_) and the day's (LRA_PCB_), each kept with the candle it stood on (tC: what stands while the trigger candle runs counts)
        const char* cl = getChartLabel(); const std::string ch = cl ? cl : ""; for (int q = 0; q < 2; ++q) { std::string v; swc::BsZ z; if (!bb::bbGet(bb::key(q ? "LRA_PCB_" : "LRA_OPZ_", S.sym, S.spb, ch), v) || !swc::decOpz(v, ms, 600000LL, z)) { S.bsNow[q] = swc::BsZ(); continue; }
            S.bsZone |= 1 << q; z.src = q; z.t = tC; swc::BsZ& w = S.bsNow[q]; const bool same = w.t == z.t && w.cr == z.cr && w.ps == z.ps; w = z; if (same || !(z.cr > 0 || z.ps > 0)) continue; S.bsZ.push_back(z); }
        if (S.bsZ.size() > 1200) S.bsZ.erase(S.bsZ.begin(), S.bsZ.begin() + 400); }
    {   const std::string flex = swcFlex(), mk = mkey::norm(S.E.mkt); S.sessF.ses = true; if (!flex.empty() && !mk.empty() && S.sessF.poll(flex + SWC_SEP "LRA-SessLines-" + mk + ".csv", mk, ms)) S.sessT = -1;   // (2.58.0) the prior session's POC / LPoc: the session chart's file
        const long long ct = swcClockLocal(); if (S.sessT < 0 || ct / 30 != S.sessT / 30) { S.sessT = ct; S.sess.clear(); S.sessWhy = S.sessF.f.ok && !lln::sameContract(S.sym, S.sessF.f.sym) ? "for " + S.sessF.f.sym : S.sessF.f.ok ? std::string() : S.sessF.f.why;
            if (S.sessWhy.empty()) { S.sess = spc::all(S.sessF.f); const std::string w = spc::whyNot(S.sessF.f, S.sym, ct); if (!w.empty()) { S.sessWhy = w; for (spc::Pk& q : S.sess) if (q.on) { q.t1 = std::max(q.t0 + 1, S.sessF.f.to); q.on = false; } } } } }   // an old file: they stood until its last orders
    const long long t0 = std::min(S.wpAll.empty() ? tL : S.wpAll.begin()->first, tL - 6 * 3600), now = swcClockLocal() - S.bsClk.off(); const std::vector<double> atr = swc::wilderAtr(D, swc::WP_ATR_N);
    // the running candle is over (5 s past its END by the candles' own clock, no tick since): a Vpoc line it reached last ends now, not at the next candle
    const bool over = tL != tC && S.bsClk.ok() && now - tL >= 5 && ms - S.bsSeenMs >= 5000; if (over) for (auto& q : S.wpAll) if (q.second.ok && q.second.endBar < 0) q.second.endBar = swc::wavePocEnd(D, q.second, &q.second.endWhy);
    std::map<long long, std::pair<int, std::string> > out;
    for (int i = n - 1; i >= 0; --i) { const int d = swc::bsSide(D, i); if (!d) continue; const long long t = D.B[(size_t)i].t; const auto r = S.bsRec.find(t);
        if (r != S.bsRec.end() && r->second.first == d) { std::pair<int, std::string> q = r->second;   // as recorded; (2.58.0 review) the ones from before Dec 29, 5:00 PM follow the two new rules too: no badge against the last breakout, the prior session's POC / LPoc is a level
            if (q.second == "-") { q.second = swc::bsLevel(D, i, S.wpAll, atr, std::vector<swc::BsZ>(), nullptr, &S.sess); if (!q.second.empty()) S.bsRec[t].second = q.second; }   // (2.66.0) no level by the rule before: with the touch rule now; one that is found stays (in memory: the file is not changed)
            else if (!q.second.empty() && SWC_BS_BRK && i < n - 1 && !D.brk.empty() && swc::lastBrk(D, i) != d) q.second.clear();
            out[t] = q; continue; }
        if (t < t0) continue; bool pend = false; std::string nm = swc::bsLevel(D, i, S.wpAll, atr, S.bsZ, &pend, &S.sess);
// decided: 5 s after the close, or when the next candle opens; "no level" waits up to the close of that next one while something is not there yet - a profile's volume, the CR / PS post, the Liquidity
        // column's answers (after a restart; a second chart of the market without the panels), so it is not written for good by mistake (2.55.0). Was: 5 s after the candle OPENED (gold 9:24 AM, 2026-12-29)
        const bool live = i >= n - 3 && now - t > -300 && (now - t < 900 || (S.bsT0 && t >= S.bsT0)), wait = pend || (nm.empty() && !(S.bsZone == 3 && S.lwSeen)), sure = i < n - 2 || (i < n - 1 ? !wait : over && !wait);
        if (live && sure && r == S.bsRec.end() && !S.bsPath.empty()) { swcBsLoad(S); const auto q = S.bsRec.find(t);   // another chart of this market may have written it
            if (q != S.bsRec.end()) { if (q->second.first == d && q->second.second != "-") nm = q->second.second; }
            else {
#if defined(_WIN32)
                ::CreateDirectoryA((swcFlex() + SWC_SEP "SweepCob").c_str(), nullptr);
#endif
                S.bsRec[t] = std::make_pair(d, nm); std::ofstream f(S.bsPath.c_str(), std::ios::binary | std::ios::app); if (f) { f << swc::bsLine(t, d, nm, D.B[(size_t)i].c); f.flush(); } if (!f.good()) ++S.bsFails; } }
        out[t] = std::make_pair(d, nm); }
    S.bsNm.swap(out);
    {   const char* cl = getChartLabel(); const std::string kq = bb::key("LRA_BSG_", S.sym, S.spb, cl ? cl : ""); if (!S.bsgKey.empty() && S.bsgKey != kq) bb::bbSet(S.bsgKey, std::string()); S.bsgKey = kq;   // (2.54.0) the Signal column
        long long t = 0; int d = 0; std::string nm; double c = 0; const bool on = swc::newestSig(S.bsNm, now, t, d, nm, [&](long long q) { return q < tL || S.bsRec.count(q) != 0; }); if (on) for (int i = n - 1; i >= 0 && D.B[(size_t)i].t >= t; --i) if (D.B[(size_t)i].t == t) c = D.B[(size_t)i].c;
        if (on && t != S.bsgT) { S.bsgT = t; S.bsgEnd = ms + (t + swc::SIG_SHOW_S - now) * 1000; }
const std::string out1 = swc::encSig(ms, on && c > 0 ? d : 0, nm, c, t, S.bsgEnd); bb::bbSet(kq, out1);
        if (on && c > 0 && S.spb == 180) { const std::string ka = "LRA_BSA_" + S.E.mkt; std::string old; if (!bb::bbGet(ka, old) || swc::sigLive(old, ms) <= t) bb::bbSet(ka, out1); } }   // every chart's column reads it; it goes by its own time
    {   int lv = 0; for (const auto& q : S.bsNm) if (!q.second.second.empty()) ++lv; const swc::BsZ& zp = S.bsNow[0]; const swc::BsZ& zd = S.bsNow[1]; char b[300];   // the status file's line (the 3-minute pane writes it)
        std::snprintf(b, sizeof b, "%d of %d with a level,decided %d,CR %.10g PS %.10g day CR %.10g PS %.10g (%d reads),last %s,file fails %d", lv, (int)S.bsNm.size(), (int)S.bsRec.size(), zp.cr, zp.ps, zd.cr, zd.ps, (int)S.bsZ.size(), S.bsNm.empty() ? "-" : (S.bsNm.rbegin()->second.first > 0 ? std::string("Buy ") : std::string("Sell ")).append(S.bsNm.rbegin()->second.second.empty() ? "no level" : S.bsNm.rbegin()->second.second).c_str(), S.bsFails);
        std::string st = b; st += ",prior session"; if (!S.sessWhy.empty()) st += " " + S.sessWhy; for (const spc::Pk& q : spc::now(S.sess)) { char e[48]; std::snprintf(e, sizeof e, " %s %.10g", q.nm.c_str(), q.px); st += e; }
        bb::bbSet("LRA_BSL_" + S.E.mkt + "_" + std::to_string(S.spb), st); }
#else
    (void)S;
#endif
}
// (1.90.0) the decided tests (pivot candle closed, its wave complete, the R found or REV_LOOK candles gone by) for the nightly, written once each by
// the price-chart build (lsSweepCobZig): lsFlexLevels\SweepCob\<MKT>-<contract>-<spb>-tests.csv, swc::testType / the TEST line
// (review) one file per contract: lsFlexLevels\SweepCob\<MKT>-<contract>-<spb>-tests.csv (two months on two charts never mix; it rolls with the contract)
static std::string swcTestsPath(const SWState& S) {
    const std::string flex = swcFlex(); if (flex.empty() || S.E.mkt.empty() || S.spb <= 0) return "";
    std::string k; for (char c : S.sym) if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) k += c;
    if (k.empty()) k = "X";
    return flex + SWC_SEP "SweepCob" SWC_SEP + S.E.mkt + "-" + k + "-" + std::to_string(S.spb) + "-tests.csv";
}
// (1.90.0 review) a TLpoc never repaints: each decided one (its pivot and the candle after closed) is kept by its pivot candle (S.tlKeep -> Engine::tlKeep, which
// markTLpoc applies first); kept across replays (the engine's copy is restored) and restarts (the TEST lines of the tests file); bounded by the bars kept
void SWC_CLASS::tlKeepSync(SWState& S) {
#if !defined(SWC_HTF) || defined(SWC_ZIG)   // (1.99.2) + lsPriceWaveHTF (its own <MKT>-<contract>-10800-tests.csv)
    const std::string path = swcTestsPath(S);
    if (!path.empty() && path != S.tlKeepPath) { S.tlKeepPath = path; S.tlKeep.clear();
        std::ifstream f(path.c_str(), std::ios::binary); std::string l; int k = 0;
        while (f && std::getline(f, l) && k < 200000) { ++k; if (l.rfind("TEST,", 0) != 0 && l.rfind("KEEP,", 0) != 0) continue;
            std::vector<std::string> x; size_t a = 0; for (;;) { const size_t b = l.find(',', a); x.push_back(l.substr(a, b == std::string::npos ? std::string::npos : b - a)); if (b == std::string::npos || x.size() > 14) break; a = b + 1; }
            // TEST,<t>,<type>,<dir>,<pivot>,<ret>,<P>,<LPoc>,... (a TLpoc type) or KEEP,<t>,<dir>,<LPoc> (kept before its test was decided)
            const bool keep = l.rfind("KEEP,", 0) == 0 && x.size() == 4; if (!keep && (x.size() != 13 || x[2].find("TLpoc") == std::string::npos)) continue;
            char* e1 = nullptr; char* e2 = nullptr; char* e3 = nullptr; const long long t = std::strtoll(x[1].c_str(), &e1, 10);
            const long dr = std::strtol(x[keep ? 2 : 3].c_str(), &e3, 10); const double lp = std::strtod(x[keep ? 3 : 7].c_str(), &e2);
            if (e1 && *e1 == 0 && e2 && *e2 == 0 && e3 && *e3 == 0 && t > 0 && (dr == 1 || dr == -1) && std::isfinite(lp) && lp > 0) {
                S.tlKeep[t] = std::make_pair((int)dr, lp); if (keep) S.keepHave.insert(t); } } }
    if (S.vOk && S.E.lpf.dir) { const swc::Engine& D = S.V; const int n = (int)D.B.size();   // only with a live feed: a TLpoc decided on the column's record
        for (size_t j = D.W.size() > 80 ? D.W.size() - 80 : 0; j < D.W.size(); ++j) { const swc::Wave& p = D.W[j];
            if (p.tlpoc && !p.live && p.e >= 0 && p.e < n - 2 && p.lp > 0) S.tlKeep.emplace(D.B[(size_t)p.e].t, std::make_pair(p.dir, p.lp)); } }
    if (!S.E.B.empty()) { const long long t0 = S.E.B.front().t; while (!S.tlKeep.empty() && (S.tlKeep.begin()->first < t0 || S.tlKeep.size() > 400)) S.tlKeep.erase(S.tlKeep.begin());
        while (!S.keepHave.empty() && *S.keepHave.begin() < t0) S.keepHave.erase(S.keepHave.begin()); }
    static const std::map<long long, std::pair<int, double> > none;
    const std::map<long long, std::pair<int, double> >& use = S.lpcSeen ? S.tlKeep : none;   // (review) a chart that never had the column this session: unchanged
    if (S.E.tlKeep != use) { S.E.tlKeep = use; S.vForce = true; }
#else
    (void)S;
#endif
}
// (1.93.0) the Liquidity column's TgPoc history (LRA_TGC_ of this chart, the LPoc record's format), once a second; a changed record rebuilds the live view
void SWC_CLASS::tgcRead(SWState& S) {
#ifndef SWC_HTF
    const long long ms = swcMs(); if (ms - S.tgcMs < 1000 && ms >= S.tgcMs) return; S.tgcMs = ms;
    const char* cl = getChartLabel(); std::string v;
    if (S.sym.empty() || !cl || !bb::bbGet(bb::key("LRA_TGC_", S.sym, getSecondsPerBar(), std::string(cl)), v)) v.clear();
    swc::LpFeed F; std::string why;
    if (!swc::decLp(v, swcSteady(), 600000, F, why)) F = swc::LpFeed();
    S.tgcWhy = F.dir ? std::string("live") : why == "no LPoc yet" ? std::string("no TgPoc yet") : why;
    if (!swc::sameFeed(F, S.E.tgf)) { if (F.dir && !S.E.tgf.dir) S.tgArmMs = swcSteady(); S.E.tgf = F; S.vForce = true; }
    if (F.dir) S.tgcSeen = true;
#else
    (void)S;
#endif
}
// (1.93.0) a reached TgPoc never repaints: each one on a closed candle is kept by its candle (S.tgKeep -> Engine::tgKeep, which markTgPoc applies first);
// kept across replays (the engine's copy is restored) and restarts (the tests file's TGP lines); bounded by the bars kept
void SWC_CLASS::tgKeepSync(SWState& S) {
#ifndef SWC_HTF
    const std::string path = swcTestsPath(S);
    if (!path.empty() && path != S.tgKeepPath) { S.tgKeepPath = path; S.tgKeep.clear();
        std::ifstream f(path.c_str(), std::ios::binary); std::string l; int k = 0;
        while (f && std::getline(f, l) && k < 200000) { ++k; if (l.rfind("TGP,", 0) != 0) continue;
            // TGP,<candle end>,<dir>,<TgPoc>,<extension>,<origin>,<extreme>,<Rly start end>,<Rly extreme end>
            std::vector<std::string> x; size_t a = 0; for (;;) { const size_t b = l.find(',', a); x.push_back(l.substr(a, b == std::string::npos ? std::string::npos : b - a)); if (b == std::string::npos || x.size() > 10) break; a = b + 1; }
            if (x.size() != 9) continue;
            char* e1 = nullptr; char* e2 = nullptr; char* e3 = nullptr; char* e4 = nullptr; char* e5 = nullptr; const long long te = std::strtoll(x[8].c_str(), &e5, 10);
            const long long t = std::strtoll(x[1].c_str(), &e1, 10); const long dr = std::strtol(x[2].c_str(), &e2, 10);
            const double px = std::strtod(x[3].c_str(), &e3), org = std::strtod(x[5].c_str(), &e4);
            if (e1 && *e1 == 0 && e2 && *e2 == 0 && e3 && *e3 == 0 && e4 && *e4 == 0 && e5 && *e5 == 0 && t > 0 && te > 0 && te < t && (dr == 1 || dr == -1) && std::isfinite(px) && px > 0 && std::isfinite(org) && org > 0) {
                swc::TgKeep g; g.dir = (int)dr; g.px = px; g.org = org; g.te = te; S.tgKeep[t] = g; } } }
    if (S.vOk && S.E.tgf.dir && !(swcSteady() - S.tgArmMs < 10000 && swcSteady() >= S.tgArmMs)) { const swc::Engine& D = S.V; const int n = (int)D.B.size();   // only with a live feed (review: 10 s after it arrived): a TgPoc reached on the column's record, its candle closed
        for (size_t j = D.W.size() > 80 ? D.W.size() - 80 : 0; j < D.W.size(); ++j) { const swc::Wave& r = D.W[j];
            if (r.tgp >= 0 && r.tgp < n - 1 && r.tgx > 0 && !r.live && r.e >= 0 && r.e < n) { swc::TgKeep g; g.dir = r.dir; g.px = r.tgx; g.org = r.origin; g.te = D.B[(size_t)r.e].t; S.tgKeep.emplace(D.B[(size_t)r.tgp].t, g); } } }
    if (!S.E.B.empty()) { const long long t0 = S.E.B.front().t; while (!S.tgKeep.empty() && (S.tgKeep.begin()->first < t0 || S.tgKeep.size() > 400)) S.tgKeep.erase(S.tgKeep.begin()); }
    static const std::map<long long, swc::TgKeep> none;
    const std::map<long long, swc::TgKeep>& use = S.tgcSeen ? S.tgKeep : none;   // a chart that never had the column this session: unchanged
    if (S.E.tgKeep != use) { S.E.tgKeep = use; S.vForce = true; }
#else
    (void)S;
#endif
}
// (1.99.3) the 3-hour chart's P / LPoc for this contract (LRA_HTL_, posted by Price Wave HTF; symbol-wide), once a second; 15 min without a
// post = none (no 3-hour chart drawing)
void SWC_CLASS::htlRead(SWState& S) {
#if !defined(SWC_HTF)
    const long long ms = swcMs(); if (ms - S.htlMs < 1000 && ms >= S.htlMs) return; S.htlMs = ms;
    std::string v; if (S.sym.empty() || !bb::bbGet(bb::key("LRA_HTL_", S.sym, 0, std::string()), v)) v.clear();
    swc::HtfLv h; std::string why; if (!swc::decHtl(v, swcSteady(), 900000, h, why)) h = swc::HtfLv();
    S.htl = h; S.htlWhy = h.ok ? std::string("live") : why;
#else
    (void)S;
#endif
}
void SWC_CLASS::recTests(SWState& S) {
#if defined(SWC_ZIG)   // (1.99.2) + lsPriceWaveHTF: its tests file <MKT>-<contract>-10800-tests.csv keeps its TLpocs (no repaint); the nightly reads the -180- files only
    if (!S.vOk) return;
    { const long long sm = swcSteady(); if (sm - S.recArmMs < 10000 && sm >= S.recArmMs) return;          // (review) the P / LPoc of a fresh start or replay first
      if (sm - S.testFailMs < 60000 && sm >= S.testFailMs) return; }                                     // (review) a failed write waits a minute
    const std::string path = swcTestsPath(S); if (path.empty()) return;
    const std::string dir = swcFlex() + SWC_SEP "SweepCob";
    if (!S.testLoaded || path != S.testPath) { S.testHave.clear(); S.lpcHave.clear(); S.tgHave.clear(); S.testPath = path; S.testLoaded = true;
#if defined(_WIN32)
        ::CreateDirectoryA(dir.c_str(), nullptr);
#endif
        std::ifstream f(path.c_str(), std::ios::binary); std::string l; int k = 0;
        while (f && std::getline(f, l) && k < 200000) { ++k; if (l.rfind("TEST,", 0) == 0) S.testHave.insert(std::strtoll(l.c_str() + 5, nullptr, 10));
            else if (l.rfind("LPC,", 0) == 0) S.lpcHave.insert(std::strtoll(l.c_str() + 4, nullptr, 10));
            else if (l.rfind("TGP,", 0) == 0) S.tgHave.insert(std::strtoll(l.c_str() + 4, nullptr, 10)); } }   // (1.93.0)
    const swc::Engine& D = S.V; const int n = (int)D.B.size(); if (n < 3) return;
    std::string add; std::vector<long long> keys, ckeys, kkeys, gkeys;
    // (1.93.0) TGP,<candle end>,<dir>,<TgPoc>,<extension>,<origin>,<extreme>,<Rly start end>,<Rly extreme end> - each reached TgPoc once its candle closed
    // (the nightly scores what price did there; tgKeepSync reloads them: no repaint across restarts)
    if (S.E.tgf.dir && !(swcSteady() - S.tgArmMs < 10000 && swcSteady() >= S.tgArmMs)) for (size_t j = D.W.size() > 80 ? D.W.size() - 80 : 0; j < D.W.size(); ++j) { const swc::Wave& r = D.W[j];
        if (r.tgp < 0 || r.tgp >= n - 1 || r.live || !(r.tgx > 0) || r.s < 0 || r.e < 0 || r.e >= n) continue;
        const long long key = D.B[(size_t)r.tgp].t; if (S.tgHave.count(key)) continue;
        char b[300]; std::snprintf(b, sizeof b, "TGP,%lld,%d,%.10g,%.4f,%.10g,%.10g,%lld,%lld\n", key, r.dir, r.tgx, r.tge, r.origin, r.dir > 0 ? D.B[(size_t)r.e].h : D.B[(size_t)r.e].l,
            (long long)D.B[(size_t)r.s].t, (long long)D.B[(size_t)r.e].t);
        add += b; gkeys.push_back(key); }
    for (const auto& kv : S.tlKeep) if (!S.keepHave.count(kv.first) && !S.testHave.count(kv.first)) {   // (review) a restart before its test is decided keeps it
        char b[120]; std::snprintf(b, sizeof b, "KEEP,%lld,%d,%.10g\n", kv.first, kv.second.first, kv.second.second); add += b; kkeys.push_back(kv.first); }
    for (size_t j = D.W.size() > 60 ? D.W.size() - 60 : 0; j < D.W.size(); ++j) { const swc::Wave& p = D.W[j];
        // LPC,<pivot candle end>,<type or ->,<dir>,<pivot px>,<LPoc>,<short of it in ATR>,<ATR>,<retracement>,<Rly origin>,<Rly extreme>,<Rly start>,<Rly extreme candle>
        // every TLpoc candidate (all rules but the allowance) once two candles closed after its pivot - the nightly (lra.liqcol_score) tunes the allowance on them
        if (p.lpc && !p.live && p.e >= 0 && p.e < n - 2 && !S.lpcHave.count(D.B[(size_t)p.e].t)) {
            int rc = -1; for (size_t q = j; q-- > 0;) { const swc::Wave& w = D.W[q]; if ((w.rly || w.cob) && w.dir == -p.dir) { rc = (int)q; break; } }
            if (rc >= 0) { const swc::Wave& R = D.W[(size_t)rc];
                if (R.s >= 0 && R.e >= 0 && R.e < n) { const std::string ty = swc::testType(p); char b[400];
                    std::snprintf(b, sizeof b, "LPC,%lld,%s,%d,%.10g,%.10g,%.4f,%.10g,%.4f,%.10g,%.10g,%lld,%lld\n", (long long)D.B[(size_t)p.e].t, ty.empty() ? "-" : ty.c_str(), p.dir,
                        p.dir < 0 ? D.B[(size_t)p.e].l : D.B[(size_t)p.e].h, p.lpL, p.lpd, p.lpa, swc::pullRet(D, p, R), R.origin, R.dir > 0 ? D.B[(size_t)R.e].h : D.B[(size_t)R.e].l,
                        (long long)D.B[(size_t)R.s].t, (long long)D.B[(size_t)R.e].t);
                    add += b; ckeys.push_back(D.B[(size_t)p.e].t); } } }
        const std::string ty = swc::testType(p); if (ty.empty() || p.live || p.e < 0 || p.e >= n - 1) continue;
        if (p.bkoT) continue;   // (2.0.3 review H1) a BO / BD wave's test: not a Rly / Cob test - not in this record (the nightly scores Rly / Cob tests)
        if (!(p.rev >= 0 && p.rev < n - 1) && (n - 1 - p.e <= swc::REV_LOOK || (D.rrGate && D.rr.ds && swc::trigPivot(D, n - 2, -p.dir, p.e)))) continue;   // the R is still possible; (2.23.0 review) also later, while that pivot is still the latest one
        { bool wait = false; for (const auto& q : D.rr.pend) if (q.p == p.e && q.d == -p.dir) wait = true; if (wait) continue; }   // (2.23.2 review) a candle of this pivot still waits for its POC
        const long long key = D.B[(size_t)p.e].t; if (S.testHave.count(key)) continue;
        int r = -1; for (size_t q = j; q-- > 0;) { const swc::Wave& w = D.W[q]; if ((w.rly || w.cob) && w.dir == -p.dir) { r = (int)q; break; } }
        if (r < 0) continue;
        const swc::Wave& R = D.W[(size_t)r];
        if (R.s < 0 || R.e < 0 || R.e >= n) continue;
        if (!D.poc.count(D.B[(size_t)R.s].t)) continue;   // (review) its P not built yet: the type may still change (a Tpoc read as a Tst)
        double P = 0; { const auto it = D.poc.find(D.B[(size_t)R.s].t); if (it != D.poc.end() && it->second > 0) P = it->second; }
        char b[400]; std::snprintf(b, sizeof b, "TEST,%lld,%s,%d,%.10g,%.4f,%.10g,%.10g,%lld,%.10g,%.10g,%lld,%lld\n", key, ty.c_str(), p.dir,
            p.dir < 0 ? D.B[(size_t)p.e].l : D.B[(size_t)p.e].h, p.ret, P, p.lp, p.rev >= 0 && p.rev < n ? (long long)D.B[(size_t)p.rev].t : 0LL,
            R.origin, R.dir > 0 ? D.B[(size_t)R.e].h : D.B[(size_t)R.e].l, (long long)D.B[(size_t)R.s].t, (long long)D.B[(size_t)R.e].t);
        add += b; keys.push_back(key); }
    if (add.empty()) return;
    std::ofstream f(path.c_str(), std::ios::binary | std::ios::app);
    if (f) { f << add; f.flush(); if (f.good()) { S.testHave.insert(keys.begin(), keys.end()); S.lpcHave.insert(ckeys.begin(), ckeys.end()); S.keepHave.insert(kkeys.begin(), kkeys.end()); S.tgHave.insert(gkeys.begin(), gkeys.end()); } else { ++S.testFails; S.testFailMs = swcSteady(); } }
    else { ++S.testFails; S.testFailMs = swcSteady(); }
#else
    (void)S;
#endif
}
void SWC_CLASS::pocFill(SWState& S) {
#ifdef SWC_ZIG
    if (!S.vOk || !(S.tick > 0)) return;
    const swc::Engine& V = S.V; const int nE = (int)S.E.B.size(); if (nE < 2) return;
    const long long t0 = S.E.B[(size_t)std::max(0, nE - 600)].t;
    for (auto it = S.E.poc.begin(); it != S.E.poc.end();) { if (it->first < t0) it = S.E.poc.erase(it); else ++it; }   // bounded: only the last 600 bars' waves
    for (auto it = S.pocTe.begin(); it != S.pocTe.end();) { if (it->first < t0 || !S.E.poc.count(it->first)) it = S.pocTe.erase(it); else ++it; }   // (1.69.1) same bound
    int made = 0, readBars = 0; RTARRAYP vap(barVolumeProfile); std::vector<cppExtension::VOLPROFILE> rows;
    // (2.12.2) a candle budget (swc::WP_BUDGET_BARS) an update, was 4 waves
    for (size_t k = V.W.size(); k-- > 0;) { const swc::Wave& w = V.W[k]; if (!swc::parW(w) || !swc::waveDone(V, k) || w.s < 0 || w.e <= w.s || w.e >= nE) continue;   // (2.3.1) + a BO / BD wave (its Tpoc)   // (1.69.1) waveDone: a provisional Rly / Cob gets its P once its pullback has started
        const long long ts = V.B[(size_t)w.s].t; if (ts < t0) break;
        { const long long te = V.B[(size_t)w.e].t; const auto pt = S.pocTe.find(ts);   // (1.69.1) a provisional wave whose extreme moved: its P again
          if (S.E.poc.count(ts) && pt != S.pocTe.end() && pt->second != te) { S.E.poc.erase(ts); S.pocTe.erase(pt); } }
        if (S.E.poc.count(ts)) continue; if (w.e - w.s > 400) { S.E.poc[ts] = 0; continue; }
        if (made > 0 && readBars + (w.e - w.s + 1) > swc::WP_BUDGET_BARS) break;
        readBars += w.e - w.s + 1;
        std::map<long long, double> acc; bool ok = true; std::vector<std::vector<std::pair<long long, double> > > pb;   // (2.12.5) pb: each candle's rows
        for (int j = w.s; j <= w.e && ok; ++j) { cppExtension::BARSTATISTICS st; const int nr = swcVapAt(S, j, &vap, &st);
            if (nr <= 0 || nr > 4000) { ok = false; break; } rows.resize((size_t)nr); if (swcVapRows(&vap, j + S.off, &rows[0], nr) != nr) { ok = false; break; }
            pb.emplace_back();
            for (int i = 0; i < nr; ++i) { const double px = (double)rows[(size_t)i].price, vv = (double)rows[(size_t)i].totalVolume;
                if (std::isfinite(px) && px > 0 && std::isfinite(vv) && vv > 0) { const long long tk = (long long)std::llround(px / S.tick); acc[tk] += vv; pb.back().push_back(std::make_pair(tk, vv)); } } }
        if (!ok) continue;   // volume at price not loaded yet: retried later
        swc::WavePoc P; P.dir = w.dir; P.org = w.dir > 0 ? V.B[(size_t)w.s].l : V.B[(size_t)w.s].h; P.ext = w.dir > 0 ? V.B[(size_t)w.e].h : V.B[(size_t)w.e].l;
        P.rows.reserve(acc.size()); for (const auto& q : acc) P.rows.push_back(std::make_pair((double)q.first * S.tick, q.second));
        // (2.12.5) his walk-back P
        S.E.poc[ts] = swc::wavePocWalk(P, pb, S.tick) ? P.pocPx : 0.0; S.pocTe[ts] = V.B[(size_t)w.e].t; ++made; }
    if (made > 0) S.vForce = true;   // the next pass rebuilds the live view with the new P (Tpoc); the current view stays drawn meanwhile
#else
    (void)S;
#endif
}
static long long cbxSteadyMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
// (2.14.0, Rassul 2026-12-21 18:40 CT "when i move the mouse on 3m ltf , it shows on the session chart , but not vice versa") the price under the
// mouse on the Session Candles chart of this market (lsSessionCandles 1.5.0: LRA_XHS_<market> = "<steady ms>|<price>"); true = a readable post
static const unsigned SWC_C_XHS = 0x006A6C6F;   // the session pane's own line colour (ssn::mix(C_TEXT, C_BACK, 0.45))
static const long long SWC_XHS_MS = 1500;       // drawn while the post is under 1.5 s old (as the session pane draws Price Wave's)
static bool swcXhs(const char* rs, long long& ms, float& px) {
    ms = -1; px = 0; if (!rs || !*rs) return false;
    std::string mk; for (const char* c = rs; *c && mk.size() < 12; ++c) if ((*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9')) mk += *c;
    std::string v; if (mk.empty() || !bb::bbGet("LRA_XHS_" + mk, v) || v.size() > 64) return false;
    const size_t bar = v.find('|'); long long m = -1; if (bar == std::string::npos || !bb::num(v.substr(0, bar), m) || m < 0) return false;
    char* e = nullptr; const std::string ps = v.substr(bar + 1); const double x = std::strtod(ps.c_str(), &e);
    if (ps.empty() || !e || *e || !std::isfinite(x) || !(x > 0)) return false;
    ms = m; px = (float)x; return true; }
// (2.0.0, Rassul 2026-12-15 20:13 CT "signals need to consistent with the rotations ... the foundation or precondition is that the rotations are in
// sync , then show the signals") the rotations-in-sync read, once a second: the Align row's colours (the daily / 3-hour chart's posts when under 10
// minutes old, else this chart's own walk; the 3m = this chart's own) and the timeline every signal on this chart is judged by (aln::Tl: the closed
// daily / 3-hour candles' colours from this chart's own walk, the current session / bucket = the Align row's colours). A 3-minute chart posts it for
// lsBreakout / lsCobSignal: LRA_ALN_<MKT>.
// (2.0.0 review H1 / M2) the colours used, kept per market in lsFlexLevels\SweepCob\align-<MKT>.txt by the market's writer chart (3-minute);
// read once per market (64 KiB at most, strict parse, this market only); .tmp (per chart) then replace, written through
static long long swcClockLocal();
static inline std::string swcAlnPath(const std::string& mkt) { const std::string flex = swcFlex(); return flex.empty() || mkt.empty() ? std::string() : flex + SWC_SEP "SweepCob" SWC_SEP "align-" + mkt + ".txt"; }
static inline void swcAlnLoad(SWState& S, bool both) {
    const std::string hp = swcAlnPath(S.E.mkt); if (hp.empty()) return;
    std::ifstream f(hp.c_str(), std::ios::binary); if (!f) return;
    std::string txt; char buf[4096]; while (f && txt.size() <= 65536) { f.read(buf, sizeof buf); txt.append(buf, (size_t)f.gcount()); }
    aln::Hist d, h; if (!aln::histParse(txt, S.E.mkt, d, h)) return;
    S.hisD = d; if (both) S.hisH = h;   // (second review M3) the 3-hour chart takes the days only (its own 3-hour colours are its candles')
}
static inline bool swcAlnWrite(SWState& S) {
    const std::string hp = swcAlnPath(S.hisMkt); if (hp.empty()) return false;
    char tag[32]; std::snprintf(tag, sizeof tag, ".tmp%llx", (unsigned long long)(uintptr_t)&S); const std::string tmp = hp + tag; bool ok = false;
#if defined(_WIN32)
    ::CreateDirectoryA((swcFlex() + SWC_SEP "SweepCob").c_str(), nullptr);
#endif
    { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (f) { f << aln::histText(S.hisMkt, S.hisD, S.hisH); f.flush(); ok = f.good(); } }
#if defined(_WIN32)
    if (ok && !::MoveFileExA(tmp.c_str(), hp.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) { ok = false; std::remove(tmp.c_str()); }
#else
    if (ok && std::rename(tmp.c_str(), hp.c_str()) != 0) { ok = false; std::remove(tmp.c_str()); }
#endif
    if (ok) S.hisDirty = false; else ++S.hisFails;
    return ok;
}
static void swcAlnFinal(SWState& S) {
    try { if (S.alnWriter && S.hisDirty && !S.hisMkt.empty()) swcAlnWrite(S); } catch (...) {}
    if (!S.alnPosted.empty()) { bb::bbSet(S.alnPosted, std::string()); S.alnPosted.clear(); }
    if (!S.aln1Posted.empty()) { bb::bbSet(S.aln1Posted, std::string()); S.aln1Posted.clear(); }   // (2.12.9)
    if (!S.alnClaim.empty()) { std::string cv; long long cid = 0; if (bb::bbGet(S.alnClaim, cv) && std::sscanf(cv.c_str(), "%lld", &cid) == 1 && cid == (long long)(intptr_t)&S) bb::bbSet(S.alnClaim, std::string()); S.alnClaim.clear(); }
    S.alnWriter = false;
}
// (2.17.7) the daily / 3-hour chips over time for the Rly (rlyOf, dhAt): a new copy only when they changed, then the waves are looked at again
static void swcSetDh(SWState& S, const aln::Tl& T, int k = 0) {
    std::shared_ptr<const aln::Tl>& P = k == 2 ? S.E.m3T : k == 1 ? S.E.h4T : S.E.dhT;   // (2.17.9) 1: the 4-hour chip's, (2.42.0) 2: the 30-minute one's
    if (P) { const aln::Tl& o = *P; if (o.curS == T.curS && o.curK == T.curK && o.dNow == T.dNow && o.hNow == T.hNow && o.D == T.D && o.H == T.H && o.OD == T.OD && o.OH == T.OH) return; }
    P = std::make_shared<const aln::Tl>(T); S.vForce = true; }
void SWC_CLASS::alignRead(SWState& S) {
#if defined(SWC_ZIG) && !defined(SWC_HTF)
    if (S.E.mkt.empty() || !S.haveForm || S.spb <= 0 || S.spb > 3600 || aln::HTF_P % S.spb) { S.tlOk = false; return; }
    const long long ms = swcSteady(), ck = aln::bkey(S.formBar.t), cs = aln::sess(S.formBar.t);
    if (ms - S.alMs < 1000 && ms >= S.alMs && S.tlOk && ck == S.tl.curK && S.tl1Ok && swc::hrKey(S.formBar.t) == S.tl1.curK) return;   // (review L1) a new 3-hour candle: at once; (2.12.9) a new hour too
    S.alMs = ms;
    if (!S.hisLoaded || S.hisMkt != S.E.mkt) { S.hisLoaded = true; S.hisMkt = S.E.mkt; swcAlnLoad(S, true); }   // (review H1 / M2) the colours used before a restart
    const swc::AlignOut a = swc::alignOf(S.E.B, &S.formBar, S.spb, S.E.mkt, S.tick, S.alC);
    // (second review M1) a post counts only when its last closed candle is the one before this chart's session / 3-hour candle (a poster or this
    // chart a candle behind - the 5 PM roll, data still filling in - is not mixed with the other's period); an older 3-field post: as before
    long long prevS = LLONG_MIN, prevK = LLONG_MIN;
    for (size_t i = S.E.B.size(); i-- > 0 && (prevS == LLONG_MIN || prevK == LLONG_MIN);) { const long long t = S.E.B[i].t;
        if (prevK == LLONG_MIN && aln::bkey(t) < ck) prevK = aln::bkey(t);
        if (prevS == LLONG_MIN && aln::sess(t) < cs) prevS = aln::sess(t); }
    int dD = a.d, d3 = a.h3, x = 0; bool pD = false, p3 = false; std::string v; long long te = LLONG_MIN;
    if (bb::bbGet(bb::key("LRA_PWR_", S.E.mkt, 86400, std::string()), v) && swc::decPwr(v, ms, 600000, x, &te) && (te == LLONG_MIN || prevS == LLONG_MIN || aln::sess(te) == prevS)) { dD = x; pD = true; }
    if (bb::bbGet(bb::key("LRA_PWR_", S.E.mkt, (int)aln::HTF_P, std::string()), v) && swc::decPwr(v, ms, 600000, x, &te) && (te == LLONG_MIN || prevK == LLONG_MIN || aln::bkey(te) == prevK)) { d3 = x; p3 = true; }
    // (2.17.6, Rassul 08:58 "basically the 3 min will instead refer to 30 min instead") the 3rd arrow: the 30-minute candles' colour ((2.43.0) the hourly candles', LTF_P), worked out when a candle closes
    swc::legWalk(S.E.B, &S.formBar, S.spb, S.E.mkt, swc::LTF_P, nullptr, S.h30C); S.m3St = S.h30C.now; swcSetDh(S, swc::legTl(S.h30C), 2);   // (2.18.0) the ZigZag leg and its close, as the daily
    S.alD = dD; S.al3 = d3; S.alM3 = S.E.B.empty() ? 0 : S.m3St;
    // (2.0.0 review H1 / M2) the history: the own walk's closed candles, then the colours in force now kept at the key before this session / 3-hour
    // candle - frozen once this period is over (a post's colour is never replaced by the own walk's); (second review M1) not while this chart is
    // more than 3 hours behind the PC's clock (the weekend, an old contract, an RTH-only chart overnight, data not filled in yet)
    const long long nowL = swcClockLocal(); const bool stale = nowL > 0 && nowL - S.formBar.t > aln::HTF_P;
    bool ch = S.hisD.walk(S.alC.tlD); ch = S.hisH.walk(S.alC.tlH) || ch;
    if (!stale) { ch = S.hisD.use(cs - 1, dD, pD) || ch; ch = S.hisH.use(ck - 1, d3, p3) || ch; }
    S.hisD.trim(2000); S.hisH.trim(2000); if (ch) S.hisDirty = true;
    { const std::vector<std::pair<long long, int> > D0 = S.hisD.vec(); if (!D0.empty() && D0.front().first < cs) dD = aln::before(D0, cs); S.alD = dD; }   // (2.18.0 review 1) one opening colour for the day: the kept one - for the signals, the post and the chip alike
    S.tl.ms = ms; S.tl.curS = cs; S.tl.curK = ck; S.tl.dNow = dD; S.tl.hNow = d3; S.tl.D = S.hisD.vec(); S.tl.H = S.hisH.vec(); S.tlOk = true;
    if (!S.E.B.empty()) {   // (2.0.5) the overrides: a 3-minute close through the daily / 3-hour candle before its period that closed against its 3-MA (worked
        // out when a bar closes; the first flip of a period is kept - closed bars never change); (review L3) no bars (a market change): none
        const swc::Bar& lb = S.E.B.back(); const long long kk = (long long)S.E.B.size() * 1000003LL ^ lb.t ^ (S.E.B.front().t << 1) ^ (S.gen << 40) ^ std::llround(lb.c * 1000.0) ^ ((long long)S.alC.cD.size() << 20) ^ (long long)S.alC.c3.size();
        if (kk != S.ovK) { S.ovK = kk;
            // (review L2) the days only with a known daily read (a post, or 8+ days walked); (review L4) never against the colour that period is judged by:
            // a green period was a close above its 3-MA (only a red flip), a red one below (only a green flip) - the own walk's candle can differ from the
            // daily / 3-hour chart's (a settlement close)
            auto agrees = [&S](const aln::Ov& o, bool day) { int b = 0; if (day) b = o.key >= S.tl.curS ? S.tl.dNow : aln::before(S.tl.D, o.key); else b = o.key >= S.tl.curK ? S.tl.hNow : aln::before(S.tl.H, o.key);
                return !(b == 1 && o.col == 1) && !(b == -1 && o.col == -1); };
            for (const aln::Ov& o : swc::alOverrides(S.E.B, swc::sidesFrom(S.alC.c3, S.tl.H), false)) if (agrees(o, false)) S.ovH.emplace(o.key, o);
            while (S.ovH.size() > 1200) S.ovH.erase(S.ovH.begin()); }
        S.tl.OH.clear(); for (const auto& kv : S.ovH) S.tl.OH.push_back(kv.second); }
    // (2.18.0) the daily chip's changes inside a day (turned: "-"; a new extreme of the old leg: its colour again), each day from the colour it was judged by (the daily chart's post / before a restart)
    swc::legWalk(S.E.B, &S.formBar, S.spb, S.E.mkt, 86400, &S.tl.D, S.dayC); S.tl.OD = S.dayC.ov; S.alDn = S.dayC.nC >= swc::LEG_WARM ? S.dayC.now : dD;
    // (2.17.9, Rassul 2026-12-24 10:27 CT "update 3h to 4h chip , also update rly to be consistent with 4h instead") the 4-hour colours: this chart's own candles (closed ones never change), the
    // same rule and the same flip inside a candle as the daily / 3-hour
    swc::legWalk(S.E.B, &S.formBar, S.spb, S.E.mkt, swc::H4_P, nullptr, S.h4C); S.tl4 = swc::legTl(S.h4C); S.tl4.ms = ms; S.al4n = S.h4C.now;
    swcSetDh(S, S.tl); swcSetDh(S, S.tl4, true);   // (2.17.7) the signals go by these chips
    // (2.12.9) the hourly timeline (the gate of this chart's signals): this chart's own candles, walked again only when a closed hour changes
    swc::hrWalk(S.E.B, &S.formBar, S.spb, S.E.mkt, S.tick, S.hrC); S.tl1 = swc::hrTimeline(S.hrC, S.E.B, S.formBar.t); S.tl1.ms = ms; S.tl1Ok = true;
    if (S.spb == 180) {   // the 3-minute chart posts it for the other indicators of this market (the newest 600 days / 1200 3-hour candles) and keeps the file
        // (second review M2) one writer per market (EP / ES, two contracts): LRA_ALNW_<MKT> = "<chart>|<ms>|<its forming candle>"; taken over when
        // the writer is gone (10 s) or this chart's data is newer
        const std::string wk = "LRA_ALNW_" + aln::key(S.E.mkt).substr(8); const long long me = (long long)(intptr_t)&S; std::string cv; long long cid = 0, cms = 0, ct = 0;
        bool take = true;
        if (bb::bbGet(wk, cv) && std::sscanf(cv.c_str(), "%lld|%lld|%lld", &cid, &cms, &ct) == 3 && cid != me && ms >= cms && ms - cms <= 10000 && S.formBar.t <= ct) take = false;
        S.alnWriter = take;
        if (take) { bb::bbSet(wk, std::to_string(me) + "|" + std::to_string(ms) + "|" + std::to_string(S.formBar.t)); S.alnClaim = wk;
            aln::Tl P = S.tl; P.D = S.hisD.vec(600); P.H = S.hisH.vec(1200);
            {   // (2.0.5 review L1) the overrides of the posted periods only, and the post under the readers' 32000-character limit (oldest out first)
                const long long kD = P.D.empty() ? LLONG_MIN : P.D.front().first, kH = P.H.empty() ? LLONG_MIN : P.H.front().first;
                P.OD.erase(std::remove_if(P.OD.begin(), P.OD.end(), [kD](const aln::Ov& o) { return o.key < kD; }), P.OD.end());
                P.OH.erase(std::remove_if(P.OH.begin(), P.OH.end(), [kH](const aln::Ov& o) { return o.key < kH; }), P.OH.end());
                while (aln::encode(P).size() > 30000 && (P.OH.size() > 1 || P.OD.size() > 1 || P.H.size() > 100)) {
                    if (P.OH.size() > 1) P.OH.erase(P.OH.begin(), P.OH.begin() + (long)(P.OH.size() / 2)); else if (P.OD.size() > 1) P.OD.erase(P.OD.begin(), P.OD.begin() + (long)(P.OD.size() / 2));
                    else P.H.erase(P.H.begin(), P.H.begin() + (long)(P.H.size() / 2)); } }
            const std::string k = aln::key(S.E.mkt); bb::bbSet(k, aln::encode(P)); S.alnPosted = k;
            {   // (2.12.9) the hourly timeline for the Price Wave pane: LRA_ALN1_<MKT> (the newest 1200 hours and their flips, under 30000 characters)
                aln::Tl Q = S.tl1; if (Q.H.size() > 1200) Q.H.erase(Q.H.begin(), Q.H.end() - 1200);
                const long long kq = Q.H.empty() ? LLONG_MIN : Q.H.front().first; Q.OH.erase(std::remove_if(Q.OH.begin(), Q.OH.end(), [kq](const aln::Ov& o) { return o.key < kq; }), Q.OH.end());
                while (aln::encode(Q).size() > 30000 && (Q.OH.size() > 1 || Q.H.size() > 100)) { if (Q.OH.size() > 1) Q.OH.erase(Q.OH.begin(), Q.OH.begin() + (long)(Q.OH.size() / 2)); else Q.H.erase(Q.H.begin(), Q.H.begin() + (long)(Q.H.size() / 2)); }
                const std::string k1 = swc::hrPostKey(S.E.mkt); bb::bbSet(k1, aln::encode(Q)); S.aln1Posted = k1; }
            if (S.hisDirty && (ms - S.hisWMs >= 30000 || ms < S.hisWMs)) { S.hisWMs = ms; swcAlnWrite(S); } } }
#elif !defined(SWC_ZIG) && !defined(SWC_HTF)
    // (2.17.7) the Price Wave pane: the Rly by the same chips as the price chart (its post); none yet = worked out on this chart's candles
    if (S.E.mkt.empty()) return;
    std::string v; const bool got = bb::bbGet(aln::key(S.E.mkt), v); S.alnR.read(got ? &v : nullptr, swcSteady()); if (S.alnR.ever) swcSetDh(S, S.alnR.T);   // the daily; the 4-hour = its own candles (h4Of)
#else
    (void)S;
#endif
}
void SWC_CLASS::cobBoxPublish(SWState& S) {
#ifdef SWC_ZIG
    if (S.spb != 180 || S.E.mkt.empty() || !S.haveForm) return;
    const long long ms = cbxSteadyMs(); if (ms - S.cbxMs < 1000 && ms >= S.cbxMs) return; S.cbxMs = ms;
    const swc::Engine& D = S.vOk ? S.V : S.E;
    std::vector<cbx::WaveIn> W; W.reserve(D.W.size());
    for (const swc::Wave& w : D.W) { if (w.s < 0 || w.e < 0 || w.s >= (int)D.B.size() || w.e >= (int)D.B.size()) continue;
        cbx::WaveIn x; x.tStart = D.B[(size_t)w.s].t; x.tPivot = D.B[(size_t)w.e].t; x.dir = w.dir; x.size = w.size; x.cob = w.cob; x.lv = w.cob ? swc::cobKey(w) : w.lv;   /* (1.69.8) the Cob's key level */ x.rly = w.rly;
        // (2.4.0, Rassul 2026-12-17 10:49-10:51 CT "we are going to go back to the prior definition but require it to sweep a previously unswept level", "lets use this cob definition"): a Cob is not gated by the rotations (2.0.4 - 2.3.2: showD)
        // (2.16.0) a Rly is not gated by the hourly colour. was: if (!(S.tl1Ok && swc::hrShow(S.tl1, x.tPivot, w.dir))) x.rly = false;   // (2.12.9) the hourly colour (was aln::show: the 3-hour)   // (2.0.0 review H2) the Cob box and the Signal chip: only Cobs in sync (the size / direction still count for the RS)
        W.push_back(x); }   // (1.54.0) + the Rly for the Signal row
    cbx::Line L = cbx::lineOf(S.E.mkt, S.formBar.t, S.tick, W);
    for (const swc::BrkSig& g : D.brk) if (g.cbo && g.bar >= 0 && g.bar < (int)S.E.B.size()) cbx::addCbo(L, S.E.B[(size_t)g.bar].t, g.dir, g.swept);   // (2.17.7, Rassul 2026-12-24 09:43 CT "include CBO in the Signal") the CBO / CBD candles the chart marks (closed candles only)
    {   // (1.68.0, CobBoxLogic 1.9.0) the RS = (price - the RS session's opening price) / ADR; the bar arrays and the ADR refreshed once per new bar
        if (S.rsN != S.E.B.size() || S.rsGen != S.gen || (!S.rsT.empty() && S.rsT.back() != S.E.B.back().t)) { S.rsGen = S.gen; S.rsT.clear(); S.rsO.clear(); std::vector<double> H, Lo; H.reserve(S.E.B.size()); Lo.reserve(S.E.B.size());
            for (const swc::Bar& b : S.E.B) { S.rsT.push_back(b.t); S.rsO.push_back(b.o); H.push_back(b.h); Lo.push_back(b.l); }
            S.rsAdr = cbx::adrOf(S.E.mkt, S.rsT, H, Lo, S.formBar.t); S.rsN = S.E.B.size(); }
        double rs = 0;
        if (cbx::rsOf(S.E.mkt, S.rsT, S.rsO, S.formBar.c, S.rsAdr, S.formBar.t, rs)) { L.rs = rs; L.hasRs = true; }
        else if (S.rsAdr > 0 && S.formBar.t > cbx::rsStart(S.E.mkt, S.formBar.t) && S.formBar.o > 0) { L.rs = (S.formBar.c - S.formBar.o) / S.rsAdr; L.hasRs = std::isfinite(L.rs); }   // the session's first bar is the forming one
    }
    L.htf = cbx::htfDir(D.B, (long long)S.spb);   // (1.50.0) the HTFR line: this market's 3-hour rotation
    {   // (1.99.7, CobBoxLogic 1.12.0, Rassul 17:28 CT "both will have to be red or both will have to be green", 17:30 "it is based on the last
        // close") the Align row: the daily and the 3-hour chart's 3-MA colour at its last CLOSED candle - as lsPriceWaveDaily / lsPriceWaveHTF draw it when they posted in the last 10 minutes,
        // else walked on this chart's own candles (about 10 days: the daily one may differ from the daily chart's)
        // (2.0.0) worked out by alignRead (the same colours the signals are judged by)
        bool closed = false; int eD = S.alD, eH = S.al3, eM = S.alM3; if (S.tlOk && S.haveForm) { eD = S.alDn; eH = S.al4n; }   // (2.18.0) with the forming candle's high / low so far   // (2.17.9) the second arrow: the 4-hour
        // (2.17.1, Rassul 2026-12-23 23:01 CT "at the top we have chips for daily rotation and the hourly , update the hourly to 3h") the second arrow: the 3-hour colour again (2.12.9 - 2.17.0: the hourly)   // (2.0.5) the Trend row: the colours in force now (after an override)
        if (S.haveForm && swc::formDone(S.formBar.t, 180, swcClockLocal())) {   // (review M2) the 3-minute candle's END: the session over   // (2.0.7) the market closed: today's day and its last 3-hour candle are finished - their own closes
            // (the daily / 3-hour chart's LRA_PWF_ post when under 10 minutes old, else this chart's own candles)
            const swc::Bar& f = S.formBar; const long long kk = (long long)S.E.B.size() * 1000003LL ^ f.t ^ (S.gen << 40) ^ std::llround((f.h + f.l + f.c) * 1000.0);
            if (kk != S.tcK) { swc::alignClosedNow(S.E.B, &f, S.spb, S.E.mkt, S.tick, S.tcD, S.tcH); S.tcM = swc::legClosedNow(S.E.B, &f, S.spb, S.E.mkt, swc::LTF_P); S.tc4 = swc::legClosedNow(S.E.B, &f, S.spb, S.E.mkt, swc::H4_P); S.tcK = kk; }
            closed = true; eD = S.tcD; eH = S.tc4; eM = S.tcM; std::string pv; int x = 0; long long te = LLONG_MIN; const long long nms = swcSteady();   // (2.17.1) eH: the 3-hour (2.12.9: the hourly)
            // (review M1 / L5) only a post of this session's day / last 3-hour candle (then up to 3 days old: an idle weekend chart draws seldom)
            if (bb::bbGet(bb::key("LRA_PWF_", S.E.mkt, 86400, std::string()), pv) && swc::decPwr(pv, nms, 3LL * 86400000LL, x, &te) && te != LLONG_MIN && aln::sess(te) == aln::sess(f.t)) eD = x;
            }   // (2.17.9) the 4-hour has no chart of its own that posts (2.17.1: the 3-hour chart's)
        L.al.ok = S.tlOk; L.al.d = eD; L.al.h3 = eH; L.al.m3 = eM;
        // (2.59.0, CobBoxLogic 1.31.0) the squares under the arrows: the daily (5 PM session), 4-hour and hourly candle now, their open from this chart's own candles
        if (S.rsN == S.E.B.size() && S.rsT.size() == S.E.B.size()) { const swc::Bar& f = S.formBar;
            L.al.c[0] = cbx::candleNow(S.rsT, S.rsO, f.t, f.o, f.c, S.tick, [](long long t) { return aln::sess(t); });
            L.al.c[1] = cbx::candleNow(S.rsT, S.rsO, f.t, f.o, f.c, S.tick, [](long long t) { return swc::hrKeyP(t, swc::H4_P); });
            L.al.c[2] = cbx::candleNow(S.rsT, S.rsO, f.t, f.o, f.c, S.tick, [](long long t) { return swc::hrKeyP(t, swc::LTF_P); }); L.al.cOk = f.c > 0;   // (2.17.6) the 30-minute arrow
            // (2.67.0) markdown / markup: the arrows' rotations - a "-" arrow = its ZigZag's own direction -, the daily and the 4-hour candle now, the last closed hour against the Session VWAP
            const int rD = eD ? eD : S.dayC.dir, r4 = eH ? eH : S.h4C.dir, r1 = eM ? eM : S.h30C.dir; const long long hk = swc::hrKeyP(f.t, swc::LTF_P); const bool v = closed && S.vOk && !S.V.B.empty() && S.V.B.back().t == f.t;
            const swc::HourC hc = v ? swc::lastHour(S.V.B, S.V.VW, hk + 1, f.t, S.tick) : swc::lastHour(S.E.B, S.E.VW, hk, f.t, S.tick);   // the market closed: the hour just over is closed too
            if (S.tlOk && L.al.cOk) L.al.ph = swc::phaseOf(rD, L.al.c[0], r4, L.al.c[1], r1, hc);
            char pb[240]; std::snprintf(pb, sizeof pb, "%s | candle %s | daily rotation %d candle %d | 4-hour rotation %d candle %d | hourly rotation %d, last closed hour %s: open %.10g close %.10g VWAP %.10g", L.al.ph > 0 ? "MU" : L.al.ph < 0 ? "MD" : "-", cbx::clock12(f.t).c_str(), rD, L.al.c[0], r4, L.al.c[1], r1, hc.key ? cbx::clock12(hc.key * 3600).c_str() : "none", hc.o, hc.c, hc.vw); if (S.phPost != pb) { S.phPost = pb; bb::bbSet(std::string("LRA_PHC_") + S.E.mkt + "_" + std::to_string(S.spb), pb); } } }
    bb::bbSet(std::string("LRA_CBX_") + S.E.mkt, cbx::encode(ms, L));
    try { srhPublish(S, ms); } catch (...) {}   // (1.52.0) the Stop Run pane's row for this market
#else
    (void)S;
#endif
}
// (1.52.0, Rassul 2026-12-05 14:51-15:57 CT, mockup stoprun-pane.html v6, "This is good. Build.") this market's Stop Run row: today's
// session candles with their buy / sell volume (IRT volume at price; closed candles cached, the forming one read fresh), today's HOD / LOD
// stats levels (LRA-KeyLevels-<MKT>.csv, every 10 s) and the nightly's line (LRA-StopRunHL-<MKT>.csv, every 30 s, strict) -> LRA_SRH_<MKT>
// (1.96.0 review) the PC's clock in local seconds (the candles' time base), 0 if unknown
#ifdef SWC_TEST_CLOCK
long long swcTestClock = 0;   // tests: the PC's clock, local seconds (0 = the real one)
#endif
static long long swcClockLocal() {
#ifdef SWC_TEST_CLOCK
    if (swcTestClock) return swcTestClock;
#endif
    std::time_t tt = std::time(nullptr); struct tm lt; std::memset(&lt, 0, sizeof lt);
#if defined(_WIN32)
    if (localtime_s(&lt, &tt) != 0) return 0;
#else
    if (!localtime_r(&tt, &lt)) return 0;
#endif
    long long y = lt.tm_year + 1900; const unsigned mo = (unsigned)lt.tm_mon + 1, dd = (unsigned)lt.tm_mday;
    y -= mo <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + dd - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (era * 146097 + (long long)doe - 719468) * 86400 + lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec;
}
// (2.0.7, Rassul 2026-12-16 14:10 CT "ok.. build" - the 2.0.6 review M1 / L2) the daily / 3-hour line's forming segment: once the market is closed
// (4 - 5 PM, Friday 4 PM - Sunday 5 PM) the candle is finished - its own close's colour, posted as LRA_PWF_<MKT>_<spb> for the 3-minute chart's
// Trend row; while it is open, a 3-minute override in force (the 3-minute chart's LRA_ALN_ post, under 10 minutes old) - else the last close's
// colour (ma3Layout / ma3PinLast). Worked out at most once a second.
[[maybe_unused]] static void swcFormPin(SWState& Z, std::vector<swc::Prim>& P, const swc::View& v) {
    if (!Z.vOk || !Z.haveForm || Z.V.B.size() <= Z.E.B.size() || Z.E.B.size() <= (size_t)swc::MA_N || Z.E.mkt.empty()) return;
    const int fi = (int)Z.E.B.size(); const long long ms = swcSteady();
    const int kSpb = Z.spb >= 72000 && Z.spb <= 90000 ? 86400 : Z.spb == aln::HTF_P ? (int)aln::HTF_P : 0; if (!kSpb) return;
    if (swc::formDone(Z.formBar.t, kSpb, swcClockLocal())) {   // (review M2) the market closed and the candle's period over
        const swc::Bar& f = Z.formBar; const long long kk = (long long)Z.E.B.size() * 1000003LL ^ f.t ^ (Z.gen << 40) ^ std::llround((f.h + f.l + f.c) * 1000.0);
        if (kk != Z.fdK) { Z.fdCol = kSpb == 86400 ? swc::legLast(Z.E, &f) : swc::closedWith(Z.E, f); Z.fdK = kk; Z.pwfMs = -100000; }
        swc::ma3PinAt(P, v, fi, Z.fdCol);
        const std::string key = bb::key("LRA_PWF_", Z.E.mkt, kSpb, std::string());
        if (key != Z.pwfKey && !Z.pwfKey.empty()) bb::bbSet(Z.pwfKey, std::string());   // (review L6) another market / bar size: the old post goes
        if (key != Z.pwfKey || ms - Z.pwfMs >= 5000 || ms < Z.pwfMs) { Z.pwfKey = key; Z.pwfMs = ms;
            bb::bbSet(key, std::to_string(ms) + "|" + std::to_string(Z.fdCol) + "|" + std::to_string(Z.E.B.size() + 1) + "|" + std::to_string(f.t)); }
        return; }
    if (P.empty()) return;   // (2.0.9 review L2) no MA line to pin: nothing to read
    if (ms - Z.fpMs >= 1000 || ms < Z.fpMs) { Z.fpMs = ms; Z.fpCol = 0; std::string s; aln::Tl T;
        if (bb::bbGet(aln::key(Z.E.mkt), s) && aln::decode(s, ms, 600000, T) && (kSpb == 86400 ? T.curS == aln::sess(Z.formBar.t) : T.curK == aln::bkey(Z.formBar.t))) Z.fpCol = swc::ovInForce(T, kSpb == 86400); }   // (review L4) the same day / 3-hour candle
    if (Z.fpCol != 0) swc::ma3PinAt(P, v, fi, Z.fpCol);
}
void SWC_CLASS::srhPublish(SWState& S, long long ms) {
#ifdef SWC_ZIG
    const swc::Engine& D = S.vOk ? S.V : S.E; const int n = (int)D.B.size(); if (n < 3 || !(S.tick > 0)) return;
    const long long sess = srh::sessionOf(D.B[(size_t)n - 1].t);
    int j0 = n - 1; while (j0 > 0 && srh::sessionOf(D.B[(size_t)j0 - 1].t) == sess) --j0;
    RTARRAYP vap(barVolumeProfile); std::vector<srh::Cdl> C; C.reserve((size_t)(n - j0));
    for (int j = j0; j < n; ++j) {
        const swc::Bar& b = D.B[(size_t)j]; srh::Cdl c; c.t = b.t; c.o = b.o; c.h = b.h; c.l = b.l; c.c = b.c;
        const bool forming = j >= (int)S.E.B.size();
        const auto it = forming ? S.srhBS.end() : S.srhBS.find(b.t);
        if (it != S.srhBS.end()) { c.buy = it->second.first; c.sell = it->second.second; }
        else { cppExtension::BARSTATISTICS st; if (swcVapAt(S, j, &vap, &st) > 0 && st.buyVolume >= 0 && st.sellVolume >= 0) {
                c.buy = st.buyVolume; c.sell = st.sellVolume; if (!forming) S.srhBS[b.t] = std::make_pair(c.buy, c.sell); } }
        C.push_back(c);
    }
    while (S.srhBS.size() > 2000) S.srhBS.erase(S.srhBS.begin());
    const std::string flex = swcFlex();
    if (!flex.empty() && (ms - S.srhKeyMs >= 10000 || ms < S.srhKeyMs)) {
        S.srhKeyMs = ms; S.srhKeys.clear();
        std::ifstream f((flex + SWC_SEP "LRA-KeyLevels-" + S.E.mkt + ".csv").c_str(), std::ios::binary);
        if (f) { std::string text, ln; size_t bytes = 0; while (std::getline(f, ln) && bytes < 65536) { bytes += ln.size() + 1; text += ln + "\n"; }
            std::vector<hsw::Lv> lv; if (hsw::parseKeys(text, (long long)std::time(nullptr), 12 * 3600, lv)) for (const hsw::Lv& x : lv) S.srhKeys.push_back(std::make_pair(x.name, x.px)); }
    }
    if (!flex.empty() && (ms - S.srhParMs >= 30000 || ms < S.srhParMs)) {
        S.srhParMs = ms; srh::Par P; std::string why = "no file";
        std::ifstream f((flex + SWC_SEP "LRA-StopRunHL-" + S.E.mkt + ".csv").c_str(), std::ios::binary);
        if (f) { std::vector<std::string> L; std::string ln; while (std::getline(f, ln) && L.size() < 32) L.push_back(ln); if (!srh::parse(L, S.E.mkt, P, why)) P = srh::Par(); else why = "tuned"; }
        S.srhPar = P; S.srhWhy = why;
    }
    const double open = srh::rthOpen(C, S.E.mkt, S.spb);
    srh::Run r;
    if (open > 0 && !S.srhKeys.empty()) {
        const std::vector<srh::Lv> L = srh::statLevels(S.srhKeys, open);
        const double adr = S.srhPar.adr > 0 && S.srhPar.adrSess == srh::dateOf(sess) ? S.srhPar.adr : -1.0;
        std::vector<srh::Stop> feed; { std::string fv; if (bb::bbGet(std::string("LRA_SRS_") + S.E.mkt, fv)) srh::parseStops(fv, feed); }   // (1.55.0) the order feed's graded stops (Reversal Read / lsSR)
        r = srh::latest(C, L, S.E.mkt, S.spb, S.tick, S.srhPar.minX, S.srhPar.maxAdr, adr, nullptr, nullptr, &feed);
    }
    {   // (1.96.0, Rassul 2026-12-14 10:16 CT "i am not using stop spike indicator , can another indicator place the badge instead ?", 10:24 "the way it was
        // designed before", 10:27-10:31 the deeper rule) no Stop Spike journal of today for this market = Price Wave decides the SR / SRc / c itself
        // (BarStopRun.h: Stop Spike's rules on the closed candles) and the RS box's SR row shows the latest of THOSE, so the badge and the box agree
        const long long lastT = S.E.B.empty() ? 0 : S.E.B.back().t; long long mt = 0, sz = 0;
        const std::string jp = flex.empty() || lastT <= 0 ? std::string() : spm::pathOf(flex, S.E.mkt, S.spb, spm::dateOf(lastT));
        S.bsrOn = !flex.empty() && lastT > 0 && !spm::stat2(jp, mt, sz);
        if (!S.bsrOn) { S.bsrM.clear(); S.bsrN = (size_t)-1; S.bsrSS = LLONG_MIN; S.bsrInfo = flex.empty() ? "no lsFlexLevels folder" : "off (lsStopSpike writes today's journal)"; }
        else {
            // (review) 5:00-5:30 PM before the new session's first candle closed: the key levels file has already rolled to the new session, so
            // keep the last decision; once a new session's candle closes, the old session's badges are frozen (never recomputed with the new levels)
            const long long ssLast = bsr::sessStartOf(lastT), clk = swcClockLocal(), ssClk = clk > 0 ? bsr::sessStartOf(clk) : LLONG_MIN;
            const bool rolling = clk > 0 && ssClk > ssLast && clk - ssClk < 30 * 60;
            if (!rolling && (S.bsrN != S.E.B.size() || S.bsrLastT != lastT || S.bsrKeyMs != S.srhKeyMs)) {
                if (S.bsrSS != LLONG_MIN && S.bsrSS != ssLast) { if (ssLast > S.bsrSS) { S.bsrPrevM = S.bsrM; S.bsrPast[S.bsrSS] = S.bsrM; } else { S.bsrPrevM.clear(); S.bsrPast.erase(ssLast); } S.bsrM.clear(); }
                S.bsrSS = ssLast;
                S.bsrN = S.E.B.size(); S.bsrLastT = lastT; S.bsrKeyMs = S.srhKeyMs;
                std::vector<bsr::Bar> BB; const size_t from = S.E.B.size() > 2000 ? S.E.B.size() - 2000 : 0; BB.reserve(S.E.B.size() - from);
                for (size_t q = from; q < S.E.B.size(); ++q) { const swc::Bar& b = S.E.B[q]; bsr::Bar x; x.t = b.t; x.o = b.o; x.h = b.h; x.l = b.l; x.c = b.c; x.v = b.v; BB.push_back(x); }
                std::vector<bsr::Lv> LV; LV.reserve(S.srhKeys.size()); for (const auto& k : S.srhKeys) { bsr::Lv v; v.name = k.first; v.px = k.second; LV.push_back(v); }
                int om = 0, cm = 0; if (!svl::rthOf(S.E.mkt.c_str(), om, cm)) om = 8 * 60 + 30;
                std::vector<bsr::Why> W; S.bsrM = bsr::calls(BB, LV, S.spb, om, S.tick, &W);
                int nCob = 0;
                {   // (2.5.0, Rassul 2026-12-17 15:13 CT "make sure you look for the stoprun no matter the level around the origin of the cobs", 15:32 "Yes";
                    // cob-origin-sr-mockup.html) a stop run at every Cob origin of this session, whatever level the Cob swept (BarStopRun 1.5.0 cobRuns)
                    std::vector<bsr::CobO> CO;
                    for (const swc::Wave& w : S.E.W) { if (!w.cob || w.s < 0 || w.s >= (int)S.E.B.size() || S.E.B[(size_t)w.s].t <= ssLast) continue;
                        const std::pair<std::string, double> ns = S.E.nearestSwept(w); if (ns.first.empty()) continue;
                        bsr::CobO c; c.t = S.E.B[(size_t)w.s].t; c.side = -w.dir; c.px = ns.second; c.name = ns.first; CO.push_back(c); }
                    const std::vector<spm::Mark> CR = bsr::cobRuns(BB, CO, S.tick, S.bsrM, &W);
                    for (const spm::Mark& m : CR) if (!m.c) ++nCob;
                    if (!CR.empty()) { S.bsrM.insert(S.bsrM.end(), CR.begin(), CR.end());
                        std::sort(S.bsrM.begin(), S.bsrM.end(), [](const spm::Mark& a, const spm::Mark& b) { return a.t != b.t ? a.t < b.t : a.c < b.c; }); }
                }
                // (2.6.1, Rassul 2026-12-17 18:14-18:19 CT ES 3:03 PM, CL 10:39 / 9:21 AM, ES Dec 14 2:57 PM "its a high right ?", "fix it", "another example":
                // the SR badges were worked out for this session only and kept for the previous one only when this run saw the 5 PM roll - IRT reopened in
                // the evening lost the day's, and older days had none, while a Cob needs one) every earlier session on the chart is worked out ONCE from its
                // own candles and its own key levels (the engine's: the levels file has rolled), with its Cob origins, and kept (frozen); a session this run
                // saw live keeps the badges it had at the roll
                {   int p = (int)S.E.B.size() - 1, nNew = 0;
                    while (p > 30 && nNew < 40) {
                        while (p >= 0 && S.E.B[(size_t)p].t > ssLast) --p;
                        if (p <= 30) break;
                        const long long ss = bsr::sessStartOf(S.E.B[(size_t)p].t);
                        int q0 = p; while (q0 > 0 && S.E.B[(size_t)q0 - 1].t > ss) --q0;
                        if (!S.bsrPast.count(ss) && p - q0 >= 30) {
                            std::vector<bsr::Bar> PB; const int f2 = std::max(0, p + 1 - 2000); PB.reserve((size_t)(p + 1 - f2));
                            for (int q = f2; q <= p; ++q) { const swc::Bar& b = S.E.B[(size_t)q]; bsr::Bar x; x.t = b.t; x.o = b.o; x.h = b.h; x.l = b.l; x.c = b.c; x.v = b.v; PB.push_back(x); }
                            std::vector<bsr::Lv> PL;
                            if ((int)S.E.cls.size() > p) { const auto it = S.E.L.find(S.E.cls[(size_t)p].sess); if (it != S.E.L.end()) for (const auto& kv : it->second) { bsr::Lv v; v.name = kv.first; v.px = kv.second; PL.push_back(v); } }
                            std::vector<spm::Mark> PM = bsr::calls(PB, PL, S.spb, om, S.tick);
                            std::vector<bsr::CobO> PC;
                            for (const swc::Wave& w : S.E.W) { if (!w.cob || w.s < q0 || w.s > p) continue;
                                const std::pair<std::string, double> ns = S.E.nearestSwept(w); if (ns.first.empty()) continue;
                                bsr::CobO c; c.t = S.E.B[(size_t)w.s].t; c.side = -w.dir; c.px = ns.second; c.name = ns.first; PC.push_back(c); }
                            const std::vector<spm::Mark> PR = bsr::cobRuns(PB, PC, S.tick, PM);
                            PM.insert(PM.end(), PR.begin(), PR.end());
                            std::sort(PM.begin(), PM.end(), [](const spm::Mark& a, const spm::Mark& b) { return a.t != b.t ? a.t < b.t : a.c < b.c; });
                            S.bsrPast[ss] = PM; ++nNew;
                        }
                        p = q0 - 1; if (p < 0) break;
                    }
                }
                auto hm = [](long long t) { const long long d = ((t % 86400) + 86400) % 86400; char b[16]; std::snprintf(b, sizeof b, "%02lld:%02lld", d / 3600, (d % 3600) / 60); return std::string(b); };
                int nl = 0; for (const bsr::Lv& v : LV) if (bsr::sideOf(v.name)) ++nl;   // (review) the stop-run levels only
                std::string info = "on," + std::to_string(nl) + " levels,BV " + std::to_string(bsr::BV_MIN) + " or BVMax " + std::to_string(bsr::BVMAX_MIN) + " or VolTH 2.0x up,runs";   // (1.98.0) BarStopRun 1.2.0; (2.4.0) 1.3.0 + VolTH 2.0x and more than the candle before
                int nr = 0; for (const spm::Mark& m : S.bsrM) if (!m.c) { if (++nr <= 6) info += " " + std::string(m.self ? "SRc " : "SR ") + hm(m.t) + " " + m.lvl; }
                if (!nr) { info += " none"; }
                info += ",cob origins " + std::to_string(nCob) + ",earlier sessions " + std::to_string(S.bsrPast.size()) + ",turned away";
                int nw = 0; for (size_t q = W.size(); q-- > 0 && nw < 4; ++nw) info += " " + hm(W[q].t) + " " + W[q].lvl + " " + W[q].why + ";";
                if (W.empty()) info += " none";
                S.bsrInfo = info;
            }
            srh::Run b2; for (const spm::Mark& m : S.bsrM) if (!m.c && m.t >= b2.t) { b2.ok = true; b2.dir = m.side < 0 ? 1 : -1; b2.name = m.lvl; b2.key = m.lvl; b2.t = m.t; }
            r = b2;
        }
        bb::bbSet(std::string("LRA_BSR_") + S.E.mkt + "_" + std::to_string(S.spb), bb::clean(S.bsrInfo, 380));
    }
    S.srhRun = r;
    bb::bbSet(std::string("LRA_SRH_") + S.E.mkt, srh::encode(ms, sess, r));
#else
    (void)S; (void)ms;
#endif
}
// (1.32.0) two boxes: the RS box top left of the price pane, right after the Event Calendar (its rectangle from the board) or at the
// pane's left edge; the Cob box at the bottom centre of the candles. Never right of the last bar; chips wrap onto more lines
#if defined(SWC_ZIG) && !defined(SWC_HTF)
// (2.34.0, Rassul 2026-12-27 05:48 CT "below the rs box , dynamically a warning line ... 30m before any major report ... as well as 30 min before market close",
// warning_line.html, 05:54 "yes") WarnLine.h: S.wlnL = the lines at `clock` (at most once a second). Files: at most 256 KB, only this market's rows are kept
void SWC_CLASS::warnLines(SWState& S, long long clock, long long ms) {
    const std::string& mkt = S.E.mkt; if (mkt.empty()) { S.wlnL.clear(); return; }
    if (mkt != S.wlnMkt) { S.wlnMkt = mkt; S.wlnCal = ecal::File(); S.wlnF = wln::Feed(); S.wlnL.clear(); S.wlnMs = S.wlnClock = -100000; S.wlnMt[0] = S.wlnMt[1] = S.wlnSz[0] = S.wlnSz[1] = -1; }
    if (clock == S.wlnClock) return;
    if (ms - S.wlnMs >= 15000 || ms < S.wlnMs) { S.wlnMs = ms;
        const std::string flex = swcFlex();
        for (int k = 0; k < 2 && !flex.empty(); ++k) {
            const std::string p = flex + SWC_SEP + (k ? "LRA-Warn-" + mkt + ".csv" : std::string("LRA-Calendar-ALL.csv")); long long mt = -1, sz = -1;
            if (!spm::stat2(p, mt, sz)) { if (S.wlnMt[k] != -1 || S.wlnSz[k] != -1) { S.wlnMt[k] = S.wlnSz[k] = -1; if (k) S.wlnF = wln::Feed(); else S.wlnCal = ecal::File(); } continue; }
            if ((mt == S.wlnMt[k] && sz == S.wlnSz[k]) || sz <= 0 || sz > 256 * 1024) continue;
            std::ifstream f(p.c_str(), std::ios::binary); if (!f) continue;   // being replaced: the next look
            const std::string t((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()); S.wlnMt[k] = mt; S.wlnSz[k] = sz;
            if (k) S.wlnF = wln::parse(t, mkt);
            else { ecal::File F = ecal::parse(t); F.ev.erase(std::remove_if(F.ev.begin(), F.ev.end(), [&](const ecal::Ev& e) { return e.mkt != mkt; }), F.ev.end()); S.wlnCal = F; } } }
    S.wlnClock = clock;
    std::vector<wln::Rng> B;
    if (!S.wlnF.heads.empty() && S.spb > 0 && S.spb <= 300) { const size_t n = S.E.B.size(), a = n > 8000 ? n - 8000 : 0; B.reserve(n - a + 1);   // the days before too: the same clock time
        for (size_t i = a; i < n; ++i) { wln::Rng r; r.t = S.E.B[i].t; r.r = S.E.B[i].h - S.E.B[i].l; r.v = S.E.B[i].v; B.push_back(r); }
        if (S.haveForm && (B.empty() || S.formBar.t > B.back().t)) { wln::Rng r; r.t = S.formBar.t; r.r = S.formBar.h - S.formBar.l; r.v = S.formBar.v; B.push_back(r); } }
    std::string why; const std::vector<ecal::Ev> cal = ecal::source(S.wlnCal, mkt, clock / 60, &why);
    S.wlnL = wln::lines(mkt, clock, cal, S.wlnF, B, S.spb);
    std::string info = std::string("WarnLine ") + wln::VERSION + ",calendar " + why + ",LRA-Warn " + S.wlnF.why + ",now"; for (const wln::Line& l : S.wlnL) info += " [" + l.text + "]"; if (S.wlnL.empty()) info += " none";
    if (info != S.wlnInfo) { S.wlnInfo = info; bb::bbSet(std::string("LRA_WLN_") + mkt + "_" + std::to_string(S.spb), bb::clean(info + ",since " + wln::hm(clock), 380)); }
}
#endif
static const bool CBX_COB_BOX = false;   // (1.69.3) the bottom Cob box off
void SWC_CLASS::cobBoxDraw(SWState& S, const RCT& pane, int lastX) {
#ifdef SWC_ZIG
    const long long ms = cbxSteadyMs();
    std::time_t tt = std::time(nullptr); struct tm lt; std::memset(&lt, 0, sizeof lt);
#if defined(_WIN32)
    if (localtime_s(&lt, &tt) != 0) return;
#else
    if (!localtime_r(&tt, &lt)) return;
#endif
    long long y = lt.tm_year + 1900; const unsigned mo = (unsigned)lt.tm_mon + 1, dd = (unsigned)lt.tm_mday;
    y -= mo <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + dd - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long long clock = (era * 146097 + (long long)doe - 719468) * 86400 + lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec;   // the PC's clock (Central), local seconds
    std::vector<cbx::Line> lines;
    for (const char* m : cbx::ORDER) { std::string v; cbx::Line L; if (bb::bbGet(std::string("LRA_CBX_") + m, v) && cbx::decode(m, v, ms, L)) {
        if (const long long pc = swcClockLocal()) if (pc - L.now > cbx::STALE_S && !swc::mktClosed(pc)) { L.al.cOk = false; L.al.ph = 0; }
        if (L.al.ph) if (const long long pc = swcClockLocal()) { const long long tod = ((L.now % 86400) + 86400) % 86400; if (pc - L.now > cbx::STALE_S && (tod < 15 * 3600 + 45 * 60 || tod > 16 * 3600 + 5 * 60)) L.al.ph = 0; }   // (2.67.0 review 1) a chart that stopped before the close: no MD / MU in the 4 - 5 PM break either
          // (2.59.0 review) that market's chart has had no candle for 15 minutes (its RS says "*"): no squares - they say what its candles are NOW
        lines.push_back(L); } }
    std::vector<cbx::RsChip> rs = cbx::rsLine(lines, clock);
    {   // (1.94.0, Rassul 2026-12-13 12:50-14:06 CT, sr-row-hodlod-mockup.html) the SR row in the RS box: every market's latest stop run from the board
        // - lsStopSpike's confirmed runs (LRA_SSP_) first, Price Wave's own rule (LRA_SRH_) only for a market with no Stop Spike pane - as the old
        // SR column read them (1.56.0); the column itself is gone
        std::vector<cbx::SrIn> sr;
        if (cbx::SIG_SR) for (const char* m : srh::ORDER) { std::string v; srh::Line L;   // (2.19.1) no stop runs on the Signal row
            const bool got = (bb::bbGet(std::string("LRA_SSP_") + m, v) && srh::decode(m, v, ms, L)) || (bb::bbGet(std::string("LRA_SRH_") + m, v) && srh::decode(m, v, ms, L));
            if (got && L.dir != 0) { cbx::SrIn x; x.mkt = m; x.dir = L.dir; x.t = L.t; x.lv = L.name; sr.push_back(x); } }
        cbx::attachSR(rs, sr, clock);
    }
    const std::vector<cbx::CobChip> cobs = cbx::cobLine(lines, clock);
    const char* sy = getSymbol(); const char* cl = getChartLabel(); int roomR = pane.right;   // (2.15.2) the price area's right edge: the calendar's room ends there
    {   // (1.36.0, Rassul 2026-12-04 12:07 CT "the cob should go to the next line, it should not go beyond the price pane", "it should not go beyond the price
        // line into the vol area") the right edge = the last bar or the price area's right edge (left of the Limit Profile's columns), whichever is nearer -
        // a chart scrolled back puts the last bar off screen
        RCT scale; scale.getScaleRect(); int axisR = pane.right; if (scale.left > pane.left && scale.left < pane.right && scale.right >= scale.left) axisR = scale.left - 2;
        S.peers.step(sy ? sy : "", getSecondsPerBar(), cl ? cl : "", ms, 0u);
        cb::In in; in.paneL = pane.left; in.paneT = pane.top; in.paneB = pane.bottom; in.axisR = axisR;
        in.levels = S.peers.on[cb::LEVELS]; in.levelsW = S.peers.w[cb::LEVELS]; in.delta = S.peers.on[cb::DELTA]; in.deltaW = S.peers.w[cb::DELTA];
        in.dealer = S.peers.on[cb::DEALER]; in.dealerW = S.peers.w[cb::DEALER]; in.big = S.peers.on[cb::BIG]; in.bigW = S.peers.w[cb::BIG];
        const cb::Layout Lc = cb::layout(in); const int pr = (Lc.ok && Lc.margin > 0) ? Lc.priceRight : axisR;
        roomR = pr > pane.left + 120 ? pr : axisR;
        if (pr > pane.left + 120) lastX = std::min(lastX, pr); }
    FONT fb; fb.id = HELVETICA; fb.size = 10; fb.style = BOLD; FONT fn = fb; fn.style = PLAIN;   // (1.32.0) 10 pt (was 9)
    const cbx::TextW tw = [this, &fb, &fn](const std::string& s, bool b) { setFont(b ? fb : fn); return (int)getTextWidth(s.c_str(), -1) + 1; };
    const int lineH = 15;
    auto paint = [&](const cbx::Layout& Lo) {
        for (const cbx::Item& i : Lo.items) {
            if (i.k == 3) { setPen((COLOR)i.col, 1, P_SOLID); RCT r; r.set(swcC(i.x0), swcC(i.y0), swcC(i.x1), swcC(i.y1)); r.draw(1, (COLOR)i.col, (COLOR)cbx::C_BG, DRAW_OPAQUE, PAT_SOLID); }
            else if (i.k == 0) { setPen((COLOR)i.col, 1, P_SOLID); RCT r; r.set(swcC(i.x0), swcC(i.y0), swcC(i.x1), swcC(i.y1)); r.draw(0, (COLOR)i.col, (COLOR)i.col, DRAW_OPAQUE, PAT_SOLID); }
            else if (i.k == 4) {   // a small solid triangle, row by row (the chart font has no arrows)
                const int h = std::max(3, i.y1 - i.y0), w = std::max(3, i.x1 - i.x0), cx = (i.x0 + i.x1) / 2;
                for (int k = 0; k < h; ++k) { const int half = (int)((double)(i.dir > 0 ? k : h - 1 - k) * w / (2.0 * h)); RCT r; r.set(swcC(cx - half), swcC(i.y0 + k), swcC(cx + half + 1), swcC(i.y0 + k + 1)); r.draw(0, (COLOR)i.col, (COLOR)i.col, DRAW_OPAQUE, PAT_SOLID); } }
            else { setFont(i.k == 1 ? fb : fn); setTextColor((COLOR)i.col); RCT r; r.set(swcC(i.x0), swcC(i.y0), swcC(i.x1 + 2), swcC(i.y1)); r.drawText(i.s.c_str(), false, false); }
        }
    };
    // (1.54.2, Rassul 21:59 his ES chart: a "Swept" chip of lsHodLod sat on the Signal row) a drawn box's rectangle goes on the banner board,
    // re-set on change or every 20 s, cleared when not drawn / the chart's symbol or bar size changed
    auto pubRect = [&](const char* pre, std::string& kS, std::string& vS, long long& mS, bool ok, int l, int t, int r, int b) {
        if (!sy || !cl) return;
        const std::string key = bb::key(pre, sy, getSecondsPerBar(), cl);
        const std::string val = ok ? std::to_string(l) + "|" + std::to_string(t) + "|" + std::to_string(r) + "|" + std::to_string(b) : std::string();
        if (key != kS && !kS.empty()) bb::bbSet(kS, std::string());
        if (key != kS || val != vS || (ok && (ms - mS >= 20000 || ms < mS))) { bb::Rect rc; rc.l = l; rc.t = t; rc.r = r; rc.b = b;
            bb::bbSet(key, ok ? bb::encBanner(ms, rc) : std::string()); kS = key; vS = val; mS = ms; }
    };
    {   // (1.32.0) the RS box: top, chips two rows tall. (2.15.2, Rassul 2026-12-23 08:36 CT "move the calendar to the right so we will have more vertical space
        // for the options profile and align the rs box to be right next to the options profile giving the calendar more space on the right") right of the
        // Options Profile's column (LRA_OPC_; not on the chart = the pane's left edge); the calendar goes right of this box, into the room posted below.
        // An entry of any age counts (its plugin clears it when it goes): the box never jumps after a quiet minute
        int x0 = pane.left; const int y0 = pane.top; std::string v; bb::Rect r;
        if (sy && cl && bb::bbGet(bb::key("LRA_OPC_", sy, getSecondsPerBar(), cl), v) && !v.empty() && bb::decBanner(v, -1, r) && r.l >= pane.left - 2 && r.l <= pane.left + 40 && r.r > r.l) x0 = r.r + 1;   // (review) also when little room is left: then no box, never one on the column
        const int maxW = lastX - x0 - 2;
        if (maxW >= 120) { const cbx::Layout Lo = cbx::rsLayout(rs, x0, y0, maxW, lineH, tw, cbx::rsHeader(clock), roomR - 2 - x0 - 165);   /* (2.17.2) equal columns only while the calendar keeps its 165 px */ bool rsOk = false; if (Lo.w > 0 && y0 + Lo.h <= pane.bottom) { paint(Lo); rsOk = true; }
            int rsB = Lo.t + Lo.h;   // (2.34.0) the box with its warning line(s): one rectangle on the board, so everything that keeps off the box keeps off them too
#ifndef SWC_HTF
            if (rsOk) try { warnLines(S, clock, ms); cbx::Layout Lw;
                for (const wln::Row& w : wln::layout(S.wlnL, Lo.l, rsB, Lo.w, pane.bottom, [&](const std::string& s) { return tw(s, true); })) {
                    Lw.items.push_back(cbx::Item{ 0, w.x0, w.y0, w.x1, w.y1, wln::C_WARN, "", 0 }); Lw.items.push_back(cbx::Item{ 1, w.tx, w.ty - 1, w.x1 - 2, w.ty - 1 + lineH, cbx::C_BLACK, w.text, 0 }); rsB = w.y1; }
                if (!Lw.items.empty()) paint(Lw); } catch (...) {}
#endif
            pubRect("LRA_RSB_", S.rsbKey, S.rsbVal, S.rsbMs, rsOk, Lo.l, Lo.t, Lo.l + Lo.w, rsB);
            pubRect("LRA_ECF_", S.ecfKey, S.ecfVal, S.ecfMs, rsOk, Lo.l + Lo.w + 1, Lo.t, std::max(Lo.l + Lo.w + 2, roomR - 2), rsB); }   // (2.34.0 review) its bottom = the box with the warning line: a calendar without room beside it goes under both   // (2.15.2) the calendar's room; (review) posted also when it is empty: the calendar then goes under this box, never on it
        else { pubRect("LRA_RSB_", S.rsbKey, S.rsbVal, S.rsbMs, false, 0, 0, 0, 0); pubRect("LRA_ECF_", S.ecfKey, S.ecfVal, S.ecfMs, false, 0, 0, 0, 0); }
    }
    const int srRight = pane.left;   // (1.94.0) the SR column on the left is gone - its row is in the RS box; its board rectangle is cleared
    pubRect("LRA_SRB_", S.srbKey, S.srbVal, S.srbMs, false, 0, 0, 0, 0);
    {   // (1.32.0, Rassul 09:30 "I want the cob line moved to bottom center with the latest to the left") the Cob box: bottom centre of the
        // candles (the pane's left edge to the last bar), newest left; its rectangle goes on the banner board (LRA_CBB_) so lsHodLod puts the
        // Level line on top of it. No Cobs / no room = no box and the entry cleared.
        const int minX = std::max((int)pane.left, srRight), maxX = lastX - 2;   // (1.52.0) right of the Stop Run pane
        // (1.69.3, Rassul 2026-12-08 05:16 CT "the cob line can be removed becasue we have a sginal line at the top") not drawn: no layout,
        // so the banner-board entry below is cleared too
        cbx::Layout Lo; if (CBX_COB_BOX && maxX - minX >= 120) Lo = cbx::cobLayout(cobs, (minX + maxX) / 2, pane.bottom, minX, maxX, lineH, tw);
        const bool ok = Lo.w > 0 && Lo.t > pane.top + 40;
        if (ok) paint(Lo);
        if (sy && cl) {
            const std::string key = bb::key("LRA_CBB_", sy, getSecondsPerBar(), cl);
            bb::Rect rc; rc.l = Lo.l; rc.t = Lo.t; rc.r = Lo.l + Lo.w; rc.b = Lo.t + Lo.h;
            const std::string val = ok ? std::to_string(rc.l) + "|" + std::to_string(rc.t) + "|" + std::to_string(rc.r) + "|" + std::to_string(rc.b) : std::string();
            if (key != S.cbbKey && !S.cbbKey.empty()) bb::bbSet(S.cbbKey, std::string());   // the chart's symbol / bar size changed: the old entry goes
            if (key != S.cbbKey || val != S.cbbVal || (ok && (ms - S.cbbMs >= 20000 || ms < S.cbbMs))) {
                bb::bbSet(key, ok ? bb::encBanner(ms, rc) : std::string()); S.cbbKey = key; S.cbbVal = val; S.cbbMs = ms; }
        }
    }
#else
    (void)S; (void)pane; (void)lastX;
#endif
}
// (2.14.0) the session chart's mouse price: IRT redraws this chart only for its own ticks / mouse, so this looks at the board: a new price under
// 1.5 s old and newer than this chart's own (the mouse is on the session chart) -> one redraw at most every 180 ms; the line drawn went stale ->
// one redraw to clear it. (2.15.0, Rassul 2026-12-22 09:17-09:28 CT "when i am moving my mouse over a prior session high , i should see something like
// a cross hair or highlight on the 3 min chart ltf, just like when i do it on the 3min , i see it on the session") IRT calls calc only every ~6 s, so
// most posts were missed: a 200 ms clock looks too (createTimer, as lsHodLod's countdown); the same price again (the mouse resting) = no redraw
void SWC_CLASS::xhsPoll(SWState& S) {
    const long long now = cbxSteadyMs(); if (now - S.xsPollMs < 40 && now >= S.xsPollMs) return;
    S.xsPollMs = now;
    long long xm = -1; float xp = 0;
    const bool fresh = swcXhs(S.mkt.c_str(), xm, xp) && now >= xm && now - xm < SWC_XHS_MS && xm > S.xhMs;
    if (fresh) { if (xp != S.xsPx && (now - S.xsInvMs >= 180 || now < S.xsInvMs)) { S.xsPx = xp; S.xsInvMs = now; invalidateChart(false); } }   // a price already asked for (drawn, or off this pane): nothing
    else { S.xsPx = 0; if (S.xsDrawn) { S.xsDrawn = false; S.xsInvMs = now; invalidateChart(false); } } }
void SWC_CLASS::xhsStart(SWState& S) {   // once per chart state, on the price-chart builds only
#ifdef SWC_ZIG
    if (S.xtTried || S.xtOn || !S.keyed) return;
    S.xtTried = true; int id = 5200 + (int)(((uintptr_t)&S >> 4) % 700); while (xhsTimers().count(id)) ++id;
    if (createTimer(id, 200) == RTX_OK) { S.xtId = id; S.xtOn = true; xhsTimers()[id] = &S; }
#else
    (void)S;
#endif
}
void SWC_CLASS::xhsStop(SWState& S) { if (S.xtOn) { destroyTimer(S.xtId); S.xtOn = false; } if (S.xtId) xhsTimers().erase(S.xtId); S.xtId = 0; }
int SWC_CLASS::timer(RTX_EVENT* e) {
    if (!e) return RTX_FAIL;
    const std::map<int, SWState*>::const_iterator it = xhsTimers().find(e->v.timer.id); if (it == xhsTimers().end() || !it->second) return RTX_FAIL;   // not ours
    try { ++it->second->xtFires; xhsPoll(*it->second); } catch (...) {}
    return RTX_OK; }
void SWC_CLASS::pump() {
    SWState* S = slot_.get(this, true); if (!S) return;
    if (!identify(*S)) return;
#ifdef SWC_ZIG
    try { xhsStart(*S); xhsPoll(*S); } catch (...) {}   // (2.14.0; 2.15.0: + its own clock) the session chart's mouse price
#endif
#if defined(SWC_HTF) && defined(SWC_ZIG)
    // (1.99.7) the 3-hour / daily chart posts its 3-MA colour at the LAST CLOSED candle (swc::lastMaState of the live view of the closed candles:
    // +1 green, -1 red, 0 grey - 17:30 "it is based on the last close"; worked out once per new closed candle) for the 3-minute charts' Align
    // row: LRA_PWR_<MKT>_<seconds per bar> = "<ms>|<state>|<bars>", every 5 s; the key goes empty when the chart changes market / bar size
    auto pwrPost = [](SWState& Z) {
        const long long nms = swcSteady();
#ifdef SWC_DAILY
        const int kSpb = Z.spb >= 72000 && Z.spb <= 90000 ? 86400 : 0;   // (review L) a daily chart: whatever seconds per bar IRT gives a day (20-25 h)
#else
        const int kSpb = Z.spb == aln::HTF_P ? (int)aln::HTF_P : 0;   // (2.20.0) the 4-hour chart (was the 3-hour one)
#endif
        const bool mine = kSpb > 0 && Z.E.B.size() > (size_t)swc::MA_N && !Z.E.mkt.empty();
        const std::string key = mine ? bb::key("LRA_PWR_", Z.E.mkt, kSpb, std::string()) : std::string();
        if (key != Z.pwrKey) { if (!Z.pwrKey.empty()) bb::bbSet(Z.pwrKey, std::string()); Z.pwrKey = key; Z.pwrMs = -100000; }
        if (!mine || (nms - Z.pwrMs < 5000 && nms >= Z.pwrMs)) return;
        const int d = Z.pwrSt;   // closedSt (below): worked out once per closed candle
        bb::bbSet(key, std::to_string(nms) + "|" + std::to_string(d) + "|" + std::to_string(Z.E.B.size()) + "|" + std::to_string(Z.E.B.back().t)); Z.pwrMs = nms; };   // (2.0.0 second review M1) + the last closed candle's END time
    // (1.99.7) the MA colour at the last closed candle, worked out once per closed candle / new market / replay (review H1: the generation is in the
    // key, so a symbol switch with the same dates never keeps the old market's colour)
    auto closedSt = [](SWState& Z) {
        if (Z.E.B.size() <= (size_t)swc::MA_N) { Z.pwrSt = 0; Z.pwrK = LLONG_MIN; return; }
        const swc::Bar& b = Z.E.B.back(); const long long kk = (long long)Z.E.B.size() * 1000003LL ^ b.t ^ (Z.E.B.front().t << 1) ^ (Z.gen << 40) ^ std::llround((b.h + b.l + b.c) * 1000.0);
#ifdef SWC_DAILY
        if (kk != Z.pwrK) { Z.pwrSt = swc::legLast(Z.E); Z.pwrK = kk; } };   // (2.18.0) the daily: the ZigZag leg and its close
#else
        if (kk != Z.pwrK) { Z.pwrSt = swc::closedMa(Z.E); Z.pwrK = kk; } };
#endif
        //   // (2.0.4 review L5) = lastMaState(liveView(E)) without the copy (t_align2000 checks it on every candle)
#endif
#ifdef SWC_DAILY
    // (1.99.7) lsPriceWaveDaily: the bars, the live view (the ZigZag and the MA draw from it) and the rotation post - nothing else (no tuning,
    // no volume at price, no tests, no other posts)
    feed(*S);
    try { live(*S); } catch (...) { S->vOk = false; }
    try { closedSt(*S); pwrPost(*S); } catch (...) {}
    return;
#else
    try { tuneRead(*S); } catch (...) { }
#if defined(SWC_HTF)
    try { swcKlvRead(*S); } catch (...) {}   // (2.21.0)
#endif
    feed(*S);
#if defined(SWC_ZIG) && !defined(SWC_HTF)
    try { swcKlvPost(*S); } catch (...) {}   // (2.21.0)
#endif
    try { live(*S); } catch (...) { S->vOk = false; }
#endif
#if defined(SWC_HTF) && defined(SWC_ZIG) && !defined(SWC_DAILY)
    try { closedSt(*S); pwrPost(*S); } catch (...) {}
    try {   // (2.0.0) the 3-hour chart's daily colour (lsPriceWaveDaily's post when under 10 minutes old, else its own 3-hour candles' days) and the closed
            // days' colours its signals are judged by, once a second
        SWState& Z = *S;
        if (Z.haveForm && (Z.spb == aln::HTF_P || Z.spb == 10800) && !Z.E.mkt.empty()) { const long long ms = swcSteady(), cs = aln::sess(Z.formBar.t);
            if (ms - Z.alMs >= 1000 || ms < Z.alMs || !Z.tlOk || cs != Z.hdS) { Z.alMs = ms; Z.hdS = cs;   // (second review L1) a new session: at once
                if (!Z.hisLoaded || Z.hisMkt != Z.E.mkt) { Z.hisLoaded = true; Z.hisMkt = Z.E.mkt; swcAlnLoad(Z, false); }   // (second review M3) the days' colours the 3-minute chart kept
                const swc::AlignOut a = swc::alignOf(Z.E.B, &Z.formBar, Z.spb, Z.E.mkt, Z.tick, Z.alC); int d = a.d, x = 0; bool pD = false; std::string v; long long te = LLONG_MIN, prevS = LLONG_MIN;
                for (size_t i = Z.E.B.size(); i-- > 0;) if (aln::sess(Z.E.B[i].t) < cs) { prevS = aln::sess(Z.E.B[i].t); break; }
                if (bb::bbGet(bb::key("LRA_PWR_", Z.E.mkt, 86400, std::string()), v) && swc::decPwr(v, ms, 600000, x, &te) && (te == LLONG_MIN || prevS == LLONG_MIN || aln::sess(te) == prevS)) { d = x; pD = true; }
                const long long nowL = swcClockLocal(); const bool stale = nowL > 0 && nowL - Z.formBar.t > Z.spb;
                Z.hD = d; Z.hisD.walk(Z.alC.tlD); if (!stale) Z.hisD.use(cs - 1, d, pD); Z.hisD.trim(2000); Z.hisDv = Z.hisD.vec(); Z.tlOk = true;
                Z.ovDv = Z.alC.wD.ov; } }   // (2.18.0) the daily chip's changes inside a day   // (review H1) the day's colour in force, frozen once the day is over
        else Z.tlOk = false;
    } catch (...) { S->tlOk = false; }
#endif
#ifndef SWC_HTF
    try { alignRead(*S); } catch (...) { S->tlOk = false; }   // (2.0.0) before the Cob box: its Align row shows these colours
    try { cobBoxPublish(*S); } catch (...) {}
#endif
    try { wavePoc(*S); } catch (...) { S->wp = swc::WavePoc(); S->wp.why = "fault"; }
    try { wavePocAll(*S); } catch (...) { S->wpAll.clear(); }
    try { lwStep(*S); } catch (...) { for (auto& q : S->wpAll) q.second.lpPx = q.second.tg[0].px = q.second.tg[1].px = 0; }   // (2.25.0)
    try { bsStep(*S); } catch (...) {}   // (2.50.0)
    try { barPocFill(*S); } catch (...) {}   // (2.27.0)
    try { pocFill(*S); } catch (...) {}
    try { lpcRead(*S); } catch (...) { S->E.lpf = swc::LpFeed(); }
    try { tlKeepSync(*S); } catch (...) { S->tlKeep.clear(); S->E.tlKeep.clear(); }
    try { tgcRead(*S); } catch (...) { S->E.tgf = swc::LpFeed(); }   // (1.93.0)
    try { tgKeepSync(*S); } catch (...) { S->tgKeep.clear(); S->E.tgKeep.clear(); }   // (1.93.0)
    if (S->vForce) { try { live(*S); } catch (...) { S->vOk = false; } }   // (2.12.2) a new P / feed: the live view rebuilt in this update (its Tpoc badges at once) -
    // was: on the next update, which on a closed market (after a restart) may never come
    try { htlRead(*S); } catch (...) { S->htl = swc::HtfLv(); S->htlWhy = "fault"; }   // (1.99.3)
#ifdef SWC_ZIG
    try { deltaFill(*S); const swc::Engine& D = S->vOk ? S->V : S->E; S->dt = swc::deltaMarks(D, S->dl, &S->htl, (int)S->E.B.size()); } catch (...) { S->dt.clear(); }   // (1.99.4) the delta arrows
#ifndef SWC_DAILY
    try { bgParm(*S); if (swc::H30_POC_ON) h30Fill(*S); if (S->spb == 180 || S->spb >= 10800) bb::bbSet(std::string("LRA_BGC_") + S->E.mkt + (S->spb == 180 ? "_180" : "_HTF"), std::string(S->h30On ? "on," : "off,") + std::to_string(S->h30Per / 60) + "-min,POC of " + std::to_string(S->h30poc.size()) + "," + S->bgWhy); } catch (...) { S->h30poc.clear(); S->h30try.clear(); S->h30acc.clear(); S->h30accK = LLONG_MIN; }   // (2.12.6) the 30-minute candles' POCs
#endif
#endif
#if defined(SWC_HTF) && defined(SWC_ZIG)
    try {   // (1.99.3 review M4) Price Wave HTF: the last 3-hour levels re-stamped every 5 s from calc, so a 3-hour chart that is not being painted
        // (minimized, covered, another page) keeps them on the 3-minute chart; draw() still posts every change
        const long long nms = swcSteady();
        if (!S->htlPost.empty() && !S->htlPostSym.empty() && S->spb == aln::HTF_P && nms - S->htlPostMs >= 5000) { swc::HtfLv h; std::string why;
            const size_t k = S->htlPost.find('|');
            if (k != std::string::npos && swc::decHtl(std::string("0") + S->htlPost.substr(k), -1, 0, h, why)) {
                bb::bbSet(bb::key("LRA_HTL_", S->htlPostSym, 0, std::string()), swc::encHtl(nms, h)); S->htlPostMs = nms; } } } catch (...) {}
#endif
    try { recTests(*S); } catch (...) { ++S->testFails; }
    try { orderFlow(*S); } catch (...) { S->ofAt.clear(); }
    try { status(*S); } catch (...) { ++S->statusFails; }
    try { record(*S); } catch (...) { ++S->statusFails; }
}

int SWC_CLASS::draw(void) {
    SWState* S = slot_.get(this, false);
    if (!S || S->E.B.size() < 2) return RTX_OK;   // draw never reads bars
    try {
        const long n = getBarCount(); if (n < 2) return RTX_OK;
        if (n == (long)S->off + (long)S->raw.size() + 1) { try { if (askPocs(*S)) { S->vForce = true; live(*S); } } catch (...) {} }   // (2.29.0) a quiet or shut market
        int vs = 0, ve = (int)n - 1; if (getVisibleBars(&vs, &ve) != RTX_OK) { vs = 0; ve = (int)n - 1; }
        RCT pane; pane.getPaneRect(false);
        const int off = S->off;
        swc::View v; v.l = pane.left; v.t = pane.top; v.r = pane.right; v.b = pane.bottom;
        v.first = vs - off; v.last = ve - off; v.bw = std::max(1, (int)getPixelsPerBar());
        v.X = [this, off](int j) { PNT p; p.set(j + off, 0.0f, kBarCenter); return (double)p.h; };
        FONT fb; fb.id = HELVETICA; fb.size = 10; fb.style = BOLD;
        FONT fp = fb; fp.style = PLAIN;
        FONT fsm = fb; fsm.size = 8; fsm.style = PLAIN;   // (1.23.0) the small 2nd line of a badge (B thrust, Cob level), smaller than the badge name
        FONT fbi = fb; fbi.style = BOLD_ITALIC;   // (2.70.0) the easier Rly's name
        FONT fbs = fb; fbs.size = 8;   // (2.0.8) the Rly / Cob box ratio (Prim::sm): 8 pt bold (was 10)
        v.textW = [this, &fb](const std::string& s) { setFont(fb); return (int)getTextWidth(s.c_str(), -1); };
        v.textH = 14;
        v.htf = S->E.htf();   // (1.80.0) a 3-hour+ chart: the 3-hour rules, compact block boxes, key-level lines
        { PNT p; p.set((int)n - 1, 0.0f, kBarCenter); v.lastX = std::min((int)pane.right, (int)p.h + v.bw / 2 + 1); }   // nothing right of the last bar
#ifdef SWC_ZIG
        v.Y = [this](double px) { return (double)getVerticalDrawPosition((float)px); };
#ifdef SWC_DAILY
        {   // (1.99.7) lsPriceWaveDaily: the 3-candle MA, then the ZigZag lines over it (both 2 px as on the 3-hour chart, the live leg dashed), from
            // the live view - nothing else
            const swc::Engine& T = S->vOk ? S->V : S->E;
            std::vector<swc::Prim> P; { std::vector<swc::Prim> MA0; swcFormPin(*S, MA0, v); }   // (2.0.9, Rassul 16:31 "remove the moving average lines") no MA line; swcFormPin still posts the finished candle's colour (LRA_PWF_)
            const int nC = (int)S->E.B.size() + (S->haveForm && swc::formDone(S->formBar.t, 86400, swcClockLocal()) ? 1 : 0);   // (2.18.0) the closed days: a leg stays grey until one of their closes confirms it
            const std::vector<swc::Prim> Z = swc::zigLines(T, v, nC); P.insert(P.end(), Z.begin(), Z.end());
            const int L = pane.left, Tp = pane.top, R = pane.right, Bt = pane.bottom;
            for (const swc::Prim& p : P) {
                if (std::max(p.x0, p.x1) < L || std::min(p.x0, p.x1) > R || std::max(p.y0, p.y1) < Tp || std::min(p.y0, p.y1) > Bt) continue;   // off the pane
                setPen((COLOR)p.col, p.thin ? 1 : 2, p.dash ? P_DASH : P_SOLID);
                PNT a; a.h = swcC(p.x0); a.v = swcC(p.y0); a.setDrawPosition();
                PNT b; b.h = swcC(p.x1); b.v = swcC(p.y1); b.drawLineTo(); }
            // (2.0.2, Rassul 05:01-05:02 CT "the zig zags should have prices ... i dont see it on the dly price wave", "Same as 3-hour") the ratio at
            // each pivot, as on the 3-hour / 3-minute charts (bold 10 pt, green up / red down); nothing right of the last bar
            v.t = Tp; v.b = Bt; v.l = L; v.r = R;
            for (const swc::Prim& p : swc::zigRatios(T, v, nC)) {
                if (p.y0 < Tp || p.y1 > Bt || p.x0 < L || p.x1 > R) continue;
                setFont(fb); setTextColor((COLOR)p.col);
                RCT r; r.set(swcC(p.x0), swcC(p.y0), swcC(p.x1 + 2), swcC(p.y1)); r.drawText(p.s.c_str(), false, false); }
            return RTX_OK; }
#endif
        // (1.5.0, Rassul 07:53 CT "coordinate all the badges so they dont conflict") the labels lsBreakout (L), lsZzoComboMarks (Z) and lsCobSignal
        // (K) drew are taken: our ratios and badges stack past them. Ours go on the board as 'S' (lsRevReadMarks keeps clear of all four).
        const swc::Engine& D = S->vOk ? S->V : S->E;
        const char* sy0 = getSymbol(); const char* chl0 = getChartLabel(); const std::string bsym = sy0 ? sy0 : "", bchart = chl0 ? chl0 : "";
        const long long bms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
        try { std::map<long long, int> at; for (int j = std::max(0, v.first - 2); j <= v.last + 1 && j < (int)D.B.size(); ++j) at[D.B[(size_t)j].t] = j;
            std::vector<sb::Ev> ev;
            for (const char kind : { 'L', 'Z', 'K' }) { ev.clear(); if (!sb::readAll(kind, bsym, getSecondsPerBar(), bchart, bms, ev)) continue;
                for (const sb::Ev& x : ev) { const auto it = at.find(x.bar); if (it == at.end() || !(x.val > 0) || x.val > 400) continue; const int j = it->second;
                    int l = 0, t = 0, r = 0, b = 0; sb::tagBox(x, (int)std::lround(v.X(j)), (int)std::lround(v.Y(D.B[(size_t)j].h)), (int)std::lround(v.Y(D.B[(size_t)j].l)), l, t, r, b);
                    swc::Prim k; k.k = 0; k.x0 = l; k.y0 = t; k.x1 = r; k.y1 = b; v.keep.push_back(k); } } } catch (...) { v.keep.clear(); }
        try { std::string ev; bb::Rect er; const char* ecl = getChartLabel(); if (!bsym.empty() && ecl && bb::bbGet(bb::key("LRA_ECR_", bsym, getSecondsPerBar(), ecl), ev) && !ev.empty() && bb::decBanner(ev, -1, er) && er.r > er.l && er.b > er.t) {   // (2.15.3) the calendar
                swc::Prim k; k.k = 0; k.x0 = er.l - 1; k.y0 = er.t - 1; k.x1 = er.r + 1; k.y1 = er.b + 1; v.avoid.push_back(k); } } catch (...) { v.avoid.clear(); }
        std::vector<swc::Prim> P = swc::keyLevelLayout(D, v, S->tick);   // (1.80.0) the key-level lines first (under everything), 3-hour+ charts only
        try { barPocFill(*S); } catch (...) {}   // (2.27.0 review) a quiet or shut market: the history is read from draw too
        try { wavePocQuiet(*S); } catch (...) {}   // (2.70.1) and the wave profiles
#ifndef SWC_DAILY
        if (swc::H30_POC_ON) try { bgParm(*S); h30Fill(*S); } catch (...) { S->h30poc.clear(); S->h30try.clear(); S->h30acc.clear(); S->h30accK = LLONG_MIN; }   // (2.65.0 review) the background candles' POCs too: IRT calls calc once on a shut market; at most once a second
#endif
#if defined(SWC_HTF) && defined(SWC_ZIG)
        try { const std::vector<swc::Prim> BP = swc::barPocLayout(v, S->bp, S->bpForm, v.l, v.avoid); P.insert(P.begin(), BP.begin(), BP.end()); } catch (...) {}   // (2.57.0, Rassul 2026-12-29 15:44 CT) each candle's POC on the 4-hour chart, under everything
#endif
        std::vector<swc::Prim> offR2; int xTgt = v.l; int xLeft = v.l, xRight = v.r;   // (2.27.0) the price area: right of the Options Profile's columns; scrolled back, up to the last candle on the screen
#ifndef SWC_HTF
        if (ve < (int)n - 1) { PNT pr; pr.set(ve, 0.0f, kBarCenter); xRight = std::min(v.r, (int)pr.h + v.bw / 2 + 1); }
        if (S->spb == 180) try { std::vector<swc::Prim> offR = v.avoid; const auto rectOf = [&](const char* k, bb::Rect& r) { std::string q; return !bsym.empty() && bb::bbGet(bb::key(k, bsym, getSecondsPerBar(), bchart), q) && !q.empty() && bb::decBanner(q, -1, r) && r.r > r.l && r.b > r.t; };
            bb::Rect r; if (rectOf("LRA_OPC_", r) && r.l >= pane.left - 2 && r.l <= pane.left + 40) xLeft = std::max(xLeft, r.r + 1);
            xTgt = xLeft; if (rectOf("LRA_OWC_", r) && r.l >= xLeft - 4 && r.l <= xLeft + 40) xTgt = std::max(xTgt, r.r + 1);   // (2.28.0 review) T1 / T2 at the left edge: right of its "Last 30 min" column too
            for (const char* k : { "LRA_RSB_", "LRA_HLB_", "LRA_SRB_", "LRA_OWC_" }) if (rectOf(k, r)) { swc::Prim q; q.k = 0; q.x0 = r.l; q.y0 = r.t; q.x1 = r.r; q.y1 = r.b; offR.push_back(q); }
            offR2 = offR; const std::vector<swc::Prim> BP = swc::barPocLayout(v, S->bp, S->bpForm, xLeft, offR); P.insert(P.begin(), BP.begin(), BP.end()); } catch (...) {}
#endif
#ifndef SWC_DAILY
        std::vector<swc::Prim> H30; bgParm(*S); if (S->h30On) { try { H30 = swc::h30Layout(D, v, S->h30poc, S->h30Per); } catch (...) { H30.clear(); } }   // (2.12.6) the background candles under everything: (2.65.0) put in at the end, cut around the other shading
#endif
        swc::HtfLvDraw hlv; int hlvR = -1; (void)hlvR;   // (1.99.3) the 3-hour P / LPoc on the 3-minute chart: under everything but the band (drawn first, translucent); (1.99.4) its label bound
#ifndef SWC_HTF
        if (S->htl.ok && !D.B.empty()) {
            int labR = pane.right;   // (review H1) the labels end left of the other indicators' right-side columns (Key Levels, Liquidity, Options, LMT F, Delta), as the Cob box does
            try { RCT scale; scale.getScaleRect(); int axisR = pane.right; if (scale.left > pane.left && scale.left < pane.right && scale.right >= scale.left) axisR = scale.left - 2;
                S->peersH.step(bsym, getSecondsPerBar(), bchart, bms, 0u);
                cb::In in; in.paneL = pane.left; in.paneT = pane.top; in.paneB = pane.bottom; in.axisR = axisR;
                in.levels = S->peersH.on[cb::LEVELS]; in.levelsW = S->peersH.w[cb::LEVELS]; in.delta = S->peersH.on[cb::DELTA]; in.deltaW = S->peersH.w[cb::DELTA];
                in.dealer = S->peersH.on[cb::DEALER]; in.dealerW = S->peersH.w[cb::DEALER]; in.big = S->peersH.on[cb::BIG]; in.bigW = S->peersH.w[cb::BIG];
                const cb::Layout Lc = cb::layout(in); labR = (Lc.ok && Lc.margin > 0) ? Lc.priceRight : axisR; } catch (...) { labR = pane.right; }
            hlv = swc::htfLvLayout(S->htl, v, D.B.back().c, S->tick, labR); hlvR = labR; P.insert(P.end(), hlv.p.begin(), hlv.p.end()); }
#endif
        // (1.38.0) the Wave POC next: under the ZigZag and badges; (1.69.0) every Rly / Cob since the last RTH open, oldest first
        v.of = [S, &D](int j, bool bull) { if (j < 0 || j >= (int)D.B.size()) return std::string(); const auto it = S->ofAt.find(D.B[(size_t)j].t); return it == S->ofAt.end() ? std::string() : (bull ? it->second.first : it->second.second); };   // (1.47.0)
#if defined(SWC_ZIG) && defined(SWC_HTF) && !defined(SWC_DAILY)
        // (2.0.0) the 3-hour chart: a signal shows when the daily colour (the last day closed before its session; today = the daily chart's / own) and
        // the colour its own candle closed with agree, and it points their way; the forming candle = the last closed one's colour
        v.gate = [S](long long t, int dir) {
            if (!S->tlOk) return false;
            int d = 0; const long long s = aln::sess(t);
            if (s >= aln::sess(S->formBar.t)) d = S->hD; else d = aln::before(S->hisDv, s);   // (review H1 / L5) the used colours, binary search
            d = aln::ovAt(S->ovDv, s, t, d);   // (2.0.5) a 3-hour close through the day before
            int h = 0;
            if (!S->stH.empty()) { if (t > S->stH.back().first) h = S->stH.back().second;
                else { const auto it = std::lower_bound(S->stH.begin(), S->stH.end(), std::make_pair(t, INT_MIN)); if (it != S->stH.end() && it->first == t) h = it->second; } }
            (void)d; return h != 0 && h == dir; };   // (2.4.0, Rassul 2026-12-17 09:31 "lets limit this just to the 3 hr") the 3-hour chart too: its own 3-hour colour alone (2.0.0 - 2.3.2: d == h && dir == d)
        v.gateC = [](long long, int) { return true; };   // (2.4.0, Rassul 10:51 "lets use this cob definition") a Cob and what hangs off it: no rotation gate
#elif defined(SWC_ZIG) && !defined(SWC_HTF)
        v.gate = [S](long long t, int dir) { return S->tl1Ok && swc::hrShow(S->tl1, t, dir); };   // (2.12.9, Rassul 13:45 "update the 3hr rotatin to instead be the hourly") the hourly colour (2.0.0 - 2.12.8: aln::show, the 3-hour)
        v.gateC = [](long long, int) { return true; };   // (2.4.0, Rassul 2026-12-17 10:51 "lets use this cob definition") a Cob and what hangs off it: no rotation gate (2.0.4 - 2.3.2: aln::showD)
#endif
#if !defined(SWC_HTF)
        // (2.4.0, Rassul 2026-12-17 11:11 CT "if ther eare multiple badges, show the SR stop run badge first") the stop-run badges are placed FIRST, on
        // their candle (under the low, green: sell stops / over the high, red: buy stops) and kept free (v.keep), so the Rly / Cob / test badges go
        // beyond them; (11:10 "i need to see stop runs badge !") no rotation gate on a stop run. Every stop run lsStopSpike confirmed (its journal) and
        // Price Wave's own (BarStopRun) when no Stop Spike journal of today exists; the latest per Price Wave wave (1.70.0); "SR" / "SRc" over the level
        // on line 2, a small "c" on the confirming candle; never right of the last candle
        struct SrBox { int x0, y0, x1, y1; bool low; std::string top, lvl; }; std::vector<SrBox> srBox;
        std::vector<std::pair<long long, int> > srT;   // (2.7.1) every SR / SRc candle drawn (all sessions, not only the visible ones): local seconds, side
        try { const swc::Engine& D2 = S->vOk ? S->V : S->E; const int nB = (int)D2.B.size();
            if (nB > 1 && !S->E.mkt.empty() && S->spb > 0) {
                S->ssm.refresh(swcFlex(), S->E.mkt, S->spb, D2.B[(size_t)nB - 1].t, cbxSteadyMs());
                std::vector<spm::Mark> all = spm::marks(S->ssm.files);
                if (S->bsrOn) all.insert(all.end(), S->bsrM.begin(), S->bsrM.end());
                for (const auto& kv : S->bsrPast) all.insert(all.end(), kv.second.begin(), kv.second.end());   // (2.6.1) every earlier session's (the previous one: frozen at the roll when this run saw it)
                // (2.17.8, Rassul 2026-12-24 10:18 CT "the dly rotation up will be a requirement for a bullish stop run") a run of the stops under a low (bullish) only with the daily chip up at
                // its candle, over a high only with it down; no chip = none
                if (swc::SIG_DAILY && S->spb < 1800) all.erase(std::remove_if(all.begin(), all.end(), [S](const spm::Mark& m) { int d = 0, h = 0; if (S->tlOk) aln::at(S->tl, m.sr ? m.sr : m.t, d, h); return m.side == 0 || d != (m.side < 0 ? 1 : -1); }), all.end());
                const std::vector<spm::Mark> M = spm::latestPerWave(all, [&](long long t, int side) -> long long {
                    int lo2 = 0, hi2 = nB - 1, j2 = -1; while (lo2 <= hi2) { const int md = (lo2 + hi2) / 2; if (D2.B[(size_t)md].t == t) { j2 = md; break; } if (D2.B[(size_t)md].t < t) lo2 = md + 1; else hi2 = md - 1; }
                    if (j2 < 0) return -1;
                    for (size_t k = D2.W.size(); k-- > 0;) { const swc::Wave& w = D2.W[k]; if (w.e < j2) break; if (w.dir == side && w.s < j2 && j2 <= w.e) return (long long)D2.B[(size_t)w.s].t; }
                    return -1; });
                for (const spm::Mark& m : M) if (!m.c && m.side != 0) srT.push_back(std::make_pair(m.t, m.side < 0 ? -1 : 1));   // (2.7.1)
                const long long tA = D2.B[(size_t)std::max(0, v.first)].t, tB = D2.B[(size_t)std::min(nB - 1, std::max(0, v.last))].t;
                for (const spm::Mark& m : M) { if (m.t < tA || m.t > tB) continue;
                    int lo = 0, hi = nB - 1, j = -1; while (lo <= hi) { const int md = (lo + hi) / 2; if (D2.B[(size_t)md].t == m.t) { j = md; break; } if (D2.B[(size_t)md].t < m.t) lo = md + 1; else hi = md - 1; }
                    if (j < 0) continue;
                    const bool low = m.side < 0; const std::string top = m.c ? std::string("c") : swc::srTop(m.self, swc::bvMaxAt(D2.B, j));   // (2.6.3) "SR 99+": the SR candle's BVMax
                    setFont(fb); int tw0 = (int)getTextWidth(top.c_str(), -1) + 8; if (!m.c && !m.lvl.empty()) { setFont(fp); tw0 = std::max(tw0, (int)getTextWidth(m.lvl.c_str(), -1) + 8); }
                    const int h0 = (m.c || m.lvl.empty()) ? 15 : 30, cx0 = (int)std::lround(v.X(j)), cx = std::min(cx0, v.lastX - 1 - tw0 / 2);   // (2.6.3) the wider "SR 99+" on the last candles: slid left, still over its candle
                    if (cx0 < cx - tw0 / 2) continue;
                    double ex = low ? D2.B[(size_t)j].l : D2.B[(size_t)j].h;   // (2.4.0) under the lowest low (over the highest high) of the candles under the badge: no candle covered
                    for (int q = std::max(0, j - 8); q <= std::min(nB - 1, j + 8); ++q) { const double xq = v.X(q); if (std::fabs(xq - cx) > tw0 / 2.0 + v.bw / 2.0 + 1) continue; ex = low ? std::min(ex, D2.B[(size_t)q].l) : std::max(ex, D2.B[(size_t)q].h); }
                    int y0 = low ? (int)std::lround(v.Y(ex)) + 4 : (int)std::lround(v.Y(ex)) - 4 - h0;
                    auto hits = [&](int a, int b) { for (const swc::Prim& p : v.keep) if (p.x1 >= cx - tw0 / 2 && p.x0 <= cx + tw0 / 2 && p.y1 >= a && p.y0 <= b) return true;
                        for (const SrBox& d : srBox) if (d.x1 >= cx - tw0 / 2 && d.x0 <= cx + tw0 / 2 && d.y1 >= a && d.y0 <= b) return true;
                        return false; };
                    for (int k = 0; k < 6 && hits(y0, y0 + h0); ++k) y0 += low ? h0 + 2 : -(h0 + 2);
                    if (!(y0 > pane.top && y0 + h0 < pane.bottom && cx - tw0 / 2 > pane.left && cx + tw0 / 2 < v.lastX)) continue;
                    SrBox b; b.x0 = cx - tw0 / 2; b.y0 = y0; b.x1 = cx + tw0 / 2; b.y1 = y0 + h0; b.low = low; b.top = top; b.lvl = m.lvl; srBox.push_back(b);
                    swc::Prim k; k.k = 0; k.x0 = b.x0 - 1; k.y0 = b.y0 - 1; k.x1 = b.x1 + 1; k.y1 = b.y1 + 1; v.keep.push_back(k); } } } catch (...) { srBox.clear(); }
#endif
#if defined(SWC_ZIG) && !defined(SWC_HTF) && !defined(SWC_DAILY)
        v.bsLv = [S](long long t, int d) { const auto it = S->bsNm.find(t); return it != S->bsNm.end() && it->second.first == d ? it->second.second : std::string(); };   // (2.50.0)
#endif
        const std::vector<swc::Prim> Z = swc::zigLayout(S->E, v, S->haveForm ? &S->formBar : nullptr, S->vOk ? &S->V : nullptr);   // (1.99.0) laid out first (still drawn last): the 3-hour profiles keep clear of its badges
        try { lwStep(*S); } catch (...) {}   // (2.25.0) a quiet chart: from draw too
        const size_t p0 = P.size(); (void)p0;
        if (S->wpAll.empty()) { const std::vector<swc::Prim> Q = swc::wavePocLayout(S->wp, v, S->tick); P.insert(P.end(), Q.begin(), Q.end()); }
        else { std::vector<swc::Prim> Q = swc::wavePocLayoutAll(S->wpAll, v, S->tick, Z);
            const auto pastCols = [&](std::vector<swc::Prim>& V) { if (S->spb != 180 || xTgt <= v.l) return; std::vector<swc::Prim> W; for (swc::Prim q : V) { if (q.k == 2 && !q.thin && q.y0 == q.y1 && !swc::clipX(q, xTgt, 32000)) continue; if (q.k == 1 && q.x0 < xTgt && (q.s.find("POC") != std::string::npos || q.s.find("Poc") != std::string::npos)) continue; W.push_back(q); } V.swap(W); };   // (2.29.0 review) the POC / LPoc lines of a wave that began left of the screen: right of the Options Profile's columns, as T1 / T2; a label under them goes; the volume boxes as before
            pastCols(Q); P.insert(P.end(), Q.begin(), Q.end());
            std::vector<swc::Prim> all = P; all.insert(all.end(), Z.begin(), Z.end()); std::vector<swc::Prim> Lq = swc::lpocLayoutAll(S->wpAll, v, S->tick, all); pastCols(Lq); P.insert(P.end(), Lq.begin(), Lq.end());
            all.insert(all.end(), Lq.begin(), Lq.end()); const std::vector<swc::Prim> Tq = swc::tgtLayoutAll(S->wpAll, v, S->tick, all, xTgt); P.insert(P.end(), Tq.begin(), Tq.end());
        }   // (2.28.0) the target lines   // (1.99.0) 3-hour: no column / P label over another or over a badge; other charts as before
#ifndef SWC_HTF
        if (S->spb == 180) { std::vector<swc::Prim> ob = swc::candleBoxes(v, D.B, !S->vOk && S->haveForm ? &S->formBar : nullptr); ob.insert(ob.end(), offR2.begin(), offR2.end()); ob.insert(ob.end(), v.keep.begin(), v.keep.end()); for (const swc::Prim& q : hlv.p) { swc::Prim b = q; if (b.k == 2) { b.y0 -= 1; b.y1 += 1; } ob.push_back(b); }   // (2.30.0) their words clear of the candles, the wave lines, the badges and the other boxes
                for (const swc::Prim& z : Z) { if (z.k == 2) swc::lineBoxes(z, ob); else ob.push_back(z); }
                std::vector<swc::Prim> V(P.begin() + (std::ptrdiff_t)p0, P.end()); swc::clearWords(V, v, ob, std::max(v.l, xTgt), std::min(xRight, v.lastX), xRight < v.r); P.resize(p0); P.insert(P.end(), V.begin(), V.end()); }
#endif
#if defined(SWC_HTF)
        if (S->vOk) { std::vector<swc::Prim> MA0; swcFormPin(*S, MA0, v); }   // (2.0.9, Rassul 16:31 "remove the moving average lines") no MA line on the 3-hour chart; the finished candle's post stays
#endif
        P.insert(P.end(), Z.begin(), Z.end());
        if (!S->dt.empty()) { std::vector<swc::Prim> obs = Z; int dtR = -1;   // (1.99.4) the delta arrows, under / over the badges; (review S1 / S2) clear of the 3-hour labels, inside the label bound
#ifndef SWC_HTF
            obs.insert(obs.end(), hlv.p.begin(), hlv.p.end()); dtR = hlvR;
#endif
            dtR = dtR > v.l ? std::min(dtR, v.lastX + 16) : v.lastX + 16;   // never past the gap before the other indicators' columns
            std::vector<swc::DtMark> dtg; for (const swc::DtMark& m : S->dt) if (!v.gate || ((m.cobPar && v.gateC) ? v.gateC : v.gate)((m.cobPar && m.cobT) ? m.cobT : m.tt, m.dir)) dtg.push_back(m);   // (2.0.9 review H2) a Cob's arrow judged at the Cob   // (2.0.0) only the arrows in sync with the rotations; (2.0.4 review M1) a Cob's Tpoc / TLpoc arrow: the daily alone
            const std::vector<swc::Prim> DT = swc::dtLayout(dtg, D, v, obs, dtR); P.insert(P.end(), DT.begin(), DT.end()); }
#ifndef SWC_HTF   // (1.82.0) lsPriceWaveHTF: no label board, no posts to the other indicators
        try { std::vector<sb::Ev> board;
            for (const swc::Prim& p : P) { if ((p.k != 0 && p.k != 1) || p.bar < 0 || p.bar >= (int)D.B.size()) continue; const swc::Bar& cb = D.B[(size_t)p.bar]; sb::Ev e;
                if (sb::tagEv(cb.t, (int)std::lround(v.Y(cb.h)), (int)std::lround(v.Y(cb.l)), p.x0, p.y0, p.x1, p.y1, e)) board.push_back(e); }
            std::stable_sort(board.begin(), board.end(), [](const sb::Ev& a, const sb::Ev& b) { return a.bar < b.bar; });   // the board keeps the newest
            sb::publish('S', bsym, getSecondsPerBar(), bchart, bms, board); } catch (...) {}
        // (1.12.0, Rassul 2026-12-02 13:05-13:08 CT "update the rev tag so it requires a pb or a lvp") our Pb / Lvp pivots for lsCobSignal's Rev:
        // "<ms>|<pivot bar END>,<side>;..." (the live view, newest 80), every draw
        try { std::string pv = std::to_string(bms) + "|"; int cnt = 0;
            for (size_t k = D.W.size(); k-- > 0 && cnt < 80;) { const swc::Wave& w = D.W[k]; if (!(w.pb || w.lvp || w.tst || w.bkt || w.tpoc || w.tlpoc || w.toi) || w.bkoT || w.e < 0 || w.e >= (int)D.B.size()) continue;   // (2.0.3) not a BO / BD's test: lsCobSignal's Rev stays as it was   // (1.27.0) + Tst pivots   // (1.48.0, Rassul 11:25 CT "make sure the blue dot is applicable for all types of pullbacks") + Tbo / Toi
                pv += std::to_string(D.B[(size_t)w.e].t) + (w.dir > 0 ? ",1;" : ",-1;"); ++cnt; }
            bb::bbSet(bb::key("LRA_PBL_", bsym, getSecondsPerBar(), bchart), pv); } catch (...) {}
        // (1.48.0, Rassul 2026-12-05 11:02 CT "update the read info box of the stop run indicator to describe the tags on the pullbacks with their
        // detail") the newest 4 badges with order-flow letters for lsRevRead: "<ms>|<type>:<pivot chart time>:<turn side>:<bar before letters>:<turn / origin letters>;..."
        // (letters without commas; a Rly / Cob has its origin letters in the last field, S first)
        try { std::string pf = std::to_string(bms) + "|"; int cnt = 0; const int nr = (int)S->raw.size();
            for (size_t k = D.W.size(); k-- > 0 && cnt < 4;) { const swc::Wave& w = D.W[k]; if (w.e < 0 || w.e >= nr) continue;
                const char* ty = w.pb ? "Pb" : w.tst ? "Tst" : w.bkt ? "Tbo" : swc::tpocShown(w) ? "Tpoc" : w.tlpoc ? "TLpoc" : w.toi ? "Toi" : w.cob ? "Cob" : w.rly ? "Rly" : nullptr; if (!ty) continue;
                const bool pull = w.pb || w.tst || w.bkt || w.tpoc || w.tlpoc || w.toi; std::string a, b;
                if (pull) { const std::string ln = swc::pullOf(D, v, k); const size_t dot = ln.find('\xB7'); if (dot != std::string::npos) { a = ln.substr(0, dot); b = ln.substr(dot + 1); } }
                else b = swc::originOf(D, v, k);
                auto nc = [](std::string t) { t.erase(std::remove(t.begin(), t.end(), ','), t.end()); return t; };
                const int side = pull ? -w.dir : w.dir;
                pf += std::string(ty) + ":" + std::to_string((long long)S->raw[(size_t)(pull ? w.e : w.s)]) + ":" + (side > 0 ? "1" : "-1") + ":" + nc(a) + ":" + nc(b) + ";"; ++cnt; }
            bb::bbSet(bb::key("LRA_POF_", bsym, getSecondsPerBar(), bchart), pf); } catch (...) {}
        // (1.49.0, Rassul 2026-12-05 11:30 CT "when any type of pullback is occurring and there is a momentum divergence color the indicator") our pullbacks
        // for lsMOM / lsMFI (SweepDiv 1.7.0): "<ms>|<previous same-side pivot chart time>,<pullback pivot chart time>,<pullback dir>;..." (Pb / Tst / Tbo / Toi, newest 60)
        try { std::string pw = std::to_string(bms) + "|"; int cnt = 0; const int nr = (int)S->raw.size();
            for (size_t k = D.W.size(); k-- > 0 && cnt < 60;) { const swc::Wave& w = D.W[k]; if (!(w.pb || w.tst || w.bkt || w.tpoc || w.tlpoc || w.toi) || k < 2 || w.e < 0 || w.e >= nr) continue;
                const swc::Wave& q = D.W[k - 2]; if (q.dir != w.dir || q.e < 0 || q.e >= w.e) continue;
                pw += std::to_string((long long)S->raw[(size_t)q.e]) + "," + std::to_string((long long)S->raw[(size_t)w.e]) + (w.dir > 0 ? ",1;" : ",-1;"); ++cnt; }
            bb::bbSet(bb::key("LRA_PBW_", bsym, getSecondsPerBar(), bchart), pw); } catch (...) {}
        // (1.36.0, Rassul 2026-12-04 12:01-12:04 CT "place a dot on the highest point of the mfi in the rly or cob wave", "for bearish find the highest,
        // for bullish the lowest") our Rly / Cob waves for lsMFI: "<ms>|<start chart time>,<extreme chart time>,<side>;..." (the live view, newest 60)
        try { std::string wv = std::to_string(bms) + "|"; int cnt = 0; const int nr = (int)S->raw.size();
            for (size_t k = D.W.size(); k-- > 0 && cnt < 60;) { const swc::Wave& w = D.W[k]; if (!(w.rly || w.cob) || w.s < 0 || w.e < 0 || w.s >= nr || w.e >= nr) continue;
                wv += std::to_string((long long)S->raw[(size_t)w.s]) + "," + std::to_string((long long)S->raw[(size_t)w.e]) + (w.dir > 0 ? ",1;" : ",-1;"); ++cnt; }
            bb::bbSet(bb::key("LRA_RLW_", bsym, getSecondsPerBar(), bchart), wv); } catch (...) {}
#endif
        // (1.99.2, Rassul 2026-12-15 06:06-07:10 CT "build" the Liquidity Profile for the 3-hour chart) posted by Price Wave HTF too: on a
        // 3-hour chart the latest Rly / Cob or wave over 3 ATR (swc::bigWave), for lsLiquidityColumn on that chart (the key holds the bar size)
        // (1.21.0, lsLimitProfile 2.73.0 the ENT zones) the latest Rly / Cob and whether its pullback runs: "<ms>|<side>,<origin>,<extreme>,<extreme
        // chart time>,<active>,<broken pivots a;b;c>" (prices; active = no candle since has traded beyond the extreme nor closed beyond the origin)
        try { std::string pa = std::to_string(bms) + "|"; const int nr = (int)S->raw.size();
            // whether wave k's pullback still runs (no candle since traded beyond its extreme nor closed beyond its origin, not cut by the limit)
            auto actOf = [&](size_t k) { const swc::Wave& w = D.W[k]; const double ext = w.dir > 0 ? D.B[(size_t)w.e].h : D.B[(size_t)w.e].l; bool act = w.e + 1 < (int)D.B.size();
                const double org0 = w.origin != 0 ? w.origin : (w.s >= 0 && w.s < (int)D.B.size() ? (w.dir > 0 ? D.B[(size_t)w.s].l : D.B[(size_t)w.s].h) : 0.0);
                for (size_t q = (size_t)w.e + 1; q < D.B.size() && act; ++q) { const swc::Bar& b = D.B[q];
                    if (w.dir > 0 ? (b.h > ext || b.c < org0) : (b.l < ext || b.c > org0)) act = false; }
                if (w.cut >= 0) act = false;   // (1.91.0) the pullback look was closed by the limit (4 pullback waves, a bigger / heavier one, the origin touched)
                return act; };
            auto okW = [&](size_t k) { const swc::Wave& w = D.W[k]; return w.e >= 0 && w.e < nr && w.e < (int)D.B.size(); };
            // (1.99.2 review H4) the wave to post: the newest Rly / Cob (as before on every chart). On the 3-hour chart a wave over 3 ATR only when the
            // newest Rly / Cob's pullback no longer runs (its own pullback growing past 3 ATR must not take its place: its LPoc and TLpoc are needed then),
            // and only a complete wave with a closed candle after its extreme (no flip-flop of the forming wave around 3 ATR)
            long long pick = -1; for (size_t k = D.W.size(); k-- > 0;) { const swc::Wave& w = D.W[k]; if ((w.rly || w.cob) && okW(k)) { pick = (long long)k; break; } }
            if (D.htf() && !(pick >= 0 && actOf((size_t)pick))) {
                // (second review H4b) never the Rly / Cob's own counter-wave (its pullback, the wave right after it) unless a candle closed past the
                // Rly / Cob's origin (a real reversal): when price runs on past the Rly's extreme, the Rly stays posted (inactive) until a complete wave
                // over 3 ATR after it exists
                auto counter = [&](size_t k) { if (pick < 0 || (long long)k != pick + 1) return false; const swc::Wave& r = D.W[(size_t)pick]; const swc::Wave& w = D.W[k];
                    if (w.dir == r.dir) return false;
                    const double org = r.origin != 0 ? r.origin : (r.s >= 0 && r.s < (int)D.B.size() ? (r.dir > 0 ? D.B[(size_t)r.s].l : D.B[(size_t)r.s].h) : 0.0);
                    for (int q = std::max(w.s, 0); q < (int)D.B.size(); ++q) { const swc::Bar& b = D.B[(size_t)q]; if (r.dir > 0 ? b.c < org : b.c > org) return false; }
                    return true; };
                for (size_t k = D.W.size(); k-- > 0 && (long long)k > pick;) { const swc::Wave& w = D.W[k];
                    if (!w.live && okW(k) && w.e + 1 < (int)D.B.size() && !counter(k) && swc::bigWave(D, k)) { pick = (long long)k; break; } } }
            auto encPick = [&](long long pk, std::string& out) { for (size_t k = D.W.size(); k-- > 0;) { if ((long long)k != pk) continue; const swc::Wave& w = D.W[k];
                const double ext = w.dir > 0 ? D.B[(size_t)w.e].h : D.B[(size_t)w.e].l; const bool act = actOf(k);
                const double org = w.origin != 0 ? w.origin : (w.s >= 0 && w.s < (int)D.B.size() ? (w.dir > 0 ? D.B[(size_t)w.s].l : D.B[(size_t)w.s].h) : 0.0);
                char t[160]; std::snprintf(t, sizeof t, "%d,%.10g,%.10g,%lld,%d,", w.dir > 0 ? 1 : -1, org, ext, (long long)S->raw[(size_t)w.e], act ? 1 : 0); out += t;
                const std::vector<double> bo = swc::brokenPivots(D, k, 3);   // (1.22.0) the 6th field: the broken pivots "a;b;c" (ENT slot 2)
                for (size_t q = 0; q < bo.size(); ++q) { char u[40]; std::snprintf(u, sizeof u, "%s%.10g", q ? ";" : "", bo[q]); out += u; }
                {   // (1.25.0, lsLimitProfile 2.77.0 the EXIT read) fields 7-8: the pullback's extreme and 1 once it is confirmed (the next wave has started)
                    double pe = 0; int pc = 0;
                    if (k + 1 < D.W.size()) { const swc::Wave& p = D.W[k + 1]; if (p.dir == -w.dir && p.e >= 0 && p.e < (int)D.B.size()) { pe = p.dir < 0 ? D.B[(size_t)p.e].l : D.B[(size_t)p.e].h; pc = k + 2 < D.W.size() ? 1 : 0; } }
                    char u[64]; std::snprintf(u, sizeof u, ",%.10g,%d", pe, pc); out += u; }
                break; } };
            const std::string head = pa; encPick(pick, pa);
            bb::bbSet(bb::key("LRA_PBA_", bsym, getSecondsPerBar(), bchart), pa);
#if defined(SWC_ZIG) && !defined(SWC_HTF) && !defined(SWC_DAILY)
            // (2.54.0) the ZigZag's last swing low and high (chart times; confirmed ones) and the ATR 13 of the last closed candle, for the Limit Profile's PS / CR band: "<ms>|<low>|<high>|<ATR>"
            {   const std::string kq = bb::key("LRA_SWG_", bsym, getSecondsPerBar(), bchart); if (!S->swgKey.empty() && S->swgKey != kq) bb::bbSet(S->swgKey, std::string()); S->swgKey = kq; std::string sv;
                size_t kw = D.W.size(); while (kw > 0 && D.W[kw - 1].live) --kw;   // (2.55.0) the last CONFIRMED swing: the running leg moved the band's start with nearly every candle
                if (kw > 0) { const swc::Wave& w = D.W[kw - 1]; RTARRAYI dq(barDateTime); const auto rt = [&](int i) { return i >= 0 && i < (int)S->raw.size() ? (long long)S->raw[(size_t)i] : i >= 0 && i < (int)D.B.size() && (long)S->off + i < (long)dq.count ? (long long)dq[(int)(S->off + i)] : 0LL; };   // the running candle is not in raw
                    if (rt(w.s) > 0 && rt(w.e) > 0) { if (S->swgN != D.B.size()) { S->swgN = D.B.size(); const std::vector<double> q = swc::wilderAtr(D, swc::WP_ATR_N); S->swgAtr = q.size() >= 2 ? q[q.size() - 2] : 0; }
                        char t[120]; std::snprintf(t, sizeof t, "%lld|%lld|%lld|%.10g", bms, rt(w.dir > 0 ? w.s : w.e), rt(w.dir > 0 ? w.e : w.s), S->swgAtr); sv = t; } }
                bb::bbSet(kq, sv); }
#endif
            // (2.2.0, Rassul 2026-12-16 18:12 CT "lets go back to pullback , target (updto 1.68) and levels liquidity. on the ltf ... this time we can
            // include waves that have breakouts even if they are not completed rly, so i know where to enter and exit , and we can have poc for
            // breakout waves also", 20:15 "go") 3-minute charts: LRA_PBX_ (same fields) = the newest Rly / Cob OR BO / BD wave (w.bko) - read by
            // lsLiquidityColumn only, so the Limit / Options Profiles and the other LRA_PBA_ readers keep the Rly / Cob
            // (2.2.0 review H1 / M3) while the newest Rly / Cob's pullback still runs (actOf), LRA_PBX_ keeps it: the column's LPoc / TgPoc history
            // (LRA_LPC_ / LRA_TGC_) stays on the Rly / Cob, so its TLpoc / TgPoc badges are decided, and a BD inside a Rly's pullback does not
            // take the column away from the zone he buys; a newer BO / BD wave only after that pullback is over
            if (!D.htf()) { long long px = -1;
                if (pick >= 0 && actOf((size_t)pick)) px = pick;
                else for (size_t k = D.W.size(); k-- > 0;) { const swc::Wave& w = D.W[k]; if ((w.rly || w.cob || w.bko) && okW(k)) { px = (long long)k; break; } }
                std::string pb = head; encPick(px, pb); bb::bbSet(bb::key("LRA_PBX_", bsym, getSecondsPerBar(), bchart), pb);
                // (2.17.0) the bigger moves before that wave, for lsOptionsProfile: "<ms>|<side>,<origin>,<extreme's chart time>|<origin>,<extreme>,<counter move>;..." (the first part = the LRA_PBX_ wave it belongs to)
                std::string pm; if (px >= 0) { const std::vector<swc::BigMove> bm = swc::biggerMoves(D, (size_t)px); const std::vector<std::string> f = bb::split(pb.substr(head.size()), ',', 8);
                    if (!bm.empty() && f.size() >= 4) { pm = head + f[0] + "," + f[1] + "," + f[3] + "|"; for (size_t q = 0; q < bm.size(); ++q) { char u[96]; std::snprintf(u, sizeof u, "%s%.10g,%.10g,%.10g", q ? ";" : "", bm[q].org, bm[q].ext, bm[q].cx); pm += u; } } }
                bb::bbSet(bb::key("LRA_PBM_", bsym, getSecondsPerBar(), bchart), pm); }
            // (1.99.3, Rassul 2026-12-15 08:09-08:17 CT) on a 3-hour chart also the wave's P and the column's LPoc (+ its box, the 3-hour ATR) for the
            // 3-minute chart of the same contract: LRA_HTL_ keyed by the symbol only (the latest 3-hour chart drawing wins)
            if (D.htf()) { swc::HtfLv h;
                if (pick >= 0 && (size_t)pick < D.W.size()) { const swc::Wave& w = D.W[(size_t)pick];
                    if (w.s >= 0 && w.e >= 0 && w.e < (int)D.B.size() && w.s < (int)D.B.size()) {
                        const long long ts = D.B[(size_t)w.s].t; double Pp = 0;
                        { const auto it = S->E.poc.find(ts); if (it != S->E.poc.end() && it->second > 0) Pp = it->second; }
                        if (!(Pp > 0)) { const auto it = S->wpAll.find(ts); if (it != S->wpAll.end() && it->second.ok && it->second.pocPx > 0) Pp = it->second.pocPx; }
                        const double org = w.origin != 0 ? w.origin : (w.dir > 0 ? D.B[(size_t)w.s].l : D.B[(size_t)w.s].h), ext = w.dir > 0 ? D.B[(size_t)w.e].h : D.B[(size_t)w.e].l;
                        h = swc::htfLvOf(w.dir, org, ext, Pp, S->E.lpf, S->tick, swc::atrAt(D, (int)D.B.size() - 1), actOf((size_t)pick)); } }
                // (review L5) only a 3-hour chart posts (a 4-hour / daily chart of the contract would make the lines flicker); an empty value only once
                // when the wave loses its levels; (review M4) the last post is re-stamped from calc (htlRepost), so an unpainted 3-hour chart keeps it
                if (getSecondsPerBar() == aln::HTF_P && !bsym.empty()) { const long long nms = swcSteady(); const std::string body = h.ok ? swc::encHtl(0, h) : std::string();
                    if (body != S->htlPost || bsym != S->htlPostSym || (h.ok && nms - S->htlPostMs >= 5000)) {
                        bb::bbSet(bb::key("LRA_HTL_", bsym, 0, std::string()), h.ok ? swc::encHtl(nms, h) : std::string());
                        S->htlPost = body; S->htlPostSym = bsym; S->htlPostMs = nms; } } }
        } catch (...) {}
#ifndef SWC_HTF
        try { const std::string wv = swc::wpcText(S->wp);   // (1.39.0) the Wave POC for the Limit Profile's buy zone (empty = none)
            bb::bbSet(bb::key("LRA_WPC_", bsym, getSecondsPerBar(), bchart), wv.empty() ? std::string() : std::to_string(bms) + "|" + wv); } catch (...) {}
#endif
#else
#if defined(SWC_HTF)
        // (1.83.0) the HTF panes: the waves' blocks only, the name at the top left, no read
#if defined(SWC_HTF_VOL)
        const std::vector<swc::Prim> P = swc::htfPaneLayout(S->vOk ? S->V : S->E, v, 1, std::string("Wave Volume HTF v") + swc::VERSION);
#else
        const std::vector<swc::Prim> P = swc::htfPaneLayout(S->vOk ? S->V : S->E, v, 0, std::string("Price Wave HTF v") + swc::VERSION);
#endif
#else
        {   // (2.0.0 review M4) the pane's Cob / Lvp tags follow the rotations-in-sync rule too: the 3-minute price chart's post (no post yet = as before)
            std::string av; const bool got = !S->E.mkt.empty() && bb::bbGet(swc::hrPostKey(S->E.mkt), av); S->alnR1.read(got ? &av : nullptr, swcSteady());   // (2.12.9) the hourly post (was LRA_ALN_, the 3-hour)
            v.gate = [S](long long t, int dir) { return S->alnR1.show(t, dir); };
            v.gateC = [](long long, int) { return true; }; }   // (2.4.0) the Cob / Lvp tags: no rotation gate (2.0.4 - 2.3.2: alnR.showD)
        const std::vector<swc::Prim> P = swc::paneLayout(S->E, v, S->haveForm ? &S->formBar : nullptr, S->vOk ? &S->V : nullptr);
#endif
#endif
        const int L = pane.left, T = pane.top, R = pane.right, Bt = pane.bottom;
#if defined(SWC_ZIG) && !defined(SWC_HTF) && !defined(SWC_DAILY)
        if (!H30.empty()) try {   // (2.65.0) see swc::h30Cut
            std::vector<swc::Prim> zn; const auto add = [&zn](int x0, int y0, int x1, int y1) { if (x1 < x0 || y1 < y0) return; swc::Prim q; q.k = 0; q.x0 = x0; q.y0 = y0; q.x1 = x1; q.y1 = y1; zn.push_back(q); };
            for (const swc::Prim& q : P) if (q.k == 0 && q.tr) add(std::min(q.x0, q.x1), std::min(q.y0, q.y1), std::max(q.x0, q.x1), std::max(q.y0, q.y1));
            if (hlv.bandY1 > hlv.bandY0 && hlv.bandX1 > hlv.bandX0) add(hlv.bandX0, hlv.bandY0, hlv.bandX1, hlv.bandY1);
            const int nD = (int)D.B.size(); int iLo = -1, iHi = -1; { size_t kw = D.W.size(); while (kw > 0 && D.W[kw - 1].live) --kw; if (kw > 0) { const swc::Wave& w = D.W[kw - 1]; iLo = w.dir > 0 ? w.s : w.e; iHi = w.dir > 0 ? w.e : w.s; } }   // the zones start at the last confirmed swing low / high (LRA_SWG_)
            for (int q = 0; q < 2; ++q) { std::string z0; swc::BsZ z; if (bsym.empty() || !bb::bbGet(bb::key(q ? "LRA_PCB_" : "LRA_OPZ_", bsym, getSecondsPerBar(), bchart), z0) || !swc::decOpz(z0, bms, 7200000LL, z)) continue;   // the pullback's PS / CR, the day's: as the Limit Profile draws them (DealerProfile.cpp, lvp::bandY)
                const double pts = lvp_BAND * (z.atr > 0 ? z.atr : S->swgAtr); if (!(pts > 0) || !std::isfinite(pts)) continue;
                for (int s = 0; s < 2; ++s) { const double k = s ? z.cr : z.ps; if (!(k > 0)) continue; const int iS = s ? iHi : iLo, ys = (int)getVerticalDrawPosition((float)k), yf = (int)getVerticalDrawPosition((float)(s ? k - pts : k + pts)); int t = std::min(ys, yf), b = std::max(ys, yf); if (b - t < 3) { if (s) b = t + 3; else t = b - 3; }
                    const auto xOf = [&](int j) { PNT p0; p0.set((long)(j + off), (float)k); return (int)p0.h; }; const int sw = iS >= 0 ? iS : q ? nD - 1 : std::max(0, nD - 21); if (sw + off > ve) continue;   // (review) a candle off the screen has no usable x: scrolled back to before the zone = none; its start off the left edge = from the edge; its last candle off the right one = to the edge
                    add(sw + off >= vs ? xOf(sw) : L, t, q || nD - 1 + off > ve ? R : xOf(nD - 1), b); } }
            const std::vector<swc::Prim> C = swc::h30Cut(H30, offR2, zn, std::max(L, xLeft), std::min(R, xRight)); P.insert(P.begin(), C.begin(), C.end()); } catch (...) {}
#endif
#if defined(SWC_ZIG) && defined(SWC_HTF) && !defined(SWC_DAILY)
        if (!H30.empty()) try {   // (2.68.0) the daily candles behind the 4-hour ones: first of all, cut around what this chart shades see-through and the calendar
            std::vector<swc::Prim> zn; for (const swc::Prim& q : P) if (q.k == 0 && q.tr) { swc::Prim z; z.k = 0; z.x0 = std::min(q.x0, q.x1); z.y0 = std::min(q.y0, q.y1); z.x1 = std::max(q.x0, q.x1); z.y1 = std::max(q.y0, q.y1); zn.push_back(z); }
            int xe = v.r; if (ve < (int)n - 1) { PNT pr; pr.set(ve, 0.0f, kBarCenter); xe = std::min(v.r, (int)pr.h + v.bw / 2 + 1); }   // (review) scrolled back into a day: up to the last candle on the screen, as on the 3-minute chart
            const std::vector<swc::Prim> C = swc::h30Cut(H30, v.avoid, zn, std::max(L, v.l), std::min(R, xe)); P.insert(P.begin(), C.begin(), C.end()); } catch (...) {}
#endif
#ifdef SWC_ZIG
        if (hlv.bandY1 > hlv.bandY0 && hlv.bandX1 > hlv.bandX0) {   // (1.99.3) the 3-hour LPoc box: a faint band, translucent (the candles show through)
            setPen((COLOR)swc::C_HTFLV_BAND, 1, P_SOLID); RCT r; r.set(swcC(std::max(L, hlv.bandX0)), swcC(std::max(T, hlv.bandY0)), swcC(std::min(R, hlv.bandX1)), swcC(std::min(Bt, hlv.bandY1)));
            r.draw(0, (COLOR)swc::C_HTFLV_BAND, (COLOR)swc::C_HTFLV_BAND, DRAW_TRANSLUCENT, PAT_SOLID); }
#endif
        for (swc::Prim p : P) {
#ifdef SWC_ZIG
            if (xRight < v.r && (p.k == 2 ? !swc::clipX(p, v.l - 32000, xRight) : std::min(p.x0, p.x1) >= xRight || (p.k == 1 && p.bar < 0 && std::max(p.x0, p.x1) > xRight))) continue;   // (2.27.0) scrolled back: nothing in the columns on the right
#endif
            if (p.k == 0) {
                const int x0 = std::max(L, std::min(p.x0, p.x1)), x1 = std::min(R, std::max(p.x0, p.x1)), y0 = std::max(T, std::min(p.y0, p.y1)), y1 = std::min(Bt, std::max(p.y0, p.y1));
                if (x1 < x0 || y1 < y0) continue;
                setPen((COLOR)p.col, 1, P_SOLID);   // the pen in the fill's colour: no outline
                RCT r; r.set(swcC(x0), swcC(y0), swcC(x1 + 1), swcC(y1 + 1)); r.draw(0, (COLOR)p.col, (COLOR)p.col, p.tr ? DRAW_TRANSLUCENT : DRAW_OPAQUE, PAT_SOLID);   // (2.0.8) the Rly / Cob boxes translucent
            } else if (p.k == 6) {   // (2.63.0) the break square
                if (p.x0 < L || p.x1 > R || p.y0 < T || p.y1 > Bt) continue;
                setPen((COLOR)p.col, 1, P_SOLID); RCT o; o.set(swcC(p.x0), swcC(p.y0), swcC(p.x1 + 1), swcC(p.y1 + 1)); o.draw(0, (COLOR)p.col, (COLOR)p.col, DRAW_OPAQUE, PAT_SOLID);
            } else if (p.k == 5) {   // (2.26.0) the trigger dot
                if (p.x0 < L || p.x1 > R || p.y0 < T || p.y1 > Bt) continue;
                setPen((COLOR)p.col, 1, P_SOLID); CBRUSH bb((COLOR)p.col, PAT_SOLID); bb.set(); RCT o; o.set(swcC(p.x0), swcC(p.y0), swcC(p.x1 + 1), swcC(p.y1 + 1)); o.drawOval(DRAW_OPAQUE);
            } else if (p.k == 2) {
#ifdef SWC_ZIG
                setPen((COLOR)p.col, p.thin ? 1 : 2, p.dash ? P_DASH : P_SOLID);   // (1.7.0) the Rly test lines are 1 px
                PNT a; a.h = swcC(p.x0); a.v = swcC(p.y0); a.setDrawPosition();
                PNT b; b.h = swcC(p.x1); b.v = swcC(p.y1); b.drawLineTo();
#else
                if (p.y0 < T || p.y0 > Bt) continue;
                setPen((COLOR)p.col, 1, P_SOLID);
                RCT r; r.set(swcC(std::max(L, p.x0)), swcC(p.y0), swcC(std::min(R, p.x1) + 1), swcC(p.y0 + 1)); r.draw(0, (COLOR)p.col, (COLOR)p.col, DRAW_OPAQUE, PAT_SOLID);
#endif
            } else {
                if (p.y0 < T || p.y1 > Bt || p.x0 < L || p.x1 > R) continue;
                setFont(p.it ? fbi : p.sm ? (p.plain ? fsm : fbs) : p.sub2 ? fsm : p.plain ? fp : fb); setTextColor((COLOR)p.col);   // (1.8.0) the B / F in the regular font; (1.23.0) a badge's 2nd line (B thrust, Cob level) smaller; (2.0.8) the box ratio 8 pt
                if (p.ctr) { RCT r; r.set(swcC(p.x0), swcC(p.y0), swcC(p.x1 + 1), swcC(p.y1)); r.drawText(p.s.c_str(), true, false); continue; }   // (1.23.0) a badge text: centred in its box, no left gap
                RCT r; r.set(swcC(p.x0), swcC(p.y0), swcC(p.x1 + 2), swcC(p.y1)); r.drawText(p.s.c_str(), false, false);
            }
        }
#ifdef SWC_ZIG
#ifndef SWC_HTF   // (1.82.0) lsPriceWaveHTF: no SR / Stop Spike badges, no RS / Cob box
        // (1.53.0, Rassul 2026-12-05 16:17 CT "this example on the mockup of crude looks very good. build", 16:18 "sometimes the market can have
        // multiple stopruns, so you just show the latest one") the SR badge on the candle of this market's latest Stop Run (the pane's row):
        // under the low (stops under a low, green) / over the high (stops over a high, red), clear of the other badges
        // (1.57.0, Rassul 2026-12-06 19:42 CT "what about the current SR mark on the price chart ?" -> remove it) not drawn: lsStopSpikeMarks draws the SR / SRc / c
        try { const srh::Run& r = S->srhRun;
            if (SWC_SR_BADGE && r.ok) { const swc::Engine& D2 = S->vOk ? S->V : S->E; int j = -1;
                for (int q = std::min(v.last + 1, (int)D2.B.size() - 1); q >= std::max(0, v.first - 1); --q) if (D2.B[(size_t)q].t == r.t) { j = q; break; }
                if (j >= 0) {
                    // (1.54.0, Rassul 16:36 "add the level on its second line") "SR" over the swept level's name
                    setFont(fb); int tw0 = (int)getTextWidth("SR", -1) + 8; setFont(fp); tw0 = std::max(tw0, (int)getTextWidth(r.name.c_str(), -1) + 8);
                    const int h0 = 30, cx = (int)std::lround(v.X(j));
                    const bool low = r.dir > 0; int y0 = low ? (int)std::lround(v.Y(D2.B[(size_t)j].l)) + 4 : (int)std::lround(v.Y(D2.B[(size_t)j].h)) - 4 - h0;
                    auto hits = [&](int a, int b) { for (const swc::Prim& p : P) if ((p.k == 0 || p.k == 1) && p.x1 >= cx - tw0 / 2 && p.x0 <= cx + tw0 / 2 && p.y1 >= a && p.y0 <= b) return true;
                        for (const swc::Prim& p : v.keep) if (p.x1 >= cx - tw0 / 2 && p.x0 <= cx + tw0 / 2 && p.y1 >= a && p.y0 <= b) return true;
                        return false; };
                    for (int k = 0; k < 6 && hits(y0, y0 + h0); ++k) y0 += low ? h0 + 2 : -(h0 + 2);
                    if (y0 > pane.top && y0 + h0 < pane.bottom && cx - tw0 / 2 > pane.left && cx + tw0 / 2 < v.lastX) {
                        const COLOR c = (COLOR)(low ? srh::C_UP : srh::C_DN); setPen(c, 1, P_SOLID);
                        RCT b; b.set(swcC(cx - tw0 / 2), swcC(y0), swcC(cx + tw0 / 2), swcC(y0 + h0)); b.draw(0, c, c, DRAW_OPAQUE, PAT_SOLID);
                        setTextColor((COLOR)srh::C_WHITE); setFont(fb); RCT t; t.set(swcC(cx - tw0 / 2), swcC(y0), swcC(cx + tw0 / 2), swcC(y0 + 15)); t.drawText("SR", true, false);
                        setFont(fp); RCT t2; t2.set(swcC(cx - tw0 / 2), swcC(y0 + 14), swcC(cx + tw0 / 2), swcC(y0 + h0)); t2.drawText(r.name.c_str(), true, false); } } } } catch (...) {}
        // (1.60.0, Rassul 2026-12-07 08:09-08:12 CT "its missing the badge , but the indicator is there", "lets add it to price wave") the Stop Spike
        // badges, drawn here so no overlay is needed: every stop run lsStopSpike CONFIRMED (its journal, the same decision as its pane and the SR
        // column) - "SR" ("SRc" when the stop-run candle confirmed itself) over the level on line 2, under the low (sell stops, green) / over the
        // high (buy stops, red), and a small "c" on the confirming candle; clear of the other badges; never repainted (the journal's first decision)
        // (2.4.0) the stop runs, placed first before the layout (srBox, kept free in v.keep): drawn here on top
        // (2.4.2, Rassul 2026-12-17 15:10-15:13 CT "we need a distinct color for sr badges", sr-badge-colour-mockup.html option A "yes , lets do this")
        // white fill, the text green under a low (sell stops run) / red over a high (buy stops run); was the green / red fill with white text
        try { for (const SrBox& b : srBox) {
                const COLOR w = (COLOR)srh::C_WHITE; setPen(w, 1, P_SOLID);
                RCT r; r.set(swcC(b.x0), swcC(b.y0), swcC(b.x1), swcC(b.y1)); r.draw(0, w, w, DRAW_OPAQUE, PAT_SOLID);
                setTextColor((COLOR)(b.low ? srh::C_UP : srh::C_DN)); setFont(fb); RCT t; t.set(swcC(b.x0), swcC(b.y0), swcC(b.x1), swcC(b.y0 + 15)); t.drawText(b.top.c_str(), true, false);
                if (b.y1 - b.y0 > 15) { setFont(fp); RCT t2; t2.set(swcC(b.x0), swcC(b.y0 + 14), swcC(b.x1), swcC(b.y1)); t2.drawText(b.lvl.c_str(), true, false); } } } catch (...) {}
        try {   // (2.4.2, Rassul 15:13 "make sure it is visible because other badges are being displayed on it": lsHodLod's LOD pill sat on the 6E SR PHL
                // badge) the SR badges' rectangles go on the banner board (LRA_SRX_, SrBoard.h) so lsHodLod's HOD / LOD pills and Stops / Swept chips keep off them;
                // re-set on change or every 10 s, cleared when none / the chart's symbol or bar size changed
            const char* sy2 = getSymbol(); const char* cl2 = getChartLabel();
            if (sy2 && cl2) {
                const long long ms2 = cbxSteadyMs();
                std::vector<srb::Rect> R; std::string val;
                // (2.6.3, the CL 12/17 HOD pill on the SR badge: 2.6.1 shows every session's badges, more than SrBoard's 16, and the newest were
                // the ones left off) the newest (rightmost) first; SrBoard 1.1.0 carries 64
                for (size_t q = srBox.size(); q-- > 0;) { const SrBox& b = srBox[q]; srb::Rect r; r.l = b.x0; r.t = b.y0; r.r = b.x1; r.b = b.y1; R.push_back(r);
                    val += std::to_string(r.l) + "," + std::to_string(r.t) + "," + std::to_string(r.r) + "," + std::to_string(r.b) + ";"; }
                const std::string key = bb::key(srb::PREFIX, sy2, getSecondsPerBar(), cl2);
                if (key != S->srxKey && !S->srxKey.empty()) bb::bbSet(S->srxKey, std::string());
                if (key != S->srxKey || val != S->srxVal || (!R.empty() && (ms2 - S->srxMs >= 10000 || ms2 < S->srxMs))) {
                    bb::bbSet(key, R.empty() ? std::string() : srb::enc(ms2, R)); S->srxKey = key; S->srxVal = val; S->srxMs = ms2; } } } catch (...) {}
        try {   // (2.7.1, Rassul 2026-12-17 22:02 CT "color the stop run bars too" -> the SR badge candles in the Volume pane) every SR / SRc candle on the
                // banner board for lsVolRead: "<steady ms>|<local seconds>,<side -1 low / +1 high>;..." newest first (at most 300); re-set on change or every 10 s
            const char* sy3 = getSymbol(); const char* cl3 = getChartLabel();
            if (sy3 && cl3) {
                const long long ms3 = cbxSteadyMs(); std::vector<std::pair<long long, int> > T3 = srT; std::sort(T3.begin(), T3.end()); T3.erase(std::unique(T3.begin(), T3.end()), T3.end());
                std::string val; int cnt = 0; for (size_t q = T3.size(); q-- > 0 && cnt < 300; ++cnt) val += std::to_string(T3[q].first) + (T3[q].second < 0 ? ",-1;" : ",1;");
                const std::string key = bb::key("LRA_SRT_", sy3, getSecondsPerBar(), cl3);
                if (key != S->srtKey && !S->srtKey.empty()) bb::bbSet(S->srtKey, std::string());
                if (key != S->srtKey || val != S->srtVal || (!val.empty() && (ms3 - S->srtMs >= 10000 || ms3 < S->srtMs))) {
                    bb::bbSet(key, val.empty() ? std::string() : std::to_string(ms3) + "|" + val); S->srtKey = key; S->srtVal = val; S->srtMs = ms3; } } } catch (...) {}
        try {   // (2.62.0, Rassul 2026-12-30 10:53 CT "the volume and range strip , we are highlighting only the reversals but lets also highlight the breaks") the break candles for lsVolRead / lsRangeRead: "<steady ms>|<local seconds>,<1 up / -1 down>;...", re-set on change or every 10 s
            const char* sy4 = getSymbol(); const char* cl4 = getChartLabel();
            if (sy4 && cl4) {
                const long long ms4 = cbxSteadyMs(); const std::string val = swc::brkPost(S->vOk ? S->V : S->E), key = bb::key("LRA_BRT_", sy4, getSecondsPerBar(), cl4);
                if (key != S->brtKey && !S->brtKey.empty()) bb::bbSet(S->brtKey, std::string());
                if (key != S->brtKey || val != S->brtVal || (!val.empty() && (ms4 - S->brtMs >= 10000 || ms4 < S->brtMs))) {
                    bb::bbSet(key, val.empty() ? std::string() : std::to_string(ms4) + "|" + val); S->brtKey = key; S->brtVal = val; S->brtMs = ms4; } } } catch (...) {}
        try { cobBoxDraw(*S, pane, v.lastX); } catch (...) {}   // (1.9.0) the Cob box, drawn last (on top)
#endif
#endif
#ifdef SWC_ZIG
        // (2.14.0, Rassul 2026-12-21 18:40 CT "when i move the mouse on 3m ltf , it shows on the session chart , but not vice versa") the price under
        // the mouse on the session chart (lsSessionCandles 1.5.0, LRA_XHS_): while the post is under 1.5 s old and newer than this chart's own mouse
        // post (the mouse is not here), a thin grey line at that price across the pane - the session pane's own line
        try { char rb3[64] = { 0 }; const char* rs3 = getRootSymbol(rb3); long long xm = -1; float xp = 0; const long long now = cbxSteadyMs(); bool drew = false;
            if (swcXhs(rs3, xm, xp) && now >= xm && now - xm < SWC_XHS_MS && xm > S->xhMs) {
                const int y = (int)getVerticalDrawPosition(xp);
                if (y > pane.top && y < pane.bottom) { setPen((COLOR)SWC_C_XHS, 1, P_SOLID);
                    PNT a; a.h = swcC(pane.left); a.v = swcC(y); a.setDrawPosition(); PNT b; b.h = swcC(pane.right); b.v = swcC(y); b.drawLineTo(); drew = true;
                    // (2.15.0) its price on the line, right of the newest visible candle (as IRT's own crosshair shows it)
                    int a0 = 0, a1 = 0; const long nb = getBarCount(); if (getVisibleBars(&a0, &a1) != RTX_OK || a1 < 0 || a1 >= nb) a1 = (int)nb - 1;
                    PNT q; q.set(a1, 0.0f, kBarCenter); const std::string ps = swc::pivotPx((double)xp, S->tick);
                    FONT fx; fx.id = HELVETICA; fx.size = 10; fx.style = BOLD; setFont(fx); const int tw = (int)getTextWidth(ps.c_str(), -1);
                    int x0 = std::max((int)pane.left + 2, std::min((int)pane.right - tw - 10, (int)q.h + 14)); const int y0 = std::max((int)pane.top, std::min((int)pane.bottom - 15, y - 7));
                    RCT r; r.set(swcC(x0), swcC(y0), swcC(x0 + tw + 8), swcC(y0 + 15)); r.draw(0, (COLOR)0x00475569, (COLOR)0x00475569, DRAW_OPAQUE, PAT_SOLID);
                    setTextColor((COLOR)0x00FFFFFF); RCT t; t.set(swcC(x0 + 4), swcC(y0), swcC(x0 + tw + 8), swcC(y0 + 15)); t.drawText(ps.c_str(), false, false); } }
            S->xsDrawn = drew; } catch (...) {}
#endif
    } catch (...) {}
    return RTX_OK;
}

// (2.7.3, Rassul 2026-12-18 06:40 CT "when i have the crosshairs on irt witht he chart highlihter on the 3 min chart i can see the horizontal line
// showiing me the price but i dont see the horizontal line showing me the price on the session chart , so there is a sync issues withe the y axis")
// IRT draws its linked price line only in price panes, not in the Session Candles pane (1.3.2's INSTRUMENT_SCALE did not change that). The price
// under the mouse on this price chart (3-minute, 3-hour, daily) goes on the banner board for lsSessionCandles: LRA_XHP_<market> = "<steady ms>|<price>"
// (on a 2-tick or 50 ms change; the session pane draws it for 1.5 s), and this chart redraws (a session pane under it follows). Never used up.
int SWC_CLASS::mouse(RTX_EVENT* e) {
#if defined(SWC_ZIG) || defined(SWC_DAILY)
    try {
        if (!e || (e->type != E_MOUSE_MOVE && e->type != E_MOUSE_HOVER)) return RTX_FAIL;
        const float px = e->v.mouse.price; if (!std::isfinite(px) || px <= 0) return RTX_FAIL;
        SWState* S = slot_.get(this, false); char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); if (!S || !rs || !*rs) return RTX_FAIL;
        std::string mk; for (const char* c = rs; *c && mk.size() < 12; ++c) if ((*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9')) mk += *c;
        if (mk.empty()) return RTX_FAIL;
        const long long ms = cbxSteadyMs(); const double tk = S->tick > 0 ? S->tick : 0.0;
        if (std::fabs(px - S->xhPx) < (tk > 0 ? tk * 0.5 : 1e-9) && ms - S->xhMs < 500 && ms >= S->xhMs) return RTX_FAIL;
        if (ms - S->xhMs < 50 && ms >= S->xhMs && std::fabs(px - S->xhPx) < (tk > 0 ? 2 * tk : 1e-9)) return RTX_FAIL;
        char b[48]; std::snprintf(b, sizeof b, "%.10g", (double)px);
        bb::bbSet("LRA_XHP_" + mk, std::to_string(ms) + "|" + b); S->xhPx = px; S->xhMs = ms;
    } catch (...) {}
#else
    (void)e;
#endif
    return RTX_FAIL;
}

extern "C" cppExtension* CreateExtension(void) {
    SWC_CLASS* p = new SWC_CLASS();
    p->setArrayCount(1);
#if defined(SWC_DAILY)
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE | TRACK_MOUSE);   // (2.7.3) TRACK_MOUSE: the mouse price for the session pane; (1.99.7) on the daily price chart; NO volume at price (it never asks IRT for ticks)
    p->setDescription("LRA Price Wave Daily - the 3-bar High/Low ZigZag (green up, red down, grey until a daily close confirms the new leg: above the high of the pivot day, or the pivot day itself closed green above the high before it; the mirror down; the live leg dashed) on a daily chart. The same colour goes to the 3-minute charts' Trend row (grey = -). (2.18.0) Add to the daily price chart.");
    p->setVersion("2.71.0");   // = swc::VERSION (gex-build reads this literal)
#elif defined(SWC_ZIG) && defined(SWC_HTF)   // (1.85.0, Rassul 2026-12-10 21:34 CT "yes": was "#if defined(SWC_HTF)", which also caught the two HTF pane builds, so they got the price-chart flags and description)
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE | VAP_REQUIRED | TRACK_MOUSE);   // (1.82.0) on the 3-hour price chart; (2.7.3) the mouse price
    p->setDescription("LRA Price Wave HTF - the 4-hour Rly (weekly VWAP close, close beyond the prior same-way pivot, 20-candle extreme, > 3 ATR), Tst / Tbo / Tpoc / Toi with the swept key level and R, compact block profiles + P on the Rlys and (1.99.0) on every wave over 3 ATR, (1.99.1) the key-level lines. Add to the price pane of a 240-minute chart.");
    p->setVersion("2.71.0");   // = swc::VERSION (gex-build reads this literal)
#elif defined(SWC_HTF) && defined(SWC_HTF_VOL)
    p->setFlags(POST_DRAWING | NO_UI);   // (1.83.0) its own pane under the 3-hour chart
    p->setDescription("LRA Wave Volume HTF - one block per 4-hour ZigZag wave: its volume against the previous 20 same-way waves (bright at 1.5x+). No read. Add in its own pane under a 240-minute chart.");
    p->setVersion("2.71.0");   // = swc::VERSION (gex-build reads this literal)
#elif defined(SWC_HTF)
    p->setFlags(POST_DRAWING | NO_UI);   // (1.83.0) its own pane under the 3-hour chart
    p->setDescription("LRA Price Wave HTF pane - one block per 4-hour ZigZag wave: its distance ratio against the previous 20 same-way waves (bright at 1.5+). No read. Add in its own pane under a 240-minute chart.");
    p->setVersion("2.71.0");   // = swc::VERSION (gex-build reads this literal)
#elif defined(SWC_ZIG)
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE | VAP_REQUIRED | TRACK_MOUSE);   // on the price chart; (1.38.0) volume at price for the Wave POC; (2.7.3) the mouse price for the session pane
    p->setDescription("LRA Sweep Cob ZigZag v1.26.0 - the Cob box (all markets: session strength + today's Cobs), live (repaints), Cob / Lvp / Pb / Rly badges, Rly test lines, B - the 3-bar High/Low ZigZag in the wave's colour with the distance ratio at every pivot (wave / average of the last 20 same-direction waves of the same session, after the close the last 10). Add to the price pane.");
    p->setVersion("2.71.0");   // = swc::VERSION (gex-build reads this literal)
#else
    p->setFlags(POST_DRAWING | NO_UI);                                 // its own pane, draws itself
    p->setDescription("LRA Sweep Cob v1.26.0 - live (repaints) - one block per completed ZigZag wave (distance ratio); Cob = a swept level + 1.8x; Lvp = a 0.7x pullback that holds the Cob's origin. Add to its own pane.");
    p->setVersion("2.71.0");   // = swc::VERSION (gex-build reads this literal)
#endif
    return p;
}
