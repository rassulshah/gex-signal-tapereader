// tests_review/t_hl_host.cpp (2026-12-13 pre-trading review, lsHodLod 2.65.x) - the IRT host on the mock SDK (tests_review/mock/irtsdk.h) with
// the real ES 3-min candles of tests_hodlod/hl2210/bars_ES.txt (~35 sessions, CT END stamps, ticks: t h l c o) and a fresh LRA-KeyLevels file:
// the history loaded at once, then the last 2 sessions fed one candle at a time (forming candle opened, then finished) with calc + draw
// after each step; a symbol change and back; destroy. Checks: never a fault state, the status file written with the HOD / LOD box, the
// Stops column and the PRIORDAY line, every clock timer released on destroy, draw / calc time (printed); ASan + LeakSanitizer catch the rest.
// Build (from plugin/tests_review): g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Imock -I.. t_hl_host.cpp -o th && ./th ../tests_hodlod/hl2210/bars_ES.txt
#include "mock/irtsdk.h"
#include "../HodLod.cpp"
#include <chrono>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
namespace mock { Host* current = nullptr; }

static int ok = 0, nf = 0;
static void C(bool c, const std::string& m) { if (c) ++ok; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static std::string rd(const std::string& p) { std::ifstream i(p.c_str(), std::ios::binary); std::stringstream s; s << i.rdbuf(); return s.str(); }
struct Q { long long t; double o, h, l, c; };

int main(int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "../tests_hodlod/hl2210/bars_ES.txt";
    std::vector<Q> all; { std::ifstream in(path); long long t, h, l, c, o; while (in >> t >> h >> l >> c >> o) all.push_back(Q{ t, o * 0.25, h * 0.25, l * 0.25, c * 0.25 }); }
    C(all.size() > 5000, "bars loaded (" + std::to_string(all.size()) + ")");
    if (all.size() < 5000) { std::printf("t_hl_host: %d pass, %d fail\n", ok, nf); return 1; }
    char tmpl[] = "/tmp/hlhostXXXXXX"; const char* dir = mkdtemp(tmpl); setenv("USERPROFILE", dir, 1);
    for (const char* d : { "HodLod", "RevRead", "CobSignal", "DealerProfile", "Voice", "Perf" }) mkdir((std::string(dir) + "/" + d).c_str(), 0755);
    // a fresh key-level file near the last session's prices (the names the Stops column reads)
    const Q& z = all.back();
    { std::ofstream k((std::string(dir) + "/LRA-KeyLevels-ES.csv").c_str());
      k << "KEYLV,1," << (long long)time(nullptr) << "\n" << "L|PWH|" << z.c + 60 << "|0\nL|PDH|" << z.c + 20 << "|0\nL|ONH/LonHI|" << z.c + 8 << "|0\nL|AsiaHI|" << z.c + 12 << "|0\n"
        << "L|PHH|" << z.c + 4 << "|0\nL|PHL|" << z.c - 4 << "|0\nL|AsiaLO|" << z.c - 12 << "|0\nL|ONL|" << z.c - 9 << "|0\nL|LonLO|" << z.c - 7 << "|0\nL|PDL|" << z.c - 25 << "|0\nL|PWL|" << z.c - 70 << "|0\n"; }

    mock::Host H; H.root = "ES"; H.sym = "ESZ26"; H.spb = 180; H.tick = 0.25; H.chartLabel = "ES 3m"; H.paneL = 0; H.paneT = 0; H.paneR = 1600; H.paneB = 800;
    mock::current = &H; mock::declared.clear();
    cppExtension* x = CreateExtension(); x->init(); x->setup();
    auto setBar = [&](size_t i, const Q& q) {
        if (H.t.size() <= i) { H.t.push_back((RTDATE)q.t); for (int k = 0; k < 4; k++) H.f[k].push_back(0); H.vol.push_back(1000); }
        H.t[i] = (RTDATE)q.t; H.f[0][i] = (float)q.o; H.f[1][i] = (float)q.h; H.f[2][i] = (float)q.l; H.f[3][i] = (float)q.c; };
    auto view = [&]() { const int n = (int)H.t.size(); H.first = std::max(0, n - 150); double lo = 1e18, hi = -1e18;
        for (int i = H.first; i < n; i++) { lo = std::min(lo, (double)H.f[2][(size_t)i]); hi = std::max(hi, (double)H.f[1][(size_t)i]); } H.lo = lo - 30; H.hi = hi + 30; };
    double maxCalc = 0, maxDraw = 0, sumCalc = 0, sumDraw = 0; int nCalc = 0, nDraw = 0; size_t maxPrims = 0;
    auto step = [&]() {
        view();
        auto a = std::chrono::steady_clock::now(); x->calc(0); auto b = std::chrono::steady_clock::now();
        H.drawn.clear(); x->draw(); auto c = std::chrono::steady_clock::now();
        const double mc = std::chrono::duration<double, std::milli>(b - a).count(), md = std::chrono::duration<double, std::milli>(c - b).count();
        maxCalc = std::max(maxCalc, mc); maxDraw = std::max(maxDraw, md); sumCalc += mc; sumDraw += md; ++nCalc; ++nDraw; maxPrims = std::max(maxPrims, H.drawn.size()); };
    const size_t feedFrom = all.size() - 920;
    for (size_t i = 0; i < feedFrom; i++) setBar(i, all[i]);
    view(); H.drawn.clear(); x->draw();   // (2.65.2) draw before the first calc: reads only - IRT does not keep a pointer set inside draw()
    C(H.userData == nullptr, "draw before the first calc creates no chart state (calc does)");
    step();
    C(H.userData != nullptr, "calc created the chart state");
    if (argc > 2 && std::string(argv[2]) == "drawstate") { x->destroy(); delete x; std::printf("t_hl_host (drawstate only): %d pass, %d fail\n", ok, nf); return nf ? 1 : 0; }
    bool faultSeen = false; std::string firstFault;
    const std::string sp = std::string(dir) + "/HodLod.status-ES-180.txt";
    for (size_t i = feedFrom; i < all.size(); i++) {
        Q f = all[i]; f.h = f.o; f.l = f.o; f.c = f.o; setBar(i, f); step();      // the new candle opens
        setBar(i, all[i]); step();                                              // ... and finishes
        if ((i - feedFrom) % 100 == 0) { const std::string s = rd(sp); if (s.find("STATE,fault") != std::string::npos && !faultSeen) { faultSeen = true; firstFault = s.substr(s.find("STATE,fault"), 120); } }
    }
    C(!faultSeen, "no fault state while feeding" + (faultSeen ? " (" + firstFault + ")" : std::string()));
    // the 1 s countdown clock: a timer event redraws, an unknown id is not ours
    { RTX_EVENT e; std::memset(&e, 0, sizeof e); e.v.timer.id = mock::timersLive.empty() ? -1 : mock::timersLive.front(); const int inv0 = H.invalidates;
      C(!mock::timersLive.empty() && static_cast<HodLod*>(x)->timer(&e) == RTX_OK, "the countdown clock timer is ours"); (void)inv0;
      e.v.timer.id = 123456; C(static_cast<HodLod*>(x)->timer(&e) == RTX_FAIL, "an unknown timer id is not ours"); }
    // the status file
    for (int k = 0; k < 3; k++) { sleep(1); step(); }
    const std::string s = rd(sp);
    auto line = [&](const char* key) { const size_t p = s.find(std::string("\n") + key); if (p == std::string::npos) return std::string(); const size_t e = s.find('\n', p + 1); return s.substr(p + 1, e == std::string::npos ? std::string::npos : e - p - 1); };
    C(!s.empty() && s.find("VERSION,") != std::string::npos, "status file written");
    C(line("STATE").find("fault") == std::string::npos, "final state: " + line("STATE"));
    C(line("HODLOD_BOX").find(",drawn ") != std::string::npos, "the HOD / LOD box drawn: " + line("HODLOD_BOX").substr(0, 160));
    C(line("STOPS").find("drawn in the box") != std::string::npos, "the Stops column drawn: " + line("STOPS").substr(0, 220));
    C(line("PRIORDAY").find(",days 7 ") != std::string::npos, "7 prior-day HOD / LOD pairs: " + line("PRIORDAY").substr(0, 160));
    std::printf("%s\n%s\n%s\n%s\n%s\n", line("STOPS").c_str(), line("CHIPS").c_str(), line("NOW_LEVELS").substr(0, 300).c_str(), line("PRIORDAY").c_str(), line("LAST5").c_str());
    // a symbol change and back (the chart's state resets, nothing kept from the other market)
    H.root = "NQ"; H.sym = "NQZ26"; step(); H.root = "ES"; H.sym = "ESZ26"; step();
    C(rd(sp).find("STATE,fault") == std::string::npos, "symbol change and back: no fault");
    // a shorter history (IRT reloads fewer bars)
    { const size_t keep = all.size() - 3000; mock::Host& G = H; G.t.erase(G.t.begin(), G.t.begin() + (long)keep); for (int k = 0; k < 4; k++) G.f[k].erase(G.f[k].begin(), G.f[k].begin() + (long)keep); G.vol.erase(G.vol.begin(), G.vol.begin() + (long)keep); step(); step(); }
    C(rd(sp).find("STATE,fault") == std::string::npos, "shorter history: no fault");
    std::printf("timing (ASan build): calc max %.1f ms mean %.2f ms (%d), draw max %.1f ms mean %.2f ms (%d), prims max %zu\n", maxCalc, sumCalc / nCalc, nCalc, maxDraw, sumDraw / nDraw, nDraw, maxPrims);
    x->destroy(); delete x;
    C(mock::timersLive.empty(), "every timer released on destroy (" + std::to_string(mock::timersLive.size()) + " live)");
    C(mock::dboAlive == 0, "no order feed left open");
    std::printf("t_hl_host: %d pass, %d fail\n", ok, nf);
    return nf ? 1 : 0;
}
