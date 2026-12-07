// SweepDivHost.h 1.0.0 (2026-12-01, Rassul 19:18 CT "build both") - the IRT host shared by lsMFI (MoneyFlow.cpp) and lsMOM (Momentum.cpp).
// The including .cpp defines SWD_KIND (swd::MFI / swd::MOM), SWD_NAME ("MFI" / "MOM"), SWD_CLASS, SWD_TITLE and SWD_VERSION, after the
// windows.h -> irtsdk.h includes. All rules live in SweepDiv.h (SDK-free, tests_swd). Its own pane; MFI axis 0 - 100, MOM the visible range
// (the line is laid out by SweepDiv.h itself; scale() returns 0 - 100 for both so IRT's own axis never fights it). Decisions are taken on
// closed candles, recorded in lsFlexLevels\<NAME>\dv-<MKT>-<spb>.txt and redrawn from the record (never repainted); the forming candle's
// value is drawn live. No settings (NO_UI), no hovers, no text on the chart.
#include "SweepDiv.h"
#include "BannerBoard.h"   // (1.7.0 MFI) bb::bbGet - lsSweepCobZig's Rly / Cob waves (LRA_RLW_)
#include "MarketKey.h"
#include "HostSlot.h"
#ifndef LSPERF_PLUGIN
  #define LSPERF_PLUGIN SWD_NAME
#endif
#include "PerfGuard.h"
#include "SettingsGuard.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include <sys/stat.h>
#if defined(_WIN32)
#include <direct.h>
#define SWD_SEP "\\"
#else
#define SWD_SEP "/"
#endif

