/********************************************************************************
 *  Reinforce.cpp  --  Investor/RT RTX extension  lsReinforce  "Reinforcement"  1.0.2  (2026-12-23)
 *
 *  Rassul 2026-12-23 07:05 CT "I am more interested in the correct identifidcaiton of put writing call writing, and perhaps some type of indicator
 *  showing bullish reinforcement", 07:07 "yes" to the mockup (reinforcement-mockup.html), 07:13 "try databento  also test gc".
 *  Its own pane under the ES / NQ / GC price chart. For Price Wave's newest wave (LRA_PBX_, as the Options Profile), candle by candle since its extreme:
 *    upper row  the options at the pullback's strongest strike (puts at put support in an up wave, calls at call resistance in a down wave): how many
 *               times more were SOLD than BOUGHT since the high / low, or the other way round. Green = bullish side, red = bearish side, gray = even
 *    lower row  the same for the other side's options (calls above price / puts below it)
 *    the line on top  one sentence for the newest candle, or for the candle under the mouse (then with its time); after it MenthorQ's Prism (SPX / NDX)
 *  Rules, numbers and what was measured: ReinforceLogic.h. No settings.
 *  FILES (lsFlexLevels)  LRA-OptLive-<MKT>.csv   in: the live option trades (lra.options_live 1.1.0, every 5 s)
 *                        LRA-Reinforce-<MKT>-<spb>-<chart>-<date>.csv   out: each candle as it closed (only a newer wave takes a candle over; read back after a restart; the scoring)
 *                        Reinforce.status-<MKT>-<spb>-<chart>.txt       out: version, feed, wave, the newest read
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
#include "ReinforceLogic.h"
#include "DealerLogic.h"         // the market of a chart's root, is it the same contract
#include "BannerBoard.h"         // Price Wave's wave, the exchange with the Options Profile
#include "PaneCursor.h"
#include "HostSlot.h"
#ifndef LSPERF_PLUGIN
  #define LSPERF_PLUGIN "Reinforce"
#endif
#include "PerfGuard.h"
#include "SettingsGuard.h"
#include <chrono>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <set>
#include <tuple>
#include <sys/stat.h>
#include <sys/types.h>

static const char* RFL_VERSION = "1.0.2";
static const int RFL_KEYS = 3000;                 // candles kept with their time (6 days of 3-minute candles)
static const size_t RFL_ROWS = 4000;

static std::string rflFlex()
{
    const char* up = std::getenv("USERPROFILE"); if (!up || !*up) return std::string();
#if defined(_WIN32)
    return std::string(up) + "\\InvestorRT\\rtx\\lsFlexLevels\\";
#else
    return std::string(up) + "/InvestorRT/rtx/lsFlexLevels/";
#endif
}
#if defined(RFL_TEST_CLOCK)
static long long rfl_test_ms = 1000000, rfl_test_key = 0;             // tests: the two clocks by hand
static long long rflMs() { return rfl_test_ms; }
static long long rflNowKey() { return rfl_test_key; }
#else
static long long rflMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static long long rflNowKey()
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
static bool rflStamp(const std::string& p, long long& mt, long long& sz)
{
#if defined(_WIN32)
    struct _stat64 st; if (_stat64(p.c_str(), &st) != 0) return false;
#else
    struct stat st; if (stat(p.c_str(), &st) != 0) return false;
#endif
    mt = (long long)st.st_mtime; sz = (long long)st.st_size; return true;
}
static bool rflSlurp(const std::string& p, size_t maxB, std::string& out)
{
    std::ifstream f(p.c_str(), std::ios::binary); if (!f) return false;
    f.seekg(0, std::ios::end); const std::streamoff sz = f.tellg(); f.seekg(0, std::ios::beg); if (sz < 0 || (size_t)sz > maxB) return false;
    out.assign((size_t)sz, '\0'); if (sz > 0) { f.read(&out[0], (std::streamsize)out.size()); out.resize((size_t)f.gcount()); } return true;
}
static short rflC(int v) { return (short)(v < -32000 ? -32000 : v > 32000 ? 32000 : v); }

struct RFState {
    std::string mkt, sym, chart; int spb = 0;
    std::vector<RTDATE> raw; std::vector<long long> key; std::vector<double> cl; long off = 0;   // the closed candles (chart index = off + i): IRT time, Central end key, close
    long long formKey = 0; double px = 0; long nBars = 0, nbSeen = 0; long long nbChgMs = 0;
    rfl::Wave W; std::string wsrc; RTDATE formRaw = 0; int atExt = 0;                                         // Price Wave's newest wave
    rfl::Feed F; long long fMt = -1, fSz = -1, fMs = 0, seenMax = 0; std::string fWhy = "No live options file"; long long loads = 0, parseUs = 0;   // the newest good feed
    double adr = 0; long long adrDay = -1; long adrBars = 0;
    std::map<long long, rfl::Row> rows; long long recDay = -1; std::set<std::tuple<long long, long long, int> > written; long long ownExt = 0; int ownDir = 0;                                    // the closed candles' rows by their end key
    rfl::Row live; bool liveOk = false; std::string why = "starting"; long long calcMs = 0;
    rfl::Line head, extra; bool hover = false; rfl::Row headRow; bool headHas = false;
    std::string statusBody; long long statusMs = -1; int drawn = 0; long long pubMs = 0;
    int hov = -1; pc::Tracker cur; rfl::Axis axis;
};

class LsReinforce : public cppExtension {
public:
    SS_SAFE_DIALOG(LsReinforce, "Reinforcement")
    LsReinforce() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    virtual int mouse(RTX_EVENT* ev);
    virtual int scale(int iStartBar, int iEndBar, double* dMin, double* dMax);
    HostSlot<RFState> slot_;
    void clear();
    void pump();
    bool identify(RFState& S, long long now);
    bool bars(RFState& S);
    void wave(RFState& S, long long now);
    void feed(RFState& S, long long now);
    void range(RFState& S, long long nk);
    void record(RFState& S, const rfl::Row& r);
    void readBack(RFState& S, long long day);
    void compute(RFState& S, long long nk, bool newBar);
    void lines(RFState& S, long long now, long long nk);
    void status(RFState& S, long long now, long long nk);
    void mouseLeft(RFState& S, bool redraw);
    long long keyOf(RTDATE d);
    static void dropKeys(RFState& S) { if (!S.sym.empty()) bb::bbSet(bb::key("LRA_RFL_", S.sym, S.spb, S.chart), std::string()); }
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
int cppExtension::done(void) { static_cast<LsReinforce*>(this)->clear(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<LsReinforce*>(this)->clear(); return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); LsReinforce* me = static_cast<LsReinforce*>(this); try { me->pump(); } catch (...) {} return RTX_OK; }

void LsReinforce::clear() { try { RFState* S = slot_.get(this, false); if (S) dropKeys(*S); } catch (...) {} slot_.release(this); }

long long LsReinforce::keyOf(RTDATE d)
{
    struct tm t; std::memset(&t, 0, sizeof t); if (!getLocaltime(d, &t) || t.tm_mon < 0 || t.tm_mon > 11 || t.tm_mday < 1 || t.tm_mday > 31) return 0;
    return rfl::ctKey(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, (long long)t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec);
}

bool LsReinforce::identify(RFState& S, long long now)
{
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); const std::string root = rs ? rs : ""; const char* sy = getSymbol(); const char* cl = getChartLabel(); const int spb = getSecondsPerBar();
    const std::string mkt = dl::marketForRoot(root), sym = sy ? sy : "", chart = cl ? cl : "";
    if (root.empty() || spb <= 0) return false;
    if (mkt != S.mkt || spb != S.spb || sym != S.sym) { dropKeys(S); const pc::Tracker c = S.cur; S = RFState(); S.cur = c; S.mkt = mkt; S.spb = spb; S.sym = sym; S.chart = chart; S.nbChgMs = now; }
    else if (chart != S.chart) { dropKeys(S); S.chart = chart; }
    return true;
}

// the closed candles' times and closes (each once), the forming one's end and the last price
bool LsReinforce::bars(RFState& S)
{
    const long n = getBarCount(); if (n < 3) return false;
    RTARRAYI dt(barDateTime); RTARRAY cl(barClose); if ((long)dt.count < n || (long)cl.count < n) return false;
    const long closed = n - 1, fed = (long)S.raw.size();
    if (fed > 0) { const long last = S.off + fed - 1; if (last >= closed || (RTDATE)dt[last] != S.raw.back() || (RTDATE)dt[S.off] != S.raw.front()) { S.raw.clear(); S.key.clear(); S.cl.clear(); } }
    if (S.raw.empty()) S.off = std::max(0L, closed - RFL_KEYS);
    for (long i = S.off + (long)S.raw.size(); i < closed; ++i) { S.raw.push_back((RTDATE)dt[i]); S.key.push_back(keyOf((RTDATE)dt[i])); const double c = (double)cl[i]; S.cl.push_back(std::isfinite(c) && c > 0 ? c : S.cl.empty() ? 0.0 : S.cl.back()); }
    if ((int)S.raw.size() > RFL_KEYS + 500) { const long cut = (long)S.raw.size() - RFL_KEYS; S.raw.erase(S.raw.begin(), S.raw.begin() + cut); S.key.erase(S.key.begin(), S.key.begin() + cut); S.cl.erase(S.cl.begin(), S.cl.begin() + cut); S.off += cut; }
    S.formRaw = (RTDATE)dt[closed]; S.formKey = keyOf(S.formRaw); const double p = (double)cl[closed]; S.px = std::isfinite(p) && p > 0 ? p : S.cl.empty() ? 0.0 : S.cl.back(); S.nBars = n; return S.formKey > 0;
}

// Price Wave's newest wave (the same rule as the Options Profile's readCtx): "<ms>|dir,origin,extreme,extreme candle's time,.."
void LsReinforce::wave(RFState& S, long long now)
{
    S.W = rfl::Wave(); S.wsrc.clear(); S.atExt = 0; std::string v; const char* src = "LRA_PBX_";
    if (S.sym.empty()) return;
    if (!bb::bbGet(bb::key("LRA_PBX_", S.sym, S.spb, S.chart), v) || v.empty()) { src = "LRA_PBA_"; if (!bb::bbGet(bb::key("LRA_PBA_", S.sym, S.spb, S.chart), v)) return; }
    const size_t b = v.find('|'); long long st = -1; if (v.size() >= 400 || b == std::string::npos || !bb::num(v.substr(0, b), st) || now < st) return;
    if (!(now - st <= bb::FRESH_MS || (st >= S.nbChgMs - 5000 && now - st <= 24LL * 3600 * 1000))) return;   // fresh, or no new candle since
    const std::vector<std::string> f = bb::split(v.substr(b + 1), ',', 8); long long d = 0, xt = 0; double org = 0, ext = 0;
    if (f.size() < 4 || !bb::num(f[0], d) || (d != 1 && d != -1) || !bb::num(f[3], xt) || xt <= 0 || !rfl::toNum(f[1], org) || !rfl::toNum(f[2], ext)) return;
    rfl::Wave W; W.dir = (int)d; W.org = org; W.ext = ext;
    if ((long long)S.formRaw == xt) { S.atExt = (int)d; return; }
    for (size_t i = S.raw.size(); i-- > 0;) if ((long long)S.raw[i] == xt) { W.tExt = S.key[i]; break; }   // a wave whose extreme is the forming candle has nothing after it yet
    if (rfl::okWave(W)) { S.W = W; S.wsrc = std::string(src) + (d > 0 ? " up " : " down ") + f[1] + " -> " + f[2]; }
}

// the live file, when it changed, at most every 2 s; a half written or missing one leaves the last good one (its own time says how old it is)
void LsReinforce::feed(RFState& S, long long now)
{
    if (!rfl::known(S.mkt)) { S.fWhy = "ES, NQ and GC only"; return; }
    if (S.fMs && now - S.fMs < 2000 && now >= S.fMs) return;
    S.fMs = now; const std::string dir = rflFlex(); if (dir.empty()) return;
    const std::string p = dir + "LRA-OptLive-" + S.mkt + ".csv"; long long mt = 0, sz = 0;
    if (!rflStamp(p, mt, sz)) { if (!S.F.ok) S.fWhy = "No live options file"; return; }
    if (mt == S.fMt && sz == S.fSz) return;
    std::string t; if (!rflSlurp(p, rfl::MAX_FILE, t)) { if (!S.F.ok) S.fWhy = "The live options file cannot be read"; return; }
    const auto a = std::chrono::steady_clock::now(); rfl::Feed F = rfl::parse(t);
    if (!F.ok) { if (!S.F.ok) S.fWhy = F.why; return; }                                          // tried again in 2 s
    if (F.mkt != S.mkt) { S.fWhy = "The live options file is another market's"; return; }
    S.parseUs = (long long)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - a).count();
    S.fMt = mt; S.fSz = sz; std::swap(S.F, F); S.fWhy.clear(); ++S.loads;
}

// a normal day's range from this chart's own candles, once a day (as the Options Profile)
void LsReinforce::range(RFState& S, long long nk)
{
    const long long today = (nk + 25200) / 86400; if (S.adrDay == today && !(S.adr <= 0 && S.nBars > S.adrBars + 200)) return;
    S.adrDay = today; S.adrBars = S.nBars; std::vector<rfl::DayRange> D; const long n = S.nBars; RTARRAY hi(barHigh), lo(barLow); RTARRAYI dt(barDateTime);
    if ((long)hi.count >= n && (long)lo.count >= n && (long)dt.count >= n) for (long i = std::max(0L, n - 12000); i < n; ++i) { rfl::addBar(D, keyOf((RTDATE)dt[i]), (double)hi[i], (double)lo[i]); if (D.size() > 60) D.erase(D.begin()); }
    S.adr = rfl::normalRange(D, today, S.spb);
}

// (review) one file per chart: two charts of a market can have different waves
static std::string rflTag(const RFState& S) { char b[96]; std::snprintf(b, sizeof b, "%s-%d-%08x", S.mkt.c_str(), S.spb, bb::chartHash(S.sym + "|" + S.chart)); return b; }
static std::string rflRecPath(const RFState& S, long long day) { return rflFlex() + "LRA-Reinforce-" + rflTag(S) + "-" + rfl::dayText(day) + ".csv"; }
void LsReinforce::record(RFState& S, const rfl::Row& r)
{
    if (rflFlex().empty() || !S.written.insert(std::make_tuple(r.key, r.tExt, r.dir)).second) return;          // each candle once per wave
    std::ofstream f(rflRecPath(S, rfl::sessionDay(r.key)).c_str(), std::ios::app | std::ios::binary); if (f) f << rfl::rowText(r) << "\n";
}
void LsReinforce::readBack(RFState& S, long long day)
{
    std::string t; if (rflFlex().empty() || !rflSlurp(rflRecPath(S, day), 4u << 20, t)) return;
    size_t i = 0; while (i < t.size()) { size_t j = t.find('\n', i); if (j == std::string::npos) break;             // a half written last line is left out
        size_t z = j; if (z > i && t[z - 1] == '\r') --z;
        rfl::Row r; if (rfl::rowParse(t.substr(i, z - i), r) && rfl::sessionDay(r.key) == day) { S.rows[r.key] = r; S.written.insert(std::make_tuple(r.key, r.tExt, r.dir)); }
        i = j + 1; }
}

// each closed candle after the extreme once the feed has passed it, then the forming one
void LsReinforce::compute(RFState& S, long long nk, bool newBar)
{
    const long long day = rfl::sessionDay(nk + 1);
    if (S.recDay != day) { const bool first = S.recDay < 0; S.recDay = day; if (!first) S.written.clear(); if (first) { for (long long d = day - 3; d <= day; ++d) readBack(S, d); } while (S.rows.size() > RFL_ROWS) S.rows.erase(S.rows.begin()); }
    S.liveOk = false;
    if (!rfl::known(S.mkt)) { S.why = "ES, NQ and GC only"; return; }
    if (S.atExt) { S.why = S.atExt > 0 ? "At the high: no pullback yet" : "At the low: no bounce yet"; return; }
    if (S.W.dir == 0) { S.why = "no Price Wave wave"; return; }
    if (!S.F.ok) { S.why = S.fWhy; return; }
    if (!dl::sameContract(S.sym, S.F.und)) { S.why = "The live options are on " + S.F.und + ", this chart is not"; return; }
    if (newBar || !S.ownExt) { S.ownExt = S.W.tExt; S.ownDir = S.W.dir; }                                            // (review) only the wave of the last candle close takes closed candles over: Price Wave can go back and forth inside a candle
    const bool own = S.ownExt == S.W.tExt && S.ownDir == S.W.dir;
    size_t i = S.key.size(); while (i > 0 && S.key[i - 1] > S.W.tExt) --i;                                          // the first candle after the extreme
    double wk = std::nan(""); int ws = 0, wa = 0, made = 0; bool gap = false; S.why.clear();
    for (; i < S.key.size(); ++i) { const long long k = S.key[i]; auto it = S.rows.find(k);
        if (it != S.rows.end() && it->second.tExt == S.W.tExt && it->second.dir == S.W.dir) { wk = it->second.k; ws = it->second.side; wa = it->second.aSide; continue; }
        if (it != S.rows.end() && !own) continue;
        if (S.F.seen < k + (S.F.state == "closed" ? 0 : 5) || made >= 25) { gap = true; break; }                                                   // the feed is not there yet / the rest on the next pass
        const rfl::Read R = rfl::at(S.F, S.W, k, S.cl[i], S.adr, wk, ws, wa); ++made; if (!R.ok) { S.why = R.why; gap = true; break; }
        const rfl::Row r = rfl::rowOf(R, S.W, k); S.rows[k] = r; record(S, r); wk = r.k; ws = r.side; wa = r.aSide; }
    if (gap && S.why.empty()) S.why = "catching up";
    if (S.formKey > S.W.tExt && S.px > 0 && rfl::fresh(S.F, nk)) {                                                 // (review) a dead feed has no "now"
        const rfl::Read R = rfl::at(S.F, S.W, S.formKey, S.px, S.adr, wk, ws, wa); if (R.ok) { S.live = rfl::rowOf(R, S.W, S.formKey); S.liveOk = true; } else if (S.why.empty()) S.why = R.why; }
    while (S.rows.size() > RFL_ROWS) S.rows.erase(S.rows.begin());
}

// the line on top + the second opinion; what the Options Profile shows
void LsReinforce::lines(RFState& S, long long now, long long nk)
{
    const rfl::Row* r = nullptr; S.hover = false;
    if (S.hov >= 0 && S.hov < S.nBars - 1) { S.hover = true; const long i = S.hov - S.off; if (i >= 0 && i < (long)S.key.size()) { auto it = S.rows.find(S.key[(size_t)i]); if (it != S.rows.end()) r = &it->second; } }
    else if (S.liveOk) r = &S.live;
    S.headHas = r != nullptr; if (r) S.headRow = *r;
    const bool live = rfl::fresh(S.F, nk); S.extra = rfl::Line(); rfl::Line L;
    if (S.hover) { const long i = S.hov - S.off; const std::string at = i >= 0 && i < (long)S.key.size() ? rfl::clock12(S.key[(size_t)i]) + "  " : std::string(); if (r) { L = rfl::headline(*r, S.mkt); L.text = at + L.text; } else L.text = at + "No pullback here"; }
    else if (S.F.ok && !live && S.why != "ES, NQ and GC only") { L.text = "Options feed stopped at " + rfl::clock12(S.F.seen); L.tone = 2; }
    else if (r) L = rfl::headline(*r, S.mkt);
    else if (S.why == "no Price Wave wave") L.text = "No Rly or Cob yet";
    else { L.text = S.why.empty() ? std::string("Waiting for the first candle of the pullback") : S.why; if (!S.F.ok || S.why.find("The live options") == 0) L.tone = 2; }
    S.head = L;
    if (!S.hover && r && live) { std::string v; if (bb::bbGet(bb::key("LRA_OPL_", S.sym, S.spb, S.chart), v)) rfl::decIndex(v, now, S.W.tExt, S.W.dir, S.extra); }
    if (now - S.pubMs >= 1000 || now < S.pubMs) { S.pubMs = now; const std::string key = bb::key("LRA_RFL_", S.sym, S.spb, S.chart);
        if (S.liveOk && live && !S.sym.empty()) bb::bbSet(key, rfl::encLines(now, S.live, S.mkt)); else bb::bbSet(key, std::string()); }
}

void LsReinforce::status(RFState& S, long long now, long long nk)
{
    if (S.statusMs >= 0 && now - S.statusMs < 10000 && now >= S.statusMs) return;
    S.statusMs = now; const std::string dir = rflFlex(); if (dir.empty() || S.mkt.empty()) return;
    std::string b = std::string("VERSION,Reinforcement ") + RFL_VERSION + ",logic " + rfl::VERSION + "\nCHART," + S.mkt + "," + S.sym + "," + std::to_string(S.spb) + " s,candles " + std::to_string(S.nBars) + "\n";
    char c[700]; std::snprintf(c, sizeof c, "FEED,%s,%s,contract %s,seen %s,fresh %d,minutes %d,strikes %d,loads %lld,parse %lld us\nWAVE,%s,extreme %s,normal range %.4g\n", S.F.ok ? "ok" : S.fWhy.c_str(), S.F.state.c_str(), S.F.und.c_str(), S.F.seen > 0 ? rfl::clock12(S.F.seen).c_str() : "-", rfl::fresh(S.F, nk) ? 1 : 0,
        (int)S.F.m.size(), (int)S.F.k.size(), S.loads, S.parseUs, S.wsrc.empty() ? "none" : S.wsrc.c_str(), S.W.tExt > 0 ? rfl::clock12(S.W.tExt).c_str() : "-", S.adr); b += c;
    b += "READ," + S.head.text + "\nSECOND," + (S.extra.text.empty() ? std::string("-") : S.extra.text) + "\nNOTE," + (S.why.empty() ? std::string("-") : S.why) + "\nROWS," + std::to_string(S.rows.size()) + ",drawn " + std::to_string(S.drawn) + ",slots made " + std::to_string(hostSlotMade()) + "\n";
    int k = 0; for (auto it = S.rows.rbegin(); it != S.rows.rend() && k < 12; ++it, ++k) b += rfl::clock12(it->first) + "," + rfl::rowText(it->second) + "\n";
    if (b == S.statusBody) return;
    const std::string p = dir + "Reinforce.status-" + rflTag(S) + ".txt", tmp = p + ".tmp"; { std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (!f) return; f << b; f.flush(); if (!f.good()) { f.close(); std::remove(tmp.c_str()); return; } }
#if defined(_WIN32)
    if (!::MoveFileExA(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING)) { std::remove(tmp.c_str()); return; }
#else
    if (std::rename(tmp.c_str(), p.c_str()) != 0) { std::remove(tmp.c_str()); return; }
#endif
    S.statusBody = b;
}

void LsReinforce::pump()
{
    RFState* S = slot_.get(this, true); if (!S) return; const long long now = rflMs(), nk = rflNowKey();
    if (!identify(*S, now)) return;
    mouseLeft(*S, true);
    const long nb = getBarCount(); const bool newBar = nb != S->nbSeen; if (newBar) { S->nbSeen = nb; S->nbChgMs = now; }
    if (!newBar && S->calcMs && now - S->calcMs < 500 && now >= S->calcMs) return;                 // twice a second is enough
    S->calcMs = now; if (!bars(*S)) return;
    wave(*S, now); feed(*S, now); range(*S, nk); compute(*S, nk, newBar); lines(*S, now, nk); status(*S, now, nk);
}

int LsReinforce::scale(int, int, double* dMin, double* dMax)
{
    rfl::Axis a; RFState* S = slot_.get(this, false); if (S) a = S->axis; if (dMin) *dMin = a.lo; if (dMax) *dMax = a.hi; return RTX_OK;
}

#if defined(_WIN32)
#if defined(_MSC_VER)
#pragma comment(lib, "user32.lib")
#endif
static void* rflWindow(int sx, int sy) { POINT p; p.x = sx; p.y = sy; return (void*)WindowFromPoint(p); }
#elif defined(PC_TEST_CURSOR)
static void* rflWindow(int, int) { return (void*)&pc::test_ok; }
#else
static void* rflWindow(int, int) { return nullptr; }
#endif
int LsReinforce::mouse(RTX_EVENT* ev)
{
    if (!ev || (ev->type != E_MOUSE_MOVE && ev->type != E_MOUSE_HOVER)) return RTX_FAIL;
    RFState* S = slot_.get(this, false); if (!S || S->nBars <= 0) return RTX_FAIL;
    try { int sx = 0, sy = 0; const bool ok = pc::cursorPos(sx, sy); S->cur.onEvent(ok ? rflWindow(sx, sy) : nullptr, ok, sx, sy, (int)ev->v.mouse.h, (int)ev->v.mouse.v);
        const long b = (long)ev->v.mouse.bar; const int h = ok && b >= 0 && b < S->nBars && S->cur.eventInside((int)ev->v.mouse.h, (int)ev->v.mouse.v) ? (int)b : -1;
        if (h != S->hov) { S->hov = h; lines(*S, rflMs(), rflNowKey()); invalidateChart(false); } } catch (...) {}
    return RTX_FAIL;                                                                               // never swallowed
}
void LsReinforce::mouseLeft(RFState& S, bool redraw)
{
    if (S.hov < 0) return;
    int sx = 0, sy = 0; const bool ok = pc::cursorPos(sx, sy); if (S.cur.inside(ok ? rflWindow(sx, sy) : nullptr, ok, sx, sy)) return;
    S.hov = -1; lines(S, rflMs(), rflNowKey()); if (redraw) invalidateChart(false);
}

int LsReinforce::draw(void)
{
    LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    RFState* S = slot_.get(this, false); if (!S || S->nBars < 3) return RTX_OK;                    // draw never reads candles or files
    try {
        RCT pane; pane.getPaneRect(false); const int n = (int)S->nBars; int vs = 0, ve = n - 1; if (getVisibleBars(&vs, &ve) != RTX_OK) { vs = 0; ve = n - 1; }
        S->cur.pane.l = pane.left; S->cur.pane.t = pane.top; S->cur.pane.r = pane.right; S->cur.pane.b = pane.bottom; mouseLeft(*S, false);
        FONT fp; fp.id = HELVETICA; fp.size = 10; fp.style = PLAIN; FONT fb; fb.id = HELVETICA; fb.size = 10; fb.style = BOLD; int font = -1;
        rfl::View v; v.l = pane.left; v.t = pane.top; v.r = pane.right; v.b = pane.bottom; v.bw = std::max(1, (int)getPixelsPerBar());
        v.X = [](int i) { PNT p; p.set(i, 0.0f, kBarCenter); return (double)p.h; };
        std::map<std::string, int> wid[2]; v.W = [&](const std::string& s, bool b) { auto it = wid[b].find(s); if (it != wid[b].end()) return it->second; if (font != (b ? 1 : 0)) { setFont(b ? fb : fp); font = b ? 1 : 0; } const int w = (int)getTextWidth(s.c_str(), -1); wid[b][s] = w; return w; };
        v.lastX = (int)v.X(std::max(0, std::min(ve, n - 1))) + v.bw / 2;
        std::vector<rfl::PBar> B; for (long i = std::max<long>(vs - S->off, 0); i < (long)S->key.size() && i + S->off <= ve; ++i) { auto it = S->rows.find(S->key[(size_t)i]); if (it == S->rows.end()) continue; rfl::PBar b; b.i = (int)(i + S->off); b.r = it->second; B.push_back(b); }
        if (S->liveOk && ve >= n - 1) { rfl::PBar b; b.i = n - 1; b.r = S->live; B.push_back(b); }
        const std::vector<rfl::Prim> P = rfl::layout(B, S->head, S->extra, S->headHas ? &S->headRow : nullptr, S->mkt, v, &S->axis); S->drawn = (int)P.size();
        for (const rfl::Prim& p : P) {
            if (p.fill) { RCT r; r.set(rflC(p.x0), rflC(p.y0), rflC(p.x1 + 1), rflC(p.y1 + 1)); r.draw(0, (COLOR)p.col, (COLOR)p.col, DRAW_OPAQUE, PAT_SOLID); }
            else { if (font != (p.bold ? 1 : 0)) { setFont(p.bold ? fb : fp); font = p.bold ? 1 : 0; } setTextColor((COLOR)p.col); RCT r; r.set(rflC(p.x0), rflC(p.y0), rflC(p.x1 + 2), rflC(p.y1)); r.drawText(p.text.c_str(), false, false); }
        }
    } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void)
{
    LsReinforce* p = new LsReinforce();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | NO_UI | TRACK_MOUSE);   // its own pane, draws itself, no settings
    p->setDescription("LRA Reinforcement v1.0.2 - are the options at the pullback's put support (a down wave: call resistance) being SOLD or BOUGHT, candle by candle since the high / low, from the live option trades: green bullish, red bearish, gray even; below it the calls above price / puts below it. ES, NQ and GC; needs Price Wave on the chart. No settings.");
    p->setVersion("1.0.2");   // = RFL_VERSION (gex-build reads this literal)
    return p;
}
