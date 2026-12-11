// t_rev185.cpp - Price Wave 1.85.0 THE POC REV (Rassul 2026-12-10 20:2x CT "we are going to update the reversal to be a green bar that has its
// low below the high of a down pivot that has its low below the poc your draw and its high abvoe the poc", "and the dnpivot high cannot be below
// the poc", "build", 20:44 "use tpoc rules for the pivot"): after a Rly, a Tpoc pullback (markTpoc / markDeeper) whose pivot candle is not wholly
// past P, then the first green candle (the pivot candle counts) with its low under the pivot candle's high and its high over P. Cob = mirror.
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>
static int np = 0, nf = 0; static void chk(bool c, const char* m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m); } }
struct OHLC { double o, h, l, c; };
static void run(swc::Engine& T) { swc::markPb(T); swc::markTst(T); swc::markBkt(T); swc::markTpoc(T); swc::markToi(T); swc::markDeeper(T); swc::markRev(T); }   // the liveView order
// flat bars 0-29 (99-101), an up Rly 29 -> 39 (origin low 99, high 120, 300 lots a bar), the pullback bars pb (pivot = its lowest low), then the
// bars after (100 lots a bar); ATR(14) at the pivot about 2.7: the Tpoc allows 0.40 short of P and closes 0.27 past it
static swc::Engine eng(double P, const std::vector<OHLC>& pb, const std::vector<OHLC>& after, double pbVol = 100) {
    swc::Engine T; T.tick = 0.1; long long t = 1796000000;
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
    const std::vector<OHLC> g1 = { {109.6, 111.0, 109.2, 110.8} };
    { swc::Engine T = eng(110.0, pb, g1); chk(swc::atrAt(T, 42) > 2.5 && swc::atrAt(T, 42) < 2.9, "(ATR about 2.7)"); run(T);
      chk(T.W[3].tpoc && T.W[3].rev == 43, "a Tpoc (pivot 109 pierces P 110, closes back over it); the next candle green, low 109.2 < 113, high 111 > 110: R on it"); }
    { std::vector<OHLC> g = pb; g[2] = {109.5, 113, 109, 112}; swc::Engine T = eng(110.0, g, {}); run(T);
      chk(T.W[3].rev == 42, "the pivot candle itself is green with its high over P: R on the pivot candle"); }
    { swc::Engine T = eng(108.7, pb, g1); run(T);
      chk(T.W[3].tpoc && T.W[3].rev == 43, "(Tpoc rule) pivot low 109 stops 0.3 short of P 108.7 (under 0.15 ATR): a Tpoc, so an R"); }
    { swc::Engine T = eng(108.5, pb, g1); run(T);
      chk(!T.W[3].tpoc && T.W[3].rev == -1, "pivot low 109 stops 0.5 short of P 108.5 (over 0.15 ATR): no Tpoc, no R"); }
    { swc::Engine T = eng(110.6, pb, { {109.6, 111.0, 109.2, 110.8} }); run(T);
      chk(T.W[3].tpoc && T.W[3].rev == 43, "(1.86.0) a pullback candle closed 0.4 under P 110.6, but the pivot candle (109-113) still touches P: Tpoc and R"); }
    { swc::Engine T = eng(110.0, pb, g1, 2000); run(T);
      chk(!T.W[3].tpoc && T.W[3].rev == -1, "the pullback has more volume than the Rly: no Tpoc, no R"); }
    { swc::Engine T = eng(113.5, pb, { {109.6, 114.0, 109.2, 113.8} }); run(T);
      chk(T.W[3].rev == -1, "pivot candle wholly under P 113.5 (and closes far under it): no R"); }
    { std::vector<OHLC> g = pb; g[2] = {109.3, 109.6, 109.0, 109.6}; swc::Engine T = eng(109.8, g, { {109.5, 111.0, 109.2, 110.8} }); run(T);
      chk(!T.W[3].tpoc && T.W[3].rev == -1, "(1.86.0) a pivot candle (high 109.6) wholly under P 109.8: no Tpoc, no R (\"the dnpivot high cannot be below the poc\")"); }
    { swc::Engine T = eng(109.0, pb, g1); run(T);
      chk(T.W[3].rev == 43, "pivot low exactly at P (touch): R"); }
    { swc::Engine T = eng(110.0, pb, { {109.6, 110.0, 109.2, 109.9}, {109.9, 110.6, 109.5, 110.4} }); run(T);
      chk(T.W[3].rev == 44, "a green candle whose high only reaches P is no R; the next one over P is"); }
    { swc::Engine T = eng(110.0, pb, { {110.8, 111.0, 109.2, 109.6}, {109.6, 111.5, 109.4, 111.2} }); run(T);
      chk(T.W[3].rev == 44, "a red candle over P is no R; the next green one is"); }
    { swc::Engine T = eng(110.0, pb, { {111.5, 114.5, 113.2, 114.0} }); run(T);
      chk(T.W[3].rev == -1, "a green candle whose low 113.2 is above the pivot high 113 (a gap up): no R"); }
    { swc::Engine T = eng(110.0, pb, { {109.2, 109.4, 108.5, 109.0}, {109.0, 111.0, 108.8, 110.8} }); run(T);
      chk(T.W[3].rev == -1, "a candle trades under the pivot low first: the pullback went on, no R from this pivot"); }
    { swc::Engine T = eng(110.0, pb, g1); T.W[2].rly = false; run(T); chk(T.W[3].rev == -1, "not a Rly / Cob: no R"); }
    { swc::Engine T = eng(110.0, pb, g1); T.poc.clear(); run(T); chk(T.W[3].rev == -1, "no P: no R"); }
    { swc::Engine T = eng(110.0, pb, g1); T.B[41].c = 98.5; T.B[41].l = 98.4; T.W[3].e = 42; run(T); chk(T.W[3].rev == -1, "a close past the Rly origin (99) in the pullback: no R"); }
    { swc::Engine T = eng(110.0, pb, g1); swc::markRev(T); chk(T.W[3].rev == -1, "markRev alone (no Tpoc marked): no R"); }
    // (Rassul 20:50 "remember that tpoc takes precedence over tor", "look for this explicitly"): a pullback that could be a Tor is checked for a Tpoc first
    { swc::Engine T = eng(110.0, pb, g1); T.W[3].toi = true; run(T);
      chk(T.W[3].tpoc && !T.W[3].toi && T.W[3].rev == 43, "a pullback that is both a Tor and a Tpoc shows Tpoc (never Tor) and gets the R"); }
    // (review) a non-Tpoc dip after the Tpoc pivot does not end the look (only the next Tpoc pivot does) - the same live or confirmed
    {   swc::Engine T = eng(110.0, pb, { {109.6, 109.9, 109.3, 109.8}, {109.8, 110.0, 109.5, 109.6}, {109.6, 111.0, 109.4, 110.8} });
        T.W[4].e = 43; swc::Wave p2; p2.s = 43; p2.e = 44; p2.dir = -1; p2.size = 0.5; swc::Wave u2; u2.s = 44; u2.e = 45; u2.dir = 1; u2.size = 1.5; T.W.push_back(p2); T.W.push_back(u2);
        T.B[44].v = 5000;   // the dip has more volume than the Rly: no Tpoc
        run(T); chk(T.W[3].rev == 45 && !T.W[5].tpoc && T.W[5].rev == -1, "a small dip (no Tpoc) before the R candle: the R still lands on the Tpoc's candle 45"); }
    {   swc::Engine T = eng(110.0, pb, { {109.6, 109.9, 109.3, 109.8}, {109.8, 110.0, 109.5, 109.6}, {109.6, 111.0, 109.55, 110.8} });
        T.W[4].e = 43; swc::Wave p2; p2.s = 43; p2.e = 44; p2.dir = -1; p2.size = 0.5; swc::Wave u2; u2.s = 44; u2.e = 45; u2.dir = 1; u2.size = 1.5; T.W.push_back(p2); T.W.push_back(u2);
        run(T); chk(T.W[3].rev == -1 && T.W[5].tpoc && T.W[5].rev == 45, "a dip that is itself a Tpoc owns the R that follows it"); }
    // (review) an opposite Cob that starts after the pivot ends the look (oppRlyBy counts Cobs too)
    {   swc::Engine T = eng(110.0, pb, { {109.6, 109.9, 109.3, 109.8}, {109.8, 110.0, 109.5, 109.6}, {109.6, 111.0, 109.4, 110.8} });
        T.W[4].e = 43; swc::Wave c2; c2.s = 43; c2.e = 44; c2.dir = -1; c2.size = 0.5; c2.cob = true; swc::Wave u2; u2.s = 44; u2.e = 45; u2.dir = 1; u2.size = 1.5; T.W.push_back(c2); T.W.push_back(u2);
        run(T); chk(T.W[3].rev == -1, "a bearish Cob starts after the Tpoc pivot: no R against it"); }
    // two Tpocs of the same Rly, the second deeper: one R each
    const std::vector<OHLC> two = { {109.6, 111.0, 109.2, 110.8}, {110.8, 112.0, 110.5, 111.8}, {111.8, 112.0, 108.8, 110.1}, {110.1, 111.5, 109.9, 111.2} };
    auto twoW = [](swc::Engine& T) { T.W[4].e = 44; swc::Wave p2; p2.s = 44; p2.e = 45; p2.dir = -1; p2.size = 3.2; swc::Wave u2; u2.s = 45; u2.e = 46; u2.dir = 1; u2.size = 2.7; T.W.push_back(p2); T.W.push_back(u2); };
    { swc::Engine T = eng(110.0, pb, two); twoW(T); run(T); chk(T.W[3].rev == 43 && T.W[5].tpoc && T.W[5].rev == 46, "a second, deeper Tpoc gets its own R"); }
    { std::vector<OHLC> t2 = two; t2[2] = {111.8, 112.0, 109.2, 110.1}; swc::Engine T = eng(110.0, pb, t2); twoW(T); run(T);
      chk(T.W[3].rev == 43 && T.W[5].tpoc && T.W[5].rev == 46, "(Rassul 20:51 \"tpoc takes precedence over all pullbacks / tsts\") a second Tpoc that is not deeper still shows, with its R"); }
    { swc::Engine T = eng(110.0, pb, two); twoW(T); T.W[3].tst = true; T.W[5].tpoc = true; T.B[45].l = 109.4; swc::markDeeper(T);
      chk(T.W[3].tst && T.W[5].tpoc, "markDeeper: a Tpoc after a deeper Tst is kept"); }
    { swc::Engine T = eng(110.0, pb, two); twoW(T); T.W[3].tpoc = true; T.W[5].tst = true; T.B[45].l = 109.4; swc::markDeeper(T);
      chk(T.W[3].tpoc && !T.W[5].tst, "markDeeper: a Tst after a deeper Tpoc is still removed (only the Tpoc is exempt)"); }
    { swc::Engine T = eng(110.0, pb, two); twoW(T); T.W[4].rly = true; run(T);
      chk(T.W[3].rev == 43 && T.W[5].rev == -1, "after a newer Rly (no P of its own) the old Rly's P gives no R"); }
    // ---- HG (HGH7) Dec 10 evening, real 3-minute bars: the 6:27 PM -> 7:06 PM Rly (5.4865 -> 5.5260), P 5.5050 (Price Wave 1.84.1)
    {   swc::Engine E; E.setMarket("HG", 0.0005, 180); std::ifstream in("hg_1210_eve_bars.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) E.addBar(b);
        chk(E.W.size() >= 7 && E.W[2].s == 4 && E.W[2].e == 17 && E.W[3].e == 22 && E.W[5].e == 33, "HG waves: Rly 6:27 -> 7:06, pivots 7:21 and 7:54");
        if (E.W.size() >= 7) {
            swc::Engine T = E; T.W[2].rly = true; T.poc[T.B[4].t] = 5.5050; run(T);
            chk(T.W[3].tpoc && T.W[3].rev == 22, "HG: the 7:21 PM pullback is a Tpoc and the 7:21 candle (green, high 5.5085 > P) is its R");
            chk(!T.W[5].tpoc && T.W[5].rev == -1, "HG: no Tpoc and no R at 7:54 / 7:57 PM (closes well under P, pivot high 5.4975 under P)");
            int nR = 0; for (const swc::Wave& w : T.W) if (w.rev >= 0) ++nR; chk(nR == 1, "HG: one R tonight");
            // (Rassul 20:51 "do not wait for the pivot reversals to be completed because you need to give the trigger right away"): live, with the
            // bars only up to 7:21 PM the 7:21 low is the pullback's provisional pivot (no 3-bar confirmation yet) and the R shows on it at once
            swc::Engine E2; E2.setMarket("HG", 0.0005, 180); for (int i = 0; i <= 22; ++i) E2.addBar(E.B[(size_t)i]);
            swc::Engine L = swc::liveView(E2, nullptr); int pl = -1, rl = -1;
            for (size_t k = 0; k < L.W.size(); ++k) { if (L.W[k].s == 4 && L.W[k].dir > 0) rl = (int)k; if (L.W[k].e == 22 && L.W[k].dir < 0) pl = (int)k; }
            chk(rl >= 0 && pl > rl && L.W[(size_t)pl].live, "HG live at 7:21: the pullback to 7:21 is a provisional (live) wave");
            if (rl >= 0 && pl > rl) { L.W[(size_t)rl].rly = true; L.poc[L.B[4].t] = 5.5050; run(L); chk(L.W[(size_t)pl].tpoc && L.W[(size_t)pl].rev == 22, "HG live at 7:21: Tpoc + R on the 7:21 candle right away"); }
            { swc::Engine E3; E3.setMarket("HG", 0.0005, 180); for (int i = 0; i <= 21; ++i) E3.addBar(E.B[(size_t)i]);
              swc::Engine L3 = swc::liveView(E3, &E.B[22]); int p3 = -1, r3 = -1;   // 7:21 still forming
              for (size_t k = 0; k < L3.W.size(); ++k) { if (L3.W[k].s == 4 && L3.W[k].dir > 0) r3 = (int)k; if (L3.W[k].e == 22 && L3.W[k].dir < 0) p3 = (int)k; }
              if (r3 >= 0 && p3 > r3) { L3.W[(size_t)r3].rly = true; L3.poc[L3.B[4].t] = 5.5050; run(L3); }
              chk(r3 >= 0 && p3 > r3 && L3.W[(size_t)p3].rev == 22, "HG live, the 7:21 candle still forming: the R shows on it (repaints if price goes on)"); }
            // IRT bars are float, P is double: a pivot candle high exactly at P (in float) is not "wholly under" P, and a high exactly at P is not "over" it
            swc::Engine F = E; for (swc::Bar& x : F.B) { x.o = (float)x.o; x.h = (float)x.h; x.l = (float)x.l; x.c = (float)x.c; }
            F.B[22].h = (float)5.5050; F.W[2].rly = true; F.poc[F.B[4].t] = 5.5050; run(F);
            chk(F.W[3].tpoc && F.W[3].rev == 23, "HG float bars: the 7:21 pivot high exactly at P (float) is no R itself (not over P) and the green 7:24 candle is");
            // the Cob mirror: every price reflected (x -> 11 - x)
            swc::Engine M = E; for (swc::Bar& x : M.B) { const double o = 11 - x.o, h = 11 - x.l, l = 11 - x.h, c = 11 - x.c; x.o = o; x.h = h; x.l = l; x.c = c; }
            for (swc::Wave& w : M.W) w.dir = -w.dir; M.W[2].cob = true; M.poc[M.B[4].t] = 11 - 5.5050; run(M);
            chk(M.W[3].tpoc && M.W[3].rev == 22 && M.W[5].rev == -1, "HG mirrored as a Cob: Tpoc and R on the (red) 7:21 candle, none at 7:57");
            swc::Engine M2 = M; M2.poc[M2.B[4].t] = 11 - 5.5050 - 0.0040; run(M2);
            chk(M2.W[3].rev == -1, "HG mirrored as a Cob, P 8 ticks lower: the up pivot candle (low 5.4915) is wholly over P (and the pullback closes over it) - no R"); }
    }
    // ---- 6E (6EH7) Dec 10 evening, his chart's 3-minute bars (ChartView): the 7:21 PM -> 7:54 PM Rly (1.08115 -> 1.08245), P 1.08155 on his chart.
    // Rassul 21:06 CT "the last one says tst , but it should be tpoc": the 9:03 PM pullback pierced P by 2 ticks and closed 1 tick under it (0.10 ATR
    // was a third of a tick) - with the one-tick floor it is a Tpoc, and the green 9:06 PM candle (low 1.08155 < the pivot high 1.0816, high 1.08165 > P) is its R
    {   swc::Engine E; E.setMarket("EU", 0.00005, 180); std::ifstream in("eu_1210_eve_h7_bars.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) E.addBar(b);
        auto tod = [](long long t) { return (int)(((t - 6 * 3600) % 86400 + 86400) % 86400); };
        for (const swc::Wave& w : E.W) if (w.s >= 0 && w.s < (int)E.B.size() && w.dir > 0 && tod(E.B[(size_t)w.s].t) == 19 * 3600 + 21 * 60) E.poc[E.B[(size_t)w.s].t] = 1.08155;
        const swc::Engine V = swc::liveView(E, nullptr); int rl = -1, pl = -1, pm = -1;
        for (size_t k = 0; k < V.W.size(); ++k) { const swc::Wave& w = V.W[k]; const int ts = tod(V.B[(size_t)w.s].t), te = tod(V.B[(size_t)w.e].t);
            if (w.rly && w.dir > 0 && ts == 19 * 3600 + 21 * 60) rl = (int)k; if (w.dir < 0 && te == 21 * 3600 + 3 * 60) pl = (int)k; if (w.dir < 0 && te == 20 * 3600 + 42 * 60) pm = (int)k; }
        chk(rl >= 0 && pl > rl && pm > rl, "6E: the 7:21 Rly and the 8:42 / 9:03 pullbacks found");
        if (rl >= 0 && pl > rl && pm > rl) {
            chk(V.W[(size_t)pl].tpoc && !V.W[(size_t)pl].tst, "6E 9:03 PM: Tpoc (was Tst) - pierced P by 2 ticks, closed 1 tick under it (one-tick floor)");
            chk(V.W[(size_t)pl].rev >= 0 && tod(V.B[(size_t)V.W[(size_t)pl].rev].t) == 21 * 3600 + 6 * 60, "6E 9:03 PM Tpoc: R on the green 9:06 PM candle");
            chk(!V.W[(size_t)pm].tpoc && V.W[(size_t)pm].tst, "6E 8:42 PM: stays Tst - its low 1.08165 stops 2 ticks short of P (more than one tick)");
            const int pe = V.W[(size_t)pl].e;
            {   swc::Engine E2 = E; E2.B[(size_t)pe].c = 1.0814999; const swc::Engine V2 = swc::liveView(E2, nullptr);   // float noise a hair under 1 tick past P
                chk((size_t)pl < V2.W.size() && V2.W[(size_t)pl].tpoc, "6E: a close 1 tick past P with float noise (1.0814999) is still within the one-tick allowance"); }
            {   swc::Engine E3 = E; E3.B[(size_t)pe].c = 1.08145; E3.B[(size_t)pe].o = 1.0815; const swc::Engine V3 = swc::liveView(E3, nullptr);
                chk((size_t)pl < V3.W.size() && V3.W[(size_t)pl].tpoc, "(1.86.0) 6E: a close 2 ticks past P, the pivot candle (high 1.0816) still over P: Tpoc"); }
            {   swc::Engine E4 = E; E4.B[(size_t)pe].h = 1.0815; E4.B[(size_t)pe].o = 1.0815; E4.B[(size_t)pe].c = 1.08145; const swc::Engine V4 = swc::liveView(E4, nullptr);
                chk((size_t)pl < V4.W.size() && !V4.W[(size_t)pl].tpoc, "(1.86.0) 6E: the pivot candle wholly under P (high 1.0815 < 1.08155): no Tpoc"); }
            {   // the bearish mirror (x -> 2.2 - x): a bearish Rly, the 9:03 PM pullback (up) pierces P by 2 ticks and closes 1 tick over it -> Tpoc and the R at 9:06
                swc::Engine M; M.setMarket("EU", 0.00005, 180);
                for (const swc::Bar& x : E.B) { swc::Bar y = x; y.o = 2.2 - x.o; y.h = 2.2 - x.l; y.l = 2.2 - x.h; y.c = 2.2 - x.c; M.addBar(y); }
                for (const swc::Wave& w : M.W) if (w.s >= 0 && w.s < (int)M.B.size() && w.dir < 0 && tod(M.B[(size_t)w.s].t) == 19 * 3600 + 21 * 60) M.poc[M.B[(size_t)w.s].t] = 2.2 - 1.08155;
                swc::Engine VM = swc::liveView(M, nullptr); int rm = -1, pm2 = -1;
                for (size_t k = 0; k < VM.W.size(); ++k) { const swc::Wave& w = VM.W[k]; if (w.dir < 0 && tod(VM.B[(size_t)w.s].t) == 19 * 3600 + 21 * 60) rm = (int)k; if (w.dir > 0 && tod(VM.B[(size_t)w.e].t) == 21 * 3600 + 3 * 60) pm2 = (int)k; }
                if (rm >= 0 && !VM.W[(size_t)rm].rly) { VM.W[(size_t)rm].rly = true; run(VM); }   // the mirrored Rly may miss the Rly gates (VWAP, hourly): mark it by hand
                chk(rm >= 0 && pm2 > rm && VM.W[(size_t)pm2].tpoc && VM.W[(size_t)pm2].rev >= 0 && tod(VM.B[(size_t)VM.W[(size_t)pm2].rev].t) == 21 * 3600 + 6 * 60, "6E mirrored (bearish): Tpoc with the one-tick floor, R on the red 9:06 PM candle"); }
        }
    }
    // ---- HG Dec 10, 9:39 PM (Rassul 22:20 CT "why didnt you label this a tpoc"): the 8:24 PM bearish Rly (5.4945 -> 5.4530), P 5.4860; the pullback
    // to 5.4910 (92%) closed 8-10 ticks over P on the way but its pivot candle's low 5.4850 is under P -> Tpoc (was Tor), R = the red 9:42 PM candle
    {   swc::Engine E; E.setMarket("HG", 0.0005, 180); std::ifstream in("hg_1210_late_bars.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) E.addBar(b);
        auto tod = [](long long t) { return (int)(((t - 6 * 3600) % 86400 + 86400) % 86400); };
        for (const swc::Wave& w : E.W) if (w.s >= 0 && w.s < (int)E.B.size() && w.dir < 0 && tod(E.B[(size_t)w.s].t) == 20 * 3600 + 24 * 60) E.poc[E.B[(size_t)w.s].t] = 5.4860;
        const swc::Engine V = swc::liveView(E, nullptr); int rl = -1, pl = -1;
        for (size_t k = 0; k < V.W.size(); ++k) { const swc::Wave& w = V.W[k];
            if (w.rly && w.dir < 0 && tod(V.B[(size_t)w.s].t) == 20 * 3600 + 24 * 60) rl = (int)k; if (w.dir > 0 && tod(V.B[(size_t)w.e].t) == 21 * 3600 + 39 * 60) pl = (int)k; }
        chk(rl >= 0 && pl > rl, "HG late: the 8:24 PM bearish Rly and the 9:39 PM pullback found");
        if (rl >= 0 && pl > rl) {
            chk(V.W[(size_t)pl].tpoc && !V.W[(size_t)pl].toi, "HG 9:39 PM: Tpoc, not Tor (the pivot candle low 5.4850 touches P 5.4860)");
            chk(V.W[(size_t)pl].rev >= 0 && tod(V.B[(size_t)V.W[(size_t)pl].rev].t) == 21 * 3600 + 42 * 60, "HG 9:39 PM Tpoc: R on the red 9:42 PM candle"); }
    }
    chk(std::string(swc::VERSION) == "1.86.0", "version 1.86.0");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
