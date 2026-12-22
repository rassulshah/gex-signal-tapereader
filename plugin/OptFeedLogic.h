// OptFeedLogic.h -- THE OPTIONS FEED FROM INVESTOR/RT (SDK-free logic), run by lsOptionsProfile 2.4.0 on each market's chart.
// Rassul 2026-12-21 18:37 CT "now i need you to make the options in irt work so we dont have these issues with excel", 19:10 "how can you now
// work on getting options data directly into irt instead of through excel", 20:08-20:21 (the import test: Data -> Import Data -> Ticker
// Symbols with Instrument Defaults Future Option / COMEX / session 31 brought 10 gold weeklies in with live bid / ask / sizes / OI / volume),
// 20:49 the probe read them from a plugin (G4TZ6 P3630 bid 14.60 ask 15.70 OI 58 vol 5), 20:52 "yes" (build it, gold first).
// The options imported into IRT (one symbol per strike and side, Rithmic's own format "G4TZ6 P3640") are read every second and written as the
// SAME stream file the Excel reader wrote - lsFlexLevels\LRA-OptStream-<product>-<series>.csv (#LRA-OptStream / W / U / H / S / END) - so the
// Options Profile's read and the OptStream reader's sold / bought count (now reading these files, no Excel) work unchanged.
//   * which options: every symbol IRT knows (its .All Symbols list) of the form "<series> C<strike>" / "<series> P<strike>" whose series is a
//     weekly code of this market (ofl::seriesExpiry); the series = the one expiring next (still trading); its strikes, calls and puts paired
//   * the strike: the symbol's number / the market's divisor (HG "C491" = 4.91, CL "C8100" = 81.00, NG "C2950" = 2.95, 6E "C1075" = 1.075)
//   * the rows written: the HALF strikes each side of the one nearest the futures midpoint (as the Excel reader)
//   * a value IRT does not have (no trade yet, no quote) is written empty, never 0 (a 0 last would read as a print far outside the quotes)
// REVIEW-240 (independent review, 21:50 CT): B1 only this market's LIVE weekly series are kept from .All Symbols (expired and other markets'
// option symbols never fill the cap); S1 nothing is written until the futures has a bid and an ask, and a leg's volume only after the leg has
// had data for VOL_AFTER writes (a 0 before Rithmic's values arrive would read as the whole day's volume traded in one second); S3 only the
// written window is read every second; S6 a series with no data in the whole window for DEAD_MS is skipped when another imported series can take over (a holiday /
// unlisted weekly);
// S7 the chart says what to do in IRT words; S8 prices "%.7g" (no float noise: getProperty returns a float), sizes / volumes whole numbers.
#pragma once
#include "OptFlowLogic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace ofd {

static const char* const VERSION = "1.0.0";
static const int HALF = 60;                    // strikes kept each side of the money (the Excel reader's HALF)
static const size_t MAX_SYMBOLS = 50000;       // .All Symbols entries looked at, at most
static const size_t MAX_LEGS = 2000;           // option symbols of one market's live series kept, at most
static const int VOL_AFTER = 3;                // a leg's volume is written once the leg has had data in this many writes (REVIEW-240 S1)
static const long long DEAD_MS = 180000;       // a series whose whole window has had no data this long is skipped ... (REVIEW-240 S6; 3 min:
                                               // IRT may take a while to bring 484 new options in after a start)
static const long long DEAD_FOR_MS = 600000;   // ... for this long, then tried again

inline double nan() { return std::nan(""); }
inline bool fin(double x) { return std::isfinite(x); }

// the market's product code in the stream files ("EU" -> "6E"), its exchange, the strike divisor of Rithmic's option symbols
inline std::string prodOf(const std::string& mkt) { return ofl::streamProd(mkt); }
inline std::string exchOf(const std::string& prod) {
    if (prod == "GC" || prod == "HG") return "COMEX";
    if (prod == "CL" || prod == "NG") return "NYMEX";
    return "CME"; }
