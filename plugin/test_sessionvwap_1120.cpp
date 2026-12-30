// test_sessionvwap_1120.cpp -- lsSessionVWAP 1.12.0 (Rassul 2026-12-18 09:18 CT "update the lower band to be red and the upper vwap band to be green", 10:5x "Build it"; was 1113: 2 SD, grey): with the
// fixed style of 1.10.0 (no settings) the chart shows ONLY the session VWAP (magenta) and ONE GREEN band above and ONE RED below at 2 SD
// (VWAP +- 2 x (+1 SD - VWAP)), drawn from the same output arrays; nothing else. Harness = test_sessionvwap_187.cpp's helpers (mock SDK).
//   g++ -std=c++17 -Wall -Wextra -fsanitize=address,undefined -ISessionVWAP_test_support -I. test_sessionvwap_1120.cpp && ./a.out
#include "irtsdk.h"
#include <cmath>
#include <cstdlib>
#include <dirent.h>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>

namespace mock { Host* current = NULL; }
#include "SessionVWAP.cpp"

static int passed = 0, failed = 0;
#define CHECK(c, t) do { if (c) ++passed; else { ++failed; std::cerr << "FAIL: " << t << " (line " << __LINE__ << ")\n"; } } while (0)

static RTDATE at(int y, int mo, int d, int h, int mi) { struct tm t = {}; t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = d; t.tm_hour = h; t.tm_min = mi; return (RTDATE)timegm(&t); }
static void bars(mock::Host& H)
{
    std::vector<RTDATE> T;
    for (RTDATE t = at(2026, 10, 12, 8, 33); t <= at(2026, 10, 12, 15, 0); t += 180) T.push_back(t);
    for (RTDATE t = at(2026, 10, 12, 17, 3); t <= at(2026, 10, 13, 8, 30); t += 180) T.push_back(t);
    for (RTDATE t = at(2026, 10, 13, 8, 33); t <= at(2026, 10, 13, 10, 0); t += 180) T.push_back(t);
    const size_t n = T.size();
    for (int a = 0; a < 15; ++a) H.f[a].assign(n, 0.0f);
    for (int a = 0; a < 2; ++a) H.i[a].assign(n, 0UL);
    for (size_t i = 0; i < n; ++i) {
        float tp = 5800.0f + 12.0f * (float)std::sin((double)i / 9.0) + 0.05f * (float)i;
        if (T[i] >= at(2026, 10, 13, 8, 33)) { const int j = (int)((T[i] - at(2026, 10, 13, 8, 33)) / 180); tp = 5810.0f + (j < 12 ? 1.5f * (float)j : 18.0f - 2.5f * (float)(j - 12)); }
        H.i[(int)barDateTime][i] = T[i]; H.i[(int)barVolume][i] = 100 + (unsigned long)(i % 37) * 20;
        H.f[(int)barHigh][i] = tp + 1.5f; H.f[(int)barLow][i] = tp - 1.25f; H.f[(int)barClose][i] = tp + 0.25f; H.f[(int)barOpen][i] = tp;
    }
}
static int segments(mock::Host& H, int k)
{
    const int n = (int)H.f[(int)barClose].size(); int a = n > 300 ? n - 300 : 0, b = n - 1; if (a > 0) a--; int c = 0;
    for (int i = a + 1; i <= b; ++i) { const float y0 = H.f[k][(size_t)i - 1], y1 = H.f[k][(size_t)i]; if (y0 > 0 && y1 > 0) ++c; }
    return c;
}
typedef std::map<std::pair<unsigned long, int>, int> Drawn;
static Drawn redraw(SessionVWAP& x, mock::Host& H) { mock::current = &H; H.dialog = false; H.lines.clear(); x.draw();
    Drawn m; for (size_t i = 0; i < H.lines.size(); ++i) m[std::make_pair((unsigned long)H.lines[i].c, (int)H.lines[i].w)]++; return m; }
static int at2(const Drawn& m, unsigned long c, int w) { Drawn::const_iterator i = m.find(std::make_pair(c, w)); return i == m.end() ? 0 : i->second; }
int main()
{
    (void)&segments;
    CHECK(std::string(SV_VERSION) == "1.13.0" && std::string(svset::PLUGIN_VERSION) == "1.13.0" && SV_BAND15 && SV_BAND15_X == 2.0f, "1.12.0: the bands at 2 SD, the settings table version matches");
    CHECK((unsigned long)SV_BAND_UP == 0x0022C55Eul && (unsigned long)SV_BAND_DN == 0x00EF4444ul, "1.12.0: the upper band green, the lower red");
    SessionVWAP x; mock::Host H; H.root = "ES"; mock::current = &H;
    CHECK(x.setup() == RTX_OK, "setup");
    bars(H); x.fill(0);
    redraw(x, H);
    // every drawn segment: the magenta VWAP, or a band at VWAP +- 2 x (+1 SD - VWAP) of the same bars; nothing else
    const int n = (int)H.f[(int)barClose].size(); int vw = 0, up = 0, dn = 0, other = 0, bad = 0;
    std::map<unsigned long, int> cols;
    for (const mock::Line& L : H.lines) {
        if (((unsigned long)L.c & 0xFFFFFFul) == 0xFFFFFFul) continue;   // (1.13.0) the rolling 50 VWAP: test_sessionvwap_1130.cpp
        ++cols[(unsigned long)L.c];
        if (L.b0 < 0 || L.b1 >= n || L.b0 >= L.b1) { ++other; continue; }
        bool hit = false;
        for (int pr = 0; pr < 2 && !hit; ++pr) {   // RTH (outputs 0 / 1) and overnight (5 / 6)
            const int kv = pr ? 5 : 0, k1 = pr ? 6 : 1;
            const float w0 = H.f[kv][(size_t)L.b0], w1 = H.f[kv][(size_t)L.b1], s0 = H.f[k1][(size_t)L.b0], s1 = H.f[k1][(size_t)L.b1];
            if (!(w0 > 0 && w1 > 0)) continue;
            if (std::fabs(L.p0 - w0) < 1e-3f && std::fabs(L.p1 - w1) < 1e-3f) { ++vw; hit = true; break; }
            for (int sd = -1; sd <= 1 && !hit; sd += 2) {
                const float y0 = w0 + (float)sd * 2.0f * (s0 - w0), y1 = w1 + (float)sd * 2.0f * (s1 - w1);
                if (std::fabs(L.p0 - y0) < 1e-3f && std::fabs(L.p1 - y1) < 1e-3f) { (sd > 0 ? up : dn)++; hit = true;
                    if ((unsigned long)L.c != (unsigned long)(sd > 0 ? SV_BAND_UP : SV_BAND_DN) || L.w != 1) ++bad; } } }
        if (!hit) ++other; }
    std::cerr << "  segments: vwap " << vw << ", +2 SD " << up << ", -2 SD " << dn << ", other " << other << ", colours " << cols.size() << "\n";
    CHECK(vw > 0, "the session VWAP is drawn");
    CHECK(up > 0 && up == dn, "one band above and one below, same length (" << up << " / " << dn << ")");
    CHECK(bad == 0, "1.12.0: the band above VWAP green, the band below red, 1 px");
    CHECK(cols.size() == 3, "three colours: the magenta VWAP, the green band, the red band (" << cols.size() << ")");
    CHECK(other == 0, "nothing but the VWAP and its two 2 SD bands (" << other << ")");
    mock::current = &H; x.destroy();   // as IRT does when the chart closes (frees the per-chart state)
    std::cerr << "SessionVWAP 1.12.0: " << passed << " passed, " << failed << " failed\n";
    return failed ? 1 : 0;
}
