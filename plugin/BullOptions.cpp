/********************************************************************************
 *  BullOptions.cpp  --  Investor/RT RTX extension  lsBullOptions  "Bullish Options"  1.0.0  (2026-12-25)
 *
 *  Rassul 2026-12-25 13:25 CT "i dont want to update the profile, can you carea a seperate pane below", 13:33 "the idea of putselling + callbuying + put unwinding is
 *  something im trying to detect on the bullish side first", 13:39 "im trying to quantify the amount just like comparing volume bars", 13:41 "this is good , use different
 *  shades of green", 13:43 "the bottom should be the darkest representing puts sold at put support" (mockup es_bullish_options_greens.png).
 *  Its own pane under the ES / NQ / gold / crude price chart: one bar per candle, up from zero, contracts:
 *    dark green    puts sold at the Options Profile's PS (and the strike on each side)
 *    green         puts unwound: bought earlier today over price, sold back
 *    light green   calls bought from price up
 *    orange dashes the average bar of the 20 candles before. From 2.0x of it on: the amount and the ratio over the bar, green when the bullish contracts are 1.2x+ the
 *                  opposite trades, else white. The candle under the mouse: its numbers on the top line. No settings.
 *  Rules, numbers and what was measured: BullOptionsLogic.h. A closed candle never changes.
 *  BearOptions.cpp builds this file a second time with BOP_DIR -1 = lsBearOptions "Bearish Options": calls sold at CR, calls unwound, puts bought, in three reds
 *  (13:45 CT "now add another pane for calls"). Its files are named LRA-BearOptions-.. / BearOptions.status-...
 *  FILES (lsFlexLevels)  LRA-OptLive-<MKT>.csv   in: the live option trades (lra.options_live, every 5 s)
 *                        OptionsProfile.status-<MKT>-<spb>-<symbol>.txt   in: the PS on this chart's profile
 *                        LRA-BullOptions-<MKT>-<spb>-<chart>-<date>.csv   out: each candle as it closed (read back after a restart; the scoring)
 *                        BullOptions.status-<MKT>-<spb>-<chart>.txt       out: version, feed, PS, the newest candles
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
#ifndef BOP_DIR
  #define BOP_DIR 1               // +1 puts at PS, -1 calls at CR (BearOptions.cpp)
#endif
#include "BullOptionsLogic.h"
#include "DealerLogic.h"         // the market of a chart's root, is it the same contract
#include "BannerBoard.h"         // a chart's own number for its files
#include "PaneCursor.h"
#include "HostSlot.h"
#ifndef LSPERF_PLUGIN
  #define LSPERF_PLUGIN "BullOptions"
#endif
#include "PerfGuard.h"
#include "SettingsGuard.h"
#include <chrono>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <sys/stat.h>
#include <sys/types.h>

static const char* BOP_VERSION = "1.0.0";
static const int BOP_D = BOP_DIR; static const char* const BOP_FILE = BOP_D > 0 ? "BullOptions" : "BearOptions";
static const int BOP_KEYS = 3000;                 // candles kept with their time (6 days of 3-minute candles)
static const size_t BOP_ROWS = 4000;

static std::string bopFlex()
{
    const char* up = std::getenv("USERPROFILE"); if (!up || !*up) return std::string();
#if defined(_WIN32)
    return std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\";
#else
    return std::string(up) + "/InvestorRT/rtx/lsFlexLevels/";
#endif
}
#if defined(BOP_TEST_CLOCK)
static long long bop_test_ms = 1000000, bop_test_key = 0;             // tests: the two clocks by hand
static long long bopMs() { return bop_test_ms; }
static long long bopNowKey() { return bop_test_key; }
#else
static long long bopMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static long long bopNowKey()
{
    const std::time_t tn = std::time(nullptr); struct tm lt; std::memset(&lt, 0, sizeof lt);
#if defined(_WIN32)
    localtime_s(&lt, &tn);
#else
    localtime_r(&tn, &lt);
#endif
    return rfl::ctKey(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, (long long)lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec);
}
#endif
static bool bopStamp(const std::string& p, long long& mt, long long& sz)
{
#if defined(_WIN32)
    struct _stat64 st; if (_stat64(p.c_str(), &st) != 0) return false;
#else
    struct stat st; if (stat(p.c_str(), &st) != 0) return false;
#endif
    mt = (long long)st.st_mtime; sz = (long long)st.st_size; return true;
}
static bool bopSlurp(const std::string& p, size_t maxB, std::string& out)
{
    std::ifstream f(p.c_str(), std::ios::binary); if (!f) return false;
    f.seekg(0, std::ios::end); const std::streamoff sz = f.tellg(); f.seekg(0, std::ios::beg); if (sz < 0 || (size_t)sz > maxB) return false;
    out.assign((size_t)sz, '\0'); if (sz > 0) { f.read(&out[0], (std::streamsize)out.size()); out.resize((size_t)f.gcount()); } return true;
}
static short bopC(int v) { return (short)(v < -32000 ? -32000 : v > 32000 ? 32000 : v); }

struct BOState {
    std::string mkt, sym, chart; int spb = 0; long long bornMs = 0, bornKey = 0;
    std::vector<RTDATE> raw; std::vector<long long> key; std::vector<double> cl; long off = 0;   // the closed candles (chart index = off + i): IRT time, Central end key, close
    long long formKey = 0; double px = 0; long nBars = 0, nbSeen = 0; RTDATE formRaw = 0;
    rfl::Feed F; bop::Flow W; long long fMt = -1, fSz = -1, fMs = 0; std::string fWhy = "No live options file"; long long loads = 0, parseUs = 0;   // the newest good feed
    int psSt = bop::PS_NOFILE; double ps = std::nan(""); long long psKey = 0, psMs = 0; bool psOld = false;   // the profile's PS, when its file was written (Central)
    double adr = 0; long long adrDay = -1; long adrBars = 0;
    std::map<long long, bop::Row> rows; long long recDay = -1;                                                 // the closed candles by their end key
    bop::Row live, hold; bool liveOk = false, holdOk = false; std::string pend; long long pendDay = 0;
    /* hold = the candle that just closed, until the feed has passed it */ bool waiting = false, behind = false, redone = false; long long calcMs = 0;
    bop::Head head; std::string statusBody; long long statusMs = -1; int drawn = 0;
    int hov = -1; pc::Tracker cur; bop::Axis axis;
};

