// HodLodStops.h 1.1.0 (2026-11-26 17:21 CT, Rassul "make the updates whatever you can and build": 17:11-17:14 "indicate on a level that is drawn on a chart
// whether it was swept already or not ... a swept badge in the center of the level", "if a level has not been swept, it can say stops. also the next line should also
// mention if the level was swept already or not" -> chips() + status(); 17:19-17:21 Asia = 6:00 PM - 2:00 AM CT "yes" -> Asia forms at 2:00 AM (was 1:00))
// 1.0.0 (2026-11-26 16:14 CT, Rassul "ok.. this looks good .. build") - the SDK-free STOPS RESTING / STOPS RUN section of
// lsHodLod 2.55.0, to the right of the HOD / LOD box (Linux-tested). Requests (CT, 2026-11-26): 15:53 "a section that identifies the levels
// that were already swept"; 16:00 "my intention is to identify highs and lows that have had their stops run"; 16:02 "switch positions so
// resting is on top"; 16:09 "stops run should be below the divider"; 16:11 no held / back ("once it is in the stops run, it means the level
// was broken"); 16:12 "if there are more levels that get taken make sure there is space". Mockup: StopsBusy-mockup.html.
//   Levels = the HIGHS and LOWS where stops sit (from the chart's LRA-KeyLevels file): session PhrH / PhrL, ONH / ONL, LonHI / LonLO, AsiaHI /
//   AsiaLO; daily PDH / PDL, PFH / PFL; weekly PWH / PWL, CWH / CWL. Volume / gamma levels are left out (no stop pool behind them).
//   RUN = a bar after the level formed traded at least 1 tick THROUGH it (high >= level + 1 tick; low <= level - 1 tick). A level formed in a
//   window counts only after the window: Asia after 2:00 AM (1.1.0; was 1:00), London after 7:30 AM (or the open if earlier), the pre-open hour and the overnight
//   from the RTH open. Prior-day and weekly levels count from the session start (5:00 PM).
//   RESTING = the nearest 2 not run: highs above the last price, lows below it.
//   Display: "Stops resting" (title, line), "↑" + up to 2 names, "↓" + up to 2 names; a line; "Stops run", "Highs" / "Lows" with 3 names a
//   line, every run level shown (the section grows UPWARD; its bottom stays on the pane's bottom edge).
#pragma once
#include <string>
#include <vector>
#include <functional>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace stp {
static const char* const VERSION = "1.5.0";   // (1.5.0 = lsHodLod 2.69.2, Rassul 2026-12-20 08:00 CT "when a levels gets swept we have a gray line nd a badge and it becomes noisey , so just remove the line and the badge") a SWEPT (run) level gets no chip - neither the grey "Swept" nor its grey time line; the gold "Stops" chips stay
// was static const char* const VERSION = "1.4.1";   // (1.4.1 = lsHodLod 2.65.2, pre-trading review 2026-12-13) "Stops run (RTH)" lists a run only from the RTH open TO the RTH close (closeMin given): a level run in the 3:00 - 4:00 PM hour after the ES close is run (status / chips / never resting) but no longer listed under the "(RTH)" header (16:42 "limit it only to which levels were run in the RTH session")
// was static const char* const VERSION = "1.4.0";   // (1.4.0 = lsHodLod 2.65.0, Rassul 2026-12-13 18:29 CT "go" on the 16:20 rule "if pdh has gone through then the stops are run"): a PDH / PDL price went through after the prior day's RTH close, and a PWH / PWL price went through earlier this week (from Sunday 5:00 PM), count as run BEFORE the session even when price came back inside by 5:00 PM (never under Stops resting, not listed under Stops run (RTH)); the host passes the bars before the session (hist) and the RTH close
// was static const char* const VERSION = "1.3.2";   // (1.3.2) Rassul 2026-12-13 16:42 CT "there are too many levels in the stops run , so limit it only to which levels were run in the RTH session , eventhough we know other levels were run in order not to take up so much space , just update the headers to includ Stops run (RTH)": "Stops run (RTH)" lists only the levels run from the RTH open on (a bar ENDING after the open); levels run overnight or before the session stay run (status / chips / Level line, never under Stops resting) but are not listed
// was static const char* const VERSION = "1.3.1";   // (1.3.1) Rassul 2026-12-13 16:22 CT "you may need to abreviate to LHI and AHI etc.", 16:23 "make the font slightly smaller in the stops run box": LHI / LLO / AHI / ALO shown; the column text 9 pt (FS); 16:22 levels run before the session listed under Stops run with no time
// was static const char* const VERSION = "1.3.0";   // (1.3.0 = lsHodLod 2.64.0, Rassul 2026-12-13 13:26-14:06 CT, sr-row-hodlod-mockup.html, "update and build"): the column moves FIRST in the HOD / LOD box (the host lays it out at the box's left);
//   "Stops run" uses the arrows of "Stops resting" (13:39 "use arrows just like you use in the stops resting") - red up = highs, green down = lows; a prior-day / weekly level
//   price was ALREADY beyond when the session started is listed under "Stops run" without a time (16:20 "if pdh has gone through then the stops are run",
//   16:22 "yes, because its stops were run already") and never counted again (13:26 "is the stops run, stops already taken?");
//   the levels in our order (overnight, London, Asia, prior hour, then daily, then weekly - 2026-12-01 "overnight first, lon, asia, phr, then daily and weekly"); the
//   standing 3-hour pivots R1 / R2 (highs) and S1 / S2 (lows) take part in "Stops resting" (13:38 "does stops resting consider S1 R1"), one name per price
// was static const char* const VERSION = "1.2.1";   // (1.2.1, Rassul 2026-11-29 15:14 CT screenshot "make the stops part of the box a little wider beause it is taking up addtional line below making the entire box [wider]", 15:17 "go"): the run lines hold 3 names a line (was 2), so "Highs AsiaHI PDH PFH" / "Lows PhrL LonLO PDL" stay on one line each and the HOD / LOD box keeps its height; the column is as wide as its widest line. was "1.2.0";   // (1.2.0, Rassul 2026-11-26 19:01-19:10 CT + 11-27 08:15-08:16 "go": a Swept chip has a 2nd smaller line "5:45 \xB7 14h 15m" (time run \xB7 how long ago); R1 / R2 / S1 / S2 = stops on the Next line; the section can draw INSIDE the HOD / LOD box ("needs to be a part of the hod box"))
// was "1.1.1";   // (1.1.1, Rassul 2026-11-26 18:57 CT, ES screenshot two "Stops" chips on PFH / PDH 7256.25: "if multiple levels are the same, show only one badge"; the "Stops resting" arrows printed as "â†‘" on his chart - drawn as lines now, as the Level line)
static const int ROW = 16, PX = 8, GAP = 6;
static const int FS = 9;   // (1.3.1, 16:23 "make the font slightly smaller in the stops run box") the column's text size (was 10); the host measures at FS
static const unsigned C_BG = 0x000B0F14, C_EDGE = 0x00444444, C_SEPV = 0x002A2F36, C_HEAD = 0x009A9A9A, C_TXT = 0x00E5E7EB,
                      C_RED = 0x00EF4444, C_GREEN = 0x0022C55E;
