// StopRunRead.h 1.1.0 - SDK-free: the Reversal Read's STOP RUN pane (lsRevRead 0.71.0).
// (1.1.0, Rassul 2026-12-03 17:14 CT "did you add it to the improvement process to improve stop runs, hitback etc. identification detection",
// "go") SELF-IMPROVING: the hit back's line HB_X and window HB_N and the Odds row come per market from the nightly lra.stop_run_tune
// (lsFlexLevels\LRA-StopRun-<MKT>.csv: VERSION,1 / MARKET / HB_X / HB_N / KEY_ACC(_N) / KEY_NONE(_N) / LOC_ACC(_N) / LOC_NONE(_N) / ASOF),
// strict: all keys, in band (HB_X 1.3 - 3.0, HB_N 2 - 5, odds 0 - 100 or -1), else the compiled values (Par()); "?" on odds under 20 runs.
// Rassul 2026-12-03 15:58-16:12 CT: "redoing the indicator so it shows the value of the stoprun as a spike and then maybe the hitback",
// "even local stop runs like at these levels would be meaningfull", "it would only show against a level", "you have all of these additional
// bars that have nothing to do with the stoprun", "update the read on top as well as in the infobox to focus on this", "the stop read is not
// detailed and is showing me what i can already see in the bars", "it should have order flow data", "i like when you indicate magnitude, like
// Big buyer, or Big icebergs or many icebergs or Strong Hitback", "this looks good .build"; mockup claude.ai/artifact/Rg25jyDQx43XsnN8haHscg v7.
//   SPIKE    on the candle whose stops fired through a level (a key level SR or a local ZigZag swing sr, from the SeqMarks record): the stops'
//            burst x normal (the SR journal's), green = buy stops over a high, red = sell stops under a low. Nothing else is drawn.
//   HIT BACK ONE bar, on the FIRST of the 3 candles after the run where the defender hits back HB_X (1.9x)+: its market orders (bright) or its
//            resting orders added (dark), x the mean of the 20 candles before; none = no bar.
//   READ     3 lines (Stop run / Absorbed / Hit back) and the info box: lots, biggest sweep, depth, icebergs, the biggest defender order,
//            the reclaim, the odds, the verdict - each qualified by its magnitude (Light / Moderate / Strong / Big / Huge).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace srr {
static const char* const VERSION = "1.1.3";   // (1.1.2, Rassul 2026-12-03 19:15 CT "absorbed should start with the Strong or something that describes magnitude") the Absorbed line opens with its size word
// was "1.1.1";   // (1.1.1, Rassul 2026-12-03 19:14 CT "show less information in the info box for the stop runs": no Depth / Reclaim / Odds rows - the depth stays in the Stop run line, the reclaim time in the Hit back line)
static const double HB_X = 1.9;   // the hit back threshold (his flat 1.9x)
static const int HB_N = 3, NORM_N = 20, NORM_MIN = 5;
static const int MANY_ICE = 10;   // icebergs on the defender's side over the run candle + 2 = "many"

// one closed candle; [0] = BID (resting buys: hit by sellers), [1] = ASK (resting sells: hit by buyers)
struct Cdl { bool ok = false; double o = 0, h = 0, l = 0, c = 0; long long buy = 0, sell = 0; bool book = false; long long nb = 0, na = 0;
    bool rec = false; long long aggrC[2] = { 0, 0 }, aggrMax[2] = { 0, 0 }, sweepSize[2] = { 0, 0 }, sweepLv[2] = { 0, 0 }, ice[2] = { 0, 0 }, iceShown[2] = { 0, 0 }, iceTraded[2] = { 0, 0 }, thrAggr = 0; };
