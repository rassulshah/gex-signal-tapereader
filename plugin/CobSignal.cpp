/********************************************************************************
 *  CobSignal.cpp  --  Investor/RT RTX extension  lsCobSignal  "CoB Signal"  1.3.0  (2026-11-04: + LVP low-volume pullback; 1.2.0 2026-11-02 evening = his cob_bull_3m_1b / cob_bear_3m_1b + 11:00 CT; 1.0.0 2026-11-01)
 *
 *  Rassul 2026-11-01 22:12-22:24 CT ("i want you to build the cob signals instead of me having my own", "consider the new levels also
 *  PHH and PHL", labels "Cob , Cob+R , Cob+V", mockup cob_ba_mockup v2 "build"): his CoB computed natively from the chart's own bars,
 *  so his RTL cob_bull / cob_bear can come off the chart. Rules = CobSignalLogic.h (trade_def.cob_live + PHH / PHL; 202 of 202 parity
 *  on a year of ES without PHH / PHL). Label under a bull CoB bar (green) / over a bear CoB bar (red): Cob, Cob+R, Cob+V, Cob+RV.
 *  Decided once at the CoB bar's close, recorded, never repainted. No settings (NO_UI, SS_SAFE_DIALOG - the Candle Absorb lesson).
 *  1.3.0 (2026-11-04, Rassul approved the LVP mockup - GC 3-min Nov 3 - and said "build"): + LVP = a pullback wave (3-bar High / Low ZigZag,
 *  zzd::Engine::step) among the first 3 after the CoB that stays inside the CoB wave's range on <= 1/3 of the CoB wave's volume: red "LVP"
 *  above it after a bear CoB (no demand), green below it after a bull CoB (no supply); decided when the wave is confirmed, never repainted;
 *  one "LVP,..." record line each (rules: CobSignalLogic.h).
 *  FILES  lsFlexLevels\CobSignal\<MKT>-<spb>.csv          every CoB (append-only, each once) + (1.3.0) every LVP ("LVP,..." lines, each once)
 *         lsFlexLevels\CobSignal.status-<MKT>-<spb>.txt   version, rules, counts, the last CoBs
 *         lsFlexLevels\CobSignal-<MKT>-<spb>-live.csv     every CoB on the loaded bars (for lsWavePOC / the nightly), rewritten on change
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
#include "CobSignalLogic.h"
#include "AccumLogic.h"            // (1.8.3) lsRevRead's accumulation / distribution zones: the boxes on the price chart
#include "HostSlot.h"
#include "AlignRead.h"             // (1.20.0) the rotations-in-sync gate (Price Wave posts LRA_ALN_<MKT>)
#include "BannerBoard.h"           // (1.16.0) bb::bbGet: the Price Wave's Pb / Lvp pivots (LRA_PBL_, from lsSweepCobZig)
#include "SignalBoard.h"           // (1.9.2) sb::publish('K', ...) - the candle labels as drawn (lsRevReadMarks keeps clear of them)
static const bool CS_COB_LABELS = false;   // (1.15.0) false: no Cob / Lvp candle labels (lsSweepCobZig draws the Price Wave Cob / Lvp); Rev, the Fib and 3-hour lines unchanged
#ifndef LSPERF_PLUGIN   // (2026-11-18 memory hunt) the IRT performance guard: time and memory of every calc / draw (Perf\perf- / permem-<plugin>)
  #define LSPERF_PLUGIN "CobSignal"
#endif
#include "PerfGuard.h"
#include "SettingsGuard.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <set>
#include <string>
#include <vector>
#include <sys/stat.h>

#if defined(_WIN32)
#define CS_SEP "\\"
#else
#define CS_SEP "/"
#endif

static const bool CS_REV_DRAW = false;   // (1.18.0)
static const char* CS_VERSION = "1.29.0";   // (1.29.0, Rassul 2026-12-24 19:14 CT "we changed 3 hour to 4 hr charts instead", 19:29 "yes move to 4h") CobSignalLogic 1.24.0: R1 / R2 / S1 / S2 from 4-hour bars; AlignRead 1.7.0: Mub / Mdb by the 4-hour colour
// was static const char* CS_VERSION = "1.28.0";   // (1.28.0, Rassul 2026-12-18 14:30 CT "rev - yes") CobSignalLogic 1.23.0: the CoB pullback Rev = the universal trigger (6 conditions incl. the candle POC) on the pullback pivot
// was static const char* CS_VERSION = "1.27.0";   // (1.27.0) CobSignalLogic 1.22.0 (Rassul 2026-12-18 11:39 CT "for bullish , price needs to close above the poc of the candle", 12:1x "Read it themselves", "Skip the POC check"): the Mub / Mdb's 6th condition - the close past the candle's volume POC, read here from IRT's volume at price (VAP_REQUIRED) for that candle only, the last 2000 3-minute / 120 3-hour candles; not loaded = skipped
// was static const char* CS_VERSION = "1.26.0";   // (1.26.0) CobSignalLogic 1.21.0 (Rassul 2026-12-18 10:01 CT "universal trigger", 10:5x "Use the trigger"): the Mub / Mdb = the universal trigger on the Lvp pivot (expansion after contraction, colour, the pivot + 3 candles within 1 x ATR 8, strong close); the strength line keeps the thrust
// was static const char* CS_VERSION = "1.25.0";   // (1.25.0) CobSignalLogic 1.20.0 (Rassul 2026-12-16 18:58-19:26 CT "update the cob code also to only use levels that have stops", "that includes the indicators and and badges"): a CoB counts a swept key level (and the 3-hour S1 / S2 / R1 / R2) only while it still had its stops; + CWH / CWL
// was static const char* CS_VERSION = "1.24.0";   // (1.24.0) AlignRead 1.4.0 (Price Wave 2.0.9, Rassul 2026-12-16 15:35 - 16:53 CT, the Cob re-test "Re-test, then switch"): a CoB's entry line / Mub / Mdb only 9:30 AM - 4 PM CT with the 3-hour with it and the daily not against it
// was static const char* CS_VERSION = "1.23.0";   // (1.23.0) AlignRead 1.3.0: the CoB entry line / Mub / Mdb judged by the daily colour after its override (a 3-minute close through yesterday's candle that closed against its 3-MA - Price Wave 2.0.5 posts it)
// was static const char* CS_VERSION = "1.22.0";   // (1.22.0, Rassul 2026-12-16 08:21-08:31 CT "the alignment has to be specifically with only the dly timefram rotation", "cobs require the daily to be favorable") the CoB entry line and the Mub / Mdb badges follow the DAILY colour alone (AlignRead 1.2.0 showD; the 3-hour is not asked); grey = hidden
// was static const char* CS_VERSION = "1.21.0";   // (1.21.0, Rassul 2026-12-16 04:53 CT "I also want R1 R2 and S1 and S2 lines drawn , similar to the way they are now , but using 3bar instead of 1 bar", "update the sp and ut to be based on 3 bar instead"; form: the 3-hour spring / upthrust, "Replace with 3-bar", "Go, mockup first" - sr3-mockup.html) CobSignalLogic 1.19.0: the 3-hour R1 / R2 / S1 / S2 lines and the 3-hour spring / upthrust of the CoB from the 3-bar ZigZag of the 3-hour bars
// was static const char* CS_VERSION = "1.20.0";   // (1.20.0, Rassul 2026-12-15 20:13 CT "signals need to consistent with the rotations ... show only when consistent", form: not in sync = "No signals", "D + 3H", "all") the Mub / Mdb badges (the only candle labels this indicator still draws) only when the daily and 3-hour rotations are in sync their way (AlignRead.h: Price Wave's LRA_ALN_<MKT>; none posted = drawn as before)
// was static const char* CS_VERSION = "1.19.0";   // (1.19.0) CobSignalLogic 1.17.0: 3 candles in a row of the CoB colour
// was static const char* CS_VERSION = "1.18.0";   // (1.18.0, Rassul 2026-12-02 13:45-14:03 CT "here should be a rev") the Rev badge is not drawn here any more (CS_REV_DRAW) - lsSweepCobZig draws the Rev after a Pb / Lvp
// was static const char* CS_VERSION = "1.17.0";   // (1.17.0, Rassul 2026-12-02 13:45-13:46 CT "the rev should fit the conditions of the blue bar", "build") the Rev candle is a blue-dot candle (CobSignalLogic 1.16.0)
// was static const char* CS_VERSION = "1.16.0";   // (1.16.0, Rassul 2026-12-02 13:05-13:08 CT "update the rev tag so it requires a pb or a lvp", "go") a Rev is drawn only when its pullback holds a Price Wave Pb / Lvp (CobSignalLogic 1.15.0)
// was static const char* CS_VERSION = "1.15.0";   // (1.15.0, Rassul 2026-12-02 08:08 CT) host only: no Cob / Lvp candle labels (CS_COB_LABELS) - lsSweepCobZig draws the Price Wave Cob; engine = CobSignalLogic 1.14.0
// was static const char* CS_VERSION = "1.14.0";   // (1.14.0, Rassul 2026-11-30 10:03-10:08 CT "build") Mub / Mdb after the Lvp (CobSignalLogic 1.14.0)
// was static const char* CS_VERSION = "1.13.0";   // (1.13.0, Rassul 2026-11-30 09:46-09:57 CT) the Lvp rule: volume under 0.382, distance ratio under 1, retracement 0.382 - 0.618 (CobSignalLogic 1.13.0)
// was static const char* CS_VERSION = "1.12.1";   // (1.12.1, 2026-11-26 17:21 CT) Asia 6:00 PM - 2:00 AM CT (CobSignalLogic 1.12.1)
// was static const char* CS_VERSION = "1.12.0";   // (1.12.0, Rassul 2026-11-25 15:43-15:44 CT "get rid of tracking that type of cob", "cob must have at least 10" (GC 11-25 8:18 AM CoB, ZZO 0, was logged)) CoBs under ZZO 10 are not tracked (CobSignalLogic 1.12.0 gate)
// was "1.11.1";   // (1.11.1, Rassul 2026-11-22 19:41 CT "R should be red and S should be green", 20:22 "A") the 3-hour R1 / R2 lines and names red, S1 / S2 green   // was "1.11.0"   // (1.11.0) strength line from 10 up (Rassul 18:19 CT "switch to 10")   // was "1.10.0"   // (1.10.0, Rassul 2026-11-19 15:56-16:58 CT, price-pane-cleanup-mockup.html, "ok"): Cob / Lvp / Rev as badges (black text), the Cob badge with its ZZO count + strength, the Rev with its strength; only the 38.2% line; Rev labels posted with flag 7 (one Rev per candle with lsRevReadMarks); CobSignalLogic 1.10.0   // was "1.9.2"   // (1.9.2, Rassul 2026-11-19 11:13 CT "ok" - coordinate the candle tags: the Cob / Lvp / Rev labels as drawn are posted to SignalBoard kind K so lsRevReadMarks keeps its tags off them; nothing drawn changes)   // was "1.9.1";   // (1.9.1, Rassul 2026-11-18 19:54 CT "get rid of the accumulation and distribution boxes": the boxes are no longer read or drawn - CS_ACCUM_BOXES false; lsRevRead still keeps the zones in the background)   // was "1.9.0";   // (1.9.0) the CoB sweep = a 3-hour level OR a named key level   // was "1.8.3";   // (1.8.3, 2026-11-16 Rassul 10:54 CT) draws lsRevRead 0.9.0's accumulation / distribution boxes on the price chart (outline + the absorbed price)   // was "1.8.2";   // (1.8.2) the 3-hour S / R lines: one line each across the chart, no past steps   // was "1.8.1";   // (1.8.1) review fixes: the status text is built at most once a second; a REV line is keyed by its bar AND its CoB   // was "1.8.0";   // (1.8.0) + the CoB pullback Rev ("Rev" on the bar, REV record lines)   // was "1.7.1":   // (1.7.1) the CoB window opens at the 5:00 PM session start (overnight CoBs)   // was "1.7.0":   // (1.7.0) the sweep = the 3-hour S1 / S2 / R1 / R2 (spring / upthrust), the four lines drawn   // was "1.6.5":   // (1.6.5) the CoB entry line at the 38.2% retracement (was 50%)   // (1.6.0) the CoB = a completed 3-bar ZigZag wave from a swing that swept a key level
// was "1.5.1";   // (1.5.1) CQG roots mapped (cobs::mktKey) - it never ran on his CQG charts before   // (1.5.0) + the CoB Fib lines (targets 1.272 / 1.618 / 2.0, entry 50%, stop 0)   // = cobs::VERSION = the setVersion literal

static long long csMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static std::string csFlex() { const char* up = std::getenv("USERPROFILE"); return up && *up ? std::string(up) + CS_SEP "InvestorRT" CS_SEP "rtx" CS_SEP "lsFlexLevels" : std::string(); }
static void csMkdir(const std::string& p) {
#if defined(_WIN32)
    CreateDirectoryA(p.c_str(), NULL);
#else
    mkdir(p.c_str(), 0755);
#endif
}
static bool csExists(const std::string& p) { struct stat st; return !p.empty() && stat(p.c_str(), &st) == 0; }
static bool csPublish(const std::string& path, const std::string& text) {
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

static long long csKey(const std::string& l);
static long long csKeyOf(const std::string& l) { return csKey(l); }
struct CSState {
    std::string mkt, sym; int spb = 0; double tick = 0; long long tickKey = 0; bool keyed = false, mktOk = false;
    aln::Reader alnR;   // (1.20.0) Price Wave's rotations-in-sync timeline (LRA_ALN_<MKT>): once read it stays in force; none read yet = drawn as before
    cobs::Engine E; std::vector<RTDATE> raw; int off = 0;
    int vapFloor = 0; long long cpocReads = 0, cpocMiss = 0;   // (1.27.0) the oldest chart candle whose POC may be read (the reach); candle POC reads / not loaded
    std::string recPath, statusPath, livePath, recWhy = "not opened"; std::set<long long> written, writtenLvp, writtenZzo, writtenRev; int recFails = 0; std::vector<std::string> pend;   /* (1.12.0) lines of CoBs whose ZZO count is still open */   // (1.4.0) + writtenZzo (ZZO lines)
    std::vector<acc::Zone> acZ; long long acMs = -100000; std::string acSig, acPath; int acDrawn = 0;   // (1.8.3) the zones lsRevRead saved (RevRead\\accum-<MKT>-<spb>.txt), looked at every 2 s
    long long statusMs = -1, statusCk = -1; std::string statusBody; size_t liveN = (size_t)-1; int drawn = 0;   // statusCk (1.8.1) = when the text was last built
};

