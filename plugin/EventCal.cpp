/********************************************************************************
 *  EventCal.cpp  --  Investor/RT RTX extension  lsEventCal  "Event Calendar"  1.6.0  (2026-12-23 Rassul 08:36 CT "move the calendar to the right so we will have more vertical space for the options profile": right of the RS box, short words when there is less room; 2026-12-02; 1.3.0: back to the top-left corner, flush, its rectangle shared for the Cob box; 1.2.0 2026-11-27: top centre over the candles; 1.1.0: contract line + 0DTE line, docked top left;
 *  1.0.1: today only, status heartbeat)
 *
 *  Rassul 2026-11-17 18:09 CT: "the calendar at the top center of important events that are coming up for the market that im trading
 *  ... for crude it could include inventories. other events are like fomc etc ... after 30 min of the even it can be removed";
 *  18:22 "i only want market moving events medium and high impact ... be carefull with the font size and spacing"; 18:25 "build".
 *  On the PRICE pane: a compact box at the top centre (beside the HOD / LOD table when that table is on the chart, never over it,
 *  never right of the last bar): the next medium / high impact events of the chart's market TODAY (the 5 PM - 5 PM session; at most 3), one line each
 *  ("Wed 1:00 PM  FOMC Minutes  18h 35m"); high impact bold, medium plain; amber inside the last hour, red "out 11m" for 30 min after
 *  the release, then gone. No title row, no settings, no hovers. Logic: EventCalLogic.h (SDK-free, Linux-tested).
 *  INPUT  lsFlexLevels\LRA-Calendar-ALL.csv (the nightly lra.event_calendar, which also scores each event type's real impact per
 *         market and drops / demotes the ones that do not move it); missing / stale = the built-in list.
 *  FILE   lsFlexLevels\EventCal.status-<MKT>-<spb>.txt   version, source, place, the rows shown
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
#include "EventCalLogic.h"
#include "BoxDock.h"
#include "BannerBoard.h"   // (1.3.0) the calendar's rectangle for the Cob box (lsSweepCobZig) beside it
#include "MarketKey.h"
#include "HostSlot.h"
#ifndef LSPERF_PLUGIN   // (2026-11-18 memory hunt) the IRT performance guard: time and memory of every calc / draw (Perf\perf- / permem-<plugin>)
  #define LSPERF_PLUGIN "EventCal"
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
#include <sys/stat.h>
#include <vector>

#if defined(_WIN32)
#define EC_SEP "\\"
#else
#define EC_SEP "/"
#endif
static const long long EC_MAX_FILE = 256 * 1024;

static long long ecMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static std::string ecFlex() { const char* up = std::getenv("USERPROFILE"); return up && *up ? std::string(up) + EC_SEP "InvestorRT" EC_SEP "rtx" EC_SEP "lsFlexLevels" : std::string(); }
static bool ecPublish(const std::string& path, const std::string& text) {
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
// bounded, torn-safe read: the stamp before and after must match, else keep the last good copy
static bool ecRead(const std::string& path, std::string& out, long long& stamp) {
    struct stat a; if (stat(path.c_str(), &a) != 0) return false;
    if ((long long)a.st_size <= 0 || (long long)a.st_size > EC_MAX_FILE) return false;
    std::ifstream f(path.c_str(), std::ios::binary); if (!f) return false;
    std::string s((size_t)a.st_size, '\0'); f.read(&s[0], (std::streamsize)s.size()); if ((long long)f.gcount() != (long long)a.st_size) return false;
    struct stat b; if (stat(path.c_str(), &b) != 0 || b.st_mtime != a.st_mtime || b.st_size != a.st_size) return false;
    out.swap(s); stamp = (long long)a.st_mtime * 1000000LL + (long long)a.st_size; return true;
}

struct ECState {
    std::string mkt, sym, chart; int spb = 0;
    ecal::File file; long long fileStamp = -1; long long checkMs = -1; std::string fileWhy = "not read yet";
    ecal::Times times; long long timesStamp = -1, timesCheckMs = -1;   // (1.4.0) LRA-ActiveTimes-<MKT>.csv
    bdk::TableWatch hl;
    std::string statusPath, statusBody; long long statusMs = -1;
};

class EventCal : public cppExtension {
public:
    SS_SAFE_DIALOG(EventCal, "EventCal")       // the chart-less Add / settings copy never calls into the chart
    EventCal() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    HostSlot<ECState> slot_;
    void clear() { slot_.release(this); }
    bool identify(ECState& S);
    void loadFile(ECState& S, long long ms);
    void loadTimes(ECState& S, long long ms);
    void status(ECState& S, long long ms, const std::string& body);
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
int cppExtension::done(void) { static_cast<EventCal*>(this)->clear(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<EventCal*>(this)->clear(); return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); try { EventCal* e = static_cast<EventCal*>(this); e->slot_.get(e, true); } catch (...) {} return RTX_OK; }   // (1.3.1, Rassul 2026-12-03 18:11 CT "go for all" on the independent review) the chart state is made here: IRT does not keep what draw() sets, so a state made in draw was rebuilt (and the calendar file re-read) on every draw and never freed - 0.22 GB a session

bool EventCal::identify(ECState& S) {
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); std::string root = rs ? rs : "";
    for (char& c : root) if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = '_';
    const char* sy = getSymbol(); const char* cl = getChartLabel();
    int spb = getSecondsPerBar(); if (spb < 0) spb = 0;
    if (root.empty()) return false;
    const std::string mkt = mkey::norm(root);
    if (mkt != S.mkt || spb != S.spb) {
        S.mkt = mkt; S.spb = spb; S.statusBody.clear(); S.statusMs = -1;
        S.times = ecal::Times(); S.timesStamp = -1; S.timesCheckMs = -1;   // (1.4.0) another market: its own windows
        const std::string d = ecFlex();
        S.statusPath = d.empty() ? std::string() : d + EC_SEP "EventCal.status-" + mkt + "-" + std::to_string(spb) + ".txt";
    }
    S.sym = sy ? sy : ""; S.chart = cl ? cl : "";
    return true;
}

void EventCal::loadFile(ECState& S, long long ms) {      // at most every 10 s; re-parsed only when the stamp changes
    if (S.checkMs >= 0 && ms - S.checkMs < 10000) return;
    S.checkMs = ms;
    const std::string d = ecFlex(); if (d.empty()) { S.file = ecal::File(); S.fileWhy = "no USERPROFILE"; return; }
    const std::string p = d + EC_SEP "LRA-Calendar-ALL.csv";
    struct stat a; if (stat(p.c_str(), &a) != 0) { S.file = ecal::File(); S.fileStamp = -1; S.fileWhy = "no file"; return; }
    const long long st = (long long)a.st_mtime * 1000000LL + (long long)a.st_size;
    if (st == S.fileStamp) return;
    std::string text; long long stamp = -1;
    if (!ecRead(p, text, stamp)) { S.fileWhy = "read failed (kept the last good copy)"; return; }
    ecal::File F = ecal::parse(text);
    if (F.ok || !S.file.ok) S.file = F;                   // a garbled file never replaces a good one
    S.fileStamp = stamp; S.fileWhy = F.ok ? "ok" : F.why;
}

// (1.4.0) the market's best trading windows (the nightly lra.active_times): at most every 10 s, re-parsed only when the stamp changes;
// a garbled file never replaces a good one; no file = no Best line
void EventCal::loadTimes(ECState& S, long long ms) {
    if (S.timesCheckMs >= 0 && ms - S.timesCheckMs < 10000) return;
    S.timesCheckMs = ms;
    const std::string d = ecFlex(); if (d.empty() || S.mkt.empty()) return;
    const std::string p = d + EC_SEP "LRA-ActiveTimes-" + S.mkt + ".csv";
    struct stat a; if (stat(p.c_str(), &a) != 0) { S.times = ecal::Times(); S.times.why = "no file"; S.timesStamp = -1; return; }
    const long long st = (long long)a.st_mtime * 1000000LL + (long long)a.st_size;
    if (st == S.timesStamp) return;
    std::string text; long long stamp = -1;
    if (!ecRead(p, text, stamp)) return;
    ecal::Times T = ecal::parseTimes(text, S.mkt);
    if (T.ok || !S.times.ok) S.times = T; else S.times.why = "kept the last good copy (" + T.why + ")";
    S.timesStamp = stamp;
}

void EventCal::status(ECState& S, long long ms, const std::string& body) {
    if (S.statusPath.empty()) return;
    if (body == S.statusBody && S.statusMs >= 0 && ms - S.statusMs < 600000) return;   // unchanged: rewritten every 10 min (the nightly code-health freshness check)
    if (S.statusMs >= 0 && ms - S.statusMs < 30000 && S.statusBody.size() == body.size()) return;   // countdowns alone: at most every 30 s
    S.statusMs = ms; S.statusBody = body; ecPublish(S.statusPath, body);
}

static short ecC(int v) { return (short)(v < -32000 ? -32000 : v > 32000 ? 32000 : v); }

int EventCal::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    ECState* S = slot_.get(this, false);   // (1.3.1) read only: calc creates it
    if (!S) return RTX_OK;
    try {
        if (!identify(*S)) return RTX_OK;
        const long long ms = ecMs();
        loadFile(*S, ms);
        loadTimes(*S, ms);
        const std::time_t tt = std::time(nullptr); struct tm lt; std::memset(&lt, 0, sizeof lt);
#if defined(_WIN32)
        if (localtime_s(&lt, &tt) != 0) return RTX_OK;
#else
        if (!localtime_r(&tt, &lt)) return RTX_OK;
#endif
        const long long now = ecal::minAbs(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, lt.tm_hour, lt.tm_min);   // the PC's clock (Central)
        std::string srcWhy; const std::vector<ecal::Ev> src = ecal::source(S->file, S->mkt, now, &srcWhy);
        if (!S->file.ok && S->fileWhy != "ok" && srcWhy.find(S->fileWhy) == std::string::npos) srcWhy += " [" + S->fileWhy + "]";
        const std::vector<ecal::Row> R = ecal::select(src, S->mkt, now);
        const ecal::ContractLine C = ecal::contractLine(S->mkt, S->sym, now);   // (1.1.0) the contract to trade + its roll day
        const ecal::ExpiryLine X = ecal::expiryLine(S->mkt, now);              // (1.1.0) today's option expiry (0DTE)
        const ecal::BestLine B = ecal::bestLine(S->times, now);                // (1.4.0) the best trading windows
        std::string placeWhy = "nothing to show";
        FONT fb; fb.id = HELVETICA; fb.size = 9; fb.style = BOLD;
        FONT fn; fn.id = HELVETICA; fn.size = 9; fn.style = PLAIN;
        const ecal::Layout L0 = ecal::layout(R, [this, &fb, &fn](const std::string& s, bool b) { setFont(b ? fb : fn); return (int)getTextWidth(s.c_str(), -1) + 1; }, C, X, B);
        if (L0.w > 0) {
            // (1.1.0, Rassul 2026-11-26 08:31 "move the calendar to the left of the price chart ... no black space on top of it and to
            // the left of it") docked in the price pane's top-left corner: no gap on top or on the left
            RCT pane; pane.getPaneRect(false);
            // (1.2.0, Rassul 2026-11-27 08:40 CT "move the calendar to the top center") centred over the candles (the pane's left edge to the
            // last bar - never over the empty space right of price), on the pane's top edge
            // (1.3.0, Rassul 2026-12-02 11:57 CT "move the calenar to the upper left without any black space to its left") back to the
            // top-left corner: the pane's left and top edges. Its rectangle goes on the banner board (LRA_ECR_) for the Cob box beside it.
            // (1.6.0, Rassul 2026-12-23 08:36 CT "move the calendar to the right so we will have more vertical space for the options profile and align the rs
            // box to be right next to the options profile giving the calendar more space on the right") right of the RS box: lsSweepCobZig posts the room
            // there (LRA_ECF_); no RS box on the chart = right of the Options Profile's column (LRA_OPC_), else the corner as before. An entry of any age
            // counts (its plugin clears it when it goes), so the box never jumps after a quiet minute
            auto post = [&](const char* pre) { ecal::Box4 q; std::string v; bb::Rect rc; if (bb::bbGet(bb::key(pre, S->sym, getSecondsPerBar(), S->chart), v) && !v.empty() && bb::decBanner(v, -1, rc)) { q.on = true; q.l = rc.l; q.t = rc.t; q.r = rc.r; q.b = rc.b; } return q; };
            ecal::Box4 pb; pb.on = true; pb.l = pane.left; pb.t = pane.top; pb.r = pane.right; pb.b = pane.bottom;
            ecal::Box4 fr = post("LRA_ECF_"), oc = post("LRA_OPC_");
            if (fr.on && (fr.l < pb.l || fr.r > pb.r + 2 || fr.t < pb.t - 2 || fr.b > pb.b)) fr.on = false;      // another pane size: not yet redrawn
            if (oc.on && (oc.l > pb.l + 40 || oc.r > pb.l + (pb.r - pb.l) / 2)) oc.on = false;
            const ecal::TextW tw = [this, &fb, &fn](const std::string& s, bool b) { setFont(b ? fb : fn); return (int)getTextWidth(s.c_str(), -1) + 1; };
            ecal::Layout Sm = ecal::compact(R, tw, C, X, B, fr.on ? fr.r - fr.l : pb.r - pb.l);
            if (fr.on && Sm.w <= 0) Sm = ecal::compact(R, tw, C, X, B, fr.r - (oc.on ? oc.r + 1 : pb.l));   // (review) too narrow beside the RS box: sized for the row under it
            const ecal::Place P = ecal::place(pb, fr, oc, L0.w, L0.h, Sm.w, Sm.h); const ecal::Layout& L = P.shortW ? Sm : L0; const int l = P.l, t = P.t;
            if (P.ok) {
                RCT bg; bg.set(ecC(l), ecC(t), ecC(l + L.w), ecC(t + L.h)); bg.draw(1, (COLOR)ecal::C_EDGE, (COLOR)ecal::C_BG, DRAW_OPAQUE, PAT_SOLID);
                for (const ecal::Rule& u : L.rules) { RCT r; r.set(ecC(l + u.x1), ecC(t + u.y), ecC(l + u.x2), ecC(t + u.y + 1)); r.draw(0, (COLOR)u.col, (COLOR)u.col, DRAW_OPAQUE, PAT_SOLID); }
                for (const ecal::Cell& c : L.cells) {
                    setFont(c.bold ? fb : fn); setTextColor((COLOR)c.col);
                    RCT r; r.set(ecC(l + c.x), ecC(t + c.y), ecC(l + c.x + c.w), ecC(t + c.y + c.h));
                    r.drawText(c.text.c_str(), false, c.right);
                }
                placeWhy = P.why + (P.shortW ? " (short) " : " ") + std::to_string(l) + "," + std::to_string(t) + " " + std::to_string(L.w) + "x" + std::to_string(L.h);
                try { bb::Rect rc; rc.l = l; rc.t = t; rc.r = l + L.w; rc.b = t + L.h; bb::bbSet(bb::key("LRA_ECR_", S->sym, getSecondsPerBar(), S->chart), bb::encBanner(ms, rc)); } catch (...) {}
            } else placeWhy = "pane too small";
        }
        if (placeWhy == "nothing to show" || placeWhy == "pane too small") { try { bb::bbSet(bb::key("LRA_ECR_", S->sym, getSecondsPerBar(), S->chart), std::string()); } catch (...) {} }
        status(*S, ms, ecal::statusText(S->mkt, srcWhy, R, placeWhy, C, X, S->sym, B, S->times.why) + "STATE_NEW," + std::to_string(hostSlotMade()) + "\n");
    } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    EventCal* p = new EventCal();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | OVERLAY | INSTRUMENT_SCALE | NO_UI);       // on the price pane, on the instrument's scale; no hovers, no settings
    p->setDescription("LRA Event Calendar v1.6.0 - at the top of the price pane, right of the RS box: the contract to trade and its roll day (red when the chart is on the old month), today's option expiry (0DTE, amber in the last hour), the best trading windows (white, bold inside one), then today's medium / high impact scheduled events of this chart's market (the 5 PM - 5 PM CT session, at most 3) (FOMC, CPI, NFP, GDP + PCE, retail sales, EIA crude for CL, EIA gas for NG, ECB for 6E, China PMI for HG, jobless claims, PPI, ISM, API ...), under a thin rule. High impact bold; amber within the hour; red for 30 min after the release, then removed. The nightly keeps the list and drops event types that do not move the market. No settings.");
    p->setVersion("1.6.0");   // = ecal::VERSION (gex-build reads this literal)
    return p;
}
