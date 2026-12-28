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
//            HG 7:10 - 12:00, 6E 7:20 - 2:00); the candles after the close (to 4:00 PM) belong to no session
// PENETRATIONS: a session whose high went a tick past an earlier session's high: "DH>LH" above it (lows: "DL<LL" below it), looking back one full
// day (the 3 sessions before it); from the prior day only its Day session counts, named PDH / PDL (1.8.0: for Asia its London and Asia too, named LHI / LLO / AHI / ALO, at most 3); a high an earlier session between them already
// took is not named again (its stops are gone); at most 2, nearest first - the second on the line under the first, without the prefix.
// STOPS: a session's high / low that no later session has traded a tick past yet.
// COB LEVELS (the read): the nearest level that still has its stops above and below the last price - the prior day's PDH / PDL and today's
// finished sessions' highs / lows (AH AL LH LL DH DL); a level counts as taken once any candle after its session traded a tick past it.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace ssn {
#ifndef SSN_READ
#define SSN_READ 0      // the tests of 1.0.0 - 1.8.0 set 1
#endif
#ifndef SSN_AFTER
#define SSN_AFTER 1     // the tests of 1.0.0 - 1.9.0 set 0
#endif
static const bool AFTER_ON = SSN_AFTER != 0;   // (2.0.0) the Day candle goes on to 4:00 PM CT
static const bool READ_ON = SSN_READ != 0;   // (1.9.0) the Target box at the top, its orange line and zone, the lots at the session highs / lows
static const char* const VERSION = "2.0.0";   // 2.0.0 (Rassul 2026-12-28 13:25 CT, copper "how is the bar still red on the session .. something is off"): the Day candle stopped at the end of the day session (copper 12:00, gold
//   12:30, crude 1:30, 6E 2:00, ES / NQ 3:00) and kept that close: now it is DRAWN on to 4:00 PM (close, colour, wick, width) on every market. The day session itself is unchanged (the labels, DH / DL / PDH / PDL,
//   HOD / LOD). A day's own POC lines (13:29 "dont show the poc and other levels for the current session until it ends") come when that candle has ended and start right of it; one already ended inside it is not drawn
// was static const char* const VERSION = "1.9.0";   // 1.9.0 (Rassul 2026-12-28 11:42 CT "lets simplify the session charts, remove the liquidity targets", 12:00 "yes" to the Target box and its orange line): no read box, no Target line, no lots
// at the highs / lows, and no room kept above the candles for the box; the last price's line stays (READ_ON)
// was static const char* const VERSION = "1.8.0";   // 1.8.0 (Rassul 2026-12-27 18:14 CT, Nasdaq "this aisa low swept more nthan pdl": 28,053.50 went under PDL 28,185.25, Thursday's London low 28,143.25 and Asia low 28,057.75) ASIA looks at all
//   three sessions of the day before: its label names PDL / LLO / ALO (PDH / LHI / AHI), up to 3 lines, and while it is the newest session they are Cob levels too. London and the Day are unchanged (from the day before only PDH / PDL)
// was static const char* const VERSION = "1.7.1";   // 1.7.1 (Rassul 2026-12-27 17:49 CT "when i move the chart , sometimes i get all of these levels"): lines of sessions left of the view are no longer drawn on empty hours (LiqLines.h outOfView)
// was static const char* const VERSION = "1.7.0";   // 1.7.0 (Rassul 2026-12-27 11:53 CT "The session charts should show it like that too to make it obvious liquidity at Asia low", 12:19 "this looks good", 12:43 the name touches the line, the amount on top): the liquidity lines (LiqLines.h, worked out by the bridge) across today's candles, under the texts; with them the old liquidity words / zones are not drawn (they said the same); the right-margin code of 1.6.0 is gone (IRT refuses it, he sets 250 by hand)
// was static const char* const VERSION = "1.6.0";   // 1.6.0 (Rassul 2026-12-26 "why is there so much black space between the candle and the end of the chart ?", 18:40 CT "go with empty space"): in his session windows the chart's right margin is only as wide as needed - 40 px, or the liquidity zones and their words while there are any
// was static const char* const VERSION = "1.5.1";   // 1.5.1 (Rassul 2026-12-22 09:28 CT "when i am moving my mouse over a prior session high , i should see something like a cross hair or highlight on the 3 min chart ltf"): the mouse resting in this pane keeps its price posted (a 500 ms clock), so the line on the price chart stays
// was static const char* const VERSION = "1.5.0";   // 1.5.0 (Rassul 2026-12-21 18:38 CT "didnt we agree to have tha actual liquidity like the liquidity in the liqudidyt column instead of saying stops" - his 6E session chart said Stops everywhere: it is its own 5-min chart with no Liquidity column; 18:40 "when i move the mouse on 3m ltf , it shows on the session chart , but not vice versa"; 18:41 "yes"): the liquidity comes from the Liquidity column of ANY chart of the same symbol (the 3-min chart) when this chart has none; a level beyond the book says "beyond book" (grey); no book at all = no label (never "Stops"); the price under the mouse on this chart goes on the banner board (LRA_XHS_<market>) for Price Wave's 3-min / 3-hour / daily charts
// was static const char* const VERSION = "1.4.0";   // 1.4.0 (Rassul 2026-12-19 18:38 CT "add a level to the top center indicating the next level that price is targetting", 19:32 "just use target , because that is were price is going in the direction in the current moment and is the closest right ?", 21:19 "build"; 17:46 "instead of saying stops , actually indicate the liqudity similar to the liquidity info we get from the lqiuidity column profile", 21:20 "liquidity labels - yes"): the read = one Target line (the nearest level with stops in the direction of Price Wave's hourly colour, LRA_ALN1_<MKT>) instead of Above / Below (kept when the hourly is unknown or flat); the untaken session highs / lows read their liquidity instead of "Stops"
// was static const char* const VERSION = "1.3.4";   // 1.3.4 (Rassul 2026-12-18 08:12 CT "the current session shouldn't indicate stops until it ends"): no Stops on the running session; the mouse line redraws a separate session chart
// was static const char* const VERSION = "1.3.3";   // 1.3.3 (Rassul 2026-12-18 06:40 CT "i dont see the horizontal line showing me the price on the session chart"): the price line from Price Wave's chart (LRA_XHP_)
// was static const char* const VERSION = "1.3.2";   // 1.3.2 (Rassul 2026-12-17 10:19-10:20 CT "i see a horizontal price line on the 3hr , but i dont see this on the session charts", "go !"): the host sets INSTRUMENT_SCALE (the pane on the instrument's price scale); the logic unchanged
// was static const char* const VERSION = "1.3.1";   // 1.3.1 (Rassul 2026-12-17 09:08-09:11 CT "the chart doesn't respond to the x axis, you only implemented the y axis", "it should be like it is for the price chart", "i dont see the current price on the y axis , i cannot put the chart highlighter on the current session candle"): each candle spans its own candles on IRT's time axis (zoom, scroll and the highlighter as on the price chart; the axis fits the candles in view); texts by priority, none over another or over a candle (zoomed out the dates go first); the zones in the right margin; the axis tags fixed (host)
// was static const char* const VERSION = "1.3.0";   // 1.3.0 (Rassul 2026-12-17 07:48-08:04 CT "the candles dont respond to the scale", "i also dont see the chart highlighter and cross hairs", "it needs to act more like a chart", "there should be price indicated on the axis like on any regular chart", 07:57 "mouse scroll should work like a chart", "I want to see the levels liquidity above or below the session highs and lows that is in the read", 08:04 "Build"): the pane follows IRT's price axis (the host's price -> pixel), the last price line + its price on the axis, the crosshair and the candle under the mouse highlighted, the sessions up to the chart's last visible candle, the read levels' liquidity zones on the chart
// was static const char* const VERSION = "1.2.0";   // 1.2.0 (Rassul 2026-12-17 05:16 CT "are you looking for iqudity the way you look for it now for levels liquidity" -> "Column's way + 0.2 ADR"): the liquidity is measured as the Liquidity column's level rows measure it (last-hour lot-seconds per box vs the average box of its side; the biggest box in the zone), on the far side of the level out to 0.2 ADR, with pulled / filled
// was static const char* const VERSION = "1.1.0";   // 1.1.0 (Rassul 2026-12-16 21:41-21:47 CT "arent you going to indicate the liquidity around those levels", "when yo umention the liqudition , describe its amount , so i know if its alot or a little", "the read has too many lines.. keep it simple , above below", "ok.. build", "are you giving .2 ADR allowance for liquidity so it is not exactly at the level"): the Above / Below lines end with the big orders resting within 0.2 ADR of the level and how much that is (Light / Moderate / Heavy / Very Heavy)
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
    else if (m == "HG") { r.open = 430; r.close = 720; }   // (2026-12-27, Rassul 16:31 CT "yes fix for copper": its day ends at 12:00 noon CT, CME's settlement; was 12:30)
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
    double xc = 0; long long xt = 0;   // (2.0.0) the last close and the end of those candles, a Day session only (0 = none)
    double xh = -1e300, xl = 1e300; };   // (review M2) xh / xl: the high / low of the candles after it that belong to no session (the hour after the close)

