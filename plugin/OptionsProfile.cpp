/********************************************************************************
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
#include "OptProfileLogic.h"
#include "DealerLogic.h"
#include "BannerBoard.h"
#include "ProfileBoard.h"   // (1.4.3) the three profiles' shared records
#include "LimitColLogic.h"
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

#define OPF_VERSION "1.4.8"   // (1.4.8, 2026-12-11 18:56 CT Rassul "remove the read at the top"): with the columns drawn (Limit Profile slot) the 3-line read box under the headers is gone - opR / OPoc / opS stay in their bars; the MenthorQ age dot moves to the header row; no slot = the read box stays as the only display
// was #define OPF_VERSION "1.4.7"   // (1.4.7, 2026-12-10 independent review, Rassul "the profiles must be accurate so the read is accurate"): MenthorQ data 10+ min old publishes no Build / Hold state ("-"); a chart on another contract month than the MenthorQ file is always shifted by the measured spread, and with no chart bar at the file's time nothing is drawn (was: drawn unshifted)
// was #define OPF_VERSION "1.4.6"   // (1.4.6, 2026-12-10 11:34 Rassul "did you update the options save to be lime"): the opS line of the read lime too (good support)
// was #define OPF_VERSION "1.4.5"   // (1.4.5, 2026-12-10 09:37 Rassul "make options support level lime"): the opS bar lime
// was OPF_VERSION "1.4.4"   // (1.4.4, 2026-12-10 08:30 Rassul "combine this also with options vol ... incase there is options volume confluence at the liquidity levels and see if its building"): every heavy Opt Vol strike (1.5x+) with its 30m state and call / put share also shared (LRA_PFO_ role "S")
// was OPF_VERSION "1.4.3"   // (1.4.3, 2026-12-10 Rassul "the profiles have understanding of each other"): opR / OPoc / opS published for the other profiles (LRA_PFO_, ProfileBoard.h)
// was OPF_VERSION "1.4.2"   // (1.4.2, remaining review items: a strike that is both opR / opS and the OPoc reads "opR/OPoc"; the day's first snapshot is no longer called an expiry reset)
// was OPF_VERSION "1.4.1"   // (1.4.1, independent review: with no Limit Profile slot the read box is drawn at the pane's top right - the levels never vanish silently; status text fixed) (1.4.0) (1.4.0, 2026-12-09 21:43 CT Rassul "to make the price chart less messy, move the opr opoc and ops etc in the options pane instead", "didn't i tell you to make this part of the option profile ?": no lines / labels on the price chart any more - opR / opS / OPoc are tags inside their Opt Vol bars (mockup v0.5); the read box keeps them) (1.3.0) // (1.3.0) the read: one line per level, compact, never wrapped; (1.2.0)   // (1.2.0) the 30m change starts over after an expiry reset ("since 3:00"); (1.1.0)   // (1.1.0, 2026-12-09) opR / opS names; the verdict (Building / Holding / Quiet) under the line
#define OPF_NAME "OptionsProfile"
static const int COL_W = 120;            // each column; the Limit Profile reserves 2 x COL_W
static const unsigned C_LIME = 0x00A3E635;   // (1.4.5) the opS bar; (1.4.6) and its read line
static const unsigned C_RED = 0x00EF4444, C_GREEN = 0x0022C55E, C_CYAN = 0x0022D3EE, C_GREY = 0x00CBD5E1, C_WHITE = 0x00F8FAFC,
                      C_YELLOW = 0x00F5C542, C_HEAD = 0x00E6E8EC, C_MUT = 0x008A909C, C_SEP = 0x002C313D, C_DARK = 0x000F1115;

static std::string opfFlexDir() { const char* up = getenv("USERPROFILE"); return std::string(up ? up : "C:") + "\\InvestorRT\\rtx\\lsFlexLevels\\"; }
static long long opfNowMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct OPState {
    std::string mkt, sym, chart, root; long spb = 0;
    std::string path; long long stamp = -2, checkMs = -100000, statusMs = -100000, boardMs = -100000;
    ovl::Hist H; dl::Data D; bool ovBad = false;
    long nbOff = -1; long long stampOff = -3; double off = 0; bool offOk = false; std::string offWhy;   // (1.4.7) why the offset was refused
    opf::Out out; long long outKey = 0; double outPx = 0; int outDir = 0; double outOrg = 0, outExt = 0, outOff = 0; bool outOffOk = true;
    opf::Ctx ctx; std::string ctxText = "none";
    bool hasRect = false; bb::Rect rect; std::string place = "none";
    long long pfoMs = -100000; std::string pfoLast; int pfoN = 0;   // (1.4.3) the LRA_PFO_ record
    int drawn = 0; long long draws = 0; long long ageMin = -1; long nbSeen = -1; long long nbChgMs = 0; int labelsMerged = 0, labelsMoved = 0, amountsCut = 0; long long readCut = 0;   /* (1.3.0) words cut from a too-wide read line */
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
    void status(OPState& S, long long nowMs);
    int textW(const char* s, int sz, bool bold) { FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f); return (int)getTextWidth(s, -1); }
    void text(short x, short y, const char* s, unsigned col, int sz, bool bold, int align)   // align 0 left, 1 right, 2 centre; y = the text's middle
    {
        FONT f; f.id = HELVETICA; f.size = (short)sz; f.style = bold ? BOLD : PLAIN; setFont(f); setTextColor((COLOR)col);
        const short yy = (short)(y - (short)(sz * 0.45f + 0.5f)); RCT rc;
        if (align == 1) { rc.set((short)(x - 400), (short)(yy - sz), x, (short)(yy + sz)); rc.drawText(s, false, true); }
        else if (align == 2) { rc.set((short)(x - 300), (short)(yy - sz), (short)(x + 300), (short)(yy + sz)); rc.drawText(s, true, false); }
        else { rc.set(x, (short)(yy - sz), (short)(x + 600), (short)(yy + sz)); rc.drawText(s, false, false); }
    }
    void box(int l, int t, int r, int b, unsigned fill, unsigned edge, int w) { RCT rc; rc.set((short)l, (short)t, (short)r, (short)b); rc.draw(w, (COLOR)edge, (COLOR)fill, DRAW_OPAQUE, PAT_SOLID); }
    void hline(int x1, int x2, int y, unsigned col, int w) { setPen((COLOR)col, (short)w, P_SOLID); PNT a; a.set(0, 0.0f); a.h = (short)x1; a.v = (short)y; a.setDrawPosition(); PNT b; b.set(0, 0.0f); b.h = (short)x2; b.v = (short)y; b.drawLineTo(); }
    void vline(int x, int y1, int y2, unsigned col) { setPen((COLOR)col, 1, P_SOLID); PNT a; a.set(0, 0.0f); a.h = (short)x; a.v = (short)y1; a.setDrawPosition(); PNT b; b.set(0, 0.0f); b.h = (short)x; b.v = (short)y2; b.drawLineTo(); }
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
    S.stamp = st; S.H.clear(); S.D = dl::Data(); S.ovBad = false;
    std::ifstream f(S.path.c_str(), std::ios::binary); if (!f) return;
    f.seekg(0, std::ios::end); const std::streamoff sz = f.tellg(); f.seekg(0, std::ios::beg);   // (review) the buffer is the file's size, capped at 2 MB
    if (sz <= 0) return;
    std::string t((size_t)std::min<std::streamoff>(sz, (std::streamoff)(2u << 20)), '\0'); f.read(&t[0], (std::streamsize)t.size()); t.resize((size_t)f.gcount());
    size_t i = 0;
    while (i < t.size()) {
        size_t j = t.find('\n', i); if (j == std::string::npos) j = t.size();
        std::string ln = t.substr(i, j - i); if (!ln.empty() && ln.back() == '\r') ln.pop_back(); i = j + 1;
        if (ln.compare(0, 4, "OVK|") == 0 || ln.compare(0, 4, "OVH|") == 0 || ln.compare(0, 4, "OVP|") == 0) { if (!S.ovBad && !ovl::parseLine(S.H, ln)) S.ovBad = true; continue; }
        if (ln.compare(0, 4, "NODE") == 0) continue;
        dl::parseLine(S.D, ln);
    }
    if (S.ovBad) S.H.clear();
}

