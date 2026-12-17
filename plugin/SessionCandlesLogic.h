#ifndef LS_SESSIONCANDLESLOGIC_H
#define LS_SESSIONCANDLESLOGIC_H
// SessionCandlesLogic.h  --  lsSessionCandles / lsCobLevels 1.0.0 (2026-12-16), SDK-free (unit-tested on Linux)
//
// Rassul 2026-12-16 17:09-17:26 CT "is there such a thing as a session chart, which draws different candles by session , for example , london
// session , asia session , overnight session, day session etc.", "can something like this type of chart be created in irt ?", "show me a mockup";
// 18:13 "get rid of the grid on the session chart"; 18:14 "add label in candle like A for Asia and L for London session"; 18:17 "we will use a
// different approach like AH>LH or LL< AL , plaicing this text above and below candles indcating a penetration of a prior session"; 18:23 "if
// there are 2 highs or lows put on a second line"; 18:24 "on the second line you dont hav eto repeat , just put the second level below the first
// level that was swept"; 18:25 "if a high or low hasn't been taken yet , put Stops"; 18:29 "PLL , becasue we dont track that" (from the prior
// day only PDH / PDL); 18:31 "why did you mention PDL ? wasn't it already taken ?" (a level an earlier session took is not named again);
// 18:35 "put ON in the middle of the candle", "in white"; 18:37 "create a read that is simple first by indicating which levels still have stops
// upto the prior day"; 18:38 "how put this on the center top of the chart"; 18:53 "i'll go with your recommendation" (no ON candle by default);
// 18:56 "remove the onh onl letters"; 18:56 "put the date under the Day"; 18:57 "keep the read simple to only indicate the level(s) to look for ,
// for a cob"; 20:15 "go", 20:24 "i already said go" (mockup session-candles v16: candles in their own pane, the read at the top centre).
//
// SESSIONS (bar END times, Central clock; one trading day = 5:00 PM to 4:00 PM):
//   Asia   = candles ending after 5:00 PM and up to 2:00 AM
//   London = candles ending after 2:00 AM and up to the market's RTH open
//   Day    = candles ending after the RTH open and up to the RTH close (ES / NQ 8:30 - 3:00, CL / NG 8:00 - 1:30, GC 7:20 - 12:30,
//            HG 7:10 - 12:30, 6E 7:20 - 2:00); the candles after the close (to 4:00 PM) belong to no session
// PENETRATIONS: a session whose high went a tick past an earlier session's high: "DH>LH" above it (lows: "DL<LL" below it), looking back one full
// day (the 3 sessions before it); from the prior day only its Day session counts, named PDH / PDL; a high an earlier session between them already
// took is not named again (its stops are gone); at most 2, nearest first - the second on the line under the first, without the prefix.
// STOPS: a session's high / low that no later session has traded a tick past yet.
// COB LEVELS (the read): the nearest level that still has its stops above and below the last price - the prior day's PDH / PDL and today's
// finished sessions' highs / lows (AH AL LH LL DH DL); a level counts as taken once any candle after its session traded a tick past it.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace ssn {
static const char* const VERSION = "1.1.0";   // 1.1.0 (Rassul 2026-12-16 21:41-21:47 CT "arent you going to indicate the liquidity around those levels", "when yo umention the liqudition , describe its amount , so i know if its alot or a little", "the read has too many lines.. keep it simple , above below", "ok.. build", "are you giving .2 ADR allowance for liquidity so it is not exactly at the level"): the Above / Below lines end with the big orders resting within 0.2 ADR of the level and how much that is (Light / Moderate / Heavy / Very Heavy)
// was VERSION = "1.0.0";

static const unsigned C_UP = 0x0022C55E, C_DN = 0x00EF4444, C_STOPS = 0x00F59E0B, C_TEXT = 0x00E5E7EB, C_MUT = 0x009CA3AF, C_BACK = 0x0005070A, C_EDGE = 0x004B5563, C_WHITE = 0x00FFFFFF;   // IRT COLOR 0x00RRGGBB (as Price Wave): green, red, amber Stops, text, grey, the dark backing, the box edge
enum Kind { ASIA = 0, LONDON = 1, DAY = 2 };
struct Bar { long long t = 0; double o = 0, h = 0, l = 0, c = 0; };   // t = the candle's END, Central clock as epoch seconds
struct Rth { int open = 510, close = 900; };                            // minutes after midnight