// the sessions in order; a candle that is not finite / not positive is skipped; done = a later candle (of any kind) exists
inline std::vector<Sess> sessions(const std::vector<Bar>& B, const Rth& r, int spb) {
    std::vector<Sess> S;
    for (size_t i = 0; i < B.size(); ++i) { const Bar& b = B[i];
        if (!std::isfinite(b.h) || !std::isfinite(b.l) || !std::isfinite(b.o) || !std::isfinite(b.c) || !(b.h > 0) || !(b.l > 0) || b.h < b.l) continue;
        if (!S.empty()) S.back().done = true;   // provisionally: undone again below when this candle extends it
        const int k = kindOf(b.t, r); if (k < 0) { if (!S.empty()) { S.back().xh = std::max(S.back().xh, b.h); S.back().xl = std::min(S.back().xl, b.l); if (S.back().kind == DAY && S.back().day == dayOf(b.t)) { S.back().xc = b.c; S.back().xt = b.t; } } continue; }
        const long d = dayOf(b.t);
        if (!S.empty() && S.back().kind == k && S.back().day == d) { Sess& s = S.back(); s.h = std::max(s.h, b.h); s.l = std::min(s.l, b.l); s.c = b.c; s.t1 = b.t; ++s.n; s.done = false; continue; }
        Sess s; s.kind = k; s.day = d; s.t0 = b.t - spb; s.t1 = b.t; s.o = b.o; s.h = b.h; s.l = b.l; s.c = b.c; s.n = 1; S.push_back(s); }
    if (!S.empty() && !B.empty() && B.back().t > S.back().t1) S.back().done = true;
    return S;
}
// (2.0.0) the candle as drawn: a Day goes on to 4:00 PM
inline bool longer(const Sess& s) { return AFTER_ON && s.kind == DAY && s.xt > s.t1 && s.xc > 0; }
inline double drawnC(const Sess& s) { return longer(s) ? s.xc : s.c; }
inline double drawnH(const Sess& s) { return longer(s) ? std::max(s.h, s.xh) : s.h; }
inline double drawnL(const Sess& s) { return longer(s) ? std::min(s.l, s.xl) : s.l; }
inline long long drawnEnd(const Sess& s) { return longer(s) ? s.xt : s.t1; }
// a line that starts at a Day's end (its own POC) starts where the drawn candle ends
inline long long lineStart(const std::vector<Sess>& S, long long t) { for (const Sess& s : S) if (longer(s) && t >= s.t1 && t < s.xt) return s.xt; return t; }
// (2.0.0, Rassul 13:29 CT, gold "dont show the poc and other levels for the current session until it ends") the POC lines of the running Day: from 4:00 PM on (or once a later session trades)
inline bool ownOfRunning(const std::vector<Sess>& S, const Rth& r, long long t0, long long now) {   // its own lines start at the day session's end (London's at its open, which can lie inside its first candle)
    if (!AFTER_ON || S.empty()) return false; const Sess& s = S.back(); const long long d = floorDiv(s.t1 - 1, 86400) * 86400; if (s.kind != DAY || t0 < d + r.close * 60LL) return false;
    return drawnEnd(s) < d + 16 * 3600 && now < d + 16 * 3600; }
inline const char* kindName(int k) { return k == ASIA ? "Asia" : k == LONDON ? "London" : "Day"; }
inline const char* letter(int k) { return k == ASIA ? "A" : k == LONDON ? "L" : "D"; }
inline std::string code(const Sess& s, bool hi) { return std::string(letter(s.kind)) + (hi ? "H" : "L"); }

struct Pen { std::vector<int> hi, lo; };   // indexes into the sessions, nearest first, at most 2 each
inline Pen pens(const std::vector<Sess>& S, int i, double tick) {
    Pen o; if (i < 0 || i >= (int)S.size()) return o;
    const Sess& s = S[(size_t)i]; const double e = tick * 0.5; const size_t most = s.kind == ASIA ? 3 : 2;   // (1.8.0)
    for (int k = i - 1; k >= 0 && k >= i - 3; --k) { const Sess& p = S[(size_t)k];
        if (p.day < s.day && p.kind != DAY && s.kind != ASIA) continue;        // from the prior day only its Day session (PDH / PDL); (1.8.0) Asia: all three
        if (p.day < s.day - 4) break;                         // a gap in the data: never further back than a weekend
        bool midH = false, midL = false; for (int q = k + 1; q < i; ++q) { if (S[(size_t)q].h >= p.h + tick - e) midH = true; if (S[(size_t)q].l <= p.l - tick + e) midL = true; }
        for (int q = k; q < i; ++q) { if (S[(size_t)q].xh >= p.h + tick - e) midH = true; if (S[(size_t)q].xl <= p.l - tick + e) midL = true; }   // (review M2) the hour after a close too
        if (o.hi.size() < most && s.h >= p.h + tick - e && !midH) o.hi.push_back(k);
        if (o.lo.size() < most && s.l <= p.l - tick + e && !midL) o.lo.push_back(k); }
    return o; }