// dir +1 = SELL stops under a low (the bullish sequence: buyers defend), -1 = BUY stops over a high
struct Run { int k = -1, dir = 0; bool loc = false; double px = 0; std::string lvl; double spike = -1; };
struct Hit { int j = -1; double mx = 0, bx = 0; bool limit = false; double bestM = 0, bestB = 0; };
struct Row { std::string lab, text; int col = 0; bool bold = false; };   // col +1 green, -1 red, 0 grey
// (1.1.0) the values in force: the compiled ones, or the nightly's per market
struct Par { double hbX = HB_X; int hbN = HB_N; int odds[4] = { -1, -1, -1, -1 }, n[4] = { 0, 0, 0, 0 }; bool tuned = false; };   // odds: 0 KEY_ACC 1 KEY_NONE 2 LOC_ACC 3 LOC_NONE (% turned)
inline bool parNum(const std::string& t, double& v) { if (t.empty() || t.size() > 12) return false; for (char c : t) if (!((c >= '0' && c <= '9') || c == '.' || c == '-')) return false;
    char* e = nullptr; v = std::strtod(t.c_str(), &e); return e && *e == 0 && std::isfinite(v); }
inline bool parse(const std::vector<std::string>& L, const std::string& market, Par& P, std::string& why) {
    Par Q; why.clear(); const std::string want = market == "6E" ? std::string("EU") : market;
    if (L.empty()) { why = "no file"; return false; }
    if (L.size() > 32) { why = "too many lines"; return false; }
    static const char* const OK[] = { "KEY_ACC", "KEY_NONE", "LOC_ACC", "LOC_NONE" };
    int n = 0, got = 0; bool mk = false; double hx = -1, hn = -1;
    for (std::string ln : L) {
        while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back();
        if (ln.empty()) continue;
        if (ln.size() > 64) { why = "line too long"; return false; }
        const size_t c = ln.find(','); if (c == std::string::npos || ln.find(',', c + 1) != std::string::npos) { why = "bad line"; return false; }
        const std::string k = ln.substr(0, c), v = ln.substr(c + 1); double x = 0;
        if (n++ == 0) { if (k != "VERSION" || v != "1") { why = "VERSION,1 must come first"; return false; } continue; }
        if (k == "MARKET") { if (v != want && !(v == "6E" && want == "EU")) { why = "another market's file"; return false; } mk = true; continue; }
        if (k == "ASOF") { if (v.size() > 16) { why = "bad ASOF"; return false; } continue; }
        if (!parNum(v, x)) { why = k.substr(0, 16) + " is not a number"; return false; }
        if (k == "HB_X") { if (hx >= 0) { why = "HB_X twice"; return false; } hx = x; continue; }
        if (k == "HB_N") { if (hn >= 0) { why = "HB_N twice"; return false; } hn = x; continue; }
        bool hit = false;
        for (int i = 0; i < 4; ++i) {
            if (k == OK[i]) { if (!(x == -1 || (x >= 0 && x <= 100)) || x != std::floor(x)) { why = k + " outside 0 - 100"; return false; } Q.odds[i] = (int)x; got |= 1 << i; hit = true; }
            else if (k == std::string(OK[i]) + "_N") { if (x < 0 || x > 1e7 || x != std::floor(x)) { why = k + " not a count"; return false; } Q.n[i] = (int)x; got |= 1 << (4 + i); hit = true; } }
        if (!hit) { why = "unknown key " + k.substr(0, 16); return false; }
    }
    if (!mk) { why = "no MARKET line"; return false; }
    if (hx < 0 || hn < 0 || got != 0xFF) { why = "a value is missing"; return false; }
    if (hx < 1.3 - 1e-9 || hx > 3.0 + 1e-9) { why = "HB_X outside 1.3 - 3.0"; return false; }
    if (hn < 2 || hn > 5 || hn != std::floor(hn)) { why = "HB_N outside 2 - 5"; return false; }
    Q.hbX = hx; Q.hbN = (int)hn; Q.tuned = true; P = Q; return true; }
