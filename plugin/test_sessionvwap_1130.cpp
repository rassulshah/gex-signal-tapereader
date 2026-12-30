// test_sessionvwap_1130.cpp - lsSessionVWAP 1.13.0 (Rassul 2026-12-29 17:30 CT "show the rolling 50 vwap", 18:44 "build"): the white VWAP of the last 50 candles on the
// 3-minute charts, "VWAP 50" right of the last candle; everything else as 1.12.0. Real CL and 6E candles (tests_sweepcob/sq2590_*.txt) on the mock SDK.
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
static double ref(const mock::Host& H, int i) { if (i < 49) return 0; double a = 0, b = 0; for (int k = i - 49; k <= i; ++k) { const double v = (double)H.i[(int)barVolume][(size_t)k]; a += ((double)H.f[(int)barHigh][(size_t)k] + H.f[(int)barLow][(size_t)k] + H.f[(int)barClose][(size_t)k]) / 3 * v; b += v; } return b > 0 ? a / b : 0; }
static bool white(const mock::Line& l) { return ((unsigned long)l.c & 0xFFFFFFul) == 0xFFFFFFul; }
static int names(const mock::Host& H) { int n = 0; for (const mock::Text& t : H.texts) n += t.s == "VWAP 50"; return n; }
static void go(SessionVWAP& x, mock::Host& H) { mock::current = &H; H.lines.clear(); H.texts.clear(); x.draw(); }
int main()
{
    setenv("TZ", "UTC", 1); tzset(); mkdir("sv1130_tmp", 0755); for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((std::string("sv1130_tmp") + d).c_str(), 0755); setenv("USERPROFILE", "sv1130_tmp", 1);
    CHECK(std::string(SV_VERSION) == "1.13.0" && std::string(svset::PLUGIN_VERSION) == "1.13.0", "version 1.13.0, the settings table's too");
    for (const char* mk : { "CL", "6E" }) {
        const std::vector<Raw> R = load(mk[0] == 'C' ? "tests_sweepcob/sq2590_CL.txt" : "tests_sweepcob/sq2590_EU.txt"); if (R.size() < 3000) { CHECK(false, "candles " << mk); continue; }
        SessionVWAP x; mock::Host H; H.root = mk; mock::current = &H; x.setup(); put(H, R, 1500); H.pxBar = 0; x.fill(0); go(x, H);
        int w = 0, bad = 0, pen = 0, mag = 0; double worst = 0;
        for (const mock::Line& l : H.lines) { if (!white(l)) { mag += ((unsigned long)l.c & 0xFFFFFFul) == ((unsigned long)C_VWAP & 0xFFFFFFul); continue; } ++w; pen += l.w == 2; const double e = std::max(std::fabs(l.p0 - ref(H, l.b0)), std::fabs(l.p1 - ref(H, l.b1))); worst = std::max(worst, e / ref(H, l.b1)); if (l.b1 != l.b0 + 1 || !(e <= 1e-6 * ref(H, l.b1))) ++bad; }
        CHECK(w >= 290 && bad == 0 && pen == w, mk << ": " << w << " white segments, every point = the VWAP of its last 50 candles (worst " << worst << "), 2 px, one unbroken line across the sessions");
        CHECK(mag > 0, mk << ": the magenta session VWAP still drawn"); CHECK(names(H) == 1, mk << ": its name once");
        // candle by candle: a closed candle's value never changes
        int moved = 0, steps = 0; std::map<int, float> was;
        for (size_t n = 1500; n < 1700; ++n) { put(H, R, n); x.fill((int)n - 2); go(x, H); ++steps; for (const mock::Line& l : H.lines) if (white(l)) { auto i = was.find(l.b1); if (l.b1 < (int)n - 1) { if (i != was.end() && std::fabs(i->second - l.p1) > 1e-6f * l.p1) ++moved; was[l.b1] = l.p1; } } }
        CHECK(moved == 0 && steps == 200, mk << ": a closed candle's value stays (200 candles)");
        // few candles, no volume, other bar sizes
        put(H, R, 49); x.fill(0); go(x, H); int w49 = 0; for (const mock::Line& l : H.lines) w49 += white(l); CHECK(w49 == 0 && names(H) == 0, mk << ": 49 candles: no line, no name");
        put(H, R, 51); x.fill(0); go(x, H); int w51 = 0; for (const mock::Line& l : H.lines) w51 += white(l); CHECK(w51 == 1, mk << ": 51 candles: the first segment");
        put(H, R, 400); for (size_t i = 0; i < 400; ++i) H.i[(int)barVolume][i] = 0; x.fill(0); go(x, H); int w0 = 0; for (const mock::Line& l : H.lines) w0 += white(l); CHECK(w0 == 0 && names(H) == 0, mk << ": no volume: nothing");
        put(H, R, 400); H.f[(int)barHigh][380] = std::numeric_limits<float>::quiet_NaN(); go(x, H); int nanl = 0, wn = 0; for (const mock::Line& l : H.lines) if (white(l)) { ++wn; if (!std::isfinite(l.p0) || !std::isfinite(l.p1)) ++nanl; } CHECK(nanl == 0 && wn > 200, mk << ": a broken candle is left out");
        for (int spb : { 60, 300, 3600, 14400 }) { H.spb = spb; put(H, R, 400); x.fill(0); go(x, H); int ws = 0; for (const mock::Line& l : H.lines) ws += white(l); CHECK(ws == 0 && names(H) == 0, mk << ": " << spb << " seconds: not drawn"); } H.spb = 180;
        mock::current = &H; x.destroy(); }
    {   // the name: 34 px right of the last candle, never under the strip, the calendar or the right-hand columns
        const std::vector<Raw> R = load("tests_sweepcob/sq2590_CL.txt"); SessionVWAP x; mock::Host H; H.root = "CL"; mock::current = &H; x.setup(); put(H, R, 1200);
        for (int a : { (int)barOpen, (int)barHigh, (int)barLow, (int)barClose }) for (float& f : H.f[a]) f = f + 5730.0f;   // the mock's price scale (5800 = y 300)
        H.pxBar = 5; H.bar0 = 1100; H.paneR = 1000; H.paneB = 700; x.fill(0); go(x, H); int lx = -1; mock::Text T; for (const mock::Text& t : H.texts) if (t.s == "VWAP 50") T = t; for (const mock::Line& l : H.lines) if (white(l)) lx = std::max(lx, l.h1);
        CHECK(names(H) == 1 && lx == 99 * 5 && T.l == lx + 34 && T.r < 1000, "the name starts 34 px right of the last candle (" << T.l - lx << ")");
        const std::string rk = bb::key("LRA_RSB_", H.root, 180, H.chart), ek = bb::key("LRA_ECR_", H.root, 180, H.chart); bb::Rect q; q.l = T.l - 50; q.r = T.l + 10; q.t = T.t - 5; q.b = T.b + 5;
        for (const std::string& k : { rk, ek }) { bb::bbSet(k, bb::encBanner(1, q)); go(x, H); CHECK(names(H) == 0, "under a box of the banner board: no name"); bb::bbSet(k, std::string()); go(x, H); CHECK(names(H) == 1, "the box gone: the name is back"); }
        q.t = T.b + 20; q.b = q.t + 40; bb::bbSet(rk, bb::encBanner(1, q)); go(x, H); CHECK(names(H) == 1, "a box above / below it: kept"); bb::bbSet(rk, std::string());
        H.paneR = T.r - 3; go(x, H); CHECK(names(H) == 0, "no room at the right edge: no name"); H.paneR = 1000;
        const long long ms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); (void)ms;
        const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 500; ++i) go(x, H); const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 500; std::cerr << "  a whole draw " << us << " us\n";
        mock::current = &H; x.destroy(); }
    std::cerr << "SessionVWAP 1.13.0: " << passed << " passed, " << failed << " failed\n"; return failed ? 1 : 0;
}