inline std::string priorName(const Sess& p, bool hi) { return p.kind == DAY ? std::string(hi ? "PDH" : "PDL") : std::string(letter(p.kind)) + (hi ? "HI" : "LO"); }   // (1.8.0) a session of the day before
inline std::string penName(const std::vector<Sess>& S, int i, int k, bool hi) { return S[(size_t)k].day < S[(size_t)i].day ? priorName(S[(size_t)k], hi) : code(S[(size_t)k], hi); }
// the two text lines: "DH>LH" and (second level) "AH" - empty when none
inline std::vector<std::string> penLines(const std::vector<Sess>& S, int i, const std::vector<int>& L, bool hi) {
    std::vector<std::string> o; if (L.empty()) return o;
    o.push_back(code(S[(size_t)i], hi) + (hi ? ">" : "<") + penName(S, i, L[0], hi));
    for (size_t k = 1; k < L.size(); ++k) o.push_back(penName(S, i, L[k], hi));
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
// the liquidity at a level (set by the host from the Liquidity column's post): st 0 nothing to show, 1 big orders resting, 2 none resting in the
// zone, 3 the zone is beyond the book, 4 none resting in the part the book covers; lots = resting now; ratio = the biggest resting box's
// level-row ratio (0.1, at least 0.1); pulled = big lots pulled in the last 10 min, filled = traded in the last 30 min
struct Liq { int st = 0; long long lots = 0; double ratio = 0; long long pulled = 0, filled = 0; double wall = 0, cov0 = 0, cov1 = 0; };   // (1.3.0) wall = the biggest resting box's middle price; cov0 / cov1 = the price range the column covers   // st 4 = none resting where the book reaches (the zone runs past its edge)
struct Read { bool ok = false; std::string why; double last = 0; long long t = 0; std::vector<Lvl> all; const Lvl* up = nullptr; const Lvl* dn = nullptr;
    Liq upL, dnL; double adr = 0;
    // (1.4.0) the Target: dir = Price Wave's hourly colour now (1 green, -1 red, 0 flat / unknown); tgt = the index in all of the nearest level with
    // stops that way (-1 none, why says so: "none left above (PDH taken 9:21 AM)"); sesL = the liquidity beyond each untaken session high / low (host,
    // the Liquidity column's post; key = sesKey)
    int dir = 0; int tgt = -1; std::string tgtWhy; std::map<long long, Liq> sesL; };
inline long long sesKey(long long t1, bool hi) { return t1 * 2 + (hi ? 1 : 0); }   // (1.2.0) the liquidity at Above / Below (was 1.1.0 upLiq / upLots / upX ...); (1.3.0) adr = the ADR the zones use (host)
inline Read cobLevels(const std::vector<Bar>& B, const std::vector<Sess>& S, double tick) {
    Read R; if (B.empty() || S.empty() || !(tick > 0)) { R.why = B.empty() ? "no candles" : S.empty() ? "no sessions" : "no tick"; return R; }
    const double e = tick * 0.5; const Bar& lb = B.back(); R.last = lb.c; R.t = lb.t;
    const long cur = S.back().day;   // the trading day of the newest session (the after-close hour still belongs to it)
    int pd = -1; for (int i = (int)S.size() - 1; i >= 0; --i) if (S[(size_t)i].kind == DAY && S[(size_t)i].day < cur) { pd = i; break; }
    auto add = [&](const std::string& nm, double px, bool hi, long long from) { Lvl v; v.nm = nm; v.px = px; v.hi = hi; v.from = from; R.all.push_back(v); };
    if (pd >= 0) { add("PDH", S[(size_t)pd].h, true, S[(size_t)pd].t1); add("PDL", S[(size_t)pd].l, false, S[(size_t)pd].t1); }
    if (S.back().kind == ASIA) {   // (1.8.0) in Asia the day before's London and Asia too: the newest day before this one, also when it had no Day session (Good Friday)
        long pv = -1; for (int i = (int)S.size() - 1; i >= 0 && pv < 0; --i) if (S[(size_t)i].day < cur) pv = S[(size_t)i].day;
        for (const Sess& p : S) if (pv >= 0 && p.day == pv && (p.kind == LONDON || p.kind == ASIA)) { add(priorName(p, true), p.h, true, p.t1); add(priorName(p, false), p.l, false, p.t1); } }
    for (const Sess& s : S) if (s.day == cur && s.done) { add(code(s, true), s.h, true, s.t1); add(code(s, false), s.l, false, s.t1); }
    for (Lvl& v : R.all) for (const Bar& b : B) { if (b.t <= v.from) continue; if (!(b.h > 0) || !(b.l > 0) || !std::isfinite(b.h) || !std::isfinite(b.l)) continue;
        if (v.hi ? b.h >= v.px + tick - e : b.l <= v.px - tick + e) { v.taken = b.t; break; } }
    for (const Lvl& v : R.all) { if (v.taken) continue;
        if (v.px > R.last) { if (!R.up || v.px < R.up->px) R.up = &v; } else { if (!R.dn || v.px > R.dn->px) R.dn = &v; } }
    R.ok = true; R.why = "ok"; return R; }
// (1.4.0, Rassul 2026-12-19 18:38 / 19:32 CT) the Target = the nearest level that still has its stops in the direction of the hourly colour (Price Wave's
// LRA_ALN1_<MKT>): up = Above, down = Below; none that way = "none left above (PDH taken 9:21 AM)" (the last level of that side taken); dir 0 = no Target
inline std::string hm12(long long t);
inline void setTarget(Read& R, int dir) {
    R.dir = dir > 0 ? 1 : dir < 0 ? -1 : 0; R.tgt = -1; R.tgtWhy.clear(); if (!R.ok || !R.dir) return;
    // as Above / Below (cobLevels), by index - a copy of a Read keeps it (up / dn point into the original's levels)
    for (size_t k = 0; k < R.all.size(); ++k) { const Lvl& v = R.all[k]; if (v.taken) continue;
        if (R.dir > 0 ? v.px > R.last : v.px <= R.last) { if (R.tgt < 0 || (R.dir > 0 ? v.px < R.all[(size_t)R.tgt].px : v.px > R.all[(size_t)R.tgt].px)) R.tgt = (int)k; } }
    if (R.tgt >= 0) return;
    const Lvl* last = nullptr; for (const Lvl& v : R.all) if (v.hi == (R.dir > 0) && v.taken && (!last || v.taken > last->taken)) last = &v;
    R.tgtWhy = std::string(R.dir > 0 ? "none left above" : "none left below") + (last ? " (" + last->nm + " taken " + hm12(last->taken) + ")" : std::string()); }

// ---- (1.1.0 / 1.2.0) the liquidity at a level --------------------------------------------------------------------------------------------
// The Liquidity column (lsLiquidityColumn 1.9.0+) on the same chart posts every box of its level strip (LRA_LQB_ "<ms>|<box>|<covered lo>|
// <covered hi>|<n>|<side 1 bids / 0 offers>,<box low>,<lots>,<ratio>,<pulled>,<filled>;..."): lots = big orders resting now; ratio = the box's
// big orders over the last hour as lot-seconds / the average box of its side within the column's span (exactly the ratio the column's level rows
// show); pulled = big lots cancelled there in the last 10 min; filled = big lots traded there in the last 30 min.
// (1.2.0, Rassul 2026-12-17 05:16 CT "are you looking for iqudity the way you look for it now for levels liquidity" -> "Column's way + 0.2 ADR")
// a level's zone = its own box and the boxes BEYOND it out to 0.2 ADR (Rassul 21:47 "are you giving .2 ADR allowance"): offers at / above a high
// above price, bids at / below a low under price - the stops side, as the column ties a box to a level. Read as the column reads its rows: the
// lots resting in the zone (summed), how much = the BIGGEST resting box's ratio (Light under 1.5x - the column shows no level row under 1.5x -,
// Moderate 1.5 - 3x, Heavy 3 - 4x, Very Heavy 4x+), then "filled N (30 min)" or "pulled N (10 min)" by the level
// strip's box rule with its windows (pulled 10 min, filled 30 min - review M2: not the column row's counts since a touch). The zone wholly outside
// the covered range = "beyond the book"; nothing resting = "no big offers / bids" ("... to the book's edge" when the zone runs past it); no post =
// nothing shown.
struct BookBox { int side = 0; double lo = 0; long long lots = 0; double ratio = 0; long long pulled = 0, filled = 0; };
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
    double n = 0; if (!num(f[1], K.bs) || !num(f[2], K.lo) || !num(f[3], K.hi) || !num(f[4], n) || !(K.bs > 0) || !(K.hi > K.lo) || n < 0 || n > 400 || n != std::floor(n)) { K.why = "garbled"; return false; }
    auto bad = [&](const char* why) { K.b.clear(); K.why = why; return false; };   // (review L9) nothing kept from a refused post
    size_t p = 0; while (p < rest.size()) { size_t q = rest.find(';', p); if (q == std::string::npos) q = rest.size(); const std::string it = rest.substr(p, q - p); p = q + 1;
        if ((double)K.b.size() >= n) return bad("garbled");
        if (std::count(it.begin(), it.end(), ',') == 2) return bad("old Liquidity column (needs 1.9.0+)");   // (review L8) a 1.8.0 post: side, box, lots
        double x[6]; size_t s0 = 0; int k = 0;   // (1.2.0) side, box low, lots, ratio, pulled, filled
        for (; k < 6; ++k) { const size_t c = k < 5 ? it.find(',', s0) : std::string::npos; if (k < 5 && c == std::string::npos) break;
            if (!num(it.substr(s0, k < 5 ? c - s0 : std::string::npos), x[k])) break;
            s0 = k < 5 ? c + 1 : it.size(); }
        if (k < 6 || (x[0] != 0 && x[0] != 1) || x[2] < 0 || x[2] > 1e9 || x[3] < 0 || x[3] > 1000 || x[4] < 0 || x[4] > 1e9 || x[5] < 0 || x[5] > 1e9) return bad("garbled");
        BookBox b; b.side = (int)x[0]; b.lo = x[1]; b.lots = (long long)x[2]; b.ratio = x[3]; b.pulled = (long long)x[4]; b.filled = (long long)x[5]; K.b.push_back(b); }
    if ((double)K.b.size() != n) return bad("garbled");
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
// (1.2.0) the zone on the book's box grid: a level above price = its box up to the box holding level + 0.2 ADR (offers); under price = the box
// holding level - 0.2 ADR up to its box (bids)
inline Liq liqAt(const Book& K, double px, bool above, double adr) {
    Liq o;
    if (!K.ok || !(adr > 0) || !std::isfinite(px) || !std::isfinite(adr) || !(K.bs > 0)) return o;
    const int side = above ? 0 : 1; const double w = LIQ_ADR * adr;
    auto box = [&](double p) { return std::floor(p / K.bs + 1e-9); };
    const double z0 = above ? box(px) : box(px - w), z1 = above ? box(px + w) : box(px), c0 = std::round(K.lo / K.bs), c1 = std::round(K.hi / K.bs) - 1;
    if (!(std::fabs(z0) < 1e15) || !(std::fabs(z1) < 1e15) || !(std::fabs(c0) < 1e15) || !(std::fabs(c1) < 1e15)) return o;
    o.cov0 = K.lo; o.cov1 = K.hi;
    if (z1 < c0 || z0 > c1) { o.st = 3; return o; }                    // wholly outside what the book covers
    double big = 0;
    for (const BookBox& x : K.b) { if (x.side != side) continue; const double i = std::round(x.lo / K.bs); if (i < z0 || i > z1) continue;
        o.lots = std::min<long long>(o.lots + x.lots, 1000000000LL); o.pulled = std::min<long long>(o.pulled + x.pulled, 1000000000LL); o.filled = std::min<long long>(o.filled + x.filled, 1000000000LL);
        if (x.lots > 0 && x.ratio > big) { big = x.ratio; o.wall = x.lo + K.bs / 2; } }
    o.st = o.lots > 0 ? 1 : (above ? z1 > c1 : z0 < c0) ? 4 : 2;   // (review L6) 4 = none in the part of the zone the book covers
    o.ratio = big > 0 ? std::max(0.1, std::round(big * 10.0) / 10.0) : 0; return o; }   // (review L5) never 0.0x for a box with a ratio
// (1.5.0) the Liquidity column's post from ANY chart of this symbol: the banner board key's prefix (bb::key without the bar size / chart) and
// the freshest post among the board entries (name, value) that carry it (stamp = the value's leading "<steady ms>|"); false = none
inline std::string bookPrefix(const std::string& sym) {
    std::string o = "LRA_LQB_";
    for (size_t i = 0; i < sym.size() && i < 24; ++i) { const char c = sym[i]; if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) o += c; }
    return o + "_"; }
