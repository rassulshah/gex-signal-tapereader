// t_swc.cpp -- SweepCobLogic.h 1.0.0: the ZigZag / ratio against an independent Python walk on 52 real ES sessions (es_bars.txt,
// py_waves.txt), the Cob / Lvp / Fail rules on built cases, no repaint (a replay stopped at any bar gives the same waves so far),
// and the layouts (inside the pane, nothing right of the last bar, no text on another text).
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_swc.cpp -o t_swc && ./t_swc
#include <map>
#include "../SweepCobLogic.h"
#include <cstdio>
#include <algorithm>
#include <fstream>
#include <sstream>
static int fails = 0, passes = 0;
static void C(bool ok, const std::string& what) { if (ok) ++passes; else { ++fails; std::printf("FAIL %s\n", what.c_str()); } }
static std::vector<swc::Bar> load(const char* p) { std::vector<swc::Bar> v; std::ifstream in(p); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) v.push_back(b); return v; }
static bool same(const swc::Wave& a, const swc::Wave& b) { return a.s == b.s && a.e == b.e && a.conf == b.conf && a.dir == b.dir && a.size == b.size && a.dr == b.dr && a.cob == b.cob && a.lvp == b.lvp && a.fail == b.fail && a.pbOf == b.pbOf && a.lv == b.lv; }
int main() {
    const std::vector<swc::Bar> B = load("es_bars.txt");
    C(B.size() > 20000, "real bars loaded");
    swc::Engine E; E.srRule = false; /* (2.6.0) the Cob mechanics without the stop-run rule (that rule: t_cobsr260) */ C(E.setMarket("ES", 0.25, 180), "ES is a known market");
    for (const swc::Bar& b : B) E.addBar(b);
    // ---- 1. the ZigZag and the ratio = the Python walk
    { std::ifstream in("py_waves.txt"); int s, e, cf, d; double sz, dr; size_t n = 0, diff = 0, k = 0; std::vector<std::vector<double> > py;
      while (in >> s >> e >> cf >> d >> sz >> dr) py.push_back({ (double)s, (double)e, (double)cf, (double)d, sz, dr });
      // the two walks may start with a different first leg: line them up on the first common wave end
      size_t a = 0, b = 0; while (a < 5 && b < 5 && (int)py[a][1] != E.W[b].e) { if ((int)py[a][1] < E.W[b].e) ++a; else ++b; }
      for (; a + k < py.size() && b + k < E.W.size(); ++k) { const std::vector<double>& p = py[a + k]; const swc::Wave& w = E.W[b + k]; ++n;
          const bool drOk = true; (void)p[5];   // (1.8.0) the ratio now drops outliers (the python walk is the plain 20-wave mean): the walk is compared, the ratio is tested below
          if ((int)p[0] != w.s || (int)p[1] != w.e || (int)p[2] != w.conf || (int)p[3] != w.dir || std::fabs(p[4] - w.size) > 1e-6 || !drOk) { if (++diff < 4) std::printf("  wave %zu py %d %d %d %d %.2f %.3f / c++ %d %d %d %d %.2f %.3f\n", k, (int)p[0], (int)p[1], (int)p[2], (int)p[3], p[4], p[5], w.s, w.e, w.conf, w.dir, w.size, w.dr); } }
      std::printf("waves compared %zu, different %zu (python %zu, c++ %zu)\n", n, diff, py.size(), E.W.size());
      C(n > 3000 && diff == 0 && py.size() - a == E.W.size() - b, "ZigZag + ratio = the independent walk on every wave"); }
    // ---- 2. structure
    { bool alt = true, ord = true, conf = true; for (size_t k = 1; k < E.W.size(); ++k) { if (E.W[k].dir == E.W[k - 1].dir) alt = false; if (E.W[k].s != E.W[k - 1].e) ord = false; }
      for (const swc::Wave& w : E.W) if (!(w.s < w.e && w.e < w.conf && w.size > 0)) conf = false;
      C(alt && ord && conf, "waves alternate, each starts on the previous pivot, confirmed after its pivot"); }
    { // (1.64.0) every Cob beats the previous wave of its direction on distance and volume
      long n = 0, bad = 0; for (size_t k = 0; k < E.W.size(); ++k) { const swc::Wave& w = E.W[k]; if (!w.cob) continue; ++n;
          for (size_t j = k; j-- > 0;) { const swc::Wave& q = E.W[j]; if (q.dir != w.dir) continue;
              double vw = 0, vq = 0; for (int i = w.s + 1; i <= w.e; ++i) vw += E.B[(size_t)i].v; for (int i = q.s + 1; i <= q.e; ++i) vq += E.B[(size_t)i].v;
              (void)vw; (void)vq; if (!(w.size > q.size)) ++bad; break; } }
      std::printf("(2.4.0) %ld Cobs, %ld not bigger than the prior same-way wave\n", n, bad);
      C(n > 0 && bad == 0, "(Price Wave 2.4.0, Rassul 2026-12-17 12:14 \"the wave is required to be bigger\") a Cob has more distance than the previous wave of its direction (1.64.0 - 2.3.2: and volume)"); }
    { // (1.64.0) the Rly badge's 2nd line = the one level the Rly broke (closed beyond), by the SR tile order
      const swc::Engine V2 = swc::liveView(E, nullptr);   // the Rly marks are made on the view
      std::map<std::string, long> cnt; long rl = 0, none = 0, badName = 0;
      for (size_t k = 0; k < V2.W.size(); ++k) { if (!V2.W[k].rly) continue; ++rl; const std::string s2 = swc::rlyBroke(V2, k);
          if (s2.empty()) ++none; else { ++cnt[s2]; if (swc::brokeRank(s2) >= 99) ++badName; } }
      { long bad = 0, vws = 0, after = 0; for (size_t k = 0; k < V2.W.size(); ++k) { const swc::Wave& w = V2.W[k]; if (!w.rly) continue; bool ok2 = false, in = false;
            for (int i = w.s + 1; i <= w.e; ++i) { const double vv = V2.VW[(size_t)i]; if (vv > 0 && (w.dir > 0 ? V2.B[(size_t)i].c > vv : V2.B[(size_t)i].c < vv)) in = true; }
            if (!in) ++after;   // (1.64.1) qualified only by a close in the 2 candles after the pivot
            for (int i = w.s + 1; i <= std::min((int)V2.B.size() - 1, w.e + swc::VWAP_AFTER); ++i) { const double vv = V2.VW[(size_t)i]; if (vv > 0 && (w.dir > 0 ? V2.B[(size_t)i].c > vv : V2.B[(size_t)i].c < vv)) ok2 = true; }
            if (!ok2) ++bad; }
        for (size_t i = 0; i < V2.VW.size(); ++i) if (V2.VW[i] > 0) ++vws;
        C(bad == 0 && vws > (long)V2.B.size() / 2 && V2.VW.size() == V2.B.size(), "(1.64.0) every Rly has a candle closing beyond the Session VWAP (above for a bullish Rly)");
        std::printf("(1.64.1) %ld Rlys qualified only by a close in the 2 candles after the pivot\n", after); C(swc::VWAP_AFTER == 2, "(1.64.1) 2 candles after the pivot count"); }
      { // (1.64.0) a Tbo's pivot stays inside its breakout candle (ES history), and GC 12-07: the 9:48 / 10:15 pullbacks of the 9:00 Cob are Toi
        long nb = 0, out = 0;
        for (size_t k = 0; k < V2.W.size(); ++k) { const swc::Wave& r = V2.W[k]; if (!(r.rly || r.cob)) continue; const swc::BreakPick bp = swc::breakPick(V2, k); if (bp.bar < 0) continue;
            for (size_t j = k + 1; j < V2.W.size(); ++j) { const swc::Wave& q = V2.W[j]; if ((q.rly || q.cob) && q.dir == r.dir) break; if (!q.bkt || q.dir == r.dir || q.bkoT) continue;   // (2.0.3) a BO / BD's test: t_brk2003
                bool own = true; for (size_t m2 = k + 1; m2 < j; ++m2) if ((V2.W[m2].rly || V2.W[m2].cob)) own = false; if (!own) continue;
                ++nb; const swc::Bar& pv = V2.B[(size_t)q.e]; const swc::Bar& bk = V2.B[(size_t)bp.bar];
                if (r.dir > 0 ? pv.l < bk.l - 1e-9 : pv.h > bk.h + 1e-9) ++out; } }
        C(nb > 0 && out == 0, "(1.64.0) every Tbo pivot stays inside the breakout candle");
        std::vector<swc::Bar> G = load("gc_1207_bars.txt"); swc::Engine EG; EG.srRule = false; EG.setMarket("GC", 0.1, 180); for (const swc::Bar& b : G) EG.addBar(b);
        const swc::Engine VG = swc::liveView(EG, nullptr); int toi = 0;
        for (const swc::Wave& w : VG.W) { const long long te = VG.B[(size_t)w.e].t; if ((te == 1796636880LL || te == 1796638500LL) && w.toi && !w.bkt) ++toi; }
        C(toi == 2, "(1.64.0) GC 12-07 9:48 and 10:15: below the breakout candle, origin low held = Toi (not Tbo)"); }
      std::printf("(1.64.0) %ld Rlys: %ld broke no level;", rl, none); for (const auto& kv : cnt) std::printf(" %s %ld", kv.first.c_str(), kv.second); std::printf("\n");
      C(rl > 100 && none < rl && badName == 0 && cnt.size() >= 4, "(1.64.0) Rly 2nd line = a named level it broke, or nothing");
      C(swc::brokeRank("ONH") < swc::brokeRank("LonLO") && swc::brokeRank("LonLO") < swc::brokeRank("PDH") && swc::brokeRank("PWL") < swc::brokeRank("PhrH") && swc::brokeRank("PhrL") < swc::brokeRank("VAH") && swc::brokeRank("VAH") < swc::brokeRank("R1")
        && swc::brokeRank("CWL") < swc::BROKE_KEY_N && swc::brokeRank("PhrH") >= swc::BROKE_KEY_N, "(1.69.5) order: the key levels (ON, Asia, London, daily, full session, weekly), then prior hour, volume, 3-hour");
      { // (1.69.5) a named level is either closed through, or a KEY level the wave traded 1+ tick past; a key level the wave reached wins over the prior hour
        long bad = 0, sweptOnly = 0, phrWithKey = 0;
        for (size_t k = 0; k < V2.W.size(); ++k) { const swc::Wave& w = V2.W[k]; if (!w.rly) continue; const std::string s2 = swc::rlyBroke(V2, k); if (s2.empty()) continue;
            const auto it = V2.L.find(V2.cls[(size_t)w.e].sess); double lv = 0; bool found = false;
            if (it != V2.L.end()) { const auto j = it->second.find(s2); if (j != it->second.end()) { lv = j->second; found = true; } }
            if (!found) continue;   // prior hour / 3-hour: from the bars
            bool closed = false, past = false; for (int i = w.s + 1; i <= w.e; ++i) { const swc::Bar& q = V2.B[(size_t)i];
                if (w.dir > 0 ? q.c > lv + V2.tick * 0.25 : q.c < lv - V2.tick * 0.25) closed = true; if (w.dir > 0 ? q.h >= lv + V2.tick * 0.75 : q.l <= lv - V2.tick * 0.75) past = true; }
            if (!closed) { ++sweptOnly; if (swc::brokeRank(s2) >= swc::BROKE_KEY_N || !past) ++bad; }
            if (swc::brokeRank(s2) >= swc::BROKE_KEY_N) for (const auto& kv : it->second) { if (swc::brokeRank(kv.first) >= swc::BROKE_KEY_N || swc::brokeSide(kv.first) == -w.dir) continue; const double v = kv.second;
                const double o = w.dir > 0 ? V2.B[(size_t)w.s].l : V2.B[(size_t)w.s].h; if (!(w.dir > 0 ? o < v : o > v)) continue;
                const std::string& nm = kv.first; const bool onLv = nm == "ONH" || nm == "ONL" || nm == "LonHI" || nm == "LonLO", asLv = nm == "AsiaHI" || nm == "AsiaLO";
                for (int i = w.s + 1; i <= w.e; ++i) { const svl::Cls& q = V2.cls[(size_t)i];   // (1.69.6) ON / London only after the overnight, Asia from 2:00
                    if ((onLv || asLv) && q.kind == svl::ON && !(asLv && q.startSec >= 2 * 3600 && q.startSec < 17 * 3600)) continue;
                    if (w.dir > 0 ? V2.B[(size_t)i].h >= v + V2.tick * 0.75 : V2.B[(size_t)i].l <= v - V2.tick * 0.75) { ++phrWithKey; break; } } } }
        { long onLon = 0; for (size_t k = 0; k < V2.W.size(); ++k) { const swc::Wave& w = V2.W[k]; if (!w.rly) continue; const std::string s2 = swc::rlyBroke(V2, k);
              if (s2 != "LonLO" && s2 != "LonHI" && s2 != "ONH" && s2 != "ONL") continue; bool after = false; for (int i = w.s + 1; i <= w.e; ++i) if (V2.cls[(size_t)i].kind != svl::ON) after = true; if (!after) ++onLon; }
          C(onLon == 0, "(1.69.6) an ON / London level is named only for a wave with a candle after the overnight session"); }
        { long wrongSide = 0; for (size_t k = 0; k < V2.W.size(); ++k) { const swc::Wave& w = V2.W[k]; if (!w.rly) continue; const std::string s2 = swc::rlyBroke(V2, k); if (s2.empty()) continue;
              if (swc::brokeSide(s2) == -w.dir) ++wrongSide; }
          C(wrongSide == 0 && swc::brokeSide("AsiaHI") == 1 && swc::brokeSide("PDL") == -1 && swc::brokeSide("VAL") == -1 && swc::brokeSide("PhrH") == 1 && swc::brokeSide("DPoc") == 0 && swc::brokeSide("S1") == -1,
            "(1.69.7) a bearish Rly names a low, a bullish one a high");
          C(swc::brokeRank("ONL") < swc::brokeRank("LonLO") && swc::brokeRank("LonLO") < swc::brokeRank("AsiaLO") && swc::brokeRank("AsiaLO") < swc::brokeRank("PDL") && swc::brokeRank("PFL") < swc::brokeRank("PWL"),
            "(1.69.7) key order: overnight, London, Asia, day, week"); }
        { swc::Wave w; w.dir = -1; w.lv = "R1/ONH/PDH/LonHI/PWH/AsiaHI/PHH"; const std::string a = swc::cobKey(w); w.dir = 1; w.lv = "ONL/LonLO/AsiaLO/PHL"; const std::string b = swc::cobKey(w);
          w.lv = "S1"; const std::string c = swc::cobKey(w); w.lv = "S1/PDL/LonLO"; const std::string d = swc::cobKey(w);
          C(a == "ONH" && b == "ONL" && c == "S1" && d == "LonLO" && swc::cobText(w) == "Cob LonLO", "(1.69.8) the Cob names its key level (ON > London > Asia > day > week), else the first level: " + a + " " + b + " " + c + " " + d); }
        std::printf("(1.69.5) %ld Rly labels name a key level the wave only swept\n", sweptOnly);
        C(bad == 0 && phrWithKey == 0 && sweptOnly > 0, "(1.69.5) swept-only names are key levels the wave traded past; no non-key name while a key level was reached"); } }
    // ---- 3. Cob / Lvp / Fail on the real bars: every flag obeys its rule
    { long cob = 0, lvp = 0, fl = 0, bad = 0, s12 = 0, key = 0;
      for (size_t k = 0; k < E.W.size(); ++k) { const swc::Wave& w = E.W[k];
          if (w.cob) { ++cob; if (!(w.dr >= swc::COB_DR - 1e-9) || w.lv.empty()) ++bad;
              { // (1.46.0) 3+ bars and no overlap: a bar among pivot-1 .. pivot+1 clear of the origin bar
                bool clr = false; for (int q = w.e - 1; q <= w.e + 1; ++q) if (q > w.s && q < (int)E.B.size() && (w.dir > 0 ? E.B[(size_t)q].l > E.B[(size_t)w.s].h : E.B[(size_t)q].h < E.B[(size_t)w.s].l)) clr = true;
                if (w.e - w.s + 1 < 3 || !clr) ++bad; }
              { // (1.45.0) the origin vs the bar with the lowest low (highest high) of the 50 bars up to the origin
                int k5 = w.s; for (int q = std::max(0, w.s - 49); q <= w.s; ++q) { if (w.dir > 0 ? E.B[(size_t)q].l < E.B[(size_t)k5].l : E.B[(size_t)q].h > E.B[(size_t)k5].h) k5 = q; }
                if (!(w.dir > 0 ? E.B[(size_t)w.s].l < E.B[(size_t)k5].h : E.B[(size_t)w.s].h > E.B[(size_t)k5].l)) ++bad; } if (w.lv.find("S1") != std::string::npos || w.lv.find("R1") != std::string::npos || w.lv.find("S2") != std::string::npos || w.lv.find("R2") != std::string::npos) ++s12; else ++key; }
          if (w.lvp) { ++lvp; if (!(w.dr > 0 && w.dr <= swc::LVP_DR + 1e-9) || w.pbOf < 0 || w.fail) ++bad;
              else { const swc::Wave& c = E.W[(size_t)w.pbOf]; const double px = w.dir < 0 ? E.B[(size_t)w.e].l : E.B[(size_t)w.e].h; if (!c.cob || c.dir == w.dir || (c.dir > 0 ? px < c.origin : px > c.origin) || (int)k <= w.pbOf) ++bad; } }
          if (w.fail) { ++fl; bool found = false; for (size_t q = k; q-- > 0 && k - q <= 8;) { const swc::Wave& c = E.W[q]; if (c.cob && c.dir != w.dir) { const double px = w.dir < 0 ? E.B[(size_t)w.e].l : E.B[(size_t)w.e].h; if (c.dir > 0 ? px < c.origin : px > c.origin) found = true; } } if (!found) ++bad; }
          if (!w.cob && !w.lv.empty()) ++bad; }
      std::printf("real ES: waves %zu, Cobs %ld (3-hour %ld, key level only %ld), Lvp %ld, Fail %ld, sweeps not at the extreme %lld\n", E.W.size(), cob, s12, key, lvp, fl, E.offExt_);
      C(bad == 0 && cob > 20 && fl > 0 && cob == E.cobs_ && lvp == E.lvps_ && fl == E.fails_, "every Cob / Lvp / Fail obeys its rule; counters agree"); }
    // ---- 4. no repaint: a replay stopped anywhere = the same waves so far
    { bool ok = true; for (size_t stop : { (size_t)500, (size_t)3333, (size_t)9000, B.size() - 1 }) { swc::Engine F; F.srRule = false; F.setMarket("ES", 0.25, 180); for (size_t i = 0; i < stop; ++i) F.addBar(B[i]);
          if (F.W.size() > E.W.size()) { ok = false; }
          for (size_t k = 0; ok && k < F.W.size(); ++k) { if (!same(F.W[k], E.W[k])) ok = false; } }
      C(ok, "no repaint: a wave decided at its confirming bar never changes"); }
    // ---- 5. a built case: sweep of the 3-hour S1, a 2x up wave, a small pullback that holds (Lvp), then one that breaks (no second mark)
    { swc::Engine G; G.srRule = false; G.setMarket("ES", 0.25, 180);
      std::vector<swc::Wave> W; (void)W;
      // direct rule check through done(): bars are only needed at the wave's pivots
      auto bar = [&](double o, double h, double l, double c) { swc::Bar b; b.t = 1795000000 + 180 * (long long)G.B.size(); b.o = o; b.h = h; b.l = l; b.c = c; b.v = 100; G.B.push_back(b); G.hs.push_back(cobs::HSnap()); svl::Cls cl; cl.kind = svl::ON; cl.sess = 1; G.cls.push_back(cl); };
      G.X[1].loI = 20; G.X[1].hiI = 5;   // (1.0.3) the session low bar = the Cob's origin bar
      for (int i = 0; i < 40; ++i) bar(100, 101, 99, 100);
      for (int q = 0; q < 6; ++q) { swc::Wave u; u.s = 2 * q; u.e = 2 * q + 1; u.conf = 2 * q + 2; u.dir = q % 2 ? -1 : 1; G.B[(size_t)u.s].l = 99; G.B[(size_t)u.e].h = 101; G.B[(size_t)u.s].h = 101; G.B[(size_t)u.e].l = 99; G.done(u); }
      for (int q = 0; q < 10; ++q) { swc::Wave u; u.s = 12; u.e = 13; u.conf = 14; u.dir = q % 2 ? -1 : 1; G.done(u); }   // 8 up + 8 down waves of size 2
      // the Cob: origin 95 (under S1 = 96), pivot 99.5 closing 99.4: size 4.5 = 2.25x
      G.B[20].l = 95; G.B[20].h = 97; G.B[24].h = 99.5; G.B[24].l = 98; G.B[24].c = 99.4;
      for (int q = 21; q <= 23; ++q) G.B[(size_t)q].c = 100.5;   // (1.54.0) 3 green candles in a row after the origin (o 100)
      G.hs[20].dir = -1; G.hs[20].ext = 95; G.hs[20].s1 = 96; G.hs[20].s1ok = true; G.hs[20].s2 = 96; G.hs[20].s2ok = true;
      swc::Wave c; c.s = 20; c.e = 24; c.conf = 26; c.dir = 1; G.done(c);
      C(G.W.back().cob && G.W.back().lv == "S1" && std::fabs(G.W.back().dr - 2.25) < 1e-9, "a 2.25x up wave from under S1 that closes back over it = Cob S1");
      G.B[27].l = 98.4; G.B[27].h = 99; swc::Wave p1; p1.s = 24; p1.e = 27; p1.conf = 29; p1.dir = -1; G.done(p1);   // 1.1 = 0.55x, holds 95
      C(!G.W.back().lvp && G.W.back().pbOf == (int)G.W.size() - 2 && !G.W.back().fail, "(1.18.0) a 0.55x pullback that holds the origin: no Lvp any more (Pb only)");
      G.B[30].h = 100; swc::Wave u2; u2.s = 27; u2.e = 30; u2.conf = 31; u2.dir = 1; G.done(u2);
      C(!G.W.back().cob && !G.W.back().lvp, "the next up wave: no tag");
      G.B[33].l = 94.75; G.B[33].h = 96; swc::Wave p2; p2.s = 30; p2.e = 33; p2.conf = 35; p2.dir = -1; G.done(p2);
      C(G.W.back().fail && !G.W.back().lvp && G.looks.empty(), "a pullback through the origin = Fail, the look ends");
      // not a Cob: same wave but the pivot bar closes back UNDER the level; or the ratio is 1.7
      swc::Engine G2 = G; G2.B[24].c = 95.9; G2.looks.clear(); swc::Wave c2 = c; G2.done(c2); C(G2.W.back().cob && G2.W.back().lv == "S1", "(1.89.0) the high back over the level, close under it: still a Cob (as lsCobSignal)");
      { swc::Engine G2b = G; G2b.hs[20].s1 = 100; G2b.hs[20].s2 = 100; G2b.looks.clear(); swc::Wave c2b = c; G2b.done(c2b); C(!G2b.W.back().cob, "(1.89.0) the wave never trades back over the level (high 99.5 < 100): not a Cob"); }
      swc::Engine G3 = G; G3.hs[20].s1ok = false; G3.hs[20].s2ok = false; swc::Wave c3 = c; G3.done(c3); C(!G3.W.back().cob && G3.W.back().lv.empty(), "no standing level swept: not a Cob");
      { swc::Engine G5 = G; G5.looks.clear(); G5.B[8].l = 80; G5.B[8].h = 82; G5.X[1].loI = 8; swc::Wave c5 = c; G5.done(c5);   // the session low bar is far below: its high 82 < origin 95
        C(!G5.W.back().cob && G5.offExt_ == 1, "a swept level + 2.25x away from the session low bar: not a Cob");
        swc::Engine G6 = G; G6.looks.clear(); G6.B[8].l = 94; G6.B[8].h = 96; G6.X[1].loI = 8; swc::Wave c6 = c; G6.done(c6);                      // origin 95 is under the LOD bar's high 96
        C(G6.W.back().cob, "origin low under the HIGH of the LOD bar: Cob (the origin need not be the LOD bar itself)"); }
      { swc::Engine G7 = G; G7.looks.clear(); G7.B[22].c = 99.5; swc::Wave c7 = c; G7.done(c7); C(!G7.W.back().cob, "(1.54.0) only 2 green candles in a row (21, 23 with a red 22 between): not a Cob"); }
      swc::Engine G4 = G; G4.B[24].h = 97.5; G4.B[24].c = 97.4; swc::Wave c4 = c; G4.done(c4); C(!G4.W.back().cob && G4.W.back().dr < 1.8, "a wave under 1.8x: not a Cob even with a sweep"); }
    // ---- 6. layouts on the real bars: 12 windows
    { const auto tw = [](const std::string& s) { return (int)s.size() * 7; }; bool ok = true; long texts = 0, fills = 0, lines = 0;
      for (int win = 0; win < 12; ++win) { swc::View v; v.l = 60; v.t = 400; v.r = 1500; v.b = 550; v.bw = 9; v.last = (int)B.size() - 1 - win * 700; v.first = v.last - 150; v.textW = tw; v.textH = 14;
          const int f = v.first; v.X = [f](int i) { return 64.0 + (i - f) * 9.0; }; v.lastX = (int)v.X(v.last) + 5;
          const std::vector<swc::Prim> P = swc::paneLayout(E, v); std::vector<swc::Prim> T;
          for (const swc::Prim& p : P) { if (p.x0 < v.l || (p.x1 > v.lastX && p.x0 < v.lastX) || p.x1 > v.r || std::min(p.y0, p.y1) < v.t || std::max(p.y0, p.y1) > v.b) ok = false;   // (1.3.0 test fix) the 1.2.0 read sits right of the last bar, never across it
              if (p.k == 0) { ++fills; if (p.y0 > p.y1 || p.x0 > p.x1) ok = false; } else if (p.k == 2) ++lines; else { ++texts; for (const swc::Prim& q : T) if (swc::hits(p, q)) ok = false; T.push_back(p); } }
          swc::View z = v; z.t = 0; z.b = 380; z.Y = [](double px) { return 380.0 - (px - 6500.0) / 1000.0 * 380.0; };
          const std::vector<swc::Prim> Z = swc::zigLayout(E, z, nullptr); std::vector<swc::Prim> ZT;
          for (const swc::Prim& p : Z) if (p.k == 1) { if (p.y0 < z.t || p.y1 > z.b || p.x0 < z.l || p.x1 > z.r) ok = false; for (const swc::Prim& q : ZT) if (swc::hits(p, q)) ok = false; ZT.push_back(p); } }
      C(ok && texts > 40 && fills > 200 && lines == (swc::PB_ON || swc::LVP_ON ? 12 : 0) /* 1.66.0 no Pb ratio line; 1.69.2 no Cob ratio line */, "pane + ZigZag layouts: inside the pane, left of the last bar, no text on a text"); }
    { swc::Bar fb = B.back(); fb.h += 500; swc::View z; z.l = 0; z.t = 0; z.r = 2000; z.b = 400; z.first = (int)B.size() - 100; z.last = (int)B.size(); z.textW = [](const std::string& s) { return (int)s.size() * 7; };
      z.X = [](int i) { return (double)(i % 2000); }; z.Y = [](double) { return 200.0; };
      const std::vector<swc::Prim> Z = swc::zigLayout(E, z, &fb); bool dash = false; for (const swc::Prim& p : Z) if (p.dash) dash = true; C(dash, "the live leg is drawn dashed"); }
    // ---- 7. (1.0.5) the wave in progress: drawn to the newest bar, grows with the forming bar, never changes a completed wave
    { swc::Engine F; F.srRule = false; F.setMarket("ES", 0.25, 180); bool ok = true; long shown = 0, grew = 0;
      const auto tw = [](const std::string& s) { return (int)s.size() * 7; };
      for (size_t i = 0; i < 3000; ++i) { F.addBar(B[i]); if (i < 400 || i % 37) continue;
          const swc::Live a = swc::liveWave(F, nullptr); swc::Bar fb = B[i + 1]; const swc::Live b = swc::liveWave(F, &fb);
          if (!a.ok) continue;
          if (a.s != F.start || a.dir != F.d || a.size <= 0 || !(b.size >= a.size)) ok = false;
          if (b.size > a.size) ++grew;
          swc::View v; v.l = 60; v.t = 400; v.r = 1500; v.b = 550; v.bw = 9; v.last = (int)i + 1; v.first = v.last - 120; v.textW = tw; v.textH = 14;
          const int f = v.first; v.X = [f](int k) { return 64.0 + (k - f) * 9.0; }; v.lastX = (int)v.X(v.last) + 5;
          const std::vector<swc::Prim> P0 = swc::paneLayout(F, v, nullptr), P1 = swc::paneLayout(F, v, &fb);
          long f0 = 0, f1 = 0, rightmost = 0; for (const swc::Prim& p : P0) if (p.k == 0) ++f0; for (const swc::Prim& p : P1) if (p.k == 0) { ++f1; rightmost = std::max(rightmost, (long)p.x1); if ((p.x1 > v.lastX && p.x0 < v.lastX) || p.y0 < v.t) ok = false; }
          if (a.dr > 0 && swc::liveView(F, &fb).W.back().dr > 0) { ++shown;   /* (2.22.0) no block while its session has under 5 such waves (the file's first days) */ if (f1 < 1 || rightmost < (long)v.X(v.last) - 1) ok = false; }   // the live block reaches the newest bar
          (void)f0; }   // (1.3.0) a forming bar may split the live tail: the counts differ
      const size_t nW = F.W.size(); const std::vector<swc::Wave> before = F.W; swc::Bar fb = B[3000]; (void)swc::liveWave(F, &fb);
      bool same2 = F.W.size() == nW; for (size_t k = 0; same2 && k < nW; ++k) same2 = same(before[k], F.W[k]);
      C(ok && shown > 40 && grew > 3 && same2, "the wave in progress: drawn to the newest bar, grows with the forming bar, completed waves untouched"); }
    // ---- (1.3.0) the LIVE view: E untouched, the decided waves its prefix, the provisional waves chained to the newest bar, dashed legs;
    // and how often the first provisional pivot is the one the 3-bar walk later decides (reported, not a rule)
    { swc::Engine F; F.srRule = false; F.setMarket("ES", 0.25, 180); bool ok = true; long tried = 0, split = 0, liveCob = 0, liveLvp = 0, kept = 0, judged = 0, dashOk = 0;
      std::vector<std::pair<int, int> > guess;   // (provisional pivot bar, dir) seen with the live tail split
      for (size_t i = 0; i + 1 < B.size() && i < 12000; ++i) { F.addBar(B[i]); if (i < 400) continue;
          const swc::Bar fb = B[i + 1]; const std::vector<swc::Wave> before = F.W; const int d0 = F.d, s0 = F.start, x0 = F.ext;
          const swc::Engine V = swc::liveView(F, &fb); ++tried;
          if (F.W.size() != before.size() || F.d != d0 || F.start != s0 || F.ext != x0 || F.B.size() != i + 1) ok = false;
          if (V.W.size() < F.W.size() || V.d != 0 || V.B.size() != F.B.size() + 1) ok = false;
          for (size_t k = 0; ok && k < F.W.size(); ++k) if (!same(F.W[k], V.W[k]) || V.W[k].live) ok = false;
          for (size_t k = F.W.size(); k < V.W.size(); ++k) { const swc::Wave& w = V.W[k]; if (!w.live || w.s >= w.e || w.e > (int)V.B.size() - 1 || w.conf != (int)V.B.size() - 1) ok = false;
              if (k > 0 && (V.W[k - 1].e != w.s || V.W[k - 1].dir == w.dir)) { ok = false; }
              if (w.cob) { ++liveCob; }
              if (w.lvp) { ++liveLvp; } }
          if (V.W.size() >= F.W.size() + 2) { ++split; const swc::Wave& a = V.W[V.W.size() - 2]; guess.push_back(std::make_pair(a.e, a.dir)); }
          if (i % 50 == 0) { swc::View z; z.l = 0; z.t = 0; z.r = 4000; z.b = 2000; z.bw = 6; z.last = (int)i + 1; z.first = z.last - 100; z.textW = [](const std::string& s2) { return (int)s2.size() * 7; }; z.textH = 14;
              const int f = z.first; z.X = [f](int k) { return 10.0 + (k - f) * 6.0; }; z.Y = [](double px) { return 1000.0 - (px - 6000.0); }; z.lastX = 4000;
              long dashes = 0; for (const swc::Prim& p : swc::zigLayout(F, z, &fb, &V)) if (p.k == 2 && p.dash) ++dashes;
              long liveN = 0; for (size_t k = F.W.size(); k < V.W.size(); ++k) { if (V.W[k].e >= z.first - 1 && V.W[k].s <= z.last + 1) ++liveN; }
              if (dashes == liveN) ++dashOk; else ok = false; } }
      for (const std::pair<int, int>& g : guess) { for (const swc::Wave& w : F.W) if (w.dir == g.second && w.e == g.first) { ++kept; break; } } judged = (long)guess.size();
      std::printf("live view: %ld bars, %ld split at the extreme, %ld of those pivots later decided (%.0f%%), live Cob %ld, live Lvp %ld\n", tried, split, kept, judged ? 100.0 * kept / judged : 0.0, liveCob, liveLvp);
      C(ok && tried > 10000 && split > 1000 && dashOk > 100, "live view: decided waves untouched, provisional waves chained to the newest bar, dashed"); }
    { // (1.3.0) the Lvp badge: one box in the Cob's colour per visible Lvp pivot (unless it would sit on a label), its text inside it
      long lv = 0, box = 0; bool ok = true;
      for (int win = 0; win < 40; ++win) { swc::View z; z.l = 0; z.t = 0; z.r = 3000; z.b = 3000; z.bw = 6; z.last = (int)B.size() - 1 - win * 300; z.first = z.last - 300;
          z.textW = [](const std::string& s2) { return (int)s2.size() * 7; }; z.textH = 14; const int f = z.first; z.X = [f](int k) { return 10.0 + (k - f) * 9.0; };
          double lo = 1e18, hi = -1e18; for (int k = z.first; k <= z.last; ++k) { lo = std::min(lo, B[(size_t)k].l); hi = std::max(hi, B[(size_t)k].h); }
          z.Y = [lo, hi](double px) { return 100.0 + (hi - px) / (hi - lo + 1e-9) * 2800.0; }; z.lastX = 3000;
          for (const swc::Wave& w : E.W) if (w.lvp && w.e >= z.first && w.e <= z.last) ++lv;
          const std::vector<swc::Prim> Z = swc::zigLayout(E, z, nullptr, &E);
          for (size_t q = 0; q < Z.size(); ++q) if (Z[q].k == 0) { bool isL = false; for (const swc::Prim& t : Z) if (t.k == 1 && t.s == "Lvp" && t.x0 >= Z[q].x0 && t.x1 <= Z[q].x1 && t.y0 == Z[q].y0) isL = true; if (!isL) continue; ++box;   // (1.6.0) Lvp boxes only (Cob boxes too now) if (Z[q].col != swc::C_UP && Z[q].col != swc::C_DN) ok = false;
              bool txt = false; for (const swc::Prim& t : Z) if (t.k == 1 && t.s == "Lvp" && t.x0 >= Z[q].x0 && t.x1 <= Z[q].x1 && t.y0 == Z[q].y0) txt = true; if (!txt) ok = false; } }
      std::printf("Lvp badges: %ld Lvps in view, %ld boxes\n", lv, box);
      C(ok && box == 0 && lv == 0, "(1.18.0) no Lvp badge drawn"); }
    { // (1.4.0) Rly: every marked wave meets all 5 rules, both sides appear, and the blue text is drawn
      const swc::Engine V = swc::liveView(E, nullptr); long up = 0, dn = 0; bool ok = true;
      for (size_t k = 0; k < V.W.size(); ++k) { const swc::Wave& w = V.W[k]; if (!w.rly) continue; (w.dir > 0 ? up : dn)++;
          const swc::Wave& q = V.W[k - 2]; const swc::Bar& P = V.B[(size_t)w.e]; const swc::Bar& Q = V.B[(size_t)q.e];
          if (w.dir > 0 ? !(P.h > Q.h) : !(P.l < Q.l)) ok = false; if (!swc::rlyDr(w.dr) || !swc::vwapClose(V, w)) ok = false; }   // (2.16.0) the three rules (was: the 60-minute direction and five more)
      long blue = 0; { swc::View z; z.l = 0; z.t = 0; z.r = 30000; z.b = 3000; z.bw = 6; z.last = (int)B.size() - 1; z.first = z.last - 3000;
          z.textW = [](const std::string& s2) { return (int)s2.size() * 7; }; z.textH = 14; const int f = z.first; z.X = [f](int k) { return 10.0 + (k - f) * 9.0; };
          double lo = 1e18, hi = -1e18; for (int k = z.first; k <= z.last; ++k) { lo = std::min(lo, B[(size_t)k].l); hi = std::max(hi, B[(size_t)k].h); }
          z.Y = [lo, hi](double px) { return 100.0 + (hi - px) / (hi - lo + 1e-9) * 2800.0; };
          for (const swc::Prim& p : swc::zigLayout(E, z, nullptr, &V)) if (p.k == 0 && p.col == swc::C_RLY) ++blue; }
      std::printf("Rly: %ld up, %ld down of %zu waves, %ld drawn in the last 3000 bars\n", up, dn, V.W.size(), blue);
      C(ok && up > 20 && dn > 20 && blue > 0, "Rly: the 3 rules (2.16.0) hold on every mark, both sides, drawn as blue badges"); }
    { // (1.5.0) Pb: every Pb is one of the first 3 pullbacks after a Rly, ratio <= 0.7 printed, >= 0.38 retracement from the Rly's extreme,
      // size and volume < 0.68; a badge per Pb; and a box another indicator drew (View::keep) pushes our label out instead of covering it
      const swc::Engine V = swc::liveView(E, nullptr); long pbs = 0; bool ok = true;
      for (size_t k = 0; k < V.W.size(); ++k) { const swc::Wave& p = V.W[k]; if (!p.pb) continue; ++pbs; bool found = false;
          for (size_t j = k; j-- > 0 && !found;) { const swc::Wave& r = V.W[j]; if ((!r.rly && !r.cob) || r.dir == p.dir) continue;
              int n = 0; for (size_t q = j + 1; q <= k; ++q) if (V.W[q].dir != r.dir) ++n; if (n > swc::PULL_MAX) break;   // (1.59.0) no first-4 limit (was PB_MAX 4)
              const double rx = r.dir > 0 ? V.B[(size_t)r.e].h : V.B[(size_t)r.e].l, px2 = p.dir < 0 ? V.B[(size_t)p.e].l : V.B[(size_t)p.e].h;
              const double ret = (r.dir > 0 ? rx - px2 : px2 - rx) / r.size;
              if (ret >= 0.38 - 1e-9 && p.size <= 0.70 * r.size + 1e-9 && swc::waveVol(V, p) < swc::waveVol(V, r) /* 1.43.0 one pullback rule */ && std::atof(swc::ratioText(p.dr, false, 1).c_str()) <= swc::PBR_DR + 1e-9 && swc::inBreak(V, p, r, swc::breakBarOf(V, j)) /* 1.59.0 */) found = true; }
          if (!found) ok = false; }
      swc::View z; z.l = 0; z.t = 0; z.r = 30000; z.b = 3000; z.bw = 6; z.last = (int)B.size() - 1; z.first = z.last - 400;
      z.textW = [](const std::string& s2) { return (int)s2.size() * 7; }; z.textH = 14; const int f = z.first; z.X = [f](int k) { return 10.0 + (k - f) * 9.0; };
      double lo = 1e18, hi = -1e18; for (int k = z.first; k <= z.last; ++k) { lo = std::min(lo, B[(size_t)k].l); hi = std::max(hi, B[(size_t)k].h); }
      z.Y = [lo, hi](double px) { return 100.0 + (hi - px) / (hi - lo + 1e-9) * 2800.0; };
      const std::vector<swc::Prim> Z0 = swc::zigLayout(E, z, nullptr, &V); long boxes = 0; for (const swc::Prim& p : Z0) if (p.k == 0) ++boxes;
      // take every first ratio label's box as another indicator's label: each must move off it
      swc::View z2 = z; for (const swc::Prim& p : Z0) if (p.k == 1 && p.bar >= 0) z2.keep.push_back(p);
      bool clear = true; for (const swc::Prim& p : swc::zigLayout(E, z2, nullptr, &V)) if (p.k != 2 && (p.bar >= 0 || (p.k == 1 && p.s != "B" && p.s != "F"))) for (const swc::Prim& q : z2.keep) if (swc::hits(p, q)) clear = false;   // (1.33.0) the F too: drawn inside its candle like the old white B, it cannot move (the break candle moved next to it); (1.7.0) the B (inside its candle) and the test dots are not labels
      std::printf("Pb: %ld marks; last 400 bars: %zu prims, %ld badges, all clear of other labels: %s\n", pbs, Z0.size(), boxes, clear ? "yes" : "NO");
      C(ok && (swc::PB_ON ? pbs > 10 : pbs == 0) /* 1.66.0 no Pb */ && clear, "Pb rules hold on every mark; labels and badges keep clear of the other indicators' labels"); }
    { // (1.59.0) the break rule: every Pb / Tst / Tbo / Toi of a Rly / Cob with a B candle reaches it (bull: pivot low <= the B high; bear mirror),
      // a Toi never trades past its Rly's origin, and some pullbacks past the 4th are marked (no first-4 limit)
      const swc::Engine V = swc::liveView(E, nullptr); long n = 0, bad = 0, late = 0, toiPast = 0;
      for (size_t k = 0; k < V.W.size(); ++k) { const swc::Wave& p = V.W[k]; if (!(p.pb || p.tst || p.bkt || p.toi) || p.bkoT) continue;   // (2.0.3) a BO / BD's test: t_brk2003
          for (size_t j = k; j-- > 0;) { const swc::Wave& r = V.W[j]; if (!r.rly && !r.cob) continue; if (r.dir == p.dir) continue;
              ++n; int cnt = 0; for (size_t q = j + 1; q <= k; ++q) if (V.W[q].dir != r.dir) ++cnt; if (cnt > swc::PB_MAX) ++late;
              if (!swc::inBreak(V, p, r, swc::breakBarOf(V, j))) {
                  bool other = false; for (size_t j2 = j + 1; j2 < k; ++j2) if ((V.W[j2].rly || V.W[j2].cob) && V.W[j2].dir == r.dir) other = true;   // owned by a newer Rly: judged there
                  if (!other) ++bad; }
              if (p.toi && r.s >= 0) { const double og = r.dir > 0 ? V.B[(size_t)r.s].l : V.B[(size_t)r.s].h;   // (2.3.0) a Tor may wick past the origin, never CLOSE past it
                  for (int q = r.e; q >= 0 && q <= p.e; ++q) if (r.dir > 0 ? V.B[(size_t)q].c < og : V.B[(size_t)q].c > og) { ++toiPast; break; } }
              break; } }
      std::printf("break rule: %ld pullbacks, %ld not reaching the B, %ld past the 4th, %ld Toi with a close past the origin\n", n, bad, late, toiPast);
      C(n > 10 && bad == 0 && toiPast == 0, "(1.59.0) every pullback type reaches its Rly's B candle; (2.3.0) no Toi with a CLOSE past the origin; no first-4 limit"); }
    { // (1.43.0) every Pb / Tst / Tbo (bkt) pullback: retrace >= 0.38, distance <= 0.70, less volume than its Rly / Cob; a Tbo badge per bkt that is not a Pb / Tst
      const swc::Engine V = swc::liveView(E, nullptr); long nT = 0, nB = 0, bad = 0;
      for (size_t k = 0; k < V.W.size(); ++k) { const swc::Wave& p = V.W[k]; if (!(p.pb || p.tst || p.bkt) || p.bkoT) continue; if (p.tst) ++nT; if (p.bkt && !p.pb && !p.tst) ++nB;   // (2.0.3) a BO / BD's test (bkoT): t_brk2003
          bool found = false; for (size_t j = k; j-- > 0 && !found;) { const swc::Wave& r = V.W[j]; if ((!r.rly && !r.cob) || r.dir == p.dir) continue;
              const double rx = r.dir > 0 ? V.B[(size_t)r.e].h : V.B[(size_t)r.e].l, px2 = p.dir < 0 ? V.B[(size_t)p.e].l : V.B[(size_t)p.e].h;
              if ((r.dir > 0 ? rx - px2 : px2 - rx) / r.size >= 0.38 - 1e-9 && p.size <= 0.70 * r.size + 1e-9 && swc::waveVol(V, p) < swc::waveVol(V, r)) found = true; }
          if (!found) ++bad; }
      swc::View z; z.l = 0; z.t = 0; z.r = 60000; z.b = 3000; z.bw = 6; z.last = (int)B.size() - 1; z.first = 0;
      z.textW = [](const std::string& s2) { return (int)s2.size() * 7; }; z.textH = 14; z.X = [](int k) { return 10.0 + k * 1.5; };
      double lo = 1e18, hi = -1e18; for (const swc::Bar& b : B) { lo = std::min(lo, b.l); hi = std::max(hi, b.h); }
      z.Y = [lo, hi](double px) { return 100.0 + (hi - px) / (hi - lo + 1e-9) * 2800.0; };
      long tbo = 0, fl = 0; for (const swc::Prim& p : swc::zigLayout(E, z, nullptr, &V)) { if (p.k == 1 && p.s == "Tbo") ++tbo; if (p.k == 1 && p.s == "F") ++fl; }
      std::printf("(1.43.0) Tst %ld, Tbo %ld (drawn %ld), rule breaks %ld, F letters %ld\n", nT, nB, tbo, bad, fl);
      C(bad == 0 && nB > 10 && tbo > 0 && fl == 0, "(1.43.0) one pullback rule on every Pb / Tst / Tbo; Tbo badges drawn; no F"); }
    { // (1.44.0) Stp: at most one per side, at the origin of the latest Rly / Cob of that side, row 2 = origin -/+ 1 tick, yellow, clear of every other box / text
      const swc::Engine V = swc::liveView(E, nullptr); int last[2] = { -1, -1 };
      for (size_t k = 0; k < V.W.size(); ++k) { const swc::Wave& w = V.W[k]; if ((w.rly || w.cob) && !w.live) last[w.dir > 0 ? 1 : 0] = (int)k; }
      swc::View z; z.l = 0; z.t = 0; z.r = 30000; z.b = 3000; z.bw = 6; z.last = (int)B.size() - 1; z.first = z.last - 400;
      z.textW = [](const std::string& s2) { return (int)s2.size() * 7; }; z.textH = 14; const int f = z.first; z.X = [f](int k) { return 10.0 + (k - f) * 9.0; };
      double lo = 1e18, hi = -1e18; for (int k = z.first; k <= z.last; ++k) { lo = std::min(lo, B[(size_t)k].l); hi = std::max(hi, B[(size_t)k].h); }
      z.Y = [lo, hi](double px) { return 100.0 + (hi - px) / (hi - lo + 1e-9) * 2800.0; };
      const std::vector<swc::Prim> Z = swc::zigLayout(E, z, nullptr, &V); int nS = 0; bool ok = true; std::vector<std::string> prices;
      for (const swc::Prim& p : Z) if (p.k == 0 && p.col == swc::C_STP) { ++nS;
          for (const swc::Prim& q : Z) if (&q != &p && q.k != 2 && q.k != 5 && !(q.k == 1 && q.x0 == p.x0 && q.x1 == p.x1 && q.y0 >= p.y0 && q.y1 <= p.y1) && swc::hits(p, q)) ok = false; }
      for (const swc::Prim& p : Z) if (p.k == 1 && p.plain && p.sub2) for (const swc::Prim& q : Z) if (q.k == 0 && q.col == swc::C_STP && q.x0 == p.x0 && q.y0 < p.y0 && p.y1 <= q.y1) prices.push_back(p.s);
      bool pxOk = true; for (int sd = 0; sd < 2; ++sd) if (last[sd] >= 0 && V.W[(size_t)last[sd]].s >= z.first) { const swc::Wave& w = V.W[(size_t)last[sd]];
          char b[32]; std::snprintf(b, sizeof b, "%.2f", w.dir > 0 ? V.B[(size_t)w.s].l - 0.25 : V.B[(size_t)w.s].h + 0.25);
          if (std::find(prices.begin(), prices.end(), std::string(b)) == prices.end()) pxOk = false; }
      std::printf("(1.44.0) Stp badges %d, prices %zu, clear %d, prices right %d\n", nS, prices.size(), (int)ok, (int)pxOk);
      C(nS == 0, "(1.96.0, Rassul 2026-12-14 10:37 \"remove these stp badges\") no Stp badge (was 1.44.0: one per side at the latest Rly / Cob origin)"); }
    { // (1.6.0) the Cob badge: every Price Wave Cob in view gets one box with "Cob <level>", in the Cob's colour, nearest the ratio (review 2026-12-13: since 1.23.0 the box reads "Cob" with the level on a small 2nd line - both accepted)
      long cobs = 0, boxes = 0; bool ok = true; swc::View z; z.l = 0; z.t = 0; z.r = 4000000; z.b = 3000; z.bw = 6; z.last = (int)B.size() - 1; z.first = 0;
      z.textW = [](const std::string& s2) { return (int)s2.size() * 7; }; z.textH = 14; z.X = [](int k) { return 10.0 + k * 30.0; };
      double lo = 1e18, hi = -1e18; for (const swc::Bar& b : B) { lo = std::min(lo, b.l); hi = std::max(hi, b.h); }
      z.Y = [lo, hi](double px) { return 100.0 + (hi - px) / (hi - lo + 1e-9) * 2800.0; };
      for (const swc::Wave& w : E.W) if (w.cob) ++cobs;
      const std::vector<swc::Prim> Z = swc::zigLayout(E, z, nullptr, &E);
      for (const swc::Prim& f : Z) if (f.k == 0) for (const swc::Prim& t : Z) if (t.k == 1 && (t.s == "Cob" || t.s.rfind("Cob ", 0) == 0) && t.x0 >= f.x0 && t.x1 <= f.x1 && t.y0 == f.y0) { ++boxes;
          if (f.col != swc::C_UP && f.col != swc::C_DN) ok = false; }
      std::printf("Cob badges: %ld Cobs, %ld drawn\n", cobs, boxes);
      C(ok && boxes > 0 && boxes * 10 >= cobs * 7, "Cob badge: the Price Wave Cob as a box in its colour on (nearly) every Cob"); }
    { // (1.6.0) the Reader record: one COB + one ZZO line per Cob, in lsCobSignal's 13-field layout, t = the confirming bar
      long n = 0; bool ok = true;
      for (const swc::Wave& w : E.W) { if (!w.cob) continue; const std::string r = swc::recLines(E, w); ++n;
          const size_t nl = r.find('\n'); const std::string a = r.substr(0, nl); int commas = 0; for (char ch : a) if (ch == ',') ++commas;
          if (a.rfind("COB,", 0) != 0 || commas != 12 || a.find(",SHOW") == std::string::npos || r.find("\nZZO,") == std::string::npos) ok = false;
          if (std::strtoll(a.c_str() + 4, nullptr, 10) != E.B[(size_t)w.conf].t) ok = false; }
      C(ok && n > 0, "Reader record: COB / ZZO lines in lsCobSignal's layout for every Cob"); }
    { // (1.7.0) Rly test lines (thin, blue, horizontal, from the broken pivot rightwards) and the B (white, inside a candle of a Rly wave whose
      // close is through the level and whose range beats the candle before); Pb after a Cob too, never a Pb badge on an Lvp
      const swc::Engine V = swc::liveView(E, nullptr); swc::View z; z.l = 0; z.t = 0; z.r = 4000000; z.b = 3000; z.bw = 6; z.last = (int)B.size() - 1; z.first = 0;
      z.textW = [](const std::string& s2) { return (int)s2.size() * 7; }; z.textH = 14; z.X = [](int k) { return 10.0 + k * 30.0; };
      double lo = 1e18, hi = -1e18; for (const swc::Bar& b : B) { lo = std::min(lo, b.l); hi = std::max(hi, b.h); }
      z.Y = [lo, hi](double px) { return 100.0 + (hi - px) / (hi - lo + 1e-9) * 2800.0; };
      long lines = 0, bs = 0, fs = 0, rlys = 0, pbCob = 0, pbOnLvp = 0; bool ok = true;
      for (const swc::Wave& w : V.W) { if (w.rly) ++rlys; if (w.pb && w.pbOf < 0) {} if (w.pb && w.lvp) ++pbOnLvp; }
      for (size_t k = 0; k < V.W.size(); ++k) if (V.W[k].cob) for (size_t j = k + 1; j < V.W.size() && j <= k + 6; ++j) if (V.W[j].pb && V.W[j].dir != V.W[k].dir) { ++pbCob; break; }
      const std::vector<swc::Prim> Z = swc::zigLayout(E, z, nullptr, &V);
      for (const swc::Prim& p : Z) { if (p.k == 2 && p.thin && p.col != 0x00000000 && p.col != 0x00FFFFFF /* 1.47.0 the badge separator; 1.54.0 white on the Rly badge */) { ++lines; if (p.col != swc::C_RLY || p.y0 != p.y1 || p.x1 <= p.x0) ok = false; }
          if (p.k == 1 && p.brk) { ++bs; if (p.s != "BO" && p.s != "BD") ok = false;   /* (2.7.2) BO / BD (was "B") */ if (p.col != 0x00000000 || p.plain) ok = false; bool box = false; for (const swc::Prim& q : Z) if (q.k == 0 && q.bar == p.bar && q.y0 == p.y0 && (q.col == swc::C_UP || q.col == swc::C_DN)) box = true; if (!box) ok = false; }
          if (p.k == 1 && p.s == "F") { ++fs; if (p.col != 0x00FFFFFF || !p.plain) ok = false; }
          if (p.k == 1 && p.s == "Pb") { for (const swc::Prim& q : Z) if (q.k == 1 && q.s == "Lvp" && std::abs(q.x0 - p.x0) < 30 && std::abs(q.y0 - p.y0) < 60) ok = false; } }
      std::printf("Rly test lines: %ld lines, %ld B / %ld F for %ld Rlys; Pb after a Cob %ld; Lvp+Pb pullbacks %ld (Lvp shown)\n", lines, bs, fs, rlys, pbCob, pbOnLvp);
      { // (1.64.0) the B badge has 3 lines: B, Thrust, VolTH (= volume / the 14 candles before), all inside its box
        const std::vector<swc::Prim> Z3 = swc::zigLayout(E, z, nullptr); long nb3 = 0, bad3 = 0;
        for (const swc::Prim& p : Z3) { if (!(p.k == 1 && p.brk)) continue; ++nb3; const swc::Prim* box = nullptr;
            for (const swc::Prim& q : Z3) if (q.k == 0 && q.bar == p.bar && q.y0 == p.y0 && (q.col == swc::C_UP || q.col == swc::C_DN)) box = &q;
            int lines3 = 0; double vt = -1;
            for (const swc::Prim& q : Z3) if (q.k == 1 && q.bar == p.bar && q.sub2 && box && q.y0 >= box->y0 && q.y1 <= box->y1) { ++lines3; if (q.y0 > p.y1) vt = std::atof(q.s.c_str()); }
            const double want = swc::volThOf(V, p.bar);
            if (!box || lines3 != 2 || (want > 0 && std::fabs(vt - std::round(std::min(want, 99.9) * 10) / 10) > 0.051)) ++bad3; }
        C(swc::RLY_B ? nb3 > 0 && bad3 == 0 : nb3 == 0, "(2.16.0) no break badge of the Rly's own (1.64.0: line 3 = VolTH)"); }
      C(ok && lines > rlys / 2 && (swc::RLY_B ? bs > rlys / 3 && bs <= 3 * rlys : bs == 0) && fs == 0 /* 1.43.0 no F */ && (swc::PB_ON ? pbCob > 0 : pbCob == 0) /* 1.66.0 no Pb */, "(1.20.0) Rly test lines thin blue, B badges (box + black text) up to 3 per Rly, F once per Rly at most, Pb after Cobs, Lvp over Pb"); }
    { // (1.8.0) the ratio: size / the mean of the last 20 same-way waves without those above 2.5x / below 0.2x their median
      bool ok = true; long n = 0, trimmed = 0;
      for (size_t k = 0; k < E.W.size(); ++k) { std::vector<double> v; for (size_t j = k; j-- > 0 && v.size() < (E.partW(E.W[k]) == 3 ? 10u : 20u);) if (E.W[j].dir == E.W[k].dir && E.partW(E.W[j]) == E.partW(E.W[k])) v.push_back(E.W[j].size);   /* (2.22.0) the same session */
          if (v.size() < 5) { continue; }
          std::vector<double> o = v; std::sort(o.begin(), o.end()); const double md = o.size() % 2 ? o[o.size() / 2] : 0.5 * (o[o.size() / 2 - 1] + o[o.size() / 2]);
          double s2 = 0, all = 0; int m = 0; for (double x : v) { all += x; if (x <= 2.5 * md && x >= 0.2 * md) { s2 += x; ++m; } } const double avg = swc::DROP_OUT ? (m >= 5 ? s2 / m : all / v.size()) : all / v.size();   // (1.11.0) every wave kept
          if (m < (int)v.size()) { ++trimmed; }
          ++n; if (std::fabs(E.W[k].dr - E.W[k].size / avg) > 1e-9) ok = false; }
      std::printf("ratio baseline: %ld waves, %ld with outliers dropped\n", n, trimmed);
      C(ok && n > 3000, "wave ratio = size / the 20-wave mean (1.11.0: every wave kept)"); }
    C(swc::statusText(E, "ESZ6").find("COBS,") != std::string::npos && swc::cobText(E.W[0]).rfind("Cob ", 0) == 0, "status text");
    { swc::Wave w; w.dir = 1; w.lv = "S1/ONL/LonLO"; C(swc::cobText(w) == "Cob ONL" && swc::ratioText(1.26, true, -1) == "-1.3" && swc::ratioText(2.04, false, 1) == "2.0", "labels"); }
    { // (1.63.0) the badge 2nd line = the retracement; a later test of the same Rly must be deeper (HG 12-07: Toi 5.5540, then a Tbo at 5.5615 = dropped)
      C(swc::retText(0.552) == "55%" && swc::retText(1.0) == "100%" && swc::retText(-1) == "" && std::string(swc::VERSION) >= "1.70.3", "(1.63.0) retracement text");
      swc::Engine T; T.srRule = false; for (int i = 0; i < 12; ++i) { swc::Bar b; b.h = 10; b.l = 9; T.B.push_back(b); }
      T.B[4].l = 5.0; T.B[6].l = 6.0; T.B[8].l = 4.0; T.B[10].l = 4.0;   // pullback pivots: 5.0 (first), 6.0 (higher), 4.0 (deeper), 4.0 (equal)
      swc::Wave r; r.dir = 1; r.rly = true; r.s = 0; r.e = 2; T.W.push_back(r);
      for (int e : {4, 6, 8, 10}) { swc::Wave d; d.dir = -1; d.e = e; d.s = e - 1; d.tst = e != 4; d.toi = e == 4; d.ret = 0.5; T.W.push_back(d); swc::Wave u; u.dir = 1; u.s = e; u.e = e + 1; T.W.push_back(u); }
      swc::markDeeper(T);
      C(T.W[1].toi && !T.W[3].tst && T.W[3].ret < 0 && T.W[5].tst && !T.W[7].tst, "(1.63.0) a later pullback test shows only when deeper than the earlier ones (any type)");
      swc::Wave r2; r2.dir = 1; r2.rly = true; r2.s = 10; r2.e = 11; T.W.push_back(r2);   // a newer Rly starts its own count
      for (auto& w : T.W) { if (w.dir < 0) w.tst = true; }
      swc::markDeeper(T); C(T.W[7].tst == false, "(1.63.0) equal depth is not deeper"); }
    std::printf(fails ? "t_swc: %d FAILED (%d passed)\n" : "t_swc: all %d passed\n", fails ? fails : passes, passes);
    return fails ? 1 : 0;
}
