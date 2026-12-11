// t_tpoc173.cpp - Price Wave 1.73.0 (Rassul 2026-12-08 13:12 CT "but the first one touches and pierces it ?"): a pullback that trades THROUGH P
// and closes back is a Tpoc; one that closes more than 0.1 ATR through P is not; one short of P by more than 0.1 ATR is not
#include "../SweepCobLogic.h"
#include <cstdio>
#include <string>
static int np = 0, nf = 0; static void chk(bool c, const char* m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m); } }
// up Rly 99 -> 120 (bars 30-39), pullback bars 40-45 down to lowPx, every pullback close at closePx or above
static swc::Engine eng(double P, double lowPx, double lastClose) {
    swc::Engine T; long long t = 1796000000;
    for (int i = 0; i < 30; ++i) { swc::Bar b; b.t = t; b.o = 100; b.h = 101; b.l = 99; b.c = 100; b.v = 100; T.B.push_back(b); t += 180; }
    for (int i = 0; i < 10; ++i) { swc::Bar b; b.t = t; b.o = 100 + i * 2; b.h = 102 + i * 2; b.l = 99.5 + i * 2; b.c = 101.5 + i * 2; b.v = 300; T.B.push_back(b); t += 180; }
    for (int i = 0; i < 6; ++i) { swc::Bar b; b.t = t; b.o = 119 - i * 1.4; b.h = 119.5 - i * 1.4; b.l = 117.5 - i * 1.4; b.c = 118 - i * 1.4; b.v = 100; T.B.push_back(b); t += 180; }
    T.B[45].l = lowPx; T.B[45].c = lastClose; T.B[45].o = lastClose + 0.5;
    swc::Wave a; a.s = 0; a.e = 29; a.dir = -1; swc::Wave b; b.s = 0; b.e = 1; b.dir = 1;
    swc::Wave r; r.s = 29; r.e = 39; r.dir = 1; r.rly = true; r.size = 21; r.origin = 99;
    swc::Wave p; p.s = 39; p.e = 45; p.dir = -1; p.size = 120 - lowPx; p.tst = true;
    T.W = { b, a, r, p }; T.poc[T.B[29].t] = P; return T;
}
int main() {
    { swc::Engine T = eng(110.0, 108.5, 110.1); swc::markTpoc(T); chk(T.W[3].tpoc && !T.W[3].tst, "pierced P by 1.5 (0.7 ATR), closed back above: Tpoc"); }
    { swc::Engine T = eng(110.0, 108.5, 108.9); swc::markTpoc(T); chk(T.W[3].tpoc, "(1.86.0, Rassul 2026-12-10 22:23 CT \"yes build\") closed 1.1 under P but the pivot candle (high 112.5) still touches P: Tpoc (was 1.73.0: no Tpoc, the Tst stays)"); }
    { swc::Engine T = eng(108.5, 109.0, 109.5); swc::markTpoc(T); chk(!T.W[3].tpoc, "0.5 short of P (more than 0.1 ATR): no Tpoc"); }
    { swc::Engine T = eng(108.9, 109.0, 109.5); swc::markTpoc(T); chk(T.W[3].tpoc, "0.1 short of P (within 0.1 ATR): Tpoc"); }
    { swc::Engine T = eng(104.0, 103.9, 104.5); T.W[3].tst = false; T.W[3].toi = true; swc::markTpoc(T); chk(T.W[3].tpoc && !T.W[3].toi, "a deep (77%) pullback that tests P: Tpoc (no 70% cap)"); }
    { swc::Engine T = eng(108.75, 109.0, 109.5); swc::markTpoc(T); chk(T.W[3].tpoc, "(1.74.0) 0.25 short of P (about 0.12 ATR, under 0.15): Tpoc"); }
    chk(std::string(swc::VERSION) >= "1.73.0", "version 1.73.0+");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