inline bool pickBook(const std::vector<std::pair<std::string, std::string> >& env, const std::string& prefix, std::string& key, std::string& val) {
    long long best = -1; key.clear(); val.clear();
    if (prefix.size() <= 9) return false;   // "LRA_LQB__": no symbol
    for (const auto& kv : env) {
        if (kv.first.size() <= prefix.size() || kv.first.compare(0, prefix.size(), prefix) != 0 || kv.second.empty()) continue;
        const size_t bar = kv.second.find('|'); if (bar == std::string::npos || bar == 0 || bar > 19) continue;
        long long ms = 0; bool ok = true; for (size_t q = 0; q < bar; ++q) { const char c = kv.second[q]; if (c < '0' || c > '9') { ok = false; break; } ms = ms * 10 + (c - '0'); }
        if (!ok || ms <= best) continue;
        best = ms; key = kv.first; val = kv.second; }
    return best >= 0; }
// (1.5.0) the bar size in a board key ("LRA_LQB_6EH7_180_12345" -> 180; 0 = not readable)
inline long spbOfKey(const std::string& key, const std::string& prefix) {
    if (key.size() <= prefix.size()) { return 0; }
    long v = 0; size_t q = prefix.size();
    for (; q < key.size() && key[q] >= '0' && key[q] <= '9' && v < 1000000; ++q) v = v * 10 + (key[q] - '0');
    return q < key.size() && key[q] == '_' ? v : 0; }
// (1.5.0) the label beyond an ended session's untaken high / low, from its liquidity (nullptr = no book read): big orders resting = the size
// word + ratio and the lots ("Moderate 2.6x" / "74 bids"; offers red over a high, bids green under a low); none resting = "no big offers" /
// "no big bids" (grey); the zone beyond what the book covers = "beyond book" (grey); no book at all = nothing (was "Stops" until 1.4.0)
struct LabelLine { std::string s; unsigned col = 0; bool bold = false; };
inline const char* sizeWord(double r) { return r >= 4 ? "Very Heavy" : r >= 3 ? "Heavy" : r >= 1.5 ? "Moderate" : "Light"; }
inline std::vector<LabelLine> beyondLabel(const Liq* lq, bool hi) {
    std::vector<LabelLine> L; if (!lq) return L;
    const unsigned c3 = hi ? C_DN : C_UP;
    if (lq->st == 1) { char b1[64], b2[64];
        if (lq->ratio > 0) { std::snprintf(b1, sizeof b1, "%s %.1fx", sizeWord(lq->ratio), lq->ratio); LabelLine x; x.s = b1; x.col = c3; x.bold = true; L.push_back(x); }
        std::snprintf(b2, sizeof b2, "%lld %s", lq->lots, hi ? "offers" : "bids"); LabelLine y; y.s = b2; y.col = c3; y.bold = lq->ratio <= 0; L.push_back(y); }
    else if (lq->st == 2 || lq->st == 4) { LabelLine x; x.s = hi ? "no big offers" : "no big bids"; x.col = C_MUT; L.push_back(x); }
    else if (lq->st == 3) { LabelLine x; x.s = "beyond book"; x.col = C_MUT; L.push_back(x); }
    return L; }
// (1.2.0) the zone's state by the level strip's box rule (lvq): filled (big lots traded there in the last 30 min, at least as many as were
// pulled in the last 10 min), pulled (as many lots pulled as still rest), else filled if any traded; else none. (review M2) These are the strip's
// windows - not the column row's counts since its touch - so the text names the window: "filled 60 (30 min)", "pulled 80 (10 min)".
inline int liqState(const Liq& L) { return L.filled > 0 && L.filled >= L.pulled ? 2 : L.pulled > 0 && L.pulled >= L.lots ? 1 : L.filled > 0 ? 2 : 0; }   // (review L3) lvq's three branches
// the text pieces after the level: " · Heavy 120 offers (3.4x)?" / " · no big offers  ·  pulled 80 (10 min)" / " · beyond the book"
struct Piece { std::string s; unsigned col = 0; };
inline std::vector<Piece> liqPieces(const Liq& L, bool above) {
    std::vector<Piece> o;
    if (L.st == 0) return o;
    o.push_back(Piece{ "  \xB7  ", C_MUT });
    if (L.st == 3) { o.push_back(Piece{ "beyond the book", C_MUT }); return o; }
    if (L.st == 2 || L.st == 4) o.push_back(Piece{ std::string(above ? "no big offers" : "no big bids") + (L.st == 4 ? " to the book's edge" : ""), C_MUT });
    else { char b[96];
        if (L.ratio > 0) { std::snprintf(b, sizeof b, "%lld %s (%.1fx)?", L.lots, above ? "offers" : "bids", L.ratio); o.push_back(Piece{ std::string(sizeWord(L.ratio)) + " ", C_MUT }); }
        else std::snprintf(b, sizeof b, "%lld %s", L.lots, above ? "offers" : "bids");   // orders not yet an hour's worth of the column's count (just reloaded)
        o.push_back(Piece{ b, above ? C_DN : C_UP }); }
    const int ls = liqState(L);
    if (ls) { char b[64]; std::snprintf(b, sizeof b, "%s %lld (%s)", ls == 2 ? "filled" : "pulled", ls == 2 ? L.filled : L.pulled, ls == 2 ? "30 min" : "10 min"); o.push_back(Piece{ "  \xB7  ", C_MUT }); o.push_back(Piece{ b, C_TEXT }); }
    return o; }