class CobSignal : public cppExtension {
public:
    SS_SAFE_DIALOG(CobSignal, "CobSignal")      // the chart-less Add / settings copy never calls getRootSymbol (IRT crash 2026-11-01)
    CobSignal() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    HostSlot<CSState> slot_;
    void clear() { slot_.release(this); }
    void pump();
    bool identify(CSState& S);
    void feed(CSState& S);
    long long localSec(RTDATE d);
    void flush(CSState& S);
    void status(CSState& S, long long now);
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
int cppExtension::done(void) { static_cast<CobSignal*>(this)->clear(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<CobSignal*>(this)->clear(); return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); CobSignal* me = static_cast<CobSignal*>(this); try { me->pump(); } catch (...) {} return RTX_OK; }

long long CobSignal::localSec(RTDATE d) {
    struct tm t; std::memset(&t, 0, sizeof t);
    if (!getLocaltime(d, &t) || t.tm_mon < 0 || t.tm_mon > 11 || t.tm_mday < 1 || t.tm_mday > 31) return 0;
    long long y = t.tm_year + 1900; const unsigned m = (unsigned)t.tm_mon + 1, dd = (unsigned)t.tm_mday;
    y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dd - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long long days = era * 146097 + (long long)doe - 719468;
    return days * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
}

bool CobSignal::identify(CSState& S) {
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); std::string mkt = rs ? rs : "";
    for (char& c : mkt) if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = '_';
    const char* sy = getSymbol(); const std::string sym = sy ? sy : "";
    int spb = getSecondsPerBar(); if (spb < 0) spb = 0;
    double tick = (double)getProperty(SYM_TICKINCR);
    if (!std::isfinite(tick) || !(tick > 0) || tick >= 1000 || mkt.empty() || spb <= 0) return false;
    const long long tk = std::llround(tick * 1e9);
    if (!S.keyed || mkt != S.mkt || sym != S.sym || spb != S.spb || tk != S.tickKey) {
        S.alnR = aln::Reader();   // (1.20.0) another market: its own timeline
        S.mkt = mkt; S.sym = sym; S.spb = spb; S.tick = tick; S.tickKey = tk; S.keyed = true;
        S.E.reset(); S.mktOk = S.E.setMarket(mkt, tick, spb); S.raw.clear(); S.off = 0; S.liveN = (size_t)-1;
        const std::string d = csFlex(); const std::string key = S.E.mkt + "-" + std::to_string(spb);
        S.recPath = d.empty() ? std::string() : d + CS_SEP "CobSignal" CS_SEP + key + ".csv";
        S.statusPath = d.empty() ? std::string() : d + CS_SEP "CobSignal.status-" + key + ".txt";
        S.livePath = d.empty() ? std::string() : d + CS_SEP "CobSignal-" + key + "-live.csv";
        S.written.clear(); S.writtenLvp.clear(); S.writtenZzo.clear(); S.writtenRev.clear(); S.recWhy = d.empty() ? "no USERPROFILE" : "new";
        std::ifstream f(S.recPath.c_str(), std::ios::binary);
        if (f) { std::string l; int n = 0; while (std::getline(f, l) && n < 200000) { ++n; const bool isLvp = l.rfind("LVP,", 0) == 0, isZzo = l.rfind("ZZO,", 0) == 0, isRev = l.rfind("REV,", 0) == 0; if (isRev) { char* e2 = nullptr; const long long t2 = std::strtoll(l.c_str() + 4, &e2, 10); if (e2 && *e2 == ',' && t2 > 0) S.writtenRev.insert(csKeyOf(l)); continue; } if (!isLvp && !isZzo && l.rfind("COB,", 0) != 0) continue; char* e = nullptr; const long long t = std::strtoll(l.c_str() + 4, &e, 10); if (e && *e == ',' && t > 0) (isLvp ? S.writtenLvp : isZzo ? S.writtenZzo : S.written).insert(t); } S.recWhy = "loaded " + std::to_string(S.written.size()) + " CoBs, " + std::to_string(S.writtenLvp.size()) + " LVPs"; }
    }
    return S.mktOk;
}

