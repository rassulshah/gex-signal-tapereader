// test_sessionvwap_1130.cpp - lsSessionVWAP 1.16.0 (Rassul 2026-12-31 11:25 CT "lets also remove the 50 period vwap .. the chart is very noisey"): no white line on any chart; the
// session VWAP and its bands as before. Real CL and 6E candles (tests_sweepcob/sq2590_*.txt) on the mock SDK. (was the test of the rolling 50 VWAP, 1.13.0.)
//   g++ -std=c++17 -Wall -Wextra -fsanitize=address,undefined -ISessionVWAP_test_support -I. test_sessionvwap_1130.cpp && ./a.out
#include "irtsdk.h"
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sys/stat.h>
namespace mock { Host* current = NULL; }
#include "SessionVWAP.cpp"
static int passed = 0, failed = 0;
#define CHECK(c, t) do { if (c) { ++passed; std::cerr << "PASS " << t << "\n"; } else { ++failed; std::cerr << "FAIL: " << t << " (line " << __LINE__ << ")\n"; } } while (0)
struct Raw { long long t; double o, h, l, c, v; };
static std::vector<Raw> load(const char* f) { std::vector<Raw> R; std::ifstream in(f); Raw r; while (in >> r.t >> r.o >> r.h >> r.l >> r.c >> r.v) R.push_back(r); return R; }
static void put(mock::Host& H, const std::vector<Raw>& R, size_t n) { for (int a = 0; a < 15; ++a) H.f[a].assign(n, 0.0f); for (int a = 0; a < 2; ++a) H.i[a].assign(n, 0UL);
    for (size_t i = 0; i < n; ++i) { H.i[(int)barDateTime][i] = (unsigned long)R[i].t; H.i[(int)barVolume][i] = (unsigned long)R[i].v; H.f[(int)barOpen][i] = (float)R[i].o; H.f[(int)barHigh][i] = (float)R[i].h; H.f[(int)barLow][i] = (float)R[i].l; H.f[(int)barClose][i] = (float)R[i].c; } }
static bool white(const mock::Line& l) { return ((unsigned long)l.c & 0xFFFFFFul) == 0xFFFFFFul; }
static int names(const mock::Host& H) { int n = 0; for (const mock::Text& t : H.texts) n += t.s == "VWAP 50"; return n; }
static void go(SessionVWAP& x, mock::Host& H) { mock::current = &H; H.lines.clear(); H.texts.clear(); x.draw(); }
int main()
{
    setenv("TZ", "UTC", 1); tzset(); mkdir("sv1130_tmp", 0755); for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((std::string("sv1130_tmp") + d).c_str(), 0755); setenv("USERPROFILE", "sv1130_tmp", 1);
    CHECK(std::string(SV_VERSION) == "1.16.0" && std::string(svset::PLUGIN_VERSION) == "1.16.0", "version 1.16.0, the settings table's too");
    for (const char* mk : { "CL", "6E" }) {
        const std::vector<Raw> R = load(mk[0] == 'C' ? "tests_sweepcob/sq2590_CL.txt" : "tests_sweepcob/sq2590_EU.txt"); if (R.size() < 3000) { CHECK(false, "candles " << mk); continue; }
        SessionVWAP x; mock::Host H; H.root = mk; mock::current = &H; x.setup();
        for (int spb : { 180, 60, 300, 3600 }) for (size_t n : { (size_t)51, (size_t)400, (size_t)1500 }) { H.spb = spb; H.pxBar = 0; put(H, R, n); x.fill(0); go(x, H); int w = 0, mag = 0, two = 0;
            for (const mock::Line& l : H.lines) { w += white(l); mag += ((unsigned long)l.c & 0xFFFFFFul) == ((unsigned long)C_VWAP & 0xFFFFFFul); two += l.w == 2 && white(l); }
            CHECK(w == 0 && two == 0 && names(H) == 0, mk << " " << spb << " s, " << n << " candles: no 50 VWAP"); if (spb == 180 && n > 51) CHECK(mag > 0, mk << ": the magenta session VWAP still drawn (" << mag << " segments)"); }
        std::FILE* f = std::fopen((std::string("sv_lines_") + mk + ".txt").c_str(), "w"); H.spb = 180; put(H, R, 1500); x.fill(0); go(x, H); if (f) { for (const mock::Line& l : H.lines) if (!white(l)) std::fprintf(f, "%06lX %d %d %.6f %d %.6f\n", (unsigned long)l.c & 0xFFFFFFul, l.w, l.b0, l.p0, l.b1, l.p1); for (const mock::Text& t : H.texts) std::fprintf(f, "T %s\n", t.s.c_str()); std::fclose(f); }
        const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 300; ++i) go(x, H); std::cerr << "  a whole draw " << std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 300 << " us\n";
        mock::current = &H; x.destroy(); }
    std::cerr << "SessionVWAP 1.16.0: " << passed << " passed, " << failed << " failed\n"; return failed ? 1 : 0;
}
