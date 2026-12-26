/********************************************************************************
 *  VolRead.cpp  --  Investor/RT RTX extension  lsVolRead "Volume Read" / lsRangeRead "Range Read" (RangeRead.cpp = this file + VR_RANGE)  1.3.0  (2026-11-16: 1.3.0 = both panes mark notable bars - CB / SR (Cob Reader), Bk / Sw of a key, volume or 3-hour level, Rev, Ct, P, biggest in 50+ (Rassul 05:55-06:18 CT; rules in VolRangeLogic.h); 1.2.0 = the read box follows the mouse (Rassul 05:49 CT "the values in the infobox should change as my mouse hovers on different bars in the pane"): the bar under the mouse while it is in the pane, the last closed bar otherwise; 1.1.1 = review fixes (status text built once a second; lsBreakout file names by its own key); 1.1.0 = Range pane highlight of BO / PB Rev / CoB Rev bars; 1.0.0 2026-11-15)
 *
 *  Rassul 2026-11-14 21:58-22:05 CT ("a little reader for the volume and range ... BVG, BVR, BV ... and BVMax", "put the max stat on top
 *  then Bv then BV green annd then BVR"), 2026-11-15 16:07 / 17:06 CT ("i also want to implement the new volume and range indicators that
 *  you are showing in the mockup", "go build"): its own pane - the chart's volume (or range) bars, green / red, the Max count over every
 *  closed bar with Max 20+, and a read box at the left (Max, BV, BVG, BVR - Range: BRMax, BR, BRG, BRR) for the last closed bar.
 *  Rules = VolRangeLogic.h. Computed natively from the chart's own bars; closed bars decide, never repainted. No settings (NO_UI).
 *  FILE   lsFlexLevels\VolRead.status-<MKT>-<spb>.txt / RangeRead.status-<MKT>-<spb>.txt   version, rules, the last bars' counts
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
#include "VolRangeLogic.h"
#include "BsRead.h"            // (1.15.0) lsRevRead's buy / sell verdicts file (parseBsv)
#include "PaneCursor.h"          // (1.2.0) is the mouse inside THIS pane right now (IRT sends no event when it leaves)
#include "MarketKey.h"
#include "BannerBoard.h"        // (1.21.0) bb::bbGet: the Price Wave's Rly / Cob list (LRA_RLC_, from lsSweepCobZig)
#include "HostSlot.h"
#ifndef LSPERF_PLUGIN   // (2026-11-18 memory hunt) the IRT performance guard: time and memory of every calc / draw (Perf\perf- / permem-<plugin>)
#if defined(VR_RANGE)
  #define LSPERF_PLUGIN "RangeRead"
#else
  #define LSPERF_PLUGIN "VolRead"
#endif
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
#include <string>
#include <vector>
#include <sys/stat.h>

#if defined(_WIN32)
#define VR_SEP "\\"
#else
#define VR_SEP "/"
#endif
#ifdef VR_RANGE
#define VR_NAME "RangeRead"
#define VR_MODE vrr::RANGE
#else
#define VR_NAME "VolRead"
#define VR_MODE vrr::VOL
#endif

static const char* VR_VERSION = "1.37.0";   // (1.37.0, Rassul 2026-12-26 11:19 - 11:20 CT) VolRangeLogic 1.35.0 / RangeRLogic 1.8.0: only a bar that closes past its own POC is coloured - no POC, no colour
// was static const char* VR_VERSION = "1.36.0";   // (1.36.0, Rassul 2026-12-26 11:00 CT) VolRangeLogic 1.34.0 / RangeRLogic 1.7.0: the trigger within 1 x ATR 8 of its pivot
// was static const char* VR_VERSION = "1.35.1";   // (1.35.1, Rassul 2026-12-26 10:54 CT "fix the badges") VolRangeLogic 1.33.1: the numbers centred in their boxes and over their bars
// was static const char* VR_VERSION = "1.35.0";   // (1.35.0, Rassul 2026-12-26 10:00 - 10:04 CT) VolRangeLogic 1.33.0 / RangeRLogic 1.6.0: the Range bars are coloured by demand / supply on a pullback (one per pivot), the Buy / Sell trigger, in place of the R
// was static const char* VR_VERSION = "1.34.0";   // (1.34.0, Rassul 2026-12-26 09:06 - 09:21 CT) VolRangeLogic 1.32.0: the strip on top of both panes (volume / the bar before's; range / ATR 8), boxed from 1.2
// was static const char* VR_VERSION = "1.33.0";   // (1.33.0, Rassul 2026-12-26 08:53 CT) VolRangeLogic 1.31.0: no ATR 3 / ATR 8 lines and values on the Range pane
// was static const char* VR_VERSION = "1.32.0";   // (1.32.0, Rassul 2026-12-24 19:32 CT "update R on the range to also include the condition of a close above the bars poc for bullish and vice versa") RangeRLogic 1.5.0: the R closes past its candle's own volume POC again; HtfSr 1.2.0: 4-hour R1 / R2 / S1 / S2
// was static const char* VR_VERSION = "1.31.0";   // (1.31.0, Rassul 2026-12-18 11:39 CT "for bullish , price needs to close above the poc of the candle and vice versa for bearish", 12:1x "Read it themselves", "Skip the POC check") VolRangeLogic 1.30.0 / RangeRLogic 1.2.0: the Range pane's R also closes past the candle's own volume POC; lsRangeRead reads IRT's volume at price (VAP_REQUIRED) for that, only for candidates in the last 2000 3-minute / 120 3-hour candles
// was static const char* VR_VERSION = "1.30.0";   // (1.30.0, Rassul 2026-12-18 09:55-10:01 CT "we will use this as a universal trigger") the Range pane's R = RangeRLogic 1.1.0: 1 expansion or 2 contraction (ATR 3 under ATR 8 on the candle before, or that candle smaller than the one before it), 3 colour, 4 pivot, 5 strong close
// was static const char* VR_VERSION = "1.29.0";   // (1.29.0, Rassul 2026-12-17 21:52-22:00 CT "only color 99+ bars", "build") VolRangeLogic 1.28.0: the Volume pane colours only the stop-run bar of each ZigZag pivot (the pivot or the 2 candles before it, BVMax 99+) and Price Wave's SR / SRc candles (LRA_SRT_, 22:02 "color the stop run bars too"), in the candle's colour, the BVMax on it; the rest grey
// was static const char* VR_VERSION = "1.28.4";   // (1.28.4, Rassul 2026-12-12 18:18 CT "on the range , remove the breakout B , we will only look for R reversals") VolRangeLogic 1.27.4: no B bars
// was static const char* VR_VERSION = "1.28.3";   // (1.28.3, Rassul 2026-12-12 17:18 CT) VolRangeLogic 1.27.3: the R moved to RangeRLogic.h (shared with Price Wave 1.92.0); 17:24 a green R closes above the prior candle's high (red: below its low)
// was static const char* VR_VERSION = "1.28.2";   // (1.28.2, Rassul 2026-12-12 17:09 CT "it has to occur within 4 bars including the pivot") VolRangeLogic 1.27.2: an R is the pivot candle or one of the 3 after it
// was static const char* VR_VERSION = "1.28.1";   // (1.28.1, Rassul 2026-12-12 16:00-16:11 CT) VolRangeLogic 1.27.1: an R within 4 candles and 1 x ATR 8 of its pivot
// was static const char* VR_VERSION = "1.28.0";   // (1.28.0, Rassul 2026-12-12 12:51-13:22 CT, Range Read mockup 5DavYbAN7hT3sL2bYCFucF v15, "build") VolRangeLogic 1.27.0: Range pane bars grey; ATR 3 / ATR 8 lines with their values; R / B bars green / red (the Volume pane unchanged); the host draws the lines
// was static const char* VR_VERSION = "1.27.0";   // (1.27.0, Rassul 2026-12-11 10:20 CT "make the reversal read bars same color as the candles", "Range Read pane") VolRangeLogic 1.26.0: Range pane bars green / red like their candles
// was static const char* VR_VERSION = "1.26.0";   // (1.26.0, Rassul 2026-12-08 CT "dont color the bars in the range indicator..") VolRangeLogic 1.25.0: Range pane bars always grey
// was static const char* VR_VERSION = "1.25.0";   // (1.25.0, Rassul 2026-12-07 10:01 CT "only highlight volume bars that have at least a BV max of 50") VolRangeLogic 1.24.0
// was static const char* VR_VERSION = "1.24.0";   // (1.24.0, Rassul 2026-12-06 19:35 CT "get rid of the CX badge") VolRangeLogic 1.23.0: no Cx letter / colour in the Volume pane
// was static const char* VR_VERSION = "1.23.0";   // (1.23.0, Rassul 2026-12-04 07:24-07:25 CT "you should also be looking for the dots right after a wave is a pb or a tst", "go to all") VolRangeLogic 1.22.0: the Range dot only on the Price Wave Rev candles (after a Pb / Tst, LRA_REV_)
// was static const char* VR_VERSION = "1.22.1";   // (1.22.1, 2026-12-03 00:05 CT, Rassul 23:57 CT on GC "this is also a reversal . why are there no blue dots in the range indicator") host only: the status file lists the Rly / Cob list it got (RLC) and the last thrust dots with shown / hidden (DOT), to find why a dot was hidden
// was static const char* VR_VERSION = "1.22.0";   // (1.22.0, 2026-12-02 14:40 CT) VolRangeLogic 1.21.0: no Bk in the panes
// was static const char* VR_VERSION = "1.21.0";   // (1.21.0, Rassul 2026-12-02 14:15 CT) the thrust dot only after a same-side Rly / Cob (lsSweepCobZig's list), bearish red (VolRangeLogic 1.20.0)
// was static const char* VR_VERSION = "1.20.0";   // (1.20.0) the inside-the-candle rows also read lsRevRead's copy of the order record (BookFlow no longer needed on the chart)   // was "1.19.0";   // (1.19.0) the cyan thrust dot in the Range bar (VolRangeLogic 1.19.0)   // was "1.18.1";   // (1.18.1) the read / box always on the right (VolRangeLogic 1.18.1)   // was "1.18.0";   // (1.18.0) Thrust / PIC and VolTH / Change on top of the numbers (14 candles), BRG / BRR -> the candle's own colour row (VolRangeLogic 1.18.0)   // was "1.17.0";   // (1.17.0) the BI marked on both panes, VOB / VOT and AR not (VolRangeLogic 1.17.0)   // was "1.16.0";   // (1.16.0) Sw shown as VOB / VOT (VolRangeLogic 1.16.0)   // was "1.15.0";   // (1.15.0) the Volume read concludes - the overall call, effort vs result, large orders (VolRangeLogic 1.15.0)   // was "1.14.0";   // (1.14.0) the volume-model question column in the Volume read   // was "1.13.0";   // (1.13.0) the Big Lot tier on the Volume read's biggest orders   // was "1.12.0";   // (1.12.0) the Volume read: how much / orders / icebergs, no verdict (VolRangeLogic 1.12.0)   // was "1.11.0";   // (1.11.0, Rassul 2026-11-23 09:34 CT "go" on the AR bar) the Range pane shows the price chart's AR (VolRangeLogic 1.11.0)   // was "1.10.0";   // (1.10.0, Rassul 2026-11-23 07:32 CT "go with badge for both", 07:33 "why is cx on the range ?") the Volume pane's Cx = the price chart's Cx (the marks file); no Cx in the Range pane (VolRangeLogic 1.10.0)   // was "1.9.0";   // (1.9.0, Rassul 18:35 CT) the coloured numbers column back next to the read (VolRangeLogic 1.9.0)   // was "1.8.0";   // (1.8.0) Bk / Sw read from the price chart's marks (lsRevRead wy file); Bk / Sw count from 10   // was "1.7.0"   // (1.7.0) Bk / Sw on the price chart's rules (VolRangeLogic 1.7.0)   // (1.1.0) the Range pane highlights BO (>= 1.2x ATR), PB Rev and CoB Rev bars   // = vrr::VERSION = the setVersion literal
static const int VR_MAX_BARS = 40000;

static long long vrMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static std::string vrFlex() { const char* up = std::getenv("USERPROFILE"); return up && *up ? std::string(up) + VR_SEP "InvestorRT" VR_SEP "rtx" VR_SEP "lsFlexLevels" : std::string(); }
static bool vrPublish(const std::string& path, const std::string& text) {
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

struct VRState {
    std::string mkt, sym; int spb = 0; double tick = 0; long long tickKey = 0; bool keyed = false;
    vrr::Engine E; std::vector<RTDATE> raw; int off = 0;
    vrr::Bar form; bool haveForm = false;
    std::string statusPath, statusBody; long long statusMs = -1, statusCk = -1; int drawn = 0; std::string diag;   // (1.22.1) diag = RLC / DOT lines for the status file   // statusCk (1.1.1) = when the text was last built
    int hov = -1, hovX = -1; pc::Tracker cur;   // (1.5.1) hovX = the mouse x in the pane
                        // (1.2.0) the chart bar under the mouse (-1 = not in this pane) and where the pane sits on the screen
    long long hlMs = -1; std::string hlSig;            // (1.1.0) when the signal files were last looked at / their stamps
    long long bfMs = -1; std::string bfSig; int bfRows = 0; std::string tvSig, bsSig;   /* (1.15.0) the vread / bsv files' stamps */   // (1.4.0) when lsBookFlow's session record was last looked at / its stamp / candles read
    long long lvMs = -1; std::string lvSig;            // (1.3.0) the same for the level files and the Cob Reader status
    long long pocTryMs = 0;   // (1.37.0) asking again for the POCs not loaded yet
    int vapFloor = 0; long long cpocReads = 0, cpocMiss = 0;   // (1.31.0) the oldest chart candle whose POC may be read; candle POC reads / not loaded
};