// ---- layout (pixels; the host executes it) ---------------------------------------------------------------------------------------------------
static const int DAYS = 5, LINE_H = 13, TEXT_H = 12;
struct Prim { int k = 0; int x0 = 0, y0 = 0, x1 = 0, y1 = 0; unsigned col = 0; std::string s; bool bold = false; bool back = true; int pri = 9; };   // (1.3.1) pri: a text's priority (0 first)   // back: a text on a dark backing   // k: 0 fill, 1 text, 2 line, 3 framed box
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
    if (R.dir) {   // (1.4.0, Rassul 19:32 CT "just use target") one line: "Target", an arrow in the hourly's colour, the level, how far, its liquidity
        const Lvl* t = R.tgt >= 0 && R.tgt < (int)R.all.size() ? &R.all[(size_t)R.tgt] : nullptr; const bool up = R.dir > 0;
        std::string a, d; if (t) { a = t->nm + " " + px(t->px, dec); const double dv = t->px - R.last; d = std::string("  ") + (dv >= 0 ? "+" : "-") + px(std::fabs(dv), dec); } else a = R.tgtWhy;
        Liq lq = up ? R.upL : R.dnL; if (!t) lq.st = 0; const std::vector<Piece> pa = liqPieces(lq, up);
        int pwid = 0; for (const Piece& q : pa) pwid += textW(q.s);
        const int kw = textW("Target") + 10, aw = 12;
        const int w = std::max(textW(hd), kw + aw + textW(a) + (d.empty() ? 0 : textW(d)) + pwid) + 20, h = 2 * (LINE_H + 3) + 8;
        int l = cx - w / 2; if (l + w > maxR) l = maxR - w; if (l < minL) l = minL; if (l + w > maxR) return o;
        o.l = l; o.t = top; o.r = l + w; o.b = top + h; o.ok = true;
        Prim bg; bg.k = 3; bg.x0 = o.l; bg.y0 = o.t; bg.x1 = o.r; bg.y1 = o.b; bg.col = C_EDGE; o.P.push_back(bg);
        auto tt = [&](const std::string& s2, int x, int y, unsigned col, bool bold) { Prim q; q.k = 1; q.x0 = x; q.y0 = y; q.x1 = x + textW(s2); q.y1 = y + TEXT_H; q.col = col; q.s = s2; q.bold = bold; o.P.push_back(q); };
        tt(hd, o.l + (w - textW(hd)) / 2, o.t + 4, C_TEXT, true);
        const int y1 = o.t + 4 + LINE_H + 3; tt("Target", o.l + 10, y1, C_MUT, true);
        {   // the arrow (lines: the font has no arrow glyph), the hourly's colour
            const unsigned ac = up ? C_UP : C_DN; const int xm = o.l + 10 + kw + 4, ya = y1 + 1, yb = y1 + TEXT_H - 1;
            auto ln = [&](int x0, int y0, int x1, int y1b) { Prim q; q.k = 2; q.x0 = x0; q.y0 = y0; q.x1 = x1; q.y1 = y1b; q.col = ac; o.P.push_back(q); };
            ln(xm, ya, xm, yb); ln(xm + 1, ya, xm + 1, yb);
            if (up) { ln(xm, ya, xm - 4, ya + 4); ln(xm + 1, ya, xm + 5, ya + 4); } else { ln(xm, yb, xm - 4, yb - 4); ln(xm + 1, yb, xm + 5, yb - 4); } }
        int x = o.l + 10 + kw + aw; tt(a, x, y1, t ? C_STOPS : C_MUT, true); x += textW(a);
        if (!d.empty()) { tt(d, x, y1, C_MUT, false); x += textW(d); }
        for (const Piece& q : pa) { tt(q.s, x, y1, q.col, true); x += textW(q.s); }
        return o; }
    const std::string a = R.up ? R.up->nm + " " + px(R.up->px, dec) : std::string("none"), b = R.dn ? R.dn->nm + " " + px(R.dn->px, dec) : std::string("none");
    Liq lu = R.upL, ld = R.dnL; if (!R.up) lu.st = 0; if (!R.dn) ld.st = 0;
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

// (1.6.0) a zone's words (moved out of layout: the host measures them for the margin)
inline void zoneWords(const Liq& L, bool above, std::string& l1, std::string& l2) {
    l1.clear(); l2.clear();
    if (L.st == 1) { char b[96]; if (L.ratio > 0) std::snprintf(b, sizeof b, "%s %lld %s %.1fx?", sizeWord(L.ratio), L.lots, above ? "offers" : "bids", L.ratio); else std::snprintf(b, sizeof b, "%lld %s", L.lots, above ? "offers" : "bids"); l1 = b; }
    else l1 = std::string(above ? "no big offers" : "no big bids") + (L.st == 4 ? " to the book's edge" : "");
    { const int ls = liqState(L); if (ls) { char b[64]; std::snprintf(b, sizeof b, "%s %lld (%s)", ls == 2 ? "filled" : "pulled", ls == 2 ? L.filled : L.pulled, ls == 2 ? "30 min" : "10 min"); l2 = b; } }
}


// (review L2) the first session drawn in a pane this wide: the last DAYS trading days, fewer when the pane is too narrow for 40 px a candle
inline int shownFrom(const std::vector<Sess>& S, int paneW) {
    int from = firstShown(S); const int fit = std::max(1, (paneW - 64 - 16) / 40);
    if ((int)S.size() - from > fit) from = (int)S.size() - fit;
    return from; }
// the price range the pane shows (the axis scale() returns the same); pads make room for 2 label lines + Stops above, the same + 2 name rows below
struct Range { double lo = 0, hi = 0; bool ok = false; };
static const int PAD_TOP = 4 * LINE_H + 10, PAD_BOT = 4 * LINE_H + 2 * LINE_H + 14,   /* (1.4.0) + a line: the liquidity takes 2 where Stops took 1 */ READ_H = 3 * (LINE_H + 3) + 8, READ_PAD = READ_H + 8;   // READ_PAD: the read box above the candles
inline Range rangeOf(const std::vector<Sess>& S, int from, int paneH, bool withRead = true) {
    const int padTop = PAD_TOP + (READ_ON && withRead ? READ_PAD : 0);
    if (paneH < padTop + PAD_BOT + 120) paneH = padTop + PAD_BOT + 240;   // (1.3.0) a pane not measured yet (or tiny): never a range many times the candles
    Range g; double lo = 1e300, hi = -1e300; for (size_t i = (size_t)std::max(0, from); i < S.size(); ++i) { lo = std::min(lo, drawnL(S[i])); hi = std::max(hi, drawnH(S[i])); }
    if (!(hi >= lo) || !std::isfinite(lo) || !std::isfinite(hi)) return g;
    const double inner = (double)std::max(20, paneH - padTop - PAD_BOT), span = std::max(hi - lo, 1e-9), per = span / inner;
    g.lo = lo - PAD_BOT * per; g.hi = hi + padTop * per; g.ok = true; return g; }
