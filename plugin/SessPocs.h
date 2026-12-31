// SessPocs.h 1.0.2 (2026-12-30: a touch counts in swept(); 1.0.1 2026-12-29) - the prior session's POC and LPoc for the 3-minute chart: their lines, their badges in the Levels panel (lsLimitProfile 3.5.0) and as levels of a Buy / Sell (Price Wave 2.58.0).
// Rassul 2026-12-29 CT, 15:47 "add a line for the piror session and ensure it is in the levels also .  for example , the day session went to London poc and then reversed", 15:48 "also add the LPoc for the
// prior session" (mockup prior_session_poc_mockup.html).
// THE SOURCE is the session chart's own file (LRA-SessLines-<MKT>.csv, LiqLines.h), so both charts show the same prices: a V line = a finished session's POC, a P line = its LPoc.
//   which one   the session that finished last: London's during the day session, Asia's during London, the Day's from its close to the end of Asia
//   the POC     stands from that session's close until the next session ends, also after price came to it (Dec 29: four times between 8:33 and 9:00 AM, then -40 points)
//   the LPoc    are resting orders: it goes when they are taken or pulled
//   no longer   than the session after it can last (1.0.1, until()): a market that was not recorded for days (NQ 2026-12-29: its last session with orders was Dec 24) showed that old Day POC as the prior session's
//   names       APoc ALPoc / LnPoc LnLPoc / DyPoc DyLPoc ("DPoc" is the prior full session's in the Levels panel)
// SDK-free; tests_lqz/t_sesspocs.cpp. Times: Central seconds (days x 86400 + second of day), a candle's time is its END.
#pragma once
#include "LiqLines.h"