static long long swdMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static std::string swdFlex() { const char* up = std::getenv("USERPROFILE"); return up && *up ? std::string(up) + SWD_SEP "InvestorRT" SWD_SEP "rtx" SWD_SEP "lsFlexLevels" : std::string(); }
static bool swdPublish(const std::string& path, const std::string& text) {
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
static bool swdRead(const std::string& path, std::string& out) {   // bounded read (256 KiB)
    std::ifstream f(path.c_str(), std::ios::binary); if (!f) return false;
    std::string s; s.resize(262144); f.read(&s[0], 262144); s.resize((size_t)f.gcount()); out.swap(s); return true;
}
static short swdC(int v) { return (short)(v < -32000 ? -32000 : v > 32000 ? 32000 : v); }

static const bool SWD_LIVE = true;   // (1.5.0) false = the 1.4.0 rule: decided on closed candles only (the waiting sweep still coloured)
struct SWDState {
    std::string mkt, sym; int spb = 0; bool keyed = false;
    std::vector<swd::Bar> B; int off = 0;                   // the closed candles fed (chart index = off + i)
    long long lastT = 0; int lastN = 0;                     // the newest closed candle seen (recompute only when it changes)
    swd::Result R; std::map<long long, swd::Div> rec;       // the engine's last run; the record (file + new decisions)
    std::string dvPath, statusPath, statusBody; long long statusCk = -1; int segs = 0, runs = 0;
    // (1.5.0, Rassul 2026-12-02 05:26 CT "show the signals live and repaint them as needed") the run with the FORMING candle as if closed: its
    // decisions (a reclaim on the forming candle) and its waiting sweep colour the line live; never recorded. Rebuilt when the forming candle
    // changed, at most twice a second.
    swd::Result RL; std::map<long long, swd::Div> liveRec; bool liveOk = false; long long liveMs = -100000; swd::Bar liveBar; int liveN = -1;
    std::string pbwText; std::vector<swd::PbWave> pbw; long long pbwMs = -1; int pbDivs = 0;   // (1.7.0 SweepDiv) Price Wave's pullbacks for the pullback divergence
    std::string rlwText; std::vector<swd::RlWave> rlw; bool rlwOk = false; long long rlwMs = -1; int dots = 0;   // (1.7.0 MFI) the shared Rly / Cob waves (parsed only when the text changed) and the dots drawn
};

class SWD_CLASS : public cppExtension {
public:
    SS_SAFE_DIALOG(SWD_CLASS, SWD_NAME)
    SWD_CLASS() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    virtual int scale(int, int, double* dMin, double* dMax) { if (dMin) *dMin = 0.0; if (dMax) *dMax = 100.0; return RTX_OK; }
    HostSlot<SWDState> slot_;
    void clear() { slot_.release(this); }
    void pump();
    bool identify(SWDState& S);
    bool feed(SWDState& S);
    void liveRun(SWDState& S);
    void status(SWDState& S, long long now);
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
int cppExtension::done(void) { static_cast<SWD_CLASS*>(this)->clear(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<SWD_CLASS*>(this)->clear(); return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); SWD_CLASS* me = static_cast<SWD_CLASS*>(this); try { me->pump(); } catch (...) {} return RTX_OK; }

bool SWD_CLASS::identify(SWDState& S) {
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); std::string mkt = rs ? rs : "";
    for (char& c : mkt) if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = '_';
    const char* sy = getSymbol(); const std::string sym = sy ? sy : "";
    int spb = getSecondsPerBar(); if (spb < 0) spb = 0;
    if (mkt.empty() || spb <= 0) return false;
    if (!S.keyed || mkt != S.mkt || sym != S.sym || spb != S.spb) {
        S = SWDState(); S.mkt = mkt; S.sym = sym; S.spb = spb; S.keyed = true;
        const std::string d = swdFlex(), mk = mkey::norm(mkt);
        if (!d.empty()) {
            const std::string dir = d + SWD_SEP + SWD_NAME;
#if defined(_WIN32)
            _mkdir(dir.c_str());
#endif
            S.dvPath = dir + SWD_SEP "dv-" + mk + "-" + std::to_string(spb) + ".txt";
            S.statusPath = dir + SWD_SEP "status-" + mk + "-" + std::to_string(spb) + ".txt";
            std::string txt; if (swdRead(S.dvPath, txt)) swd::dvParse(txt, mk, spb, S.rec);   // earlier decisions stay as they were
        }
    }
    return true;
}

// the closed candles (newest MAX_BARS); true when a new closed candle arrived (or the history changed)
// (1.5.0) the forming candle walked as if closed (the record is untouched)
void SWD_CLASS::liveRun(SWDState& S) {
    if (!SWD_LIVE) { S.liveOk = false; return; }
    const long n = getBarCount(); if (n < 2 || S.B.empty()) { S.liveOk = false; return; }
    RTARRAYI times(barDateTime), vol(barVolume); RTARRAY op(barOpen), hi(barHigh), lo(barLow), cl(barClose); const int f = (int)n - 1;
    if ((long)times.count < n || (long)op.count < n || (long)hi.count < n || (long)lo.count < n || (long)cl.count < n) { S.liveOk = false; return; }
    swd::Bar b; b.t = (long long)times[f]; b.o = op[f]; b.h = hi[f]; b.l = lo[f]; b.c = cl[f]; b.v = (long)vol.count >= n ? (double)vol[f] : 0.0;
    { struct tm t; std::memset(&t, 0, sizeof t); if (getLocaltime((RTDATE)times[f], &t)) { b.days = svl::daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday); b.endSec = t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec; } }
    if (!swd::fin(b.o) || !swd::fin(b.h) || !swd::fin(b.l) || !swd::fin(b.c) || b.h < b.l || b.t <= S.B.back().t) { S.liveOk = false; return; }
    if (!swd::fin(b.v) || b.v < 0) b.v = 0;
    const bool same = S.liveN == (int)S.B.size() && b.t == S.liveBar.t && b.h == S.liveBar.h && b.l == S.liveBar.l && b.c == S.liveBar.c && b.o == S.liveBar.o && b.v == S.liveBar.v;
    if (same) return;
    const long long now = swdMs(); if (S.liveN == (int)S.B.size() && now - S.liveMs < 500 && now >= S.liveMs) return;
    std::vector<swd::Bar> B = S.B; B.push_back(b);
    int om = -1, cm = -1; const std::string mk = mkey::norm(S.mkt); if (!svl::rthOf(mk.c_str(), om, cm)) { om = -1; cm = -1; }
    S.RL = swd::run(B, SWD_KIND, S.spb, om, cm, S.mkt, (int)B.size() - 1 - swd::RECLAIM);   // (1.6.0) + the market for the Price Wave Rly context; (review 2026-12-07) only the last RECLAIM + 1 sweep candles
    S.liveRec.clear();   // (MFI 1.9.1 / MOM 1.8.1, review 2026-12-07) restored: the comment above had swallowed it, so a forming-candle mark that
                         // stopped qualifying stayed drawn
    for (const swd::Div& d : S.RL.decided) { const long long k = swd::dvKey(d); if (!S.rec.count(k)) S.liveRec[k] = d; }
    S.liveOk = true; S.liveMs = now; S.liveBar = b; S.liveN = (int)S.B.size();
}
bool SWD_CLASS::feed(SWDState& S) {
    const long n = getBarCount(); if (n < 2) return false;
    RTARRAYI times(barDateTime), vol(barVolume); RTARRAY op(barOpen), hi(barHigh), lo(barLow), cl(barClose);
    if ((long)times.count < n || (long)op.count < n || (long)hi.count < n || (long)lo.count < n || (long)cl.count < n) return false;
    const int closed = (int)n - 1;
    const long long lastT = (long long)times[closed - 1];
    if (lastT == S.lastT && closed == S.lastN) return false;
    S.lastT = lastT; S.lastN = closed;
    S.off = std::max(0, closed - swd::MAX_BARS); S.B.clear(); S.B.reserve((size_t)(closed - S.off));
    for (int i = S.off; i < closed; ++i) {
        swd::Bar b; b.t = (long long)times[i]; b.o = op[i]; b.h = hi[i]; b.l = lo[i]; b.c = cl[i]; b.v = (long)vol.count >= n ? (double)vol[i] : 0.0;
        { struct tm t; std::memset(&t, 0, sizeof t); if (getLocaltime((RTDATE)times[i], &t)) { b.days = svl::daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday); b.endSec = t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec; } }   // (1.2.0) for the session VWAP
        if (!swd::fin(b.o) || !swd::fin(b.h) || !swd::fin(b.l) || !swd::fin(b.c) || b.h < b.l) continue;
        if (!swd::fin(b.v) || b.v < 0) b.v = 0;
        S.B.push_back(b);
    }
    return true;
}