// "48% turned (12% without A / hit back)" (the run's group: key / local; accumulated or not first); "?" when either side has under 20 runs; "" = no numbers
inline std::string oddsText(const Par& P, bool loc, bool acc) {
    const int a = loc ? 2 : 0, b = a + 1; if (P.odds[a] < 0 || P.odds[b] < 0) return std::string();
    const bool few = P.n[a] < 20 || P.n[b] < 20;
    return acc ? std::to_string(P.odds[a]) + "% turned (" + std::to_string(P.odds[b]) + "% without A / hit back)" + (few ? " ?" : "")
               : std::to_string(P.odds[b]) + "% turned (" + std::to_string(P.odds[a]) + "% with A / hit back)" + (few ? " ?" : ""); }
struct Read { bool ok = false; std::string lab[3], line[3]; int col[3] = { 0, 0, 0 }; std::string head; int hc = 0; std::vector<Row> rows; std::string verdict; };

inline std::string word(double x) { return x >= 4 ? "Huge" : x >= 2.5 ? "Big" : x >= 1.5 ? "Strong" : x >= 1.0 ? "Moderate" : "Light"; }
inline std::string grp(long long v) { char b[32]; std::snprintf(b, sizeof b, "%lld", v < 0 ? -v : v); std::string s = b, o; int n = 0;
    for (size_t i = s.size(); i-- > 0;) { o.insert(o.begin(), s[i]); if (++n % 3 == 0 && i > 0) o.insert(o.begin(), ','); } return (v < 0 ? "-" : "") + o; }
inline std::string x1(double x) { char b[24]; std::snprintf(b, sizeof b, "%.1fx", std::min(99.9, std::max(0.0, x))); return b; }

// the defender's market orders on candle j (buyers for dir +1) x the mean of the NORM_N candles before; < 0 = unknown
inline double defX(const std::vector<Cdl>& C, int j, int dir) {
    if (j < 0 || j >= (int)C.size() || !C[(size_t)j].ok) return -1.0;
    auto v = [&](int q) { return (double)(dir > 0 ? C[(size_t)q].buy : C[(size_t)q].sell); };
    double s = 0; int n = 0; for (int q = j - 1; q >= 0 && n < NORM_N; --q) if (C[(size_t)q].ok) { s += v(q); ++n; }
    if (n < NORM_MIN || !(s > 0)) return -1.0;
    return v(j) / (s / n); }
// the defender's resting orders net added on candle j (bids for dir +1) x the mean |book net| of the NORM_N candles before with a book; < 0 = unknown
inline double bookX(const std::vector<Cdl>& C, int j, int dir) {
    if (j < 0 || j >= (int)C.size() || !C[(size_t)j].book) return -1.0;
    double s = 0; int n = 0;
    for (int q = j - 1; q >= 0 && q >= j - 60 && n < NORM_N; --q) if (C[(size_t)q].book) { s += (double)std::llabs(C[(size_t)q].nb - C[(size_t)q].na); ++n; }
    if (n < NORM_MIN || !(s > 0)) return -1.0;
    return (double)dir * (double)(C[(size_t)j].nb - C[(size_t)j].na) / (s / n); }
// the hit back of a run on candle k, known up to candle last: the first of k+1 .. k+HB_N with market or book HB_X+
inline Hit hitOf(const std::vector<Cdl>& C, int k, int dir, int last, const Par& P = Par()) {
    Hit h; for (int j = k + 1; j <= k + P.hbN && j <= last && j < (int)C.size(); ++j) { const double m = defX(C, j, dir), b = bookX(C, j, dir);
        h.bestM = std::max(h.bestM, m); h.bestB = std::max(h.bestB, b);
        if (h.j < 0 && std::max(m, b) >= P.hbX - 1e-9) { h.j = j; h.mx = m; h.bx = b; h.limit = b > m; } }
    return h; }