inline double divisorOf(const std::string& prod) {
    if (prod == "HG" || prod == "CL") return 100;
    if (prod == "NG" || prod == "6E") return 1000;
    return 1; }

// "G4TZ6 P3640" -> series "G4TZ6", 'P', strike 3640 (the number / the divisor); false = not an option symbol of that form
struct Sym { std::string series; char cp = 0; double k = 0; };
inline bool parseSym(const std::string& s, const std::string& prod, Sym& o) {
    o = Sym();
    if (s.size() < 7 || s.size() > 24) return false;
    const size_t sp = s.find(' '); if (sp == std::string::npos || sp < 4 || sp > 10 || s.find(' ', sp + 1) != std::string::npos) return false;
    for (size_t i = 0; i < sp; ++i) { const char c = s[i]; if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) return false; }
    const char cp = s[sp + 1]; if (cp != 'C' && cp != 'P') return false;
    const std::string n = s.substr(sp + 2); if (n.empty() || n.size() > 9) return false;
    long long v = 0; for (char c : n) { if (c < '0' || c > '9') return false; v = v * 10 + (c - '0'); }
    if (v <= 0) return false;
    o.series = s.substr(0, sp); o.cp = cp; o.k = (double)v / divisorOf(prod); return true; }

// (REVIEW-240 B1) the .All Symbols scan: only option symbols whose series is a weekly of THIS market still trading at nowKey and not
// marked dead are kept (each series code is looked up once); the counts say what else was there
struct Scan {
    std::map<std::string, long long> exp;   // series code -> its expiry (0 = not a weekly of this market)
    std::vector<std::string> live;          // the kept symbols
    long long page = 0; int optLike = 0, expired = 0, dead = 0; bool capped = false;
};
inline void scanAdd(const std::string& s, const std::string& prod, long long nowKey, int nowYear, const std::map<std::string, long long>& deadUntil,
                    long long nowMs, Scan& sc) {
    Sym o; if (!parseSym(s, prod, o)) return;
    ++sc.optLike;
    auto it = sc.exp.find(o.series);
    if (it == sc.exp.end()) it = sc.exp.emplace(o.series, ofl::seriesExpiry(o.series, prod, nowYear)).first;
    if (it->second <= 0) return;                                      // another market's option or not a weekly
    if (it->second <= nowKey) { ++sc.expired; return; }
    const auto d = deadUntil.find(o.series); if (d != deadUntil.end() && d->second > nowMs) { ++sc.dead; return; }
    if (sc.live.size() >= MAX_LEGS * 4) { sc.capped = true; return; }
    sc.live.push_back(s); }
inline std::string whyNone(const Scan& sc) {
    if (sc.dead) return "the imported series has no data (a holiday or not listed?) - waiting for the next one";
    if (sc.expired) return "every imported series has expired - import the next session's strikes";
    return "no option of this market imported into IRT"; }

// the series to read: among the series named in syms whose code is a weekly of this market, the one expiring next and still trading at
// nowKey (ctKey, Central); "" = none (whyOut says why)
struct Pick { std::string series; long long expiry = 0; int seriesSeen = 0, symbolsSeen = 0; std::string why; };
inline Pick pickSeries(const std::vector<std::string>& syms, const std::string& prod, long long nowKey, int nowYear) {
    Pick p; std::map<std::string, long long> ex; std::map<std::string, int> cnt;
    for (const std::string& s : syms) { Sym o; if (!parseSym(s, prod, o)) continue;
        if (!ex.count(o.series)) ex[o.series] = ofl::seriesExpiry(o.series, prod, nowYear);
        if (ex[o.series] <= 0) continue;
        ++cnt[o.series]; ++p.symbolsSeen; }
    for (const auto& kv : cnt) { const long long e = ex[kv.first]; ++p.seriesSeen;
        if (e <= nowKey) continue;   // expired
        if (p.series.empty() || e < p.expiry || (e == p.expiry && kv.second > cnt[p.series])) { p.series = kv.first; p.expiry = e; } }
    if (p.series.empty()) p.why = p.seriesSeen ? "every imported series has expired - import the next session's strikes" : "no option of this market imported into IRT";
    return p; }