// the RTH hours per market (the root symbol: ES, QCL, CL, GC, QGC, EU, 6E, ...)
inline Rth rthOf(const std::string& root) {
    std::string m; for (char c : root) if (c >= 'A' && c <= 'Z') m += c; else if (c >= 'a' && c <= 'z') m += (char)(c - 32); else if (c >= '0' && c <= '9') m += c;
    if (m == "QM") m = "CL"; else if (m == "QO") m = "GC";   // (review L3) E-mini crude / gold keep their market's hours
    if (m.size() > 1 && m[0] == 'Q' && (m == "QCL" || m == "QGC" || m == "QHG" || m == "QNG")) m = m.substr(1);
    Rth r;
    if (m == "CL" || m == "MCL" || m == "NG") { r.open = 480; r.close = 810; }
    else if (m == "GC" || m == "MGC" || m == "SI" || m == "O") { r.open = 440; r.close = 750; }
    else if (m == "HG") { r.open = 430; r.close = 750; }
    else if (m == "EU" || m == "6E" || m == "E7" || m == "M6E") { r.open = 440; r.close = 840; }
    return r;
}
inline long long floorDiv(long long a, long long b) { long long q = a / b; if ((a % b != 0) && ((a < 0) != (b < 0))) --q; return q; }
inline long dayOf(long long t) { return (long)floorDiv(t - 1 + 7 * 3600, 86400); }   // a candle ending after 5:00 PM belongs to the next day
inline int kindOf(long long t, const Rth& r) {
    const long long s = t - floorDiv(t, 86400) * 86400; const int m = (int)(s / 60) + (s % 60 ? 1 : 0);   // minutes after midnight, rounded up
    if (m > 17 * 60 || m <= 2 * 60) return ASIA;
    if (m <= r.open) return LONDON;
    if (m <= r.close) return DAY;
    return -1;
}
inline int weekdayOf(long day) { const long w = (long)floorDiv((long long)day + 4, 7); return (int)((day + 4) - w * 7); }   // 0 = Sunday (1970-01-01 = Thursday)

struct Sess { int kind = -1; long day = 0; long long t0 = 0, t1 = 0; double o = 0, h = 0, l = 0, c = 0; int n = 0; bool done = false;
    double xh = -1e300, xl = 1e300; };   // (review M2) xh / xl: the high / low of the candles after it that belong to no session (the hour after the close)

// the sessions in order; a candle that is not finite / not positive is skipped; done = a later candle (of any kind) exists
inline std::vector<Sess> sessions(const std::vector<Bar>& B, const Rth& r, int spb) {
    std::vector<Sess> S;
    for (size_t i = 0; i < B.size(); ++i) { const Bar& b = B[i];
        if (!std::isfinite(b.h) || !std::isfinite(b.l) || !std::isfinite(b.o) || !std::isfinite(b.c) || !(b.h > 0) || !(b.l > 0) || b.h < b.l) continue;
        if (!S.empty()) S.back().done = true;   // provisionally: undone again below when this candle extends it
        const int k = kindOf(b.t, r); if (k < 0) { if (!S.empty()) { S.back().xh = std::max(S.back().xh, b.h); S.back().xl = std::min(S.back().xl, b.l); } continue; }
        const long d = dayOf(b.t);
        if (!S.empty() && S.back().kind == k && S.back().day == d) { Sess& s = S.back(); s.h = std::max(s.h, b.h); s.l = std::min(s.l, b.l); s.c = b.c; s.t1 = b.t; ++s.n; s.done = false; continue; }
        Sess s; s.kind = k; s.day = d; s.t0 = b.t - spb; s.t1 = b.t; s.o = b.o; s.h = b.h; s.l = b.l; s.c = b.c; s.n = 1; S.push_back(s); }
    if (!S.empty() && !B.empty() && B.back().t > S.back().t1) S.back().done = true;
    return S;
}
inline const char* kindName(int k) { return k == ASIA ? "Asia" : k == LONDON ? "London" : "Day"; }
inline const char* letter(int k) { return k == ASIA ? "A" : k == LONDON ? "L" : "D"; }
inline std::string code(const Sess& s, bool hi) { return std::string(letter(s.kind)) + (hi ? "H" : "L"); }

struct Pen { std::vector<int> hi, lo; };   // indexes into the sessions, nearest first, at most 2 each
inline Pen pens(const std::vector<Sess>& S, int i, double tick) {
    Pen o; if (i < 0 || i >= (int)S.size()) return o;
    const Sess& s = S[(size_t)i]; const double e = tick * 0.5;
    for (int k = i - 1; k >= 0 && k >= i - 3; --k) { const Sess& p = S[(size_t)k];
        if (p.day < s.day && p.kind != DAY) continue;        // from the prior day only its Day session (PDH / PDL)
        if (p.day < s.day - 4) break;                         // a gap in the data: never further back than a weekend
        bool midH = false, midL = false; for (int q = k + 1; q < i; ++q) { if (S[(size_t)q].h >= p.h + tick - e) midH = true; if (S[(size_t)q].l <= p.l - tick + e) midL = true; }
        for (int q = k; q < i; ++q) { if (S[(size_t)q].xh >= p.h + tick - e) midH = true; if (S[(size_t)q].xl <= p.l - tick + e) midL = true; }   // (review M2) the hour after a close too
        if (o.hi.size() < 2 && s.h >= p.h + tick - e && !midH) o.hi.push_back(k);
        if (o.lo.size() < 2 && s.l <= p.l - tick + e && !midL) o.lo.push_back(k); }
    return o; }