// the contract offset: 0 on MenthorQ's contract; else the chart's close at the file's minute - the file's PRICE (dl::offsetFor, under 3%)
void OptionsProfile::contractOffset(OPState& S)
{
    const long n = getBarCount();
    if (n == S.nbOff && S.stamp == S.stampOff) return;
    S.nbOff = n; S.stampOff = S.stamp; S.off = 0; S.offOk = true; S.offWhy.clear();
    const char* sy = getSymbol(); const std::string chartSym = sy ? sy : "";
    if (S.D.chartSym.empty() || dl::sameContract(chartSym, S.D.chartSym)) return;   // MenthorQ's own contract month: strikes are prices
    // (1.4.7) another contract month for sure: the measured spread is required - never drawn unshifted (retried on the next pass)
    auto refuse = [&](const char* why) { S.offOk = false; S.offWhy = why; S.nbOff = -1; };
    if (!S.D.hasPrice || S.D.asofSo < 0) { refuse("another contract month and no MenthorQ price / time to measure the spread"); return; }
    if (n < 2) { refuse("chart not loaded yet"); return; }
    RTARRAY cl(barClose); RTARRAYI dt(barDateTime); if ((long)cl.count < n || (long)dt.count < n) { refuse("chart not loaded yet"); return; }
    auto dayOf = [&](long i, double& so) -> long long { struct tm t; std::memset(&t, 0, sizeof t); getLocaltime((RTDATE)dt[i], &t);
        so = t.tm_hour * 3600.0 + t.tm_min * 60.0 + t.tm_sec; return (long long)(t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday; };
    long hit = -1;
    if (S.D.y > 0) {   // (1.4.7 review) binary search over ALL bars (was: the last 3,000 - too few on 5-15 s charts): the last bar of the file's day at / before its time
        const long long want = (long long)S.D.y * 10000 + S.D.mo * 100 + S.D.d; long lo = 0, hi = n - 1;
        while (lo <= hi) { const long mid = lo + (hi - lo) / 2; double so = 0; const long long dy = dayOf(mid, so);
            if (dy < want || (dy == want && so <= S.D.asofSo)) { if (dy == want) hit = mid; lo = mid + 1; } else hi = mid - 1; }
    } else {           // no date in the file: the latest bar at / before its time of day
        for (long i = n - 1, lo = std::max(0L, n - 3000); i >= lo; --i) { double so = 0; dayOf(i, so); if (so <= S.D.asofSo) { hit = i; break; } } }
    if (hit < 0) { refuse("no chart candle at the MenthorQ file's time"); return; }
    float o = 0;   // another month: the whole measured spread (no 0.25 EM noise rule), refused over 3%
    if (dl::offsetFor((float)cl[hit], S.D.px, o)) S.off = o; else refuse("spread over 3%");
}

// lsSweepCobZig's latest Rly / Cob (LRA_PBA_: "<ms>|dir,origin,extreme,time,active[,...]") - the OPoc zone; older than 10 min = none
void OptionsProfile::readCtx(OPState& S, long long nowMs)
{
    // (review) the Limit Profile's rule: fresh (60 s), or no new candle since it was written (lsSweepCobZig rewrites it only when it redraws) and under 24 h
    S.ctx = opf::Ctx(); S.ctxText = "none"; std::string val;
    if (S.sym.empty() || !bb::bbGet(bb::key("LRA_PBA_", S.sym, S.spb, S.chart), val) || val.size() >= 400) return;
    const size_t bar = val.find('|'); long long st = -1;
    if (bar == std::string::npos || !bb::num(val.substr(0, bar), st) || nowMs < st) return;
    if (!(nowMs - st <= bb::FRESH_MS || (st >= S.nbChgMs - 5000 && nowMs - st <= 24LL * 3600 * 1000))) return;
    const std::vector<std::string> f = bb::split(val.substr(bar + 1), ',', 8); long long d = 0;
    if (!(f.size() == 5 || f.size() == 6 || f.size() == 8) || !bb::num(f[0], d) || (d != 1 && d != -1)) return;
    char* e1 = nullptr; char* e2 = nullptr; const double org = std::strtod(f[1].c_str(), &e1), ext = std::strtod(f[2].c_str(), &e2);
    if (!e1 || *e1 || !e2 || *e2 || !std::isfinite(org) || !std::isfinite(ext) || !(org > 0) || !(ext > 0)) return;
    S.ctx.dir = (int)d; S.ctx.org = org; S.ctx.ext = ext; S.ctxText = std::string(d > 0 ? "up " : "down ") + f[1] + " -> " + f[2];
}

void OptionsProfile::status(OPState& S, long long nowMs)
{
    if (nowMs - S.statusMs < 30000 && nowMs >= S.statusMs) return;
    S.statusMs = nowMs;
    std::string sy = S.sym; for (char& ch : sy) if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))) ch = '_';
    const std::string p = opfFlexDir() + "OptionsProfile.status-" + S.mkt + "-" + std::to_string(S.spb) + "-" + sy + ".txt", tmp = p + ".tmp";   // (review) + the symbol: two charts never share it
    std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (!f) return;
    const opf::Out& o = S.out;
    f << "VERSION,lsOptionsProfile " << OPF_VERSION << ",OptProfileLogic " << opf::VERSION << ",OptVolLogic " << ovl::VERSION << "\n"
      << "FILE," << S.path << ",strikes " << S.H.k.size() << ",grids " << S.H.v.size() << (S.ovBad ? ",MALFORMED volume rows" : "") << ",symbol " << S.D.chartSym << "\n"
      << "OFFSET," << S.off << (S.offOk ? std::string() : " (refused: " + S.offWhy + ")") << "\n"
      << "CTX," << S.ctxText << "\n"
      << "PLACE," << S.place << "\n"
      << "OUT," << (o.ok ? "ok" : o.why) << ",30m " << (o.hasAdd ? opf::hhmm(o.t0) + "-" + opf::hhmm(o.t1) : std::string("none")) << (o.reset > 0 ? ",expiry reset " + opf::hhmm(o.reset) : std::string())
      << ",OpRes " << (o.up >= 0 ? o.rows[(size_t)o.up].px : 0) << ",OpSup " << (o.dn >= 0 ? o.rows[(size_t)o.dn].px : 0) << ",OPoc " << (o.poc >= 0 ? o.rows[(size_t)o.poc].px : 0) << "\n"
      << "MQ_AGE_MIN," << S.ageMin << "\n" << "LABELS,merged " << S.labelsMerged << ",moved " << S.labelsMoved << ",amounts cut " << S.amountsCut << ",read words cut " << S.readCut << "\n"
      << "DRAWN,bars " << S.drawn << ",draws " << S.draws << ",slots made " << hostSlotMade() << "\n";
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
    // the board: this chart has an Options Profile 2 x COL_W wide (the Limit Profile reserves it and publishes the rectangle back)
    if (now - S->boardMs >= 1000 || now < S->boardMs) { S->boardMs = now;   // (review) at most once a second, not on every tick
        bb::bbSet(bb::key("LRA_OPW_", S->sym, S->spb, S->chart), std::to_string(now) + "|" + std::to_string(2 * COL_W)); }
    {   const long nbNow = getBarCount(); if (nbNow != S->nbSeen) { S->nbSeen = nbNow; S->nbChgMs = now; } }
    loadFile(*S, now); contractOffset(*S); readCtx(*S, now);
    {   long long ageMin = -1;   // the MenthorQ snapshot's age (the PC clock is Central): the dot, the fade at 10 min, hidden at 30 min
        if (S->H.ok()) { const std::time_t tn = std::time(nullptr); struct tm lt; std::memset(&lt, 0, sizeof lt);
#if defined(_WIN32)
            localtime_s(&lt, &tn);
#else
            localtime_r(&tn, &lt);
#endif
            const long long nk = ovl::ctKey(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, (long long)lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec);
            ageMin = nk >= S->H.t.back() ? (nk - S->H.t.back()) / 60 : 0; }
        S->ageMin = ageMin; }
    const long n = getBarCount(); double px = 0;
    if (n > 0) { RTARRAY c(barClose); if ((long)c.count >= n) px = (double)c[n - 1]; }
    const long long key = S->H.ok() ? S->H.t.back() : 0;
    if (key != S->outKey || px != S->outPx || S->ctx.dir != S->outDir || S->ctx.org != S->outOrg || S->ctx.ext != S->outExt || S->off != S->outOff || S->offOk != S->outOffOk || S->stamp == -1) {
        S->outKey = key; S->outPx = px; S->outDir = S->ctx.dir; S->outOrg = S->ctx.org; S->outExt = S->ctx.ext; S->outOff = S->off; S->outOffOk = S->offOk;
        S->out = (S->offOk && S->D.hasPrice) ? opf::build(S->H, S->off, px, S->D.em, S->ctx) : opf::Out();
        if (!S->D.hasPrice && S->out.why.empty()) S->out.why = "no dealer file";
        if (!S->offOk) S->out.why = "contract offset refused: " + S->offWhy;
    }
    status(*S, now);
}

