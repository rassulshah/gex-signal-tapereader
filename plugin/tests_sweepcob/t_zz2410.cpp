// t_zz2410: Price Wave 2.41.0, Rassul 2026-12-28 09:15 CT "no other rules,  either the zigzag is up or dn": the daily, 4-hour and 30-minute chip = the way that chart's own ZigZag LINE goes at that moment
// (the newest coloured one liveView draws there), at every 3-minute candle, closed or forming; never "-" once there is a ZigZag; the line has its colour from the start
#include "SweepCobLogic.h"
#include <cstdio>
#include <random>
static int bad = 0, okN = 0; static void chk(bool c, const std::string& s) { if (c) ++okN; else ++bad; std::printf("%s %s\n", c ? "PASS" : "FAIL", s.c_str()); }
typedef std::vector<swc::Bar> V;
static int lineDir(const V& H, const swc::Bar& f, int per) { swc::Engine E; E.setMarket("ES", .25, per); for (const auto& b : H) E.addBar(b); const swc::Engine T = swc::liveView(E, &f); int d = 0; for (const auto& w : T.W) if (swc::legWaveOk(T, w, (int)H.size())) d = w.dir; return d; }   // the newest line drawn in colour
int main() {
    long long n = 0, diff = 0, zero = 0, flips = 0, lw = 0, lwBad = 0; std::mt19937 g(5);
    for (int run = 0; run < 6; ++run) { V B; double p = 7000 + run * 100; std::normal_distribution<double> Z(0, run % 2 ? 1.5 : 4); long long t = 1793552400LL + 180; const long long P = run % 3 == 0 ? 86400 : run % 3 == 1 ? 14400 : 1800; const int days = P == 86400 ? 60 : P == 14400 ? 20 : 5;
        for (int d = 0; d < days; ++d) { for (int i = 0; i < 460; ++i, t += 180) { if (d % 7 >= 5) continue; swc::Bar b; b.t = t; b.o = p; p = std::round((p + Z(g)) * 4) / 4; b.c = p; b.h = std::max(b.o, b.c) + std::fabs(std::round(Z(g))) / 4; b.l = std::min(b.o, b.c) - std::fabs(std::round(Z(g))) / 4; b.v = 1; B.push_back(b); } t += 86400 - 460 * 180; }
        const bool day = P == 86400; auto key = [&](long long x) { return day ? aln::sess(x) : swc::hrKeyP(x, P); }; V H; swc::Bar cur; bool have = false; long long k0 = 0; int was = 0; const size_t step = day ? 97 : P == 14400 ? 23 : 3;
        swc::LegWalk W; std::vector<int> want;
        for (size_t i = 0; i < B.size(); ++i) { const long long k = key(B[i].t); if (!have || k != k0) { if (have) H.push_back(cur); have = true; k0 = k; cur = B[i]; } else { cur.h = std::max(cur.h, B[i].h); cur.l = std::min(cur.l, B[i].l); cur.c = B[i].c; }
            if (H.size() < 12 || i % step) continue; V C(B.begin(), B.begin() + (long)i); const int c = [&]() { swc::LegWalk w; swc::legWalk(C, &B[i], 180, "ES", P, nullptr, w); return w.now; }(), l = lineDir(H, cur, (int)P);
            ++n; diff += c != l; zero += c == 0; if (was && c != was) ++flips; was = c; }
        swc::Engine E; E.setMarket("ES", .25, (int)P); for (const auto& b : H) E.addBar(b); const swc::Engine T = swc::liveView(E, &cur); for (const auto& w : T.W) { ++lw; lwBad += swc::legWaveOk(T, w, (int)H.size()) == (w.live && w.dir != T.zzD); } }
    chk(n > 1500 && diff == 0, "chip = the line's direction: " + std::to_string(n) + " looks, " + std::to_string(diff) + " different"); chk(zero == 0, "never a dash"); chk(flips > 20, "it turns: " + std::to_string(flips) + " times"); chk(lw > 60 && lwBad == 0, "every line in its colour: " + std::to_string(lw));
    // by hand: a day under the lows of the 3 days before it turns the line; a close under the prior low alone does not
    auto D = [](double h, double l, double c) { swc::Bar b; b.o = (h + l) / 2; b.h = h; b.l = l; b.c = c; b.v = 1; return b; }; V H{ D(10, 5, 8), D(11, 6, 10), D(12, 7, 11), D(13, 9, 12), D(14, 11, 13) }; V A; swc::Zz z; for (const auto& b : H) { swc::zzStep(A, b, z); A.push_back(b); }
    const swc::Bar u = D(13, 8, 8.5), d = D(13, 6.5, 12); const swc::Leg a = swc::legOf(A, z, &u, true), b = swc::legOf(A, z, &d, true), e = swc::legOf(A, z, nullptr, true); chk(e.col() == 1, "up"); chk(a.col() == 1, "a close under yesterday's low (8.5 < 11), the line still up: up"); chk(b.col() == -1, "under the lows of the 3 days before it: the line turns, down, whatever the close");
    std::printf("t_zz2410: %d pass, %d fail\n", okN, bad); return bad ? 1 : 0; }