inline std::string penName(const std::vector<Sess>& S, int i, int k, bool hi) { return S[(size_t)k].day < S[(size_t)i].day ? std::string(hi ? "PDH" : "PDL") : code(S[(size_t)k], hi); }
// the two text lines: "DH>LH" and (second level) "AH" - empty when none
inline std::vector<std::string> penLines(const std::vector<Sess>& S, int i, const std::vector<int>& L, bool hi) {
    std::vector<std::string> o; if (L.empty()) return o;
    o.push_back(code(S[(size_t)i], hi) + (hi ? ">" : "<") + penName(S, i, L[0], hi));
    if (L.size() > 1) o.push_back(penName(S, i, L[1], hi));
    return o; }
inline std::string penPrefix(const std::vector<Sess>& S, int i, bool hi) { return code(S[(size_t)i], hi) + (hi ? ">" : "<"); }
// no later session traded a tick past it
inline bool untaken(const std::vector<Sess>& S, int i, bool hi, double tick) {
    const double e = tick * 0.5;
    for (size_t q = (size_t)i; q < S.size(); ++q) if (hi ? S[q].xh >= S[(size_t)i].h + tick - e : S[q].xl <= S[(size_t)i].l - tick + e) return false;   // (review M2) the hour after a close
    for (size_t q = (size_t)i + 1; q < S.size(); ++q) if (hi ? S[q].h >= S[(size_t)i].h + tick - e : S[q].l <= S[(size_t)i].l - tick + e) return false;
    return true; }

// ---- the Cob levels read ------------------------------------------------------------------------------------------------------------------
struct Lvl { std::string nm; double px = 0; bool hi = false; long long from = 0, taken = 0; };
struct Read { bool ok = false; std::string why; double last = 0; long long t = 0; std::vector<Lvl> all; const Lvl* up = nullptr; const Lvl* dn = nullptr;
    int upLiq = 0, dnLiq = 0; long long upLots = 0, dnLots = 0; double upX = 0, dnX = 0; };   // (1.1.0) the liquidity at Above / Below (Liq st, lots, ratio) - set by the host
inline Read cobLevels(const std::vector<Bar>& B, const std::vector<Sess>& S, double tick) {
    Read R; if (B.empty() || S.empty() || !(tick > 0)) { R.why = B.empty() ? "no candles" : S.empty() ? "no sessions" : "no tick"; return R; }
    const double e = tick * 0.5; const Bar& lb = B.back(); R.last = lb.c; R.t = lb.t;
    const long cur = S.back().day;   // the trading day of the newest session (the after-close hour still belongs to it)
    int pd = -1; for (int i = (int)S.size() - 1; i >= 0; --i) if (S[(size_t)i].kind == DAY && S[(size_t)i].day < cur) { pd = i; break; }
    auto add = [&](const std::string& nm, double px, bool hi, long long from) { Lvl v; v.nm = nm; v.px = px; v.hi = hi; v.from = from; R.all.push_back(v); };
    if (pd >= 0) { add("PDH", S[(size_t)pd].h, true, S[(size_t)pd].t1); add("PDL", S[(size_t)pd].l, false, S[(size_t)pd].t1); }
    for (const Sess& s : S) if (s.day == cur && s.done) { add(code(s, true), s.h, true, s.t1); add(code(s, false), s.l, false, s.t1); }
    for (Lvl& v : R.all) for (const Bar& b : B) { if (b.t <= v.from) continue; if (!(b.h > 0) || !(b.l > 0) || !std::isfinite(b.h) || !std::isfinite(b.l)) continue;
        if (v.hi ? b.h >= v.px + tick - e : b.l <= v.px - tick + e) { v.taken = b.t; break; } }
    for (const Lvl& v : R.all) { if (v.taken) continue;
        if (v.px > R.last) { if (!R.up || v.px < R.up->px) R.up = &v; } else { if (!R.dn || v.px > R.dn->px) R.dn = &v; } }
    R.ok = true; R.why = "ok"; return R; }

