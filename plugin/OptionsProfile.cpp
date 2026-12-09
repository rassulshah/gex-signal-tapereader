/********************************************************************************
 *  OptionsProfile.cpp  --  Investor/RT RTX extension  lsOptionsProfile  "Options Profile"  1.0.0  (2026-12-09 13:00 CT)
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
 *    - the read under the column headers, 3 lines: OpRes (red when 70%+ calls and not Quiet) / OPoc (cyan) / OpSup (green when Building)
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

#define OPF_VERSION "1.0.0"
#define OPF_NAME "OptionsProfile"
static const int COL_W = 120;            // each column; the Limit Profile reserves 2 x COL_W
static const unsigned C_RED = 0x00EF4444, C_GREEN = 0x0022C55E, C_CYAN = 0x0022D3EE, C_GREY = 0x00CBD5E1, C_WHITE = 0x00F8FAFC,
                      C_HEAD = 0x00E6E8EC, C_MUT = 0x008A909C, C_SEP = 0x002C313D, C_DARK = 0x000F1115;

static std::string opfFlexDir() { const char* up = getenv("USERPROFILE"); return std::string(up ? up : "C:") + "\\InvestorRT\\rtx\\lsFlexLevels\\"; }
static long long opfNowMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct OPState {
    std::string mkt, sym, chart, root; long spb = 0;
    std::string path; long long stamp = -2, checkMs = -100000, statusMs = -100000, boardMs = -100000;
    ovl::Hist H; dl::Data D; bool ovBad = false;
    long nbOff = -1; long long stampOff = -3; double off = 0; bool offOk = false;
    opf::Out out; long long outKey = 0; double outPx = 0; int outDir = 0; double outOrg = 0, outExt = 0, outOff = 0;
    opf::Ctx ctx; std::string ctxText = "none";
    bool hasRect = false; bb::Rect rect; std::string place = "none";
    int drawn = 0; long long draws = 0;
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
    void clear() { OPState* S = slot_.get(this, false); if (S && !S->sym.empty()) bb::bbSet(bb::key("LRA_OPW_", S->sym, S->spb, S->chart), std::string()); slot_.release(this); }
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
    std::string t(2u << 20, '\0'); f.read(&t[0], (std::streamsize)t.size()); t.resize((size_t)f.gcount());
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
    S.nbOff = n; S.stampOff = S.stamp; S.off = 0; S.offOk = true;
    const char* sy = getSymbol(); const std::string chartSym = sy ? sy : "";
    if (S.D.chartSym.empty() || dl::sameContract(chartSym, S.D.chartSym) || !S.D.hasPrice || S.D.asofSo < 0 || n < 2) return;
    RTARRAY cl(barClose); RTARRAYI dt(barDateTime); if ((long)cl.count < n || (long)dt.count < n) return;
    for (long i = n - 1, lo = std::max(0L, n - 3000); i >= lo; --i) {
        struct tm t; std::memset(&t, 0, sizeof t); getLocaltime((RTDATE)dt[i], &t);
        const double so = t.tm_hour * 3600.0 + t.tm_min * 60.0 + t.tm_sec;
        const bool sameDay = (S.D.y == 0) || (t.tm_year + 1900 == S.D.y && t.tm_mon + 1 == S.D.mo && t.tm_mday == S.D.d);
        if (sameDay && so <= S.D.asofSo) { float o = 0; if (dl::offsetFor((float)cl[i], S.D.px, o, S.D.em)) S.off = o; /* (review) the file's EM: a gap under 0.25 EM is quote timing noise, never a shift */ else S.offOk = false; return; }
    }
}