class LsBullOptions : public cppExtension {
public:
    SS_SAFE_DIALOG(LsBullOptions, BOP_DIR > 0 ? "Bullish Options" : "Bearish Options")
    LsBullOptions() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    virtual int mouse(RTX_EVENT* ev);
    virtual int scale(int iStartBar, int iEndBar, double* dMin, double* dMax);
    HostSlot<BOState> slot_;
    void clear() { try { slot_.release(this); } catch (...) {} }
    void pump();
    bool identify(BOState& S, long long now);
    bool bars(BOState& S);
    void feed(BOState& S, long long now);
    void profile(BOState& S, long long now, long long nk);
    void range(BOState& S, long long nk);
    void record(BOState& S, const bop::Row& r);
    void readBack(BOState& S, long long day);
    void compute(BOState& S, long long now, long long nk);
    void lines(BOState& S, long long nk);
    void status(BOState& S, long long now, long long nk);
    void mouseLeft(BOState& S, bool redraw);
    long long keyOf(RTDATE d);
    static const bop::Row* rowAt(const BOState& S, long long k) { auto it = S.rows.find(k); return it != S.rows.end() ? &it->second : S.holdOk && S.hold.key == k ? &S.hold : nullptr; }
    void flush(BOState& S);
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
int cppExtension::done(void) { static_cast<LsBullOptions*>(this)->clear(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<LsBullOptions*>(this)->clear(); return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); LsBullOptions* me = static_cast<LsBullOptions*>(this); try { me->pump(); } catch (...) {} return RTX_OK; }

long long LsBullOptions::keyOf(RTDATE d)
{
    struct tm t; std::memset(&t, 0, sizeof t); if (!getLocaltime(d, &t) || t.tm_mon < 0 || t.tm_mon > 11 || t.tm_mday < 1 || t.tm_mday > 31) return 0;
    return rfl::ctKey(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, (long long)t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec);
}

bool LsBullOptions::identify(BOState& S, long long now)
{
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); const std::string root = rs ? rs : ""; const char* sy = getSymbol(); const char* cl = getChartLabel(); const int spb = getSecondsPerBar();
    const std::string mkt = dl::marketForRoot(root), sym = sy ? sy : "", chart = cl ? cl : "";
    if (root.empty() || spb <= 0) return false;
    if (mkt != S.mkt || spb != S.spb || sym != S.sym) { const pc::Tracker c = S.cur; S = BOState(); S.cur = c; S.mkt = mkt; S.spb = spb; S.sym = sym; S.chart = chart; S.bornMs = now; S.bornKey = bopNowKey(); }
    else if (chart != S.chart) { flush(S); S.chart = chart; S.recDay = -1; }                          // (review) a new label is a new file name, never a new count: the candles stay
    return true;
}