// (1.3.0) the chart hooks from the host: Y = IRT's price -> pixel for the pane (getVerticalDrawPosition: the candles follow the axis when it is
// dragged or scrolled; the axis carries the prices, so no labels of our own); hiX = the mouse x (the candle under it is highlighted, -1 = none);
// zones = draw the read levels' liquidity zones (only on the live view)
// (1.3.1, Rassul 09:08 "the chart doesn't respond to the x axis") XS = a session's left / right pixel edges on IRT's time axis (false = not in view):
// each candle spans its own candles of the chart, so zoom / scroll / IRT's highlighter work as on the price chart
// (1.7.0) the liquidity lines: under = drawn over the candles and under the texts, keep = the space they take (a "DL<LL" moves off it), kept = out: where the candles, the
// texts and the read box ended up (the lines' names keep clear of them)
struct Area { int l = 0, t = 0, r = 0, b = 0; };
struct Chart { std::function<int(double)> Y; int hiX = -1; bool zones = true; std::function<bool(const Sess&, int&, int&)> XS; bool liq = false; std::vector<Prim> under; std::vector<Area> keep; std::vector<Area>* kept = nullptr; };
// the middle of a candle that spans a..b: its wick (the part in view when the middle is outside the pane) - as layout()
inline int midOf(int a, int b, int l, int r) { const int w = b - a, bw = std::max(2, w - std::min(12, (int)(w * 0.15))), mid = (a + b) / 2; return mid >= l && mid <= r ? mid : (std::max(l, mid - bw / 2) + std::min(r, mid + bw / 2)) / 2; }
inline unsigned mix(unsigned a, unsigned b, double t) {   // t of colour a over b (0x00RRGGBB)
    auto ch = [&](int sh) { const double x = t * (double)((a >> sh) & 0xFF) + (1 - t) * (double)((b >> sh) & 0xFF); return (unsigned)std::max(0.0, std::min(255.0, std::round(x))) << sh; };
    return ch(16) | ch(8) | ch(0); }