// (1.27.0) the candle's volume POC (BARSTATISTICS vpoc) behind an exception guard; NAN = not loaded (the 6th condition is then skipped)
static double csVpoc(cppExtension::RTARRAYP* vap, int bar)
{
#if defined(_MSC_VER) || (defined(__clang__) && defined(_WIN32))
    __try {
#endif
        if (!vap || bar < 0) return NAN;
        cppExtension::BARSTATISTICS st; std::memset(&st, 0, sizeof(st));
        if (vap->getBarStatistics(bar, st) != RTX_OK || st.prices <= 0) return NAN;
        return std::isfinite((double)st.vpoc) && st.vpoc > 0 ? (double)st.vpoc : NAN;
#if defined(_MSC_VER) || (defined(__clang__) && defined(_WIN32))
    } __except (EXCEPTION_EXECUTE_HANDLER) { return NAN; }
#endif
}
// closed bars in order, each once; a changed history (first stamp moved, fewer bars) = replay from the start
void CobSignal::feed(CSState& S) {
    const long n = getBarCount(); if (n < 3) return;
    RTARRAYI times(barDateTime); RTARRAY op(barOpen), hi(barHigh), lo(barLow), cl(barClose); RTARRAYI vo(barVolume);
    if ((long)times.count < n || (long)op.count < n || (long)hi.count < n || (long)lo.count < n || (long)cl.count < n) return;
    const bool haveVol = (long)vo.count >= n;
    const int closed = (int)n - 1;                                       // the forming bar is never read
    const int fed = (int)S.raw.size();
    if (fed > 0) { const int lastIdx = S.off + fed - 1;
        if (lastIdx >= closed || (RTDATE)times[lastIdx] != S.raw.back() || (RTDATE)times[S.off] != S.raw.front()) { S.E.reset(); S.E.setMarket(S.mkt, S.tick, S.spb); S.raw.clear(); S.liveN = (size_t)-1; } }
    if (S.raw.empty()) S.off = std::max(0, closed - (cobs::MAX_BARS - 1000));
    S.vapFloor = std::max(0, closed - (S.spb >= 3600 ? 120 : 2000));   // (1.27.0) the candle-POC reach (Price Wave's 1.99.6 freeze lesson)
    if (!S.E.cpocAt) { CSState* sp = &S; S.E.cpocAt = [sp](int k) -> double {
        const int ci = k + sp->off;
        if (k < 0 || ci < sp->vapFloor) return NAN;
        ++sp->cpocReads; cppExtension::RTARRAYP vap(barVolumeProfile); const double p = csVpoc(&vap, ci);
        if (!std::isfinite(p)) ++sp->cpocMiss;
        return p; }; }
    for (int i = S.off + (int)S.raw.size(); i < closed; ++i) {
        cobs::Bar b; b.t = localSec((RTDATE)times[i]); b.o = op[i]; b.h = hi[i]; b.l = lo[i]; b.c = cl[i]; b.v = haveVol ? (double)vo[i] : 0;
        if (!std::isfinite(b.h) || !std::isfinite(b.l)) { b.h = b.l = b.o = b.c = S.E.B.empty() ? 0 : S.E.B.back().c; }
        if (b.h < b.l) std::swap(b.h, b.l);
        S.E.addBar(b); S.raw.push_back((RTDATE)times[i]);
        if (S.E.trimmed > 0) { S.raw.clear(); S.off = std::max(0, closed - (cobs::MAX_BARS - 1000)); S.E.trimmed = 0; S.E.reset(); S.E.setMarket(S.mkt, S.tick, S.spb); break; }
    }
}