// the closed candles' times and closes (each once), the forming one's end and the last price
bool LsBullOptions::bars(BOState& S)
{
    const long n = getBarCount(); if (n < 3) return false;
    RTARRAYI dt(barDateTime); RTARRAY cl(barClose); if ((long)dt.count < n || (long)cl.count < n) return false;
    const long closed = n - 1, fed = (long)S.raw.size();
    if (fed > 0) { const long last = S.off + fed - 1; if (last >= closed || (RTDATE)dt[last] != S.raw.back() || (RTDATE)dt[S.off] != S.raw.front()) { S.raw.clear(); S.key.clear(); S.cl.clear(); } }
    if (S.raw.empty()) S.off = std::max(0L, closed - BOP_KEYS);
    for (long i = S.off + (long)S.raw.size(); i < closed; ++i) { S.raw.push_back((RTDATE)dt[i]); S.key.push_back(keyOf((RTDATE)dt[i])); const double c = (double)cl[i]; S.cl.push_back(std::isfinite(c) && c > 0 ? c : S.cl.empty() ? 0.0 : S.cl.back()); }
    if ((int)S.raw.size() > BOP_KEYS + 500) { const long cut = (long)S.raw.size() - BOP_KEYS; S.raw.erase(S.raw.begin(), S.raw.begin() + cut); S.key.erase(S.key.begin(), S.key.begin() + cut); S.cl.erase(S.cl.begin(), S.cl.begin() + cut); S.off += cut; }
    S.formRaw = (RTDATE)dt[closed]; S.formKey = keyOf(S.formRaw); const double p = (double)cl[closed]; S.px = std::isfinite(p) && p > 0 ? p : S.cl.empty() ? 0.0 : S.cl.back(); S.nBars = n; return S.formKey > 0;
}

// the live file, when it changed, at most every 2 s; a half written or missing one leaves the last good one (its own time says how old it is)
void LsBullOptions::feed(BOState& S, long long now)
{
    if (!bop::known(S.mkt)) return;
    if (S.fMs && now - S.fMs < 2000 && now >= S.fMs) return;
    S.fMs = now; const std::string dir = bopFlex(); if (dir.empty()) return;
    const std::string p = dir + "LRA-OptLive-" + S.mkt + ".csv"; long long mt = 0, sz = 0;
    if (!bopStamp(p, mt, sz)) { if (!S.F.ok) S.fWhy = "No live options file"; return; }
    if (mt == S.fMt && sz == S.fSz) return;
    std::string t; if (!bopSlurp(p, rfl::MAX_FILE, t)) { if (!S.F.ok) S.fWhy = "The live options file cannot be read"; return; }
    const auto a = std::chrono::steady_clock::now(); rfl::Feed F = rfl::parse(t);
    if (!F.ok) { if (!S.F.ok) S.fWhy = F.why; return; }                                          // tried again in 2 s
    if (F.mkt != S.mkt) { S.fWhy = "The live options file is another market's"; return; }
    bop::Flow W = bop::flowOf(t, F, S.mkt); if (!W.ok) { if (!S.F.ok) S.fWhy = W.why; return; }
    S.parseUs = (long long)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - a).count();
    S.fMt = mt; S.fSz = sz; std::swap(S.F, F); std::swap(S.W, W); std::vector<rfl::Minute>().swap(S.F.m); S.fWhy.clear(); ++S.loads;
}

