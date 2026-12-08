// t_tpoc172.cpp - Price Wave 1.72.0 (Rassul 2026-12-08 13:06 CT "if price qualifies for multiple types of tests including tpoc, show tpoc"):
// a pullback that is a Tst / Tbo / Toi AND a Tpoc shows Tpoc; without a Tpoc the Tst stays
#include "../SweepCobLogic.h"
#include <cstdio>
#include <string>
static int np = 0, nf = 0; static void chk(bool c, const char* m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m); } }
static swc::Engine eng(double pocPx) {
    swc::Engine T; long long t = 1796000000;
    for (int i = 0; i < 30; ++i) { swc::Bar b; b.t = t; b.o = 100; b.h = 101; b.l = 99; b.c = 100; b.v = 100; T.B.push_back(b); t += 180; }   // 0-29 flat, ATR ~2
    for (int i = 0; i < 10; ++i) { swc::Bar b; b.t = t; b.o = 100 + i * 2; b.h = 102 + i * 2; b.l = 99.5 + i * 2; b.c = 101.5 + i * 2; b.v = 300; T.B.push_back(b); t += 180; }   // 30-39 the Rly to 120
    for (int i = 0; i < 6; ++i) { swc::Bar b; b.t = t; b.o = 119 - i * 1.6; b.h = 119.5 - i * 1.6; b.l = 117.5 - i * 1.6; b.c = 118 - i * 1.6; b.v = 100; T.B.push_back(b); t += 180; }   // 40-45 pullback to 109.5
    swc::Wave a; a.s = 0; a.e = 29; a.dir = -1; swc::Wave b; b.s = 0; b.e = 1; b.dir = 1;
    swc::Wave r; r.s = 29; r.e = 39; r.dir = 1; r.rly = true; r.size = 120 - 99; r.origin = 99;
    swc::Wave p; p.s = 39; p.e = 45; p.dir = -1; p.size = 120 - 109.5; p.tst = true; p.ret = 0.4;
    T.W = { b, a, r, p }; T.poc[T.B[29].t] = pocPx; return T;
}
int main() {
    { swc::Engine T = eng(109.6); swc::markTpoc(T); const swc::Wave& p = T.W[3];
      chk(p.tpoc && !p.tst && !p.bkt && !p.toi && !p.pb, "a Tst that also tests P (within 0.1 ATR, 50%+) shows Tpoc only");
      std::printf("ret %.2f tpoc %d tst %d\n", p.ret, (int)p.tpoc, (int)p.tst); }
    { swc::Engine T = eng(112.0); swc::markTpoc(T); const swc::Wave& p = T.W[3]; chk(!p.tpoc && p.tst, "P not tested: the Tst stays"); }
    { swc::Engine T = eng(109.6); T.W[3].tst = false; T.W[3].bkt = true; swc::markTpoc(T); chk(T.W[3].tpoc && !T.W[3].bkt, "Tbo + Tpoc: Tpoc"); }
    { swc::Engine T = eng(109.6); T.W[3].tst = false; swc::markTpoc(T); T.W[3].toi = false; swc::markToi(T); chk(T.W[3].tpoc && !T.W[3].toi, "Toi after a Tpoc: Tpoc stays, no Toi"); }
    chk(std::string(swc::VERSION) >= "1.72.0", "version 1.72.0+");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
