// t_htf.cpp - CobBoxLogic.h 1.4.0 htfDir (the HTFR line) == lra.trade_def.htf_levels "dir" bar by bar on real ES / GC / CL 3-min bars
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_htf.cpp -o t_htf && ./t_htf
#include "../CobBoxLogic.h"
#include <cstdio>
#include <fstream>
struct B { long long t; double h, l; };
int main() {
    int bad = 0, n = 0, files = 0;
    for (const char* m : { "ES", "GC", "CL" }) {
        std::ifstream in(std::string("htf_") + m + ".txt"); std::vector<B> all; std::vector<int> want; B b; int d;
        while (in >> b.t >> b.h >> b.l >> d) { all.push_back(b); want.push_back(d); }
        if (all.empty()) continue;
        ++files;
        std::vector<B> pre; int mism = 0;
        for (size_t i = 0; i < all.size(); ++i) { pre.push_back(all[i]); const int got = cbx::htfDir(pre, 180); ++n; if (got != want[i]) { if (mism++ < 3) std::printf("%s bar %zu t=%lld got %d want %d\n", m, i, all[i].t, got, want[i]); } }
        std::printf("%s: %zu bars, %d differ\n", m, all.size(), mism); bad += mism;
    }
    std::vector<B> none; const int z = cbx::htfDir(none, 180); std::vector<B> one{ { 100, 1, 0 } };
    const bool edge = z == 0 && cbx::htfDir(one, 180) == 0 && cbx::htfDir(one, 0) == 0 && cbx::htfDir(one, 7000) == 0;
    std::printf("edge cases %s\n", edge ? "ok" : "FAIL");
    const bool ok = files == 3 && bad == 0 && n > 3000 && edge;
    std::printf("t_htf: %s (%d bars compared)\n", ok ? "all passed" : "FAILED", n);
    return ok ? 0 : 1;
}