// one option's values as IRT has them (NaN = IRT has nothing)
struct Leg { std::string sym; double bid = nan(), ask = nan(), bidq = nan(), askq = nan(), last = nan(), vol = nan(), settle = nan(); bool on = false;
    int seen = 0;   // writes in a row with data (REVIEW-240 S1: the volume is written from VOL_AFTER on)
    bool hasData() const { return (fin(bid) && bid > 0) || (fin(ask) && ask > 0) || (fin(last) && last > 0) || (fin(settle) && settle > 0); } };
struct Row { double k = 0; Leg c, p; };
// the strikes of the chosen series from the symbol list, calls and puts paired, low to high
inline std::vector<Row> rowsOf(const std::vector<std::string>& syms, const std::string& prod, const std::string& series) {
    std::map<long long, Row> M; const double d = divisorOf(prod);
    for (const std::string& s : syms) { Sym o; if (!parseSym(s, prod, o) || o.series != series) continue;
        const long long key = (long long)std::llround(o.k * d); Row& r = M[key]; r.k = o.k;
        Leg& L = o.cp == 'C' ? r.c : r.p; L.sym = s; L.on = true;
        if (M.size() > MAX_LEGS) break; }
    std::vector<Row> out; out.reserve(M.size()); for (auto& kv : M) out.push_back(kv.second); return out; }

// a price for the file: IRT's 0 / negative = nothing (empty); 7 significant digits (getProperty's float: 14.6 not 14.60000038, REVIEW-240 S8)
inline std::string num(double v, bool zeroOk = false) {
    if (!fin(v) || v < 0 || (!zeroOk && v == 0)) return std::string();
    char b[40]; std::snprintf(b, sizeof b, "%.7g", v); const std::string s = b; return s == "-0" ? std::string("0") : s; }
// a size / volume: a whole number (0 written only when zeroOk)
inline std::string numQ(double v, bool zeroOk = false) {
    if (!fin(v) || v < 0 || v > 9e15 || (!zeroOk && v < 0.5)) return std::string();
    char b[32]; std::snprintf(b, sizeof b, "%lld", (long long)std::llround(v)); return b; }
