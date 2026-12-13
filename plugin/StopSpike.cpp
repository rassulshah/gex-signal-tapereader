// StopSpike.cpp (1.1.0, 2026-12-06; 1.1.0 = the confirmed stop runs go to the SR column of lsSweepCobZig via the board, LRA_SSP_<MKT>) -- lsStopSpike, the "Stop Spike" pane, and (with SS_MARKS, StopSpikeMarks.cpp) lsStopSpikeMarks, its
// price-chart half. Rassul 2026-12-06 14:55 - 17:48 CT (mockups claude.ai/artifact/KcLLnpK6VwWsK63Gq3R442, VtMCJriBdXkAKeLguqF5mN):
// "the infobox should consider these 4 data points ... clearly indicate the spike"; "only display the SR badge after confirmation";
// "in the indicator, dont show it untill confirmation"; "there should only be 1"; "put a c on the conf bar ... SRc"; 17:48 "lets build
// this .. double check for memory leaks and efficiency and proper design and code review once built".
//   PANE (lsStopSpike, own pane on the order feed, off::MboPane like lsSR) (1.7.0): every candle's WHY bars on the base line (green =
//   buyers hit + bids added / offers pulled near price, red = the mirror; solid = market orders, dark = limit orders; the ratio vs the
//   last 20 candles of the same part of the session from 3.0x - from the pane's own per-candle record, S.ser.bars, this session only);
//   each CONFIRMED stop run = a dot under its candle (red at a high = buy stops run, green at a low) with 2 lines of letters next to it
//   (S speed, B burst, T stops, Y tiny stops, V volume 99+ / its type L W A C K F). The box right of the last candle: the read of the
//   stop run under the mouse (or the latest one), or the why + the four data points of the candle.
//   PRICE CHART (lsStopSpikeMarks, overlay): SR (or SRc) over the stop-run candle's high (under its low), c on the confirming candle.
// Rules: StopSpikeLogic.h (the ONE copy; tests_ss/ssrun.cpp runs it against the study's sessions: 60 / 62 of the reviewed calls).
// Everything drawn comes from the journal lsFlexLevels\StopSpike\<MKT>-<spb>-<session>.csv (append-only, ONE writer per file): a restart
// draws the same marks. Order stamps are whole seconds inside IRT: inside a second the fills are spaced by their ARRIVAL (as lsSR); the
// 1 ms sweep and 5 ms cascade windows use that clock (the study used exchange times - the parity run used millisecond times).
// No settings (2026-10-27 "no settings, just defaults").
#ifndef NOMINMAX
#define NOMINMAX
#endif
#if defined(_WIN32)
#include <windows.h>
#endif
#include "irtsdk.h"
#ifdef far
#undef far
#endif
#ifdef near
#undef near
#endif
#ifndef LSPERF_PLUGIN
#ifdef SS_MARKS
#define LSPERF_PLUGIN "StopSpikeMarks"
#else
#define LSPERF_PLUGIN "StopSpike"
#endif
#endif
#include "PerfGuard.h"
#include "SettingsGuard.h"
#include "HostSlot.h"
#include "SettingsSpec.h"
#include "SettingsHost.h"
#include "StopSpikeLogic.h"
#include "HtfSr.h"
#include "MarketKey.h"
#include "NearLevels.h"
#include <algorithm>
#include <cctype>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include <sys/stat.h>

#define STOPSPIKE_VERSION "1.7.2"   // (1.7.2, 2026-12-13 14:06 CT "update and build": the SR level name in our order - ON, London, Asia, prior hour, daily, weekly)
// was #define STOPSPIKE_VERSION "1.7.1"   // (1.7.0, Rassul 2026-12-11 09:00-09:35 CT "take that away and use something else", "keep the stoprun spike there also", "a stop run strip at the bottom of the pane ... two lines ... letters", "Build"): every candle gets its WHY bar (green = buyers hit + bids added / offers pulled, red = the mirror; solid = market orders, dark = limit orders; the ratio vs the last 20 candles from 3.0x) from the pane's own decided order-feed record (S.ser.bars, reloaded after a restart); each shown stop run = a dot under its candle (09:59 "instead of having those stop run spikes just have a dot") with 2 lines of letters next to it (S B T Y V / L W A C K F); the refill A is gone (no refill tracking, no LRA-Absorb file, no A drawn)
// was #define STOPSPIKE_VERSION "1.6.5"   // (1.6.5 (2026-12-10, the exchange replay: on a FILL, IRT's buySell is the AGGRESSOR's side - 100% of 821,726 Dec 8 fills: buySell 1 printed at the ask against a resting offer): buyers / sellers were swapped - a sell-stop run at a low was counted as buying; the refill side too)
// was #define STOPSPIKE_VERSION "1.6.4"   // (1.6.4: SR + A share a candle's slot, no ratio overprint, the A keeps its own threshold)   // (1.6.3: review - a new wave rebuilds the absorption baseline from the candles already fed; one stop run per pivot never removes a drawn one)   // (1.6.2: the pivot within 2 candles = the confirmation window, fixed, not tuned)   // (1.6.1: the absorption setting per market from LRA-Absorb-<MKT>.csv, the nightly lra.liqabs_score)   // (1.6.0, 2026-12-09: refill absorption A in the pullback of Price Wave's latest Rly / Cob - StopSpikeLogic.h AbsDecider; A bars in the pane, A inside, the ratio on top)   // was "1.5.0"   // (1.5.0, 2026-12-09: PIVOT_BARS per market from LRA-StopSpike-<MKT>.csv, the nightly lra.stopspike_score)   // (1.4.0, 2026-12-09: shown only with a pivot on the stop-run candle or within 3 after it, one per pivot - StopSpikeLogic.h) (1.3.4: + PWH / PWL) (1.3.3: level order ON > London > Asia > day > week > hours) (1.3.2, 2026-12-08: no calls on a session history with a hole or a late start; re-feed when the chart history fills in) was 1.3.1 - = sspk::VERSION = both setVersion literals (1.3.1, 2026-12-07 review: the board post throttle restored)