class VolRead : public cppExtension {
public:
    SS_SAFE_DIALOG(VolRead, VR_NAME)             // the chart-less Add / settings copy never calls into the chart
    VolRead() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    virtual int mouse(RTX_EVENT* ev);
    void mouseLeft(VRState& S);
    HostSlot<VRState> slot_;
    void clear() { slot_.release(this); }
    void pump();
    bool identify(VRState& S);
    void feed(VRState& S);
    void status(VRState& S, long long now);
    long long localSec(RTDATE d);
    void signals(VRState& S, long long now);
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
int cppExtension::done(void) { static_cast<VolRead*>(this)->clear(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<VolRead*>(this)->clear(); return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); VolRead* me = static_cast<VolRead*>(this); try { me->pump(); } catch (...) {} return RTX_OK; }

long long VolRead::localSec(RTDATE d) {              // as lsCobSignal stamps its records: the chart's local wall clock in seconds
    struct tm t; std::memset(&t, 0, sizeof t);
    if (!getLocaltime(d, &t) || t.tm_mon < 0 || t.tm_mon > 11 || t.tm_mday < 1 || t.tm_mday > 31) return 0;
    long long y = t.tm_year + 1900; const unsigned m = (unsigned)t.tm_mon + 1, dd = (unsigned)t.tm_mday;
    y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dd - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long long days = era * 146097 + (long long)doe - 719468;
    return days * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
}

// (1.1.0) the Range pane's signal bars from his own indicators' records (read here in calc, never in draw; at most every 5 s and only when a
// file's size / time changed; bounded reads): lsBreakout's breakouts + pb files of the last 10 days and lsCobSignal's record (REV lines)
static bool vrSlurp(const std::string& path, size_t cap, std::string& out) {
    std::ifstream f(path.c_str(), std::ios::binary | std::ios::ate); if (!f) return false; std::streamoff sz = (std::streamoff)f.tellg(); if (sz < 0) return false;
    const std::streamoff from = sz > (std::streamoff)cap ? sz - (std::streamoff)cap : 0; f.seekg(from); out.resize((size_t)(sz - from)); if (!out.empty()) f.read(&out[0], (std::streamsize)out.size()); out.resize((size_t)f.gcount()); return true;
}
static void vrMarks(VRState& S, long long now);
static void vrOthers(VRState& S);
// (1.4.0) the Volume pane looks INSIDE the candle: lsBookFlow's session record (lsFlexLevels\BookFlow\<MKT>-<SYM>-<secs>-<yyyymmdd>.csv), the current
// session and the one before, looked at every 10 s and re-read only when a file changed. No order feed is opened here; a chart without lsBookFlow
// simply has no "Biggest order" / "Sweep" rows.
static void vrInside(VRState& S, long long now) {
    if (S.E.mode != vrr::VOL || (S.bfMs >= 0 && now - S.bfMs < 10000)) return;
    S.bfMs = now;
    vrOthers(S);   // (1.15.0)
    const std::string d = vrFlex(); if (d.empty() || S.E.LT.empty()) return;
    const long long day = vrr::sessionDay(S.E.LT.back());
    std::vector<std::string> files; const std::string keys[2] = { S.mkt, mkey::norm(S.mkt) };
    for (int k = 0; k < 2; ++k) { if (k == 1 && keys[1] == keys[0]) break; for (long long q = day - 1; q <= day; ++q) {
            // (1.20.0, Rassul 2026-11-29 19:33 CT on BookFlow "i dont use it" / the Reversal Read "replaces bookflow right ?") the same record from whichever pane wrote it last:
            // lsBookFlow's file, or lsRevRead's own copy (same MboPane record, same name, in lsFlexLevels\RevRead) - so the rows stay when BookFlow is off the chart
            const std::string nm = keys[k] + "-" + S.sym + "-" + std::to_string(S.spb) + "-" + vrd::ymd(q) + ".csv";
            const std::string a = d + VR_SEP "BookFlow" VR_SEP + nm, b = d + VR_SEP "RevRead" VR_SEP + nm; struct stat sa, sb;
            const bool ha = stat(a.c_str(), &sa) == 0, hb = stat(b.c_str(), &sb) == 0;
            files.push_back(hb && (!ha || sb.st_mtime > sa.st_mtime) ? b : a); } }
    std::string sig; for (const std::string& p : files) { struct stat st; if (stat(p.c_str(), &st) == 0) sig += std::to_string((long long)st.st_size) + ":" + std::to_string((long long)st.st_mtime) + ";"; else sig += "-;"; }
    if (sig == S.bfSig) return;
    S.bfSig = sig; std::map<long long, vrd::Inside> m; std::string txt; int rows = 0;
    for (const std::string& p : files) { struct stat st; if (stat(p.c_str(), &st) != 0 || st.st_size > 8 * 1024 * 1024) continue; if (vrSlurp(p, 8 * 1024 * 1024, txt)) rows += vrd::parseBookFlow(txt, m); }
    S.E.inside.swap(m); S.bfRows = rows;
}
// (1.15.0) the other panes' word on each closed candle for the Volume read's overall call: lsTurn's TurnPane\vread-<MKT>-<spb>.txt and lsRevRead's
// RevRead\bsv-<MKT>-<spb>.txt, looked at with the BookFlow record (every 10 s) and re-read only when a file changed. Missing files = no word (the
// title then comes from this pane alone).
static void vrOthers(VRState& S) {
    if (S.E.mode != vrr::VOL) return;
    const std::string d = vrFlex(); if (d.empty() || S.spb <= 0) return;
    const std::string keys[2] = { S.mkt, mkey::norm(S.mkt) };
    for (int f = 0; f < 2; ++f) {
        std::string path, txt; struct stat st; bool got = false;
        for (int k = 0; k < 2 && !got; ++k) { if (k == 1 && keys[1] == keys[0]) break;
            path = d + (f == 0 ? VR_SEP "TurnPane" VR_SEP "vread-" : VR_SEP "RevRead" VR_SEP "bsv-") + keys[k] + "-" + std::to_string(S.spb) + ".txt";
            if (stat(path.c_str(), &st) == 0 && st.st_size <= 2 * 1024 * 1024) got = true; }
        std::string& sig = f == 0 ? S.tvSig : S.bsSig;
        if (!got) { if (!sig.empty()) { sig.clear(); if (f == 0) { S.E.tv.clear(); S.E.tvRows = -1; } else { S.E.bsv.clear(); S.E.bsvRows = -1; } } continue; }
        const std::string sg = std::to_string((long long)st.st_size) + ":" + std::to_string((long long)st.st_mtime); if (sg == sig) continue;
        if (!vrSlurp(path, 2 * 1024 * 1024, txt)) continue;
        bool ok = false;
        for (int k = 0; k < 2 && !ok; ++k) { if (k == 1 && keys[1] == keys[0]) break;
            if (f == 0) { std::map<long long, tvr::Row> m; if (tvr::parse(txt, keys[k], S.spb, m)) { S.E.tv.swap(m); S.E.tvRows = (int)S.E.tv.size(); ok = true; } }
            else { std::map<long long, std::pair<int, int> > m; if (bsr::parseBsv(txt, keys[k], S.spb, m)) { S.E.bsv.swap(m); S.E.bsvRows = (int)S.E.bsv.size(); ok = true; } } }
        if (ok) sig = sg;   // a torn / wrong file: tried again next time
    }
}
void VolRead::signals(VRState& S, long long now) {
    S.E.hlOn = true;                                     // (1.3.0) both panes
    vrMarks(S, now);
    if (S.hlMs >= 0 && now - S.hlMs < 5000) return;
    S.hlMs = now;
    const std::string d = vrFlex(); if (d.empty() || S.E.LT.empty()) return;
    const std::string mk = mkey::norm(S.mkt), base = d + VR_SEP "Breakout" VR_SEP + vrr::boMarket(S.mkt) + "-" + vrr::boFileKey(S.sym) + "-" + std::to_string(S.spb) + "-";   // (1.1.1) lsBreakout's own file key
    const long day = (long)(S.E.LT.back() / 86400);
    std::vector<std::string> files; for (long k = day - 9; k <= day + 1; ++k) { files.push_back(base + "breakouts-" + std::to_string(k) + ".csv"); files.push_back(base + "pb-" + std::to_string(k) + ".csv"); }
    const std::string cob = d + VR_SEP "CobSignal" VR_SEP + mk + "-" + std::to_string(S.spb) + ".csv"; files.push_back(cob);
    std::string sig; for (const std::string& p : files) { struct stat st; if (stat(p.c_str(), &st) == 0) { sig += std::to_string((long long)st.st_size) + ":" + std::to_string((long long)st.st_mtime) + ";"; } else sig += "-;"; }
    if (sig == S.hlSig) return;
    S.hlSig = sig;
    std::map<long long, vrr::Hl> raw, loc; std::string txt;
    for (size_t i = 0; i + 1 < files.size(); ++i) { if (!vrSlurp(files[i], 512 * 1024, txt)) continue; if (i % 2 == 0) vrr::parseBo(txt, raw); else vrr::parsePbRev(txt, raw); }
    if (vrSlurp(cob, 4 * 1024 * 1024, txt)) vrr::parseCobRev(txt, loc);
    S.E.hlRaw.swap(raw); S.E.hlLocal.swap(loc);
}
// (1.3.0) the levels (lsLimitProfile's LRA-KeyLevels-<MKT>-hist.csv = one line per past session, LRA-KeyLevels-<MKT>.csv = the running session) and
// the Cob Reader pane's status (CK lines: the CB / SR bars of its last Cobs). Looked at every 5 s, read (bounded) only when a size / time changed.
static void vrMarks(VRState& S, long long now) {
    if (S.lvMs >= 0 && now - S.lvMs < 5000) return;
    S.lvMs = now;
    const std::string d = vrFlex(); if (d.empty() || S.E.LT.empty()) return;
    const std::string mk = mkey::norm(S.mkt);
    const std::string fh = d + VR_SEP "LRA-KeyLevels-" + mk + "-hist.csv", fl = d + VR_SEP "LRA-KeyLevels-" + mk + ".csv", fc = d + VR_SEP "ZzoCombo.status-" + S.mkt + "-" + std::to_string(S.spb) + ".txt";
    const std::string fw = d + VR_SEP "RevRead" VR_SEP "wy-" + mk + "-" + std::to_string(S.spb) + ".txt";   // (1.8.0) the price chart's Bk / Sw (lsRevRead writes it once per closed candle)
    const long long day = vrr::sessionDay(S.E.LT.back());
    std::string sig = std::to_string(day) + ";"; for (const std::string* p : { &fh, &fl, &fc, &fw }) { struct stat st; if (stat(p->c_str(), &st) == 0) sig += std::to_string((long long)st.st_size) + ":" + std::to_string((long long)st.st_mtime) + ";"; else sig += "-;"; }
    if (sig == S.lvSig) return;
    S.lvSig = sig;
    std::string txt; std::map<long long, std::vector<double>> days;
    if (vrSlurp(fh, 1024 * 1024, txt)) vrr::parseLvHist(txt, days);
    if (vrSlurp(fl, 64 * 1024, txt)) { long long at = 0; std::vector<double> live; const long long wall = (long long)std::time(nullptr);
        if (vrr::parseLvLive(txt, at, live) && !live.empty() && wall - at <= 6 * 3600 && at - wall <= 600) days[day] = live; }   // the running session: the live levels win
    for (const auto& kv : S.E.lvDay) if (!days.count(kv.first)) days[kv.first] = kv.second;                                     // a day once known stays known
    S.E.lvDay.swap(days);
    std::vector<vrr::CobIt> cobs; if (vrSlurp(fc, 256 * 1024, txt)) vrr::parseCk(txt, cobs);
    if (!cobs.empty()) S.E.setCobs(cobs);
    {   // (1.8.0) torn-safe: the file is replaced whole by lsRevRead (tmp + rename); a read that does not parse keeps the last good marks; no file = no Bk / Sw
        struct stat st; if (stat(fw.c_str(), &st) != 0) { S.E.wy.clear(); S.E.wyAr.clear(); S.E.wyLines = -1; }
        else if (st.st_size <= 512 * 1024 && vrSlurp(fw, 512 * 1024, txt)) { std::map<long long, vrr::Mk> w; std::map<long long, int> ar, td; const int k = vrr::parseWy(txt, w, &ar, &td); if (k >= 0) { S.E.wy.swap(w); S.E.wyAr.swap(ar); S.E.wyTd.swap(td); S.E.wyLines = k; } }   // (1.11.0) + the AR candles
    }
}

bool VolRead::identify(VRState& S) {
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); std::string mkt = rs ? rs : "";
    for (char& c : mkt) if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = '_';
    const char* sy = getSymbol(); const std::string sym = sy ? sy : "";
    int spb = getSecondsPerBar(); if (spb < 0) spb = 0;
    double tick = (double)getProperty(SYM_TICKINCR);
    if (!std::isfinite(tick) || !(tick > 0) || tick >= 1000 || mkt.empty() || spb <= 0) return false;
    const long long tk = std::llround(tick * 1e9);
    if (!S.keyed || mkt != S.mkt || sym != S.sym || spb != S.spb || tk != S.tickKey) {
        S.mkt = mkt; S.sym = sym; S.spb = spb; S.tick = tick; S.tickKey = tk; S.keyed = true;
        S.E.reset(); S.E.mode = VR_MODE; S.E.tick = tick; S.E.spb = spb; S.E.mkt = mkey::norm(mkt); S.E.lvDay.clear(); S.E.cobs.clear(); S.lvSig.clear(); S.lvMs = -1; S.raw.clear(); S.off = 0; S.haveForm = false;
        const std::string d = vrFlex();
        S.statusPath = d.empty() ? std::string() : d + VR_SEP VR_NAME ".status-" + mkey::norm(mkt) + "-" + std::to_string(spb) + ".txt";
    }
    return true;
}

