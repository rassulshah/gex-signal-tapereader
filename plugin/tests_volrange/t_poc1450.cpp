// Range pane 1.45.0 (RangeRLogic 1.11.0, no POC rule): the coloured bars = Price Wave's trigger, bar for bar. g++ -std=c++17 -w -O2 -I.. t_poc1450.cpp && ./a.out
#include <cstring>
#include "SweepCobLogic.h"
#include "VolRangeLogic.h"
#include <cstdio>
int main() { int bad = 0; const char* F[] = { "../tests_sweepcob/cl_1231.txt", "../tests_sweepcob/es_1231.txt" }; const char* M[] = { "CL", "ES" }; const double T[] = { .01, .25 };
    for (int k = 0; k < 2; ++k) { FILE* f = std::fopen(F[k], "r"); if (!f) return 1; swc::Engine E; E.setMarket(M[k], T[k], 180); E.rr.pocMust = true; vrr::Engine R; R.mode = vrr::RANGE; R.tick = T[k]; R.spb = 180; R.mkt = M[k]; R.hlOn = true; R.pocMust = true; int asked = 0; R.cpocAt = [&](int) { ++asked; return NAN; };
        swc::Bar b; long long q; while (std::fscanf(f, "%lld %lf %lf %lf %lf %lf %lld", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v, &q) == 7) { E.addBar(b); vrr::Bar z; z.t = b.t; z.o = b.o; z.h = b.h; z.l = b.l; z.c = b.c; z.v = b.v; R.addBar(z); } std::fclose(f);
        int n = 0, off = 0; for (int i = 0; i < (int)E.B.size(); ++i) { const int a = E.rr.rAt(i), c = i < (int)R.rv.size() ? R.rv[i] : 0; n += a != 0; off += a != c; }
        const bool ok = n > 20 && !off && !asked && R.pend.empty(); bad += !ok; std::printf("%s %s: %d triggers, %d off, POC asked %d\n", ok ? "ok  " : "FAIL", M[k], n, off, asked); }
    return bad; }