static const char* const UP = "\xE2\x86\x91", * const DN = "\xE2\x86\x93";

struct Lv { std::string name; double px = 0; };
struct Bar { long long t = 0; double h = 0, l = 0, c = 0; double o = NAN; };      // t = bar END, local CT seconds since 1970; (1.3.0) o = the open (NaN = unknown): the first bar's open is the price the session started at
struct Def { const char* key; const char* show; bool hi; int form; };   // form: -1 session start, -2 RTH open, -3 London end, else CT minute
// order = session, daily, weekly (Rassul 15:18 "session levels first, then daily ... then weekly"); (1.3.0, 2026-12-01 "overnight first, lon, aisa, phr, then daily and weekly")
static const Def DEFS[16] = {
    { "ONH", "ONH", true, -2 }, { "LonHI", "LHI", true, -3 }, { "AsiaHI", "AHI", true, 120 }, { "PHH", "PhrH", true, -2 },   /* (1.3.1) short names shown */
    { "PDH", "PDH", true, -1 }, { "PFH", "PFH", true, -1 }, { "PWH", "PWH", true, -1 }, { "CWH", "CWH", true, -1 },
    { "ONL", "ONL", false, -2 }, { "LonLO", "LLO", false, -3 }, { "AsiaLO", "ALO", false, 120 }, { "PHL", "PhrL", false, -2 },
    { "PDL", "PDL", false, -1 }, { "PFL", "PFL", false, -1 }, { "PWL", "PWL", false, -1 }, { "CWL", "CWL", false, -1 } };