// lsSweepCobZig's latest Rly / Cob (LRA_PBA_: "<ms>|dir,origin,extreme,time,active[,...]") - the OPoc zone; older than 10 min = none
void OptionsProfile::readCtx(OPState& S, long long nowMs)
{
    S.ctx = opf::Ctx(); S.ctxText = "none"; std::string val;
    if (S.sym.empty() || !bb::bbGet(bb::key("LRA_PBA_", S.sym, S.spb, S.chart), val) || val.size() >= 400) return;
    const size_t bar = val.find('|'); long long st = -1;
    if (bar == std::string::npos || !bb::num(val.substr(0, bar), st) || nowMs < st || nowMs - st > 600000) return;
    const std::vector<std::string> f = bb::split(val.substr(bar + 1), ',', 8); long long d = 0;
    if (f.size() < 3 || !bb::num(f[0], d) || (d != 1 && d != -1)) return;
    char* e1 = nullptr; char* e2 = nullptr; const double org = std::strtod(f[1].c_str(), &e1), ext = std::strtod(f[2].c_str(), &e2);
    if (!e1 || *e1 || !e2 || *e2 || !std::isfinite(org) || !std::isfinite(ext) || !(org > 0) || !(ext > 0)) return;
    S.ctx.dir = (int)d; S.ctx.org = org; S.ctx.ext = ext; S.ctxText = std::string(d > 0 ? "up " : "down ") + f[1] + " -> " + f[2];
}

void OptionsProfile::status(OPState& S, long long nowMs)
{
    if (nowMs - S.statusMs < 30000 && nowMs >= S.statusMs) return;
    S.statusMs = nowMs;
    const std::string p = opfFlexDir() + "OptionsProfile.status-" + S.mkt + "-" + std::to_string(S.spb) + ".txt", tmp = p + ".tmp";
    std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc); if (!f) return;
    const opf::Out& o = S.out;
    f << "VERSION,lsOptionsProfile " << OPF_VERSION << ",OptProfileLogic " << opf::VERSION << ",OptVolLogic " << ovl::VERSION << "\n"
      << "FILE," << S.path << ",strikes " << S.H.k.size() << ",grids " << S.H.v.size() << (S.ovBad ? ",MALFORMED volume rows" : "") << ",symbol " << S.D.chartSym << "\n"
      << "OFFSET," << S.off << (S.offOk ? "" : " (refused: over 3%)") << "\n"
      << "CTX," << S.ctxText << "\n"
      << "PLACE," << S.place << "\n"
      << "OUT," << (o.ok ? "ok" : o.why) << ",30m " << (o.hasAdd ? opf::hhmm(o.t0) + "-" + opf::hhmm(o.t1) : std::string("none"))
      << ",OpRes " << (o.up >= 0 ? o.rows[(size_t)o.up].px : 0) << ",OpSup " << (o.dn >= 0 ? o.rows[(size_t)o.dn].px : 0) << ",OPoc " << (o.poc >= 0 ? o.rows[(size_t)o.poc].px : 0) << "\n"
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
    loadFile(*S, now); contractOffset(*S); readCtx(*S, now);
    const long n = getBarCount(); double px = 0;
    if (n > 0) { RTARRAY c(barClose); if ((long)c.count >= n) px = (double)c[n - 1]; }
    const long long key = S->H.ok() ? S->H.t.back() : 0;
    if (key != S->outKey || px != S->outPx || S->ctx.dir != S->outDir || S->ctx.org != S->outOrg || S->ctx.ext != S->outExt || S->off != S->outOff || S->stamp == -1) {
        S->outKey = key; S->outPx = px; S->outDir = S->ctx.dir; S->outOrg = S->ctx.org; S->outExt = S->ctx.ext; S->outOff = S->off;
        S->out = (S->offOk && S->D.hasPrice) ? opf::build(S->H, S->off, px, S->D.em, S->ctx) : opf::Out();
        if (!S->D.hasPrice && S->out.why.empty()) S->out.why = "no dealer file";
        if (!S->offOk) S->out.why = "contract offset over 3%";
    }
    status(*S, now);
}

