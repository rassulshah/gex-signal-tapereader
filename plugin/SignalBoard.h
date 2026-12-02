#ifndef LS_SIGNALBOARD_H
#define LS_SIGNALBOARD_H
// SignalBoard.h 1.7.0 (1.7.0, 2026-12-02 Rassul 07:53 CT "coordinate all the badges so they dont conflict"): kind 'S' = lsSweepCobZig's ZigZag ratios
// and its Lvp / Pb / Rly badges AS DRAWN (same form as 'L' / 'Z' / 'K'); lsSweepCobZig keeps clear of L / Z / K and lsRevReadMarks of all four.
// was SignalBoard.h 1.6.0 (1.6.0, 2026-11-19 Rassul 10:51 CT "remember placement of other signals like cmx so you have to coordinate everything",
// 11:13 CT "ok"): kinds 'Z' = lsZzoComboMarks badges (SR / CB35 / CB99) and 'K' = lsCobSignal candle labels (Cob..., Lvp, Rev) AS DRAWN, the
// same form as 'L': bar, side +1 above / -1 below the candle, val = pixels from the candle's extreme to the label's OUTER edge, px = the
// label's width in pixels (0 = unknown). lsRevReadMarks keeps its tags off all three. tagEv / tagBox = the SDK-free conversion both ways.
// was SignalBoard.h 1.5.0 (1.5.0, 2026-10-28 overnight: the NODE LADDER channel LRA_SLD_ - lsBookFlow posts the per-price added / pulled / filled
// lots of its last closed candles (NodeLadder.h); lsDeltaProfile sums its node zone; fact kind 'Y' = the node defender read lsDeltaProfile
// decides from it, read for display by lsBookFlow's "At node" row)
// SignalBoard.h 1.4.0 (1.4.0, 2026-10-28: the STANDARD FACT form - sb::Fact {bar, lo, hi, side, val, kind, state, proven} - posted by every
// layer-1 / layer-2 producer under its own fact kind (FACT_KINDS below, one owner each, ChainSpec.h); readers take DECIDED facts (state 1) for
// anything final and LIVE facts (state 0) only for live display; facts are versioned by bar time, 60 s fresh, at most 200 per kind)
// SignalBoard.h 1.3.0 (1.3.0, 2026-10-27: kind 'L' = lsBigBidAsk BO letters as drawn: bar, side +1 above / -1 below the candle, val = pixels from
// the candle's extreme (high above / low below) to the letter's OUTER edge - lsLiquidityProfile stacks its Ex letter straight against it)
// SignalBoard.h 1.2.0 (1.2.0, 2026-10-21: kind 'O' = lsBidAskStats ORDER-BOOK ABSORPTION per decided candle, up to 160 events)
// SignalBoard.h 1.1.0 (1.0.0 2026-10-15, Rassul "how can you better ensure integration between the indicators and signals so they are aware
// of each other") - the per-chart SIGNAL board: each indicator posts its latest decided events for THIS chart (process environment,
// as BannerBoard / ColumnBoard), any other indicator reads them within a second. SDK-free.
// 1.1.0 (2026-10-18, audit B finding 1): kind 'A' carries flag 1 = FINAL / 2 = TENTATIVE; read() hands out only final A events
//   (existing callers such as lsLiquidityProfile keep working and no longer see a tentative A); readAll() returns every event.
//   kind 'A'  lsDeltaProfile   absorption A: bar, price, side (+1 support / -1 resistance), val = strength (x),
//                              flag 1 = FINAL (its swing pivot is confirmed; the record has its D line; it never changes again)
//                              flag 2 = TENTATIVE (close rule + pivot so far hold, pivot not confirmed: it may vanish / come back)
//                              flag 0 = written by lsDeltaProfile 2.16.0 or older (no flag): treated as final (finalA) for compatibility
//            readers that want only final A's: sb::read('A', ...) (filters) or sb::finalA(e) / sb::nearestFinal(...) on readAll() output
//   kind 'B'  lsBigBidAsk      big print: bar, price, side (-1 bid hit / +1 ask lifted), val = lots; flag bit 0 = absorption circle,
//                              bits 1-3 category (1 - 4), 4 at a level, 5 sweep, 6 pivot rule passed, 7 (1.15.0+) pivot CONFIRMED,
//                              8-14 Big Lot N (0 = category 4). Closed candles only, from the record - never from what is on screen.
//   kind 'F'  lsLiquidityProfile a big resting order FILLED: bar, price, side (-1 bid / +1 ask), val = lots traded
//   kind 'O'  lsBidAskStats    (1.2.0) order-book absorption at one resting price of a decided candle: bar, price, side = the RESTING
//                              side (-1 bids absorbed sellers / +1 offers absorbed buyers), val = lots traded there, flag = shown x 100 +
//                              refills (capped 99): traded >= 2x the most ever shown there AND >= 2 refills (OrderFlowFeed obAbsorbed)
// bar = the chart bar's stamp as Central wall-clock seconds (every plugin converts the same RTDATE the same way). Entries older than
// 60 s (the publisher stopped drawing / was removed) are ignored. At most 40 events per kind, newest kept.
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "BannerBoard.h"
namespace sb {
static const char* const VERSION = "1.6.0";
static const long long FRESH_MS = 60000; static const size_t CAP = 40;
struct Ev { long long bar = 0; double px = 0; int side = 0; double val = 0; int flag = 0; };
inline const char* prefix(char k) { return k == 'A' ? "LRA_SGA_" : k == 'B' ? "LRA_SGB_" : k == 'O' ? "LRA_SGO_" : k == 'L' ? "LRA_SGL_" : k == 'Z' ? "LRA_SGZ_" : k == 'K' ? "LRA_SGK_" : k == 'S' ? "LRA_SGS_" : "LRA_SGF_"; }   // (1.7.0) + S   // (1.6.0) + Z / K
// (1.6.0) a label drawn at pixel box (x0, y0)-(x1, y1) by candle bar (Central wall seconds) whose high / low sit at pixel yHigh / yLow ->
// the board event (side, val = extreme to outer edge, px = width). false = a degenerate box.
inline bool tagEv(long long bar, int yHigh, int yLow, int x0, int y0, int x1, int y1, Ev& e) {
    if (bar <= 0 || x1 <= x0 || y1 <= y0) return false;
    const int top = yHigh < yLow ? yHigh : yLow, bot = yHigh < yLow ? yLow : yHigh;
    e = Ev(); e.bar = bar; e.px = (double)(x1 - x0);
    if ((y0 + y1) / 2 <= (top + bot) / 2) { e.side = 1; e.val = (double)(top - y0); } else { e.side = -1; e.val = (double)(y1 - bot); }
    if (e.val < 1) e.val = 1;
    return true;
}
// (1.6.0) the reverse: the pixel box an event covers at a candle drawn at x with high / low at yHigh / yLow (from the extreme to the outer
// edge; half the width each side, at least 14 px when the width is unknown). l / t / r / b out.
inline void tagBox(const Ev& e, int x, int yHigh, int yLow, int& l, int& t, int& r, int& b) {
    const int top = yHigh < yLow ? yHigh : yLow, bot = yHigh < yLow ? yLow : yHigh;
    const int half = e.px > 0 && e.px < 400 ? (int)(e.px / 2) + 1 : 14;
    l = x - half; r = x + half;
    if (e.side > 0) { b = top; t = top - (int)e.val; } else { t = bot; b = bot + (int)e.val; }
}
static const size_t CAP_O = 160;   // (1.2.0) kind 'O' carries several prices per candle
inline size_t capOf(char k) { return k == 'O' ? CAP_O : CAP; }
inline int obFlag(long long shown, int refills) { if (shown < 0) shown = 0; if (shown > 20000000) shown = 20000000; return (int)(shown * 100 + (refills > 99 ? 99 : refills < 0 ? 0 : refills)); }
inline long long obShown(int flag) { return flag / 100; }
inline int obRefills(int flag) { return flag % 100; }
inline std::string enc(long long ms, const std::vector<Ev>& v, size_t cap = CAP)
{
    std::string o = std::to_string(ms) + "|"; const size_t from = v.size() > cap ? v.size() - cap : 0;
    for (size_t i = from; i < v.size(); ++i) { char b[96]; std::snprintf(b, sizeof(b), "%lld,%.10g,%d,%.6g,%d;", v[i].bar, v[i].px, v[i].side, v[i].val, v[i].flag); o += b; }
    return o;
}
inline bool dec(const std::string& s, long long nowMs, std::vector<Ev>& out, size_t cap = CAP)
{
    out.clear(); if (s.empty() || s.size() > 16000) return false;
    const size_t bar = s.find('|'); if (bar == std::string::npos) return false;
    long long ms = 0; if (!bb::num(s.substr(0, bar), ms)) return false;
    if (nowMs >= 0 && (nowMs < ms || nowMs - ms > FRESH_MS)) return false;
    size_t a = bar + 1;
    while (a < s.size() && out.size() < cap) {
        const size_t e = s.find(';', a); if (e == std::string::npos) break;
        Ev v; long long b2 = 0; double px = 0, val = 0; int side = 0, flag = 0;
        if (std::sscanf(s.substr(a, e - a).c_str(), "%lld,%lf,%d,%lf,%d", &b2, &px, &side, &val, &flag) == 5 && std::isfinite(px) && std::isfinite(val)) {
            v.bar = b2; v.px = px; v.side = side; v.val = val; v.flag = flag; out.push_back(v); }
        a = e + 1;
    }
    return true;
}
inline void publish(char k, const std::string& sym, long spb, const std::string& chart, long long ms, const std::vector<Ev>& v)
{ if (!sym.empty()) bb::bbSet(bb::key(prefix(k), sym, spb, chart), enc(ms, v, capOf(k))); }
// (1.1.0) an A event that is final: flag 1, or 0 (a pre-1.1.0 publisher that set no flag). flag 2 = tentative.
static const int A_FINAL = 1, A_TENT = 2;
inline bool finalA(const Ev& e) { return e.flag != A_TENT; }
// every event of a kind, tentative A's included (a reader that wants to show "A?" uses this and checks e.flag)
inline bool readAll(char k, const std::string& sym, long spb, const std::string& chart, long long nowMs, std::vector<Ev>& out)
{ std::string v; out.clear(); return !sym.empty() && bb::bbGet(bb::key(prefix(k), sym, spb, chart), v) && dec(v, nowMs, out, capOf(k)); }
// (1.1.0) the events a decision may use: for kind 'A' only FINAL ones (a tentative A can still vanish), other kinds unchanged
inline bool read(char k, const std::string& sym, long spb, const std::string& chart, long long nowMs, std::vector<Ev>& out)
{
    if (!readAll(k, sym, spb, chart, nowMs, out)) return false;
    if (k == 'A') { std::vector<Ev> f; for (size_t i = 0; i < out.size(); ++i) if (finalA(out[i])) f.push_back(out[i]); out.swap(f); }
    return true;
}
// the strongest event of a kind near (price, bar window): |px - p| <= tol, bar in [b0, b1], side match (0 = any); nullptr = none
inline const Ev* nearestEv(const std::vector<Ev>& v, double p, double tol, long long b0, long long b1, int side)
{
    const Ev* best = nullptr;
    for (size_t i = 0; i < v.size(); ++i) {
        if (std::fabs(v[i].px - p) > tol || v[i].bar < b0 || v[i].bar > b1 || (side != 0 && v[i].side != side)) continue;
        if (!best || v[i].val > best->val) best = &v[i];
    }
    return best;
}
// (1.1.0) as nearestEv, but a tentative A (flag 2) never counts - for readers that use readAll()
inline const Ev* nearestFinal(const std::vector<Ev>& v, double p, double tol, long long b0, long long b1, int side)
{
    const Ev* best = nullptr;
    for (size_t i = 0; i < v.size(); ++i) {
        if (!finalA(v[i]) || std::fabs(v[i].px - p) > tol || v[i].bar < b0 || v[i].bar > b1 || (side != 0 && v[i].side != side)) continue;
        if (!best || v[i].val > best->val) best = &v[i];
    }
    return best;
}

// ---- (1.4.0, 2026-10-28, Rassul 20:11-20:18 CT "all the indicators communicating ... the right architecture") THE STANDARD FACT -----
// One form for every fact on the chart. bar = the candle's Central wall-clock seconds (the bar the fact belongs to); lo / hi = the price
// zone (lo == hi for a single price); side +1 bullish / support / bid side, -1 bearish / resistance / offer side, 0 none; val = strength
// (a ratio, lots or odds x 100 - the kind says which); code = a small number the kind defines; state 0 = LIVE (may still change on the
// forming candle), 1 = DECIDED (closed candle, never changes again); proven 1 = proven, 2 = "?" (strong, not yet proven), 0 = record only.
// Kinds (one producer each - ChainSpec.h checks it):
//   'P' LMT F print       lsLiquidityProfile  val = lots of the biggest single resting order filled at lo, code = tier (1 S20, 2 S10, 3 S5)
//                                             + 8 iceberg + 16 still resting at the candle close
//   'Q' liquidity top 10  lsDealerProfile     val = resting lots at lo, code = rank 1-10, side +1 bids / -1 offers (live)
//   'V' level             lsDealerProfile     val = turn odds % (0 = none), code = level id (lvc), side +1 below price / -1 above,
//                                             code + 1000 = a MenthorQ gamma level
//   'N' delta node        lsDeltaProfile      val = ratio, lo / hi = the row, side +1 buying / -1 selling, code = rank 1-3
//   'R' READ code         lsDeltaProfile      code 1 = A (val = ratio), 2 = Ex (from lsLiquidityProfile, mirrored), side = winner
//   'C' candle trap lots  lsDeltaProfile      lo = sellers' lots traded BELOW the close, hi = buyers' lots traded ABOVE it (decided)
//   'D' defending         lsBookFlow          val = refill effort ratio, code 1 = refilling / 2 = pulling, side = defending side
//   'T' trapped           lsTrappedTraders    val = lots trapped vs normal (x), side +1 sellers trapped (bullish) / -1 buyers trapped
//   'K' combined read     lsDeltaProfile's combiner (layer 3)  val = turn odds %, lo = swing odds %, side = direction, code 1 = shown
//                                             (1.5.0) code 2 = the swing odds shown with "?"
//   'Y' node defender     lsDeltaProfile (1.5.0)  the defenders at a decided A node: lo / hi = the node rows (prices), side +1 bullish node
//       read                                  (bids defend) / -1 bearish (offers defend), val = the defenders' net x (added - pulled vs
//                                             that hour's normal), code = tier x 10 + read (tier 1 A, 2 A?, 3 A+; read 1 HOLDING,
//                                             2 PULLING, 0 no order book), proven 1 / 2 "?"
struct Fact { long long bar = 0; double lo = 0, hi = 0; int side = 0; double val = 0; int code = 0, state = 0, proven = 0; };
static const size_t FACT_CAP = 200;
inline std::string factKey(char kind, const std::string& sym, long spb, const std::string& chart)
{ return bb::key((std::string("LRA_SF") + kind + "_").c_str(), sym, spb, chart); }
inline std::string encF(long long ms, const std::vector<Fact>& v)
{
    std::string o = std::to_string(ms) + "|"; const size_t from = v.size() > FACT_CAP ? v.size() - FACT_CAP : 0;
    for (size_t i = from; i < v.size(); ++i) { char b[160]; std::snprintf(b, sizeof(b), "%lld,%.10g,%.10g,%d,%.6g,%d,%d,%d;", v[i].bar, v[i].lo, v[i].hi, v[i].side, v[i].val, v[i].code, v[i].state, v[i].proven); o += b; }
    return o;
}
inline bool decF(const std::string& s, long long nowMs, std::vector<Fact>& out)
{
    out.clear(); if (s.empty() || s.size() > 64000) return false;
    const size_t bar = s.find('|'); if (bar == std::string::npos) return false;
    long long ms = 0; if (!bb::num(s.substr(0, bar), ms)) return false;
    if (nowMs >= 0 && (nowMs < ms || nowMs - ms > FRESH_MS)) return false;
    size_t a = bar + 1;
    while (a < s.size() && out.size() < FACT_CAP) {
        const size_t e = s.find(';', a); if (e == std::string::npos) break;
        Fact f; long long b2 = 0; double lo = 0, hi = 0, val = 0; int side = 0, code = 0, st = 0, pr = 0;
        if (std::sscanf(s.substr(a, e - a).c_str(), "%lld,%lf,%lf,%d,%lf,%d,%d,%d", &b2, &lo, &hi, &side, &val, &code, &st, &pr) == 8 && std::isfinite(lo) && std::isfinite(hi) && std::isfinite(val)) {
            f.bar = b2; f.lo = lo; f.hi = hi; f.side = side; f.val = val; f.code = code; f.state = st; f.proven = pr; out.push_back(f); }
        a = e + 1;
    }
    return true;
}
inline void postFacts(char kind, const std::string& sym, long spb, const std::string& chart, long long ms, const std::vector<Fact>& v)
{ if (!sym.empty()) bb::bbSet(factKey(kind, sym, spb, chart), encF(ms, v)); }
// decidedOnly: drop LIVE facts (a decision / record uses decided facts only); a missing or stale producer = false and an empty list
inline bool readFacts(char kind, const std::string& sym, long spb, const std::string& chart, long long nowMs, std::vector<Fact>& out, bool decidedOnly)
{
    std::string v; out.clear();
    if (sym.empty() || !bb::bbGet(factKey(kind, sym, spb, chart), v) || !decF(v, nowMs, out)) return false;
    if (decidedOnly) { std::vector<Fact> d; for (size_t i = 0; i < out.size(); ++i) if (out[i].state == 1) d.push_back(out[i]); out.swap(d); }
    return true;
}
// ---- (1.5.0) the NODE LADDER channel: one string per chart, lsBookFlow the only producer (NodeLadder.h encode / decode) ---------------
inline std::string ladderKey(const std::string& sym, long spb, const std::string& chart) { return bb::key("LRA_SLD_", sym, spb, chart); }
inline void postLadder(const std::string& sym, long spb, const std::string& chart, const std::string& encoded)
{ if (!sym.empty() && encoded.size() <= 30000) bb::bbSet(ladderKey(sym, spb, chart), encoded); }
inline bool readLadder(const std::string& sym, long spb, const std::string& chart, std::string& out)
{ out.clear(); return !sym.empty() && bb::bbGet(ladderKey(sym, spb, chart), out); }
}  // namespace sb
#endif