// ---- (1.1.0) the liquidity at a level ---------------------------------------------------------------------------------------------------------
// The Liquidity column (lsLiquidityColumn 1.8.0+) on the same chart posts its big orders resting now per box (LRA_LQB_ "<ms>|<box>|<covered lo>|
// <covered hi>|<n>|<side 1 bids / 0 offers>,<box low>,<lots>;..."). A level's liquidity = the lots of its side (a level above price: offers; below:
// bids) in the boxes within 0.2 ADR of it (Rassul 21:47 "are you giving .2 ADR allowance for liquidity so it is not exactly at the level"); how much
// = those lots / the lots of that side the book holds in the same width on average (all of that side's lots in the covered range x zone width /
// covered width): Light under 1.5x, Moderate 1.5 - 3x, Heavy 3 - 4x, Very Heavy 4x+ (his scale). The zone wholly outside the covered range =
// "beyond the book"; inside it with nothing = "no big offers / bids"; no post = nothing shown.
struct BookBox { int side = 0; double lo = 0; long long lots = 0; };
struct Book { bool ok = false; std::string why = "no post"; double bs = 0, lo = 0, hi = 0; std::vector<BookBox> b; };
static const double LIQ_ADR = 0.2;
static const long long BOOK_MAX_AGE_MS = 15000;
inline bool decBook(const std::string& v, long long nowMs, Book& K) {
    K = Book();
    if (v.empty()) { K.why = "no post"; return false; }
    std::vector<std::string> f; size_t a = 0; for (int i = 0; i < 5; ++i) { const size_t c = v.find('|', a); if (c == std::string::npos) { K.why = "garbled"; return false; } f.push_back(v.substr(a, c - a)); a = c + 1; }
    const std::string rest = v.substr(a);
    char* e = nullptr; const long long ms = std::strtoll(f[0].c_str(), &e, 10); if (!e || *e || f[0].empty()) { K.why = "garbled"; return false; }
    if (ms < 0 || nowMs < ms || nowMs - ms > BOOK_MAX_AGE_MS) { K.why = "stale"; return false; }   // (review 5) a negative stamp never subtracted
    auto num = [](const std::string& s, double& x) { char* q = nullptr; x = std::strtod(s.c_str(), &q); return !s.empty() && q && !*q && std::isfinite(x); };
    double n = 0; if (!num(f[1], K.bs) || !num(f[2], K.lo) || !num(f[3], K.hi) || !num(f[4], n) || !(K.bs > 0) || !(K.hi > K.lo) || n < 0 || n > 400) { K.why = "garbled"; return false; }
    size_t p = 0; while (p < rest.size()) { size_t q = rest.find(';', p); if (q == std::string::npos) q = rest.size(); const std::string it = rest.substr(p, q - p); p = q + 1;
        const size_t c1 = it.find(','), c2 = c1 == std::string::npos ? c1 : it.find(',', c1 + 1); if (c2 == std::string::npos) { K.why = "garbled"; return false; }
        double sd = 0, lo = 0, lots = 0; if (!num(it.substr(0, c1), sd) || !num(it.substr(c1 + 1, c2 - c1 - 1), lo) || !num(it.substr(c2 + 1), lots) || (sd != 0 && sd != 1) || !(lots > 0) || lots > 1e9) { K.why = "garbled"; return false; }
        BookBox x; x.side = (int)sd; x.lo = lo; x.lots = (long long)lots; K.b.push_back(x); }
    if ((double)K.b.size() != n) { K.why = "garbled"; return false; }
    K.ok = true; K.why = "live"; return true; }
// the average full-day range of the last 10 trading days that are complete (the newest, still running, left out); 0 = fewer than 3 days
inline double adrOf(const std::vector<Sess>& S, int days = 10) {
    if (S.empty()) return 0;
    std::vector<double> R; long d = S.back().day; double h = -1e300, l = 1e300; bool skip = true;
    for (int i = (int)S.size() - 1; i >= 0 && (int)R.size() < days; --i) { const Sess& s = S[(size_t)i];
        if (s.day != d) { if (!skip && h > l) R.push_back(h - l); skip = false; d = s.day; h = -1e300; l = 1e300; }
        h = std::max(h, s.h); l = std::min(l, s.l); }
    if (!skip && h > l && (int)R.size() < days && S.front().day != d) R.push_back(h - l);   // the oldest day only when it is not cut by the data's start
    if (R.size() < 3) return 0;
    double t = 0; for (double r : R) t += r;
    return t / (double)R.size(); }