void SWD_CLASS::status(SWDState& S, long long now) {
    if (S.statusPath.empty()) return;
    if (S.statusCk >= 0 && now - S.statusCk < 30000 && now >= S.statusCk) return;   // at most every 30 s, only on change
    S.statusCk = now;
    const std::string body = swd::statusText(std::string(SWD_NAME) + " " + SWD_VERSION, mkey::norm(S.mkt), S.sym, S.spb, (int)S.B.size(), S.rec.size(), S.R.live, S.segs) + "RUNS," + std::to_string(S.runs) + "\n";
    if (body == S.statusBody) return;
    S.statusBody = body; swdPublish(S.statusPath, body);
}

void SWD_CLASS::pump() {
    SWDState* S = slot_.get(this, true); if (!S) return;
    if (!identify(*S)) return;
    if (feed(*S)) {
        { int om = -1, cm = -1; const std::string mk = mkey::norm(S->mkt); if (!svl::rthOf(mk.c_str(), om, cm)) { om = -1; cm = -1; }
          S->R = swd::run(S->B, SWD_KIND, S->spb, om, cm, S->mkt); } ++S->runs;   // (1.2.0) + the session VWAP filter
        bool changed = false;
        for (const swd::Div& d : S->R.decided) { const long long k = swd::dvKey(d); if (!S->rec.count(k)) { S->rec[k] = d; changed = true; } }
        while (S->rec.size() > 4000) { S->rec.erase(S->rec.begin()); changed = true; }
        if (changed && !S->dvPath.empty()) swdPublish(S->dvPath, swd::dvText(mkey::norm(S->mkt), S->spb, S->rec));
        S->liveN = -1;   // (1.5.0) a new closed candle: the live run again
    }
    try { liveRun(*S); } catch (...) { S->liveOk = false; }
    status(*S, swdMs());
}