#ifdef VR_RANGE
// (1.31.0, Rassul 2026-12-18 11:39 CT "for bullish , price needs to close above the poc of the candle and vice versa for bearish", 12:1x "Read it
// themselves", "Skip the POC check") the candle's volume POC from IRT's volume at price, read behind an exception guard, only for a candle that passed
// the R's other 5 conditions and only inside the reach (the last 2000 3-minute / 120 3-hour candles - Price Wave's 1.99.6 freeze lesson); NAN = skipped
static double vrVpoc(cppExtension::RTARRAYP* vap, int bar)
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
#endif
// closed bars in order, each once; a changed history (first stamp moved, fewer bars) = replay from the start; the forming bar is kept apart
void VolRead::feed(VRState& S) {
    const long n = getBarCount(); if (n < 2) { S.haveForm = false; return; }
    RTARRAYI times(barDateTime); RTARRAY op(barOpen), hi(barHigh), lo(barLow), cl(barClose); RTARRAYI vo(barVolume);
    if ((long)times.count < n || (long)op.count < n || (long)hi.count < n || (long)lo.count < n || (long)cl.count < n) { S.haveForm = false; return; }
    const bool haveVol = (long)vo.count >= n;
    const int closed = (int)n - 1;
    const int fed = (int)S.raw.size();
    if (fed > 0) { const int lastIdx = S.off + fed - 1;
        if (lastIdx >= closed || (RTDATE)times[lastIdx] != S.raw.back() || (RTDATE)times[S.off] != S.raw.front()) { S.E.reset(); S.raw.clear(); } }
    if (S.raw.empty()) S.off = std::max(0, closed - VR_MAX_BARS);
    auto bar = [&](int i) { vrr::Bar b; b.t = (long long)times[i]; b.o = op[i]; b.h = hi[i]; b.l = lo[i]; b.c = cl[i]; b.v = haveVol ? (double)vo[i] : 0;
        if (!std::isfinite(b.h) || !std::isfinite(b.l) || !std::isfinite(b.o) || !std::isfinite(b.c)) { b.o = b.h = b.l = b.c = 0; b.v = 0; }
        if (b.h < b.l) std::swap(b.h, b.l);
        return b; };
#ifdef VR_RANGE
    S.vapFloor = std::max(0, closed - (S.spb >= 3600 ? 120 : 2000));   // (1.31.0) the candle-POC reach
    S.E.pocMust = true;   // (1.37.0) no POC, no colour
    if (!S.E.cpocAt) { VRState* sp = &S; S.E.cpocAt = [sp](int j) -> double { if (j < 0) return NAN; const int ci = j + sp->off; if (ci < sp->vapFloor) return NAN;
        ++sp->cpocReads; cppExtension::RTARRAYP vap(barVolumeProfile); const double p = vrVpoc(&vap, ci); if (!std::isfinite(p)) ++sp->cpocMiss; return p; }; }
#endif
    for (int i = S.off + (int)S.raw.size(); i < closed; ++i) { S.E.addBar(bar(i), localSec((RTDATE)times[i])); S.raw.push_back((RTDATE)times[i]); }
#ifdef VR_RANGE
    if (!S.E.pend.empty()) { const long long ms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();   // (1.37.0) every 5 s, each waiting candle 60 times at most
        if (S.pocTryMs == 0 || ms - S.pocTryMs >= 5000) { S.pocTryMs = ms; S.E.rePoc(S.vapFloor - S.off); } }
#endif
    S.form = bar(closed); S.haveForm = true;
}