// (1.8.1) a record line's key: its bar time; a REV line also carries its CoB (two CoBs can give a Rev on one bar)
static long long csKey(const std::string& l) {
    char* e = nullptr; const long long t = std::strtoll(l.c_str() + 4, &e, 10);
    if (l.rfind("REV,", 0) != 0) return t;
    long long cob = 0; const size_t a = l.find(',', 4), b = a == std::string::npos ? a : l.find(',', a + 1);
    if (b != std::string::npos) cob = std::strtoll(l.c_str() + b + 1, &e, 10);
    return t * 131 + (cob % 131 + 131) % 131;
}
void CobSignal::flush(CSState& S) {
    if ((!S.E.out.empty() || !S.E.lvpOut.empty() || !S.pend.empty()) && !S.recPath.empty()) {
        // (1.12.0) only CoBs that reached ZZO 10 are written; lines of a CoB still counting wait in S.pend; the rest are dropped
        std::vector<std::string> all = S.pend, pass, lvpPass; all.insert(all.end(), S.E.out.begin(), S.E.out.end()); all.insert(all.end(), S.E.lvpOut.begin(), S.E.lvpOut.end());
        S.pend.clear(); cobs::gate(all, S.E.marks, pass, S.pend); if (S.pend.size() > 2000) S.pend.erase(S.pend.begin(), S.pend.begin() + (long)(S.pend.size() - 2000));
        S.E.out.clear(); S.E.lvpOut.clear();
        for (const std::string& l : pass) (l.rfind("LVP,", 0) == 0 ? S.E.lvpOut : S.E.out).push_back(l);
        std::vector<std::string> fresh;
        for (const std::string& l : S.E.out) { const long long t = csKey(l); if (!(l.rfind("ZZO,", 0) == 0 ? S.writtenZzo : l.rfind("REV,", 0) == 0 ? S.writtenRev : S.written).count(t)) fresh.push_back(l); }   // (1.4.0) ZZO lines keyed apart
        for (const std::string& l : S.E.lvpOut) { char* e = nullptr; const long long t = std::strtoll(l.c_str() + 4, &e, 10); if (!S.writtenLvp.count(t)) fresh.push_back(l); }   // (1.3.0)
        if (!fresh.empty()) {
            const std::string d = csFlex(); csMkdir(d); csMkdir(d + CS_SEP "CobSignal");
            const bool isNew = !csExists(S.recPath);
            std::ofstream f(S.recPath.c_str(), std::ios::binary | std::ios::app);
            if (f) { if (isNew) f << "# lsCobSignal: COB,bar end (local secs),BULL/BEAR,label,levels swept,dratio,LOD/HOD,ADR,leg start,leg end,R since,V since,SHOW / LOG (1.1.0) | (1.3.0) LVP,pullback pivot bar end,BULL/BEAR (the CoB),CoB bar end,pullback first bar end,confirmed bar end,pullback volume,CoB wave volume,pct,nth pullback,SHOW / LOG\n"; for (const std::string& l : fresh) f << l << "\n"; f.flush(); }
            if (f.good()) { for (const std::string& l : fresh) { (l.rfind("LVP,", 0) == 0 ? S.writtenLvp : l.rfind("ZZO,", 0) == 0 ? S.writtenZzo : l.rfind("REV,", 0) == 0 ? S.writtenRev : S.written).insert(csKey(l)); } S.recWhy = "appending"; }
            else { ++S.recFails; S.recWhy = "append failed " + std::to_string(S.recFails) + "x"; }
        }
        S.E.out.clear(); S.E.lvpOut.clear();
    }
    if (S.recPath.empty()) { S.E.out.clear(); S.E.lvpOut.clear(); }   // (1.3.0) no record path: keep the queues bounded
    if (S.E.marks.size() != S.liveN && !S.livePath.empty()) {          // every CoB on the loaded bars, for the other indicators
        std::string body = std::string("COBSIGNAL,") + CS_VERSION + "\n";
        for (const cobs::Mark& m : S.E.marks) if (m.show && m.zOk) body +=   /* (1.4.0) drawn = passed the ZZO wave filter */ S.E.recLine(m) + "\n";   // (1.1.0) the drawn CoBs only (LOG ones stay in the record)
        csMkdir(csFlex()); if (csPublish(S.livePath, body)) S.liveN = S.E.marks.size();
    }
}

