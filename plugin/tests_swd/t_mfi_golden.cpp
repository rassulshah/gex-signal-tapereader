// t_mfi_golden.cpp (2026-12-13, lsMFI 1.10.0 - from the independent review's x_cmp.cpp) - with its DEFAULT settings lsMFI 1.10.0 draws exactly what
// 1.9.2 drew: bars added one at a time (81 calc + draw steps), a Price Wave pullback banner (LRA_PBW_) so the pullback divergence colours run;
// every drawn primitive printed as 1.9.2's run printed it and hashed (FNV-1a 64). The expected hashes are 1.9.2's output on the same fixtures
// (12,150 primitives each, 4.6k-6.7k coloured). Also: with Exponential 5 / orange the colours still run on the orange line.
// Build: g++ -std=c++17 -O1 -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -Imock_mfi -I.. -I<plugin> t_mfi_golden.cpp -o tg
//        ./tg es_1201.csv && ./tg nq_1201.csv && ./tg es_1203.csv
#include "mock_mfi/irtsdk.h"
namespace mock { Host* current = nullptr; }
#include "../MoneyFlow.cpp"
#include <cinttypes>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#ifndef CFG_N
#define CFG_N 2
#endif
#ifndef CFG_T
#define CFG_T 0
#endif
int main(int argc, char** argv) {
    char tmpl[] = "/tmp/mfi_golden_XXXXXX"; const std::string home = mkdtemp(tmpl); setenv("USERPROFILE", home.c_str(), 1);
    mkdir((home + "/InvestorRT").c_str(), 0700); mkdir((home + "/InvestorRT/rtx").c_str(), 0700); mkdir((home + "/InvestorRT/rtx/lsFlexLevels").c_str(), 0700); mkdir((home + "/InvestorRT/rtx/lsFlexLevels/MFI").c_str(), 0700);
    mock::Host all; { std::ifstream f(argv[1]); std::string l; while (std::getline(f, l)) { std::stringstream s(l); long long t; double o, h, lo, c, v; char k;
        if (!(s >> t >> k >> o >> k >> h >> k >> lo >> k >> c >> k >> v)) continue; all.t.push_back((RTDATE)t); all.f[0].push_back((float)o); all.f[1].push_back((float)h); all.f[2].push_back((float)lo); all.f[3].push_back((float)c); all.vol.push_back((unsigned long)v); } }
    const int N = (int)all.t.size(), steps = argc > 2 ? atoi(argv[2]) : 80;
    // banner: consecutive same-side pivots over the whole fixture
    std::vector<swd::Bar> B; for (int i = 0; i < N; ++i) { swd::Bar b; b.t = (long long)all.t[i]; b.o = all.f[0][i]; b.h = all.f[1][i]; b.l = all.f[2][i]; b.c = all.f[3][i]; b.v = (double)all.vol[i]; B.push_back(b); }
    const std::vector<swd::Piv> P = swd::pivots(B); std::string txt = std::to_string(swdMs()) + "|"; int k = 0;
    for (size_t i = P.size(); i-- > 2 && k < 55;) { const swd::Piv& b = P[i]; for (size_t j = i; j-- > 0;) if (P[j].side == b.side) { txt += std::to_string(B[P[j].bar].t) + "," + std::to_string(B[b.bar].t) + "," + (b.side > 0 ? "1" : "-1") + ";"; ++k; break; } }
    mock::Host H; H.stored = {CFG_N, CFG_N == 2 && CFG_T == 0 ? 0x003D8BFF : 0x00FFA500, CFG_T};
    mock::current = &H; cppExtension* x = CreateExtension(); x->setup();
    bb::bbSet(bb::key("LRA_PBW_", H.sym, H.spb, H.chartLabel), txt);
    long tot = 0, colored = 0, gr = 0, base = 0; std::uint64_t hsh = 0xcbf29ce484222325ULL; char ln[160];
    for (int s = steps; s >= 0; --s) {
        const int n = N - s; H.t.assign(all.t.begin(), all.t.begin() + n); for (int a = 0; a < 4; ++a) H.f[a].assign(all.f[a].begin(), all.f[a].begin() + n); H.vol.assign(all.vol.begin(), all.vol.begin() + n);
        H.first = std::max(0, n - 150); H.drawn.clear(); x->calc(0); x->draw();
        for (const auto& p : H.drawn) { const int m = std::snprintf(ln, sizeof ln, "%d %c %d %d %d %d %06lX %d\n", s, p.k, p.x0, p.y0, p.x1, p.y1, (unsigned long)p.col, p.w);
            for (int q = 0; q < m; ++q) { hsh ^= (unsigned char)ln[q]; hsh *= 0x100000001b3ULL; }
            ++tot; if (p.col != (unsigned long)(CFG_N == 2 && CFG_T == 0 ? 0x3D8BFF : 0xFFA500)) ++colored; else ++base; if (p.col == swd::C_GREEN || p.col == swd::C_RED) ++gr; }
    }
    x->destroy(); delete x;
    const std::string fx = argv[1]; int bad = 0;
    if (CFG_N == 2 && CFG_T == 0) {
        const std::uint64_t want = fx.find("es_1201") != std::string::npos ? 0xfa9e111e32e1a695ULL : fx.find("nq_1201") != std::string::npos ? 0x659dc121d30b7196ULL : fx.find("es_1203") != std::string::npos ? 0x7d2873e37f4a0d44ULL : 0;
        if (hsh != want) { ++bad; std::printf("FAIL default drawing differs from 1.9.2 (%016" PRIx64 " vs %016" PRIx64 ")\n", hsh, want); }
        if (tot != 12150 || gr < 1000) { ++bad; std::printf("FAIL primitives %ld, divergence-coloured %ld\n", tot, gr); }
    } else if (gr < 500 || base < 1000) { ++bad; std::printf("FAIL custom settings: divergence-coloured %ld, orange %ld\n", gr, base); }
    std::printf("t_mfi_golden %s (smoothing %d / type %d): %ld primitives, %ld divergence-coloured, hash %016" PRIx64 " - %s\n", fx.c_str(), CFG_N, CFG_T, tot, gr, hsh, bad ? "FAILED" : "ok");
    return bad ? 1 : 0;
}