inline double wordShade(double r) { return r >= 4 ? 0.62 : r >= 3 ? 0.46 : r >= 1.5 ? 0.30 : 0.18; }   // the zone's shade by the size word
// the pane: one candle per session in a row from the left, the price labels on the left (none with the host's axis); textW = the host's text width (bold 10 pt)
template <class TW> inline std::vector<Prim> layout(const std::vector<Sess>& S, const View& v, TW textW, int* shownOut = nullptr, const Read* R = nullptr, const std::string& mkt = std::string(), Box* boxOut = nullptr, const Chart* ch = nullptr) {
    std::vector<Prim> P; if (S.empty() || v.r - v.l < 200 || v.b - v.t < 120) return P;
    const bool ax = ch && ch->Y;    // (1.3.0) IRT's price axis
    const bool tx = ax && ch->XS;   // (1.3.1) IRT's time axis: each candle spans its own candles of the chart
    const int padL = ax ? (tx ? 0 : 14) : 64, padR = 16;
    // the candles shown: idx = the session, gx0 / gx1 = its span, bw = its body's width
    std::vector<int> idx, gx0, gx1, gbw;
    if (tx) { for (int i = 0; i < (int)S.size(); ++i) { int a = 0, b = 0; if (!ch->XS(S[(size_t)i], a, b) || b <= a || b < v.l || a > v.r) continue;
            const int w = b - a; idx.push_back(i); gx0.push_back(a); gx1.push_back(b); gbw.push_back(std::max(2, w - std::min(12, (int)(w * 0.15)))); } }
    else { const int from = shownFrom(S, v.r - v.l), n0 = (int)S.size() - from; const int cw = std::max(40, std::min(80, (v.r - v.l - padL - padR) / std::max(1, n0)));
        for (int j = 0; j < n0; ++j) { const int x = v.l + padL + j * cw + cw / 2; idx.push_back(from + j); gx0.push_back(x - cw / 2); gx1.push_back(x + cw / 2); gbw.push_back(std::max(8, (int)(cw * 0.64))); } }
    const int n = (int)idx.size(); if (shownOut) *shownOut = n; if (!n) return P;
    Range g; { std::vector<Sess> V; for (int i : idx) V.push_back(S[(size_t)i]); g = rangeOf(V, 0, v.b - v.t, true); } if (!g.ok) return P;
    auto Y = [&](double p) { return ax ? ch->Y(p) : v.t + (int)std::lround((g.hi - p) / (g.hi - g.lo) * (double)(v.b - v.t)); };
    // each candle: its body (clipped to the pane) and its wick (the middle of its span, or of the part in view)
    std::vector<int> bl(n), br(n), cx(n);
    for (int j = 0; j < n; ++j) { const int mid = (gx0[j] + gx1[j]) / 2; bl[j] = std::max(v.l, mid - gbw[j] / 2); br[j] = std::min(v.r, mid + gbw[j] / 2); cx[j] = mid >= v.l && mid <= v.r ? mid : (bl[j] + br[j]) / 2; }
    // (1.3.0) the candle under the mouse: a faint band behind it
    if (ch && ch->hiX >= 0) for (int j = 0; j < n; ++j) { const int a = std::max(v.l, gx0[j]), b = std::min(v.r, gx1[j]); if (ch->hiX >= a && ch->hiX < b) { Prim q; q.k = 0; q.x0 = a + 2; q.x1 = b - 2; q.y0 = v.t; q.y1 = v.b; q.col = mix(C_MUT, C_BACK, 0.16); if (q.x1 > q.x0) P.push_back(q); } }
    std::vector<Prim> T;   // the texts, drawn after the candles with a dark backing, by priority (pri), none over another or over a candle
    // (1.3.0, Rassul 07:57 "I want to see the levels liquidity above or below the session highs and lows that is in the read") each read level: an amber
    // line from its session candle to the right; right of the newest candle its zone out to 0.2 ADR - offers red above a high, bids green below a low,
    // darker = heavier, the biggest resting wall a solid bar, the part past what the column covers outlined only; its label inside: "Heavy 140 bids 3.4x?",
    // "filled 40 (30 min)". The last price: a thin line right of the newest candle (its price goes on the axis, host).
    // (1.3.1) on the time axis the zones go in the chart's right margin (right of the last candle): they need 110 px of it
    if (ax && R && R->ok) {
        const int zx0 = gx1[(size_t)(n - 1)] + (tx ? 10 : 14), zx1 = v.r - 6; const bool room = ch->zones && !ch->liq && zx1 - zx0 >= 110;
        if (READ_ON) for (int side = 0; side < 2; ++side) { const Lvl* lv = side == 0 ? R->up : R->dn; if (!lv) continue;
            if (R->dir > 0 ? side != 0 : R->dir < 0 ? side != 1 : false) continue;   /* (1.4.0) with a Target: its line and zone only */
            const Liq& L = side == 0 ? R->upL : R->dnL; const bool above = side == 0;
            int src = -1; for (int j = 0; j < n; ++j) if (S[(size_t)idx[(size_t)j]].t1 == lv->from) { src = j; break; }
            const int xa = src >= 0 ? br[(size_t)src] + 2 : v.l + padL, y = Y(lv->px);
            if (y >= v.t && y <= v.b) { Prim q; q.k = 2; q.x0 = xa; q.x1 = room ? zx1 : v.r - 6; q.y0 = q.y1 = y; q.col = C_STOPS; if (q.x1 > q.x0) P.push_back(q); }
            if (!room || L.st == 0 || L.st == 3 || !(L.cov1 > L.cov0)) continue;
            const double w = LIQ_ADR * (R->adr > 0 ? R->adr : 0); if (!(w > 0)) continue;
            const double far = above ? lv->px + w : lv->px - w, c = above ? std::min(far, L.cov1) : std::max(far, L.cov0);
            const unsigned sc = above ? C_DN : C_UP;
            const int yf = Y(far), yc = Y(c), top = std::max(v.t, std::min(y, yf)), bot = std::min(v.b, std::max(y, yf));
            if (bot - top < 2) continue;
            if (L.st == 1 && (above ? c > lv->px : c < lv->px)) { Prim f; f.k = 0; f.x0 = zx0; f.x1 = zx1; f.y0 = std::max(v.t, std::min(y, yc)); f.y1 = std::min(v.b, std::max(y, yc)); f.col = mix(sc, C_BACK, wordShade(L.ratio)); if (f.y1 > f.y0) P.push_back(f); }
            { const unsigned oc = mix(sc, C_BACK, 0.55); auto ln = [&](int x0, int y0, int x1, int y1) { Prim q; q.k = 2; q.x0 = x0; q.y0 = y0; q.x1 = x1; q.y1 = y1; q.col = oc; P.push_back(q); };
              ln(zx0, top, zx1, top); ln(zx0, bot, zx1, bot); ln(zx0, top, zx0, bot); ln(zx1, top, zx1, bot); }
            if (L.st == 1 && L.wall > 0) { const int yw = Y(L.wall); if (yw > top && yw < bot) { Prim q; q.k = 0; q.x0 = zx0 + 1; q.x1 = zx1 - 1; q.y0 = yw - 1; q.y1 = yw + 1; q.col = sc; P.push_back(q); } }
            std::string l1, l2; zoneWords(L, above, l1, l2);
            const int ty1 = above ? y - 2 - (l2.empty() ? 1 : 2) * LINE_H : y + 3, ty2 = ty1 + LINE_H;
            { Prim q; q.k = 1; q.x0 = zx0 + 6; q.y0 = ty1; q.x1 = q.x0 + textW(l1); q.y1 = ty1 + TEXT_H; q.col = L.st == 1 ? sc : C_MUT; q.s = l1; q.bold = true; q.pri = 0; T.push_back(q); }
            if (!l2.empty()) { Prim q; q.k = 1; q.x0 = zx0 + 6; q.y0 = ty2; q.x1 = q.x0 + textW(l2); q.y1 = ty2 + TEXT_H; q.col = C_TEXT; q.s = l2; q.bold = true; q.pri = 0; T.push_back(q); } }
        { const Sess& s = S.back(); const int y = Y(R->last); if (y >= v.t && y <= v.b) { Prim q; q.k = 2; q.x0 = br[(size_t)(n - 1)] + 2; q.x1 = v.r; q.y0 = q.y1 = y; q.col = mix(drawnC(s) >= s.o ? C_UP : C_DN, C_BACK, 0.55); if (q.x1 > q.x0) P.push_back(q); } } }
    // the price labels (no grid): 5 round steps - (1.3.0) not with IRT's axis
    if (!ax) { const double span = g.hi - g.lo; double st = std::pow(10.0, std::floor(std::log10(span / 5))); for (double m : { 1.0, 2.0, 2.5, 5.0, 10.0 }) if (span / (st * m) <= 6) { st *= m; break; }
      for (double p = std::ceil(g.lo / st) * st; p <= g.hi; p += st) { const int y = Y(p); if (y < v.t + 6 || y > v.b - 6) continue;
          Prim q; q.k = 1; q.x0 = v.l + 4; q.y0 = y - TEXT_H / 2; q.x1 = v.l + padL - 6; q.y1 = q.y0 + TEXT_H; q.col = C_MUT; q.s = px(p, v.dec <= 2 ? 0 : v.dec - 1); if (st < 1) q.s = px(p, v.dec); q.pri = 0; P.push_back(q); } }
    auto text = [&](const std::string& s, int x, int yTop, unsigned col, bool bold, bool centre, int pri) { const int w = textW(s); Prim q; q.k = 1; q.x0 = centre ? x - w / 2 : x; q.y0 = yTop; q.x1 = q.x0 + w; q.y1 = yTop + TEXT_H; q.col = col; q.s = s; q.bold = bold; q.pri = pri; T.push_back(q); return w; };
    std::vector<Prim> O;   // (1.3.1) the candles' bodies and wicks: no text over them (but a letter inside its own body)
    for (int j = 0; j < n; ++j) { const int i = idx[(size_t)j]; const Sess& s = S[(size_t)i]; const bool up = drawnC(s) >= s.o; const unsigned col = up ? C_UP : C_DN; const int x = cx[(size_t)j], bw = br[(size_t)j] - bl[(size_t)j];
        // wick and body
        { Prim q; q.k = 0; q.x0 = x - 1; q.x1 = x + 1; q.y0 = Y(drawnH(s)); q.y1 = Y(drawnL(s)); q.col = col; P.push_back(q); O.push_back(q); }
        const int yo = Y(s.o), yc = Y(drawnC(s)); int bt = std::min(yo, yc), bb2 = std::max(yo, yc); if (bb2 - bt < 2) bb2 = bt + 2;
        { Prim q; q.k = 0; q.x0 = bl[(size_t)j]; q.x1 = br[(size_t)j]; q.y0 = bt; q.y1 = bb2; q.col = col; P.push_back(q); O.push_back(q); }
        // its letter: white inside the body when it fits, else beside it in the candle's colour
        if (bb2 - bt >= 15 && bw >= 12) { text(letter(s.kind), x, (bt + bb2) / 2 - TEXT_H / 2, C_WHITE, true, true, 0); T.back().back = false; }   // white on the body, no backing
        else text(letter(s.kind), br[(size_t)j] + 4 + textW(letter(s.kind)) / 2, (bt + bb2) / 2 - TEXT_H / 2, col, true, true, 0);
        // the name, and the date under a Day candle
        text(kindName(s.kind), x, v.b - 2 * LINE_H - 4, C_MUT, false, true, 3);
        if (s.kind == DAY) text(dayLabel(s.day), x, v.b - LINE_H - 2, C_MUT, false, true, 4);
        // penetrations: above the high (green), below the low (red); the second level under the first, without the prefix; Stops beyond them
        const Pen pn = pens(S, i, v.tick);
        for (int side = 0; side < 2; ++side) { const bool hi = side == 0; const std::vector<int>& L = hi ? pn.hi : pn.lo; const std::vector<std::string> lines = penLines(S, i, L, hi);
            const int n2 = (int)lines.size(); const unsigned c2 = hi ? C_UP : C_DN;
            const int edge = hi ? Y(drawnH(s)) - 3 : Y(drawnL(s)) + 3;   // the first text row's edge next to the candle
            int left = 0;
            if (n2) { const std::string pre = penPrefix(S, i, hi); const int w0 = textW(lines[0]); left = x - w0 / 2; const int pw = textW(pre);
                for (int k = 0; k < n2; ++k) { const int yTop = hi ? edge - (n2 - k) * LINE_H : edge + k * LINE_H;   // above: line 1 on top, line 2 next to the candle
                    if (k == 0) text(lines[0], left, yTop, c2, true, false, 2); else text(lines[k], left + pw, yTop, c2, true, false, 2); } }
            // (1.3.4, Rassul 2026-12-18 08:12 CT "the current session shouldn't indicate stops until it ends") Stops only on a session that has ended
            if (s.done && untaken(S, i, hi, v.tick)) {
                // (1.4.0, Rassul 17:46 CT "instead of saying stops , actually indicate the liqudity similar to the liquidity info we get from the lqiuidity
                // column profile", 21:20 "yes") the big orders resting beyond the level out to 0.2 ADR, the column's way (liqAt): "Moderate 2.6x" / "74 bids"
                // (bids green under a low, offers red over a high); nothing resting = "no big bids"; no post / beyond the book / scrolled back = "Stops"
                // (1.5.0, Rassul 18:38 "didnt we agree to have tha actual liquidity ... instead of saying stops") the label from beyondLabel: "beyond book"
                // where the book does not reach, nothing without a book (never "Stops")
                const Liq* lq = nullptr; if (READ_ON && R && !(ch && ch->liq)) { const auto it = R->sesL.find(sesKey(s.t1, hi)); if (it != R->sesL.end()) lq = &it->second; }
                const std::vector<LabelLine> L2 = beyondLabel(lq, hi);
                const int nl = (int)L2.size();
                for (int k = 0; k < nl; ++k) { const int yTop = hi ? edge - (n2 + nl - k) * LINE_H : edge + (n2 + k) * LINE_H; text(L2[(size_t)k].s, x, yTop, L2[(size_t)k].col, L2[(size_t)k].bold, true, 1); } } } }
    if (ch) P.insert(P.end(), ch->under.begin(), ch->under.end());   // (1.7.0) the liquidity lines: over the candles, under the texts and the read box
    // the Cob levels read: top centre over the candles in view (the band above them is kept free for it)
    Box bx; if (READ_ON && R && R->ok) { const int c = (std::max(v.l, gx0[0]) + std::min(v.r, gx1[(size_t)(n - 1)])) / 2; bx = readBox(*R, mkt, c, v.t + 3, v.l + 2, v.r - 2, v.dec, textW); if (!(bx.ok && bx.b <= v.b)) { Read S0 = *R; S0.upL = S0.dnL = Liq(); bx = readBox(S0, mkt, c, v.t + 3, v.l + 2, v.r - 2, v.dec, textW); }   /* (1.6.0) a narrow window: the levels without the liquidity words (the zone has them) - was no box at all */ if (!(bx.ok && bx.b <= v.b)) bx = Box(); }
    // (1.3.1) texts last, by priority (letters and the zones' words, Stops, the levels taken, the names, the dates): a text that leaves the pane,
    // or would sit over a text already placed, over another candle or under the read box, is not drawn (zoomed out: the dates go first)
    std::stable_sort(T.begin(), T.end(), [](const Prim& a, const Prim& b) { return a.pri < b.pri; });
    std::vector<Prim> K; auto hit = [](int ax0, int ay0, int ax1, int ay1, int bx0, int by0, int bx1, int by1) { return ax0 < bx1 && bx0 < ax1 && ay0 < by1 && by0 < ay1; };
    for (const Prim& q0 : T) { Prim q = q0;
        // (1.7.0) a level-taken text ("DL<LL") on a liquidity line moves outward, up to two rows, to the first free place
        if (ch && q.pri == 2 && !ch->keep.empty()) { const int h = q.y1 - q.y0; for (int d = 0; d <= 2 * LINE_H; ++d) { const int y = q0.y0 + (q0.col == C_UP ? -d : d); bool c = false;
                for (const Area& k : ch->keep) if (hit(q.x0 - 2, y + 1, q.x1 + 2, y + h, k.l, k.t, k.r, k.b)) { c = true; break; }
                if (!c) { q.y0 = y; q.y1 = y + h; break; } } }
        if (q.y0 < v.t || q.y1 > v.b || q.x0 < v.l || q.x1 > v.r) continue;
        const int rx0 = q.x0 - 2, rx1 = q.x1 + 2, ry0 = q.y0, ry1 = q.y1 + 1; bool ok = true;
        for (const Prim& k : K) if (hit(rx0, ry0, rx1, ry1, k.x0 - 2, k.y0, k.x1 + 2, k.y1 + 1)) { ok = false; break; }
        if (ok && q.back) for (const Prim& o : O) if (hit(rx0, ry0, rx1, ry1, o.x0, o.y0, o.x1, o.y1)) { ok = false; break; }
        if (ok && bx.ok && hit(rx0, ry0, rx1, ry1, bx.l, bx.t, bx.r, bx.b)) ok = false;
        if (!ok) continue;
        K.push_back(q);
        if (q.back) { Prim bk; bk.k = 0; bk.x0 = q.x0 - 2; bk.x1 = q.x1 + 2; bk.y0 = q.y0; bk.y1 = q.y1 + 1; bk.col = C_BACK; P.push_back(bk); }
        P.push_back(q); }
    if (bx.ok) { P.insert(P.end(), bx.P.begin(), bx.P.end()); if (boxOut) *boxOut = bx; }
    if (ch && ch->kept) { for (const Prim& o : O) ch->kept->push_back(Area{ o.x0, o.y0, o.x1 + 1, o.y1 + 1 }); for (const Prim& k : K) ch->kept->push_back(Area{ k.x0 - 2, k.y0 + 2, k.x1 + 2, k.y1 - 1 }); if (bx.ok) ch->kept->push_back(Area{ bx.l, bx.t, bx.r, bx.b }); }
    return P; }