void VolRead::status(VRState& S, long long now) {
    if (S.statusPath.empty()) return;
    if (S.statusCk >= 0 && now - S.statusCk < 1000) return;                 // (1.1.1) the text is built at most once a second (was: on every calc between writes)
    S.statusCk = now;
    const std::string body = vrr::statusText(S.E, mkey::norm(S.mkt), S.sym, S.spb) + "HOST," + VR_VERSION + "\nDRAWN," + std::to_string(S.drawn) + "\n" + S.diag;
    if (body == S.statusBody) { S.statusMs = now; return; }                // unchanged: no write
    S.statusMs = now; S.statusBody = body;
    vrPublish(S.statusPath, body);
}

void VolRead::pump() {
    VRState* S = slot_.get(this, true); if (!S) return;
    if (!identify(*S)) return;
    feed(*S); signals(*S, vrMs()); try { vrInside(*S, vrMs()); } catch (...) {} S->E.markLevels(); S->E.cobMarks(); status(*S, vrMs());   // (1.3.0) the marks of the new closed bars, after the files were looked at
    mouseLeft(*S);
}

// (1.2.0) the mouse: IRT sends move events only while the cursor is over this pane (TRACK_MOUSE: also when the indicator is not selected).
// The event gives the chart bar it points at; where the pane sits on the screen is remembered so calc / draw can tell when the cursor
// has left (no event comes then) - the box goes back to the last closed bar. The event is never swallowed.
#if defined(_WIN32)
#if defined(_MSC_VER)
#pragma comment(lib, "user32.lib")
#endif
static void* vrCursorWindow(int sx, int sy) { POINT p; p.x = sx; p.y = sy; return (void*)WindowFromPoint(p); }
#else
static void* vrCursorWindow(int, int) { return nullptr; }
#endif
int VolRead::mouse(RTX_EVENT* ev) {
    if (!ev || (ev->type != E_MOUSE_MOVE && ev->type != E_MOUSE_HOVER)) return RTX_FAIL;
    VRState* S = slot_.get(this, false); if (!S || !S->keyed) return RTX_FAIL;
    try {
        int sx = 0, sy = 0; const bool ok = pc::cursorPos(sx, sy);
        S->cur.onEvent(ok ? vrCursorWindow(sx, sy) : nullptr, ok, sx, sy, (int)ev->v.mouse.h, (int)ev->v.mouse.v);
        const long n = getBarCount(); const long b = (long)ev->v.mouse.bar;
        const int hov = (ok && b >= 0 && b < n && S->cur.eventInside((int)ev->v.mouse.h, (int)ev->v.mouse.v)) ? (int)b : -1;
        const int hx = (int)ev->v.mouse.h;
        if (hov != S->hov || (hov == (int)n - 1 && hx != S->hovX)) { S->hov = hov; S->hovX = hx; invalidateChart(false); }
    } catch (...) {}
    return RTX_FAIL;
}
void VolRead::mouseLeft(VRState& S) {
    if (S.hov < 0) return;
    int sx = 0, sy = 0; const bool ok = pc::cursorPos(sx, sy);
    if (!S.cur.inside(ok ? vrCursorWindow(sx, sy) : nullptr, ok, sx, sy)) { S.hov = -1; invalidateChart(false); }
}