// the PS on this chart's Options Profile, from its status file (written every 30 s at most); a file older than 10 minutes of candles says nothing any more
void LsBullOptions::profile(BOState& S, long long now, long long nk)
{
    if (!bop::known(S.mkt)) return;
    if (!S.psMs || now - S.psMs >= 2000 || now < S.psMs) {
        S.psMs = now; const std::string dir = bopFlex(); std::string sy = S.sym, t; for (char& ch : sy) if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))) ch = '_';
        const std::string p = dir + "OptionsProfile.status-" + S.mkt + "-" + std::to_string(S.spb) + "-" + sy + ".txt"; long long mt = 0, sz = 0; double k = std::nan("");
        if (dir.empty() || !bopStamp(p, mt, sz)) { S.psSt = bop::PS_NOFILE; S.ps = std::nan(""); S.psKey = 0; }
        else if (bopSlurp(p, 256u << 10, t)) { const int st = bop::parsePs(t, k, BOP_D); if (st != bop::PS_NOFILE) { S.psSt = st; S.ps = k; S.psKey = nk - ((long long)std::time(nullptr) - mt); } }   // a half written file: the last good one stays
    }
    const long long last = S.key.empty() ? 0 : S.key.back(); S.psOld = S.psSt != bop::PS_NOFILE && last - S.psKey > 600;
}

// a normal day's range from this chart's own candles, once a day (as the Options Profile)
void LsBullOptions::range(BOState& S, long long nk)
{
    const long long today = (nk + 25200) / 86400; if (S.adrDay == today && !(S.adr <= 0 && S.nBars > S.adrBars + 200)) return;
    S.adrDay = today; S.adrBars = S.nBars; std::vector<rfl::DayRange> D; const long n = S.nBars; RTARRAY hi(barHigh), lo(barLow); RTARRAYI dt(barDateTime);
    if ((long)hi.count >= n && (long)lo.count >= n && (long)dt.count >= n) for (long i = std::max(0L, n - 12000); i < n; ++i) { rfl::addBar(D, keyOf((RTDATE)dt[i]), (double)hi[i], (double)lo[i]); if (D.size() > 60) D.erase(D.begin()); }
    S.adr = rfl::normalRange(D, today, S.spb);
}

