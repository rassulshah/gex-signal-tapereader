// StopRunRead.h 1.0.0 - SDK-free: the Reversal Read's STOP RUN pane (lsRevRead 0.70.0).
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
#include <functional>
#include <string>
#include <vector>

namespace srr {
static const char* const VERSION = "1.0.0";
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
inline Hit hitOf(const std::vector<Cdl>& C, int k, int dir, int last) {
    Hit h; for (int j = k + 1; j <= k + HB_N && j <= last && j < (int)C.size(); ++j) { const double m = defX(C, j, dir), b = bookX(C, j, dir);
        h.bestM = std::max(h.bestM, m); h.bestB = std::max(h.bestB, b);
        if (h.j < 0 && std::max(m, b) >= HB_X - 1e-9) { h.j = j; h.mx = m; h.bx = b; h.limit = b > m; } }
    return h; }

// the read of run R; recl = the candle of its reclaim (-1 none yet); last = the last closed candle; clock(k) = "2:51 PM"; tick > 0
inline Read read(const std::vector<Cdl>& C, const Run& R, int recl, int last, double tick, const std::function<std::string(int)>& clock, bool hasA) {
    Read o; if (R.k < 0 || R.k >= (int)C.size() || !C[(size_t)R.k].ok || !(tick > 0) || R.dir == 0) return o;
    const bool bull = R.dir > 0; const int att = bull ? 0 : 1, def = bull ? 1 : 0;   // sellers hit bids (0) under a low; the defenders (buyers) hit asks (1)
    const std::string lvl = R.lvl.empty() ? (bull ? "swing low" : "swing high") : R.lvl; char pxb[32]; std::snprintf(pxb, sizeof pxb, "%.2f", R.px);
    const int sc = bull ? -1 : 1;   // the stops' colour: sellers red, buyers green
    // 1. STOP RUN: lots the stops traded, the biggest sweep, how deep the run went (the run candle .. the reclaim / 3 candles)
    const Cdl& K = C[(size_t)R.k]; const int end = std::min(last, recl >= 0 ? recl : R.k + HB_N);
    double ext = bull ? K.l : K.h; for (int j = R.k; j <= end && j < (int)C.size(); ++j) if (C[(size_t)j].ok) ext = bull ? std::min(ext, C[(size_t)j].l) : std::max(ext, C[(size_t)j].h);
    const long long depth = R.px > 0 ? (long long)std::llround(std::fabs(R.px - ext) / tick) : 0;
    const double sp = R.spike;     { std::string t = (sp >= 0 ? word(sp) + " stop run " + x1(sp) + ": " : std::string()) + (bull ? "sell stops under " : "buy stops over ") + lvl + (R.px > 0 ? std::string(" ") + pxb : std::string());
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
          if (ice > 0) { const double ix = iS > 0 ? (double)iT / (double)iS : 0; t = std::string(ice >= MANY_ICE ? "Many " : "") + who + " icebergs (" + std::to_string(ice) + ")";
              if (iT > 0 && iS > 0) t += ", the biggest took " + grp(iT) + " lots showing " + grp(iS) + (ix >= 2.5 ? " - Big" : ix >= 1.5 ? " - Strong" : "") + " (" + x1(ix) + ")";
              col = R.dir; }
          if (bigD > 0) { const bool big = thr > 0 && bigD >= thr; t += std::string(t.empty() ? "" : "; ") + (big ? (bull ? "Big buyer " : "Big seller ") : (bull ? "biggest buy " : "biggest sell ")) + grp(bigD) + " lots";
              if (big) col = R.dir; }
          if (t.empty()) t = std::string("nothing held the ") + (bull ? "low" : "high"); }
      o.lab[1] = "Absorbed"; o.line[1] = t; o.col[1] = col; }
    // 3. HIT BACK
    const Hit H = hitOf(C, R.k, R.dir, last);
    { std::string t; int col = 0;
      if (H.j >= 0) { const double hx = std::max(H.mx, H.bx); t = word(hx) + " hit back " + clock(H.j) + ": " + (bull ? "buyers " : "sellers ") + x1(H.mx) + (H.bx >= 0 ? std::string(", ") + (bull ? "bids " : "offers ") + x1(H.bx) : std::string()); col = R.dir; }
      else if (last - R.k >= HB_N) t = std::string("none - ") + (bull ? "buyers " : "sellers ") + x1(H.bestM) + ", " + (bull ? "bids " : "offers ") + x1(H.bestB) + " (1.9x)";
      else t = std::string("not yet - ") + (bull ? "buyers " : "sellers ") + x1(H.bestM) + ", " + (bull ? "bids " : "offers ") + x1(H.bestB) + " (1.9x)";
      if (recl >= 0) t += ", reclaimed " + clock(recl); else t += ", not reclaimed";
      o.lab[2] = "Hit back"; o.line[2] = t; o.col[2] = col; }
    // the info box
    const bool acc = H.j >= 0 || hasA;
    o.head = clock(R.k) + (bull ? " \xB7 Sell stops run \xB7 " : " \xB7 Buy stops run \xB7 ") + lvl + (R.px > 0 ? std::string(" ") + pxb : std::string());
    o.hc = acc ? R.dir : 0;
    auto row = [&](const std::string& l, const std::string& t, int c, bool b = false) { Row r; r.lab = l; r.text = t; r.col = c; r.bold = b; o.rows.push_back(r); };
    row("Stops", sp >= 0 ? word(sp) + " stop run " + x1(sp) : "n/a", sc);
    if (K.rec) row("Lots", grp(K.aggrC[att]) + (K.sweepSize[att] > 0 ? ", sweep " + grp(K.sweepSize[att]) : std::string()), sc);
    row("Depth", std::to_string(depth) + " ticks", sc);
    if (rec) row("Icebergs", ice > 0 ? std::string(ice >= MANY_ICE ? "Many (" : "") + std::to_string(ice) + (ice >= MANY_ICE ? ")" : "") + (iT > 0 && iS > 0 ? ", " + grp(iT) + " vs " + grp(iS) + " shown" : std::string()) : "none", ice > 0 ? R.dir : 0);
    if (rec) row(bull ? "Big buyer" : "Big seller", bigD > 0 ? grp(bigD) + " lots" + (thr > 0 && bigD >= thr ? " (big)" : "") : "none", thr > 0 && bigD >= thr ? R.dir : 0);
    row("Hit back", H.j >= 0 ? word(std::max(H.mx, H.bx)) + " " + x1(H.mx) + " (1.9x) market" : x1(H.bestM) + " (1.9x) market", H.j >= 0 && !H.limit ? R.dir : 0);
    row("Limit", (H.j >= 0 ? x1(H.bx) : x1(H.bestB)) + " (1.9x) " + (bull ? "bids" : "offers"), H.j >= 0 && H.limit ? R.dir : 0);
    row("Reclaim", recl >= 0 ? clock(recl) + ", " + std::to_string(recl - R.k) + (recl - R.k == 1 ? " candle" : " candles") : "not yet", recl >= 0 ? R.dir : 0);
    row("Odds", std::string(acc ? "A / HL runs 55% vs 19%" : "no A / HL: 19% turned") + (R.loc ? " ?" : ""), 0);
    o.verdict = acc ? (bull ? "Accumulated - bullish" : "Distributed - bearish") : "Not accumulated yet";
    row("Read", o.verdict, acc ? R.dir : 0, true);
    o.ok = true; return o;
}
}  // namespace srr
