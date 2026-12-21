/********************************************************************************
 *  OptionsProfile.cpp  --  Investor/RT RTX extension  lsOptionsProfile  "Options Profile"  2.0.0  (2026-12-20)
 *
 *  2.0.0 - THE OPTIONS PROFILE ON THE LEFT (Rassul 2026-12-20 12:34 CT "im thinking of having a seperate options profile on the left side of
 *  the chart that will have the CR and PS bades and info", 15:38 "just use one color ... zone needs to be tigher", 15:41 "extend zone", 15:54
 *  "just remove we will just keep it simple", 16:05 "switch to Max OI ... just use Vol>OI", 16:07 "split the volume green bar by oi number in
 *  dark green", 16:10 "mOI and V>Oi", "mG", 16:14 "regarding put support it looks valid position", 17:35 "can you build the option profile we
 *  have so far ?"; mockup put-support-options.html View 1). OptLeftLogic.h 1.0.0 has every rule; this host only reads, measures and draws.
 *    ADD it once to the PRICE pane of the 3-minute chart. It draws a 190 px column at the pane's LEFT edge (under the IRT title row, over the
 *    oldest candles) for Price Wave's newest Rly / Cob / BO (or BD / bearish Cob, LRA_PBX_; an older Price Wave: LRA_PBA_):
 *      header "Options" / "since <the wave's extreme>"; a row per strike inside the wave: calls bar above (dark red = open interest, red =
 *      traded today), puts bar below (dark green = open interest, green = traded today), the support side's interest number, the tags
 *      mOI / V>OI / mG, the PS / CR badge, the strike
 *    and on the chart the ZONE (up wave: PS to PS + 0.5 ATR, green; down wave: CR - 0.5 ATR to CR, red), translucent, from the wave's
 *    extreme candle to the last candle or the first close through it, with the PS line (2 px) and the CR line (1 px) along it.
 *    Rows and the zone never paint over the HOD / LOD table (BoxDock LRA_HLT_). Data: lsFlexLevels\LRA-Dealer-<MKT>.csv (OVK / OVH / OVP +
 *    dealer_irt file rows 2.6 OVOP / OVOC / OVG), the contract offset as 1.4.x. MenthorQ data 30+ min old: the header says so, nothing else.
 *    The old right-side Opt Vol / 30m columns (1.x, in the Limit Profile's slot) are gone: no LRA_OPW_ slot request, LRA_PFO_ cleared.
 *  ---- 1.x history ----
 *  OptionsProfile.cpp  --  Investor/RT RTX extension  lsOptionsProfile  "Options Profile"  1.0.1  (2026-12-09 13:50 CT: 1.0.1 = the independent review fixes; 1.0.0 13:00 CT)
 *
 *  Rassul 2026-12-09 11:35 CT "lets make this part of the seperate options profile", 12:29 "lets just build the opt vol and 30m change for now",
 *  12:50 "lets build without gex", 12:58 "next to the key levels but to their left. show mockup first", 13:00 "ok build"
 *  (mockup claude.ai/artifact/9kwzPMNxoUgNgcQmmPcrx1).
 *
 *  ADD it once to the PRICE pane (with the Limit Profile on the chart: the Limit Profile 2.92.0 makes room for it left of the Key Levels column).
 *    - two columns: Opt Vol (options traded today per strike, bars pointing left toward price) | 30m change (contracts added in the last 30
 *      minutes, green, pointing right); ratio = value / median of the strikes within 1 expected move; colour and text by intensity
 *      (under 1.0x / 1.5x / 2.0x / 2.0x+); the darker part of an Opt Vol bar = puts, C / P when one side is 70%+
 *    - three lines that stop at the price pane edge: OpRes (red) / OpSup (green) = the biggest Opt Vol strike above / below price, OPoc (cyan
 *      bar with a white outline) = the Opt Vol retracement POC of lsSweepCobZig's latest Rly / Cob; each with its 30m state
 *      (Building / Holding / Quiet)
 *    - a dot in the header row: MenthorQ data age (green < 10 min, yellow 10-30, red > 30)
 *    - (1.4.8) no read box under the headers ("remove the read at the top"); only without the Limit Profile slot (no columns) the 3-line read
 *      box (OpRes / OPoc / OpSup) is drawn at the pane's top right so the levels never vanish
 *  Data: lsFlexLevels\LRA-Dealer-<MKT>.csv (OVK / OVH / OVP rows, PRICE, SYMBOL), MenthorQ's contract; a chart on another contract (a roll)
 *  is shifted by the measured spread (the chart's close at the file's minute - the file's price). No gamma. No settings. Never touches orders.
 *  Status: lsFlexLevels\OptionsProfile.status-<MKT>-<spb>.txt (every 30 s).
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
#include "OptLeftLogic.h"
#include "DealerLogic.h"
#include "BannerBoard.h"
#include "BoxDock.h"         // (2.0.0) the HOD / LOD table keep-out (LRA_HLT_)
#include "HostSlot.h"
#define LSPERF_PLUGIN "OptionsProfile"
#include "PerfGuard.h"
#include "SettingsGuard.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <string>
#include <vector>
#if defined(_MSC_VER)
#pragma comment(lib, "kernel32.lib")
#endif

#define OPF_VERSION "2.0.1"   // (2.0.1, 2026-12-20 22:31 CT Rassul "can you make the put support more transparent and you dont need to place the putsupport price range label on top of the putsupport") the zone fill is 30% of the badge colour (OptLeftLogic 1.0.1 C_ZONE_PUT / C_ZONE_CALL, still translucent; the key edge line stays full colour) and the "low - high" label above / below the zone is gone
// was #define OPF_VERSION "2.0.0"   // (2.0.0, 2026-12-20 17:35 CT Rassul "can you build the option profile we have so far ?") the left Options profile + the zone (OptLeftLogic.h 1.0.0)
// was #define OPF_VERSION "1.4.8"   // (1.4.8, 2026-12-11 18:56 CT Rassul "remove the read at the top")
#define OPF_NAME "OptionsProfile"

static std::string opfFlexDir() { const char* up = getenv("USERPROFILE"); return std::string(up ? up : "C:") + "\\InvestorRT\\rtx\\lsFlexLevels\\"; }
static long long opfNowMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct OPCtx { int dir = 0; double org = 0, ext = 0; long long extDt = 0; std::string src = "none"; };
struct OPState {
    std::string mkt, sym, chart, root; long spb = 0;
    std::string path; long long stamp = -2, checkMs = -100000, statusMs = -100000, clearMs = -100000;
    ovl::Hist H; olp::Snap N; dl::Data D; bool ovBad = false; int snapBad = 0;
    long nbOff = -1; long long stampOff = -3; double off = 0; bool offOk = false; std::string offWhy;
    OPCtx ctx; long nbSeen = -1; long long nbChgMs = 0;
    long long ageMin = -1; double atr = 0, px = 0; long long tExt = 0; int iExt = -1;
    olp::Out out; std::string outSig;
    bdk::TableWatch tw;   // (review) LRA_HLB_ = the HOD / LOD table + strip + header: nothing of ours paints on it
    int shown = 0, hidden = 0, zoneDrawn = 0, zoneEnd = -1; long long draws = 0; std::string drawWhy = "not drawn";
};

class OptionsProfile : public cppExtension {
public:
    SS_SAFE_DIALOG(OptionsProfile, OPF_NAME)
    OptionsProfile() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    HostSlot<OPState> slot_;
    void clear() { OPState* S = slot_.get(this, false); if (S && !S->sym.empty()) { bb::bbSet(bb::key("LRA_OPW_", S->sym, S->spb, S->chart), std::string()); bb::bbSet(bb::key("LRA_PFO_", S->sym, S->spb, S->chart), std::string()); } slot_.release(this); }
    void pump();
    void loadFile(OPState& S, long long nowMs);
    void contractOffset(OPState& S);
    void readCtx(OPState& S, long long nowMs);
    void measure(OPState& S);
    void status(OPState& S, long long nowMs);
    void text(int x, int y, const std::string& s, unsigned col, int sz, bool bold, int align)   // align 0 left, 1 right, 2 centre; y = the text's middle
    {
        FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f); setTextColor((COLOR)col);
        const short yy = (short)(y - (short)(sz * 0.45f + 0.5f)); RCT rc;
        if (align == 1) rc.set((short)(x - 400), (short)(yy - sz), (short)x, (short)(yy + sz)), rc.drawText(s.c_str(), false, true);
        else if (align == 2) rc.set((short)(x - 300), (short)(yy - sz), (short)(x + 300), (short)(yy + sz)), rc.drawText(s.c_str(), true, false);
        else rc.set((short)x, (short)(yy - sz), (short)(x + 600), (short)(yy + sz)), rc.drawText(s.c_str(), false, false);
    }
    void box(int l, int t, int r, int b, unsigned fill, unsigned edge, int w, bool translucent = false)
    { if (r <= l || b <= t) return; RCT rc; rc.set((short)l, (short)t, (short)r, (short)b); rc.draw((short)w, (COLOR)edge, (COLOR)fill, translucent ? DRAW_TRANSLUCENT : DRAW_OPAQUE, PAT_SOLID); }
    void line(int x1, int y1, int x2, int y2, unsigned col, int w)
    { setPen((COLOR)col, (short)w, P_SOLID); PNT a; a.set(0, 0.0f); a.h = (short)x1; a.v = (short)y1; a.setDrawPosition(); PNT b; b.set(0, 0.0f); b.h = (short)x2; b.v = (short)y2; b.drawLineTo(); }
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
int cppExtension::done(void) { static_cast<OptionsProfile*>(this)->clear(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<OptionsProfile*>(this)->clear(); return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); OptionsProfile* me = static_cast<OptionsProfile*>(this); try { me->pump(); } catch (...) {} return RTX_OK; }

// the dealer file: re-read only when its stamp changes, checked at most every 3 s; bounded (2 MB)
void OptionsProfile::loadFile(OPState& S, long long nowMs)
{
    if (nowMs - S.checkMs < 3000 && nowMs >= S.checkMs) return;
    S.checkMs = nowMs;
    const long long st = dl::fileStamp(S.path); if (st == S.stamp) return;
    S.stamp = st; S.H.clear(); S.N = olp::Snap(); S.D = dl::Data(); S.ovBad = false; S.snapBad = 0;
    std::ifstream f(S.path.c_str(), std::ios::binary); if (!f) return;
    f.seekg(0, std::ios::end); const std::streamoff sz = f.tellg(); f.seekg(0, std::ios::beg);
    if (sz <= 0) return;
    std::string t((size_t)std::min<std::streamoff>(sz, (std::streamoff)(2u << 20)), '\0'); f.read(&t[0], (std::streamsize)t.size()); t.resize((size_t)f.gcount());
    size_t i = 0; std::vector<std::string> snapRows;
    while (i < t.size()) {
        size_t j = t.find('\n', i); if (j == std::string::npos) j = t.size();
        std::string ln = t.substr(i, j - i); if (!ln.empty() && ln.back() == '\r') ln.pop_back(); i = j + 1;
        if (ln.compare(0, 4, "OVK|") == 0 || ln.compare(0, 4, "OVH|") == 0 || ln.compare(0, 4, "OVP|") == 0) { if (!S.ovBad && !ovl::parseLine(S.H, ln)) S.ovBad = true; continue; }
        if (ln.compare(0, 5, "OVOP|") == 0 || ln.compare(0, 5, "OVOC|") == 0 || ln.compare(0, 4, "OVG|") == 0) { snapRows.push_back(ln); continue; }   // (2.0.0) after the volume rows
        if (ln.compare(0, 4, "NODE") == 0) continue;
        dl::parseLine(S.D, ln);
    }
    if (S.ovBad) S.H.clear();
    for (const std::string& ln : snapRows) if (!olp::parseSnapLine(S.N, S.H, ln)) ++S.snapBad;
}

// the contract offset: 0 on MenthorQ's contract; else the chart's close at the file's minute - the file's PRICE (as 1.4.7)
void OptionsProfile::contractOffset(OPState& S)
{
    const long n = getBarCount();
    if (n == S.nbOff && S.stamp == S.stampOff) return;
    S.nbOff = n; S.stampOff = S.stamp; S.off = 0; S.offOk = true; S.offWhy.clear();
    const char* sy = getSymbol(); const std::string chartSym = sy ? sy : "";
    if (S.D.chartSym.empty() || dl::sameContract(chartSym, S.D.chartSym)) return;
    auto refuse = [&](const char* why) { S.offOk = false; S.offWhy = why; S.nbOff = -1; };
    if (!S.D.hasPrice || S.D.asofSo < 0) { refuse("another contract month and no MenthorQ price / time to measure the spread"); return; }
    if (n < 2) { refuse("chart not loaded yet"); return; }
    RTARRAY cl(barClose); RTARRAYI dt(barDateTime); if ((long)cl.count < n || (long)dt.count < n) { refuse("chart not loaded yet"); return; }
    auto dayOf = [&](long i, double& so) -> long long { struct tm t; std::memset(&t, 0, sizeof t); getLocaltime((RTDATE)dt[i], &t);
        so = t.tm_hour * 3600.0 + t.tm_min * 60.0 + t.tm_sec; return (long long)(t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday; };
    long hit = -1;
    if (S.D.y > 0) {
        const long long want = (long long)S.D.y * 10000 + S.D.mo * 100 + S.D.d; long lo = 0, hi = n - 1;
        while (lo <= hi) { const long mid = lo + (hi - lo) / 2; double so = 0; const long long dy = dayOf(mid, so);
            if (dy < want || (dy == want && so <= S.D.asofSo)) { if (dy == want) hit = mid; lo = mid + 1; } else hi = mid - 1; }
    } else {
        for (long i = n - 1, lo = std::max(0L, n - 3000); i >= lo; --i) { double so = 0; dayOf(i, so); if (so <= S.D.asofSo) { hit = i; break; } } }
    if (hit < 0) { refuse("no chart candle at the MenthorQ file's time"); return; }
    float o = 0;
    if (dl::offsetFor((float)cl[hit], S.D.px, o)) S.off = o; else refuse("spread over 3%");
}

// Price Wave's newest wave: LRA_PBX_ (Rly / Cob / BO / BD, Price Wave 2.2.0+), else LRA_PBA_ (Rly / Cob): "<ms>|dir,origin,extreme,extreme bar time,..."
void OptionsProfile::readCtx(OPState& S, long long nowMs)
{
    S.ctx = OPCtx(); std::string val; const char* src = "LRA_PBX_";
    if (S.sym.empty()) return;
    if (!bb::bbGet(bb::key("LRA_PBX_", S.sym, S.spb, S.chart), val) || val.empty()) { src = "LRA_PBA_"; if (!bb::bbGet(bb::key("LRA_PBA_", S.sym, S.spb, S.chart), val)) return; }
    if (val.size() >= 400) return;
    const size_t bar = val.find('|'); long long st = -1;
    if (bar == std::string::npos || !bb::num(val.substr(0, bar), st) || nowMs < st) return;
    if (!(nowMs - st <= bb::FRESH_MS || (st >= S.nbChgMs - 5000 && nowMs - st <= 24LL * 3600 * 1000))) return;   // fresh, or no new candle since (as 1.4.x)
    const std::vector<std::string> f = bb::split(val.substr(bar + 1), ',', 8); long long d = 0, xt = 0;
    if (f.size() < 4 || !bb::num(f[0], d) || (d != 1 && d != -1) || !bb::num(f[3], xt) || xt <= 0) return;
    char* e1 = nullptr; char* e2 = nullptr; const double org = std::strtod(f[1].c_str(), &e1), ext = std::strtod(f[2].c_str(), &e2);
    if (!e1 || *e1 || !e2 || *e2 || !std::isfinite(org) || !std::isfinite(ext) || !(org > 0) || !(ext > 0) || (d > 0 ? !(ext > org) : !(ext < org))) return;
    S.ctx.dir = (int)d; S.ctx.org = org; S.ctx.ext = ext; S.ctx.extDt = xt; S.ctx.src = std::string(src) + (d > 0 ? " up " : " down ") + f[1] + " -> " + f[2];
}

// the chart side: the last price, ATR(13) (Wilder), the extreme candle's index and its Central time key
void OptionsProfile::measure(OPState& S)
{
    S.px = 0; S.atr = 0; S.iExt = -1; S.tExt = 0;
    const long n = getBarCount(); if (n < 15) return;
    RTARRAY hi(barHigh), lo(barLow), cl(barClose); RTARRAYI dt(barDateTime);
    if ((long)cl.count < n || (long)hi.count < n || (long)lo.count < n || (long)dt.count < n) return;
    S.px = (double)cl[n - 1];
    const long a0 = std::max(1L, n - 300); double atr = 0; int k = 0;
    for (long i = a0; i < n; ++i) { const double tr = std::max((double)hi[i], (double)cl[i - 1]) - std::min((double)lo[i], (double)cl[i - 1]);
        if (!std::isfinite(tr)) continue;
        if (k < 13) { atr += tr; ++k; if (k == 13) atr /= 13.0; } else atr = (atr * 12.0 + tr) / 13.0; }
    S.atr = k >= 13 ? atr : 0;
    if (S.ctx.dir != 0 && S.ctx.extDt > 0) {
        for (long i = n - 1, stop = std::max(0L, n - 2000); i >= stop; --i) if ((long long)dt[i] == S.ctx.extDt) { S.iExt = (int)i; break; }
        if (S.iExt >= 0) { struct tm t; std::memset(&t, 0, sizeof t); getLocaltime((RTDATE)dt[S.iExt], &t);
            S.tExt = ovl::ctKey(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, (long long)t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec); }
    }
}

void OptionsProfile::status(OPState& S, long long nowMs)
{
    if (nowMs - S.statusMs < 30000 && nowMs >= S.statusMs) return;
    S.statusMs = nowMs;
    std::string sy = S.sym; for (char& ch : sy) if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))) ch = '_';
    const std::string p = opfFlexDir() + "OptionsProfile.status-" + S.mkt + "-" + std::to_string(S.spb) + "-" + sy + ".txt", tmp = p + ".tmp";
    std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (!f) return;
    const int dec = S.mkt == "GC" ? 1 : S.mkt == "HG" || S.mkt == "NG" ? 3 : S.mkt == "EU" ? 4 : 2;
    f << "VERSION,lsOptionsProfile " << OPF_VERSION << ",OptLeftLogic " << olp::VERSION << ",OptVolLogic " << ovl::VERSION << "\n"
      << "FILE," << S.path << ",strikes " << S.H.k.size() << ",grids " << S.H.v.size() << (S.ovBad ? ",MALFORMED volume rows" : "") << ",OI snapshot " << (S.N.ok ? "yes" : "no")
      << (S.snapBad ? ",bad OI rows " + std::to_string(S.snapBad) : std::string()) << ",symbol " << S.D.chartSym << "\n"
      << "OFFSET," << S.off << (S.offOk ? std::string() : " (refused: " + S.offWhy + ")") << "\n"
      << "WAVE," << S.ctx.src << ",extreme bar " << S.iExt << ",since " << (S.tExt > 0 ? olp::clock12(S.tExt) : std::string("-")) << ",ATR " << S.atr << ",price " << S.px << "\n"
      << "OUT," << olp::statusText(S.out, dec) << "\n"
      << "MQ_AGE_MIN," << S.ageMin << "\n"
      << "DRAWN," << S.drawWhy << ",rows " << S.shown << ",hidden " << S.hidden << ",zone " << S.zoneDrawn << (S.zoneEnd >= 0 ? ",zone ended at bar " + std::to_string(S.zoneEnd) : std::string()) << ",draws " << S.draws << ",slots made " << hostSlotMade() << "\n";
    f.close(); std::remove(p.c_str()); std::rename(tmp.c_str(), p.c_str());
}

void OptionsProfile::pump()
{
    OPState* S = slot_.get(this, true); if (!S) return;
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); const std::string root = rs ? rs : "";
    const char* sy = getSymbol(); const char* cl = getChartLabel(); const long spb = getSecondsPerBar();
    const std::string mkt = dl::marketForRoot(root);
    if (mkt.empty() || spb <= 0) return;
    if (mkt != S->mkt || spb != S->spb) { *S = OPState(); S->mkt = mkt; S->spb = spb; S->path = opfFlexDir() + "LRA-Dealer-" + mkt + ".csv"; }
    S->root = root; S->sym = sy ? sy : ""; S->chart = cl ? cl : "";
    const long long now = opfNowMs();
    if (!S->sym.empty() && (now - S->clearMs >= 10000 || now < S->clearMs)) {   // (2.0.0) the old right-side slot stays cleared (1.x asked the Limit Profile for room)
        S->clearMs = now; bb::bbSet(bb::key("LRA_OPW_", S->sym, S->spb, S->chart), std::string()); }   // (review) LRA_PFO_ is no longer touched here (only cleared when removed)
    {   const long nbNow = getBarCount(); if (nbNow != S->nbSeen) { S->nbSeen = nbNow; S->nbChgMs = now; } }
    loadFile(*S, now); contractOffset(*S); readCtx(*S, now); measure(*S);
    {   long long ageMin = -1;
        if (S->H.ok()) { const std::time_t tn = std::time(nullptr); struct tm lt; std::memset(&lt, 0, sizeof lt);
#if defined(_WIN32)
            localtime_s(&lt, &tn);
#else
            localtime_r(&tn, &lt);
#endif
            const long long nk = ovl::ctKey(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, (long long)lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec);
            ageMin = nk >= S->H.t.back() ? (nk - S->H.t.back()) / 60 : 0; }
        S->ageMin = ageMin; }
    char sig[256]; std::snprintf(sig, sizeof sig, "%lld|%lld|%.10g|%d|%.10g|%.10g|%lld|%.10g|%d|%.10g", S->stamp, S->H.ok() ? S->H.t.back() : 0LL, S->px, S->ctx.dir, S->ctx.org, S->ctx.ext, S->tExt, S->off, S->offOk ? 1 : 0, S->atr);
    if (sig != S->outSig) {
        S->outSig = sig;
        if (!S->offOk) { S->out = olp::Out(); S->out.why = "contract offset refused: " + S->offWhy; }
        else if (S->ctx.dir != 0 && S->tExt <= 0) { S->out = olp::Out(); S->out.why = "the wave's extreme candle is not on this chart"; }
        else S->out = olp::build(S->H, S->N, S->tExt, S->off, S->ctx.dir, S->ctx.org, S->ctx.ext, S->atr, S->px);
    }
    status(*S, now);
}

int OptionsProfile::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    OPState* S = slot_.get(this, false);
    if (!S || S->mkt.empty()) return RTX_OK;
    try {
        ++S->draws; S->shown = S->hidden = S->zoneDrawn = 0; S->zoneEnd = -1;
        RCT pane; pane.getPaneRect(false);
        const long nb = getBarCount(); if (nb < 2) { S->drawWhy = "no bars"; return RTX_OK; }
        const int top = (int)pane.top, bot = (int)pane.bottom, L = (int)pane.left + 1;
        if ((int)pane.right - L < olp::COL_W + 160) { S->drawWhy = "pane too narrow"; return RTX_OK; }
        const unsigned bg = (unsigned)getBackgroundColor();
        // the HOD / LOD table + strip + header (LRA_HLB_, TableWatch): nothing of ours paints over it
        const long long now = opfNowMs();
        const bool tblOn = !S->sym.empty() && S->tw.refresh(S->sym, S->spb, S->chart, now); const bdk::Box tbl = S->tw.box;
        const bool stale = S->ageMin < 0 || S->ageMin >= 30;
        const std::string noData = S->ageMin < 0 ? std::string("no MenthorQ options data") : stale ? "MenthorQ data " + std::to_string(S->ageMin) + " min old" : std::string();
        auto yOf = [&](double p) { PNT q; q.set((int)nb - 1, (float)p); return (int)q.v; };
        auto keep = [&](int l, int t, int r, int b) { return !(tblOn && bdk::hitsTable(tbl, l, t, r, b)); };
        auto parts = [&](int l, int t, int r, int b) { std::vector<std::vector<int> > v; bdk::Box out[4]; const int n = tblOn ? bdk::rectParts(tbl, bdk::mk(l, t, r, b), out) : 0;
            if (!tblOn) v.push_back(std::vector<int>{ l, t, r, b }); else for (int k = 0; k < n; ++k) v.push_back(std::vector<int>{ out[k].l, out[k].t, out[k].r, out[k].b }); return v; };
        const olp::Draw D = olp::layout(S->out, yOf, keep, L, top, bot, bg, noData, 10, parts);
        // the zone first (under the column): from the extreme candle to the first close through it, else the last candle
        if (S->out.ok && S->out.zone && !stale && S->iExt >= 0 && S->iExt < nb) {
            std::vector<double> closes; { RTARRAY c(barClose); const long m = std::min(nb, (long)c.count); for (long i = S->iExt; i < m; ++i) closes.push_back((double)c[i]); }   // (review) from the extreme only
            const int ie0 = olp::zoneEnd(closes, 0, S->out), ie = ie0 >= 0 ? S->iExt + ie0 : -1; S->zoneEnd = ie;
            PNT a; a.set(S->iExt, (float)S->out.zHi); PNT b; b.set(ie >= 0 ? ie : (int)nb - 1, (float)S->out.zLo);
            int xs = std::max((int)a.h, L + olp::COL_W + 1), xe = std::min((int)b.h, (int)pane.right - 2);
            const int yt = std::max((int)a.v, top + olp::TITLE_H), yb = std::min(std::max((int)b.v, (int)a.v + 2), bot);   // (review) never into the IRT title row
            const bool up = S->out.dir > 0; const unsigned zc = up ? olp::C_PUT : olp::C_CALL;
            if (xe > xs && yb > yt) {
                std::vector<std::pair<int, int> > parts; parts.push_back(std::make_pair(xs, xe));
                if (tblOn && bdk::hitsTable(tbl, xs, yt, xe, yb)) { parts.clear(); const bdk::Box g = bdk::grow(tbl, bdk::KEEP_MARGIN);
                    if (g.l > xs) parts.push_back(std::make_pair(xs, std::min(xe, g.l)));
                    if (g.r < xe) parts.push_back(std::make_pair(std::max(xs, g.r), xe)); }
                const unsigned zf = up ? olp::C_ZONE_PUT : olp::C_ZONE_CALL;   // (2.0.1) the fill: 30% of the colour, translucent
                for (const auto& pr : parts) { box(pr.first, yt, pr.second, yb, zf, zf, 0, true);
                    const int ky = up ? yb : yt; line(pr.first, ky, pr.second, ky, zc, 2); ++S->zoneDrawn; }
                {   const int other = up ? S->out.cr : S->out.ps;   // the other badge's line (CR in an up wave, PS in a down wave), cut at the table
                    if (other >= 0) { const int yo = yOf(S->out.rows[(size_t)other].px);
                        if (yo > top + olp::TITLE_H && yo < bot) { bdk::Seg sg[2]; const int ns = tblOn ? bdk::segParts(tbl, xs, yo, xe, yo, sg) : 0;
                            if (!tblOn) line(xs, yo, xe, yo, up ? olp::C_CALL : olp::C_PUT, 1); else for (int k = 0; k < ns; ++k) line(sg[k].x1, sg[k].y1, sg[k].x2, sg[k].y2, up ? olp::C_CALL : olp::C_PUT, 1); } } }
                // (2.0.1) no "low - high" price label on the zone (Rassul 22:31 "you dont need to place the putsupport price range label")
            }
        }
        for (const olp::Item& it : D.items) {
            if (it.k == 0) box(it.l, it.t, it.r, it.b, it.fill, it.col, 0);
            else if (it.k == 1) text(it.l, it.t, it.s, it.col, it.fs, it.bold, it.align);
            else line(it.l, it.t, it.r, it.b, it.col, 1);
        }
        S->shown = D.shown; S->hidden = D.hidden; S->drawWhy = D.ok ? (noData.empty() ? std::string("ok") : noData) : D.why;
    } catch (...) { S->drawWhy = "fault (kept off this draw)"; }
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    OptionsProfile* p = new OptionsProfile();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE);
    p->setDescription("LRA Options Profile - at the price pane's left edge for Price Wave's newest Rly / Cob / BO: open interest and today's volume per strike (puts / calls), mOI / V>OI / mG, the PS / CR badges and the zone on the chart (MenthorQ).");
    p->setVersion("2.0.1");   // = OPF_VERSION (gex-build reads this literal)
    return p;
}