namespace spc {

static const char* const VERSION = "1.0.2";   // was "1.0.1"
static const long long LATE_S = 900, NOW_S = 180;
struct Pk { std::string nm; double px = 0; long long lots = 0, t0 = 0, t1 = 0; bool poc = false, on = false, taken = false; };   // t0 / t1: from / to (0 = still running); on = the last finished session's, standing now; taken: the LPoc's orders were traded

inline bool isName(const std::string& n) { return n == "APoc" || n == "ALPoc" || n == "LnPoc" || n == "LnLPoc" || n == "DyPoc" || n == "DyLPoc"; }
inline bool isL(const std::string& n) { return n.size() > 4 && n.compare(n.size() - 4, 4, "LPoc") == 0; }
inline unsigned colorOf(const std::string& n) { return isL(n) ? lln::C_LINE : lln::C_VPOC; }
// the session that closed at t (the bridge's poc_name): Asia ends at 2:00 AM, London at the market's day session (7:10 - 8:30 AM), the Day in the afternoon (a holiday's from about noon on)
inline const char* prefix(long long t) { const double h = (double)(((t % 86400) + 86400) % 86400) / 3600.0; return h >= 0.5 && h <= 4 ? "A" : h > 4 && h < 10 ? "Ln" : "Dy"; }

// a day without any trading: Dec 25, Jan 1, Good Friday (d = days since 1970-01-01)
inline bool shut(long long d) {
    long long z = d + 719468; const long long era = (z >= 0 ? z : z - 146096) / 146097; const long long doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    const int dd = (int)(doy - (153 * mp + 2) / 5 + 1), m = (int)(mp < 10 ? mp + 3 : mp - 9); const long long y = yoe + era * 400 + (m <= 2 ? 1 : 0);
    if ((m == 12 && dd == 25) || (m == 1 && dd == 1)) return true;
    if (m != 3 && m != 4) return false;
    const long long a = y % 19, b = y / 100, c = y % 100, e = (19 * a + b - b / 4 - (b - (b + 8) / 25 + 1) / 3 + 15) % 30, l = (32 + 2 * (b % 4) + 2 * (c / 4) - e - c % 4) % 7, q = (a + 11 * e + 22 * l) / 451, em = (e + l - 7 * q + 114) / 31, ed = (e + l - 7 * q + 114) % 31 + 1;   // Easter Sunday
    const long long off = (em == 4 ? 31 : 0) + ed - ((m == 4 ? 31 : 0) + dd); return off == 2; }   // two days before it
// (1.0.1) the latest a session's POC that closed at t can stand, with room for a late file: Asia's to 10:00 AM, London's to 4:00 PM, the Day's to 4:00 AM of the next trading day
inline long long until(long long t) {
    const char* p = prefix(t); const long long s = lln::dayStart(t), mid = s + 25200; if (p[0] == 'A') return mid + 36000; if (p[0] == 'L') return mid + 57600;
    long long n = lln::dayStart(s + 86401); for (int k = 0; k < 3 && shut((n + 25200) / 86400); ++k) n = lln::dayStart(n + 86401); return n + 39600; }

// every finished session's POC and LPoc of the file, oldest first
inline std::vector<Pk> all(const lln::File& f) {
    std::vector<Pk> o; if (!f.ok) return o; std::vector<const lln::Line*> V; for (const lln::Line& q : f.L) if (q.role == 'V') V.push_back(&q);
    std::sort(V.begin(), V.end(), [](const lln::Line* a, const lln::Line* b) { return a->t0 < b->t0; });
    const auto next = [&](long long t) { for (const lln::Line* v : V) if (v->t0 > t) return v->t0; return 0LL; };   // the close of the session after it
    const auto stop = [&](long long t) { const long long n = next(t), u = until(t); return (n ? n > u : f.to > u) ? u : n; };   // (1.0.1) or as late as it can be
    for (const lln::Line* v : V) { Pk p; p.nm = std::string(prefix(v->t0)) + "Poc"; p.px = v->px; p.lots = v->lots; p.t0 = v->t0; p.t1 = stop(v->t0); p.poc = true; p.on = p.t1 == 0; o.push_back(p); }
    for (const lln::Line& q : f.L) if (q.role == 'P') { long long c = 0; for (const lln::Line* v : V) if (v->t0 <= q.t0) c = v->t0;   // its session's close; a line that goes on after a pull starts later
        const long long e = stop(c ? c : q.t0); Pk p; p.nm = std::string(prefix(c ? c : q.t0)) + "LPoc"; p.px = q.px; p.lots = q.lots; p.t0 = q.t0; p.t1 = q.t1; p.taken = q.end == 1;
        if (!e && c && q.end == 0 && q.t1 >= f.to - NOW_S) { p.t1 = 0; p.on = true; } if (e && p.t1 > e) p.t1 = e; if (p.t1 && p.t1 <= p.t0) continue; o.push_back(p); }
    std::stable_sort(o.begin(), o.end(), [](const Pk& a, const Pk& b) { return a.t0 < b.t0; });
    return o; }
// why the ones that stand now are not used ("" = they are): another contract, the orders over 15 minutes behind the clock; a closed market's file holds until the next session has run 15 minutes
inline std::string whyNot(const lln::File& f, const std::string& sym, long long nowCt) {
    if (!f.ok) return f.why;
    if (!lln::sameContract(sym, f.sym)) return "for " + f.sym;
    if (nowCt <= 0) return "no clock";
    if (f.state == "closed") { const long long s = lln::dayStart(nowCt); return s > f.day && nowCt - s > LATE_S ? std::string("of an earlier session") : std::string(); }
    return nowCt - f.to > LATE_S ? "the orders stopped " + std::to_string((nowCt - f.to) / 60) + " min ago" : std::string(); }
// the ones standing now: at most a POC and an LPoc (the newest)
inline std::vector<Pk> now(const std::vector<Pk>& A) { std::vector<Pk> o; for (int k = 0; k < 2; ++k) for (size_t i = A.size(); i-- > 0;) if (A[i].on && A[i].poc == (k == 0)) { o.push_back(A[i]); break; } return o; }
// a Buy (d +1) / Sell (-1) whose swing (candles with an END in (ta, tb]) touched one of them or went past it - its low at / under it, its high at / over it ((1.0.2) Rassul 2026-12-30 21:13 CT "allow touch to count"; was: at least a tick past it) - and closed back: the furthest one's name and price.
// The candle must have run while the line stood; an LPoc in the very candle that took it counts
template <class X> inline std::string swept(const std::vector<Pk>& A, int d, double tick, double close, long long per, X each, double& px) {
    std::string nm; px = 0; for (const Pk& p : A) { if (!((close - p.px) * d > 0.5 * tick)) continue;   // a tick or more back: exactly on it is not
         bool hit = false;
        each([&](long long t, double lo, double hi) { if (t > p.t0 && (p.t1 == 0 || t <= p.t1 || (p.taken && t - per < p.t1)) && ((d > 0 ? lo : hi) - p.px) * d <= 0.5 * tick) hit = true; });
        if (hit && (nm.empty() || (p.px - px) * d < -1e-9)) { nm = p.nm; px = p.px; } }
    return nm; }

} // namespace spc
