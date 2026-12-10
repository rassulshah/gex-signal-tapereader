/********************************************************************************
 *  LevelsRead.cpp  --  Investor/RT RTX extension  lsLevelsRead  "Levels Read"  1.0.0
 *
 *  2026-12-10 08:06 CT Rassul: "instead of having a momentum read, i want a complete levels read here looking at levels, liquidity and
 *  options data (when available) to determine liquidity targets, potential support and resistance, entry and target and hod lod liquidity
 *  targets ... you must coordinate the 3 profiles together to help determine what price is targeting now and eventually"; 08:21 "build it,
 *  then quality check it", "show mockup too", "i want to see examples" (levels-read.html v0.1).
 *  Added to the Momentum pane (OVERLAY): a read box right of the last candle. It reads only the profiles' shared records - the Limit
 *  Profile's key badges (LRA_PFL_), the Options Profile's opR / OPoc / opS (LRA_PFO_), the Liquidity Profile's level nodes (LRA_PFQ_) -
 *  and Price Wave's latest Rly / Cob (LRA_PBA_); the rules are LevelsReadLogic.h. No feed, no files read, no settings.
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
#include "LevelsReadLogic.h"
#include "BannerBoard.h"
#include "MarketKey.h"
#include "HostSlot.h"
#define LSPERF_PLUGIN "LevelsRead"
#include "PerfGuard.h"
#include "SettingsGuard.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

#if defined(_WIN32)
#define LVR_SEP "\\"
#else
#define LVR_SEP "/"
#endif
#define LVR_VERSION "1.0.0"   // = lvr::VERSION = the setVersion literal

static long long lvrMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static short lvrC(int v) { return (short)(v < -32000 ? -32000 : v > 32000 ? 32000 : v); }
static std::string lvrFlex() { const char* up = std::getenv("USERPROFILE"); if (!up || !*up) return std::string(); return std::string(up) + LVR_SEP "InvestorRT" LVR_SEP "rtx" LVR_SEP "lsFlexLevels"; }
static bool lvrWrite(const std::string& path, const std::string& text) {
    const std::string tmp = path + ".tmp"; FILE* f = std::fopen(tmp.c_str(), "wb"); if (!f) return false;
    const bool w = std::fwrite(text.data(), 1, text.size(), f) == text.size(); const bool fl = std::fflush(f) == 0; std::fclose(f);
    if (!w || !fl) { std::remove(tmp.c_str()); return false; }
    std::remove(path.c_str()); if (std::rename(tmp.c_str(), path.c_str()) != 0) { std::remove(tmp.c_str()); return false; } return true;
}
static int lvrBoxTicks(const std::string& m) { return m == "NQ" ? 20 : m == "CL" ? 5 : m == "GC" ? 10 : m == "HG" ? 10 : m == "NG" ? 5 : 4; }   // = lvq::boxTicksFor

struct LRState {
    std::string sym, chart, mkt; long spb = 0; double tick = 0;
    long long calcMs = -100000, statusMs = -100000; long n = 0; RTDATE lastRaw = 0; double shi = NAN, slo = NAN, px = NAN;
    lvr::In in; lvr::Out out; std::string waveNote = "not read", levelsNote, optsNote, liqNote, lastErr; long long draws = 0, builds = 0; int drawnLines = 0;
};

class LevelsRead : public cppExtension {
public:
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    HostSlot<LRState> slot_;
    void clear() { slot_.release(this); }
    bool identify(LRState& S);
    void session(LRState& S);
    void inputs(LRState& S);
    void render(LRState& S);
    void status(LRState& S);
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
int cppExtension::calc(int) { return RTX_OK; }   // all the work is in the post draw (1 s cache)
int cppExtension::done(void) { LevelsRead* me = static_cast<LevelsRead*>(this); try { me->clear(); } catch (...) {} return RTX_OK; }
int cppExtension::destroy(void) { LevelsRead* me = static_cast<LevelsRead*>(this); try { me->clear(); } catch (...) {} return RTX_OK; }

bool LevelsRead::identify(LRState& S) {
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); const std::string root = rs ? rs : "";
    const double tick = (double)getProperty(SYM_TICKINCR); const long spb = getSecondsPerBar();
    const char* sy = getSymbol(); const char* cl = getChartLabel();
    if (root.empty() || !std::isfinite(tick) || !(tick > 0) || tick >= 1000 || spb <= 0 || !sy) return false;
    const std::string sym = sy, chart = cl ? cl : "";
    if (sym != S.sym || spb != S.spb || chart != S.chart || std::fabs(tick - S.tick) > 1e-12) { S = LRState(); S.sym = sym; S.chart = chart; S.spb = spb; S.tick = tick; S.mkt = mkey::norm(root); }
    return true;
}

// the session (17:00 CT roll) high / low so far and the last price, from the chart's own candles
void LevelsRead::session(LRState& S) {
    const long n = getBarCount(); if (n < 1) return;
    RTARRAYI times(barDateTime); RTARRAY hi(barHigh), lo(barLow), cl(barClose);
    if ((long)times.count < n || (long)hi.count < n || (long)lo.count < n || (long)cl.count < n) return;
    const RTDATE last = (RTDATE)times[n - 1]; S.px = (double)cl[n - 1];
    if (n == S.n && last == S.lastRaw && std::isfinite(S.shi)) { const double h = hi[n - 1], l = lo[n - 1]; if (std::isfinite(h)) S.shi = std::max(S.shi, h); if (std::isfinite(l)) S.slo = std::min(S.slo, l); return; }
    S.n = n; S.lastRaw = last;
    auto key = [this](RTDATE d) -> long long { struct tm t; std::memset(&t, 0, sizeof t); if (!getLocaltime(d, &t)) return -1;
        const long long days = (long long)(t.tm_year + 1900) * 372 + t.tm_mon * 31 + t.tm_mday; return t.tm_hour >= 17 ? days + 1 : days; };   // 17:00 starts the next session
    const long long k = key(last); double h = NAN, l = NAN;
    for (long i = n - 1; i >= 0 && n - i <= 3000; --i) { if (key((RTDATE)times[i]) != k) break;
        const double bh = hi[i], bl = lo[i]; if (std::isfinite(bh)) h = std::isfinite(h) ? std::max(h, bh) : bh; if (std::isfinite(bl)) l = std::isfinite(l) ? std::min(l, bl) : bl; }
    S.shi = h; S.slo = l;
}

void LevelsRead::inputs(LRState& S) {
    std::string v; S.in = lvr::In();
    if (bb::bbGet(bb::key("LRA_PFL_", S.sym, S.spb, S.chart), v) && pfb::decLevels(v, -1, S.in.lv)) S.levelsNote = std::to_string(S.in.lv.size()) + " key levels (Limit Profile)";
    else { S.in.lv.clear(); S.levelsNote = "none - needs lsLimitProfile 2.93+ on this chart"; }
    v.clear();
    if (bb::bbGet(bb::key("LRA_PFO_", S.sym, S.spb, S.chart), v) && pfb::decOpts(v, -1, S.in.op)) S.optsNote = S.in.op.empty() ? "none (options data stale)" : std::to_string(S.in.op.size()) + " options levels";
    else { S.in.op.clear(); S.optsNote = "none - no lsOptionsProfile 1.4.3+ on this chart"; }
    v.clear();
    if (bb::bbGet(bb::key("LRA_PFQ_", S.sym, S.spb, S.chart), v) && pfb::decLiq(v, -1, S.in.lq)) S.liqNote = std::to_string(S.in.lq.size()) + " liquidity nodes";
    else { S.in.lq.clear(); S.liqNote = "none - no lsLiqProfile 1.2+ on this chart"; }
    // Price Wave's latest Rly / Cob: "<ms>|<dir>,<origin>,<extreme>,<time>,<active>,..." - older than 10 min = no direction
    v.clear(); S.in.dir = 0;
    if (!bb::bbGet(bb::key("LRA_PBA_", S.sym, S.spb, S.chart), v) || v.empty()) S.waveNote = "no Price Wave on this chart";
    else { const size_t b = v.find('|'); long long ms = -1; char* e = nullptr;
        if (b != std::string::npos && b > 0 && b < 20) { ms = std::strtoll(v.substr(0, b).c_str(), &e, 10); if (!e || *e) ms = -1; }
        const long d = ms >= 0 ? std::strtol(v.c_str() + b + 1, &e, 10) : 0; const long long now = lvrMs();
        if (ms < 0 || (d != 1 && d != -1) || !e || *e != ',') S.waveNote = "Price Wave record unreadable";
        else if (now < ms || now - ms > 600000) S.waveNote = "Price Wave record older than 10 min";
        else { S.in.dir = (int)d; S.waveNote = d > 0 ? "Rly" : "Cob"; } }
    S.in.px = S.px; S.in.tick = S.tick; S.in.box = S.tick * lvrBoxTicks(S.mkt); S.in.shi = S.shi; S.in.slo = S.slo;
}

void LevelsRead::render(LRState& S) {
    S.drawnLines = 0;
    RCT pane; pane.getPaneRect(false); const int T = pane.top, B = pane.bottom, Rt = pane.right;
    const long n = getBarCount(); if (n < 1) return;
    PNT p; int ih = 0; if (getDrawPosition((int)(n - 1), (float)(std::isfinite(S.px) ? S.px : 0.0), &p, &ih) != RTX_OK) return;
    int x0 = std::max((int)pane.left + 4, (int)p.h + 24); const int x1 = Rt - 6;
    if (x1 - x0 < 260) x0 = x1 - 260;
    if (x0 <= (int)pane.left || x1 - x0 < 200) return;
    FONT fh; fh.id = HELVETICA; fh.size = 10; fh.style = BOLD; FONT fl = fh; fl.style = PLAIN; FONT fb = fh;
    const int rows = 1 + (S.out.ok ? (int)S.out.lines.size() : 1), h = 6 + rows * 15;
    if (T + 4 + h > B) return;
    { RCT g; g.set(lvrC(x0), lvrC(T + 4), lvrC(x1), lvrC(T + 4 + h)); setPen((COLOR)0x002C313D, 1, P_SOLID); g.draw(1, (COLOR)0x002C313D, (COLOR)0x00141821, DRAW_OPAQUE, PAT_SOLID); }
    auto put = [&](const std::string& s0, int y, FONT f, COLOR c) {
        setFont(f); setTextColor(c); std::string s = s0; const int room = x1 - x0 - 12;
        while (!s.empty() && getTextWidth(s.c_str(), -1) > room) { s.pop_back(); while (!s.empty() && s.back() == ' ') s.pop_back(); if (getTextWidth((s + "..").c_str(), -1) <= room) { s += ".."; break; } }
        RCT r; r.set(lvrC(x0 + 6), lvrC(y), lvrC(x1 - 4), lvrC(y + 14)); r.drawText(s.c_str(), false, false); };
    std::string head = std::string("Levels Read v") + LVR_VERSION;
    put(head, T + 6, fh, (COLOR)0x00E6E8EC);
    { setFont(fl); const int hw = getTextWidth(head.c_str(), -1) + 12;   // sources present: K levels, O options, L liquidity (grey = missing)
      const char* tags[3] = { "K", "O", "L" }; const bool have[3] = { !S.in.lv.empty(), !S.in.op.empty(), !S.in.lq.empty() };
      for (int k = 0; k < 3; ++k) { if (x0 + 6 + hw + k * 14 + 12 > x1) break; setTextColor(have[k] ? (COLOR)0x00A78BFA : (COLOR)0x00555A66);
          RCT r; r.set(lvrC(x0 + 6 + hw + k * 14), lvrC(T + 6), lvrC(x0 + 18 + hw + k * 14), lvrC(T + 20)); r.drawText(tags[k], false, false); } }
    if (!S.out.ok) { put(S.out.why.empty() ? std::string("waiting for the profiles") : S.out.why, T + 21, fl, (COLOR)0x009CA3AF); S.drawnLines = 1; return; }
    int y = T + 21;
    for (size_t i = 0; i < S.out.lines.size(); ++i) { const lvr::Line& L = S.out.lines[i];
        const COLOR c = L.col == lvr::GREEN ? (COLOR)0x0022C55E : L.col == lvr::RED ? (COLOR)0x00EF4444 : L.col == lvr::GREY ? (COLOR)0x009CA3AF : (COLOR)0x00E6E8EC;
        put(L.text, y, i == 0 ? fb : fl, c); y += 15; ++S.drawnLines; }
}

void LevelsRead::status(LRState& S) {
    const long long ms = lvrMs(); if (ms - S.statusMs < 30000 && ms >= S.statusMs) return; S.statusMs = ms;
    const std::string fx = lvrFlex(); if (fx.empty()) return;
    std::string o = std::string("LevelsRead ") + LVR_VERSION + "\nMARKET," + S.mkt + " " + S.sym + "," + std::to_string(S.spb) + "s,chart " + S.chart + "\n";
    char b[200]; std::snprintf(b, sizeof b, "PRICE,%.10g,session high %.10g,low %.10g,box %.10g\n", S.px, S.shi, S.slo, S.in.box); o += b;
    o += "INPUTS,levels: " + S.levelsNote + ",options: " + S.optsNote + ",liquidity: " + S.liqNote + ",wave: " + S.waveNote + "\n";
    o += "ZONES," + std::to_string(S.out.zones.size()); for (const lvr::Zone& z : S.out.zones) { std::snprintf(b, sizeof b, " [%.10g-%.10g s%d%s]", z.lo, z.hi, z.score, z.pulled ? " pulled" : ""); o += b; } o += "\n";
    for (const lvr::Line& L : S.out.lines) o += "LINE," + L.text + "\n";
    if (!S.out.ok) o += "NOT_READY," + S.out.why + "\n";
    o += "DRAW,draws " + std::to_string(S.draws) + ",builds " + std::to_string(S.builds) + ",lines drawn " + std::to_string(S.drawnLines) + (S.lastErr.empty() ? std::string() : ",last error " + S.lastErr) + "\n";
    std::string mk = S.mkt; for (char& c : mk) if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = '_';
    lvrWrite(fx + LVR_SEP "LevelsRead.status-" + mk + "-" + std::to_string(S.spb) + ".txt", o);
}

int LevelsRead::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    if (getReason() == REASON_PREDRAW) return RTX_OK;
    LRState* S = slot_.get(this, true); if (!S) return RTX_OK;
    try {
        if (!identify(*S)) return RTX_OK;
        ++S->draws;
        const long long ms = lvrMs();
        if (ms - S->calcMs >= 1000 || ms < S->calcMs) { S->calcMs = ms; session(*S); inputs(*S); S->out = lvr::build(S->in); ++S->builds; }
        render(*S); status(*S);
    } catch (const std::exception& ex) { S->lastErr = std::string("draw: ") + ex.what(); }
      catch (...) { S->lastErr = "draw: unknown"; }
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    LevelsRead* p = new LevelsRead();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI);
    p->setDescription("LRA Levels Read - add to the Momentum pane: one read from the Limit Profile's key levels, the Options Profile and the Liquidity Profile - where price heads now and then (Price Wave's Rly / Cob), the strongest resistance and support (sources agreeing), entry / stop / targets and the HOD / LOD liquidity targets. '?' until proven per market.");
    p->setVersion("1.0.0");   // = LVR_VERSION = lvr::VERSION (gex-build reads this literal)
    return p;
}