struct Liq { int st = 0; long long lots = 0; double ratio = 0; };   // st: 0 nothing to show, 1 lots, 2 none in reach, 3 beyond the book
// (review 1 / 2) on the book's box grid and on the side's own side of price: offers rest above the last price, bids below - the zone (0.2 ADR
// either side of the level) and the side's range are both cut at the last price, both counted in whole boxes; ratio = the zone's lots / the side's
// lots spread evenly over its boxes x the zone's boxes, rounded to 0.1 (the word and the number then agree)
inline Liq liqAt(const Book& K, double px, bool above, double adr, double last) {
    Liq o;
    if (!K.ok || !(adr > 0) || !std::isfinite(px) || !std::isfinite(last) || !(K.bs > 0)) return o;
    const int side = above ? 0 : 1; const double w = LIQ_ADR * adr;
    if (px - w > K.hi || px + w < K.lo) { o.st = 3; return o; }                    // wholly outside what the book covers
    const double sLo = above ? std::max(K.lo, last) : K.lo, sHi = above ? K.hi : std::min(K.hi, last);
    const double zLo = std::max(px - w, sLo), zHi = std::min(px + w, sHi);
    if (!(sHi > sLo) || !(zHi > zLo)) { o.st = 3; return o; }
    auto idx = [&](double p) { return (long long)std::floor((p - K.lo) / K.bs + 1e-9); };
    const long long s0 = idx(sLo), s1 = (long long)std::ceil((sHi - K.lo) / K.bs - 1e-9) - 1, z0 = idx(zLo), z1 = (long long)std::ceil((zHi - K.lo) / K.bs - 1e-9) - 1;
    if (s1 < s0 || z1 < z0) { o.st = 3; return o; }
    long long z = 0, all = 0;
    for (const BookBox& x : K.b) { if (x.side != side) continue; const long long i = (long long)std::llround((x.lo - K.lo) / K.bs);
        if (i >= s0 && i <= s1) all += x.lots;
        if (i >= z0 && i <= z1) z += x.lots; }
    if (z <= 0) { o.st = 2; return o; }
    const double avg = (double)all * (double)(z1 - z0 + 1) / (double)(s1 - s0 + 1);
    o.st = 1; o.lots = z; o.ratio = avg > 0 ? std::round((double)z / avg * 10.0) / 10.0 : 0; return o; }
inline const char* sizeWord(double r) { return r >= 4 ? "Very Heavy" : r >= 3 ? "Heavy" : r >= 1.5 ? "Moderate" : "Light"; }
// the text pieces after the level: " · Light 25 offers (0.8x)?" / " · no big offers" / " · beyond the book"
struct Piece { std::string s; unsigned col = 0; };
inline std::vector<Piece> liqPieces(const Liq& L, bool above) {
    std::vector<Piece> o;
    if (L.st == 0) return o;
    o.push_back(Piece{ "  ·  ", C_MUT });
    if (L.st == 3) { o.push_back(Piece{ "beyond the book", C_MUT }); return o; }
    if (L.st == 2) { o.push_back(Piece{ above ? "no big offers" : "no big bids", C_MUT }); return o; }
    char b[96]; std::snprintf(b, sizeof b, "%lld %s (%.1fx)?", L.lots, above ? "offers" : "bids", L.ratio);
    o.push_back(Piece{ std::string(sizeWord(L.ratio)) + " ", C_MUT }); o.push_back(Piece{ b, above ? C_DN : C_UP }); return o; }

// ---- layout (pixels; the host executes it) ---------------------------------------------------------------------------------------------------
static const int DAYS = 5, LINE_H = 13, TEXT_H = 12;
struct Prim { int k = 0; int x0 = 0, y0 = 0, x1 = 0, y1 = 0; unsigned col = 0; std::string s; bool bold = false; bool back = true; };   // back: a text on a dark backing   // k: 0 fill, 1 text, 2 line, 3 framed box
struct View { int l = 0, t = 0, r = 0, b = 0; double tick = 0.25; int dec = 2; };
inline int decimalsOf(double tick) { int d = 0; double t = tick; while (d < 6 && std::fabs(t - std::round(t)) > 1e-9) { t *= 10; ++d; } return d; }
inline std::string px(double v, int dec) {   // "7,094.50"
    char b[48]; std::snprintf(b, sizeof b, "%.*f", dec, v); std::string s = b; size_t dot = s.find('.'); if (dot == std::string::npos) dot = s.size();
    const size_t neg = s[0] == '-' ? 1 : 0; for (int i = (int)dot - 3; i > (int)neg; i -= 3) s.insert((size_t)i, ","); return s; }
inline std::string hm12(long long t) { const long long s = t - floorDiv(t, 86400) * 86400; int h = (int)(s / 3600), m = (int)(s % 3600 / 60); const char* ap = h < 12 ? "AM" : "PM"; h %= 12; if (!h) h = 12;
    char b[16]; std::snprintf(b, sizeof b, "%d:%02d %s", h, m, ap); return b; }
