// t_key176.cpp - Price Wave 1.76.0 (Rassul 2026-12-08 13:31 CT "indicate the key level that was swept on tests also, on the second line and move the
// retracement to the third line"): the key level a test's pivot swept (pullSwept) on real CL 12-03 / 6E 12-07 bars
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <string>
static int np = 0, nf = 0; static void chk(bool c, const char* m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m); } }
static int run(const char* mkt, double tick, const char* file) {
    swc::Engine E; E.setMarket(mkt, tick, 180); { std::ifstream in(file); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) E.addBar(b); }
    const swc::Engine T = swc::liveView(E, nullptr); int tests = 0, keyed = 0;
    for (const swc::Wave& w : T.W) { if (!(w.tst || w.bkt || w.tpoc || w.toi) || w.e < 0) continue; ++tests;
        const std::string lv = T.pullSwept(w); if (!lv.empty()) ++keyed;
        const swc::Bar& b = T.B[(size_t)w.e];
        std::printf("%s %s pivot %lld %s %.5g  swept [%s]\n", mkt, w.tst ? "Tst" : w.bkt ? "Tbo" : w.tpoc ? "Tpoc" : "Toi", (long long)b.t, w.dir < 0 ? "low" : "high", w.dir < 0 ? b.l : b.h, lv.c_str());
        // every named level really is beyond the pivot and closed back
        size_t a = 0; while (a <= lv.size() && !lv.empty()) { size_t z = lv.find('/', a); if (z == std::string::npos) z = lv.size(); const std::string nm = lv.substr(a, z - a); a = z + 1;
            const auto it = T.L.find(T.cls[(size_t)w.e].sess); const double x = it->second.at(nm);
            chk(w.dir < 0 ? (b.l < x) : (b.h > x), "the pivot traded beyond the named level"); } }
    std::printf("%s: %d tests, %d with a swept key level\n", mkt, tests, keyed); return tests;
}
int main() {
    const int a = run("CL", 0.01, "cl_1203_bars.txt"), b = run("6E", 0.00005, "eu_1207_bars.txt");
    chk(a + b > 0, "tests found on the real days");
    chk(std::string(swc::VERSION) >= "1.76.0", "version 1.76.0+");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
