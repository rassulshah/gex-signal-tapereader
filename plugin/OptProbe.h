// OptProbe.h -- the OPTIONS PROBE (SDK-free logic), run by lsHodLod 2.70.0 on the gold chart.
// Rassul 2026-12-20 16:34 CT "is there a plugin you can create for linnsoft that gets the data for the options using rightmic data ?",
// 17:05 "ok lets do the probe". Question: does Investor/RT, through his Rithmic feed, load COMEX gold option symbols - quotes, open
// interest and 1-minute bars split into volume traded at the ask (buyers) and at the bid (sellers)? Nobody knows the symbol format IRT
// wants for Rithmic options (Linnsoft's Rithmic guide lists futures only), so the probe tries the likely CME formats for ONE put strike
// near price and writes what IRT returned for each to lsFlexLevels\HodLod\OptProbe-GC.txt. Nothing is drawn; nothing else changes.
//   * candidates: the session's same-day weekly (Mon G<n>M, Tue G<n>T, Wed G<n>W, Thu G<n>R, Fri OG<n>; n = the weekday's number in
//     the month) and the monthly OG, each with two month codes, the strike as dollars or x10, with and without the space - 16 symbols
//   * runs ONLY outside his trading hours (never Mon-Fri 08:15 - 15:15 CT): an unknown symbol might make IRT show a message
//   * at most RUNS_MAX runs per IRT session, the first FIRST_DELAY_S after the chart loads, then every EVERY_S
//   * crash guard: "RUNNING" is written to OptProbe-GC.guard before the IRT calls and "DONE" after; a RUNNING found at the next start
//     (IRT stopped during a probe) turns the probe off for good (the status file says so)
#pragma once
#include <string>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>