// the read of run R; recl = the candle of its reclaim (-1 none yet); last = the last closed candle; clock(k) = "2:51 PM"; tick > 0
inline Read read(const std::vector<Cdl>& C, const Run& R, int recl, int last, double tick, const std::function<std::string(int)>& clock, bool hasA, const Par& P = Par()) {
    Read o; if (R.k < 0 || R.k >= (int)C.size() || !C[(size_t)R.k].ok || !(tick > 0) || R.dir == 0) return o;
    const bool bull = R.dir > 0; const int att = bull ? 0 : 1, def = bull ? 1 : 0;   // sellers hit bids (0) under a low; the defenders (buyers) hit asks (1)
    const std::string lvl = R.lvl.empty() ? (bull ? "swing low" : "swing high") : R.lvl; char pxb[32]; std::snprintf(pxb, sizeof pxb, "%.2f", R.px);
    const int sc = bull ? -1 : 1;   // the stops' colour: sellers red, buyers green
    // 1. STOP RUN: lots the stops traded, the biggest sweep, how deep the run went (the run candle .. the reclaim / 3 candles)
    const Cdl& K = C[(size_t)R.k]; const int end = std::min(last, recl >= 0 ? recl : R.k + P.hbN);
    double ext = bull ? K.l : K.h; for (int j = R.k; j <= end && j < (int)C.size(); ++j) if (C[(size_t)j].ok) ext = bull ? std::min(ext, C[(size_t)j].l) : std::max(ext, C[(size_t)j].h);
    const long long depth = R.px > 0 ? (long long)std::llround(std::fabs(R.px - ext) / tick) : 0;
    // (1.1.3, Rassul 2026-12-04 09:14 CT "in the stop run line put the level name first like PhrL Moderate stop run ..") the level opens the line
    const std::string lead = R.lvl.empty() ? (bull ? "Swing low" : "Swing high") : R.lvl;
    const double sp = R.spike;     { std::string t = lead + " " + (sp >= 0 ? word(sp) + " stop run " + x1(sp) + ": " : std::string("stop run: ")) + (bull ? "sell stops under" : "buy stops over") + (R.px > 0 ? std::string(" ") + pxb : std::string());
      if (K.rec) { t += ", " + grp(K.aggrC[att]) + (bull ? " lots sold" : " lots bought"); if (K.sweepSize[att] > 0) t += ", biggest sweep " + grp(K.sweepSize[att]); }
      t += ", " + std::to_string(depth) + " ticks deep"; o.lab[0] = "Stop run"; o.line[0] = t; o.col[0] = sc; }
    // 2. ABSORBED: the defender's resting side over the run candle + 2 - icebergs (count, the biggest traded vs shown), the biggest defender order
    long long ice = 0, iT = 0, iS = 0, bigD = 0, thr = 0; bool rec = false;
    for (int j = R.k; j <= R.k + 2 && j <= last && j < (int)C.size(); ++j) { const Cdl& q = C[(size_t)j]; if (!q.rec) continue; rec = true;
        ice += q.ice[att == 0 ? 0 : 1]; if (q.iceTraded[att] > iT) { iT = q.iceTraded[att]; iS = q.iceShown[att]; }   // the resting side the attackers hit = the defenders' orders
        bigD = std::max(bigD, q.aggrMax[def]); thr = std::max(thr, q.thrAggr); }
    { std::string t; int col = 0;
      if (!rec) t = "no order data";
      else { const char* who = bull ? "bid" : "offer";
          // (1.1.2, Rassul 2026-12-03 19:15 CT "absorbed should start with the Strong or something that describes magnitude") the line opens with
          // its size word: the larger of the biggest iceberg's traded / shown and the biggest defender order / the big-order size, Light .. Huge
          const double ix = iS > 0 ? (double)iT / (double)iS : 0, bx = thr > 0 ? (double)bigD / (double)thr : 0, mx = std::max(ix, bx);
          if (ice > 0) { t = std::string(ice >= MANY_ICE ? "many " : "") + who + " icebergs (" + std::to_string(ice) + ")";
              if (iT > 0 && iS > 0) t += ", biggest took " + grp(iT) + " showing " + grp(iS) + " (" + x1(ix) + ")";
              col = R.dir; }
          if (bigD > 0) { const bool big = thr > 0 && bigD >= thr; t += std::string(t.empty() ? "" : "; ") + (big ? (bull ? "big buyer " : "big seller ") : (bull ? "biggest buy " : "biggest sell ")) + grp(bigD) + " lots";
              if (big) col = R.dir; }
          if (t.empty()) t = std::string("Light: nothing held the ") + (bull ? "low" : "high");
          else t = word(mx) + ": " + t; }
      o.lab[1] = "Absorbed"; o.line[1] = t; o.col[1] = col; }
    // 3. HIT BACK
    const Hit H = hitOf(C, R.k, R.dir, last, P); const std::string line = " (" + x1(P.hbX) + ")";
    { std::string t; int col = 0;
      if (H.j >= 0) { const double hx = std::max(H.mx, H.bx); t = word(hx) + " hit back " + clock(H.j) + ": " + (bull ? "buyers " : "sellers ") + x1(H.mx) + (H.bx >= 0 ? std::string(", ") + (bull ? "bids " : "offers ") + x1(H.bx) : std::string()); col = R.dir; }
      else if (last - R.k >= P.hbN) t = std::string("none - ") + (bull ? "buyers " : "sellers ") + x1(H.bestM) + ", " + (bull ? "bids " : "offers ") + x1(H.bestB) + line;
      else t = std::string("not yet - ") + (bull ? "buyers " : "sellers ") + x1(H.bestM) + ", " + (bull ? "bids " : "offers ") + x1(H.bestB) + line;
      if (recl >= 0) t += ", reclaimed " + clock(recl); else t += ", not reclaimed";
      o.lab[2] = "Hit back"; o.line[2] = t; o.col[2] = col; }
    // the info box
    const bool acc = H.j >= 0 || hasA;
    o.head = clock(R.k) + (bull ? " \xB7 Sell stops run \xB7 " : " \xB7 Buy stops run \xB7 ") + lvl + (R.px > 0 ? std::string(" ") + pxb : std::string());
    o.hc = acc ? R.dir : 0;
    auto row = [&](const std::string& l, const std::string& t, int c, bool b = false) { Row r; r.lab = l; r.text = t; r.col = c; r.bold = b; o.rows.push_back(r); };
    row("Stops", sp >= 0 ? word(sp) + " stop run " + x1(sp) : "n/a", sc);
    if (K.rec) row("Lots", grp(K.aggrC[att]) + (K.sweepSize[att] > 0 ? ", sweep " + grp(K.sweepSize[att]) : std::string()), sc);
    if (rec) row("Icebergs", ice > 0 ? std::string(ice >= MANY_ICE ? "Many (" : "") + std::to_string(ice) + (ice >= MANY_ICE ? ")" : "") + (iT > 0 && iS > 0 ? ", " + grp(iT) + " vs " + grp(iS) + " shown" : std::string()) : "none", ice > 0 ? R.dir : 0);
    if (rec) row(bull ? "Big buyer" : "Big seller", bigD > 0 ? grp(bigD) + " lots" + (thr > 0 && bigD >= thr ? " (big)" : "") : "none", thr > 0 && bigD >= thr ? R.dir : 0);
    row("Hit back", H.j >= 0 ? word(std::max(H.mx, H.bx)) + " " + x1(H.mx) + line + " market" : x1(H.bestM) + line + " market", H.j >= 0 && !H.limit ? R.dir : 0);
    row("Limit", (H.j >= 0 ? x1(H.bx) : x1(H.bestB)) + line + " " + (bull ? "bids" : "offers"), H.j >= 0 && H.limit ? R.dir : 0);
    o.verdict = acc ? (bull ? "Accumulated - bullish" : "Distributed - bearish") : "Not accumulated yet";
    row("Read", o.verdict, acc ? R.dir : 0, true);
    o.ok = true; return o;
}
}  // namespace srr
