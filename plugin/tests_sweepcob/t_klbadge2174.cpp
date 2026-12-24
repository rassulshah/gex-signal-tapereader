// 2.17.4 (Rassul 2026-12-24 08:28 CT "dont put the price in the badge"): the key-level badges of the 3-hour chart are the names alone
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
int main() {
    int bad = 0, seen = 0; const double tick = 0.00005; swc::Engine E; E.mkt = "EU"; E.perSec = 10800; E.openMin = 440;
    const long long d0 = 20000LL * 86400; double px = 1.0700;
    for (int i = 0; i < 24; ++i) { swc::Bar b; b.t = d0 + 10800LL * (i + 1); b.o = px; px += i % 3 == 1 ? -0.0004 : 0.0006; b.c = px; b.h = std::max(b.o, b.c) + 0.0003; b.l = std::min(b.o, b.c) - 0.0003; b.v = 100; E.B.push_back(b); decltype(E.cls)::value_type c; c.sess = 7; E.cls.push_back(c); }
    const double hi = E.B.back().h;
    for (const char* nm : { "ONH", "LonHI", "AsiaHI", "PDH", "PWH" }) E.L[7][nm] = hi - 0.0001 - 0.00002 * (double)seen;
    swc::View v; v.htf = true; v.first = 0; v.last = 23; v.l = 0; v.r = 600; v.t = 0; v.b = 400; v.lastX = 480; v.bw = 10; v.textH = 14;
    v.X = [](int i) { return 20.0 * i; }; v.Y = [&](double p) { return 200.0 - (p - hi) * 20000.0; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; };
    for (const swc::Prim& p : swc::keyLevelLayout(E, v, tick)) if (p.k == 1) { ++seen; const bool ok = p.s.find('.') == std::string::npos && p.s.find(' ') == std::string::npos && p.s.find_first_of("0123456789") == std::string::npos && !p.s.empty(); bad += !ok; std::printf("%s \"%s\"\n", ok ? "PASS" : "FAIL", p.s.c_str()); }
    std::printf("t_klbadge2174: %d badges, %d fail\n", seen, bad); return bad || !seen;
}
