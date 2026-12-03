// SeqMarks.h 1.7.0 (2026-12-01, Rassul 07:28-08:04 CT "sr is a local stop run (sweep run) , but you need a burst , you need evidence of stops
// beting taken out", "for a local stop run , you only show the stop value if the bar is crossing the level", "no red close below the level's low and
// no green close above the levels high", "put a where thiere is absorbtion", "mark with an E", "okay build", 08:04 "Everything as agreed"):
//   SWEEP   a local sweep is the first break of an eligible ZigZag pivot, closed back across by a candle of the defender's colour within
//           LOCAL_RECLAIM (3) candles, and NO candle of the attacker's colour closes beyond the level before that reclaim (a red close under a
//           swept low / a green close over a swept high = a breakdown / breakout, nothing is drawn).
//   sr      only when the stops FIRED: a burst of LOCAL_X (1.0x normal) or more on a candle that CROSSES the swing level (trades on both sides
//           of it), between the break and the reclaim; drawn on that candle. A sweep without that burst draws no sr / r / h / hl / u / f.
//   A       absorption, on the reclaim candle: the push through the swing (the leg from the last opposite pivot to the reclaim) had A_DELTA
//           (2.0x) or more the attacker's net delta AND A_VOL (1.4x) or more the volume of the leg that made the swing - the side that ran
//           the swing traded hard into orders that held (54 sessions: ES 56%, NQ 58% turned, both halves; all sweeps ~50%).
//   E       exhaustion, on the reclaim candle: the push had 0 .. E_DELTA (0.5x) the attacker's net delta AND under E_VOL (0.5x) the volume of
//           the swing leg, OR the extreme was thin (volume within 1 tick of the sweep's extreme under THIN_X (0.5x) the extreme candle's
//           average volume per price). NOTE the 54-session test: the faded push turned 38% ES / 44% NQ (under the ~50% base) - drawn as
//           agreed, re-judged every night by lra.seq_learn.
//   strip   a local swing shows its stops' value only on a candle that crosses the swing level (key levels unchanged: 5 candles).
//   A / E are drawn before the other letters of their candle.
// SeqMarks.h 1.6.1 (2026-11-30, Rassul 17:38 CT "i want to make sure you also have F for fuel"): Src::fuel takes the level (k0, k, dir, px), so the
// local f is measured against the swing that was broken, from the break candle (before: the host knew only key-level runs - no f was ever drawn).
// SeqMarks.h 1.6.0 (2026-11-30, Rassul 17:27 CT on the drawn model "its right .. build"):
//   sr  a local run is now decided by STRUCTURE: the first break of an eligible ZigZag pivot and a candle of the defender's colour closing back
//       across it within LOCAL_RECLAIM (3) candles. The stops' burst is no longer asked: it is the run's strength, shown in the strip (a sweep
//       without stops is an sr over a blank strip). The sr is drawn on the BREAK candle.
//   sides: sell stops are read only under a LOW, buy stops only over a HIGH (sideName): a key-level run counts for the letters and the strip
//       only when its level name holds a level of that kind (PDL, ONL, LonLO, AsiaLO, PhrL, HrLO, VAL ... / PDH, ONH, LonHI, AsiaHI, PhrH, HrHI,
//       VAH ...). The Open and other names that are neither a high nor a low are no stop level.
// SeqMarks.h 1.5.0 (2026-11-30, Rassul 17:02-17:03 CT "why is there an R (reclaim) when the candle is red ?", "a reclaim must also consider
// color"): a RECLAIM is a candle that closes back across the level AND has the defender's colour - green (close above its open) after sell
// stops under a low, red after buy stops over a high. R, r and the close back that confirms a local sr all use it (recl). A red candle that
// dips a tick under the level and closes above it (ES 2026-11-30 7:30) is no reclaim; the next candle of the right colour closing across is.
// (1.4.3 also, Rassul 16:48 CT "there should be a clear step by step sequence of the stop run then the U otherwise it makes not sense , the u
// says the stop run is used up", "shouldnt they be part of the same downwave ?") U - the letter and the strip's - is a NEW PUSH of the same
// wave: the candle trades beyond every candle since the stops fired (a new low under a low, a new high over a high) on a burst under USED_X.
// A quiet candle after the turn, or one that does not extend the move, is no U.
// SeqMarks.h 1.4.3 (2026-11-30, Rassul 16:44-16:46 CT "i see a red U and a green U , which one is valid here ?", "fix"): fresh() - a key level
// counts as RUN only when price had not just been well beyond it: in the FRESH_N (5) candles before, no candle traded more than FRESH_X (1.0)
// x the average candle range (the 14 before) past the level on the stops' side. ES 2026-11-30 3:00 PM: the close flush fell 30 points through
// the prior hour high and crossed it again on the way back - "buy stops over PhrH", a red SR / U on a level that was never a high being tested.
// A second push a few ticks past a level that was poked 2 candles earlier (ES 2:51 PM over the Asia high) stays a run.
// SeqMarks.h 1.4.0 (2026-11-30, Rassul 14:47-16:12 CT "show ... the bursts that identify stop runs", "just show a strip below the indicator with
// values like 1.2", "what about filtering the display of stops only for the bars that are penetratign a level to reduce some noise", "ok lets go
// with your recommendation"): stopVal - the STOPS STRIP's value of a candle. A candle shows the stops' burst of a side (sell stops under a low,
// buy stops over a high) only while it TRADES BEYOND A BROKEN LEVEL of that side: a key price level a journal run crossed, or an eligible ZigZag
// pivot first broken, on that candle or up to STRIP_WIN (5) candles before; and only at STRIP_X (1.0) or more. Everything away from a level is blank.
// 1.3.0 (2026-11-30, Rassul 14:11-14:12 CT "why wouldn't the bright green be the hitback market ?", "yes .. lets make it simple like
// that"): BOTH hit backs are read straight off the pane's bars -
//   H / h   the BRIGHT bar (the candle's market delta x the normal for that time of day) on the defender's side at the host's threshold (1.9x)
//   HL / hl the DARK bar (bids net added - offers net added x normal) on the defender's side at 1.9x
// each on the first candle from the run (the break, for a swing) that trades at / beyond the level and meets it; once per run; letters only.
// The big-order hit back of 1.2.0 (hitX / liveRun) no longer makes a letter: the host shows its lots in the read box.
// 1.2.0 (2026-11-30, Rassul 12:50-12:53 CT "did you see hit back ?", "i need to know the hitback and how strong the hitback is for both
// stop runs and swing runs, this must clearly be indicated so we know the level is being bought and reclaimed with strength").
//   13:04 "no , just show h or hl and the highback should be mentioned in the read and the line"; 13:11 "just use 1.9 is almost double the average".
//   H / h  is now measured ON THE RUN ITSELF (before: only from the RTH session's running low / high): the defender's big market lots since the
//       run's extreme (the lowest low from the stops' candle on; highs mirrored) against the pushing side's, on HitBack.h's yardstick -
//       strength = min(ratio / H ratio, lots / H size), 1.0x = the study's full hit back. The LETTER prints once per run, with no number, on
//       the first candle where the strength reaches 1.0x. A weaker hit back has no letter: the host writes the strength of the read candle's
//       run in the line and the read (liveRun + hitX), "Hit back: 0.5x (1.0x)".
//   HL / hl: the host's threshold is a flat 1.9x on every market.
//   The local steps (h / hl / u / f) are looked for from the BREAK candle (before: from the sr candle, which hid every step that came before
//       the biggest burst - ES 2026-11-30 12:39: 370 lots bought at the low, the sr on the 12:42 reclaim candle).
//   A candle holding SR + R + H draws all three (the run, the reclaim and the hit back on ONE candle); every other candle keeps 2.
// 1.1.0 (2026-11-30, Rassul 11:40-12:00 CT "this is the type of sweep that i am looking to see if there was a local stop run and the
// process", "a moderate or higher burst stop run near a local pivot ... within 3 prior pivots", "use a small case sr", "it is conflicting with
// breakouts", "the nq has the right look. notice how it doesn't breakthrough and followthrough", "ok build ... small letter for the process as
// well ... major key levels with capital letters and minor with lower case"): the LOCAL sequence in lower case - sr / f / u / h / hl / r.
//   sr  price trades through an ELIGIBLE ZigZag pivot (the last pivot low; the one 2 back when it is lower than the last; the one 3 back when it
//       is lower than both - highs mirrored; 3-bar High / Low ZigZag: the leg turns when a candle takes out the 3 candles before it), the pivot
//       was not broken before, the stops' burst is LOCAL_X (1.0x normal) or more on a candle of the sweep (the candle before the break .. the
//       reclaim), and a candle CLOSES BACK across the pivot within LOCAL_RECLAIM (3) candles of the break - no follow-through. A break that keeps
//       going is a breakout: no letter. The sr is DECIDED at the reclaim candle's close and drawn on the candle of the burst (never before the
//       break); the reclaim candle gets r; f / u / h / hl as for a key level. No local letters while a key-level run of that direction is live.
// 1.0.0 (2026-11-30, Rassul 09:28-09:31 CT "i like to see the entire process like the SR the HL and when there are no more stops",
// "also F for fuel", "lets include H and R for reclaims", SR placement: "On the stops candle", 09:31 "go and make sure you design it right").
// The stop-run SEQUENCE on the Reversal Read's bars, SDK-free. One letter per step, on the candle where the step happened:
//   SR  the stops beyond a KEY PRICE level fired on this candle (lsSR's run through the level, Moderate+ against the typical key-level run)
//   F   big fuel: the losing side's lots traded beyond the level are 1.5x normal or more and under water
//   U   stops used up: after the run, the first push beyond the level whose burst of small orders is under 0.75x normal
//   H   the defender's big MARKET orders hit back (HitBack.h mark)
//   HL  hit back LIMIT: the defender's resting orders built (book pressure at the label threshold or more) on a candle trading at / beyond the level
//   R   reclaim: a candle that CLOSES back across the level that was run (the first, and one more if that reclaim was lost and made again)
// dir +1 = the bullish sequence (SELL stops under a low, then what the buyers did), -1 = the mirror. Local swing runs get NO letter (Rassul
// 2026-11-30 00:23 CT "you gave me lsr basically at every swing break"); the nightly keeps scoring them from the journal.
// Every step belongs to the newest run of its direction within WINDOW candles and prints ONCE per run, on the first candle that qualifies;
// nothing prints for a run once it is reclaimed and WINDOW candles have passed. marks(i) reads candles <= i only: a candle's letters are decided
// at its close, recorded by the host (Store) and redrawn from the record - no repaint. At most PER_CANDLE letters are DRAWN per candle (all are
// recorded), by priority SR > R > H > HL > U > F.
#pragma once
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "PressRead.h"