inline std::string fmtK(double k) { char b[40]; std::snprintf(b, sizeof b, "%.10g", k); return b; }
inline std::string safe(std::string s) { for (char& c : s) if (c == ' ' || c == ',' || c == '|' || c == '\\' || c == '/' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>') c = '_'; return s; }

// the futures line (U): the chart's contract
struct Fut { std::string und, exch, prod, uTime, mode = "Open"; double bid = nan(), ask = nan(), last = nan(), vol = nan(), settle = nan(); };
inline double futMid(const Fut& F) {
    if (fin(F.bid) && fin(F.ask) && F.bid > 0 && F.ask >= F.bid) return (F.bid + F.ask) / 2;
    return fin(F.last) && F.last > 0 ? F.last : nan(); }

// the rows written: the HALF strikes each side of the one nearest the futures midpoint (the middle strike when the futures has no price);
// false = no rows. The host reads IRT only for these (REVIEW-240 S3), streamText writes the same ones.
inline bool windowOf(const std::vector<Row>& rows, double mid, int& lo, int& hi) {
    lo = 0; hi = -1; const int n = (int)rows.size(); if (n <= 0) return false;
    int a = (n + 1) / 2 - 1;
    if (fin(mid)) { double best = 1e300; for (int i = 0; i < n; ++i) { const double d = std::fabs(rows[(size_t)i].k - mid); if (d < best) { best = d; a = i; } } }
    lo = std::max(0, a - HALF); hi = std::min(n - 1, a + HALF); return true; }
// the futures has a two-sided quote (REVIEW-240 S1: nothing is written before)
inline bool futReady(const Fut& F) { return fin(F.bid) && fin(F.ask) && F.bid > 0 && F.ask > 0 && F.ask >= F.bid; }
// (REVIEW-240 S6) no leg of the window has any data
inline bool windowEmpty(const std::vector<Row>& rows, int lo, int hi) {
    for (int i = std::max(0, lo); i <= hi && i < (int)rows.size(); ++i) { const Row& r = rows[(size_t)i];
        if ((r.c.on && r.c.hasData()) || (r.p.on && r.p.hasData())) return false; }
    return true; }

// the stream file text (the Excel reader's format, board_text): the window above; "" = nothing to write (no rows, or the futures has no
// two-sided quote yet); rowsOut = the rows written
inline std::string streamText(const std::string& wStamp, const std::string& tag, const Fut& F, const std::vector<Row>& rows, int* rowsOut = nullptr) {
    if (rowsOut) *rowsOut = 0;
    if (rows.empty() || !futReady(F)) return std::string();
    int lo = 0, hi = -1; if (!windowOf(rows, futMid(F), lo, hi)) return std::string();
    std::string o; o.reserve((size_t)(hi - lo + 1) * 140 + 512);
    o += std::string("#LRA-OptStream,IRT ") + VERSION + "\r\n";
    o += "W," + wStamp + "," + safe(tag) + "\r\n";
    o += "U," + safe(F.und) + "," + safe(F.exch) + "," + safe(F.prod) + "," + num(F.bid) + "," + num(F.ask) + "," + num(F.last) + "," + numQ(F.vol, true)
       + ",,," + F.uTime + "," + num(F.settle) + "," + safe(F.mode) + ",1\r\n";
    o += "H,strike,c_sym,c_bidq,c_bid,c_ask,c_askq,c_last,c_vol,c_settle,p_sym,p_bidq,p_bid,p_ask,p_askq,p_last,p_vol,p_settle\r\n";
    auto leg = [&](const Leg& L) {
        if (!L.on) return std::string(",,,,,,,");
        return safe(L.sym) + "," + numQ(L.bidq) + "," + num(L.bid) + "," + num(L.ask) + "," + numQ(L.askq) + "," + num(L.last) + ","
             + (L.seen >= VOL_AFTER ? numQ(L.vol, true) : std::string()) + "," + num(L.settle); };
    for (int i = lo; i <= hi; ++i) { const Row& r = rows[(size_t)i]; o += "S," + fmtK(r.k) + "," + leg(r.c) + "," + leg(r.p) + "\r\n"; }
    o += "END," + std::to_string(hi - lo + 1) + "\r\n";
    if (rowsOut) *rowsOut = hi - lo + 1;
    return o; }

// (REVIEW-240 S7) the chart's status in IRT words when the options come from IRT (irt = the stream file is IRT's; owner = this chart
// writes the market's feed; hasList = the reader writes an import list for this market); else the read's own text
inline std::string chartStatus(const std::string& st, bool irt, bool owner, bool hasList, bool hasSeries, const std::string& why, const std::string& prod) {
    if (!irt && !(owner && hasList)) return st;
    const bool expired = why.find("expired") != std::string::npos;
    if (st.compare(0, 9, "No stream") == 0) {
        if (!owner) return "No IRT feed - " + prod + " chart?";
        if (!hasSeries) return expired ? "Import next " + prod + " strikes" : "Import " + prod + " strikes";
        return "IRT feed starting"; }
    if (st.compare(0, 12, "OptStream of") == 0) return "IRT feed paused";
    if (st.compare(0, 13, "Sheet stopped") == 0) return "Futures quiet - no ticks";
    if (st.compare(0, 7, "Expired") == 0) return "Import next " + prod + " strikes";
    return st; }

// the stream file's name for a series
inline std::string fileName(const std::string& prod, const std::string& series) { return "LRA-OptStream-" + safe(prod) + "-" + safe(series) + ".csv"; }

} // namespace ofd