namespace opb {

static const char* const VERSION = "1.2.0";   // (1.2.0 = lsHodLod 2.70.1, Rassul 2026-12-20 18:08 CT "you need to look it up ..first check online") RITHMIC'S OWN FORMAT: runs 1-2 of 1.1.0 found none of the CME-style names (no exchange); Rithmic writes an option as "<root><month><year> <C|P><strike>.<EXCHANGE>" (Sierra Chart support board: "6BU3 P1510.CME", Sierra uses "-CME", the number of spaces varies) and Linnsoft: "the exchange name ... must exactly match Rithmic's" - so 27 names: 3 roots x 1 / 2 / 3 spaces x no suffix / ".COMEX" / "-COMEX"
// was static const char* const VERSION = "1.1.0";   // (1.1.0 = lsHodLod 2.70.0, Rassul 17:34 "come up with a way to check different option strikes") + the strike ladder
// was static const char* const VERSION = "1.0.0";   // (1.0.0 = lsHodLod 2.70.0, Rassul 2026-12-20 17:05 CT "ok lets do the probe")
static const int RUNS_MAX = 6;
static const long long FIRST_DELAY_S = 60;
static const long long EVERY_S = 300;
static const int BLOCK_FROM = 8 * 60 + 15, BLOCK_TO = 15 * 60 + 15;   // Mon-Fri CT minutes: never probe in his trading hours
static const int SECTYPE_FUTOPT = 5;   // irtsdk.h SECTYPE_FutureOpt

inline char monthCode(int m) { static const char C[] = "FGHJKMNQUVXZ"; return (m >= 1 && m <= 12) ? C[m - 1] : '?'; }
inline int monthOf(char c) { static const char C[] = "FGHJKMNQUVXZ"; for (int i = 0; i < 12; i++) if (C[i] == c) return i + 1; return 0; }

// civil date from days since 1970-01-01 (Howard Hinnant's algorithm)
inline void civil(long long z, int& y, int& m, int& d) {
    z += 719468; const long long era = (z >= 0 ? z : z - 146096) / 146097; const unsigned doe = (unsigned)(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; const long long yy = (long long)yoe + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100); const unsigned mp = (5 * doy + 2) / 153;
    d = (int)(doy - (153 * mp + 2) / 5 + 1); m = (int)(mp < 10 ? mp + 3 : mp - 9); y = (int)(yy + (m <= 2));
}
inline long long floorDiv(long long a, long long b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
inline int weekday(long long day) { return (int)(((day % 7) + 7 + 4) % 7); }   // 0 = Sunday (1970-01-01 = Thursday)

// the trading session's date for a CT wall-clock time (seconds): from 5:00 PM it is the next day; Saturday / Sunday -> Monday
struct Sess { long long day = 0; int y = 0, m = 0, d = 0, wd = 0, nth = 0; };
inline Sess sessionOf(long long ct) {
    Sess s; long long day = floorDiv(ct, 86400); const long long sec = ct - day * 86400;
    if (sec >= 17 * 3600) day++;
    int wd = weekday(day); if (wd == 6) { day += 2; wd = 1; } else if (wd == 0) { day += 1; wd = 1; }
    s.day = day; s.wd = wd; civil(day, s.y, s.m, s.d); s.nth = (s.d - 1) / 7 + 1; return s;
}
// may the probe run now? never Mon-Fri 08:15 - 15:15 CT (his trading hours)
inline bool allowed(long long ct) {
    const long long day = floorDiv(ct, 86400); const int wd = weekday(day), mn = (int)((ct - day * 86400) / 60);
    return !(wd >= 1 && wd <= 5 && mn >= BLOCK_FROM && mn < BLOCK_TO);
}
// the weekly root for a weekday and its number in the month
inline std::string weeklyRoot(int wd, int nth) {
    char b[8];
    switch (wd) { case 1: std::snprintf(b, sizeof b, "G%dM", nth); break; case 2: std::snprintf(b, sizeof b, "G%dT", nth); break;
        case 3: std::snprintf(b, sizeof b, "G%dW", nth); break; case 4: std::snprintf(b, sizeof b, "G%dR", nth); break;
        case 5: std::snprintf(b, sizeof b, "OG%d", nth); break; default: return ""; }
    return b;
}
// the chart's futures symbol "GCG7" -> month 2, year digit 7 (false when it is not GC<month><digit>)
inline bool parseFut(const std::string& s, int& mon, int& ydig) {
    if (s.size() < 4 || s.compare(0, 2, "GC") != 0) return false;
    mon = monthOf(s[2]); if (!mon || s[3] < '0' || s[3] > '9') return false; ydig = s[3] - '0'; return true;
}

struct Cand { std::string sym, why; };
// the candidate symbols for ONE put strike (the strike at / below price on a $10 grid)
inline std::vector<Cand> candidates(const std::string& chartSym, long long ct, double px, int& strikeOut) {
    std::vector<Cand> v; strikeOut = 0; int fm = 0, fy = 0;
    if (!parseFut(chartSym, fm, fy) || !std::isfinite(px) || px <= 0) return v;
    const int k = (int)std::floor(px / 10.0) * 10; strikeOut = k;
    const Sess s = sessionOf(ct);
    struct Base { std::string b, why; };
    std::vector<Base> B;
    const std::string wr = weeklyRoot(s.wd, s.nth);
    const std::string futMY = std::string(1, monthCode(fm)) + (char)('0' + fy);
    const std::string expMY = std::string(1, monthCode(s.m)) + (char)('0' + s.y % 10);
    const int pm = fm == 1 ? 12 : fm - 1; const int py = fm == 1 ? (fy + 9) % 10 : fy;
    const std::string prevMY = std::string(1, monthCode(pm)) + (char)('0' + py);
    if (!wr.empty()) { B.push_back({ wr + expMY, "same-day weekly, expiry month" }); if (futMY != expMY) B.push_back({ wr + futMY, "same-day weekly, futures month" }); }
    B.push_back({ "OG" + prevMY, "monthly, option month" }); if (prevMY != futMY) B.push_back({ "OG" + futMY, "monthly, futures month" });
    // (1.2.0) Rithmic's own spelling: the strike in dollars (no decimals), 1 / 2 / 3 spaces, the exchange as ".COMEX", "-COMEX" or none
    // (1.1.0 tried 1 / 0 spaces and the strike x10 without an exchange: none found on 2026-12-20 18:01 / 18:06)
    std::vector<Base> B2; if (!wr.empty()) B2.push_back({ wr + expMY, "same-day weekly" });
    B2.push_back({ "OG" + prevMY, "monthly, option month" }); if (prevMY != futMY) B2.push_back({ "OG" + futMY, "monthly, futures month" });
    static const char* const SUF[3] = { "", ".COMEX", "-COMEX" };
    for (const Base& b : B2) for (int sp = 1; sp <= 3; ++sp) for (int x = 0; x < 3; ++x) {
        Cand c; c.sym = b.b + std::string((size_t)sp, ' ') + "P" + std::to_string(k) + SUF[x];
        c.why = b.why + ", " + std::to_string(sp) + (sp == 1 ? " space" : " spaces") + (x == 0 ? ", no exchange" : x == 1 ? ", .COMEX" : ", -COMEX");
        if (std::none_of(v.begin(), v.end(), [&](const Cand& q) { return q.sym == c.sym; })) v.push_back(c);
    }
    (void)B;
    return v;
}

// (1.1.0, Rassul 17:34 "it seems like irt supports options but you need to come up with a way to check different option strikes")
// THE STRIKE LADDER: once one symbol is found, the same format with other strikes - the puts 20 and 10 below / 10 and 20 above, and the
// call at the same strike. Finding these proves any strike can be built by changing the number (no lookup needed).
inline std::vector<Cand> ladder(const std::string& found, int k) {
    std::vector<Cand> v; if (k <= 0) return v;
    // (1.2.0) the strike = the digits after the LAST P / C that is followed by a digit (".COMEX" has a C); the rest is the exchange suffix
    size_t p = std::string::npos; for (size_t i = 0; i + 1 < found.size(); ++i) if ((found[i] == 'P' || found[i] == 'C') && found[i + 1] >= '0' && found[i + 1] <= '9') p = i;
    if (p == std::string::npos) return v;
    size_t q = p + 1; while (q < found.size() && found[q] >= '0' && found[q] <= '9') ++q;
    const std::string num = found.substr(p + 1, q - p - 1), tail = found.substr(q);
    const long kk = std::strtol(num.c_str(), nullptr, 10); const int scale = kk == (long)k * 10 ? 10 : (kk == k ? 1 : 0); if (!scale) return v;
    const std::string head = found.substr(0, p);
    const int off[4] = { -20, -10, 10, 20 };
    for (int o : off) { Cand c; c.sym = head + "P" + std::to_string((k + o) * scale) + tail; c.why = "ladder: put " + std::to_string(k + o); v.push_back(c); }
    Cand c; c.sym = head + "C" + std::to_string(k * scale) + tail; c.why = "ladder: call " + std::to_string(k); v.push_back(c);
    return v;
}

// what IRT returned for one symbol
struct Res { std::string sym, why; long sectype = -1; double last = NAN, bid = NAN, ask = NAN, oi = NAN, vol = NAN; long long quoteT = 0, expD = 0;
             long bars = -1; long long buyV = 0, sellV = 0; bool barsTried = false; std::string err; };
inline bool fin(double x) { return std::isfinite(x); }
// found = IRT knows it as a futures option, or it has a live price
inline bool found(const Res& r) { return r.sectype == SECTYPE_FUTOPT || (fin(r.last) && r.last > 0) || (fin(r.bid) && r.bid > 0) || (fin(r.ask) && r.ask > 0); }
inline std::string num(double x, int dec = 2) { if (!fin(x)) return "nan"; char b[40]; std::snprintf(b, sizeof b, "%.*f", dec, x); return b; }
inline std::string line(const Res& r) {
    std::string s = std::string(found(r) ? "FOUND" : "none ") + " | " + r.sym + " | type " + std::to_string(r.sectype) + " | last " + num(r.last) + " bid " + num(r.bid) + " ask " + num(r.ask)
        + " | OI " + num(r.oi, 0) + " vol " + num(r.vol, 0) + " | quote time " + std::to_string(r.quoteT) + " | expiry " + std::to_string(r.expD);
    if (r.barsTried) s += " | 1-min bars " + std::to_string(r.bars) + ", at the ask (buyers) " + std::to_string(r.buyV) + ", at the bid (sellers) " + std::to_string(r.sellV);
    if (!r.err.empty()) s += " | " + r.err;
    return s + " | " + r.why;
}
// the status file
inline std::string text(const std::string& state, long long ct, const std::string& chartSym, double px, int strike, int run, const std::string& src, const std::vector<Res>& R) {
    int y, m, d; civil(floorDiv(ct, 86400), y, m, d); const long long sec = ((ct % 86400) + 86400) % 86400; char tb[64];
    std::snprintf(tb, sizeof tb, "%04d-%02d-%02d %02d:%02d:%02d CT", y, m, d, (int)(sec / 3600), (int)(sec % 3600 / 60), (int)(sec % 60));
    int nf = 0; for (const Res& r : R) if (found(r)) nf++;
    std::string s = std::string("OPTPROBE,") + VERSION + "\nSTATE," + state + "\nWHEN," + tb + "\nRUN," + std::to_string(run) + " of " + std::to_string(RUNS_MAX)
        + "\nCHART," + chartSym + " last " + num(px) + " strike " + std::to_string(strike) + " (puts)\nDATA_SOURCE," + src
        + "\nFOUND," + std::to_string(nf) + " of " + std::to_string((int)R.size()) + "\n";
    for (const Res& r : R) s += "SYM," + line(r) + "\n";
    return s;
}

}  // namespace opb