namespace sqm {
static const char* const VERSION = "1.10.0";   // (1.10.0, Rassul 2026-12-03 15:59 CT "even local stop runs like at these levels would be meaningfull", 16:11 "build" with the stop-run pane) FOCUS keeps the LOCAL swing runs again (sr / r / hl / u / f, lower case; no h, no local A / E); a local hl = the book HL of the key runs (run candle + 2); Emit.px = the run's level
// was VERSION = "1.9.1";   // (1.9.1, Rassul 2026-12-03 15:00 CT "is this a local stop run, did you take it out ?") FOCUS: SR only through a MAJOR stop level (majorLevel(): ON / London / Asia / prior day / prior full session / week / prior hour); VAL / VAH / DPoc / Open runs no longer print
// was VERSION = "1.9.0";   // (1.9.0, Rassul 2026-12-03 14:39-14:54 CT "i want to keep it more focused on the major stop runs", "how can we keep it focused to see stopruns that are being accumulated", "what about HL ?", "and U", "you can keep F", "ok.. build"; study claude.ai/artifact/TsQ2sjgtxz4epcpyB7gQPm: 1,353 first runs through PDH/PDL PFH/PFL ONH/ONL LonHI/LonLO, 7 markets, 58 sessions - stops fired then nothing 19% turned, A 43%, HL 55%, A + HL 81%, U 14% vs 50%, H 34% vs 28%) FOCUS mode (focus() = true): KEY levels only (no local sr / r / u / f / h / hl, no local A / E); A = the run candle's attackers A_X (2.0x) the 20 candles before AND it closed back inside the level; HL = the defender's resting orders net added (Src::bookx: book net / the mean |book net| of the 20 candles before) HL_X (1.9x)+ on the run candle or the HL_N (2) after; no H letter; U stays (drawn as a warning by the host); runState() = a run is bright once it has A or HL, grey before / without
// was VERSION = "1.8.0";   // (1.8.0, Rassul 2026-12-01 21:35-21:37 CT "lets also require the reclaim to be above the vwap for exhaustion (green bullish) and vice versa", "yes, for the E exhaution") the E needs its reclaim candle to CLOSE above the session VWAP (bullish) / below it (bearish); Src::vwap(k) <= 0 = unknown (the E is kept)
static const int FRESH_N = 10, FRESH_PUSH = 3, FRESH_RANGE_N = 14; static const double FRESH_X = 1.0;   // (1.4.3 / 1.5.1) see fresh()
static const double STRIP_X = 1.0;     // (1.4.0) the least burst the stops strip prints
static const int STRIP_WIN_LOCAL = 3;  // (1.5.0, Rassul 17:04 CT "for swring runs , 5 bar limit is a bit much .. limit it to 3") a swing pivot: 3 candles after the break
static const int STRIP_WIN = 5;        // (1.4.1, Rassul 2026-11-30 16:38-16:39 CT "isnt 8 candles a lot ?", "lets cap it to 5 candles") the strip follows a broken level for 5 candles after the break (the letters keep WINDOW)
static const double H_FULL_X = 1.0;    // (1.2.0) the full hit back (HitBack.h rule met on the run)
static const double H_CAP_X = 9.9;
static const double TYP_MAX_X = 10.0;   // (1.1.1) a run at or above this is not counted in the typical key-level run
static const double LOCAL_X = 1.0;      // (1.1.0) a local run needs this burst (x normal) on a candle of the sweep
static const int LOCAL_RECLAIM = 3, ZZ_BARS = 3, LOCAL_PIVOTS = 3;
static const double A_DELTA = 2.0, A_VOL = 1.4, E_DELTA = 0.5, E_VOL = 0.5, THIN_X = 0.5;   // (1.7.0) A / E (lra.seq_learn re-judges them nightly)
static const int WINDOW = 8;            // candles after the run in which its steps can print (HitBack.h H_CANDLES)
static const double FUEL_X = 1.5;       // Big fuel (TurnBox.h fuelWord)
static const double USED_X = 0.75;      // a push on a burst under this = the stops are used up (TurnBox.h)
static const double RUN_BURST = 1.5;    // lsSR's burst test (PressRead.h context)
static const int PER_CANDLE = 2;
static const int R_MAX = 2;             // reclaims shown per run: the first close back across the level, and one more after that reclaim was lost
static const size_t KEEP = 4000, TRIM_AT = 5000;
// (1.9.0) FOCUS mode (see VERSION): on by default; the legacy tests switch it off
inline bool& focus() { static bool f = true; return f; }
static const double A_X = 2.0, HL_X = 1.9; static const int HL_N = 2, NORM_N = 20, NORM_MIN = 5;
enum Code { SR = 0, R = 1, H = 2, HL = 3, U = 4, F = 5, A = 6, E = 7, NCODE = 8 };   // in order of priority
inline const char* name(int c, bool loc = false) { static const char* const n[NCODE] = { "SR", "R", "H", "HL", "U", "F", "A", "E" }; static const char* const m[NCODE] = { "sr", "r", "h", "hl", "u", "f", "A", "E" };   /* (1.7.0) A / E in capitals, as asked */
    return c >= 0 && c < NCODE ? (loc ? m[c] : n[c]) : ""; }
inline int codeOf(const std::string& s, bool* loc = nullptr) { for (int c = 0; c < NCODE; ++c) { if (s == name(c)) { if (loc) *loc = false; return c; } if (s == name(c, true)) { if (loc) *loc = true; return c; } } return -1; }

struct Mark { int code = 0; int dir = 0; long long v = 0; bool loc = false; };   // loc = the LOCAL sequence (lower case)   // v: SR = the level (ticks), F = the losing side's lots; 0 = none
inline bool operator==(const Mark& a, const Mark& b) { return a.code == b.code && a.dir == b.dir && a.loc == b.loc; }
struct Run { bool ok = false; double px = 0, rel = 0, x = 0; long long vol = 0; std::string lvl; };
struct Emit { int bar = -1; Mark m; double px = 0; };   // (1.10.0) px = the level of an SR / sr (the host records it as v)   // a letter for candle `bar` (<= the candle being decided: a local sr is drawn back on its burst candle)
inline long long xv(double x) { return std::max(1LL, (long long)std::llround(std::min(x, H_CAP_X) * 100.0)); }   // a strength as Mark.v (x100)
inline std::string label(const Mark& m) { return name(m.code, m.loc); }   // letters only (Rassul 13:04 "just show h or hl"); the strength stays in the record (v)

// (1.6.0) the level of a run's name that fits its side (side -1 = sell stops: a LOW; +1 = buy stops: a HIGH), "" = none
inline int levelKind(const std::string& t) {   // -1 a low, +1 a high, 0 neither
    auto ends = [&](const char* e) { const size_t n = std::char_traits<char>::length(e); return t.size() >= n && t.compare(t.size() - n, n, e) == 0; };
    if (t == "LL" || t == "PHL" || t == "AL") return -1;
    if (t == "LH" || t == "PHH" || t == "AH") return 1;
    if (ends("LO") || ends("Lo") || ends("Low")) return -1;
    if (ends("HI") || ends("Hi") || ends("High")) return 1;
    if (t.size() >= 3 && t.back() == 'L') return -1;
    if (t.size() >= 3 && t.back() == 'H') return 1;
    return 0;
}
// (1.9.1, Rassul 2026-12-03 15:00 CT on the 2:51 PM run under VAL "is this a local stop run, did you take it out ?") FOCUS: only the MAJOR
// stop levels - overnight, London, Asia, prior day, prior full session, prior / current week, prior hour; volume levels (VAL / VAH / DPoc /
// Open), hourly swings and options levels are not stop levels
inline bool majorLevel(const std::string& n) {
    static const char* const M[] = { "ONH", "ONL", "LonHI", "LonLO", "AsiaHI", "AsiaLO", "AH", "AL", "PDH", "PDL", "PFH", "PFL", "PWH", "PWL", "CWH", "CWL", "PhrH", "PhrL" };
    for (const char* m : M) if (n == m) return true;
    return false; }
inline std::string sideName(const std::string& raw, int side) {
    size_t a = 0;
    while (a <= raw.size()) { size_t b = raw.find_first_of("/+", a); if (b == std::string::npos) b = raw.size();
        std::string t = raw.substr(a, b - a); while (!t.empty() && t.back() == ' ') t.pop_back(); while (!t.empty() && t.front() == ' ') t.erase(t.begin());
        if (!prd::notPriceToken(t) && levelKind(t) == side && (!focus() || majorLevel(prd::levelName(t)))) return prd::levelName(t);
        a = b + 1; }
    return std::string();
}
// the key PRICE-level run ON the candle with time key `key` for sequence direction dir (+1 = sell stops under a low): the strongest journal run
// ending on that candle, burst RUN_BURST+ (lsSR), a price level (not a MenthorQ / VWAP-band name), at least minRel x the typical key-level run
// decided before the candle (the median of the price-level runs with burst 1x+, padded to 5 with KEY_TYP0) - PressRead.h context's own numbers.
inline Run keyRun(const std::vector<prd::KeyRun>& runs, long long key, int dir, double minRel, const std::function<bool(double)>* flt = nullptr) {   // (1.4.3) flt(px) false = that level is not a run on this candle
    Run out; if (dir == 0 || key <= 0) return out; const int want = dir > 0 ? -1 : 1;
    // (1.1.1) runs above TYP_MAX_X are left out of the typical run: a burst of 10x+ is a reading taken with no baseline (the candles right after a
    // restart, 2026-11-30 9:15: 15x - 48x) - with them in, the typical run was ~20x and every real run of the day failed the test (NQ 12:30 ONH, 2.3x)
    std::vector<double> kx; for (const prd::KeyRun& r : runs) if (r.end < key && r.x >= 1.0 && r.x < TYP_MAX_X && !prd::priceName(r.lvl).empty()) kx.push_back(r.x);
    while (kx.size() < 5) kx.push_back(prd::KEY_TYP0);
    const double kTyp = prd::median(kx); if (!(kTyp > 0)) return out;
    const prd::KeyRun* best = nullptr;
    for (const prd::KeyRun& r : runs) if (r.end == key && r.side == want && r.x >= RUN_BURST && !sideName(r.lvl, want).empty() && (!best || r.x > best->x) && (!flt || (*flt)(r.px))) best = &r;
    if (!best || best->x / kTyp < minRel - 1e-9) return out;
    out.ok = true; out.px = best->px; out.x = best->x; out.rel = best->x / kTyp; out.vol = best->vol; out.lvl = sideName(best->lvl, want); return out;
}

// (1.5.0) the reclaim candle: closes back across px in the defender's colour (Src::o = the open)
template <class Src>
inline bool recl(const Src& S, int j, int dir, double px) { return dir > 0 ? (S.c(j) > px && S.c(j) > S.o(j)) : (S.c(j) < px && S.c(j) < S.o(j)); }
// (1.4.3) does candle j extend the move past every candle a .. j - 1 (the same wave pushing on)?
template <class Src>
inline bool newExt(const Src& S, int a, int j, int dir) { for (int q = a; q < j; ++q) if (S.ok(q) && !(dir > 0 ? S.l(j) < S.l(q) : S.h(j) > S.h(q))) return false; return j > a; }
// (1.4.3) is the level at px a level price is REACHING on candle k (not one it just fell / rose through from far beyond)?
template <class Src>
inline bool fresh(const Src& S, int k, int dir, double px, int first) {
    double sum = 0; int n = 0; for (int j = k - 1; j >= first && j >= k - FRESH_RANGE_N; --j) if (S.ok(j)) { sum += S.h(j) - S.l(j); ++n; }
    if (n < 3 || !(sum > 0)) return true;
    const double tol = FRESH_X * sum / n;
    // (1.5.1, Rassul 2026-11-30 17:17 CT "why does 1:33 have 1.1 when it doesnt run an upwave high level ?" - ES crossed the hour high 7362.00
    // again 5 candles after trading 4 points above it) the level must be UNTOUCHED: the last FRESH_PUSH (3) candles are the push itself and
    // may poke up to tol beyond it; in the FRESH_N (10) candles before those, no candle traded beyond it at all
    for (int j = k - 1; j >= first && j >= k - FRESH_PUSH - FRESH_N; --j) { if (!S.ok(j)) continue;
        const double ex = dir > 0 ? px - S.l(j) : S.h(j) - px;
        if (ex > (j >= k - FRESH_PUSH ? tol : 1e-9)) return false; }
    return true;
}
inline bool bigFuel(long long lots, double pxLots, double norm, double close, int dir) {   // lots = the losing side's lots beyond the level; pxLots = sum lots x price
    if (lots <= 0 || !(norm > 0)) return false;
    const double avg = pxLots / (double)lots, under = dir > 0 ? close - avg : avg - close;
    return under > 0 && (double)lots / norm >= FUEL_X;
}

// Src: ok(k) candle known; c(k) / l(k) / h(k) close / low / high; run(k, dir) the key-level run on candle k; hl(k, dir) the defender's book
// pressure met on k; burst(k, dir) the stops' side burst on k (x normal, < 0 = unknown); hb(k, dir) the H mark on k; fuel(k0, k, dir) big fuel
// of the run of candle k0 as of candle k.
// (1.2.0) hlx(k, dir) = the defender's book pressure on k when it meets the label threshold (x normal), else 0; lots(k, dir, d, p, de, pe) =
// the big market lots of candle k: d / p the defender's / the pushing side's on the whole candle, de / pe after the candle's own low (dir +1) or
// high (dir -1) - false = not known; hRatio() / hLots() = HitBack.h's rule for the market.
// the hit back of a run whose stops fired on candle a, as of candle j (< 0 = not known); *ext = the candle of the run's extreme
template <class Src>
inline double hitX(const Src& S, int a, int j, int dir, int* ext = nullptr, long long* defOut = nullptr, long long* pushOut = nullptr) {
    if (j < a || !S.ok(a)) return -1.0;
    int e = a;
    for (int q = a + 1; q <= j; ++q) { if (!S.ok(q)) return -1.0; if (dir > 0 ? S.l(q) < S.l(e) : S.h(q) > S.h(e)) e = q; }
    long long d = 0, p = 0, de = 0, pe = 0; if (!S.lots(e, dir, d, p, de, pe)) return -1.0;
    long long def = de, push = pe;
    for (int q = e + 1; q <= j; ++q) { if (!S.lots(q, dir, d, p, de, pe)) return -1.0; def += d; push += p; }
    const double hr = S.hRatio(); const long long hl = S.hLots(); if (!(hr > 0) || hl <= 0) return -1.0;
    if (ext) *ext = e;
    if (defOut) *defOut = def;
    if (pushOut) *pushOut = push;
    return std::min((double)def / (double)std::max(1LL, push) / hr, (double)def / (double)hl);
}
// the ONE H of a run (stops on candle a, level px) as known at candle i: when = the candle whose close decides it, bar = the candle it is drawn on
struct Hit { bool ok = false; int bar = -1, when = -1; long long v = 0; };
template <class Src>
inline Hit hitOf(const Src& S, int a, int i, int dir, double px) {
    Hit out; int full = -1; (void)px;
    for (int j = a; j <= i && full < 0; ++j) { if (!S.ok(j)) continue; if (hitX(S, a, j, dir) >= H_FULL_X - 1e-9) full = j; }
    if (full >= 0) { out.ok = true; out.bar = full; out.when = full; out.v = xv(hitX(S, a, full, dir)); }
    return out;
}
// (1.9.0) the attackers' volume of candle k (sellers for dir +1 = sell stops under a low) x the mean of the NORM_N candles before; -1 = unknown
template <class Src>
inline double attX(const Src& S, int k, int dir, int first) {
    auto att = [&](int j) { return (double)(dir > 0 ? S.sell(j) : S.buy(j)); };
    double s = 0; int n = 0; for (int j = k - 1; j >= first && n < NORM_N; --j) if (S.ok(j)) { s += att(j); ++n; }
    if (n < NORM_MIN || !(s > 0)) return -1.0;
    return att(k) / (s / n);
}
template <class Src>
inline std::vector<Mark> marks(const Src& S, int i, int first, std::vector<Emit>* late = nullptr) {
    std::vector<Mark> out; if (i < first || !S.ok(i)) return out;
    auto add = [&](int code, int dir, long long v = 0) { Mark m; m.code = code; m.dir = dir; m.v = v; out.push_back(m); };
    for (int dir = 1; dir >= -1; dir -= 2) {
        int k = -1; Run Rn;
        for (int q = i; q >= first && q >= i - WINDOW; --q) { if (!S.ok(q)) continue; const Run r = S.run(q, dir); if (r.ok) { k = q; Rn = r; break; } }
        if (k < 0) continue;
        if (k == i) add(SR, dir);
        auto firstIs = [&](int code) -> bool {   // is candle i the FIRST of k..i that qualifies for the step
            for (int j = k; j <= i; ++j) { if (!S.ok(j)) continue; bool y = false;
                if (code == HL) y = S.hlx(j, dir) > 0 && (dir > 0 ? S.l(j) <= Rn.px : S.h(j) >= Rn.px);
                else if (code == H) y = S.hmx(j, dir) > 0 && (dir > 0 ? S.l(j) <= Rn.px : S.h(j) >= Rn.px);   // (1.3.0) the bright bar
                else if (code == F) y = S.fuel(k, j, dir, Rn.px);
                else if (code == U) { const double bx = j > k && (dir > 0 ? S.l(j) < Rn.px : S.h(j) > Rn.px) && newExt(S, k, j, dir) ? S.burst(j, dir) : -1.0; y = bx >= 0 && bx < USED_X; }
                if (y) return j == i; }
            return false; };
        // R: every close back across the level counts while the run is live - the first, and ONE more when that reclaim was lost (a later candle
        // closed beyond the level again) and price closes back across a second time (R_MAX per run)
        { int nR = 0; bool had = false, now = false;   // (1.5.0) had = this stay back across the level already has its R
          for (int j = k; j <= i; ++j) { if (!S.ok(j)) continue; const bool y = dir > 0 ? S.c(j) > Rn.px : S.c(j) < Rn.px; now = false;
              if (!y) had = false; else if (!had && nR < R_MAX && recl(S, j, dir, Rn.px)) { ++nR; had = true; now = true; }
              if (j == i && now) add(R, dir); } }
        (void)late;
        if (focus()) {   // (1.9.0) A on the run candle; HL = the first of the run candle .. HL_N after with the defender's book HL_X+; no H
            if (k == i) { const double ax = attX(S, k, dir, first); const bool back = dir > 0 ? S.c(k) > Rn.px : S.c(k) < Rn.px; if (ax >= A_X - 1e-9 && back) add(A, dir, xv(ax)); }
            if (i - k <= HL_N) { int f = -1; for (int j = k; j <= i && f < 0; ++j) if (S.ok(j) && S.bookx(j, dir) >= HL_X - 1e-9) f = j; if (f == i) add(HL, dir, xv(S.bookx(i, dir))); }
        } else {
        if (firstIs(H)) add(H, dir, xv(S.hmx(i, dir)));
        if (firstIs(HL)) add(HL, dir, xv(S.hlx(i, dir)));
        }
        if (firstIs(U)) add(U, dir);
        if (firstIs(F)) add(F, dir);
    }
    std::stable_sort(out.begin(), out.end(), [](const Mark& a, const Mark& b) { return a.code < b.code; });
    return out;
}
// ---- (1.1.0) the LOCAL sequence -------------------------------------------------------------------------------------------------------------
struct Piv { int bar = -1, side = 0, conf = -1; double px = 0; };   // side -1 = a pivot low, +1 = a pivot high; conf = the candle that confirmed it
template <class Src>
inline std::vector<Piv> pivots(const Src& S, int first, int last) {
    std::vector<Piv> out; int d = 0, ext = -1;
    for (int i = first + ZZ_BARS; i <= last; ++i) {
        bool whole = S.ok(i); for (int j = i - ZZ_BARS; j < i && whole; ++j) whole = S.ok(j);
        if (!whole) { d = 0; ext = -1; continue; }
        bool up = true, dn = true; for (int j = i - ZZ_BARS; j < i; ++j) { if (!(S.h(i) > S.h(j))) up = false; if (!(S.l(i) < S.l(j))) dn = false; }
        if (d == 0 || ext < 0) { d = up ? 1 : dn ? -1 : 0; ext = i; continue; }
        if (d > 0) { if (S.h(i) >= S.h(ext)) ext = i; if (dn && !up) { Piv p; p.bar = ext; p.side = 1; p.px = S.h(ext); p.conf = i; out.push_back(p); d = -1; ext = i; } }
        else { if (S.l(i) <= S.l(ext)) ext = i; if (up && !dn) { Piv p; p.bar = ext; p.side = -1; p.px = S.l(ext); p.conf = i; out.push_back(p); d = 1; ext = i; } }
    }
    return out;
}
struct LRun { bool ok = false, sr = false; int at = -1, brk = -1, ae = -1; double px = 0, x = 0; };   // (1.7.0) sr = the stops fired on a crossing candle; ae = A / E / -1   // at = the candle that carries sr; brk = the first break
// (1.7.0) the net delta of the attacker (sellers under a low: sell - buy) and the volume over candles a..b
template <class Src>
inline void legSum(const Src& S, int a, int b, int dir, double& pd, double& v) { pd = 0; v = 0; for (int j = std::max(a, 0); j <= b; ++j) { if (!S.ok(j)) continue; const double bu = (double)S.buy(j), se = (double)S.sell(j); pd += dir > 0 ? se - bu : bu - se; v += bu + se; } }
// (1.7.0) A / E of the sweep of pivot p broken at k, reclaimed at d: the swing leg = the candles after the opposite pivot before p up to p; the push =
// the candles after the last opposite pivot before the break up to the reclaim
template <class Src>
inline int aeOf(const Src& S, const std::vector<Piv>& PV, const Piv& p, int k, int d, int dir) {
    const int opp = -p.side; int a1 = -1, a2 = p.bar;
    for (const Piv& q : PV) { if (q.side != opp) continue; if (q.bar < p.bar) a1 = q.bar; else if (q.bar < k && q.conf <= d) a2 = q.bar; }
    if (a1 < 0) return -1;
    double pd1, v1, pd2, v2; legSum(S, a1 + 1, p.bar, dir, pd1, v1); legSum(S, a2 + 1, d, dir, pd2, v2);
    if (pd1 > 0 && v1 > 0) {
        if (pd2 >= A_DELTA * pd1 - 1e-9 && v2 >= A_VOL * v1 - 1e-9) return A;
        if (pd2 >= 0 && pd2 <= E_DELTA * pd1 + 1e-9 && v2 < E_VOL * v1) return E; }
    // thin extreme: the sweep's extreme candle traded little at its extreme
    int xj = -1; for (int j = k; j <= d; ++j) if (S.ok(j) && (xj < 0 || (dir > 0 ? S.l(j) < S.l(xj) : S.h(j) > S.h(xj)))) xj = j;
    if (xj >= 0) { const double ext = dir > 0 ? S.l(xj) : S.h(xj), per = S.vper(xj); const double near = S.vnear(xj, ext, 1);
        if (per > 0 && near >= 0 && near / 3.0 < THIN_X * per) return E; }
    return -1;
}
// (1.8.0) does candle j close on the side of the session VWAP that dir needs (above for bullish)? an unknown VWAP (<= 0) passes
template <class Src>
inline bool vwapSide(const Src& S, int j, int dir) { const double v = S.vwap(j); return !(v > 0) || (dir > 0 ? S.c(j) > v : S.c(j) < v); }
// the local run DECIDED on candle d (d = its reclaim candle) for sequence direction dir (+1 = sell stops under a pivot low); candles <= d only
template <class Src>
inline LRun localDecided(const Src& S, const std::vector<Piv>& PV, int d, int dir, int first) {
    LRun out; if (!S.ok(d)) return out; const int side = dir > 0 ? -1 : 1;
    for (int k = d; k >= first && k >= d - LOCAL_RECLAIM; --k) {
        if (!S.ok(k)) break;
        std::vector<const Piv*> P; for (size_t q = PV.size(); q-- > 0 && (int)P.size() < LOCAL_PIVOTS;) if (PV[q].side == side && PV[q].conf < k) P.push_back(&PV[q]);   // newest first
        for (size_t n = 0; n < P.size(); ++n) { const Piv& p = *P[n]; bool elig = true;
            for (size_t m = 0; m < n && elig; ++m) elig = dir > 0 ? p.px < P[m]->px : p.px > P[m]->px;
            if (!elig) continue;
            auto beyond = [&](int j) { return dir > 0 ? S.l(j) < p.px : S.h(j) > p.px; }; auto back = [&](int j) { return recl(S, j, dir, p.px); };   // (1.5.0) in the defender's colour
            bool clean = beyond(k); for (int j = p.bar + 1; j < k && clean; ++j) if (!S.ok(j) || beyond(j)) clean = false;
            if (!clean) continue;
            bool firstBack = back(d); for (int j = k; j < d && firstBack; ++j) if (!S.ok(j) || back(j)) firstBack = false;
            if (!firstBack) continue;
            bool attacked = false; for (int j = k; j < d && !attacked; ++j) attacked = dir > 0 ? (S.c(j) < p.px && S.c(j) < S.o(j)) : (S.c(j) > p.px && S.c(j) > S.o(j));
            if (attacked) continue;   // (1.7.0) a red close under the swept low (green over a high) = a breakdown, not a sweep
            int bj = -1; double bx = 0; for (int j = k; j <= d; ++j) { if (!S.ok(j)) continue; const bool cross = dir > 0 ? (S.h(j) >= p.px && S.l(j) < p.px) : (S.l(j) <= p.px && S.h(j) > p.px);
                const double x = cross ? S.burst(j, dir) : 0.0; if (x >= LOCAL_X - 1e-9 && x > bx) { bx = x; bj = j; } }
            out.ok = true; out.brk = k; out.sr = bj >= 0; out.at = bj >= 0 ? bj : k; out.px = p.px; out.x = bx; out.ae = aeOf(S, PV, p, k, d, dir); return out; }
    }
    return out;
}
// Everything decided at candle i: the key-level letters of candle i (marks) and the local letters - the sr (on its burst candle) with its r on
// the reclaim candle i and any f / u / h / hl of the candles in between, then the later steps of a live local run on their own candles.
template <class Src>
inline std::vector<Emit> decideAt(const Src& S, int i, int first) {
    std::vector<Emit> out; if (i < first || !S.ok(i)) return out;
    { std::vector<Emit> lt; for (const Mark& m : marks(S, i, first, &lt)) { Emit e; e.bar = i; e.m = m; out.push_back(e); } out.insert(out.end(), lt.begin(), lt.end()); }
    const std::vector<Piv> PV = pivots(S, first, i);
    for (int dir = 1; dir >= -1; dir -= 2) {
        bool keyLive = false; for (int q = i; q >= first && q >= i - WINDOW && !keyLive; --q) if (S.ok(q) && S.run(q, dir).ok) keyLive = true;
        if (keyLive) continue;
        int d = -1; LRun L;
        for (int q = i; q >= first && q >= i - WINDOW; --q) { if (!S.ok(q)) continue; const LRun r = localDecided(S, PV, q, dir, first); if (r.ok) { d = q; L = r; break; } }
        if (d < 0 || i - L.at > WINDOW) continue;
        auto add = [&](int bar, int code, long long v = 0) { Emit e; e.bar = bar; e.m.code = code; e.m.dir = dir; e.m.loc = true; e.m.v = v; out.push_back(e); };
        auto firstOf = [&](int code) -> int {   // the first candle of L.brk..i that qualifies for the step (-1 none)   (1.2.0: from the break)
            for (int j = L.brk; j <= i; ++j) { if (!S.ok(j)) continue; bool y = false;
                if (code == HL) y = focus() ? (j - L.at <= HL_N && j >= L.at && S.bookx(j, dir) >= HL_X - 1e-9) : S.hlx(j, dir) > 0 && (dir > 0 ? S.l(j) <= L.px : S.h(j) >= L.px);   // (1.10.0) focus: the book HL of the key runs
                else if (code == H) y = !focus() && S.hmx(j, dir) > 0 && (dir > 0 ? S.l(j) <= L.px : S.h(j) >= L.px);   // (1.3.0) the bright bar; (1.10.0) no h in focus
                else if (code == F) y = S.fuel(L.brk, j, dir, L.px);
                else if (code == U) { const double bx = j > L.brk && (dir > 0 ? S.l(j) < L.px : S.h(j) > L.px) && newExt(S, L.brk, j, dir) ? S.burst(j, dir) : -1.0; y = bx >= 0 && bx < USED_X; }
                if (y) return j; }
            return -1; };
        if (!focus() && d == i && L.ae >= 0 && (L.ae != E || vwapSide(S, i, dir))) add(i, L.ae);   // (1.10.0) no local A / E in focus   // (1.7.0) A / E on the reclaim candle; (1.8.0) the E only with the reclaim closed on the right side of the session VWAP
        if (!L.sr) continue;   // (1.7.0) no stops fired on a crossing candle: no stop-run letters
        if (d == i) { add(L.at, SR); out.back().px = L.px; add(i, R);
            for (int code : { H, HL, U, F }) { const int j = firstOf(code); if (j >= 0) add(j, code, code == HL ? xv(S.hlx(j, dir)) : code == H ? xv(S.hmx(j, dir)) : 0); } }
        else { for (int code : { H, HL, U, F }) if (firstOf(code) == i) add(i, code, code == HL ? xv(S.hlx(i, dir)) : code == H ? xv(S.hmx(i, dir)) : 0);
            int nR = 1; bool had = true, now = false;   // a second r when the reclaim was lost and made again
            for (int j = d + 1; j <= i; ++j) { if (!S.ok(j)) continue; const bool y = dir > 0 ? S.c(j) > L.px : S.c(j) < L.px; now = false;
                if (!y) had = false; else if (!had && nR < R_MAX && recl(S, j, dir, L.px)) { ++nR; had = true; now = true; }
                if (j == i && now) add(i, R); } }
    }
    return out;
}
// (1.4.0) the eligible pivots FIRST broken on candle k for direction dir (the local rule's break, no burst / reclaim asked): their prices
template <class Src>
inline void localBreaks(const Src& S, const std::vector<Piv>& PV, int k, int dir, std::vector<double>& out) {
    if (!S.ok(k)) return;
    const int side = dir > 0 ? -1 : 1;
    std::vector<const Piv*> P; for (size_t q = PV.size(); q-- > 0 && (int)P.size() < LOCAL_PIVOTS;) if (PV[q].side == side && PV[q].conf < k) P.push_back(&PV[q]);   // newest first
    for (size_t n = 0; n < P.size(); ++n) { const Piv& p = *P[n]; bool elig = true;
        for (size_t m = 0; m < n && elig; ++m) elig = dir > 0 ? p.px < P[m]->px : p.px > P[m]->px;
        if (!elig) continue;
        auto beyond = [&](int j) { return dir > 0 ? S.l(j) < p.px : S.h(j) > p.px; };
        bool clean = beyond(k); for (int j = p.bar + 1; j < k && clean; ++j) if (!S.ok(j) || beyond(j)) clean = false;
        if (clean) out.push_back(p.px); }
}
// (1.4.0) the stops strip: the burst of direction dir's stops on candle i when the candle trades beyond a broken level of that side, else 0.
// PV = pivots(S, first, last) of the whole series (a pivot is used only from its confirming candle on: nothing later is read).
// Src::levels(k, dir, out) = the key price levels a journal run of that side crossed on candle k; Src::runx(k, dir) = the biggest burst of those runs (0 none).
template <class Src>
inline double stopVal(const Src& S, const std::vector<Piv>& PV, int i, int dir, int first) {
    if (i < first || !S.ok(i)) return 0.0;
    double bx = S.burst(i, dir); if (!(bx >= 0) || bx >= TYP_MAX_X) bx = 0;
    { const double rx = S.runx(i, dir); if (rx > bx) bx = rx; }   // (1.4.3) a key-level run on the candle: its own burst (what the SR letter is judged on), so the strip and the letter agree
    if (!(bx >= STRIP_X - 1e-9)) return 0.0;
    std::vector<double> L;
    for (int q = i; q >= first && q >= i - STRIP_WIN; --q) { if (!S.ok(q)) break;
        L.clear(); S.levels(q, dir, L);
        for (double px : L) if (dir > 0 ? S.l(i) < px : S.h(i) > px) return bx;
        if (i - q <= STRIP_WIN_LOCAL) { L.clear(); localBreaks(S, PV, q, dir, L);   // (1.7.0) a swing: only the candle that CROSSES it
            for (double px : L) if (dir > 0 ? (S.h(i) >= px && S.l(i) < px) : (S.l(i) <= px && S.h(i) > px)) return bx; } }   // (1.4.2) a close back no longer ends it: a level lost again trades through the same stops (ES 2026-11-30 7:30 reclaimed, 7:36 lost)
    return 0.0;
}
// (1.4.2, Rassul 2026-11-30 16:41-16:42 CT "used up will be identified with a blank ... so then put a a U in the strip right ?") the strip's U:
// candle i still trades beyond a level broken up to STRIP_WIN candles BEFORE it, the stops of that side FIRED on
// an earlier candle of the break (a strip value, STRIP_X+) and candle i's own burst is under USED_X (0.75, the U letter's rule).
template <class Src>
inline bool stopUsed(const Src& S, const std::vector<Piv>& PV, int i, int dir, int first) {
    if (i < first || !S.ok(i)) return false;
    const double bx = S.burst(i, dir);
    if (!(bx >= 0 && bx < USED_X) || S.runx(i, dir) >= STRIP_X - 1e-9) return false;
    std::vector<double> L;
    for (int q = i - 1; q >= first && q >= i - STRIP_WIN; --q) { if (!S.ok(q)) break;
        L.clear(); S.levels(q, dir, L); if (i - q <= STRIP_WIN_LOCAL) localBreaks(S, PV, q, dir, L);
        for (double px : L) { if (!(dir > 0 ? S.l(i) < px : S.h(i) > px)) continue;
            int f = -1;   // the newest candle of this break on which the stops fired
            for (int j = i - 1; j >= q && f < 0; --j) { const double x = S.burst(j, dir); if (((x >= STRIP_X - 1e-9 && x < TYP_MAX_X) || S.runx(j, dir) >= STRIP_X - 1e-9) && (dir > 0 ? S.l(j) < px : S.h(j) > px)) f = j; }
            if (f >= 0 && newExt(S, f, i, dir)) return true; } }
    return false;
}
// the U the strip PRINTS: the first candle of a used-up stretch only (a U on every quiet candle beyond the level is noise)
template <class Src>
inline bool stopUsedFirst(const Src& S, const std::vector<Piv>& PV, int i, int dir, int first) { return stopUsed(S, PV, i, dir, first) && !stopUsed(S, PV, i - 1, dir, first); }
// (1.2.0) the run the read's candle i belongs to (for the hit back in the line and the read): the newest key-level run within WINDOW, else the
// newest decided local run; of the two directions the later one. a = the candle the hit back is measured from; rec = closed back by i.
struct Live { bool ok = false, loc = false, rec = false; int dir = 0, a = -1; double px = 0; };
template <class Src>
inline Live liveRun(const Src& S, int i, int first) {
    Live best; if (i < first || !S.ok(i)) return best;
    const std::vector<Piv> PV = pivots(S, first, i);
    for (int dir = 1; dir >= -1; dir -= 2) { Live v;
        for (int q = i; q >= first && q >= i - WINDOW; --q) { if (!S.ok(q)) continue; const Run r = S.run(q, dir); if (r.ok) { v.ok = true; v.a = q; v.px = r.px; break; } }
        if (!v.ok) for (int q = i; q >= first && q >= i - WINDOW; --q) { if (!S.ok(q)) continue; const LRun r = localDecided(S, PV, q, dir, first); if (r.ok) { if (i - r.at <= WINDOW) { v.ok = true; v.loc = true; v.a = r.brk; v.px = r.px; } break; } }
        if (!v.ok) continue;
        v.dir = dir; for (int j = v.a; j <= i && !v.rec; ++j) if (S.ok(j) && recl(S, j, dir, v.px)) v.rec = true;
        if (!best.ok || v.a > best.a) best = v; }
    return best;
}
// the letters DRAWN on a candle: the first PER_CANDLE by priority (the record keeps all)
inline std::vector<Mark> drawn(std::vector<Mark> v) {
    if (focus()) {   // (1.9.0) key-level letters only, no H / E; up to 3: SR > A > HL > R > U > F
        std::vector<Mark> w; for (const Mark& m : v) if (m.code != H && m.code != E && !(m.loc && m.code == A)) w.push_back(m);   // (1.10.0) local letters back (lower case)
        auto rk = [](int c) { return c == SR ? 0 : c == A ? 1 : c == HL ? 2 : c == R ? 3 : c == U ? 4 : 5; };
        std::stable_sort(w.begin(), w.end(), [&](const Mark& a, const Mark& b) { return a.loc != b.loc ? !a.loc : rk(a.code) < rk(b.code); });   // key letters first
        if (w.size() > 3) w.resize(3);
        return w; }
    std::stable_sort(v.begin(), v.end(), [](const Mark& a, const Mark& b) { const bool ea = a.code == A || a.code == E, eb = b.code == A || b.code == E; if (ea != eb) return ea;   // (1.7.0) A / E first
        return a.loc != b.loc ? !a.loc : a.code < b.code; });   // (1.1.0) key-level letters first
    int n = PER_CANDLE; if (v.size() >= 3 && v[0].code == SR && v[1].code == R && v[2].code == H && v[0].loc == v[1].loc && v[1].loc == v[2].loc) n = 3;   // (1.2.0) the run, its reclaim and its hit back on one candle
    if ((int)v.size() > n) v.resize((size_t)n);
    return v;
}

// (1.9.0) the run a candle's letter of direction dir belongs to, from the record: get(q) = the letters of candle q (nullptr = none).
// 1 = bright (an A or HL of dir on the run's SR candle .. HL_N after), 0 = grey, -1 = no key-level SR of dir within WINDOW candles before i
template <class G>
inline int runState(const G& get, int i, int dir, int lo) {
    for (int q = i; q >= lo && q >= i - WINDOW; --q) { const std::vector<Mark>* v = get(q); if (!v) continue; bool sr = false;
        for (const Mark& m : *v) if (m.code == SR && m.dir == dir) sr = true;
        if (!sr) continue;
        for (int j = q; j <= q + HL_N; ++j) { const std::vector<Mark>* w = get(j); if (!w) continue; for (const Mark& m : *w) if (m.dir == dir && (m.code == A || m.code == HL)) return 1; }
        return 0; }
    return -1;
}
// ---- the record: RevRead\sqm-<MKT>-<spb>.txt   "SQM|1" / "W|<key>" (every candle up to it is decided) / "<key>|<code>|<dir>[|<v>]" ----
struct Store { std::map<long long, std::vector<Mark> > m; long long water = 0; };
inline bool num(const std::string& t, long long& v) { if (t.empty() || t.size() > 18) return false; char* e = nullptr; const long long x = std::strtoll(t.c_str(), &e, 10); if (!e || *e) return false; v = x; return true; }
inline Store load(const std::string& text, long long* bad = nullptr) {
    Store S; long long nb = 0; size_t p = 0; bool head = false;
    while (p < text.size()) { size_t q = text.find('\n', p); if (q == std::string::npos) q = text.size(); std::string ln = text.substr(p, q - p); p = q + 1;
        if (!ln.empty() && ln.back() == '\r') ln.pop_back();
        if (ln.empty()) continue;
        if (!head) { if (ln != "SQM|1") { if (bad) *bad = 1; return Store(); } head = true; continue; }
        const size_t a = ln.find('|'); if (a == std::string::npos) { ++nb; continue; }
        const std::string f0 = ln.substr(0, a), rest = ln.substr(a + 1); long long k = 0;
        if (f0 == "W") { if (num(rest, k)) { if (k > S.water) S.water = k; } else ++nb; continue; }
        const size_t b = rest.find('|'); long long d = 0, val = 0; bool lc = false; const int code = b == std::string::npos ? -1 : codeOf(rest.substr(0, b), &lc);
        std::string ds = b == std::string::npos ? std::string() : rest.substr(b + 1), vs; const size_t c2 = ds.find('|');
        if (c2 != std::string::npos) { vs = ds.substr(c2 + 1); ds = ds.substr(0, c2); }
        if (!num(f0, k) || k <= 0 || code < 0 || !num(ds, d) || (d != 1 && d != -1) || (c2 != std::string::npos && (!num(vs, val) || val < 0))) { ++nb; continue; }
        Mark m; m.code = code; m.dir = (int)d; m.v = val; m.loc = lc; std::vector<Mark>& v = S.m[k]; if (std::find(v.begin(), v.end(), m) == v.end()) v.push_back(m); }
    if (bad) *bad = nb;
    return S;
}
inline std::string dump(const Store& S) {
    std::string o = "SQM|1\nW|" + std::to_string(S.water) + "\n";
    for (const auto& kv : S.m) for (const Mark& m : kv.second) o += std::to_string(kv.first) + "|" + name(m.code, m.loc) + "|" + std::to_string(m.dir) + (m.v > 0 ? "|" + std::to_string(m.v) : std::string()) + "\n";
    return o;
}
inline void trim(Store& S) { if (S.m.size() <= TRIM_AT) return; while (S.m.size() > KEEP) S.m.erase(S.m.begin()); }
// decide candle `key` (newer than the watermark only): its marks join the record; -> true when the record changed
inline bool decide(Store& S, long long key, const std::vector<Mark>& v) {
    if (key <= S.water) return false;
    S.water = key;
    if (!v.empty()) { std::vector<Mark>& t = S.m[key]; for (const Mark& m : v) if (std::find(t.begin(), t.end(), m) == t.end()) t.push_back(m); trim(S); }
    return true;
}
// (1.1.0) a letter decided now for an EARLIER candle (a local sr on its burst candle): added once, never removed; -> true when it was new
inline bool addLate(Store& S, long long key, const Mark& m) {
    if (key <= 0) return false;
    std::vector<Mark>& t = S.m[key];
    if (std::find(t.begin(), t.end(), m) != t.end()) return false;
    t.push_back(m); return true;
}
}  // namespace sqm