namespace ssh {
inline short coord(int v) { return (short)(v < SHRT_MIN ? SHRT_MIN : v > SHRT_MAX ? SHRT_MAX : v); }
inline std::string flexDir() { const char* u = std::getenv("USERPROFILE"); return u && *u ? std::string(u) + "\\InvestorRT\\rtx\\lsFlexLevels" : std::string(); }
inline void makeDir(const std::string& p) {
    if (p.empty()) return;
#if defined(_WIN32)
    CreateDirectoryA(p.c_str(), NULL);
#else
    mkdir(p.c_str(), 0700);
#endif
}
inline bool stat2(const std::string& p, long long& mt, long long& sz) { struct stat s; if (p.empty() || stat(p.c_str(), &s) != 0) return false; mt = (long long)s.st_mtime; sz = (long long)s.st_size; return true; }
inline std::string journalDir(const std::string& flex) { return flex.empty() ? std::string() : flex + "\\StopSpike"; }
inline std::string journalPath(const std::string& flex, const std::string& mkt, int spb, const std::string& session) {
    return flex.empty() || mkt.empty() || spb <= 0 || session.empty() ? std::string() : journalDir(flex) + "\\" + mkt + "-" + std::to_string(spb) + "-" + session + ".csv";
}
inline bool known(const std::string& m) { static const char* const K[] = { "ES", "NQ", "CL", "NG", "GC", "HG", "EU" }; for (const char* k : K) if (m == k) return true; return false; }
inline std::string upper(std::string r) { for (size_t i = 0; i < r.size(); ++i) r[i] = (char)std::toupper((unsigned char)r[i]); return r; }
inline std::string marketOf(const std::string& root, const std::string& symbol = std::string()) {
    std::string m = mkey::norm(upper(root)); if (known(m)) return m;
    m = mkey::norm(upper(symbol)); if (known(m)) return m;
    const std::string s = upper(symbol); if (s.size() > 3) { m = mkey::norm(s.substr(0, s.size() - 2)); if (known(m)) return m; }
    return std::string();
}
// ONE writer per journal: a process registry (two charts in one IRT) + a lock file held open while writing (two IRTs)
struct Owners { std::map<std::string, const void*> by; static Owners& get() { static Owners o; return o; } };
inline bool claim(const std::string& path, const void* who, void*& handle) {
    if (path.empty()) return false;
    std::map<std::string, const void*>::iterator it = Owners::get().by.find(path);
    if (it != Owners::get().by.end()) return it->second == who;
#if defined(_WIN32)
    HANDLE h = CreateFileA((path + ".lock").c_str(), GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    handle = (void*)h;
#else
    handle = nullptr;
#endif
    Owners::get().by[path] = who; return true;
}
inline void unclaim(const std::string& path, const void* who, void*& handle) {
    std::map<std::string, const void*>::iterator it = Owners::get().by.find(path);
    if (it != Owners::get().by.end() && it->second == who) Owners::get().by.erase(it);
#if defined(_WIN32)
    if (handle) CloseHandle((HANDLE)handle);
#endif
    handle = nullptr;
}
// the session a local time belongs to: 17:00 CT starts the next trade date
inline std::string sessionOf(const struct tm& t) {
    struct tm x = t; x.tm_isdst = -1; if (x.tm_hour >= 17) x.tm_mday += 1; x.tm_hour = 12; x.tm_min = 0; x.tm_sec = 0;
    std::time_t tt = std::mktime(&x); struct tm y; std::memset(&y, 0, sizeof y);
#if defined(_WIN32)
    localtime_s(&y, &tt);
#else
    localtime_r(&tt, &y);
#endif
    char b[40]; std::snprintf(b, sizeof b, "%04d-%02d-%02d", y.tm_year + 1900, y.tm_mon + 1, y.tm_mday); return b;
}
inline long long sessionId(long long localSec) { return sspk::floorDiv(localSec - 17 * 3600, 86400); }   // the 17:00-to-17:00 day a local second belongs to
inline long long daysOfTm(const struct tm& t) { long long y = t.tm_year + 1900; const unsigned m = (unsigned)t.tm_mon + 1, d = (unsigned)t.tm_mday; y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy; return era * 146097 + (long long)doe - 719468; }
inline long long localOf(const struct tm& t) { return daysOfTm(t) * 86400LL + t.tm_hour * 3600LL + t.tm_min * 60LL + t.tm_sec; }
inline std::string clock12(long long localSec) { const long long d = ((localSec % 86400) + 86400) % 86400; const int h = (int)(d / 3600), m = (int)(d % 3600 / 60); char b[16]; std::snprintf(b, sizeof b, "%d:%02d %s", (h % 12) == 0 ? 12 : h % 12, m, h < 12 ? "AM" : "PM"); return b; }
static const COLOR C_GREEN = 0x0022C55E, C_RED = 0x00EF4444, C_WHITE = 0x00E5E7EB, C_GRAY = 0x009CA3AF, C_BOX_BG = 0x00111827, C_BORDER = 0x004B5563;
// a journal file read incrementally (append-only)
struct JFile {
    std::string path; long long off = 0, mt = -1, sz = -1; sspk::Journal J; std::string partial;
    bool poll() {
        long long m = 0, s = 0; if (path.empty() || !stat2(path, m, s)) return false;
        if (s < off) { off = 0; J = sspk::Journal(); partial.clear(); }
        if (s == sz && m == mt) return false;
        if (s - off > 64LL * 1024 * 1024) { off = s; mt = m; sz = s; return false; }           // a garbage file is not read into memory
        std::ifstream in(path.c_str(), std::ios::binary); if (!in.is_open()) return false;
        in.seekg(off); std::string chunk((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        off += (long long)chunk.size(); mt = m; sz = s;
        std::string all = partial + chunk; size_t a = 0, nl;
        while ((nl = all.find('\n', a)) != std::string::npos) { J.add(all.substr(a, nl - a)); a = nl + 1; }
        partial = all.substr(a);
        if (partial.size() > 4096) partial.clear();
        return true;
    }
};
// the bar of a journal time (local seconds): exact candle end match, else -1
template <class A> int barOfLocal(A& times, int count, long long offS, long long localEnd) {
    int lo = 0, hi = count - 1;
    while (lo <= hi) { const int m = (lo + hi) / 2; const long long v = (long long)times[m] + offS; if (v == localEnd) return m; if (v < localEnd) lo = m + 1; else hi = m - 1; }
    return -1;
}
inline bool offsetOf(cppExtension* x, RTDATE stamp, long long& offS) {
    struct tm t; std::memset(&t, 0, sizeof t); if (!x->getLocaltime(stamp, &t)) return false;
    offS = localOf(t) - (long long)stamp; return true;
}
} // namespace ssh

#ifndef SS_MARKS
#define OFF_SDK 1
#include "OrderFlowFeed.h"
#include "BannerBoard.h"   // (1.1.0) bb::bbSet: LRA_SSP_<MKT>, read by lsSweepCobZig's SR column
namespace sspk {
struct PaneLogic {   // the MboPane contract (the base's own bars / records are not drawn by this pane)
    static const char* name() { return "StopSpike"; }
    static const char* title() { return "Stop Spike"; }
    static const char* version() { return STOPSPIKE_VERSION; }
    static int metrics() { return 3; }
    static int paceMetric() { return off::PM_ADD; }
    static int optGate() { return ofo::G_OSTACK; }
    static std::string optLine(const ofo::Snap& s, int gate, const std::string&) { return ofo::stackLine(s, gate); }
    static bool resets() { return false; }
    static std::string hoverQuestion() { return "Were stops run at a level?"; }
    static const char* const* hoverVerbs() { static const char* const v[2] = { "Buyers", "Sellers" }; return v; }
    static off::Info info(const off::PaneBar*, const off::Params&) { return off::Info(); }
    static long long value(const off::Rec& r, int metric, int s) { return metric == 0 ? r.addC[s] : metric == 1 ? r.pullC[s] : r.refN[s]; }
    static void decide(off::PaneBar& b, const off::Params&, bool) { for (int s = 0; s < 2; ++s) { b.spike[s] = false; b.dash[s] = -1; b.let[s].clear(); } b.msg = decltype(b.msg)(); }
};
} // namespace sspk

class StopSpikePane : public off::MboPane<sspk::PaneLogic> {
public:
    SS_SAFE_DIALOG(StopSpikePane, "StopSpike")
    StopSpikePane() : off::MboPane<sspk::PaneLogic>() {}
    virtual bool barMarks() const { return false; }
    virtual bool textOff() const { return true; }
    virtual int parmsTitle(char* pStr, int size) { return off::copyTitle(pStr, size, sspk::PaneLogic::title(), STOPSPIKE_VERSION) ? RTX_OK : RTX_FAIL; }
    int parmsLoadBody(void) { return RTX_OK; }
    int parmsApplyBody(void) { return RTX_OK; }
    int parmsUpdtBody(unsigned int) { return RTX_OK; }
    struct Ext : off::PaneExt {
        sspk::FlowEngine flow; sspk::Decider dec; std::string mkt, session, path, note, lvlNote; int spb = 0; double tick = 0; long long sid = LLONG_MIN;
        long long stamp = -1, localSec = 0, offS = 0, secArr0 = 0, lastTick = 0; bool haveOff = false, open = false;
        bool writer = false; void* lock = nullptr; ssh::JFile jf; std::vector<std::string> out; size_t written = 0;
        std::map<long long, sspk::Flow> flows;                 // this run's completed candles (end -> flow), the session only
        nl::Cache lvc; unsigned long long lvlSig = 0; size_t nLevels = 0;
        hsr::Walk walk; long long walkEnd = LLONG_MIN; std::map<long long, hsr::Snap> htf;   // the 3-hour S / R at each session candle
        long long fedEnd = LLONG_MIN;                        // the last candle handed to the decider
        long long histResets = 0;                            // (1.3.2) re-feeds after the chart history filled in at the front
        std::string pubVal; long long pubMs = LLONG_MIN; size_t pubCalls = (size_t)-1;   // (1.1.0) the board line last posted
        long feedCount = -1; bool newFlows = false, waiting = false; long long pollMs = LLONG_MIN;   // feedBars runs only on a change; the journal is read at most twice a second
        int pivotBars = sspk::PIVOT_BARS;   /* (1.5.0) the tuned PIVOT_BARS in force (LRA-StopSpike-<MKT>.csv) */
        long long whyBars = 0, whyLabels = 0, whyLive = 0; double whyLast = -1;   /* (1.7.0) the why bars drawn on the last draw (status) */
        std::map<long long, sspk::WhyX> whyCache; size_t whyN = 0; long long whyF = -1, whyOff = LLONG_MIN, whyK0 = LLONG_MIN, whyK1 = LLONG_MIN; std::string whyMk; sspk::Mkt whyM = sspk::market("");   /* (1.7.0) the ratio per candle, kept until the record set changes */
        long long events = 0, fills = 0, skipped = 0, sessions = 0, writeFails = 0, calls = 0, tornFixed = 0, drawn = 0, waits = 0;
        ~Ext() { if (writer) ssh::unclaim(path, this, lock); dropBoard(this); }
    };
    Ext* ext(S_& S) { if (!S.ext) S.ext.reset(new (std::nothrow) Ext()); return static_cast<Ext*>(S.ext.get()); }
    std::string mktOf(S_& S) { return ssh::marketOf(S.market); }
    void refreshLevels(S_& S, Ext& e) {
        const std::string flex = ssh::flexDir(); if (flex.empty() || !(e.tick > 0)) return;
        const std::vector<nl::Level> v = nl::levels(e.lvc, flex + "\\", e.mkt, S.symbol, off::steadyMs(), (long long)std::time(nullptr));
        std::vector<sspk::Level> outL; unsigned long long sig = 1469598103ULL;
        for (size_t i = 0; i < v.size(); ++i) { if (!(v[i].px > 0) || v[i].name.empty()) continue; const int side = sspk::levelSide(v[i].name); if (!side) continue;
            sspk::Level l; l.name = v[i].name; l.px = (long long)std::llround(v[i].px / e.tick); l.side = side; outL.push_back(l);
            for (size_t c = 0; c < l.name.size(); ++c) sig = sig * 131 + (unsigned char)l.name[c];
            sig = sig * 1000003ULL + (unsigned long long)l.px; }
        e.lvlNote = e.lvc.note;
        if (sig == e.lvlSig && outL.size() == e.nLevels) return;
        e.lvlSig = sig; e.nLevels = outL.size(); e.dec.levels.swap(outL);
    }
    virtual void onRaw(S_& S, const DEPTH_ORDER& o) {
        Ext* e = ext(S); if (!e) return;
        const std::string mkt = mktOf(S);
        if (mkt.empty()) { e->note = "market not supported (" + S.market + ")"; ++e->skipped; return; }
        if (S.spb <= 0 || S.spb > 3600 || 3600 % S.spb != 0) { e->note = "needs 1-60 min bars that divide the hour"; ++e->skipped; return; }
        if (!(S.tick > 0) || !o.timestamp) { ++e->skipped; return; }
        e->note.clear();
        const long long arr = off::steadyMs();
        if ((long long)o.timestamp != e->stamp) {                         // one clock conversion per second
            struct tm t; std::memset(&t, 0, sizeof t);
            if (!getLocaltime(o.timestamp, &t)) { ++e->skipped; return; }
            e->stamp = (long long)o.timestamp; e->localSec = ssh::localOf(t); e->offS = e->localSec - e->stamp; e->haveOff = true; e->secArr0 = arr;
            const std::string sess = ssh::sessionOf(t);
            if (!e->open || sess != e->session || mkt != e->mkt || (int)S.spb != e->spb) openSession(S, *e, sess, mkt, ssh::sessionId(e->localSec));
            refreshLevels(S, *e);
        }
        if (!e->open || !e->writer) return;
        const off::Ev x = off::evOf(o, S.tick, arr);
        if (x.action > 3 || x.px <= 0) { ++e->skipped; return; }
        long long ms = arr - e->secArr0; if (ms < 0) ms = 0;
        if (ms > 999) ms = 999;
        long long tMs = e->localSec * 1000 + ms; if (tMs < e->lastTick) tMs = e->lastTick;   // never backwards
        e->lastTick = tMs; ++e->events;
        if (x.action == off::FILL && x.size > 0 && !x.implied && x.side >= 0) { ++e->fills;
            e->flow.onFill(tMs, (long long)x.px, x.size, x.side == off::BID ? 1 : -1, (unsigned long long)(x.aggr ? x.aggr : x.id)); }   // (1.6.5) buySell 1 on a FILL = a buyer
        else e->flow.advance(tMs);
    }
    void openSession(S_& S, Ext& e, const std::string& sess, const std::string& mkt, long long sid) {
        if (e.open && e.writer) { takeReady(e); flush(e); }
        if (e.writer) ssh::unclaim(e.path, &e, e.lock);
        e.writer = false; e.open = true;
        e.mkt = mkt; e.spb = (int)S.spb; e.tick = S.tick; e.session = sess; e.sid = sid; ++e.sessions;
        e.flow = sspk::FlowEngine(); e.flow.spb = e.spb;
        e.dec = sspk::Decider(); e.dec.setMarket(mkt); e.dec.spb = e.spb;     // the levels come back at once (refreshLevels: lvlSig reset)
        e.whyCache.clear(); e.whyN = 0; e.whyF = -1; e.whyOff = LLONG_MIN; e.whyK0 = e.whyK1 = LLONG_MIN;   // (review) a new session: no ratio of the old one
        e.flows.clear(); e.htf.clear(); e.walk.reset(); e.walkEnd = LLONG_MIN; e.fedEnd = LLONG_MIN; e.out.clear(); e.written = 0; e.lastTick = 0; e.lvlSig = 0; e.nLevels = 0; e.feedCount = -1;
        const std::string flex = ssh::flexDir(); ssh::makeDir(flex); ssh::makeDir(ssh::journalDir(flex));
        e.path = ssh::journalPath(flex, e.mkt, e.spb, sess);
        e.writer = ssh::claim(e.path, &e, e.lock);
        e.jf = ssh::JFile(); e.jf.path = e.path; e.jf.poll();
        for (std::map<std::pair<int, long long>, sspk::BvDrop>::const_iterator it = e.jf.J.drops.begin(); it != e.jf.J.drops.end(); ++it) e.dec.markDropped(it->first.first, it->first.second);   // (review) turned away stays turned away
        for (std::map<std::pair<int, long long>, sspk::Call>::const_iterator it = e.jf.J.calls.begin(); it != e.jf.J.calls.end(); ++it) { e.dec.markDone(it->first.first, it->first.second);
            if (it->second.tb >= 0 && !e.jf.J.piv.count(it->first)) e.dec.watchPivot(it->first.first, it->first.second); }   // (1.4.0) journalled before 1.4.0 / its pivot not decided yet
        {   // (1.5.0) the nightly's tuned PIVOT_BARS for this market (read once per session; a small file, capped)
            std::ifstream pf((flex + "\\LRA-StopSpike-" + e.mkt + ".csv").c_str(), std::ios::binary); e.pivotBars = sspk::PIVOT_BARS;
            if (pf.is_open()) { std::string t(4096, '\0'); pf.read(&t[0], (std::streamsize)t.size()); t.resize((size_t)pf.gcount()); (void)sspk::tunedPivotBars(t, e.mkt); }   // (1.6.2) fixed by Rassul: the pivot window = the confirmation window (PIVOT_BARS 2), the file is no longer applied
            e.dec.pivotBars = e.pivotBars; }
        if (!e.writer || e.path.empty()) return;
        long long mt = 0, sz = 0;
        if (!ssh::stat2(e.path, mt, sz)) { std::ofstream f(e.path.c_str(), std::ios::binary | std::ios::app); char b[64]; std::snprintf(b, sizeof b, "H|%.10g|%s\n", e.tick, STOPSPIKE_VERSION); f << b; return; }
        if (sz > 0) { std::ifstream in(e.path.c_str(), std::ios::binary); in.seekg(sz - 1); char c = 0; in.get(c); in.close(); if (c != '\n') { std::ofstream f(e.path.c_str(), std::ios::binary | std::ios::app); f << "\n"; ++e.tornFixed; } }
    }
    // completed candles of the order feed -> journal (F lines) + the decider's flow map
    void takeReady(Ext& e) {
        for (size_t i = 0; i < e.flow.ready.size(); ++i) {
            const long long end = e.flow.ready[i].first; if (ssh::sessionId(end - e.spb) != e.sid) continue;
            e.flows[end] = e.flow.ready[i].second; e.newFlows = true;
            if (!e.jf.J.flows.count(end)) e.out.push_back(sspk::flowLine(end, e.flow.ready[i].second));   // a candle journalled before a restart stays as it was
        }
        e.flow.ready.clear();
    }
    // the chart's closed candles of this session, in order, to the decider (chart context: calc / draw)
    void feedBars(Ext& e) {
        if (!e.open || !e.writer || !e.haveOff || !(e.tick > 0)) return;
        const long count = getBarCount(); if (count < 2) return;
        if (count == e.feedCount && !e.newFlows && !e.waiting) return;      // nothing new since the last pass
        e.feedCount = count; e.newFlows = false; e.waiting = false;
        RTARRAYI times(barDateTime), VO(barVolume); RTARRAY O(barOpen), H(barHigh), L(barLow), C(barClose);
        if ((long)times.count < count || (long)O.count < count || (long)H.count < count || (long)L.count < count || (long)C.count < count) return;
        const bool haveVol = (long)VO.count >= count;   // (1.2.0) the candles' volume (V, BVMax)
        // the first closed bar after what the walk and the decider already have (the decider only looks at this session's candles)
        const long long sessStart = e.sid * 86400LL + 17 * 3600LL;
        // (1.3.2) a chart whose history reaches back before 17:00 must give the decider the session from its first candle; a chart with a
        // shorter history (its first bar inside the session) keeps the 1.3.1 rule. A hole inside the session always stops the calls.
        e.dec.sessStart = (long long)times[0] + e.offS <= sessStart ? sessStart : LLONG_MIN;
        // (1.3.2) the chart's history filled in (a hole after a restart, or more bars at the front): the chart now holds more of this session's
        // candles up to fedEnd than the decider was given -> start the session over (levels and the journalled calls stay; walk / htf rebuilt)
        if (!e.dec.C.empty() && !e.dec.covered()) {
            auto firstAfter = [&](long long t) { int a = 0, b = (int)count; while (a < b) { const int m = (a + b) / 2; if ((long long)times[m] + e.offS > t) b = m; else a = m + 1; } return a; };
            const int have = firstAfter(e.fedEnd) - firstAfter(sessStart);
            if (have > (int)e.dec.C.size()) { e.dec.restart(); e.fedEnd = LLONG_MIN; e.walk.reset(); e.walkEnd = LLONG_MIN; e.htf.clear(); ++e.histResets; }
        }
        const long long lim = std::min(e.walkEnd, std::max(e.fedEnd, sessStart));
        int lo = 0, hi = (int)count - 1; while (lo < hi) { const int m = (lo + hi) / 2; if ((long long)times[m] + e.offS > lim) hi = m; else lo = m + 1; }
        int i = e.walkEnd == LLONG_MIN ? 0 : lo;
        for (; i <= (int)count - 2; ++i) {
            const long long end = (long long)times[i] + e.offS;
            if (end > e.walkEnd) {                               // the 3-hour S / R walk over every chart bar
                hsr::Bar b; b.t = end; b.h = (double)H[i]; b.l = (double)L[i]; b.c = (double)C[i];
                const hsr::Snap s = e.walk.add(b, e.spb); e.walkEnd = end;
                if (ssh::sessionId(end - e.spb) == e.sid) e.htf[end] = s;
            }
            if (end <= e.fedEnd || ssh::sessionId(end - e.spb) != e.sid) continue;
            sspk::Candle c; c.end = end; c.o = std::llround(O[i] / e.tick); c.h = std::llround(H[i] / e.tick); c.l = std::llround(L[i] / e.tick); c.c = std::llround(C[i] / e.tick); c.rth = e.dec.rthOf(end); c.vol = haveVol ? (long long)VO[i] : -1;
            if (haveVol && c.vol > 0) { int nb = 0, j = i - 1; for (; j >= 0 && nb < 99; --j) { if ((long long)VO[j] >= c.vol) break; ++nb; }   // (1.7.0) BV over the chart's bars (as lsVolRead)
                c.bv = (j < 0 && nb < sspk::SR_BV_MIN) ? -1 : nb; }   // (review) a zero volume or a count that runs off the chart's first bar = unknown (the rule does not block)
            std::map<long long, hsr::Snap>::const_iterator hs = e.htf.find(end);
            if (hs != e.htf.end()) { const double t = e.tick; c.r1 = hs->second.r1 / t; c.r2 = hs->second.r2 / t; c.s1 = hs->second.s1 / t; c.s2 = hs->second.s2 / t; }
            std::map<long long, sspk::Flow>::const_iterator fi = e.flows.find(end), fj = e.jf.J.flows.find(end);
            if (fj != e.jf.J.flows.end() && (fi == e.flows.end() || !fi->second.ok)) { c.f = fj->second; c.hasFlow = c.f.ok; }   // journalled (before a restart: this run's first candle is partial)
            else if (fi != e.flows.end()) { c.f = fi->second; c.hasFlow = fi->second.ok; }
            else if (e.flow.covered(end)) { c.hasFlow = true; }                                                    // the feed ran, nothing traded aggressively
            else if (e.flow.firstMs() < 0 || (end - e.spb) * 1000 < e.flow.firstMs()) { c.hasFlow = false; }      // before the feed: no order data for it
            else { ++e.waits; e.waiting = true; break; }                                                          // its order data is still being completed
            e.dec.add(c); e.fedEnd = end;
            for (size_t k = 0; k < e.dec.calls.size(); ++k) { e.out.push_back(sspk::callLine(e.dec.calls[k])); ++e.calls; }
            e.dec.calls.clear();
            for (size_t k = 0; k < e.dec.pivots.size(); ++k) e.out.push_back(sspk::pivotLine(e.dec.pivots[k]));   // (1.4.0)
            e.dec.pivots.clear();
            for (size_t k = 0; k < e.dec.bvDrops.size(); ++k) e.out.push_back(sspk::dropLine(e.dec.bvDrops[k]));   // (1.7.0) the BV rule's turned-away stop runs
            e.dec.bvDrops.clear();
        }
        if (e.htf.size() > 2000) e.htf.erase(e.htf.begin(), e.htf.lower_bound(e.fedEnd - 3600));   // only what the decider can still ask for
    }
    void stopAll() { S_* S = testState(); if (!S) return; Ext* e = ext(*S); if (!e) return; if (e->open && e->writer) { takeReady(*e); flush(*e); } if (e->writer) ssh::unclaim(e->path, e, e->lock); e->writer = false; }
    void flush(Ext& e) {
        if (!e.writer || e.path.empty() || e.out.empty()) return;
        std::ofstream f(e.path.c_str(), std::ios::binary | std::ios::app);
        if (!f.is_open()) { ++e.writeFails; if (e.out.size() > 5000) e.out.erase(e.out.begin(), e.out.begin() + 2500); return; }
        for (size_t i = 0; i < e.out.size(); ++i) f << e.out[i] << "\n";
        f.flush(); if (!f.good()) ++e.writeFails; else { e.written += e.out.size(); e.out.clear(); e.pollMs = LLONG_MIN; }
    }
    virtual void afterPump(S_& S, long long, bool) {
        Ext* e = ext(S); if (!e) return;
        if (e->open && e->haveOff) { const long long idle = off::steadyMs() - e->secArr0; if (idle > IDLE_MS + 1000) { e->flow.advance(e->localSec * 1000 + std::min<long long>(idle - IDLE_MS, 3600000LL)); } }   // a quiet feed: time still passes
        takeReady(*e); feedBars(*e); flush(*e);
    }
    virtual void afterTimer(S_& S, long long) { Ext* e = ext(S); if (e) flush(*e); }
    virtual void statusExtra(S_& S, std::ostream& o) {
        Ext* e = ext(S); if (!e) { o << "\nSTOPSPIKE,unavailable"; return; }
        o << "\nSTOPSPIKE,version " << STOPSPIKE_VERSION << ",market " << e->mkt << (e->writer ? ",writer" : ",read-only (another chart writes this journal)") << ",session " << e->session
          << ",events " << e->events << ",fills " << e->fills << ",skipped " << e->skipped << ",levels " << e->nLevels << " (" << e->lvlNote << ")" << (e->note.empty() ? std::string() : ",note " + e->note)
          << ",journal " << e->path << ",lines " << e->jf.J.lines << ",bad " << e->jf.J.bad << ",flows " << e->jf.J.flows.size() << ",calls " << e->jf.J.calls.size() << ",BV rule >= " << sspk::SR_BV_MIN << " (turned away " << e->jf.J.drops.size() << ")"
          << ",why bars " << e->whyBars << " (live " << e->whyLive << ", labels " << e->whyLabels << ", last " << (e->whyLast >= 0 ? sspk::fmtRatio(e->whyLast) : std::string("n/a")) << " vs the last " << sspk::WHY_N << " candles of its part of the session, records " << S.ser.bars.size() << ")" << ",pivot bars " << e->pivotBars << ",pivots waiting " << e->dec.waitingPivots()
          << ",candles " << e->dec.C.size() << ",history " << (e->dec.covered() ? "full session" : "PARTIAL - no calls") << ",partial skips " << e->dec.partialSkips << ",history resets " << e->histResets << ",open candles " << e->flow.openCandles() << ",waits " << e->waits << ",write fails " << e->writeFails << ",torn lines fixed " << e->tornFixed << ",draws " << e->drawn;
    }
    static bool pollDue(Ext& e) { const long long now = off::steadyMs(); if (e.jf.mt < 0) { e.pollMs = now; return true; } if (e.pollMs != LLONG_MIN && now - e.pollMs < 500 && now >= e.pollMs) return false; e.pollMs = now; return true; }
    // (1.1.0) the SR column (lsSweepCobZig) reads this market's latest confirmed stop run from the board: posted when the journal's calls
    // change, and again every 60 s so the line stays fresh (StopRunHL drops a line older than 6 hours). Every chart of the market posts the same line.
    // one poster per market: two charts of a market (say 3-min and 5-min, two journals) would otherwise overwrite each other's line every minute;
    // the first chart posts, another takes over only when the poster is gone (its state deleted) or silent for 2 minutes
    struct BoardOwner { const void* who = nullptr; long long ms = 0; };
    static std::map<std::string, BoardOwner>& owners() { static std::map<std::string, BoardOwner> m; return m; }
    static void dropBoard(const void* who) { for (std::map<std::string, BoardOwner>::iterator it = owners().begin(); it != owners().end(); ++it) if (it->second.who == who) it->second.who = nullptr; }
    static void publish(Ext& e) {
        if (e.mkt.empty()) return;
        const long long now = off::steadyMs();
        const long long last = !e.dec.C.empty() ? e.dec.C.back().end : !e.jf.J.flows.empty() ? e.jf.J.flows.rbegin()->first : LLONG_MIN;
        if (last == LLONG_MIN && e.jf.J.calls.empty()) return;   // nothing read yet: this chart does not claim the market
        { BoardOwner& o = owners()[e.mkt]; if (o.who && o.who != &e && now >= o.ms && now - o.ms < 120000) return; if (o.who != &e) { o.who = &e; e.pubMs = LLONG_MIN; } o.ms = now; }
        if (e.jf.J.calls.size() + 100000 * e.jf.J.piv.size() == e.pubCalls && e.pubMs != LLONG_MIN && now >= e.pubMs && now - e.pubMs < 60000) return;
        // (1.3.0) + the candles: VolTH. (1.3.1, review 2026-12-07) the comment had swallowed the two statements after it, so the 60 s
        // throttle never held: the board line was rebuilt and posted on EVERY calc (HG calc spikes to 3.5 s)
        e.pubVal = sspk::boardLine(now, last == LLONG_MIN ? 0 : last, e.jf.J, &e.dec.C);
        e.pubMs = now; e.pubCalls = e.jf.J.calls.size() + 100000 * e.jf.J.piv.size();   // (1.4.0) + the pivots (a stop run shows when its pivot comes)
        bb::bbSet(std::string("LRA_SSP_") + e.mkt, e.pubVal);
    }
    void ssCalc() { pump(); S_* S = testState(); if (!S) return; Ext* e = ext(*S); bool ch = false; if (e && pollDue(*e) && e->jf.poll()) ch = true; if (e) publish(*e); if (S->hov.left()) ch = true; if (followBoard(*S)) ch = true; if (ch) invalidateChart(false); }
    virtual int scale(int, int, double* dMin, double* dMax) { if (dMin) *dMin = 0; if (dMax) *dMax = 1; return RTX_OK; }
    virtual int draw(void) {
        LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
        pump(true);
        S_* S = testState(); if (!S) return RTX_OK;
        S->hov.left(); followBoard(*S);
        Ext* e = ext(*S); if (!e) return RTX_OK;
        try { render(*S, *e); } catch (...) { S->state = "draw error"; }
        return RTX_OK;
    }
    static const long long IDLE_MS = 5000;
    // a line of text pieces at (x, y); returns its width
    int lineW(const sspk::Line& L, FONT fp, FONT fb) { int w = 0; for (size_t i = 0; i < L.size(); ++i) { setFont(L[i].style == 1 || L[i].style == 2 || L[i].style == 4 || L[i].style == 5 ? fb : fp); w += getTextWidth(L[i].t.c_str(), -1); } return w; }
    void drawLine(const sspk::Line& L, int x, int y, COLOR side, FONT fp, FONT fb) {
        for (size_t i = 0; i < L.size(); ++i) { const sspk::Piece& p = L[i]; if (p.t.empty()) continue; setFont(p.style == 1 || p.style == 2 || p.style == 4 || p.style == 5 ? fb : fp);
            const int w = getTextWidth(p.t.c_str(), -1); setTextColor(p.style == 2 ? side : p.style == 3 ? ssh::C_GRAY : p.style == 4 ? ssh::C_GREEN : p.style == 5 ? ssh::C_RED : ssh::C_WHITE);
            RCT r; r.set(off::coord(x), off::coord(y), off::coord(x + w + 1), off::coord(y + 14)); r.drawText(p.t.c_str(), false, false); x += w; }
    }
    // the four data points of chart bar i (the info box): from the journal's flows and the chart's candles
    // (1.7.0) the read of chart bar i (its stop run c, or null): from its decided record, else what it collected so far (no ratio yet)
    std::vector<sspk::Line> readOf(S_& S, Ext& e, int i, RTARRAYI& times, const sspk::Call* c, long long curSid) {   // (review) curSid: only this session's records are read
        std::vector<sspk::Line> out; RTARRAY O(barOpen), C(barClose);
        if (i < 0 || (long)O.count <= i || (long)C.count <= i || !(e.tick > 0)) return out;
        const long long key = (long long)times[i]; sspk::Why w; sspk::WhyX r;
        const bool cur = ssh::sessionId(key + e.offS - S.spb) == curSid;
        std::map<long long, off::PaneBar>::const_iterator it = cur ? S.ser.bars.find(key) : S.ser.bars.end();
        if (!cur) {}   // an earlier session's candle: its record is not loaded (the read says so)
        else if (it != S.ser.bars.end()) { if (it->second.ok && !it->second.r.partial) { w = whyOfRec(it->second.r); r = whyXOf(e, S, it); } }
        else { std::map<long long, off::Acc>::const_iterator a = S.accs.find(key); if (a != S.accs.end() && a->second.events > 0 && key != S.firstBarKey) w = whyOfAcc(a->second); }
        const std::string when = ssh::clock12(key + e.offS);
        if (!w.ok) { sspk::Line t; t.push_back(sspk::Piece{ when, 1 }); t.push_back(sspk::Piece{ " \xB7 no order data for this candle", 3 }); out.push_back(t);
            sspk::srLines(out, c, c ? c->p : nullptr); return out; }   // (review) its stop run is still named
        const long long mv = std::llround((double)C[i] / e.tick) - std::llround((double)O[i] / e.tick);
        return sspk::whyRead(when, mv, w, r, c ? c->p : nullptr, c);
    }
    // (1.7.0) the why bar of a decided record (OrderFlowFeed.h Rec: hitC / addC / pullC per RESTING side, near price)
    static sspk::Why whyOfRec(const off::Rec& r) { return sspk::whyOf(r.hitC[off::BID], r.hitC[off::ASK], r.addC[off::BID], r.pullC[off::BID], r.addC[off::ASK], r.pullC[off::ASK]); }
    // a candle not decided yet, straight from what it collected (the same numbers its record will hold - Engine::numbers copies them)
    static sspk::Why whyOfAcc(const off::Acc& a) { return sspk::whyOf(a.hitC[off::BID], a.hitC[off::ASK], a.addC[off::BID], a.pullC[off::BID], a.addC[off::ASK], a.pullC[off::ASK]); }
    // its ratio: |net| vs the median |net| of the WHY_N decided candles before it IN THE SAME PART of its session (Asia / London / the day
    // session; partial / empty ones skipped): a restart reloads only this session's record, so an earlier session never counts - the same
    // ratio before and after a restart, and a day-open candle is not measured against the quiet overnight
    static sspk::WhyX whyXAt(const S_& S, std::map<long long, off::PaneBar>::const_iterator it, long long offS, int spb, const sspk::Mkt& M) {
        const long long sid = sspk::whyPart(it->first + offS, spb, M);
        std::vector<sspk::Why> prev; prev.reserve(sspk::WHY_N);
        std::map<long long, off::PaneBar>::const_iterator q = it;
        while (q != S.ser.bars.begin() && (int)prev.size() < sspk::WHY_N) {
            --q;
            if (sspk::whyPart(q->first + offS, spb, M) != sid) break;
            if (!q->second.ok || q->second.r.partial) continue;
            prev.push_back(whyOfRec(q->second.r));
        }
        return sspk::whyRatios(whyOfRec(it->second.r), prev);
    }
    static double whyRatioAt(const S_& S, std::map<long long, off::PaneBar>::const_iterator it, long long offS, int spb, const sspk::Mkt& M) { return whyXAt(S, it, offS, spb, M).net; }
    // the ratios kept per candle between draws (a decided candle's ratio never changes); dropped when the record set changes
    sspk::WhyX whyXOf(Ext& e, const S_& S, std::map<long long, off::PaneBar>::const_iterator it) {
        const int spb = S.spb > 0 ? S.spb : 180;
        const long long k0 = S.ser.bars.empty() ? LLONG_MIN : S.ser.bars.begin()->first, k1 = S.ser.bars.empty() ? LLONG_MIN : S.ser.bars.rbegin()->first;   // (review) + the record set's first / last candle
        if (e.whyMk != S.market) { e.whyMk = S.market; e.whyM = sspk::market(ssh::marketOf(S.market)); e.whyCache.clear(); }   // (review) the market's hours once (not per candle; the decider's may not be set yet after a restart)
        if (e.whyN != S.ser.bars.size() || e.whyF != S.finalized || e.whyOff != e.offS || e.whyK0 != k0 || e.whyK1 != k1 || e.whyCache.size() > 8000) { e.whyCache.clear(); e.whyN = S.ser.bars.size(); e.whyF = S.finalized; e.whyOff = e.offS; e.whyK0 = k0; e.whyK1 = k1; }
        std::map<long long, sspk::WhyX>::const_iterator c = e.whyCache.find(it->first); if (c != e.whyCache.end()) return c->second;
        const sspk::WhyX r = whyXAt(S, it, e.offS, spb, e.whyM); e.whyCache[it->first] = r; return r;
    }
    double whyRatioOf(Ext& e, const S_& S, std::map<long long, off::PaneBar>::const_iterator it) { return whyXOf(e, S, it).net; }
    static const COLOR C_GREEN_DIM = 0x001D6B3E, C_RED_DIM = 0x008A2F2F;   // (1.7.0) the limit-order part of a why bar (the mockup's dark green / red)
    void render(S_& S, Ext& e) {
        const std::string mkt = mktOf(S);
        const long count = getBarCount(); if (count < 2) return;
        RTARRAYI times(barDateTime); if ((long)times.count < count) return;
        if (e.jf.path.empty() && !mkt.empty() && S.spb > 0) {              // no order event yet (a restart): the session of the last candle
            struct tm t; std::memset(&t, 0, sizeof t);
            if (getLocaltime((RTDATE)times[(int)count - 1] - 1, &t)) { e.jf.path = ssh::journalPath(ssh::flexDir(), mkt, (int)S.spb, ssh::sessionOf(t));
                if (!e.haveOff) { e.offS = ssh::localOf(t) - ((long long)times[(int)count - 1] - 1); e.haveOff = true; } e.tick = S.tick; e.mkt = mkt; e.spb = (int)S.spb; }
        }
        if (pollDue(e)) e.jf.poll();
        ++e.drawn;
        RCT pane; pane.getPaneRect(false);
        int v0 = 0, v1 = 0; if (getVisibleBars(&v0, &v1) != RTX_OK) return; v0 = std::max(0, v0); v1 = std::min((int)count - 1, v1);
        const int top = pane.top + 4, bottom = pane.bottom - 2, ph = bottom - top; if (ph < 12) return;
        // (1.7.0) the layout: the why bars stand on the base line (the ratio labels above them), the stop-run dots + letters (2 lines) under it
        const bool strip = ph >= 60; const int base = strip ? bottom - 26 : bottom;
        const int rr = std::max(2, std::min(4, std::max(1, (int)getPixelsPerBar()) / 2 + 1));   // the dot radius
        const int labTop = strip ? top : top + 2 * rr + 3, main = base - labTop;   // (review) a short pane: the dots at the top, the bars and labels under them
        const int ppb = std::max(1, (int)getPixelsPerBar()), w = std::max(3, ppb * 7 / 10);
        const int wb = ppb >= 4 ? w : std::max(1, ppb - 1);          // the why bars never wider than the spacing (zoomed far out)
        FONT fl; fl.id = HELVETICA; fl.size = 10; fl.style = BOLD;
        const sspk::Journal& J = e.jf.J;
        const sspk::Call* latest = nullptr; long long latestEnd = LLONG_MIN;
        // ---- the why bars: the pane's own record of each candle of THIS session (a restart reloads only this session's); a candle not
        // decided yet (forming, or closed under 5 s ago) live from what it collected so far, no ratio ----
        const long long curSid = ssh::sessionId((long long)times[(int)count - 1] + e.offS - S.spb);
        struct VW { int i; sspk::Why w; double r; bool live; };
        std::vector<VW> vw; vw.reserve((size_t)std::max(0, v1 - v0 + 1)); long long mx = 1;
        for (int i = v0; i <= v1; ++i) {
            const long long key = (long long)times[i];
            if (ssh::sessionId(key + e.offS - S.spb) != curSid) continue;
            std::map<long long, off::PaneBar>::const_iterator it = S.ser.bars.find(key);
            VW x; x.i = i; x.r = -1; x.live = false;
            if (it != S.ser.bars.end()) { if (!it->second.ok || it->second.r.partial) continue; x.w = whyOfRec(it->second.r); x.r = whyRatioOf(e, S, it); }
            else { std::map<long long, off::Acc>::const_iterator a = S.accs.find(key);
                if (a == S.accs.end() || a->second.events <= 0 || key == S.firstBarKey) continue;
                x.w = whyOfAcc(a->second); x.live = true; }
            mx = std::max(mx, std::max(x.w.green(), x.w.red())); vw.push_back(x);
        }
        const double hh = std::max(4, main - 14);                     // room for a ratio label over the tallest bar
        long long nLab = 0, nLive = 0; double lastR = -1;
        if (!vw.empty()) off::fillFlat(this, pane.left, base, pane.right, base + 1, ssh::C_BORDER);   // the base line
        struct Lab { int cx, y; long long net; double r; };
        std::vector<Lab> labs;
        for (size_t n = 0; n < vw.size(); ++n) {
            const VW& x = vw[n]; PNT p; p.set(x.i, 0.0f, kBarCenter); const int x0 = p.h - wb / 2;
            auto seg = [&](int a, int b, long long v, int& y, COLOR col) { const int h = (int)std::lround(hh * (double)v / (double)mx); if (h <= 0) return; off::fillFlat(this, a, y - h, b, y, col); y -= h; };
            int yg = base, yr = base; const long long net = x.w.net();
            if (wb >= 4) { const int bw = (wb - 1) / 2;                  // two bars: green left, red right
                seg(x0, x0 + bw, x.w.mBuy, yg, ssh::C_GREEN); seg(x0, x0 + bw, x.w.lUp, yg, C_GREEN_DIM);
                seg(x0 + wb - bw, x0 + wb, x.w.mSell, yr, ssh::C_RED); seg(x0 + wb - bw, x0 + wb, x.w.lDn, yr, C_RED_DIM); }
            else if (net >= 0) { seg(x0, x0 + wb, x.w.mBuy, yg, ssh::C_GREEN); seg(x0, x0 + wb, x.w.lUp, yg, C_GREEN_DIM); }   // too narrow: the winning side only
            else { seg(x0, x0 + wb, x.w.mSell, yr, ssh::C_RED); seg(x0, x0 + wb, x.w.lDn, yr, C_RED_DIM); }
            if (x.live) { ++nLive; continue; }
            lastR = x.r;
            if (x.r >= sspk::WHY_SHOW && net != 0) { Lab l; l.cx = p.h; l.y = (net > 0 ? yg : yr) - 13; l.net = net; l.r = x.r; labs.push_back(l); }
        }
        {   // the ratio labels after all the bars (no bar paints over a label), inside the pane, never over the label before
            int lastTxtR = INT_MIN; setFont(fl);
            for (size_t n = 0; n < labs.size(); ++n) {
                const std::string t = sspk::fmtRatio(labs[n].r); const int tw = getTextWidth(t.c_str(), -1);
                int lx = labs[n].cx - tw / 2; lx = std::max(lx, (int)pane.left + 1); if (lx + tw > pane.right - 1) lx = pane.right - 1 - tw;
                if (lx <= lastTxtR + 2) continue;
                const int yt = std::max(labTop, labs[n].y); lastTxtR = lx + tw; ++nLab;
                setTextColor(labs[n].net > 0 ? ssh::C_GREEN : ssh::C_RED);
                RCT r; r.set(off::coord(lx), off::coord(yt), off::coord(lx + tw + 1), off::coord(yt + 12)); r.drawText(t.c_str(), false, false); }
        }
        e.whyBars = (long long)vw.size(); e.whyLabels = nLab; e.whyLive = nLive; e.whyLast = lastR;
        // ---- each shown stop run: a dot under its candle, its letters to the right (line 1 what spiked, line 2 its type) ----
        // (review) the dot always on ITS candle; the letters after all the dots, each only up to the next dot (no room = no letters, the dot stays)
        struct Dot { int x; COLOR col; std::string l1, l2; };
        std::vector<Dot> dots;
        for (int i = v0; i <= v1; ++i) {
            const long long k = (long long)times[i] + e.offS;
            for (int sd = 1; sd >= -1; sd -= 2) {
                std::map<std::pair<int, long long>, sspk::Call>::const_iterator it = J.calls.find(std::make_pair(sd, k));
                if (it == J.calls.end() || !sspk::shown(J, it->second)) continue;      // only a CONFIRMED stop run is drawn; (1.4.0) with its pivot, one per pivot
                const sspk::Call& c = it->second;
                if (c.confEnd > latestEnd) { latestEnd = c.confEnd; latest = &c; }
                PNT p; p.set(i, 0.0f, kBarCenter); Dot d; d.x = p.h; d.col = sd > 0 ? ssh::C_RED : ssh::C_GREEN;
                if (strip) sspk::stripOf(c, d.l1, d.l2);
                if (!dots.empty() && dots.back().x == d.x) continue;              // both sides on one candle: the first one (a buy-stop run) keeps the slot
                dots.push_back(d);
            }
        }
        const int dcy = strip ? base + 7 : top + rr + 1;
        for (size_t n = 0; n < dots.size(); ++n) { const Dot& d = dots[n];
            setPen(d.col, 1, P_SOLID); { CBRUSH bb(d.col, PAT_SOLID); bb.set(); RCT o; o.set(off::coord(d.x - rr), off::coord(dcy - rr), off::coord(d.x + rr + 1), off::coord(dcy + rr + 1)); o.drawOval(DRAW_OPAQUE); }
            { CBRUSH hb(d.col, PAT_HOLLOW); hb.set(); } }                    // (review) the brush back to hollow for whatever draws next
        if (strip) { setFont(fl); int lastStripR = INT_MIN;
            for (size_t n = 0; n < dots.size(); ++n) { const Dot& d = dots[n];
                const int w1 = d.l1.empty() ? 0 : getTextWidth(d.l1.c_str(), -1), w2 = d.l2.empty() ? 0 : getTextWidth(d.l2.c_str(), -1), ww = std::max(w1, w2);
                const int tx = std::max(d.x + rr + 4, lastStripR + 4), lim = n + 1 < dots.size() ? dots[n + 1].x - rr - 3 : (int)pane.right - 2;
                if (ww <= 0 || tx + ww > lim) continue;
                lastStripR = tx + ww; setTextColor(d.col);
                if (w1 > 0) { RCT r; r.set(off::coord(tx), off::coord(base + 1), off::coord(tx + w1 + 1), off::coord(base + 13)); r.drawText(d.l1.c_str(), false, false); }
                if (w2 > 0) { RCT r; r.set(off::coord(tx), off::coord(base + 13), off::coord(tx + w2 + 1), off::coord(base + 25)); r.drawText(d.l2.c_str(), false, false); } } }
        // THE READ (Rassul 10:04 "the price bar is what happened and the indicator explains why and how it happened"): the box right of the
        // last visible candle reads the candle under the mouse, else the latest shown stop run - what, why, the book, how, the stop run + its pace
        std::vector<sspk::Line> lines; COLOR side = ssh::C_WHITE;
        int rb = S.hov.hover.bar; const sspk::Call* rc = nullptr;
        if (rb < 0 || rb >= count) { rb = -1; if (latest) { rb = ssh::barOfLocal(times, (int)count, e.offS, latest->srEnd); rc = latest; } }
        else for (int sd = 1; sd >= -1 && !rc; sd -= 2) { std::map<std::pair<int, long long>, sspk::Call>::const_iterator it = J.calls.find(std::make_pair(sd, (long long)times[rb] + e.offS)); if (it != J.calls.end() && sspk::shown(J, it->second)) rc = &it->second; }
        if (rb >= 0 && rb < count) lines = readOf(S, e, rb, times, rc, curSid);
        if (rc) side = rc->side > 0 ? ssh::C_RED : ssh::C_GREEN;
        if (!lines.empty()) {
            FONT fp; fp.id = HELVETICA; fp.size = 10; fp.style = PLAIN; FONT fb = fp; fb.style = BOLD;
            // (review) the box fits the pane: a line too wide loses its last pieces, too many lines drop Book, then Pace, then How (the header,
            // Why and the stop-run line stay)
            const int lh = 14, maxW = std::max(60, (int)(pane.right - pane.left) - 8) - 14, maxN = std::max(1, ((int)(pane.bottom - pane.top) - 8) / lh);
            for (const char* drop : { "Book: ", "Pace: ", "How: ", "Why: " }) { if ((int)lines.size() <= maxN) break;   // (review) Why goes before the stop-run line
                for (size_t i = 0; i < lines.size(); ++i) if (!lines[i].empty() && lines[i][0].t == drop) { lines.erase(lines.begin() + (long)i); break; } }
            if ((int)lines.size() > maxN) { std::vector<sspk::Line> keep; keep.push_back(lines[0]);   // the header, then the stop-run line if there is one
                for (size_t i = 1; i < lines.size() && keep.size() < (size_t)maxN; ++i) if (!lines[i].empty() && lines[i][0].t.compare(0, 2, "SR") == 0) keep.push_back(lines[i]);
                for (size_t i = 1; i < lines.size() && keep.size() < (size_t)maxN; ++i) if (lines[i].empty() || lines[i][0].t.compare(0, 2, "SR") != 0) keep.push_back(lines[i]);
                keep.resize(std::min(keep.size(), (size_t)maxN)); lines.swap(keep); }
            auto isLabel = [](const std::string& t) { std::string u = t; while (!u.empty() && u.back() == ' ') u.pop_back(); while (!u.empty() && u[0] == ' ') u.erase(0, 1);
                return u.empty() || u == "\xB7" || u.back() == ':' || u == "\xB7 bids" || u == "\xB7 offers"; };
            for (size_t i = 0; i < lines.size(); ++i) { bool cut = false;
                while (lines[i].size() > 1 && lineW(lines[i], fp, fb) > maxW) { lines[i].pop_back(); cut = true; }
                while (cut && lines[i].size() > 1 && isLabel(lines[i].back().t)) lines[i].pop_back(); }   // (review) no trailing " \xB7 " or a label without its value
            for (size_t i = lines.size(); i-- > 1;) if (lines[i].size() == 1 && isLabel(lines[i][0].t)) lines.erase(lines.begin() + (long)i);
            int bw = 0; for (size_t i = 0; i < lines.size(); ++i) bw = std::max(bw, lineW(lines[i], fp, fb));
            const int bh = (int)lines.size() * lh + 8; bw += 14;
            PNT pl; pl.set(v1, 0.0f, kBarCenter); int x = pl.h + ppb / 2 + 18;
            if (x + bw > pane.right - 4) x = pane.right - 4 - bw;
            if (x < pane.left + 2) x = pane.left + 2;
            int y = pane.top + 2; if (y + bh > pane.bottom) y = std::max((int)pane.top, (int)pane.bottom - bh);
            off::fillFlat(this, x, y, x + bw, y + bh, ssh::C_BOX_BG);
            off::fillFlat(this, x, y, x + bw, y + 1, ssh::C_BORDER); off::fillFlat(this, x, y + bh - 1, x + bw, y + bh, ssh::C_BORDER);
            off::fillFlat(this, x, y, x + 1, y + bh, ssh::C_BORDER); off::fillFlat(this, x + bw - 1, y, x + bw, y + bh, ssh::C_BORDER);
            for (size_t i = 0; i < lines.size(); ++i) drawLine(lines[i], x + 7, y + 4 + (int)i * lh, side, fp, fb);
        }
        if (!e.note.empty() || mkt.empty()) { FONT fp; fp.id = HELVETICA; fp.size = 10; fp.style = PLAIN; setFont(fp); const std::string t = mkt.empty() ? "market not supported (" + S.market + ")" : e.note; setTextColor(ssh::C_GRAY); RCT rr; rr.set(off::coord(pane.left + 6), off::coord(pane.top + 2), off::coord(pane.left + 6 + getTextWidth(t.c_str(), -1)), off::coord(pane.top + 16)); rr.drawText(t.c_str(), false, false); }
    }
};

int cppExtension::init(void)    { return RTX_OK; }
int cppExtension::done(void)    { static_cast<StopSpikePane*>(this)->stopAll(); static_cast<StopSpikePane*>(this)->release(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<StopSpikePane*>(this)->stopAll(); static_cast<StopSpikePane*>(this)->release(); return RTX_OK; }
int cppExtension::setup(void)   { return RTX_OK; }
int cppExtension::calc(int)     { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); static_cast<StopSpikePane*>(this)->ssCalc(); return RTX_OK; }

extern "C" cppExtension* CreateExtension(void) {
    StopSpikePane* p = new StopSpikePane();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | NO_UI | TRACK_MOUSE);                     // its own pane, draws itself; the mouse picks the candle the box reads
    p->setExtendedFlags(CALL_CONTINUOUSLY);                              // the order feed keeps coming while no trade prints
    p->setDescription("LRA Stop Spike - confirmed stop runs at key levels (market-by-order feed). Every candle: its WHY bars - green = buyers hit + bids added / offers pulled near price, red = sellers hit + offers added / bids pulled (solid = market orders, dark = limit orders), the ratio vs the last 20 candles of the same part of the session from 3.0x. Each confirmed stop run: a dot under its candle (red = buy stops run at a high, green = sell stops run at a low) and two lines of letters next to it - what spiked (S speed, B burst, T stops swept, Y tiny stops, V volume 99+) and its type (L big lots, W big sweep, A absorbed burst, C crowded tiny stops, K stop cascade, F fast push). The box: the read of the stop run under the mouse (or the latest one), or the why and the four data points of the candle under the mouse. Shown only once confirmed; never repainted. lsStopSpikeMarks puts SR / SRc and c on the price chart.");
    p->setVersion("1.7.2");
    return p;
}

#else   // ---------------------------------------------------------------- SS_MARKS: the price-chart half
struct SmState {
    std::string mkt; int spb = 0; long long checkMs = -1; std::vector<ssh::JFile> files;
    struct Box { int l, t, r, b; }; std::vector<Box> labels;
};
inline long long smSteadyMs() {
#if defined(_WIN32)
    return (long long)GetTickCount64();
#else
    return (long long)std::time(nullptr) * 1000;
#endif
}
class StopSpikeMarks : public cppExtension {
public:
    SS_SAFE_DIALOG(StopSpikeMarks, "StopSpikeMarks")
    HostSlot<SmState> slot_;
    virtual int parmsLoadBody(void) { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    void refresh(SmState& s, RTDATE lastStamp);
    void mark(SmState& s, const std::string& t, int bar, double px, bool above, COLOR c);
};
// the journals of today's session and the one before (a stat every 2 s; append-only reads)
void StopSpikeMarks::refresh(SmState& s, RTDATE lastStamp) {
    const long long now = smSteadyMs(); if (now - s.checkMs < 2000 && now >= s.checkMs) return; s.checkMs = now;
    const std::string flex = ssh::flexDir(); std::vector<std::string> want;
    for (int d = 0; d < 5 && want.size() < 2; ++d) {
        struct tm t; std::memset(&t, 0, sizeof t); if (!getLocaltime((RTDATE)((long long)lastStamp - 1 - (long long)d * 86400), &t)) break;
        const std::string p = ssh::journalPath(flex, s.mkt, s.spb, ssh::sessionOf(t)); long long mt = 0, sz = 0;
        if (std::find(want.begin(), want.end(), p) == want.end() && ssh::stat2(p, mt, sz)) want.push_back(p);
    }
    for (size_t k = s.files.size(); k-- > 0;) if (std::find(want.begin(), want.end(), s.files[k].path) == want.end()) s.files.erase(s.files.begin() + (long)k);
    for (size_t i = 0; i < want.size(); ++i) { bool have = false; for (size_t k = 0; k < s.files.size(); ++k) if (s.files[k].path == want[i]) { have = true; s.files[k].poll(); }
        if (!have) { s.files.push_back(ssh::JFile()); s.files.back().path = want[i]; s.files.back().poll(); } }
}
void StopSpikeMarks::mark(SmState& s, const std::string& t, int bar, double px, bool above, COLOR c) {
    FONT f; f.id = HELVETICA; f.size = 10; f.style = BOLD; setFont(f);
    PNT p; p.set(bar, (float)px, kBarCenter); const int tw = getTextWidth(t.c_str(), -1);
    int y = above ? p.v - 15 : p.v + 3; const int x = p.h - tw / 2;
    for (int k = 0; k < 3; ++k) { bool hit = false; for (size_t i = 0; i < s.labels.size(); ++i) { const SmState::Box& o = s.labels[i]; if (x < o.r && x + tw > o.l && y < o.b && y + 13 > o.t) { hit = true; break; } }
        if (!hit) break;
        y += above ? -13 : 13; }
    SmState::Box b = { x, y, x + tw, y + 13 }; s.labels.push_back(b);
    setTextColor(c); RCT r; r.set(ssh::coord(x), ssh::coord(y), ssh::coord(x + tw + 1), ssh::coord(y + 13)); r.drawText(t.c_str(), false, false);
}
int StopSpikeMarks::draw(void) {
    LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    SmState* sp = slot_.get(this, false); if (!sp) return RTX_OK; SmState& s = *sp;   // created in calc only (a state made in draw is not kept by IRT)
    try {
        char rb[64]; std::memset(rb, 0, sizeof rb); const char* rs = getRootSymbol(rb); const char* sy = getSymbol();
        s.mkt = ssh::marketOf(rs ? rs : "", sy ? sy : ""); s.spb = getSecondsPerBar(); if (s.mkt.empty() || s.spb <= 0) return RTX_OK;
        const long count = getBarCount(); if (count < 2) return RTX_OK;
        RTARRAYI times(barDateTime); RTARRAY H(barHigh), L(barLow); if ((long)times.count < count || (long)H.count < count || (long)L.count < count) return RTX_OK;
        refresh(s, (RTDATE)times[(int)count - 1]);
        long long offS = 0; if (!ssh::offsetOf(this, (RTDATE)times[(int)count - 1] - 1, offS)) return RTX_OK;
        int v0 = 0, v1 = 0; if (getVisibleBars(&v0, &v1) != RTX_OK) return RTX_OK; v0 = std::max(0, v0); v1 = std::min((int)count - 1, v1);
        const long long first = (long long)times[v0] + offS, last = (long long)times[v1] + offS;
        s.labels.clear();
        for (size_t fi = 0; fi < s.files.size(); ++fi) {
            const sspk::Journal& J = s.files[fi].J;
            for (std::map<std::pair<int, long long>, sspk::Call>::const_iterator it = J.calls.begin(); it != J.calls.end(); ++it) {
                const sspk::Call& c = it->second; if (!sspk::shown(J, c) || c.srEnd < first || c.srEnd > last + 3600) continue;
                const bool hi = c.side > 0; const COLOR col = hi ? ssh::C_RED : ssh::C_GREEN;
                const int b = ssh::barOfLocal(times, (int)count, offS, c.srEnd); if (b < 0) continue;
                mark(s, c.tb == 0 ? "SRc" : "SR", b, hi ? (double)H[b] : (double)L[b], hi, col);
                if (c.tb > 0) { const int cb = ssh::barOfLocal(times, (int)count, offS, c.confEnd); if (cb >= 0) mark(s, "c", cb, hi ? (double)H[cb] : (double)L[cb], hi, col); }
            }
        }
    } catch (...) {}
    return RTX_OK;
}
int cppExtension::init(void)    { return RTX_OK; }
int cppExtension::done(void)    { return RTX_OK; }
int cppExtension::destroy(void) { static_cast<StopSpikeMarks*>(this)->slot_.release(this); return RTX_OK; }
int cppExtension::setup(void)   { return RTX_OK; }
int cppExtension::calc(int)     { static_cast<StopSpikeMarks*>(this)->slot_.get(static_cast<StopSpikeMarks*>(this), true); return RTX_OK; }
extern "C" cppExtension* CreateExtension(void) {
    StopSpikeMarks* p = new StopSpikeMarks();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | FRONT_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE);
    p->setDescription("LRA Stop Spike marks (price chart) - SR over the high (under the low) of each CONFIRMED stop-run candle lsStopSpike decided from the order feed, SRc when the candle confirmed itself, c on the confirming candle. Red = buy stops run at a high, green = sell stops run at a low. Never repainted.");
    p->setVersion("1.7.2");
    return p;
}
#endif
