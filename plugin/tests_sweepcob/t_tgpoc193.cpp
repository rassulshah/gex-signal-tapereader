// t_tgpoc193.cpp - Price Wave 1.93.0 THE TgPoc BADGE (Rassul 2026-12-12 17:48 CT "like the Tlpoc, i want to identify target poc too", 17:58
// "TgPoc", 18:13 "it looks correct", 18:14 "yes"): on the Liquidity column's wave (LRA_TGC_), the first candle after the extreme candle that
// reaches the TgPoc of the candle before gets a violet "TgPoc" badge with the extension; the look ends at a trade through the origin; a reached
// one is kept by its candle (no repaint); not on the 3-hour charts.
// g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -I.. t_tgpoc193.cpp
#include <cmath>
#include "../SweepCobLogic.h"
#include <cstdio>
#include <string>
static int np = 0, nf = 0; static void chk(bool c, const char* m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m); } }
// flat 0-29, the Rly 30-39 from 99 to 120 (extreme candle 39: high 120), the pullback 40-45 to 109.5, then 46-47 up to 113, 48 (high 121.0), 49 (high 121.8), 50 (high 122.5)
static swc::Engine eng(double G = 121.5, double org = 99, long long gFrom = 42) {
    swc::Engine T; T.rrGate = false; long long t = 1796000000;
    for (int i = 0; i < 30; ++i) { swc::Bar b; b.t = t; b.o = 100; b.h = 101; b.l = 99; b.c = 100; b.v = 100; T.B.push_back(b); t += 180; }
    for (int i = 0; i < 10; ++i) { swc::Bar b; b.t = t; b.o = 100 + i * 2; b.h = 102 + i * 2; b.l = 99.5 + i * 2; b.c = 101.5 + i * 2; b.v = 300; T.B.push_back(b); t += 180; }
    for (int i = 0; i < 6; ++i) { swc::Bar b; b.t = t; b.o = 119 - i * 1.6; b.h = 119.5 - i * 1.6; b.l = 117.5 - i * 1.6; b.c = 118 - i * 1.6; b.v = 100; T.B.push_back(b); t += 180; }
    T.B[45].l = 109.5; T.B[45].h = 111.5;
    const double hs[5] = { 112.5, 113, 121.0, 121.8, 122.5 };
    for (int i = 0; i < 5; ++i) { swc::Bar b; b.t = t; b.o = hs[i] - 2; b.h = hs[i]; b.l = hs[i] - 2.5; b.c = hs[i] - 0.3; b.v = 100; T.B.push_back(b); t += 180; }   // 46-50
    swc::Wave a; a.s = 0; a.e = 29; a.dir = -1; swc::Wave b; b.s = 0; b.e = 1; b.dir = 1;
    swc::Wave r; r.s = 29; r.e = 39; r.dir = 1; r.rly = true; r.size = 120 - 99; r.origin = 99;
    swc::Wave p; p.s = 39; p.e = 45; p.dir = -1; p.size = 120 - 109.5;
    swc::Wave u; u.s = 45; u.e = 50; u.dir = 1;
    T.W = { b, a, r, p, u };
    T.tgf.dir = 1; T.tgf.org = org; T.tgf.ext = 120; T.tgf.h = { { T.B[40].t, 0.0 }, { T.B[(size_t)gFrom].t, G } };
    return T;
}
int main() {
    { swc::Engine T = eng(); swc::markTgPoc(T); const swc::Wave& r = T.W[2];
      chk(r.tgp == 49 && r.tgx == 121.5 && std::fabs(r.tge - 22.5 / 21) < 1e-9, "the first candle reaching the TgPoc (121.5) of the candle before: 49 (48 reached 121.0 only), extension 1.07");
      chk(T.W[3].tgp < 0 && T.W[4].tgp < 0, "only the Rly carries it"); }
    { swc::Engine T = eng(121.5, 99, 49); swc::markTgPoc(T); chk(T.W[2].tgp == 50, "a TgPoc first shown at candle 49's close: candle 49 cannot use it - 50 reaches it"); }
    { swc::Engine T = eng(121.0); swc::markTgPoc(T); chk(T.W[2].tgp == 48, "at the TgPoc exactly (121.0): reached"); }
    { swc::Engine T = eng(); T.B[46].l = 98.5; T.B[46].c = std::max(T.B[46].c, 99.5); swc::markTgPoc(T); chk(T.W[2].tgp == 49, "(2.3.0) a candle WICKS through the origin first: the targets go on, the badge at 49"); }
    { swc::Engine T = eng(); T.B[46].l = 98.5; T.B[46].c = 98.75; T.B[46].o = std::max(T.B[46].o, 98.75); swc::markTgPoc(T); chk(T.W[2].tgp < 0, "(2.3.0) a candle CLOSES through the origin first: the targets ended, no badge"); }
    { swc::Engine T = eng(121.5, 98); swc::markTgPoc(T); chk(T.W[2].tgp < 0, "another wave (the feed's origin a point off): none"); }
    { swc::Engine T = eng(130.0); swc::markTgPoc(T); chk(T.W[2].tgp < 0, "never reached: none"); }
    { swc::Engine T = eng(); T.tgf = swc::LpFeed(); swc::markTgPoc(T); chk(T.W[2].tgp < 0, "no Liquidity column: none"); }
    { swc::Engine T = eng(); swc::TgKeep g; g.dir = 1; g.px = 121.5; g.org = 99; g.te = T.B[39].t; T.tgKeep[T.B[49].t] = g; T.tgf = swc::LpFeed(); swc::markTgPoc(T);
      chk(T.W[2].tgp == 49 && T.W[2].tgx == 121.5, "kept: still there when the column moved on (no repaint)"); }
    { swc::Engine T = eng(130.0); swc::TgKeep g; g.dir = 1; g.px = 121.5; g.org = 99; g.te = T.B[39].t; T.tgKeep[T.B[49].t] = g; swc::markTgPoc(T);
      chk(T.W[2].tgp == 49, "kept wins over the feed's newer value"); }
    { swc::Engine T = eng(); swc::TgKeep g; g.dir = 1; g.px = 121.5; g.org = 95; g.te = T.B[39].t; T.tgKeep[T.B[49].t] = g; T.tgf = swc::LpFeed(); swc::markTgPoc(T);
      chk(T.W[2].tgp < 0, "a keep of another wave (origin 95) is not applied"); }
    { swc::Engine T = eng(); swc::TgKeep g; g.dir = 1; g.px = 121.5; g.org = 99; g.te = T.B[39].t; T.tgKeep[T.B[30].t] = g; T.tgf = swc::LpFeed(); swc::markTgPoc(T);
      chk(T.W[2].tgp < 0, "a keep before the extreme candle is not this wave's"); }
    { swc::Engine T = eng(); swc::TgKeep g; g.dir = 1; g.px = 121.5; g.org = 99; g.te = T.B[38].t; T.tgKeep[T.B[49].t] = g; T.tgf = swc::LpFeed(); swc::markTgPoc(T);
      chk(T.W[2].tgp < 0, "(review) a keep of another Rly from the same origin (its extreme candle 38) is not this one's"); }
    // (review) two Rlys from the same origin price: each keeps only its own hit
    {   swc::Engine T = eng(); swc::Wave r2 = T.W[2]; r2.s = 46; r2.e = 48; r2.origin = 99; T.W.push_back(r2);
        swc::TgKeep g; g.dir = 1; g.px = 121.8; g.org = 99; g.te = T.B[48].t; T.tgKeep[T.B[49].t] = g; T.tgf = swc::LpFeed(); swc::markTgPoc(T);
        chk(T.W[2].tgp < 0 && T.W[5].tgp == 49, "(review) the kept hit goes to the Rly whose extreme candle it names, not to the earlier one"); }
    { swc::Engine T = eng(); T.htfMode = true; T.perSec = 10800; swc::markTgPoc(T); chk(T.W[2].tgp < 0, "3-hour chart: none"); }
    { swc::Engine T = eng(); swc::TgKeep g; g.dir = 1; T.tgKeep[5] = g; T.reset(); chk(T.tgKeep.empty() && T.tgf.dir == 0, "reset clears the feed and the keep (the host restores them)"); }
    // a down Rly (mirror): origin 120 high, extreme 99 low, TgPoc 97.5 under it
    {   swc::Engine T = eng(); for (swc::Bar& x : T.B) { const double o = 219 - x.o, h = 219 - x.l, l = 219 - x.h, c = 219 - x.c; x.o = o; x.h = h; x.l = l; x.c = c; }
        for (swc::Wave& w : T.W) w.dir = -w.dir; T.W[2].origin = 120;
        T.tgf.dir = -1; T.tgf.org = 120; T.tgf.ext = 99; T.tgf.h = { { T.B[40].t, 0.0 }, { T.B[42].t, 97.5 } }; swc::markTgPoc(T);
        chk(T.W[2].tgp == 49 && T.W[2].tgx == 97.5 && std::fabs(T.W[2].tge - 22.5 / 21) < 1e-9, "a down Rly: the first candle whose low reaches 97.5"); }
    // the badge: violet, "TgPoc" / "1.07" over the candle
    { swc::Engine T = eng(); swc::markTgPoc(T);
      swc::View v; v.l = 0; v.r = 2000; v.t = 0; v.b = 800; v.first = 0; v.last = (int)T.B.size() - 1; v.bw = 7; v.lastX = 2000;
      v.X = [](int i) { return 10.0 + i * 18.0; }; v.Y = [](double p) { return 40 + (130 - p) * 20; }; v.textW = [](const std::string& s) { return (int)s.size() * 7 + 2; }; v.textH = 13;
      for (swc::Wave& w : T.W) w.dr = 1;
      int nT = 0, nE = 0, nBox = 0; int by1 = -1; for (const swc::Prim& q : swc::zigLayout(T, v, nullptr, &T)) {
          if (q.k == 1 && q.s == "TgPoc") ++nT; if (q.k == 1 && q.s == "1.07") ++nE; if (q.k == 0 && q.col == swc::C_TLPOC && q.bar == 49) { ++nBox; by1 = q.y1; } }
      chk(nT == 1 && nE == 1 && nBox == 1, "one TgPoc badge with its extension, violet");
      chk(by1 >= 0 && by1 <= (int)std::lround(v.Y(T.B[49].h)), "over the candle (its bottom above the candle's high)"); }
    chk(std::string(swc::VERSION) >= "1.93.0", "version 1.93.0+");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