inline std::string dayLabel(long day) { static const char* const W[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    long long z = (long long)day + 719468; const long long era = (z >= 0 ? z : z - 146096) / 146097; const unsigned doe = (unsigned)(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100); const unsigned mp = (5 * doy + 2) / 153;
    const unsigned d = doy - (153 * mp + 2) / 5 + 1, m = mp < 10 ? mp + 3 : mp - 9;
    char b[24]; std::snprintf(b, sizeof b, "%s %u/%u", W[weekdayOf(day)], m, d); return b; }
// the sessions shown: the last DAYS trading days (the newest included even while it runs)
inline int firstShown(const std::vector<Sess>& S, int days = DAYS) {
    if (S.empty()) return 0;
    int seen = 0; long d = S.back().day;
    for (int i = (int)S.size() - 1; i >= 0; --i) { if (S[(size_t)i].day != d) { d = S[(size_t)i].day; if (++seen >= days) return i + 1; } }
    return S.size() > 1 ? 1 : 0; }   // (review L1) the oldest session may have started before the chart's first candle: not shown
// the read box at the top centre of the pane (Rassul 20:52 "i had asked for a read to be on the session chart right ?"): "Cob levels Â· ES Â· 4:00 PM",
// "Above  DH 7,058.50", "Below  DL 6,948.75"
struct Box { int l = 0, t = 0, r = 0, b = 0; std::vector<Prim> P; bool ok = false; };
template <class TW> inline Box readBox(const Read& R, const std::string& mkt, int cx, int top, int minL, int maxR, int dec, TW textW) {
    Box o; if (!R.ok || maxR - minL < 160) return o;
    const std::string hd = std::string("Cob levels \xB7 ") + mkt + " \xB7 " + hm12(R.t);
    const std::string a = R.up ? R.up->nm + " " + px(R.up->px, dec) : std::string("none"), b = R.dn ? R.dn->nm + " " + px(R.dn->px, dec) : std::string("none");
    Liq lu; lu.st = R.up ? R.upLiq : 0; lu.lots = R.upLots; lu.ratio = R.upX; Liq ld; ld.st = R.dn ? R.dnLiq : 0; ld.lots = R.dnLots; ld.ratio = R.dnX;
    const std::vector<Piece> pa = liqPieces(lu, true), pb = liqPieces(ld, false);
    auto pw = [&](const std::vector<Piece>& V) { int x = 0; for (const Piece& q : V) x += textW(q.s); return x; };
    const int kw = std::max(textW("Above"), textW("Below")) + 10;
    const int w = std::max(textW(hd), kw + std::max(textW(a) + pw(pa), textW(b) + pw(pb))) + 20, h = 3 * (LINE_H + 3) + 8;
    int l = cx - w / 2; if (l + w > maxR) l = maxR - w; if (l < minL) l = minL; if (l + w > maxR) return o;
    o.l = l; o.t = top; o.r = l + w; o.b = top + h; o.ok = true;
    Prim bg; bg.k = 3; bg.x0 = o.l; bg.y0 = o.t; bg.x1 = o.r; bg.y1 = o.b; bg.col = C_EDGE; o.P.push_back(bg);
    auto t = [&](const std::string& s, int x, int y, unsigned col, bool bold) { Prim q; q.k = 1; q.x0 = x; q.y0 = y; q.x1 = x + textW(s); q.y1 = y + TEXT_H; q.col = col; q.s = s; q.bold = bold; o.P.push_back(q); };
    t(hd, o.l + (w - textW(hd)) / 2, o.t + 4, C_TEXT, true);
    t("Above", o.l + 10, o.t + 4 + LINE_H + 3, C_MUT, true); t(a, o.l + 10 + kw, o.t + 4 + LINE_H + 3, R.up ? C_STOPS : C_MUT, true);
    t("Below", o.l + 10, o.t + 4 + 2 * (LINE_H + 3), C_MUT, true); t(b, o.l + 10 + kw, o.t + 4 + 2 * (LINE_H + 3), R.dn ? C_STOPS : C_MUT, true);
    { int x = o.l + 10 + kw + textW(a); for (const Piece& q : pa) { t(q.s, x, o.t + 4 + LINE_H + 3, q.col, true); x += textW(q.s); } }   // (1.1.0) the liquidity
    { int x = o.l + 10 + kw + textW(b); for (const Piece& q : pb) { t(q.s, x, o.t + 4 + 2 * (LINE_H + 3), q.col, true); x += textW(q.s); } }
    return o; }

// (review L2) the first session drawn in a pane this wide: the last DAYS trading days, fewer when the pane is too narrow for 40 px a candle
inline int shownFrom(const std::vector<Sess>& S, int paneW) {
    int from = firstShown(S); const int fit = std::max(1, (paneW - 64 - 16) / 40);
    if ((int)S.size() - from > fit) from = (int)S.size() - fit;
    return from; }
// the price range the pane shows (the axis scale() returns the same); pads make room for 2 label lines + Stops above, the same + 2 name rows below
struct Range { double lo = 0, hi = 0; bool ok = false; };
static const int PAD_TOP = 3 * LINE_H + 10, PAD_BOT = 3 * LINE_H + 2 * LINE_H + 14, READ_H = 3 * (LINE_H + 3) + 8, READ_PAD = READ_H + 8;   // READ_PAD: the read box above the candles
inline Range rangeOf(const std::vector<Sess>& S, int from, int paneH, bool withRead = true) {
    const int padTop = PAD_TOP + (withRead ? READ_PAD : 0);
    Range g; double lo = 1e300, hi = -1e300; for (size_t i = (size_t)std::max(0, from); i < S.size(); ++i) { lo = std::min(lo, S[i].l); hi = std::max(hi, S[i].h); }
    if (!(hi >= lo) || !std::isfinite(lo) || !std::isfinite(hi)) return g;
    const double inner = (double)std::max(20, paneH - padTop - PAD_BOT), span = std::max(hi - lo, 1e-9), per = span / inner;
    g.lo = lo - PAD_BOT * per; g.hi = hi + padTop * per; g.ok = true; return g; }
// the pane: one candle per session in a row from the left, the price labels on the left; textW = the host's text width (bold 10 pt)
template <class TW> inline std::vector<Prim> layout(const std::vector<Sess>& S, const View& v, TW textW, int* shownOut = nullptr, const Read* R = nullptr, const std::string& mkt = std::string(), Box* boxOut = nullptr) {
    std::vector<Prim> P; if (S.empty() || v.r - v.l < 200 || v.b - v.t < 120) return P;
    const int from = shownFrom(S, v.r - v.l);
    const int n = (int)S.size() - from; if (shownOut) *shownOut = n;
    const Range g = rangeOf(S, from, v.b - v.t, true); if (!g.ok) return P;
    auto Y = [&](double p) { return v.t + (int)std::lround((g.hi - p) / (g.hi - g.lo) * (double)(v.b - v.t)); };
    const int padL = 64, padR = 16; const int cw = std::max(40, std::min(80, (v.r - v.l - padL - padR) / std::max(1, n)));
    auto X = [&](int j) { return v.l + padL + j * cw + cw / 2; };
    // the price labels (no grid): 5 round steps
    { const double span = g.hi - g.lo; double st = std::pow(10.0, std::floor(std::log10(span / 5))); for (double m : { 1.0, 2.0, 2.5, 5.0, 10.0 }) if (span / (st * m) <= 6) { st *= m; break; }
      for (double p = std::ceil(g.lo / st) * st; p <= g.hi; p += st) { const int y = Y(p); if (y < v.t + 6 || y > v.b - 6) continue;
          Prim q; q.k = 1; q.x0 = v.l + 4; q.y0 = y - TEXT_H / 2; q.x1 = v.l + padL - 6; q.y1 = q.y0 + TEXT_H; q.col = C_MUT; q.s = px(p, v.dec <= 2 ? 0 : v.dec - 1); if (st < 1) q.s = px(p, v.dec); P.push_back(q); } }
    std::vector<Prim> T;   // the texts, drawn after the candles with a dark backing
    auto text = [&](const std::string& s, int x, int yTop, unsigned col, bool bold, bool centre) { const int w = textW(s); Prim q; q.k = 1; q.x0 = centre ? x - w / 2 : x; q.y0 = yTop; q.x1 = q.x0 + w; q.y1 = yTop + TEXT_H; q.col = col; q.s = s; q.bold = bold; T.push_back(q); return w; };
    for (int j = 0; j < n; ++j) { const int i = from + j; const Sess& s = S[(size_t)i]; const bool up = s.c >= s.o; const unsigned col = up ? C_UP : C_DN; const int x = X(j);
        // wick and body
        { Prim q; q.k = 0; q.x0 = x - 1; q.x1 = x + 1; q.y0 = Y(s.h); q.y1 = Y(s.l); q.col = col; P.push_back(q); }
        const int bw = std::max(8, (int)(cw * 0.64)); const int yo = Y(s.o), yc = Y(s.c); int bt = std::min(yo, yc), bb2 = std::max(yo, yc); if (bb2 - bt < 2) bb2 = bt + 2;
        { Prim q; q.k = 0; q.x0 = x - bw / 2; q.x1 = x + bw / 2; q.y0 = bt; q.y1 = bb2; q.col = col; P.push_back(q); }
        // its letter: white inside the body when it fits, else beside it in the candle's colour
        if (bb2 - bt >= 15) { text(letter(s.kind), x, (bt + bb2) / 2 - TEXT_H / 2, C_WHITE, true, true); T.back().back = false; }   // white on the body, no backing
        else text(letter(s.kind), x + bw / 2 + 4 + textW(letter(s.kind)) / 2, (bt + bb2) / 2 - TEXT_H / 2, col, true, true);
        // the name, and the date under a Day candle
        text(kindName(s.kind), x, v.b - 2 * LINE_H - 4, C_MUT, false, true);
        if (s.kind == DAY) text(dayLabel(s.day), x, v.b - LINE_H - 2, C_MUT, false, true);
        // penetrations: above the high (green), below the low (red); the second level under the first, without the prefix; Stops beyond them
        const Pen pn = pens(S, i, v.tick);
        for (int side = 0; side < 2; ++side) { const bool hi = side == 0; const std::vector<int>& L = hi ? pn.hi : pn.lo; const std::vector<std::string> lines = penLines(S, i, L, hi);
            const int n2 = (int)lines.size(); const unsigned c2 = hi ? C_UP : C_DN;
            const int edge = hi ? Y(s.h) - 3 : Y(s.l) + 3;   // the first text row's edge next to the candle
            int left = 0;
            if (n2) { const std::string pre = penPrefix(S, i, hi); const int w0 = textW(lines[0]); left = x - w0 / 2; const int pw = textW(pre);
                for (int k = 0; k < n2; ++k) { const int yTop = hi ? edge - (n2 - k) * LINE_H : edge + k * LINE_H;   // above: line 1 on top, line 2 next to the candle
                    if (k == 0) text(lines[0], left, yTop, c2, true, false); else text(lines[k], left + pw, yTop, c2, true, false); } }
            if (untaken(S, i, hi, v.tick)) { const int yTop = hi ? edge - (n2 + 1) * LINE_H : edge + n2 * LINE_H; text("Stops", x, yTop, C_STOPS, true, true); } } }
    // texts last, each on a dark backing; a text that leaves the pane is not drawn
    for (const Prim& q : T) { if (q.y0 < v.t || q.y1 > v.b || q.x0 < v.l || q.x1 > v.r) continue;
        if (q.back) { Prim bk; bk.k = 0; bk.x0 = q.x0 - 2; bk.x1 = q.x1 + 2; bk.y0 = q.y0; bk.y1 = q.y1 + 1; bk.col = C_BACK; P.push_back(bk); }
        P.push_back(q); }
    // the Cob levels read: top centre over the candles (the band above them is kept free for it)
    if (R && R->ok) { const int cx = (X(0) - cw / 2 + X(n - 1) + cw / 2) / 2; const Box bx = readBox(*R, mkt, cx, v.t + 3, v.l + 2, v.r - 2, v.dec, textW);
        if (bx.ok && bx.b <= v.b) { P.insert(P.end(), bx.P.begin(), bx.P.end()); if (boxOut) *boxOut = bx; } }
    return P; }

// the status text (the host adds its own lines)
inline std::string statusText(const std::string& head, const std::string& mkt, int spb, const std::vector<Sess>& S, const Read& R, double tick) {
    std::string o = head + "\nMARKET," + mkt + "," + std::to_string(spb) + "\nSESSIONS," + std::to_string(S.size()) + "\n";
    const int dec = decimalsOf(tick);
    for (size_t i = S.size() > 9 ? S.size() - 9 : 0; i < S.size(); ++i) { const Sess& s = S[i]; const Pen p = pens(S, (int)i, tick);
        std::string ph, pl; for (int k : p.hi) ph += (ph.empty() ? "" : "+") + penName(S, (int)i, k, true); for (int k : p.lo) pl += (pl.empty() ? "" : "+") + penName(S, (int)i, k, false);
        char pr[160]; std::snprintf(pr, sizeof pr, "%.*f,%.*f,%.*f,%.*f", dec, s.o, dec, s.h, dec, s.l, dec, s.c);
        o += std::string("S,") + dayLabel(s.day) + "," + kindName(s.kind) + "," + pr + ",hi>" + (ph.empty() ? "-" : ph) + ",lo<" + (pl.empty() ? "-" : pl)
             + (untaken(S, (int)i, true, tick) ? ",H stops" : "") + (untaken(S, (int)i, false, tick) ? ",L stops" : "") + (s.done ? "" : ",running") + "\n"; }
    auto pl = [dec](double v) { char b2[48]; std::snprintf(b2, sizeof b2, "%.*f", dec, v); return std::string(b2); };
    auto lq = [](int st, long long lots, double x) { char b[64]; if (st == 1) std::snprintf(b, sizeof b, " (%lld lots %.2fx %s)", lots, x, sizeWord(x)); else std::snprintf(b, sizeof b, "%s", st == 2 ? " (none in reach)" : st == 3 ? " (beyond the book)" : ""); return std::string(b); };
    if (R.ok) { o += "READ," + hm12(R.t) + ",last " + pl(R.last) + ",above " + (R.up ? R.up->nm + " " + pl(R.up->px) + lq(R.upLiq, R.upLots, R.upX) : std::string("none")) + ",below " + (R.dn ? R.dn->nm + " " + pl(R.dn->px) + lq(R.dnLiq, R.dnLots, R.dnX) : std::string("none")) + "\n";
        for (const Lvl& v : R.all) o += "LEVEL," + v.nm + "," + pl(v.px) + "," + (v.taken ? "taken " + hm12(v.taken) : std::string("stops")) + "\n"; }
    else o += "READ,none (" + R.why + ")\n";
    return o; }
}  // namespace ssn
#endif