inline int defOf(const std::string& n0) {
    const std::string n = n0 == "AHI" ? "AsiaHI" : n0 == "ALO" ? "AsiaLO" : n0 == "LHI" ? "LonHI" : n0 == "LLO" ? "LonLO" : n0;   // (1.1.0) the Level line's short names
    for (int i = 0; i < 16; i++) if (n == DEFS[i].key || n == DEFS[i].show) return i;
    return -1; }
inline int sessMin(int mod) { return ((mod - 17 * 60) % 1440 + 1440) % 1440; }   // minutes since the 5:00 PM session start
inline int modMin(long long t) { return (int)(((t % 86400) + 86400) % 86400 / 60); }   // (1.3.2) a bar END's CT minute of the day

struct Lvl { std::string name; double px = 0; bool hi = true; int order = 0; bool run = false; long long runT = 0; bool before = false; };   // (1.3.0) before = price was already beyond it when the session started (its stops went before this session)
struct Out { std::vector<Lvl> runHi, runLo, restUp, restDn, all; std::string why; bool ok = false; };   // (1.1.0) all = every stop level, run or not

// keys: the chart's key levels (names may repeat at one price); bars: this session's bars from 5:00 PM (closed + forming), oldest first;
// openMin = the RTH open (CT minute); last = the last price
// (1.3.0) standing = the standing 3-hour pivots (R1 / R2 highs, S1 / S2 lows): candidates for "Stops resting" only (a run pivot moves on)
// (1.4.0) hist = the chart's closed bars BEFORE this session (oldest first; the host keeps the last 6 days), closeMin = the RTH close (CT minute)
inline long long floorDay(long long t) { return t >= 0 ? t / 86400 : -((-t + 86399) / 86400); }
inline int weekdayOf(long long day) { return (int)(((day % 7) + 7 + 4) % 7); }   // 1970-01-01 = Thursday; 0 = Sunday
inline Out compute(const std::vector<Lv>& keys, const std::vector<Bar>& bars, int openMin, double tick, double last, const std::vector<Lv>* standing = nullptr,
                   const std::vector<Bar>* hist = nullptr, int closeMin = -1) {
    Out O;
    if (!(tick > 0) || !std::isfinite(tick)) { O.why = "no tick size"; return O; }
    if (keys.empty()) { O.why = "no key levels (LRA-KeyLevels missing / stale)"; return O; }
    if (bars.empty()) { O.why = "no bars this session"; return O; }
    const int lonEnd = (std::min)(7 * 60 + 30, openMin);
    // (1.3.0 review) "opened beyond" only from the session's FIRST bar (it ends by 5:06 PM) with a real open - a chart whose history starts later
    // (a fresh load, an RTH-only template) would mark a level run earlier this session as broken before it
    const bool first = std::isfinite(bars.front().o) && bars.front().o > 0 && sessMin((int)(((bars.front().t % 86400) + 86400) % 86400 / 60)) <= 6;
    // (1.4.0) the windows before this session where a prior-day / weekly level's stops can already have gone: PD* after the prior day's RTH
    // close, PW* from this week's first session (Sunday 5:00 PM); both end at this session's start (5:00 PM). No hist / close = not checked.
    long long sStart = 0, pdFrom = 0, pwFrom = 0; bool pdOk = false, pwOk = false;
    if (hist && !hist->empty() && closeMin > openMin) {
        const long long tday = floorDay(bars.back().t + 7 * 3600 - 1); sStart = tday * 86400 - 7 * 3600;
        for (size_t i = hist->size(); i-- > 0; ) {   // the last RTH bar before this session: its day's close
            const long long t = (*hist)[i].t; if (t > sStart) continue;
            const long long d = floorDay(t); const int m = (int)((t - d * 86400) / 60), wd = weekdayOf(d);
            if (wd >= 1 && wd <= 5 && m > openMin && m <= closeMin) { pdFrom = d * 86400 + (long long)closeMin * 60; pdOk = true; break; }
        }
        const int wd = weekdayOf(tday);
        if (wd >= 1 && wd <= 5) { pwFrom = (tday - (wd - 1)) * 86400 - 7 * 3600; pwOk = pwFrom < sStart; }
    }
    std::vector<Lvl> L;
    for (const Lv& k : keys) {
        const int d = defOf(k.name); if (d < 0 || !(k.px > 0) || !std::isfinite(k.px)) continue;
        bool dup = false; for (const Lvl& x : L) if (x.order == d) dup = true;   // one per name
        if (dup) continue;
        const Def& D = DEFS[d]; Lvl x; x.name = D.show; x.px = k.px; x.hi = D.hi; x.order = d;
        const int f = D.form == -1 ? -1 : D.form == -2 ? openMin : D.form == -3 ? lonEnd : D.form;
        const int fS = f < 0 ? -1 : sessMin(f);
        if (D.form == -1 && first && (D.hi ? bars.front().o > k.px : bars.front().o < k.px)) {   // (1.3.0) a prior-day / weekly level the session opened beyond
            x.run = true; x.before = true; x.runT = 0; L.push_back(x); continue; }   // runT 0: run before this session (no time shown)
        if (D.form == -1) {   // (1.4.0) gone through earlier, back inside by 5:00 PM
            const std::string kk = D.key; const bool pd = kk == "PDH" || kk == "PDL", pw = kk == "PWH" || kk == "PWL";
            const long long from = pd && pdOk ? pdFrom : pw && pwOk ? pwFrom : -1;
            bool went = false;
            if (from >= 0) for (const Bar& b : *hist) {
                if (b.t <= from || b.t > sStart) continue;
                if (D.hi ? (b.h >= k.px + tick * 0.999) : (b.l <= k.px - tick * 0.999)) { went = true; break; } }
            if (went) { x.run = true; x.before = true; x.runT = 0; L.push_back(x); continue; } }
        for (const Bar& b : bars) {
            const int mod = (int)(((b.t % 86400) + 86400) % 86400 / 60), bs = sessMin(mod);
            if (fS >= 0 && bs <= fS) continue;   // the bar ENDS inside / before the level's window: the level is not formed yet
            if (D.hi ? (b.h >= k.px + tick * 0.999) : (b.l <= k.px - tick * 0.999)) { x.run = true; x.runT = b.t; break; }
        }
        L.push_back(x);
    }
    std::sort(L.begin(), L.end(), [](const Lvl& a, const Lvl& b) { return a.order < b.order; });
    O.all = L;
    // (1.3.2, 16:42 "limit it only to which levels were run in the RTH session") listed: run by a bar that ENDS after the RTH open (the 8:30 bar of ES ends AT the open = pre-open)
    // (1.4.1 review) ... and that ends by the RTH close (closeMin < 0 = old callers: no upper end, as 1.3.2)
    for (const Lvl& x : L) if (x.run && x.runT > 0 && sessMin(modMin(x.runT)) > sessMin(openMin) && (closeMin < 0 || sessMin(modMin(x.runT)) <= sessMin(closeMin))) (x.hi ? O.runHi : O.runLo).push_back(x);
    // was (1.3.0, 16:22): for (const Lvl& x : L) if (x.run) (x.hi ? O.runHi : O.runLo).push_back(x);   // incl. the ones run before the session
    std::vector<Lvl> up, dn;
    if (std::isfinite(last)) for (const Lvl& x : L) { if (x.run) continue; if (x.hi && x.px > last) up.push_back(x); if (!x.hi && x.px < last) dn.push_back(x); }
    if (standing && std::isfinite(last)) for (const Lv& z : *standing) {   // (1.3.0) R1 / R2 above, S1 / S2 below; a price a key level already has keeps the key level's name
        if (z.name.size() != 2 || (z.name[0] != 'R' && z.name[0] != 'S') || z.name[1] < '1' || z.name[1] > '9' || !(z.px > 0) || !std::isfinite(z.px)) continue;
        const bool hi = z.name[0] == 'R'; if (hi ? !(z.px > last) : !(z.px < last)) continue;
        bool same = false; for (const Lvl& x : L) if (std::fabs(x.px - z.px) < tick * 0.5) same = true;
        for (const Lvl& x : (hi ? up : dn)) if (std::fabs(x.px - z.px) < tick * 0.5) same = true;
        if (same) continue;
        Lvl y; y.name = z.name; y.px = z.px; y.hi = hi; y.order = 16 + (z.name[1] - '0'); (hi ? up : dn).push_back(y); }
    std::stable_sort(up.begin(), up.end(), [](const Lvl& a, const Lvl& b) { return a.px < b.px || (a.px == b.px && a.order < b.order); });
    std::stable_sort(dn.begin(), dn.end(), [](const Lvl& a, const Lvl& b) { return a.px > b.px || (a.px == b.px && a.order < b.order); });
    for (size_t i = 0; i < up.size() && i < 2; i++) O.restUp.push_back(up[i]);
    for (size_t i = 0; i < dn.size() && i < 2; i++) O.restDn.push_back(dn[i]);
    O.ok = true; return O;
}