int OptionsProfile::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    OPState* S = slot_.get(this, false);
    if (!S || S->mkt.empty()) return RTX_OK;
    try {
        ++S->draws; S->drawn = 0;
        RCT pane; pane.getPaneRect(false);
        const long nb = getBarCount(); if (nb < 1) return RTX_OK;
        const long long now = opfNowMs();
        // where: the rectangle the Limit Profile reserved left of its Key Levels column, else the right edge of the price pane
        bb::Rect R; std::string v;
        S->hasRect = !S->sym.empty() && bb::bbGet(bb::key("LRA_OPR_", S->sym, S->spb, S->chart), v) && bb::decBanner(v, now, R) && R.r - R.l >= 120;
        int L, Rt;
        if (S->hasRect) { L = R.l; Rt = R.r; S->place = "Limit Profile slot " + std::to_string(R.l) + "-" + std::to_string(R.r); }
        else { Rt = (int)pane.right - 2; L = Rt - 2 * COL_W; S->place = "pane edge (no Limit Profile 2.92+ on this chart)"; }
        const int mid = L + (Rt - L) / 2, cw = (Rt - L) / 2;
        const int top = (int)pane.top, bot = (int)pane.bottom, zf = 10, th = zf + 4;
        const unsigned bg = (unsigned)getBackgroundColor();
        box(L, top, Rt, bot, bg, bg, 0);
        vline(L, top, bot, C_SEP); vline(mid, top + th + 4, bot, C_SEP);
        const opf::Out& o = S->out;
        const int dec = S->mkt == "GC" ? 1 : S->mkt == "HG" || S->mkt == "NG" ? 3 : S->mkt == "EU" ? 4 : 2;
        // headers
        text((short)(L + cw / 2), (short)(top + 4 + th / 2), "< Opt Vol", C_HEAD, zf, true, 2);
        std::string h2 = "30m >"; if (o.ok && o.hasAdd) h2 = "30m " + opf::hhmm(o.t0) + "-" + opf::hhmm(o.t1) + " >";
        text((short)(mid + cw / 2), (short)(top + 4 + th / 2), h2.c_str(), C_HEAD, zf, true, 2);
        // the read: wrapped into the two columns' width, under the headers
        int y = top + th + 8;
        {   const std::vector<opf::Line> RL = opf::read(o, S->outPx, S->off, dec, "\xB7");
            std::vector<std::pair<std::string, unsigned> > lines;
            for (const opf::Line& l : RL) { const unsigned c = l.col == 1 ? C_RED : l.col == 2 ? C_GREEN : l.col == 3 ? C_CYAN : C_HEAD;
                std::string cur, word; std::string s = l.text + " ";
                for (char ch : s) { if (ch != ' ') { word += ch; continue; }
                    const std::string t = cur.empty() ? word : cur + " " + word;
                    if (!cur.empty() && textW(t.c_str(), zf, true) > Rt - L - 10) { lines.push_back(std::make_pair(cur, c)); cur = word; } else cur = t;
                    word.clear(); }
                if (!cur.empty()) lines.push_back(std::make_pair(cur, c)); }
            const int lh = zf + 3, bh = (int)lines.size() * lh + 6;
            box(L + 1, y, Rt - 1, y + bh, C_DARK, C_SEP, 1);
            for (size_t i = 0; i < lines.size(); ++i) text((short)(L + 5), (short)(y + 3 + lh / 2 + (int)i * lh), lines[i].first.c_str(), lines[i].second, zf, true, 0);
            y += bh + 6; }
        const int yTop = y;
        if (!o.ok) return RTX_OK;
        // the visible strikes and the bar height from their spacing
        std::vector<std::pair<int, int> > vis; double mxT = 0, mxA = 0;
        for (size_t i = 0; i < o.rows.size(); ++i) { const opf::Row& r = o.rows[i]; if (!r.inBand || !(r.tot > 0 || r.add > 0)) continue;
            PNT p; p.set((int)nb - 1, (float)r.px); const int yy = (int)p.v; if (yy < yTop || yy > bot - 3) continue;
            vis.push_back(std::make_pair(yy, (int)i)); mxT = std::max(mxT, r.tot); mxA = std::max(mxA, r.add); }
        int gap = 1000; for (size_t i = 1; i < vis.size(); ++i) gap = std::min(gap, std::abs(vis[i].first - vis[i - 1].first));
        const int h = std::max(3, std::min(th + 2, (int)(gap * 0.8)));
        const bool txt = h >= th - 3;
        for (const auto& vy : vis) {
            const opf::Row& r = o.rows[(size_t)vy.second]; const int yy = vy.first, i = vy.second;
            // Opt Vol, pointing left from the middle
            if (r.tot > 0 && mxT > 0) {
                const bool key = i == o.up || i == o.dn, poc = i == o.poc; const int t = key || poc ? 3 : lmc::tier(r.rTot);
                const unsigned full = i == o.up ? C_RED : i == o.dn ? C_GREEN : poc ? C_CYAN : C_GREY;
                const unsigned fill = (key || poc) ? full : lmc::blend(full, bg, t);
                const int room = cw - 34, w = std::max(txt ? 24 : 3, (int)(room * r.tot / mxT + 0.5)), x0 = mid - w;
                box(x0, yy - h / 2, mid, yy + h / 2, fill, fill, 0);
                const double pf = opf::putShare(r);
                if (pf > 0 && !poc) { const int pw = (int)(w * pf + 0.5); box(x0, yy - h / 2, x0 + pw, yy + h / 2, lmc::blend(0x00000000, fill, 1), lmc::blend(0x00000000, fill, 1), 0); }
                if (key || poc) { box(x0, yy - h / 2, mid, yy + h / 2, fill, C_WHITE, 1); box(x0 + 1, yy - h / 2 + 1, mid - 1, yy + h / 2 - 1, fill, fill, 0); }
                if (key && pf > 0) { const int pw = (int)((w - 2) * pf + 0.5); box(x0 + 1, yy - h / 2 + 1, x0 + 1 + pw, yy + h / 2 - 1, lmc::blend(0x00000000, fill, 1), lmc::blend(0x00000000, fill, 1), 0); }
                if (txt) {
                    const std::string a = ovl::amountText(r.tot), q = ovl::ratioText(r.rTot, false);
                    const unsigned ink = poc ? C_DARK : (key ? C_WHITE : lmc::textColour(t));
                    text((short)(x0 + 3), (short)yy, a.c_str(), ink, zf, true, 0);
                    if (pf >= 0 && (pf >= 0.7 || pf <= 0.3) && w > textW(a.c_str(), zf, true) + 16) text((short)(mid - 3), (short)yy, pf >= 0.7 ? "P" : "C", ink, zf - 1 < 10 ? 10 : zf - 1, true, 1);
                    text((short)(x0 - 3), (short)yy, q.c_str(), lmc::textColour(t), zf, t >= 3, 1);
                }
                ++S->drawn;
            }
            // 30m change, green, pointing right
            if (r.add > 0 && mxA > 0) {
                const int t = lmc::tier(r.rAdd); const unsigned fill = lmc::blend(C_GREEN, bg, t);
                const int room = cw - 34, w = std::max(txt ? 24 : 3, (int)(room * r.add / mxA + 0.5));
                box(mid + 1, yy - h / 2, mid + 1 + w, yy + h / 2, fill, fill, 0);
                if (txt) {
                    const std::string a = ovl::amountText(r.add), q = ovl::ratioText(r.rAdd, false);
                    text((short)(mid + w - 2), (short)yy, a.c_str(), t >= 2 ? C_DARK : lmc::textColour(t), zf, true, 1);
                    text((short)(mid + w + 4), (short)yy, q.c_str(), lmc::blend(C_GREEN, bg, std::max(1, t)), zf, t >= 3, 0);
                }
            }
        }
        // the three lines: stop at the price pane edge (the columns' left edge), label right-aligned above
        auto stub = [&](int i, unsigned col, const char* tag) {
            if (i < 0) { return; }
            const opf::Row& r = o.rows[(size_t)i]; PNT p; p.set((int)nb - 1, (float)r.px); const int yy = (int)p.v;
            if (yy < top + 2 || yy > bot - 2) return;
            const std::string lab = opf::levelName(tag, r, S->off, dec) + " \xB7 " + opf::stateText(opf::stateOf(o, i));
            hline(L - 4 - textW(lab.c_str(), zf + 1, true), L - 2, yy, col, 2);   // (Rassul 13:12 "cut the line before the writing") the line only as long as its label
            text((short)(L - 4), (short)(yy - th / 2 - 1), lab.c_str(), col, zf + 1, true, 1); };
        stub(o.up, C_RED, "OpRes"); stub(o.dn, C_GREEN, "OpSup");
        if (o.poc >= 0) { const char* tg = S->ctx.dir > 0 ? "OPoc Rly" : "OPoc Cob"; stub(o.poc, C_CYAN, tg); }
    } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    OptionsProfile* p = new OptionsProfile();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE);
    p->setDescription("LRA Options Profile - Opt Vol (today) and 30m change columns from MenthorQ, OpRes / OpSup / OPoc lines and the options read; sits left of the Limit Profile's Key Levels column.");
    p->setVersion("1.0.0");   // = OPF_VERSION (gex-build reads this literal)
    return p;
}
