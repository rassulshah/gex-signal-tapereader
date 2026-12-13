// t_rev185.cpp - Price Wave THE R (1.88.0: after a Tpoc the R is the green candle CLOSING over P, Rassul 2026-12-11 08:39 CT "for tpoc reversal , the
// green candles close has to be over p ... whereas for the other R associated with other tests it is the 1.2 threshold"; rewritten for 1.87.0; was the 1.85.0 POC Rev test). Rassul 2026-12-11 08:08 CT "lets make it consistent,
// everything is based on a test first, so there needs to be a tst, tbo tor or tpoc for both the R and the blue dot and the R will be consistent across
// all thesese tests requireing the 1.2 pic or th", 08:11 "lets make tpoc consistent also": after a Rly, a Tst / Tbo / Tor / Tpoc pullback, then the
// first candle from the pivot candle on that is GREEN with its low under the pivot candle's high and Thrust >= 1.2 or PIC >= 1.2 (revCandle, the blue
// dot). No test = no R. Cob = mirror. (1.85.0-1.86.0: only after a Tpoc, green with its high over P, no size rule.)
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>
static int np = 0, nf = 0; static void chk(bool c, const char* m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m); } }
struct OHLC { double o, h, l, c; };
static void run(swc::Engine& T) { swc::markPb(T); swc::markTst(T); swc::markBkt(T); swc::markTpoc(T); swc::markToi(T); swc::markDeeper(T); swc::markRev(T); }   // the liveView order
// flat bars 0-29 (99-101), an up Rly 29 -> 39 (origin low 99, high 120, 300 lots a bar), the pullback bars pb (pivot = its lowest low), then the
// bars after (100 lots a bar); ATR(14) at the pivot about 2.7 (a 1.2x candle = a range over about 3.3), the average close change about 2
static swc::Engine eng(double P, const std::vector<OHLC>& pb, const std::vector<OHLC>& after, double pbVol = 100) {
    swc::Engine T; T.rrGate = false; T.tick = 0.1; long long t = 1796000000;
    for (int i = 0; i < 30; ++i) { swc::Bar b; b.t = t; b.o = 100; b.h = 101; b.l = 99; b.c = 100; b.v = 100; T.B.push_back(b); t += 180; }
    for (int i = 0; i < 10; ++i) { swc::Bar b; b.t = t; b.o = 100 + i * 2; b.h = 102 + i * 2; b.l = 99.5 + i * 2; b.c = 101.5 + i * 2; b.v = 300; T.B.push_back(b); t += 180; }
    T.B[39].h = 120;
    int pv = 39; double lo = 1e9;
    for (const OHLC& x : pb) { swc::Bar b; b.t = t; b.o = x.o; b.h = x.h; b.l = x.l; b.c = x.c; b.v = pbVol; T.B.push_back(b); t += 180; if (x.l < lo) { lo = x.l; pv = (int)T.B.size() - 1; } }
    for (const OHLC& x : after) { swc::Bar b; b.t = t; b.o = x.o; b.h = x.h; b.l = x.l; b.c = x.c; b.v = 100; T.B.push_back(b); t += 180; }
    swc::Wave a; a.s = 0; a.e = 29; a.dir = -1; swc::Wave b0; b0.s = 0; b0.e = 1; b0.dir = 1;
    swc::Wave r; r.s = 29; r.e = 39; r.dir = 1; r.rly = true; r.size = 21; r.origin = 99;
    swc::Wave p; p.s = 39; p.e = pv; p.dir = -1; p.size = 120 - lo;
    swc::Wave u; u.s = pv; u.e = (int)T.B.size() - 1; u.dir = 1; u.size = 1;
    T.W = { b0, a, r, p, u }; T.poc[T.B[29].t] = P; return T;
}
int main() {
    const std::vector<OHLC> pb = { {119, 119.5, 116, 116.5}, {116.5, 117, 112, 112.5}, {112.5, 113, 109, 110.2} };   // pivot = bar 42 (low 109, high 113), 52% of the Rly
    const OHLC small = {109.6, 111.0, 109.2, 110.8};    // green, low under 113, range 1.8 (0.7x), close move 0.6 (0.3x): too small
    const OHLC big   = {109.6, 113.6, 109.2, 113.4};    // green, low under 113, range 4.4 (1.6x): the blue dot
    { swc::Engine T = eng(110.0, pb, { big }); chk(swc::atrAt(T, 42) > 2.5 && swc::atrAt(T, 42) < 2.9, "(ATR about 2.7)"); run(T);
      chk(T.W[3].tpoc && T.W[3].rev == 43, "a Tpoc, then a green candle closing over P (113.4 > 110): R on it"); }
    { swc::Engine T = eng(110.0, pb, { small }); run(T);
      chk(T.W[3].tpoc && T.W[3].rev == 43, "(1.88.0) a Tpoc, then a SMALL green candle (0.7x / 0.3x) closing over P (110.8 > 110): R - no size rule after a Tpoc"); }
    { swc::Engine T = eng(110.0, pb, { {109.6, 111.0, 109.2, 109.9}, small }); run(T);
      chk(T.W[3].rev == 44, "(1.88.0) a green candle whose high is over P but whose close (109.9) is under it is no R; the next one closing over P is"); }
    { swc::Engine T = eng(110.0, pb, { {109.6, 113.6, 109.2, 109.95}, small }); run(T);
      chk(T.W[3].rev == 44, "(1.88.0) after a Tpoc even a 1.6x green candle needs its close over P (109.95 < 110): no R on it"); }
    { std::vector<OHLC> g = pb; g[2] = {109.3, 113.0, 109.0, 112.8}; swc::Engine T = eng(110.0, g, {}); run(T);
      chk(T.W[3].tpoc && T.W[3].rev == 42, "the pivot candle itself green and 1.5x: it is its own R"); }
    // the same R after every kind of test (flags set by hand, markRev alone)
    { swc::Engine T = eng(110.0, pb, { {109.6, 111.0, 109.2, 110.0}, small }); run(T); chk(T.W[3].rev == 44, "(review) a green close exactly AT P (110.0) is not over it: the next candle is the R"); }
    { swc::Engine T = eng(110.0, pb, { {109.6, 111.0, 109.2, 110.1}, small }); run(T); chk(T.W[3].rev == 43, "(review) a green close one tick over P (110.1, tick 0.1): R"); }
    {   std::vector<OHLC> a; for (int i = 0; i < 11; ++i) a.push_back({110.5, 110.8, 110.0, 110.4}); a.push_back(small);   // red fillers under P, the green close over P at pivot + 12
        swc::Engine T = eng(110.0, pb, a); run(T); chk(T.W[3].tpoc && T.W[3].rev == 54, "(review) after a Tpoc the green close over P exactly REV_LOOK (12) candles after the pivot still counts"); }
    const char* nm[3] = { "Tst", "Tbo", "Tor" };
    for (int f = 0; f < 3; ++f) { swc::Engine T = eng(0.0, pb, { small, big }); T.poc.clear();
        swc::Wave& p = T.W[3]; p.tst = f == 0; p.bkt = f == 1; p.toi = f == 2; swc::markRev(T);
        chk(T.W[3].rev == 44, (std::string("an R after a ") + nm[f] + " (no P needed): the small green candle is not, the 1.6x one is").c_str()); }
    { swc::Engine T = eng(0.0, pb, { small, big }); T.poc.clear(); T.W[3].tpoc = true; swc::markRev(T); chk(T.W[3].rev == -1, "a Tpoc flag with no P: no R (the Tpoc R needs P)"); }
    { swc::Engine T = eng(110.0, pb, { big }); T.poc.clear(); swc::markRev(T); chk(T.W[3].rev == -1, "no test on the pullback: no R (and no dot), even on a 1.6x green candle"); }
    { swc::Engine T = eng(108.0, pb, { big }); run(T); chk(!T.W[3].tpoc && T.W[3].rev == -1, "P 1 point under the pivot low (over 0.15 ATR) and no other test: no R"); }
    { swc::Engine T = eng(110.0, pb, { {113.4, 113.6, 109.2, 109.6}, big }); run(T); chk(T.W[3].rev == 44, "a 1.6x RED candle is no R; the next green 1.6x one is"); }
    { swc::Engine T = eng(110.0, pb, { {113.4, 117.6, 113.2, 117.4} }); run(T); chk(T.W[3].rev == -1, "a green 1.6x candle whose low 113.2 is over the pivot high 113 (a gap up): no R"); }
    { swc::Engine T = eng(110.0, pb, { {109.2, 109.4, 108.5, 109.0}, big }); run(T); chk(T.W[3].rev == -1, "a candle trades under the pivot low first: the pullback went on, no R from this pivot"); }
    { swc::Engine T = eng(110.0, pb, { big }); T.B[41].c = 98.5; T.B[41].l = 98.4; T.W[3].e = 42; T.W[3].tpoc = true; swc::markRev(T);
      chk(T.W[3].rev == -1, "(review) a Tpoc flag set by hand, a pullback candle closes past the Rly origin (99): markRev itself gives no R"); }
    { swc::Engine T = eng(110.0, pb, { big }); T.W[2].rly = false; run(T); chk(T.W[3].rev == -1, "not a Rly / Cob: no R"); }
    {   std::vector<OHLC> a; for (int i = 0; i < 12; ++i) a.push_back({110.4, 110.8, 110.0, 110.5}); a.push_back(big);
        swc::Engine T = eng(110.0, pb, a); T.poc.clear(); T.W[3].tst = true; swc::markRev(T); chk(T.W[3].rev == -1, "after a Tst the 1.6x candle comes 13 candles after the pivot (REV_LOOK 12): no R"); }
    {   std::vector<OHLC> a; for (int i = 0; i < 12; ++i) a.push_back({110.5, 110.8, 110.0, 110.4}); a.push_back(small);   // red fillers under P, then a green close over P at pivot + 13
        swc::Engine T = eng(110.0, pb, a); run(T); chk(T.W[3].tpoc && T.W[3].rev == -1, "after a Tpoc the first green close over P comes 13 candles after the pivot: no R"); }
    // an opposite Cob that starts after the pivot ends the look
    {   swc::Engine T = eng(110.0, pb, { {109.6, 109.9, 109.3, 109.8}, {109.8, 110.0, 109.5, 109.6}, big });
        T.W[4].e = 43; swc::Wave c2; c2.s = 43; c2.e = 44; c2.dir = -1; c2.size = 0.5; c2.cob = true; swc::Wave u2; u2.s = 44; u2.e = 45; u2.dir = 1; u2.size = 4; T.W.push_back(c2); T.W.push_back(u2);
        run(T); chk(T.W[3].rev == -1, "a bearish Cob starts after the pivot: no R against it"); }
    // two tests of the same Rly: each owns the R after its own pivot
    {   const std::vector<OHLC> two = { {109.6, 111.0, 109.2, 109.8}, {110.8, 112.0, 110.5, 109.9}, {111.8, 112.0, 108.8, 110.1}, big };   // no green close over P before the 2nd pivot
        swc::Engine T = eng(110.0, pb, two); T.W[4].e = 44; swc::Wave p2; p2.s = 44; p2.e = 45; p2.dir = -1; p2.size = 3.2; swc::Wave u2; u2.s = 45; u2.e = 46; u2.dir = 1; u2.size = 4.6; T.W.push_back(p2); T.W.push_back(u2);
        run(T); chk(T.W[3].rev == -1 && T.W[5].tpoc && T.W[5].rev == 46, "two Tpocs, no green close over P after the first: the R after the second pivot is the second test's"); }
    // (review) two tests with the up wave between them; the candle look of the first ends at the second's pivot
    const std::vector<OHLC> mid = { {109.6, 111.0, 109.2, 110.8}, {110.8, 112.0, 110.5, 111.8}, {111.8, 112.0, 109.6, 110.1}, {110.1, 113.9, 109.7, 113.7} };   // pivot 2 = bar 45 (low 109.6, shallower), then a 1.6x green candle 46
    auto midW = [](swc::Engine& T, bool upRly) { T.W[4].e = 44; T.W[4].rly = upRly; swc::Wave p2; p2.s = 44; p2.e = 45; p2.dir = -1; p2.size = 2.4; swc::Wave u2; u2.s = 45; u2.e = 46; u2.dir = 1; u2.size = 4.3; T.W.push_back(p2); T.W.push_back(u2); };
    { swc::Engine T = eng(110.0, pb, mid); midW(T, false); T.W[3].tst = true; T.W[5].tst = true; swc::markRev(T);
      chk(T.W[3].rev == -1 && T.W[5].rev == 46, "a second, SHALLOWER test pivot (45) ends the first test's look: the 1.6x candle 46 is the second test's R"); }
    { swc::Engine T = eng(110.0, pb, mid); midW(T, true); T.W[3].tst = true; T.W[5].tst = true; swc::markRev(T);
      chk(T.W[3].rev == -1 && T.W[5].rev == 46, "(review bug) the up wave between the tests is itself a Rly: the newer Rly's Tst pivot still ends the first test's look (R 46 is the Tst's)"); }
    { swc::Engine T = eng(110.0, pb, mid); midW(T, false); T.W[3].tst = true; T.W[5].tst = true; T.B[44].c = 98.8; T.B[44].l = 98.7; swc::markRev(T);
      chk(T.W[5].rev == -1, "(review) a close past the origin in the up wave between the two tests: no R for the second test"); }
    {   std::vector<OHLC> a; for (int i = 0; i < 11; ++i) a.push_back({110.4, 110.8, 110.0, 110.5}); a.push_back(big);   // the 1.6x candle = pivot + 12
        swc::Engine T = eng(110.0, pb, a); T.poc.clear(); T.W[3].tst = true; swc::markRev(T); chk(T.W[3].rev == 54, "after a Tst the 1.6x candle exactly REV_LOOK (12) candles after the pivot still counts"); }
    // the Cob mirror: every price reflected (x -> 240 - x)
    {   swc::Engine T = eng(110.0, pb, { big }); for (swc::Bar& x : T.B) { const double o = 240 - x.o, h = 240 - x.l, l = 240 - x.h, c = 240 - x.c; x.o = o; x.h = h; x.l = l; x.c = c; }
        for (swc::Wave& w : T.W) w.dir = -w.dir; T.W[2].rly = false; T.W[2].cob = true; T.W[2].origin = 141; T.poc[T.B[29].t] = 130.0; run(T);
        chk(T.W[3].tpoc && T.W[3].rev == 43, "Cob mirror: Tpoc, then a red candle with its high over the pivot candle's low and its close under P: R"); }
    // ---- HG (HGH7) Dec 10 evening, real 3-minute bars: the 6:27 PM -> 7:06 PM Rly (5.4865 -> 5.5260), P 5.5050
    {   swc::Engine E; E.rrGate = false; E.setMarket("HG", 0.0005, 180); std::ifstream in("hg_1210_eve_bars.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) E.addBar(b);
        chk(E.W.size() >= 7 && E.W[2].s == 4 && E.W[2].e == 17 && E.W[3].e == 22 && E.W[5].e == 33, "HG waves: Rly 6:27 -> 7:06, pivots 7:21 and 7:54");
        if (E.W.size() >= 7) {
            swc::Engine T = E; T.W[2].rly = true; T.poc[T.B[4].t] = 5.5050; run(T);
            chk(T.W[3].tpoc && T.W[3].rev == 22, "HG: the 7:21 PM Tpoc; the 7:21 candle (green, close 5.5065 over P 5.5050) is its R");
            chk(!T.W[5].tpoc && T.W[5].toi && T.W[5].rev == 34, "HG: the 7:54 PM pullback is a Tor (84%) and the green 7:57 candle (PIC 1.85) is its R (1.85.0-1.86.0 gave none: not a Tpoc)");
            // live: with the bars only up to 7:21 PM the 7:21 low is the provisional pivot and the R shows on it at once
            swc::Engine E2; E2.rrGate = false; E2.setMarket("HG", 0.0005, 180); for (int i = 0; i <= 22; ++i) E2.addBar(E.B[(size_t)i]);
            swc::Engine L = swc::liveView(E2, nullptr); int pl = -1, rl = -1;
            for (size_t k = 0; k < L.W.size(); ++k) { if (L.W[k].s == 4 && L.W[k].dir > 0) rl = (int)k; if (L.W[k].e == 22 && L.W[k].dir < 0) pl = (int)k; }
            if (rl >= 0 && pl > rl) { L.W[(size_t)rl].rly = true; L.poc[L.B[4].t] = 5.5050; run(L); }
            chk(rl >= 0 && pl > rl && L.W[(size_t)pl].tpoc && L.W[(size_t)pl].rev == 22, "HG live at 7:21: Tpoc + R on the 7:21 candle right away"); }
    }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