static std::string bopTag(const BOState& S) { char b[96]; std::snprintf(b, sizeof b, "%s-%d-%08x", S.mkt.c_str(), S.spb, bb::chartHash(S.sym + "|" + S.chart)); return b; }
static std::string bopRecPath(const BOState& S, long long day) { return bopFlex() + "LRA-" + BOP_FILE + "-" + bopTag(S) + "-" + rfl::dayText(day) + ".csv"; }
void LsBullOptions::record(BOState& S, const bop::Row& r)
{
    const long long day = rfl::sessionDay(r.key); if (day != S.pendDay) flush(S); S.pendDay = day; S.pend += bop::rowText(r) + "\n";
}
void LsBullOptions::flush(BOState& S)                                                                  // one file opened per pass
{
    if (S.pend.empty()) return;
    if (!bopFlex().empty()) { std::ofstream f(bopRecPath(S, S.pendDay).c_str(), std::ios::app | std::ios::binary); if (f) f << S.pend; }
    S.pend.clear();
}
void LsBullOptions::readBack(BOState& S, long long day)
{
    std::string t; if (bopFlex().empty() || !bopSlurp(bopRecPath(S, day), 4u << 20, t) || t.empty()) return;
    if (t.back() != '\n') { std::ofstream f(bopRecPath(S, day).c_str(), std::ios::app | std::ios::binary); if (f) f << "\n"; }   // (review) a half written last line: the next one starts on its own
    std::map<long long, bop::Row> R; size_t i = 0; while (i < t.size()) { size_t j = t.find('\n', i); if (j == std::string::npos) break;
        size_t z = j; if (z > i && t[z - 1] == '\r') --z;
        bop::Row r; if (bop::rowParse(t.substr(i, z - i), r) && rfl::sessionDay(r.key) == day) R[r.key] = r;             // the newest line of a candle counts
        i = j + 1; }
    S.rows.insert(R.begin(), R.end());                                                                   // what is on the chart stays
}

// each closed candle once the feed has passed it, then the forming one
void LsBullOptions::compute(BOState& S, long long now, long long nk)
{
    const long long day = rfl::sessionDay(nk + 1);
    if (S.recDay < 0) for (long long d = day - 3; d <= day; ++d) readBack(S, d);
    if (S.liveOk && !S.key.empty() && S.live.key == S.key.back()) { S.hold = S.live; S.holdOk = true; }                                                 // (review) the bar of a candle that closes stays until it is decided
    S.recDay = day; S.liveOk = S.waiting = S.behind = false;
    if (!bop::known(S.mkt) || S.spb % 60 != 0 || !S.F.ok || !dl::sameContract(S.sym, S.F.und)) return;
    const bool psOk = S.psSt == bop::PS_OK && !S.psOld; const double ps = psOk ? S.ps : std::nan("");
    const bool lvOk = psOk && bop::winOf(S.F.k, ps).ok;                                                  // (review) a level outside the strike list gives no count: never a reason to redo
    // after a start the profile needs a moment to write its PS: the past candles wait for it, 90 s at most
    if (!psOk && now - S.bornMs < (S.psSt == bop::PS_NONE && !S.psOld ? 40000 : 90000) && now >= S.bornMs) { S.waiting = true; return; }
    int made = 0; for (size_t i = 0; i < S.key.size(); ++i) { const long long k = S.key[i]; if (k - S.spb < S.F.start || !(S.cl[i] > 0) || (i > 0 && S.key[i - 1] >= k)) continue;
        if (S.F.seen < k + (S.F.state == "closed" ? 0 : 5)) break;                                          // the feed is not there yet
        auto it = S.rows.find(k); if (it != S.rows.end() && !(lvOk && it->second.late && !std::isfinite(it->second.ps) && !S.redone)) continue;
        if (made >= 40) { S.behind = true; break; }                                                       // the rest on the next pass
        ++made; bop::Row r = bop::candle(S.W, S.F.k, S.F.start, k - S.spb, k, S.cl[i], ps, S.adr, BOP_D); r.late = k <= S.bornKey || S.F.seen - k > 600; r.avg = bop::averageOf(S.rows, k, S.F.start, S.spb); S.rows[k] = r; record(S, r); }
    flush(S); if (lvOk && !S.behind) S.redone = true;
    if (S.holdOk && (S.key.empty() || S.hold.key != S.key.back() || S.rows.count(S.hold.key))) S.holdOk = false;
    if (S.formKey > 0 && S.px > 0 && rfl::fresh(S.F, nk) && S.formKey - S.spb < S.F.seen && !S.behind) { S.live = bop::candle(S.W, S.F.k, S.F.start, S.formKey - S.spb, S.formKey, S.px, ps, S.adr, BOP_D); S.live.avg = bop::averageOf(S.rows, S.formKey, S.F.start, S.spb); S.liveOk = true; }
    while (S.rows.size() > BOP_ROWS) S.rows.erase(S.rows.begin());
}

