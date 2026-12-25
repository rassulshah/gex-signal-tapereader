// t_gc4h2200.cpp - Price Wave 2.20.0 review: a 240-minute gold / copper chart has its key levels (no 4-hour candle is ever inside their RTH: 5 - 9 AM starts before the open,
// 9 AM - 1 PM ends after 12:30), every other market keeps what it had; and the 4-hour period keys run on without a gap at the session roll.
// g++ -std=c++17 -w -I.. t_gc4h2200.cpp -o x && ./x <folder with GC.txt HG.txt ES.txt: 3-minute "t o h l c v", t = bar END, local seconds>
#include "../SweepCobLogic.h"
#include <cstdio>
#include <string>
#include <vector>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
int main(int c, char** v) {
    if (c < 2) { std::printf("needs the bar folder\n"); return 2; }
    const char* mk[3] = { "GC", "HG", "ES" }; const double tk[3] = { 0.1, 0.0005, 0.25 };
    for (int q = 0; q < 3; ++q) { std::FILE* f = std::fopen((std::string(v[1]) + "/" + mk[q] + ".txt").c_str(), "r"); chk(f != nullptr, std::string("bars ") + mk[q]); if (!f) continue;
        std::vector<swc::Bar> H; long long k0 = -1, t; double o, h, l, cl, vo;
        while (std::fscanf(f, "%lld %lf %lf %lf %lf %lf", &t, &o, &h, &l, &cl, &vo) == 6) { const long long k = aln::bkey(t);
            if (k != k0) { k0 = k; swc::Bar b; b.t = aln::sess(t) * 86400 - 7 * 3600 + (long long)(aln::bucket(t) + 1) * aln::HTF_P; b.o = o; b.h = h; b.l = l; b.c = cl; b.v = vo; H.push_back(b); }
            else { swc::Bar& b = H.back(); b.h = std::max(b.h, h); b.l = std::min(b.l, l); b.c = cl; b.v += vo; } }
        std::fclose(f); swc::Engine E; E.htfMode = true; E.setMarket(mk[q], tk[q], 14400); for (const swc::Bar& b : H) E.addBar(b);
        size_t full = 0; for (const auto& s : E.L) if (s.second.count("ONH") && s.second.count("ONL") && s.second.count("PWH")) ++full;
        std::printf("%s: %zu 4-hour candles, %zu sessions with levels, %zu of them with ONH / ONL / PWH\n", mk[q], H.size(), E.L.size(), full); chk(E.L.size() >= 30 && full >= 25, std::string(mk[q]) + ": key levels on the 4-hour chart");
        if (!E.L.empty()) { std::printf("  newest:"); for (const auto& x : E.L.rbegin()->second) std::printf(" %s %.4f", x.first.c_str(), x.second); std::printf("\n"); } }
    const long long s = 20000LL * 86400 - 7 * 3600; for (long long e = s + 180; e < s + 5 * 86400; e += 180) { const long long a = aln::bkey(e), b = aln::bkey(e + 180); if (!(b == a || b == a + 1)) { chk(false, "a gap in the period keys"); break; } }
    chk(aln::bkey(s + 180) - 1 == aln::bkey(s), "the candle before 5 PM is the key before");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
