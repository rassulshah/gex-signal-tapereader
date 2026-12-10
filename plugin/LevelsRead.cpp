/********************************************************************************
 *  LevelsRead.cpp  --  Investor/RT RTX extension  lsLevelsRead  "Levels Read"  1.1.0 (1.1.0 08:29-08:39: price's point of view - a live Rly / Cob reads its pullback liquidity, then its target liquidity, then the levels on the way; otherwise the nearest meaningful level liquidity in the way price moves and what comes if it breaks / holds; options volume at every box; standard font, green = liquidity at support, red = at resistance; the independent review's fixes)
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
#define LVR_VERSION "1.3.1"   // (1.3.1, independent review): stop runs on the Stop Spike's clock (were all refused), records up to 10 min old (a quiet chart is not redrawn), nearest heavy box, options vote at the zone only
// was #define LVR_VERSION "1.3.0"   // (1.3.0, Rassul 11:08 "i want the read to answer these questions"): target + liquidity, stops (likely / taken - the Stop Spike's LRA_SSP_), options, continue or reverse, plan
// was LVR_VERSION "1.2.0"   // (1.2.0) lots filled + box traces in the read
// was LVR_VERSION "1.1.0"   // = lvr::VERSION = the setVersion literal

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
    long long calcMs = -100000, statusMs = -100000; long n = 0; RTDATE lastRaw = 0; int pwDir = 0; long long sessKey = -1; long long wrapBuild = -1; int wrapW = -1; std::vector<std::pair<std::string, COLOR> > wrapped; std::vector<double> closes; std::string symKey; double shi = NAN, slo = NAN, px = NAN;
    lvr::In in; lvr::Out out; std::string waveNote = "not read", levelsNote, optsNote, liqNote, stopsNote = "not read", lastErr; long long nowLocal = 0; long long draws = 0, builds = 0; int drawnLines = 0;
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
    {   struct tm t; std::memset(&t, 0, sizeof t);   // (1.3.0) the last candle's end on the Stop Spike's clock (local wall time as seconds)
        if (getLocaltime(last, &t)) { long long y = t.tm_year + 1900; const unsigned m = (unsigned)t.tm_mon + 1, dd = (unsigned)t.tm_mday; y -= m <= 2;
            const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
            const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dd - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
            S.nowLocal = (era * 146097 + (long long)doe - 719468) * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec; } }   // (1.3.1) days since 1970 = the Stop Spike's clock
    S.closes.clear(); for (long i = std::max(0L, n - 6); i < n; ++i) { const double c = cl[i]; if (std::isfinite(c)) S.closes.push_back(c); }   // the reaction (last 6 closes)
    if (n == S.n && last == S.lastRaw && std::isfinite(S.shi)) { const double h = hi[n - 1], l = lo[n - 1]; if (std::isfinite(h)) S.shi = std::max(S.shi, h); if (std::isfinite(l)) S.slo = std::min(S.slo, l); return; }
    auto key = [this](RTDATE d) -> long long { struct tm t; std::memset(&t, 0, sizeof t); if (!getLocaltime(d, &t)) return -1;
        long long y = t.tm_year + 1900; const unsigned m = (unsigned)t.tm_mon + 1, dd = (unsigned)t.tm_mday;   // days from civil (review: no month-end gaps)
        y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
        const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dd - 1; const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        const long long days = era * 146097 + (long long)doe - 719468; return t.tm_hour >= 17 ? days + 1 : days; };   // 17:00 starts the next session; (1.3.1) days since 1970 = the Stop Spike's boardSession
    const long long k = key(last); double h = NAN, l = NAN;
    if (k == S.sessKey && n > S.n && n - S.n <= 50 && std::isfinite(S.shi)) {   // (re-check) the same session: only the new candles
        for (long i = S.n - 1; i < n; ++i) { const double bh = hi[i], bl = lo[i]; if (std::isfinite(bh)) S.shi = std::max(S.shi, bh); if (std::isfinite(bl)) S.slo = std::min(S.slo, bl); }
        S.n = n; S.lastRaw = last; return; }
    S.sessKey = k;
    for (long i = n - 1; i >= 0 && n - i <= 20000; --i) { if (key((RTDATE)times[i]) != k) break;
        const double bh = hi[i], bl = lo[i]; if (std::isfinite(bh)) h = std::isfinite(h) ? std::max(h, bh) : bh; if (std::isfinite(bl)) l = std::isfinite(l) ? std::min(l, bl) : bl; }
    S.shi = h; S.slo = l; S.n = n; S.lastRaw = last;
}

// (1.3.1, review M13 / O2) a profile record is used while it is at most 10 min old (IRT does not redraw a quiet chart, so its profiles post
// less often than every 30 s; an older one - a profile removed or stuck - is not used)
void LevelsRead::inputs(LRState& S) {
    std::string v; S.in = lvr::In(); const long long nowMs = lvrMs();
    if (bb::bbGet(bb::key("LRA_PFL_", S.sym, S.spb, S.chart), v) && lvr::fresh(v, nowMs) && pfb::decLevels(v, -1, S.in.lv)) S.levelsNote = std::to_string(S.in.lv.size()) + " key levels (Limit Profile)";
    else { S.in.lv.clear(); S.levelsNote = "none - needs lsLimitProfile 2.93+ on this chart"; }
    v.clear();
    if (bb::bbGet(bb::key("LRA_PFO_", S.sym, S.spb, S.chart), v) && lvr::fresh(v, nowMs) && pfb::decOpts(v, -1, S.in.op)) S.optsNote = S.in.op.empty() ? "none (options data stale)" : std::to_string(S.in.op.size()) + " options levels";
    else { S.in.op.clear(); S.optsNote = "none - no lsOptionsProfile 1.4.3+ on this chart"; }
    v.clear();
    if (bb::bbGet(bb::key("LRA_PFQ_", S.sym, S.spb, S.chart), v) && lvr::fresh(v, nowMs) && pfb::decLiq(v, -1, S.in.lq)) S.liqNote = std::to_string(S.in.lq.size()) + " liquidity nodes";
    else { S.in.lq.clear(); S.liqNote = "none - no lsLiqProfile 1.2+ on this chart"; }
    // Price Wave's latest Rly / Cob: "<ms>|<dir>,<origin>,<extreme>,<time>,<active>,..." - older than 10 min = no direction
    v.clear(); S.pwDir = 0;
    if (!bb::bbGet(bb::key("LRA_PBA_", S.sym, S.spb, S.chart), v) || v.empty()) S.waveNote = "no Price Wave on this chart";
    else { const size_t b = v.find('|'); long long ms = -1; char* e = nullptr;
        std::string hd; if (b != std::string::npos && b > 0 && b < 20) { hd = v.substr(0, b); ms = std::strtoll(hd.c_str(), &e, 10); if (!e || *e) ms = -1; }   // (1.3.1) e points into hd, kept alive
        const long d = ms >= 0 ? std::strtol(v.c_str() + b + 1, &e, 10) : 0; const long long now = lvrMs();
        if (ms < 0 || (d != 1 && d != -1) || !e || *e != ',') S.waveNote = "Price Wave record unreadable";
        else if (now < ms || now - ms > 600000) S.waveNote = "Price Wave record older than 10 min";
        else { S.pwDir = (int)d; S.waveNote = d > 0 ? "Rly" : "Cob"; } }
    // (1.1.0) the Liquidity Profile's wave (pullback / target boxes): live while Price Wave has it and price has not gone back through its origin
    v.clear(); pfb::Wave w;
    if (bb::bbGet(bb::key("LRA_PFP_", S.sym, S.spb, S.chart), v) && lvr::fresh(v, nowMs) && pfb::decWave(v, -1, w)) S.in.wave = w;   // (1.3.1) up to 10 min (Price Wave's limit); a stuck Liquidity Profile still drops out
    S.in.waveOn = S.pwDir != 0 && S.in.wave.dir == S.pwDir && std::isfinite(S.px) && (S.pwDir > 0 ? S.px >= S.in.wave.org : S.px <= S.in.wave.org);
    if (S.pwDir != 0 && S.in.wave.dir == 0) S.waveNote += " (no lsLiqProfile 1.2.2+ wave on this chart)";
    else if (S.pwDir != 0 && !S.in.waveOn) S.waveNote += " (failed / not the Liquidity Profile's wave)";
    // (1.3.0) the Stop Spike's latest confirmed stop run of this session (LRA_SSP_<MKT>)
    v.clear();
    if (!bb::bbGet(std::string("LRA_SSP_") + S.mkt, v) || v.empty()) S.stopsNote = "no Stop Spike on this market";
    else if (!lvr::decStopRun(v, lvrMs(), S.sessKey, S.in.sr)) S.stopsNote = "no confirmed stop run this session (or the Stop Spike stopped posting)";
    else S.stopsNote = std::string(S.in.sr.dir > 0 ? "sell stops" : "buy stops") + " at " + S.in.sr.name + ", " + lvr::hhmm(S.in.sr.t) + ", " + lvr::fmtX(S.in.sr.x) + ", mag " + std::to_string(S.in.sr.mag);
    S.in.now = S.nowLocal; S.in.spb = S.spb;
    S.in.closes = S.closes;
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
    FONT fl; fl.id = TAHOMA; fl.size = 10; fl.style = PLAIN;   // (1.1.0, Rassul 08:38 "use standard font", 08:42 "use font that looks like this" - a plain Segoe-like sans: Tahoma, never bold)
    setFont(fl);
    const int room = x1 - x0 - 12;
    auto meas = [this](const std::string& t) { return (int)getTextWidth(t.c_str(), -1); };
    // every line wrapped to the box width (review: nothing cut from the end); at most 12 rows in all
    if (S.wrapBuild != S.builds || S.wrapW != room) {   // (re-check) wrapped once per build / width, not on every draw; the stops line always kept
        S.wrapBuild = S.builds; S.wrapW = room; S.wrapped.clear();
        if (!S.out.ok) S.wrapped.push_back(std::make_pair(S.out.why.empty() ? std::string("waiting for the profiles") : S.out.why, (COLOR)0x009CA3AF));
        else for (size_t i = 0; i < S.out.lines.size(); ++i) { const lvr::Line& L = S.out.lines[i];
            const COLOR c = L.col == lvr::GREEN ? (COLOR)0x0022C55E : L.col == lvr::RED ? (COLOR)0x00EF4444 : L.col == lvr::GREY ? (COLOR)0x009CA3AF : L.col == lvr::LIME ? (COLOR)0x00A3E635 : (COLOR)0x00D4D7DD;
            const std::vector<std::string> w = lvr::wrap(L.text, room, 3, meas);
            const size_t left = (i + 1 < S.out.lines.size()) ? 3 : 0;   // room kept for the last (stops) line
            for (const std::string& r : w) { if (S.wrapped.size() + left < 16 || i + 1 == S.out.lines.size()) S.wrapped.push_back(std::make_pair(r, c)); } } }
    struct Row { std::string t; COLOR c; };
    std::vector<Row> rows; for (const auto& p : S.wrapped) rows.push_back({ p.first, p.second });
    // (1.1.0) a short pane: show the rows that fit (the box never runs past the pane, nothing is drawn over the pane below)
    const int fitRows = std::max(0, (B - T - 4 - 6 - 2) / 14);   // (1.1.0, Rassul 08:55 "get rid of the header") lines only
    if (fitRows < 1) return;
    if ((int)rows.size() > fitRows) rows.resize((size_t)fitRows);
    const int h = 6 + (int)rows.size() * 14;
    { RCT g; g.set(lvrC(x0), lvrC(T + 4), lvrC(x1), lvrC(T + 4 + h)); setPen((COLOR)0x002C313D, 1, P_SOLID); g.draw(1, (COLOR)0x002C313D, (COLOR)0x00141821, DRAW_OPAQUE, PAT_SOLID); }
    auto put = [&](const std::string& t, int x, int y, COLOR c) { setTextColor(c); RCT r; r.set(lvrC(x), lvrC(y), lvrC(x1 - 4), lvrC(y + 14)); r.drawText(t.c_str(), false, false); };
    int y = T + 7;
    for (const Row& r : rows) { put(r.t, x0 + 6, y, r.c); y += 14; ++S.drawnLines; }
}

void LevelsRead::status(LRState& S) {
    const long long ms = lvrMs(); if (ms - S.statusMs < 30000 && ms >= S.statusMs) return; S.statusMs = ms;
    const std::string fx = lvrFlex(); if (fx.empty()) return;
    std::string o = std::string("LevelsRead ") + LVR_VERSION + "\nMARKET," + S.mkt + " " + S.sym + "," + std::to_string(S.spb) + "s,chart " + S.chart + "\n";
    char b[200]; std::snprintf(b, sizeof b, "PRICE,%.10g,session high %.10g,low %.10g,box %.10g\n", S.px, S.shi, S.slo, S.in.box); o += b;
    o += "INPUTS,levels: " + S.levelsNote + ",options: " + S.optsNote + ",liquidity: " + S.liqNote + ",wave: " + S.waveNote + ",stops: " + S.stopsNote + "\n";
    { const std::vector<lvr::Zone> Z = lvr::zones(S.in); o += "ZONES," + std::to_string(Z.size()) + (S.out.mode == 1 ? ",mode wave" : S.out.mode == 2 ? ",mode levels" : "");
      for (const lvr::Zone& z : Z) { std::snprintf(b, sizeof b, " [%.10g-%.10g %s s%d%s%s]", z.lo, z.hi, z.name.c_str(), z.score, z.pulled ? " pulled" : "", z.big ? " big" : ""); o += b; } o += "\n";
      std::snprintf(b, sizeof b, "WAVE,dir %d,origin %.10g,extreme %.10g,pullback boxes %d,target boxes %d,live %d\n", S.in.wave.dir, S.in.wave.org, S.in.wave.ext, (int)S.in.wave.pb.size(), (int)S.in.wave.tg.size(), S.in.waveOn ? 1 : 0); o += b; }
    for (const lvr::Line& L : S.out.lines) o += "LINE," + L.text + "\n";
    if (!S.out.ok) o += "NOT_READY," + S.out.why + "\n";
    o += "DRAW,draws " + std::to_string(S.draws) + ",builds " + std::to_string(S.builds) + ",lines drawn " + std::to_string(S.drawnLines) + (S.lastErr.empty() ? std::string() : ",last error " + S.lastErr) + "\n";
    std::string mk = S.mkt; for (char& c : mk) if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = '_';
    std::string sk; for (char c : S.sym) if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) sk += c;   // (review) the contract in the name
    lvrWrite(fx + LVR_SEP "LevelsRead.status-" + mk + "-" + (sk.empty() ? std::string("X") : sk) + "-" + std::to_string(S.spb) + ".txt", o);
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
    p->setVersion("1.3.1");   // = LVR_VERSION = lvr::VERSION (gex-build reads this literal)
    return p;
}