// what is wrong, and the candle under the mouse
void LsBullOptions::lines(BOState& S, long long nk)
{
    const char* const LV = bop::nameOf(BOP_D); std::string n; const bool mine = S.F.ok && dl::sameContract(S.sym, S.F.und);
    if (!bop::known(S.mkt)) n = "ES, NQ, gold and crude only"; else if (S.spb % 60 != 0) n = "Needs candles of whole minutes"; else if (!S.F.ok) n = S.fWhy; else if (!mine) n = "The live options are on " + S.F.und + ", this chart is not";
    else if (!rfl::fresh(S.F, nk)) n = "Options feed stopped at " + rfl::clock12(S.F.seen); else if (S.waiting) n = std::string("Waiting for ") + LV; else if (S.psSt == bop::PS_NOFILE) n = std::string("No ") + LV + ": add the Options Profile";
    else if (S.psOld) n = "Options Profile stopped at " + rfl::clock12(S.psKey); else if (S.psSt == bop::PS_NONE) n = std::string("No ") + LV + " now"; else if (!bop::winOf(S.F.k, S.ps).ok) n = LV + (" " + rfl::kText(S.ps)) + ": no options listed there";
    S.head.note = n; S.head.dir = BOP_D; S.head.hover.clear();
    if (S.hov >= 0 && S.hov < S.nBars - 1) { const long i = S.hov - S.off; if (i >= 0 && i < (long)S.key.size()) { const bop::Row* r = rowAt(S, S.key[(size_t)i]); S.head.hover = r ? bop::hoverText(*r, BOP_D) : rfl::clock12(S.key[(size_t)i]) + "  No option trades here"; } }
    else if (S.hov >= 0 && S.liveOk) S.head.hover = bop::hoverText(S.live, BOP_D);
}

void LsBullOptions::status(BOState& S, long long now, long long nk)
{
    if (S.statusMs >= 0 && now - S.statusMs < 10000 && now >= S.statusMs) return;
    S.statusMs = now; const std::string dir = bopFlex(); if (dir.empty() || S.mkt.empty()) return;
    std::string b = std::string("VERSION,") + (BOP_D > 0 ? "Bullish Options " : "Bearish Options ") + BOP_VERSION + ",logic " + bop::VERSION + "\nCHART," + S.mkt + "," + S.sym + "," + std::to_string(S.spb) + " s,candles " + std::to_string(S.nBars) + "\n";
    char c[700]; std::snprintf(c, sizeof c, "FEED,%s,%s,contract %s,seen %s,fresh %d,minutes %d%s,strikes %d,loads %lld,parse %lld us\n%s,%s,%s,from %s,old %d\nRANGE,%.4g\n", S.F.ok ? "ok" : S.fWhy.c_str(), S.F.state.c_str(), S.F.und.c_str(), S.F.seen > 0 ? rfl::clock12(S.F.seen).c_str() : "-", rfl::fresh(S.F, nk) ? 1 : 0,
        (int)S.W.m.size(), S.W.own ? "" : " (old recorder)", (int)S.F.k.size(), S.loads, S.parseUs, bop::nameOf(BOP_D), S.psSt == bop::PS_OK ? "ok" : S.psSt == bop::PS_NONE ? "none" : "no file", std::isfinite(S.ps) ? rfl::kText(S.ps).c_str() : "-", S.psKey > 0 ? rfl::clock12(S.psKey).c_str() : "-", S.psOld ? 1 : 0, S.adr); b += c;
    b += "NOTE," + (S.head.note.empty() ? std::string("-") : S.head.note) + "\nROWS," + std::to_string(S.rows.size()) + ",drawn " + std::to_string(S.drawn) + ",slots made " + std::to_string(hostSlotMade()) + "\n";
    int k = 0; for (auto it = S.rows.rbegin(); it != S.rows.rend() && k < 12; ++it, ++k) b += rfl::clock12(it->first) + "," + bop::rowText(it->second) + "\n";
    if (b == S.statusBody) return;
    const std::string p = dir + BOP_FILE + ".status-" + bopTag(S) + ".txt", tmp = p + ".tmp"; { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (!f) return; f << b; f.flush(); if (!f.good()) { f.close(); std::remove(tmp.c_str()); return; } }
#if defined(_WIN32)
    if (!::MoveFileExA(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING)) { std::remove(tmp.c_str()); return; }
#else
    if (std::rename(tmp.c_str(), p.c_str()) != 0) { std::remove(tmp.c_str()); return; }
#endif
    S.statusBody = b;
}