int SWD_CLASS::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    SWDState* S = slot_.get(this, false);
    if (!S || !S->keyed || S->B.size() < 2) return RTX_OK;
    try {
        const long n = getBarCount(); if (n < 2) return RTX_OK;
        RCT pane; pane.getPaneRect(false);
        int vs = 0, ve = (int)n - 1; if (getVisibleBars(&vs, &ve) != RTX_OK) { vs = 0; ve = (int)n - 1; }
        // the closed candles + the forming one (drawn live, decided nothing)
        std::vector<swd::Bar> B = S->B;
        { RTARRAYI times(barDateTime), vol(barVolume); RTARRAY op(barOpen), hi(barHigh), lo(barLow), cl(barClose); const int f = (int)n - 1;
          if ((long)times.count >= n && (long)op.count >= n && (long)hi.count >= n && (long)lo.count >= n && (long)cl.count >= n) {
              swd::Bar b; b.t = (long long)times[f]; b.o = op[f]; b.h = hi[f]; b.l = lo[f]; b.c = cl[f]; b.v = (long)vol.count >= n ? (double)vol[f] : 0.0;
              if (swd::fin(b.o) && swd::fin(b.h) && swd::fin(b.l) && swd::fin(b.c) && b.h >= b.l && (B.empty() || b.t > B.back().t)) { if (!swd::fin(b.v) || b.v < 0) b.v = 0; B.push_back(b); } } }
        const std::vector<double> I = swd::osc(B, SWD_KIND);
        std::map<long long, swd::Div> recAll = S->rec; if (S->liveOk) recAll.insert(S->liveRec.begin(), S->liveRec.end());   // (1.5.0) + the forming candle's decisions
#ifdef SWD_PULL_ONLY
        std::vector<int> col(B.size(), 0);   // (lsMFI 1.9.0, Rassul 2026-12-05 11:33-11:40 CT "update the indicator to only look for pullback type divergences ... i dont need dots or anything else", "ive been talking about MFI all this time") no sweep divergence colours
        (void)recAll;
#else
        std::vector<int> col = swd::colours(B, recAll, S->liveOk ? S->RL.live : S->R.live);
#endif
#ifndef SWD_NO_PULL   // (lsMOM 1.8.0) Momentum back to its 1.6.0 sweep colours: no pullback divergence
        {   // (1.7.0 SweepDiv) pullback divergence from lsSweepCobZig's pullbacks (LRA_PBW_), parsed only when the text changes, dropped when stale
            std::string txt; const char* sy = getSymbol(); const char* cl = getChartLabel();
            if (sy && cl && bb::bbGet(bb::key("LRA_PBW_", sy, getSecondsPerBar(), cl), txt)) {
                if (txt != S->pbwText) { S->pbwText = txt; std::vector<swd::PbWave> w; if (!swd::parsePbw(txt, -1, w)) w.clear(); S->pbw.swap(w);
                    long long ms = -1; const size_t b0 = txt.find('|'); if (b0 == std::string::npos || !swd::num(txt.substr(0, b0), ms)) ms = -1; S->pbwMs = ms; }
                const long long now = swdMs(); if (S->pbwMs < 0 || now < S->pbwMs || now - S->pbwMs > swd::RLW_FRESH_MS) S->pbw.clear();
            } else { S->pbwText.clear(); S->pbw.clear(); S->pbwMs = -1; }
            if (!S->pbw.empty()) { const std::vector<swd::PbDiv> PD = swd::pullDiv(B, I, S->pbw); swd::applyPullDiv(col, PD); S->pbDivs = (int)PD.size(); } else S->pbDivs = 0; }
#endif
        // chart index of B[i]: the fed candles map 1:1 from off unless a candle was skipped - look them up by time
        std::vector<int> idx(B.size(), -1); { RTARRAYI times(barDateTime); if ((long)times.count >= n) { int j = S->off; for (size_t i = 0; i < B.size(); ++i) { while (j < (int)n && (long long)times[j] < B[i].t) ++j; if (j < (int)n && (long long)times[j] == B[i].t) idx[i] = j; } } }
        int first = (int)B.size(), last = -1; for (size_t i = 0; i < B.size(); ++i) if (idx[i] >= vs && idx[i] <= ve) { first = std::min(first, (int)i); last = std::max(last, (int)i); }
        if (last < 0) return RTX_OK;
        swd::View v; v.l = pane.left; v.t = pane.top + 2; v.r = pane.right; v.b = pane.bottom - 2; v.first = first; v.last = last;
        v.X = [this, &idx](int i) { PNT p; p.set(idx[(size_t)i] < 0 ? 0 : idx[(size_t)i], 0.0f, kBarCenter); return (double)p.h; };
        const std::vector<swd::Seg> P = swd::layout(I, col, SWD_KIND, v);
        S->segs = (int)P.size();
        const int L = pane.left, T = pane.top, R = pane.right, Bt = pane.bottom;
        for (const swd::Seg& s : P) {
            const int x0 = std::max(L, std::min(R, s.x0)), x1 = std::max(L, std::min(R, s.x1)), y0 = std::max(T, std::min(Bt, s.y0)), y1 = std::max(T, std::min(Bt, s.y1));
            setPen((COLOR)s.col, (short)s.width, P_SOLID);
            PNT q0; q0.set(0, 0.0f); q0.h = swdC(x0); q0.v = swdC(y0); q0.setDrawPosition();
            PNT q1; q1.set(0, 0.0f); q1.h = swdC(x1); q1.v = swdC(y1); q1.drawLineTo();
        }
#ifndef SWD_PULL_ONLY   // (lsMFI 1.9.0) no dots
        if (SWD_KIND == swd::MFI) {   // (1.7.0, Rassul 2026-12-04 12:01-12:04 CT) a dot on the MFI extreme against each Price Wave Rly / Cob wave: bearish = the highest, bullish = the lowest
            S->dots = 0; std::string txt; const char* sy = getSymbol(); const char* cl = getChartLabel();
            if (sy && cl && bb::bbGet(bb::key("LRA_RLW_", sy, getSecondsPerBar(), cl), txt)) {
                if (txt != S->rlwText) { S->rlwText = txt; std::vector<swd::RlWave> w; S->rlwOk = swd::parseRlw(txt, -1, w); S->rlw.swap(w);   // parsed only when the text changed
                    long long ms = -1; const size_t b0 = txt.find('|'); if (!S->rlwOk || b0 == std::string::npos || !swd::num(txt.substr(0, b0), ms)) { ms = -1; S->rlw.clear(); } S->rlwMs = ms; }
                const long long now = swdMs(); if (S->rlwMs < 0 || now < S->rlwMs || now - S->rlwMs > swd::RLW_FRESH_MS) S->rlw.clear();   // the Price Wave left the chart: no dots
            } else { S->rlwText.clear(); S->rlw.clear(); S->rlwMs = -1; }
            if (!S->rlw.empty()) {
                const std::vector<swd::WDot> D = swd::waveDots(B, I, S->rlw);
                for (const swd::WDot& d : D) { if (d.i < first || d.i > last) continue;
                    const int x = (int)std::lround(v.X(d.i)), y = v.t + (int)std::lround((100.0 - I[(size_t)d.i]) / 100.0 * (double)(v.b - v.t)); if (x < L || x > R || y < T || y > Bt) continue;
                    const COLOR c = (COLOR)(d.dir > 0 ? swd::C_GREEN : swd::C_RED);
                    setPen(c, 1, P_SOLID); CBRUSH bb2(c, PAT_SOLID); bb2.set(); RCT o; o.set(swdC(x - 4), swdC(y - 4), swdC(x + 5), swdC(y + 5)); o.drawOval(DRAW_OPAQUE); ++S->dots; } }
        }
#endif
    } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    SWD_CLASS* p = new SWD_CLASS();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | NO_UI);                                    // its own pane, draws itself; no hovers, no settings
    p->setDescription(SWD_TITLE);
    swdStamp(p);   // the .cpp's setVersion literal
    return p;
}