int OptionsProfile::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    OPState* S = slot_.get(this, false);
    if (!S || S->mkt.empty()) return RTX_OK;
    try {
        ++S->draws; S->drawn = 0; S->labelsMerged = S->labelsMoved = S->amountsCut = 0;
        RCT pane; pane.getPaneRect(false);
        const long nb = getBarCount(); if (nb < 1) return RTX_OK;
        const long long now = opfNowMs();
        // (review) the board from draw() too: a quiet chart (no ticks) keeps its slot
        if (!S->sym.empty() && (now - S->boardMs >= 1000 || now < S->boardMs)) { S->boardMs = now;
            bb::bbSet(bb::key("LRA_OPW_", S->sym, S->spb, S->chart), std::to_string(now) + "|" + std::to_string(2 * COL_W)); }
        // where: the slot the Limit Profile reserved left of its Key Levels column (it clears the entry when it has no room or is removed).
        // (review) no slot = no columns and no read (never painted over the Limit Profile or the newest candles); the three lines still end at the pane edge
        bb::Rect R; std::string v;
        const bool slot = !S->sym.empty() && bb::bbGet(bb::key("LRA_OPR_", S->sym, S->spb, S->chart), v) && bb::decBanner(v, -1, R) && R.r - R.l >= 120 && R.l > (int)pane.left;
        const int top = (int)pane.top, bot = (int)pane.bottom, zf = 10, th = zf + 4;
        const int L = slot ? R.l : (int)pane.right - 1, Rt = slot ? R.r : (int)pane.right - 1, mid = L + (Rt - L) / 2, cw = (Rt - L) / 2;
        S->place = slot ? "Limit Profile slot " + std::to_string(R.l) + "-" + std::to_string(R.r) : std::string("no slot (no Limit Profile 2.92+ or no room): the read box only, top right");
        const opf::Out& o = S->out;
        const int dec = S->mkt == "GC" ? 1 : S->mkt == "HG" || S->mkt == "NG" ? 3 : S->mkt == "EU" ? 4 : 2;
        const bool stale = S->ageMin < 0 || S->ageMin >= 30, old = !stale && S->ageMin >= 10;   // (review) 30+ min: hidden; 10-30 min: faint
        if (!S->sym.empty()) {   // (1.4.3) opR / OPoc / opS for the other profiles (LRA_PFO_): role, chart price, Opt Vol ratio, state; none while stale
            std::vector<pfb::Opt> po;
            if (o.ok && !stale) { const int ix[3] = { o.up, o.poc, o.dn }; const char* nm[3] = { "opR", "OPoc", "opS" };
                for (int k = 0; k < 3; ++k) { const int i = ix[k]; if (i < 0 || (size_t)i >= o.rows.size() || !std::isfinite(o.rows[(size_t)i].px)) continue;
                    pfb::Opt q; q.role = nm[k]; q.px = o.rows[(size_t)i].px; q.ratio = std::isfinite(o.rows[(size_t)i].rTot) ? o.rows[(size_t)i].rTot : 0;
                    q.state = o.hasAdd && !old ? opf::stateShort(opf::stateOf(o, i)) : "-"; q.cp = opf::cpText(o.rows[(size_t)i]); po.push_back(q); }   // (1.4.7) 10+ min old data: no state
                for (size_t i = 0; i < o.rows.size() && po.size() < 40; ++i) { const opf::Row& r = o.rows[i];   // (1.4.4) every heavy strike: Opt Vol 1.5x+
                    if (!std::isfinite(r.px) || !std::isfinite(r.rTot) || r.rTot < 1.5) continue;
                    pfb::Opt q; q.role = "S"; q.px = r.px; q.ratio = r.rTot; q.state = o.hasAdd && !old ? opf::stateShort(opf::stateOf(o, (int)i)) : "-"; q.cp = opf::cpText(r); po.push_back(q); } }
            std::string body; for (const pfb::Opt& q : po) body += q.role + "@" + pfb::num(q.px) + "@" + pfb::num(q.ratio) + "@" + q.state + "@" + q.cp + ";";
            if (body != S->pfoLast || now - S->pfoMs >= 2000 || now < S->pfoMs) { S->pfoLast = body; S->pfoMs = now; S->pfoN = (int)po.size(); bb::bbSet(bb::key("LRA_PFO_", S->sym, S->spb, S->chart), pfb::encOpts(now, po)); } }
        const unsigned bg = (unsigned)getBackgroundColor();
        int yTop = top;
        const int rL = slot ? L : std::max((int)pane.left + 2, (int)pane.right - 252), rR = slot ? Rt : (int)pane.right - 6;   // (1.4.1) the read's box
        if (slot || rR - rL >= 160) {
          int y = top + 4;
          if (slot) {
            box(L, top, Rt, bot, bg, bg, 0);
            vline(L, top, bot, C_SEP); vline(mid, top + th + 4, bot, C_SEP);
            text((short)(L + cw / 2), (short)(top + 4 + th / 2), "< Opt Vol", C_HEAD, zf, true, 2);
            std::string h2 = "30m >"; if (o.ok && o.hasAdd && !stale) h2 = (o.sinceReset ? "since " + opf::hhmm(o.t0) : "30m " + opf::hhmm(o.t0) + "-" + opf::hhmm(o.t1)) + " >";
                else if (o.ok && o.reset > 0 && !stale) h2 = "expiry " + opf::hhmm(o.reset) + " >";   // (1.2.0) the reset snapshot: no change yet
            text((short)(mid + cw / 2), (short)(top + 4 + th / 2), h2.c_str(), C_HEAD, zf, true, 2);
            {   // (1.4.8) the MenthorQ age dot in the header row, left of "< Opt Vol" (the read box under the headers is gone)
                const unsigned dc = S->ageMin >= 0 && S->ageMin < 10 ? C_GREEN : S->ageMin >= 0 && S->ageMin < 30 ? C_YELLOW : C_RED;
                const int cx0 = L + 8, cy0 = top + 4 + th / 2;
                setPen((COLOR)dc, 1, P_SOLID); CBRUSH br((COLOR)dc, PAT_SOLID); br.set();
                RCT d; d.set((short)(cx0 - 4), (short)(cy0 - 4), (short)(cx0 + 5), (short)(cy0 + 5)); d.drawOval(DRAW_OPAQUE); }
            yTop = top + th + 8;
          }
          if (!slot) {   // (1.4.8) the read box only when there are no columns: then it is the only place the levels show (body kept as in 1.4.7)
            // the read: the freshness dot, then OpRes / OPoc / OpSup (one line each)
            std::vector<opf::Line> RL;
            if (stale) { opf::Line a; a.text = S->ageMin < 0 ? std::string("MenthorQ: no options data") : "MenthorQ data " + std::to_string(S->ageMin) + " min old"; RL.push_back(a); }
            else RL = opf::read(o, S->outPx, S->off, dec, "\xB7");
            std::vector<std::pair<std::string, unsigned> > lines;
            for (const opf::Line& l : RL) { const unsigned cc = l.col == 1 ? C_RED : l.col == 2 ? C_LIME : l.col == 3 ? C_CYAN : C_HEAD;   // (1.3.0) one line each, never wrapped:
                std::string t = l.text; const int avail = rR - rL - 10 - (lines.empty() ? 12 : 0);           // too wide = the last words go (C / P share first)
                while (textW(t.c_str(), zf, true) > avail) { const size_t k = t.rfind(' '); if (k == std::string::npos || std::count(t.begin(), t.end(), ' ') < 3) break; t.erase(k); ++S->readCut; }
                lines.push_back(std::make_pair(t, cc)); }
            const int lh = zf + 3, bh = (int)lines.size() * lh + 6;
            box(rL + 1, y, rR - 1, y + bh, C_DARK, C_SEP, 1);
            {   const unsigned dc = S->ageMin >= 0 && S->ageMin < 10 ? C_GREEN : S->ageMin >= 0 && S->ageMin < 30 ? C_YELLOW : C_RED;
                const int cx0 = rL + 10, cy0 = y + 3 + lh / 2;
                setPen((COLOR)dc, 1, P_SOLID); CBRUSH br((COLOR)dc, PAT_SOLID); br.set();
                RCT d; d.set((short)(cx0 - 4), (short)(cy0 - 4), (short)(cx0 + 5), (short)(cy0 + 5)); d.drawOval(DRAW_OPAQUE); }
            for (size_t i = 0; i < lines.size(); ++i) text((short)(rL + 5 + (i == 0 ? 12 : 0)), (short)(y + 3 + lh / 2 + (int)i * lh), lines[i].first.c_str(), lines[i].second, zf, true, 0);
            yTop = y + bh + 6;
          }
        }
        if (!o.ok || stale) {   // (1.4.8 review) with columns and nothing to draw: one line saying why (the read box no longer does)
            if (slot) { std::string why = stale ? (S->ageMin < 0 ? std::string("MenthorQ: no options data") : "MenthorQ data " + std::to_string(S->ageMin) + " min old")
                                                : "Options: " + o.why;
                const int avail = Rt - L - 12;
                while (textW(why.c_str(), zf, false) > avail && why.size() > 4) { const size_t k = why.rfind(' '); if (k == std::string::npos) { why.resize(why.size() - 1); continue; } why.erase(k); }
                text((short)(L + 6), (short)(yTop + 2 + th / 2), why.c_str(), C_HEAD, zf, false, 0); }
            return RTX_OK; }
        // the columns: the visible strikes and the bar height from their spacing; every text measured so nothing leaves its bar / column
        if (slot) {
            std::vector<std::pair<int, int> > vis; double mxT = 0, mxA = 0;
            for (size_t i = 0; i < o.rows.size(); ++i) { const opf::Row& r = o.rows[i]; if (!r.inBand || !(r.tot > 0 || r.add > 0)) continue;
                PNT p; p.set((int)nb - 1, (float)r.px); const int yy = (int)p.v; if (yy < yTop || yy > bot - 3) continue;
                vis.push_back(std::make_pair(yy, (int)i)); mxT = std::max(mxT, r.tot); mxA = std::max(mxA, r.add); }
            int gap = 1000; for (size_t i = 1; i < vis.size(); ++i) gap = std::min(gap, std::abs(vis[i].first - vis[i - 1].first));
            const int h = std::max(3, std::min(th + 2, (int)(gap * 0.8)));
            const bool txt = h >= th - 3; const int cap = old ? 1 : 3;
            for (const auto& vy : vis) {
                const opf::Row& r = o.rows[(size_t)vy.second]; const int yy = vy.first, i = vy.second;
                if (r.tot > 0 && mxT > 0) {   // Opt Vol, pointing left from the middle
                    const bool key = i == o.up || i == o.dn, poc = i == o.poc && !key; const int t = std::min(cap, key || poc ? 3 : lmc::tier(r.rTot));
                    const unsigned full = i == o.up ? C_RED : i == o.dn ? C_LIME : poc ? C_CYAN : C_GREY;
                    const unsigned fill = ((key || poc) && !old) ? full : lmc::blend(full, bg, t);
                    const char* tag = i == o.up ? (i == o.poc ? "opR/OPoc " : "opR ") : i == o.dn ? (i == o.poc ? "opS/OPoc " : "opS ") : poc ? "OPoc " : "";   // (1.4.2) both roles   // (1.4.0) the level inside its bar
                    std::string a = std::string(tag) + ovl::amountText(r.tot); const std::string q = ovl::ratioText(r.rTot, false);
                    const int qw = txt ? textW(q.c_str(), zf, t >= 3) : 0;
                    const int room = std::max(4, cw - 6 - (txt ? qw + 4 : 0));
                    if (txt && *tag && textW(a.c_str(), zf, true) + 6 > room) { a = tag; a.pop_back(); }   // (1.4.1) too narrow for "opS 1,653": the name alone
                    const int aw = txt ? textW(a.c_str(), zf, true) : 0;
                    int w = (int)(room * r.tot / mxT + 0.5); const bool amt = txt && aw + 6 <= room; if (amt) w = std::max(w, aw + 6); else if (txt) ++S->amountsCut;
                    w = std::max(3, std::min(w, room)); const int x0 = mid - w;
                    if ((key || poc) && !old) box(x0, yy - h / 2, mid, yy + h / 2, fill, C_WHITE, 1); else box(x0, yy - h / 2, mid, yy + h / 2, fill, fill, 0);   // white outline on OpRes / OpSup / OPoc
                    const double pf = opf::putShare(r);
                    if (pf > 0 && !poc) { const int pw = (int)((w - ((key && !old) ? 2 : 0)) * pf + 0.5); const unsigned dk = lmc::blend(0x00000000, fill, 1); box(x0 + ((key && !old) ? 1 : 0), yy - h / 2 + 1, x0 + ((key && !old) ? 1 : 0) + pw, yy + h / 2 - 1, dk, dk, 0); }
                    if (txt) {
                        const unsigned ink = (poc && !old) ? C_DARK : (key && !old) ? C_WHITE : lmc::textColour(t);
                        if (amt) text((short)(x0 + 3), (short)yy, a.c_str(), ink, zf, true, 0);
                        if (pf >= 0 && (pf >= 0.7 || pf <= 0.3) && w >= aw + 20 && !poc) text((short)(mid - 3), (short)yy, pf >= 0.7 ? "P" : "C", ink, zf, true, 1);
                        text((short)(x0 - 3), (short)yy, q.c_str(), lmc::textColour(t), zf, t >= 3, 1);
                    }
                    ++S->drawn;
                }
                if (r.add > 0 && mxA > 0) {   // 30m change, green, pointing right
                    const int t = std::min(cap, lmc::tier(r.rAdd)); const unsigned fill = lmc::blend(C_GREEN, bg, t);
                    const std::string a = ovl::amountText(r.add), q = ovl::ratioText(r.rAdd, false);
                    const int aw = txt ? textW(a.c_str(), zf, true) : 0, qw = txt ? textW(q.c_str(), zf, t >= 3) : 0;
                    const int room = std::max(4, cw - 6 - (txt ? qw + 4 : 0));
                    int w = (int)(room * r.add / mxA + 0.5); const bool amt = txt && aw + 6 <= room; if (amt) w = std::max(w, aw + 6); else if (txt) ++S->amountsCut;
                    w = std::max(3, std::min(w, room));
                    box(mid + 1, yy - h / 2, mid + 1 + w, yy + h / 2, fill, fill, 0);
                    if (txt) {
                        if (amt) text((short)(mid + w - 2), (short)yy, a.c_str(), t >= 2 ? C_DARK : lmc::textColour(t), zf, true, 1);
                        text((short)(mid + w + 4), (short)yy, q.c_str(), lmc::blend(C_GREEN, bg, std::max(1, t)), zf, t >= 3, 0);
                    }
                }
            }
        }
        // (1.4.0) no lines or labels on the price chart: opR / opS / OPoc are tags inside their Opt Vol bars (above) and lines of the read box
    } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    OptionsProfile* p = new OptionsProfile();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE);
    p->setDescription("LRA Options Profile - Opt Vol (today) and 30m change columns from MenthorQ, opR / OPoc / opS in their bars and a MenthorQ age dot; sits left of the Limit Profile's Key Levels column.");
    p->setVersion("1.4.8");   // = OPF_VERSION (gex-build reads this literal)
    return p;
}