struct Item { int k = 0; int l = 0, t = 0, r = 0, b = 0; std::string s; unsigned col = 0, fill = 0; bool bold = false; int fs = 10; };   // (1.2.0) fs = font size   // k 0 box, 1 text, 2 line
struct Draw { bool ok = false; int l = 0, t = 0, r = 0, b = 0; std::vector<Item> items; std::string text, why; };

static const size_t PER_LINE = 3;   // (1.2.1) names a line in "Stops run" (was 2)
inline std::vector<std::string> pairs(const std::vector<Lvl>& v) {
    std::vector<std::string> out;
    for (size_t i = 0; i < v.size(); i += PER_LINE) { std::string s; for (size_t j = i; j < v.size() && j < i + PER_LINE; j++) s += (j > i ? " " : "") + v[j].name; out.push_back(s); }
    return out;
}
inline std::string names(const std::vector<Lvl>& v) { std::string s; for (const Lvl& x : v) s += (s.empty() ? "" : " ") + x.name; return s.empty() ? "-" : s; }

// left = the HOD / LOD box's right edge (shared border); bottom = the pane's bottom; minH = the box's height (at least); top = the highest
// the section may reach; right = the last bar
inline Draw layout(const Out& O, const std::function<int(const std::string&, bool)>& M, int left, int bottom, int minH, int top, int right, bool inBox = false) {   // (1.2.0) inBox: no border of its own (a column of the HOD / LOD box, which draws the frame)
    Draw D; if (!O.ok) { D.why = O.why.empty() ? "no data" : O.why; return D; }
    const std::string tR = "Stops resting", tN = "Stops run (RTH)";   // (1.3.2, 16:42 "update the headers to includ Stops run (RTH)")   // (1.3.0) no Highs / Lows words: arrows
    const std::vector<std::string> pH = pairs(O.runHi), pL = pairs(O.runLo);
    const std::string up = names(O.restUp), dn = names(O.restDn);
    const int la = 8;   // (1.1.1) the arrow slot (drawn arrow)
    const int ll = la;   // (1.3.0, 13:39 "in the Stops run section use arrows just like you use in the stops resting") the arrow slot, as the resting rows
    int wN = M("none yet", false); for (const std::string& s : pH) wN = (std::max)(wN, M(s, false)); for (const std::string& s : pL) wN = (std::max)(wN, M(s, false));
    const int W = PX + (std::max)((std::max)(M(tR, false), M(tN, false)), (std::max)(la + GAP + (std::max)(M(up, false), M(dn, false)), ll + GAP + wN)) + PX;
    const int nRun = (int)(pH.size() + pL.size()), runRows = nRun ? nRun : 1;
    const int Hc = 3 + ROW + 3 + 2 * ROW + 4 + ROW + 2 + runRows * ROW + 3;
    const int H = (std::max)(Hc, minH);
    if (left + W > right) { D.why = "no room (" + std::to_string(W) + " px wide, " + std::to_string(right - left) + " px free)"; return D; }
    if (bottom - H < top) { D.why = "no room (" + std::to_string(H) + " px tall)"; return D; }
    D.l = inBox ? left - PX : left - 1; D.r = left + W; D.b = bottom; D.t = bottom - H;
    if (!inBox) D.items.push_back(Item{ 0, D.l, D.t, D.r, D.b, "", C_EDGE, C_BG, false });
    auto text = [&](int x, int y, const std::string& s, unsigned col, bool bold) { const int w = M(s, bold); D.items.push_back(Item{ 1, x, y, x + w, y + ROW, s, col, 0, bold, FS }); return w; };   // (1.3.1) FS pt
    const int x0 = left + PX; int y = D.t + 3;
    text(x0, y, tR, C_HEAD, false); y += ROW + 1; D.items.push_back(Item{ 2, x0, y, D.r - PX, y, "", C_SEPV, 0, false }); y += 2;
    auto arrow = [&](int x, int yy, int dir, unsigned col) {   // (1.1.1) a shaft + two head strokes (IRT's font has no arrow glyph)
        const int cx = x + la / 2, t = yy + 3, b = yy + ROW - 3, h = dir > 0 ? t : b, k = dir > 0 ? 3 : -3;
        D.items.push_back(Item{ 2, cx, t, cx, b, "", col, 0, false });
        D.items.push_back(Item{ 2, cx, h, cx - 3, h + k, "", col, 0, false });
        D.items.push_back(Item{ 2, cx, h, cx + 3, h + k, "", col, 0, false }); };
    arrow(x0, y, 1, C_RED); text(x0 + la + GAP, y, up, O.restUp.empty() ? C_HEAD : C_TXT, false); y += ROW;
    arrow(x0, y, -1, C_GREEN); text(x0 + la + GAP, y, dn, O.restDn.empty() ? C_HEAD : C_TXT, false); y += ROW;
    y += 2; D.items.push_back(Item{ 2, x0, y, D.r - PX, y, "", C_SEPV, 0, false }); y += 2;   // the line ABOVE "Stops run" (16:09)
    text(x0, y, tN, C_HEAD, false); y += ROW + 2;
    if (!nRun) { text(x0, y, "none yet", C_HEAD, false); }
    for (size_t i = 0; i < pH.size(); i++) { if (!i) arrow(x0, y, 1, C_RED); text(x0 + ll + GAP, y, pH[i], C_TXT, false); y += ROW; }
    for (size_t i = 0; i < pL.size(); i++) { if (!i) arrow(x0, y, -1, C_GREEN); text(x0 + ll + GAP, y, pL[i], C_TXT, false); y += ROW; }
    D.text = std::string("resting up ") + up + " ; down " + dn + " ; run highs " + names(O.runHi) + " ; lows " + names(O.runLo);
    D.ok = true; return D;
}