// the status text (the host adds its own lines)
inline std::string statusText(const std::string& head, const std::string& mkt, int spb, const std::vector<Sess>& S, const Read& R, double tick) {
    std::string o = head + "\nMARKET," + mkt + "," + std::to_string(spb) + "\nSESSIONS," + std::to_string(S.size()) + "\n";
    const int dec = decimalsOf(tick);
    for (size_t i = S.size() > 9 ? S.size() - 9 : 0; i < S.size(); ++i) { const Sess& s = S[i]; const Pen p = pens(S, (int)i, tick);
        std::string ph, pl; for (int k : p.hi) ph += (ph.empty() ? "" : "+") + penName(S, (int)i, k, true); for (int k : p.lo) pl += (pl.empty() ? "" : "+") + penName(S, (int)i, k, false);
        char pr[160]; std::snprintf(pr, sizeof pr, "%.*f,%.*f,%.*f,%.*f", dec, s.o, dec, s.h, dec, s.l, dec, s.c);
        o += std::string("S,") + dayLabel(s.day) + "," + kindName(s.kind) + "," + pr + ",hi>" + (ph.empty() ? "-" : ph) + ",lo<" + (pl.empty() ? "-" : pl)
             + (untaken(S, (int)i, true, tick) ? ",H stops" : "") + (untaken(S, (int)i, false, tick) ? ",L stops" : "") + (s.done ? "" : ",running") + (longer(s) ? ",drawn to " + hm12(drawnEnd(s)) + " " + px(drawnC(s), dec) : std::string()) + "\n"; }
    auto pl = [dec](double v) { char b2[48]; std::snprintf(b2, sizeof b2, "%.*f", dec, v); return std::string(b2); };
    auto lq = [](const Liq& L) { char b[128]; const int ls = liqState(L); const char* sw = ls == 2 ? " filled" : ls == 1 ? " pulled" : "";
        if (L.st == 1 || ((L.st == 2 || L.st == 4) && ls)) std::snprintf(b, sizeof b, " (%lld lots %.1fx %s, pulled 10 min %lld, filled 30 min %lld%s)", L.lots, L.ratio, L.st == 1 ? (L.ratio > 0 ? sizeWord(L.ratio) : "no ratio yet") : L.st == 4 ? "none resting to the book's edge" : "none resting", L.pulled, L.filled, sw);
        else std::snprintf(b, sizeof b, "%s", L.st == 2 ? " (none in reach)" : L.st == 4 ? " (none to the book's edge)" : L.st == 3 ? " (beyond the book)" : "");
        return std::string(b); };
    if (R.ok) { o += "READ," + hm12(R.t) + ",last " + pl(R.last) + ",above " + (R.up ? R.up->nm + " " + pl(R.up->px) + lq(R.upL) : std::string("none")) + ",below " + (R.dn ? R.dn->nm + " " + pl(R.dn->px) + lq(R.dnL) : std::string("none")) + "\n";
        for (const Lvl& v : R.all) o += "LEVEL," + v.nm + "," + pl(v.px) + "," + (v.taken ? "taken " + hm12(v.taken) : std::string("stops")) + "\n";
        // (1.4.0) the Target and the session highs / lows' liquidity
        o += std::string("TARGET,") + (R.dir > 0 ? "hourly up" : R.dir < 0 ? "hourly down" : "no hourly (Above / Below shown)") + ","
             + (R.tgt >= 0 && R.tgt < (int)R.all.size() ? R.all[(size_t)R.tgt].nm + " " + pl(R.all[(size_t)R.tgt].px) : R.dir ? R.tgtWhy : std::string("-")) + "\n";
        for (const auto& kv : R.sesL) { const Liq& L = kv.second; char b[160]; std::snprintf(b, sizeof b, "SESLIQ,%s,%s,st %d,%lld lots,%.1fx\n", hm12(kv.first / 2).c_str(), (kv.first & 1) ? "high" : "low", L.st, L.lots, L.ratio); o += b; } }
    else o += "READ,none (" + R.why + ")\n";
    return o; }
}  // namespace ssn
#endif