static short vrC(int v) { return (short)(v < -32000 ? -32000 : v > 32000 ? 32000 : v); }

int VolRead::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    VRState* S = slot_.get(this, false);
    if (!S || !S->keyed) return RTX_OK;                                   // draw never reads bars
    try {
        const long n = getBarCount(); if (n < 2) return RTX_OK;
        RCT pane; pane.getPaneRect(false);
        int vs = 0, ve = (int)n - 1; if (getVisibleBars(&vs, &ve) != RTX_OK) { vs = 0; ve = (int)n - 1; }
        vrr::View v; v.l = pane.left; v.t = pane.top; v.r = pane.right; v.b = pane.bottom; v.first = vs - S->off; v.last = ve - S->off;
        v.bw = std::max(1, (int)getPixelsPerBar()); v.textH = 11;
        const int off = S->off;
        v.X = [this, off](int j) { PNT p; p.set(j + off, 0.0f, kBarCenter); return (double)p.h; };
        FONT fp; fp.id = HELVETICA; fp.size = 9; fp.style = PLAIN; FONT fb; fb.id = HELVETICA; fb.size = 9; fb.style = BOLD;
        v.textW = [this, &fb](const std::string& s) { setFont(fb); return (int)getTextWidth(s.c_str(), -1); };
        v.stripW = [this](const std::string& s, int pt) { FONT f; f.id = HELVETICA; f.size = (short)pt; f.style = BOLD; setFont(f); return (int)getTextWidth(s.c_str(), -1); };   // (1.32.0) the strip
        S->cur.pane.l = pane.left; S->cur.pane.t = pane.top; S->cur.pane.r = pane.right; S->cur.pane.b = pane.bottom;   // (1.2.0) for mouseLeft
        v.readX = (int)v.X((ve >= (int)n - 1 ? (int)n - 1 : std::max(0, ve)) - off) + v.bw / 2 + 18;   // (1.3.1) the read box right of the last candle; (1.18.1, 11:49 CT "the box should always be on the right") scrolled back: right of the last VISIBLE candle
        int pick = S->hov >= 0 ? S->hov - S->off : -1;                     // the bar under the mouse as an engine index (the forming bar = the bar count)
        if (S->hov == (int)n - 1 && v.readX >= 0 && S->hovX > v.readX - 16) pick = -1;   // (1.5.1, Rassul 2026-11-17 09:32 CT screenshot) the mouse in the empty space right of the last candle = the last CLOSED candle, not the one just starting
        {   // (1.21.0, Rassul 2026-12-02 14:15 CT "update so the blue dot only shows after bullish rallies or cob's and vice versa ... make it a red dot")
            v.rlcGate = true;   // no Price Wave on this chart = no dots
            const char* sy = getSymbol(); const char* chl = getChartLabel(); std::string val;
            const long long ms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
            if (sy && chl && bb::bbGet(bb::key("LRA_RLC_", sy, getSecondsPerBar(), chl), val) && val.size() < 16000) {
                const size_t bar = val.find('|'); long long st = -1;
                if (bar != std::string::npos && bb::num(val.substr(0, bar), st) && ms >= st && ms - st <= bb::FRESH_MS) {
                    size_t a = bar + 1;
                    while (a < val.size()) { size_t e = val.find(';', a); if (e == std::string::npos) e = val.size();
                        const std::vector<std::string> f = bb::split(val.substr(a, e - a), ',', 3); long long t = 0, d = 0, br = 0;
                        if (f.size() == 3 && bb::num(f[0], t) && bb::num(f[1], d) && bb::num(f[2], br) && (d == 1 || d == -1)) v.rlc.push_back(std::array<long long, 3>{ { t, d, br } });
                        a = e + 1; } } }
            val.clear();   // (1.23.0) the Rev candles: "<ms>|<chart time>,<side>;..." from lsSweepCobZig 1.29.0
            if (sy && chl && bb::bbGet(bb::key("LRA_REV_", sy, getSecondsPerBar(), chl), val) && val.size() < 16000) {
                const size_t bar = val.find('|'); long long st = -1;
                if (bar != std::string::npos && bb::num(val.substr(0, bar), st) && ms >= st && ms - st <= bb::FRESH_MS) {
                    size_t a = bar + 1;
                    while (a < val.size() && v.rev.size() < 200) { size_t e = val.find(';', a); if (e == std::string::npos) e = val.size();
                        const std::vector<std::string> f = bb::split(val.substr(a, e - a), ',', 2); long long t = 0, d = 0;
                        if (f.size() == 2 && bb::num(f[0], t) && bb::num(f[1], d) && (d == 1 || d == -1)) v.rev[t] = (int)d;
                        a = e + 1; } } } }
        if (S->E.mode == vrr::VOL) {   // (1.29.0, Rassul 2026-12-17 22:02 CT "color the stop run bars too") Price Wave's SR / SRc candles: "<ms>|<local seconds>,<side>;..." (lsSweepCobZig 2.7.1)
            std::map<long long, int> m; const char* sy = getSymbol(); const char* chl = getChartLabel(); std::string val;
            const long long ms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
            if (sy && chl && bb::bbGet(bb::key("LRA_SRT_", sy, getSecondsPerBar(), chl), val) && val.size() < 16000) {
                const size_t bar = val.find('|'); long long st = -1;
                if (bar != std::string::npos && bb::num(val.substr(0, bar), st) && ms >= st && ms - st <= bb::FRESH_MS) {
                    size_t a = bar + 1;
                    while (a < val.size() && m.size() < 300) { size_t e = val.find(';', a); if (e == std::string::npos) e = val.size();
                        const std::vector<std::string> f = bb::split(val.substr(a, e - a), ',', 2); long long t = 0, d = 0;
                        if (f.size() == 2 && bb::num(f[0], t) && bb::num(f[1], d) && (d == 1 || d == -1)) m[t] = (int)d;
                        a = e + 1; } } }
            S->E.srB.swap(m); }
        {   // (1.22.1) what the dot gate saw: the Rly / Cob list (newest 5) and the last 12 thrust dots, shown or hidden
            std::string dg = "RLC," + std::to_string(v.rlc.size()) + (v.rlc.empty() ? ",none (no fresh LRA_RLC_ from lsSweepCobZig on this chart)" : "") + "\n";
            for (size_t q = v.rlc.size() > 5 ? v.rlc.size() - 5 : 0; q < v.rlc.size(); ++q) dg += "RLCW," + std::to_string(v.rlc[q][0]) + "," + std::to_string(v.rlc[q][1]) + "," + std::to_string(v.rlc[q][2]) + "\n";
            const int nE = (int)S->E.T.size(); int cnt = 0; std::string dl;
            for (int i = nE - 1; i >= 0 && i >= nE - 400 && cnt < 12; --i) { const int d = S->E.tdAt(i); if (!d) continue; ++cnt;
                dl = "DOT," + std::to_string(S->E.T[(size_t)i]) + "," + std::to_string(d) + "," + (vrr::dotAfterRly(S->E.T[(size_t)i], d, v.rlc) ? "shown" : "hidden") + "\n" + dl; }
            S->diag = dg + "REV," + std::to_string(v.rev.size()) + (v.rev.empty() ? ",none (no fresh LRA_REV_ from lsSweepCobZig 1.29.0: no dots)" : "") + "\n" + dl; }
        const std::vector<vrr::Prim> P = vrr::layout(S->E, v, S->haveForm ? &S->form : nullptr, pick);
        S->drawn = (int)P.size();
        const int L = pane.left, T = pane.top, R = pane.right, Bt = pane.bottom;
        for (const vrr::Prim& p : P) {
            if (p.line) {   // (1.28.0) the ATR 3 / ATR 8 lines (Range pane): 2 px, inside the pane only
                if (std::min(p.x0, p.x1) < L || std::max(p.x0, p.x1) > R || std::min(p.y0, p.y1) < T || std::max(p.y0, p.y1) > Bt) continue;
                setPen((COLOR)p.col, 2, P_SOLID);
                PNT a; a.h = vrC(p.x0); a.v = vrC(p.y0); a.setDrawPosition();
                PNT b; b.h = vrC(p.x1); b.v = vrC(p.y1); b.drawLineTo();
            } else if (p.oval) {   // (1.19.0) the thrust dot
                if (p.x0 < L || p.x1 > R || p.y0 < T || p.y1 > Bt) continue;
                setPen((COLOR)p.col, 1, P_SOLID); CBRUSH bb((COLOR)p.col, PAT_SOLID); bb.set(); RCT o; o.set(vrC(p.x0), vrC(p.y0), vrC(p.x1 + 1), vrC(p.y1 + 1)); o.drawOval(DRAW_OPAQUE);
            } else if (p.fill) {
                const int x0 = std::max(L, std::min(p.x0, p.x1)), x1 = std::min(R, std::max(p.x0, p.x1)), y0 = std::max(T, std::min(p.y0, p.y1)), y1 = std::min(Bt, std::max(p.y0, p.y1));
                if (x1 < x0 || y1 < y0) continue;
                RCT r; r.set(vrC(x0), vrC(y0), vrC(x1 + 1), vrC(y1 + 1)); r.draw(0, (COLOR)p.col, (COLOR)p.col, DRAW_OPAQUE, PAT_SOLID);
            } else {
                if (p.y0 < T || p.y1 > Bt || p.x0 < L || p.x1 > R) continue;
                if (p.fs) { FONT f; f.id = HELVETICA; f.size = (short)p.fs; f.style = p.bold ? BOLD : PLAIN; setFont(f); } else setFont(p.bold ? fb : fp);   // (1.32.0) the strip's own size
                setTextColor((COLOR)p.col);
                if (p.ctr) { RCT q; q.set(vrC(p.x0 - 4), vrC(p.y0), vrC(p.x1 + 4), vrC(p.y1)); q.drawText(p.text.c_str(), true, false); continue; }   // (1.35.1) centred: no left gap, room on both sides so nothing is cut
                RCT r; r.set(vrC(p.x0), vrC(p.y0), vrC(p.x1 + 2), vrC(p.y1)); r.drawText(p.text.c_str(), false, false);
            }
        }
    } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    VolRead* p = new VolRead();
    p->setArrayCount(1);