void LsBullOptions::pump()
{
    BOState* S = slot_.get(this, true); if (!S) return; const long long now = bopMs(), nk = bopNowKey();
    if (!identify(*S, now)) return;
    mouseLeft(*S, true);
    const long nb = getBarCount(); const bool newBar = nb != S->nbSeen; if (newBar) S->nbSeen = nb;
    if (!newBar && !S->behind && S->calcMs && now - S->calcMs < 500 && now >= S->calcMs) return;  // twice a second is enough
    S->calcMs = now; if (!bars(*S)) return;
    feed(*S, now); profile(*S, now, nk); range(*S, nk); compute(*S, now, nk); lines(*S, nk); status(*S, now, nk);
}

int LsBullOptions::scale(int i0, int i1, double* dMin, double* dMax)
{
    bop::Axis a; BOState* S = slot_.get(this, false); if (S) a = S->axis;
    if (S && a.fh > 0 && i1 >= i0) { double mx = 0; const long n = (long)S->key.size();                 // (review) the bars about to be drawn, not the last draw's
        for (long i = std::max(0L, (long)i0 - S->off); i < n && i + S->off <= i1; ++i) if (const bop::Row* r = rowAt(*S, S->key[(size_t)i])) mx = std::max(mx, r->bull());
        if (S->liveOk && i1 >= S->nBars - 1) mx = std::max(mx, S->live.bull()); mx = std::max(mx, 1.0); a.lo = a.fl * mx; a.hi = a.fh * mx; }
    if (dMin) *dMin = a.lo; if (dMax) *dMax = a.hi; return RTX_OK;
}

#if defined(_WIN32)
#if defined(_MSC_VER)
#pragma comment(lib, "user32.lib")
#endif
static void* bopWindow(int sx, int sy) { POINT p; p.x = sx; p.y = sy; return (void*)WindowFromPoint(p); }
#elif defined(PC_TEST_CURSOR)
static void* bopWindow(int, int) { return (void*)&pc::test_ok; }
#else
static void* bopWindow(int, int) { return nullptr; }
#endif
int LsBullOptions::mouse(RTX_EVENT* ev)
{
    if (!ev || (ev->type != E_MOUSE_MOVE && ev->type != E_MOUSE_HOVER)) return RTX_FAIL;
    BOState* S = slot_.get(this, false); if (!S || S->nBars <= 0) return RTX_FAIL;
    try { int sx = 0, sy = 0; const bool ok = pc::cursorPos(sx, sy); S->cur.onEvent(ok ? bopWindow(sx, sy) : nullptr, ok, sx, sy, (int)ev->v.mouse.h, (int)ev->v.mouse.v);
        const long b = (long)ev->v.mouse.bar; const int h = ok && b >= 0 && b < S->nBars && S->cur.eventInside((int)ev->v.mouse.h, (int)ev->v.mouse.v) ? (int)b : -1;
        if (h != S->hov) { S->hov = h; lines(*S, bopNowKey()); invalidateChart(false); } } catch (...) {}
    return RTX_FAIL;                                                                               // never swallowed
}
void LsBullOptions::mouseLeft(BOState& S, bool redraw)
{
    if (S.hov < 0) return;
    int sx = 0, sy = 0; const bool ok = pc::cursorPos(sx, sy); if (S.cur.inside(ok ? bopWindow(sx, sy) : nullptr, ok, sx, sy)) return;
    S.hov = -1; lines(S, bopNowKey()); if (redraw) invalidateChart(false);
}

