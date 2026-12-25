// t_h4levels.cpp - HtfSr 1.2.0 / CobSignalLogic 1.24.0 / AlignRead 1.7.0 (Rassul 2026-12-24 19:29 CT "yes move to 4h"): the 4-hour R1 / R2 / S1 / S2 of a 3-minute chart
// against 4-hour candles built by hand (5 PM, 9 PM, 1 AM, 5 AM, 9 AM, 1 PM) and an own 3-bar ZigZag written from his words, and against the 4-hour chart's own walk.
// g++ -std=c++17 -O1 -I.. t_h4levels.cpp -o x && ./x <3-minute bars: "end o h l c v" lines> ...
#include "../HtfSr.h"
#include "CobSignalLogic.h"
#include "AlignRead.h"
#include <climits>
#include <cstdio>
#include <vector>
struct B { long long t; double o, h, l, c, v; };
struct C { long long s; double h, l, c; };   // s = the 4-hour candle's start
static long long startOf(long long tEnd) { const long long x = tEnd - 180; long long d = x / 86400, m = (x - d * 86400) / 60; static const int S[7] = { -180, 60, 300, 540, 780, 1020, 1260 };   // minutes: 9 PM the day before, 1, 5, 9 AM, 1, 5, 9 PM
    int k = 0; for (int i = 0; i < 7; ++i) if (m >= S[i]) k = i; return d * 86400 + S[k] * 60LL; }
struct Lv { double r1 = NAN, r2 = NAN, s1 = NAN, s2 = NAN; bool a = false, b = false, c = false, d = false; };
static Lv byHand(const std::vector<C>& H) {   // the last one is forming
    std::vector<std::pair<int, int> > pv; const int n = (int)H.size(); if (n < 2) return Lv(); int dir = H[1].h >= H[0].h ? 1 : -1, e = 0;
    for (int i = 1; i < n; ++i) { if (dir > 0) { if (H[i].h > H[e].h) { e = i; continue; } if (i >= 3 && i != e && H[i].l < std::min(std::min(H[i - 1].l, H[i - 2].l), H[i - 3].l)) { pv.push_back({ e, 1 }); e = i; dir = -1; } }
        else { if (H[i].l < H[e].l) { e = i; continue; } if (i >= 3 && i != e && H[i].h > std::max(std::max(H[i - 1].h, H[i - 2].h), H[i - 3].h)) { pv.push_back({ e, -1 }); e = i; dir = 1; } } }
    std::vector<int> hi, lo; for (size_t q = pv.size(); q-- > 0;) (pv[q].second > 0 ? hi : lo).push_back(pv[q].first);
    auto st = [&](int p, double x, int sd) { for (int q = p + 1; q < n - 1; ++q) if (sd > 0 ? H[q].c > x : H[q].c < x) return false; return true; }; Lv o;
    if (!hi.empty()) { o.r1 = H[hi[0]].h; o.a = st(hi[0], o.r1, 1); const int b = hi.size() > 1 && H[hi[1]].h > o.r1 ? hi[1] : hi[0]; o.r2 = H[b].h; o.b = st(b, o.r2, 1); }
    if (!lo.empty()) { o.s1 = H[lo[0]].l; o.c = st(lo[0], o.s1, -1); const int b = lo.size() > 1 && H[lo[1]].l < o.s1 ? lo[1] : lo[0]; o.s2 = H[b].l; o.d = st(b, o.s2, -1); }
    return o; }
static bool eq(double x, double y) { return (std::isnan(x) && std::isnan(y)) || x == y; }
int main(int n, char** v) {
    int bad = 0; for (int a = 1; a < n; ++a) { std::vector<B> X; B b; std::FILE* f = std::fopen(v[a], "r"); if (!f) { std::printf("no %s\n", v[a]); return 1; } while (std::fscanf(f, "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) X.push_back(b); std::fclose(f);
        if (X.size() > 12000) X.erase(X.begin(), X.end() - 12000);
        hsr::Walk W; cobs::Htf K; std::vector<C> H; long d1 = 0, d2 = 0, d3 = 0, d4 = 0, lv = 0; long long pk = LLONG_MIN;
        for (const B& x : X) { const long long s = startOf(x.t); if (H.empty() || H.back().s != s) H.push_back(C{ s, x.h, x.l, x.c }); else { C& c = H.back(); c.h = std::max(c.h, x.h); c.l = std::min(c.l, x.l); c.c = x.c; }
            hsr::Bar q; q.t = x.t; q.h = x.h; q.l = x.l; q.c = x.c; const hsr::Snap y = W.add(q, 180); cobs::Bar z; z.t = x.t; z.o = x.o; z.h = x.h; z.l = x.l; z.c = x.c; z.v = x.v; const cobs::HSnap w = K.add(z, 180);
            const Lv o = byHand(H); lv += o.a + o.b + o.c + o.d;
            if (!(eq(o.r1, y.r1) && eq(o.r2, y.r2) && eq(o.s1, y.s1) && eq(o.s2, y.s2) && o.a == y.r1ok && o.b == y.r2ok && o.c == y.s1ok && o.d == y.s2ok)) ++d1;
            if (!(eq(w.r1, y.r1) && eq(w.r2, y.r2) && eq(w.s1, y.s1) && eq(w.s2, y.s2) && w.r1ok == y.r1ok && w.r2ok == y.r2ok && w.s1ok == y.s1ok && w.s2ok == y.s2ok)) ++d2;
            if ((int)H.size() != (int)W.HB.size()) ++d3;
            const long long bk = aln::bkey(x.t); if (bk < pk) ++d4; pk = bk; const long long st = aln::sess(x.t) * 86400 - 7 * 3600 + aln::bucket(x.t) * aln::HTF_P; if (st != s) ++d4; }
        hsr::Walk V; hsr::Snap e; for (size_t i = 0; i < H.size(); ++i) { hsr::Bar q; q.t = H[i].s + 14400; q.h = H[i].h; q.l = H[i].l; q.c = H[i].c; e = V.add(q, 14400); } const Lv o = byHand(H); const bool own = eq(e.r1, o.r1) && eq(e.r2, o.r2) && eq(e.s1, o.s1) && eq(e.s2, o.s2);
        std::printf("%s bars %zu, 4-hour candles %zu, levels standing %ld: by hand v chart %ld, Cob v chart %ld, candle count %ld, bucket %ld differences, the 4-hour chart's own %s | R1 %.6g S1 %.6g\n", v[a], X.size(), H.size(), lv, d1, d2, d3, d4, own ? "same" : "DIFFERENT", e.r1, e.s1); if (d1 || d2 || d3 || d4 || !own) ++bad; }
    std::printf(bad ? "FAILED %d\n" : "ALL PASS (0 differences)\n", bad); return bad ? 1 : 0; }