void CobSignal::status(CSState& S, long long now) {
    if (S.statusPath.empty()) return;
    if (S.statusCk >= 0 && now - S.statusCk < 1000) return;              // (1.8.1) built at most once a second (was: on every calc between writes)
    S.statusCk = now;
    const std::string body = cobs::statusText(S.E, S.sym, S.spb, S.recWhy) + "DRAWN," + std::to_string(S.drawn) + "\n";
    if (body == S.statusBody && S.statusMs >= 0 && now - S.statusMs < 30000) return;
    S.statusMs = now; S.statusBody = body;
    csMkdir(csFlex()); csPublish(S.statusPath, body);
}

static const bool CS_ACCUM_BOXES = false;   // (1.9.1, Rassul 19:54 CT) the accumulation / distribution boxes are gone from the price chart
void CobSignal::pump() {
    CSState* S = slot_.get(this, true); if (!S) return;
    if (!identify(*S)) return;
    feed(*S); flush(*S); status(*S, csMs());
    if (CS_ACCUM_BOXES) {   // (1.8.3) lsRevRead's zones: read (bounded) only when the file's size / time changed; never from the draw - (1.9.1) off
        const long long now = csMs(); if (now - S->acMs >= 2000 || now < S->acMs) { S->acMs = now;
            const std::string d = csFlex(); const std::string p = d.empty() || S->E.mkt.empty() ? std::string() : d + CS_SEP "RevRead" CS_SEP "accum-" + S->E.mkt + "-" + std::to_string(S->spb) + ".txt";
            if (p != S->acPath) { S->acPath = p; S->acSig.clear(); S->acZ.clear(); }
            struct stat st; if (p.empty() || stat(p.c_str(), &st) != 0) { if (!S->acSig.empty()) { S->acSig.clear(); S->acZ.clear(); invalidateChart(false); } }
            else { const std::string sig = std::to_string((long long)st.st_size) + ":" + std::to_string((long long)st.st_mtime);
                if (sig != S->acSig) { std::ifstream f(p.c_str(), std::ios::binary); if (f) { std::string txt(262144, '\0'); f.read(&txt[0], (std::streamsize)txt.size()); txt.resize((size_t)f.gcount());
                        if (txt.size() < 262144) { S->acSig = sig; S->acZ = acc::parseFile(txt); invalidateChart(false); } } } } } }
}