int LsBullOptions::draw(void)
{
    LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    BOState* S = slot_.get(this, false); if (!S || S->nBars < 3) return RTX_OK;                    // draw never reads candles or files
    try {
        RCT pane; pane.getPaneRect(false); const int n = (int)S->nBars; int vs = 0, ve = n - 1; if (getVisibleBars(&vs, &ve) != RTX_OK) { vs = 0; ve = n - 1; }
        S->cur.pane.l = pane.left; S->cur.pane.t = pane.top; S->cur.pane.r = pane.right; S->cur.pane.b = pane.bottom; mouseLeft(*S, false);
        FONT fp; fp.id = HELVETICA; fp.size = 10; fp.style = PLAIN; FONT fb; fb.id = HELVETICA; fb.size = 10; fb.style = BOLD; int font = -1;
        bop::View v; v.l = pane.left; v.t = pane.top; v.r = pane.right; v.b = pane.bottom; v.bw = std::max(1, (int)getPixelsPerBar());
        v.X = [](int i) { PNT p; p.set(i, 0.0f, kBarCenter); return (double)p.h; };
        std::map<std::string, int> wid[2]; v.W = [&](const std::string& s, bool b) { auto it = wid[b].find(s); if (it != wid[b].end()) return it->second; if (font != (b ? 1 : 0)) { setFont(b ? fb : fp); font = b ? 1 : 0; } const int w = (int)getTextWidth(s.c_str(), -1); wid[b][s] = w; return w; };
        std::vector<bop::Bar> B; for (long i = std::max<long>(vs - S->off, 0); i < (long)S->key.size() && i + S->off <= ve; ++i) { const bop::Row* r = rowAt(*S, S->key[(size_t)i]); if (!r) continue; bop::Bar b; b.i = (int)(i + S->off); b.r = *r; B.push_back(b); }
        if (S->liveOk && ve >= n - 1) { bop::Bar b; b.i = n - 1; b.r = S->live; B.push_back(b); }
        const std::vector<bop::Prim> P = bop::layout(B, S->head, S->mkt, v, &S->axis); S->drawn = (int)P.size();
        for (const bop::Prim& p : P) {
            if (p.fill) { RCT r; r.set(bopC(p.x0), bopC(p.y0), bopC(p.x1 + 1), bopC(p.y1 + 1)); r.draw(0, (COLOR)p.col, (COLOR)p.col, DRAW_OPAQUE, PAT_SOLID); }
            else { if (font != (p.bold ? 1 : 0)) { setFont(p.bold ? fb : fp); font = p.bold ? 1 : 0; } setTextColor((COLOR)p.col); RCT r; r.set(bopC(p.x0), bopC(p.y0), bopC(p.x1 + 2), bopC(p.y1)); r.drawText(p.text.c_str(), false, false); }
        }
    } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void)
{
    LsBullOptions* p = new LsBullOptions();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | NO_UI | TRACK_MOUSE);   // its own pane, draws itself, no settings
    if (BOP_D < 0) p->setDescription("LRA Bearish Options v1.0.0 - the bearish option contracts of each candle as volume bars: calls sold at CR (dark), calls unwound under price (red), puts bought (light), against the average bar. ES, NQ, gold and crude; CR comes from the Options Profile on this chart. No settings.");
    else p->setDescription("LRA Bullish Options v1.0.0 - the bullish option contracts of each candle as volume bars: puts sold at PS (dark), puts unwound over price (green), calls bought (light), against the average bar. ES, NQ, gold and crude; PS comes from the Options Profile on this chart. No settings.");
    p->setVersion("1.0.0");   // = BOP_VERSION (gex-build reads this literal)
    return p;
}