#ifdef VR_RANGE
    p->setFlags(POST_DRAWING | NO_UI | TRACK_MOUSE | VAP_REQUIRED);   // (1.31.0) + IRT's volume at price: the candle POC for the R's 6th condition
#else
    p->setFlags(POST_DRAWING | NO_UI | TRACK_MOUSE);
#endif   // (1.2.0) + the mouse picks the bar the read box is about                                    // its own pane, draws itself; no hovers, no settings
#ifdef VR_RANGE
    p->setDescription("LRA Range Read v1.37.0 - its own pane: each bar's range (high - low) in grey; the strip on top = the range / ATR 8 of the bar before, boxed from 1.2. A green bar = demand on a pullback = the buy trigger: both strips (volume and range) boxed, a green candle, its low under the high of the latest down pivot candle and less than 1 ATR 8 above its low, its close above its own volume POC (not loaded: not coloured); red = the mirror = the sell trigger; at most one a pivot, decided at the candle's close. BRMax over closed bars that are the biggest in 20 or more bars; a read and box that follow the mouse. No settings.");
#else
    p->setDescription("LRA Volume Read v1.4.0 - (1.4.0: the read right of the last candle - verdict, candle, two behaviour lines and the numbers, for the candle under the mouse; it looks inside the candle through the Book Flow record) its own pane: each bar's volume in grey, the strip on top = its volume / the bar before's, boxed from 1.2; a marked bar is green (bullish) or red (bearish) with one short code: CB = the Cob bar near the origin, SR = the stop-run bar into the Cob origin, Bk / Sw = the break / sweep candles the price chart marks, Ct = a counter bar bigger than every bar since the Cob origin, Cx = climactic volume, exactly on the candles the price chart marks Cx; no code: the biggest in 50 or more bars. BVMax over every closed bar that is the biggest in 20 or more bars, and a read box that follows the mouse. Decided at the close of each bar, never repainted. No settings.");
#endif
    p->setVersion("1.37.0");   // = VR_VERSION (gex-build reads this literal)
    return p;
}