static short csC(int v) { return (short)(v < -32000 ? -32000 : v > 32000 ? 32000 : v); }

int CobSignal::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    CSState* S = slot_.get(this, false);
    if (!S || (S->E.marks.empty() && S->E.hs.empty() && S->acZ.empty())) return RTX_OK;   // draw never reads bars
    try {
        const long n = getBarCount(); if (n < 2) return RTX_OK;
        RCT pane; pane.getPaneRect(false);
        int vs = 0, ve = (int)n - 1; if (getVisibleBars(&vs, &ve) != RTX_OK) { vs = 0; ve = (int)n - 1; }
        cobs::View v; v.l = pane.left; v.t = pane.top; v.r = pane.right; v.b = pane.bottom; v.first = vs - S->off; v.last = ve - S->off;
        const int off = S->off;
        v.X = [this, off](int j) { PNT p; p.set(j + off, 0.0f, kBarCenter); return (double)p.h; };
        v.Y = [this](double px) { return (double)getVerticalDrawPosition((float)px); };
        FONT fb; fb.id = HELVETICA; fb.size = 10; fb.style = BOLD;
        v.textW = [this, &fb](const std::string& s) { setFont(fb); return (int)getTextWidth(s.c_str(), -1); };
        S->acDrawn = 0;
        if (!S->acZ.empty() && !S->raw.empty()) {   // (1.8.3) the accumulation / distribution boxes, under everything else: an outline (amber = undecided, green / red = confirmed) + one line at the absorbed price
            const std::vector<RTDATE>& R = S->raw; const int nR = (int)R.size(); const double tk = S->tick;
            auto idx = [&](long long t) { int a = 0, b = nR - 1; while (a < b) { const int m = (a + b) / 2; if ((long long)R[(size_t)m] < t) a = m + 1; else b = m; } return a; };
            const int i0 = std::max(0, std::min(nR - 1, vs - off)), i1 = std::max(0, std::min(nR - 1, ve - off));
            auto X = [&](long long t) { return (int)std::lround(v.X(idx(t))); }; auto Y = [&](long long ticks) { return (int)std::lround(v.Y((double)ticks * tk)); };
            const int half = std::max(2, (int)getPixelsPerBar() / 2);
            for (const acc::Box& b : acc::boxes(S->acZ, (long long)R[(size_t)i0], (long long)R[(size_t)i1], S->spb, X, Y, half)) {
                const int x0 = std::max((int)pane.left, b.x0), x1 = std::min((int)pane.right, b.x1), y0 = std::max((int)pane.top, b.y0 - 2), y1 = std::min((int)pane.bottom, b.y1 + 2); if (x1 <= x0 || y1 <= y0) continue;
                setPen((COLOR)b.col, 1, P_SOLID);
                auto ln = [&](int ax, int ay, int bx, int by) { PNT p0; p0.set(0, 0.0f); p0.h = csC(ax); p0.v = csC(ay); p0.setDrawPosition(); PNT p1; p1.set(0, 0.0f); p1.h = csC(bx); p1.v = csC(by); p1.drawLineTo(); };
                ln(x0, y0, x1, y0); ln(x1, y0, x1, y1); ln(x1, y1, x0, y1); ln(x0, y1, x0, y0);
                if (b.yAbs > y0 && b.yAbs < y1) { setPen((COLOR)b.col, 2, P_SOLID); ln(x0, b.yAbs, x1, b.yAbs); }
                ++S->acDrawn; }
        }
        {   // (1.16.0, Rassul 2026-12-02 13:05-13:08 CT "update the rev tag so it requires a pb or a lvp") the Price Wave's Pb / Lvp pivots on this
            // chart: "<ms>|<t>,<side>;..." (lsSweepCobZig, fresh 60 s). A Rev is drawn only when its pullback holds one; no Price Wave = no Rev.
            v.pbGate = true;
            const char* sy = getSymbol(); const char* chl = getChartLabel(); std::string val;
            const long long ms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
            if (sy && chl && bb::bbGet(bb::key("LRA_PBL_", sy, getSecondsPerBar(), chl), val) && val.size() < 8000) {
                const size_t bar = val.find('|'); long long st = -1;
                if (bar != std::string::npos && bb::num(val.substr(0, bar), st) && ms >= st && ms - st <= bb::FRESH_MS) {
                    size_t a = bar + 1;
                    while (a < val.size()) { size_t e = val.find(';', a); if (e == std::string::npos) e = val.size();
                        const std::string it = val.substr(a, e - a); const size_t c2 = it.find(','); long long t = 0, d = 0;
                        if (c2 != std::string::npos && bb::num(it.substr(0, c2), t) && bb::num(it.substr(c2 + 1), d) && (d == 1 || d == -1)) v.pbl.push_back(std::make_pair(t, (int)d));
                        a = e + 1; } } } }
        std::vector<cobs::Prim> P = cobs::htfLayout(S->E, v);           // (1.7.0) the 3-hour R1 / R2 / S1 / S2 lines first
        { std::string av; const bool got = bb::bbGet(aln::key(cobs::mktKey(S->mkt)), av); S->alnR.read(got ? &av : nullptr, csMs()); }   // (1.20.0) the rotations-in-sync timeline
        { const std::vector<cobs::Prim> Q = cobs::fibLayoutIf(S->E, v, [S](const cobs::Mark& m) { return S->alnR.showD(m.t, m.side); }); P.insert(P.end(), Q.begin(), Q.end()); }   // (1.5.0) the Fib lines (under the labels); (1.20.0, review M3) a CoB out of sync: no entry line
        const size_t labFrom = P.size();                                  // (1.9.2) the candle labels (Cob..., Lvp, Rev) start here
        {   // (1.20.0) the rotations-in-sync gate: an Mub / Mdb badge whose side is not the daily (1.22.0: the daily alone; 1.20.0 - 1.21.0 + the 3-hour) colour at its candle is not drawn (still
            // decided and recorded); restored right after the layout
            std::vector<char> was; was.reserve(S->E.mdbs.size());
            for (cobs::MdbMark& m : S->E.mdbs) { was.push_back(m.show ? 1 : 0); if (m.show && !S->alnR.showD(m.cobT ? m.cobT : m.t, m.side)) m.show = false; }   // (1.24.0 review H2) judged at its CoB   // (1.22.0) the daily alone   // (review H3) a post once read stays in force
            try { const std::vector<cobs::Prim> Q = cobs::layout(S->E, v); P.insert(P.end(), Q.begin(), Q.end()); } catch (...) {}
            for (size_t k = 0; k < S->E.mdbs.size() && k < was.size(); ++k) S->E.mdbs[k].show = was[k] != 0; }
        S->drawn = (int)P.size();
        std::vector<sb::Ev> board;                                        // (1.9.2) SignalBoard 'K': each candle label as drawn
        FONT fs; fs.id = HELVETICA; fs.size = 8; fs.style = PLAIN;
        for (const cobs::Prim& p : P) {
            if (p.line) {                                                  // (1.5.0) 1 px solid, clipped to the pane
                if (p.y0 < pane.top || p.y0 > pane.bottom) continue;
                const int x0 = std::max((int)pane.left, p.x0), x1 = std::min((int)pane.right, p.x1); if (x1 <= x0) continue;
                setPen((COLOR)p.col, 1, P_SOLID);
                PNT a; a.set(0, 0.0f); a.h = csC(x0); a.v = csC(p.y0); a.setDrawPosition(); PNT b; b.set(0, 0.0f); b.h = csC(x1); b.v = csC(p.y0); b.drawLineTo();
                continue;
            }
            if (p.y0 < pane.top || p.y1 > pane.bottom || p.x0 < pane.left || p.x1 > pane.right) continue;
            // (1.15.0, Rassul 2026-12-02 08:08 CT "update the cob badge so its consistent with the Cob that i display on the Price Wave ... go") the
            // Cob and Lvp candle labels come from lsSweepCobZig now (the Price Wave Cob); this indicator still decides and records its own
            if (!CS_COB_LABELS && (size_t)(&p - &P[0]) >= labFrom && p.badge && (p.text.rfind("Cob", 0) == 0 || p.text == "Lvp")) continue;
            if (!CS_REV_DRAW && p.flag == 7) continue;   // (1.18.0, Rassul 2026-12-02 14:03 CT) no Rev badge: the Price Wave Rev (lsSweepCobZig) is the one Rev on the chart; still decided and recorded
            if (p.badge) {   // (1.10.0) a badge: the side's colour, black text (as the Reversal Read tags), the 2nd line small
                RCT bx; bx.set(csC(p.x0), csC(p.y0), csC(p.x1), csC(p.y1)); bx.draw(0, (COLOR)p.col, (COLOR)p.col, DRAW_OPAQUE, PAT_SOLID);
                setTextColor((COLOR)0x000000); setFont(fb); RCT t1; t1.set(csC(p.x0), csC(p.y0), csC(p.x1), csC(p.y0 + cobs::BADGE_H1)); t1.drawText(p.text.c_str(), true, false);
                if (!p.text2.empty()) { setFont(fs); RCT t2; t2.set(csC(p.x0), csC(p.y0 + cobs::BADGE_H1 - 1), csC(p.x1), csC(p.y1)); t2.drawText(p.text2.c_str(), true, false); }
            } else {
            setFont(p.tiny ? fs : fb); setTextColor((COLOR)p.col);
            RCT r; r.set(csC(p.x0), csC(p.y0), csC(p.x1 + 2), csC(p.y1)); r.drawText(p.text.c_str(), false, false); }
            if ((size_t)(&p - &P[0]) >= labFrom && !p.tiny && board.size() < sb::CAP) {   // (1.9.2) its candle: the one centred under it
                const int xc = (p.x0 + p.x1) / 2, j0 = std::max(0, v.first), j1 = std::min(v.last, (int)S->E.B.size() - 1); int bj = -1; double bd = 1e9;
                for (int j = j0; j <= j1; ++j) { const double d = std::fabs(v.X(j) - xc); if (d < bd) { bd = d; bj = j; } }
                if (bj >= 0 && bd <= 3) { const cobs::Bar& cb = S->E.B[(size_t)bj]; sb::Ev e;
                    if (sb::tagEv(cb.t, (int)std::lround(v.Y(cb.h)), (int)std::lround(v.Y(cb.l)), p.x0, p.y0, p.x1, p.y1, e)) { e.flag = p.flag; board.push_back(e); } }   // (1.10.0) flag 7 = a Rev
            }
        }
        {   const char* sy = getSymbol(); const char* chl = getChartLabel();   // (1.9.2) posted every draw (fresh 60 s); none drawn = an empty list
            const long long ms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
            sb::publish('K', sy ? sy : "", getSecondsPerBar(), chl ? chl : "", ms, board); }
    } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    CobSignal* p = new CobSignal();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE | VAP_REQUIRED);   // (1.27.0) + IRT's volume at price: the candle POC for the Mub / Mdb's 6th condition
    p->setDescription("LRA CoB Signal v1.25.0 - the CoB = a COMPLETED 3-bar High/Low ZigZag wave whose origin swept a named key level (in RTH) or a 4-hour support or resistance that still had its stops (no candle traded through it from when it was set to the start of the push into the origin) (spring / upthrust): the origin is the low of the 3-hour down swing below S1 or S2 (bear: the high above R1 or R2), the level still standing (no 3-hour close beyond it), and the wave closes back through it. 3-hour bars from 5:00 PM CT, his 3-bar High/Low ZigZag (a 3-hour bar beyond the 3 before it turns the swing); R1 / S1 = the last pivot high / low, R2 / S2 = the higher / lower of the last two; the four lines are drawn. From the 5:00 PM session start to 11:00 AM CT, >= 1.9x the last 20 waves, >= 3 bars, room 0.1 ADR, ZZO Combo count >= 10. Cob, Cob+R, Cob+V; Fib lines (stop 0, entry 38.2%, BE, 1.272 / 1.618 / 2.0); Lvp = low-volume pullback after a drawn CoB. Rev = the CoB pullback Rev: the first bar that closes above the prior bar's high (below its low for a bear CoB) while the pullback has carried 0.5x of the CoB wave's volume or less; up to 3 Revs on 3 separate pullbacks, until a bar closes through the CoB origin. Decided at the bar close, never repainted.");
    p->setVersion("1.29.0");   // = CS_VERSION (gex-build reads this literal)
    return p;
}