// (1.1.0) a level name's state: 1 = its stops were run (swept), 0 = stops still there, -1 = not a stop level (volume / gamma / pivot) or
// not on the chart's key-level list. A combined name ("ONH/LonHI"): the first part that is a stop level
inline int status(const Out& O, const std::string& name) {
    if (!O.ok) return -1;
    if (name.size() == 2 && (name[0] == 'R' || name[0] == 'S') && name[1] >= '1' && name[1] <= '9') return 0;   // (1.2.0, Rassul 19:10 "what about R2" - option 1) a standing 3-hour pivot high / low: its stops are still there (the line moves on once run)
    size_t a = 0;
    for (;;) { const size_t p = name.find('/', a); const std::string q = name.substr(a, p == std::string::npos ? std::string::npos : p - a);
        const int d = defOf(q);
        if (d >= 0) for (const Lvl& x : O.all) if (x.order == d) return x.run ? 1 : 0;
        if (p == std::string::npos) break;
        a = p + 1; }
    return -1;
}
static const bool SWEPT_CHIPS = false;   // (1.5.0) the run levels' chip off
static const unsigned C_SWEPT2 = 0x009AA4B2;   // (1.2.0) the dim 2nd line
static const unsigned C_STOPS = 0x00F0C040, C_STOPS_B = 0x007A6420, C_SWEPT = 0x00CBD5E1, C_SWEPT_B = 0x006B7280;
struct Box { int l = 0, t = 0, r = 0, b = 0; };
inline bool hit(const Box& a, const Box& b) { return a.l < b.r && b.l < a.r && a.t < b.b && b.t < a.b; }
// (1.1.0, Rassul 17:11-17:14, LevelSwept-mockup.html) a chip in the CENTRE of every stop level's line: gold "Stops" (not run yet) / grey
// "Swept" (run). yOf(price) = the pane's y; [left, right] = the price area (to the last bar); [top, bottom] = the free band; avoid = the boxes
// already drawn. A chip that would touch another chip or a box steps right, then left (56 px a step, up to 4 each way); none free = no chip.
inline std::vector<Item> chips(const Out& O, const std::function<int(double)>& yOf, const std::function<int(const std::string&, bool)>& M,
                               int left, int right, int top, int bottom, const std::vector<Box>& avoid, std::string* text = nullptr, long long nowT = 0) {   // (1.2.0) nowT = the last bar's time, for "how long ago"
    std::vector<Item> out; if (!O.ok || right - left < 60) return out;
    std::vector<Box> placed; const int cx = (left + right) / 2, H = 13, STEP = 56;
    std::vector<Lvl> v = O.all; std::sort(v.begin(), v.end(), [](const Lvl& a, const Lvl& b) { return a.px > b.px || (a.px == b.px && a.order < b.order); });
    {   // (1.1.1) levels at the same price = ONE chip: Swept only when every one of them was run (the earliest time), else Stops
        std::vector<Lvl> g;
        for (const Lvl& x : v) {
            if (!g.empty() && std::fabs(g.back().px - x.px) < 1e-7 * (std::max)(1.0, std::fabs(x.px))) {
                Lvl& m = g.back(); m.name += "/" + x.name;
                if (!x.run) m.run = false; else if (m.run && x.runT < m.runT) m.runT = x.runT;
                continue; }
            g.push_back(x); }
        v.swap(g);
    }
    for (const Lvl& x : v) {
        const int y = yOf(x.px); if (y - H / 2 < top || y + H / 2 > bottom) continue;
        if (x.run && !SWEPT_CHIPS) continue;   // (1.5.0) swept: no chip (its line is the key level's own, drawn by the Limit Profile)
        const std::string s = x.run ? "Swept" : "Stops";
        std::string s2;   // (1.2.0, 19:01 "put the time on a second line", 19:04 "make the 2nd line font smaller") "5:45 \xB7 14h 15m"
        if (x.run && x.runT > 0) {
            const int m = (int)(((x.runT % 86400) + 86400) % 86400 / 60), h = m / 60; char b[48]; std::snprintf(b, sizeof b, "%d:%02d", (h + 11) % 12 + 1, m % 60); s2 = b;
            if (nowT >= x.runT) { const long long e = (nowT - x.runT) / 60; if (e >= 60) std::snprintf(b, sizeof b, " \xB7 %lldh %lldm", e / 60, e % 60); else std::snprintf(b, sizeof b, " \xB7 %lldm", e); s2 += b; } }
        const int H2 = s2.empty() ? H : H + 9;
        const int w = (std::max)(M(s, false), (M(s2, false) * 8 + 9) / 10) + 8;
        bool done = false;
        for (int k = 0; k <= 8 && !done; k++) {
            const int off = k == 0 ? 0 : ((k + 1) / 2) * STEP * (k % 2 ? 1 : -1);
            Box b; b.l = cx + off - w / 2; b.r = b.l + w; b.t = y - H / 2; b.b = b.t + H2;
            if (b.l < left || b.r > right) continue;
            bool clash = false; for (const Box& p : placed) if (hit(b, p)) clash = true; for (const Box& p : avoid) if (hit(b, p)) clash = true;
            if (clash) continue;
            placed.push_back(b); done = true;
            out.push_back(Item{ 0, b.l, b.t, b.r, b.b, "", x.run ? C_SWEPT_B : C_STOPS_B, C_BG, false });
            out.push_back(Item{ 1, b.l, b.t, b.r, b.t + H, s, x.run ? C_SWEPT : C_STOPS, 0, false, 10 });
            if (!s2.empty()) out.push_back(Item{ 1, b.l, b.t + H - 2, b.r, b.b, s2, C_SWEPT2, 0, false, 8 });
            if (text) *text += (text->empty() ? "" : " ") + x.name + "=" + s + (s2.empty() ? std::string() : " " + s2);   // e.g. "PDH=Swept 5:45"
        }
    }
    return out;
}
}  // namespace stp
