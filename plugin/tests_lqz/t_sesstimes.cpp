// SessTimes.h 1.0.0. Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_sesstimes.cpp
#include "SessTimes.h"
#include <cstdio>
static int ok = 0, bad = 0; static void ck(bool c, const std::string& w) { if (c) ++ok; else { ++bad; std::printf("FAIL %s\n", w.c_str()); } }
static std::vector<klv::Bar> bars(long d0, int days, int perMin, int endMin, double (*hi)(int), double (*lo)(int)) {   // sessions 17:00 -> 16:00 from day d0-1; endMin: the last bar's end, minutes after the last session's 17:00
    std::vector<klv::Bar> B; for (int k = 0; k < days; ++k) for (int m = perMin; m <= 23 * 60; m += perMin) { if (k == days - 1 && m > endMin) break; const int e = 17 * 60 + m; klv::Bar b; b.days = d0 + k - 1 + e / 1440; b.endSec = (e % 1440) * 60; b.h = (float)hi(m); b.l = (float)lo(m); b.c = (b.h + b.l) / 2; b.o = b.c; b.v = 1; B.push_back(b); } return B; }
static std::string get(const std::vector<klv::Merged>& K, const std::string& n) { for (const klv::Merged& m : K) if (("/" + m.name + "/").find("/" + n + "/") != std::string::npos) { char s[32]; std::snprintf(s, sizeof s, "%.2f", m.price); return s; } return "-"; }
// minute m after 17:00: 17:21 the evening's high, 23:00 a lower one, 1:00 the low; London: 5:00 low, 7:42 a lower low, 7:51 the high; 8:12 past the open far out
static double H(int m) { return m == 21 ? 82.00 : m == 360 ? 81.50 : m == 891 ? 81.80 : m == 912 ? 83 : 81.0; }
static double L(int m) { return m == 480 ? 80.10 : m == 720 ? 80.30 : m == 882 ? 80.05 : m == 912 ? 79 : 80.9; }
int main() {
    const long d0 = svl::daysFromCivil(2026, 12, 23);
    auto run = [&](int endMin, int days = 3) { const std::vector<klv::Bar> B = bars(d0, days, 3, endMin, H, L); const std::vector<klv::Merged> K = klv::merge(klv::compute(B, 180, 480, 810, 0.01), 0.01, 0); return std::make_pair(K, stm::apply(K, B, 180, 480, 810, 0.01)); };
    auto a = run(960);   // 9:00 AM
    ck(get(a.first, "AsiaHI") == "81.50" && get(a.first, "LonLO") == "80.30" && get(a.first, "LonHI") == "81.00", "the old times: 6 PM and 7:30");
    ck(get(a.second, "AsiaHI") == "82.00" && get(a.second, "AsiaLO") == "80.10" && get(a.second, "LonHI") == "81.80" && get(a.second, "LonLO") == "80.05", "the session chart's: " + get(a.second, "AsiaHI") + " " + get(a.second, "LonHI") + " " + get(a.second, "LonLO"));
    for (const char* n : { "PDH", "PDL", "PFH", "PFL", "ONH", "ONL", "PHH", "PHL", "Open" }) ck(get(a.first, n) == get(a.second, n) && get(a.first, n) != "-", std::string("the others stay: ") + n);
    int n = 0; for (const klv::Merged& m : a.second) for (size_t p = 0; (p = m.name.find("LonLO", p)) != std::string::npos; ++p) ++n;
    ck(n == 1, "one of each");
    for (const klv::Merged& m : a.second) for (const klv::Merged& q : a.second) ck(&m == &q || std::llround(m.price * 100) != std::llround(q.price * 100), "one line a price");
    a = run(539); ck(get(a.second, "AsiaHI") == "-" && get(a.first, "AsiaHI") == "-", "1:59: Asia is on");   // 1:57
    a = run(543); ck(get(a.second, "AsiaHI") == "82.00" && get(a.second, "LonHI") == "-", "2:03: Asia is over");
    a = run(885); ck(get(a.first, "LonLO") == "80.30" && get(a.second, "LonLO") == "-", "7:45: London is still on (session chart), over in the old times");
    a = run(903); ck(get(a.second, "LonLO") == "80.05" && get(a.second, "LonHI") == "81.80", "8:03: over");
    a = run(1380); ck(get(a.second, "LonLO") == "80.05" && get(a.second, "AsiaHI") == "82.00", "after the close: still today's");
    a = run(30); ck(get(a.second, "LonLO") == "-" && get(a.second, "AsiaHI") == "-", "a new evening: none yet");
    a = run(960, 1); ck(get(a.second, "AsiaHI") == "82.00" && get(a.second, "LonLO") == "80.05", "a chart that begins with this session");
    { std::vector<klv::Bar> B = bars(d0, 1, 3, 960, H, L); B.erase(B.begin(), B.begin() + 60); const std::vector<klv::Merged> K = klv::merge(klv::compute(B, 180, 480, 810, 0.01), 0.01, 0), R = stm::apply(K, B, 180, 480, 810, 0.01); ck(get(R, "AsiaHI") == "-" && get(R, "LonLO") == "80.05", "loaded from 8 PM: no Asia, London is whole"); }
    { std::vector<klv::Bar> B = bars(d0, 1, 3, 960, H, L); B.erase(B.begin(), B.begin() + 200); const std::vector<klv::Merged> K = klv::merge(klv::compute(B, 180, 480, 810, 0.01), 0.01, 0), R = stm::apply(K, B, 180, 480, 810, 0.01); ck(get(R, "LonLO") == "-", "loaded from 3 AM: no London"); }
    ck(stm::apply({}, bars(d0, 1, 3, 960, H, L), 180, 480, 810, 0.01).empty() && stm::apply(a.first, {}, 180, 480, 810, 0.01).size() == a.first.size(), "nothing in, nothing out");
    // copper 7:10, gold / 6E 7:20 on 3-minute candles: the one the open falls into is the day's (the session chart sorts by the candle's end); against a count of its own
    for (int open : { 430, 440, 480, 510 }) for (int per : { 1, 3, 5 }) { unsigned r = 5; int n = 0, off = 0;
        for (int z = 0; z < 40; ++z) { std::vector<klv::Bar> B; double p = 80; for (int m = per; m <= 960; m += per) { const int e = 17 * 60 + m, em = e % 1440; r = r * 1103515245u + 12345u; const double v = std::abs(em - open) < 9 && e > 1440 ? 5 : 1; const double q = p + v * (((int)((r >> 16) % 21)) - 10) * 0.01; klv::Bar b; b.days = d0 - 1 + e / 1440; b.endSec = em * 60; b.h = (float)(std::max(p, q) + 0.01); b.l = (float)(std::min(p, q) - 0.01); b.o = (float)p; b.c = (float)q; b.v = 1; p = q; B.push_back(b); }
            double hh = -1, ll = 1e9, ah = -1, al = 1e9; for (const klv::Bar& b : B) { const int em = b.endSec / 60; if (em >= 17 * 60 || em <= 120) { ah = std::max(ah, (double)b.h); al = std::min(al, (double)b.l); } else if (em <= open) { hh = std::max(hh, (double)b.h); ll = std::min(ll, (double)b.l); } }
            const std::vector<klv::Merged> K = klv::merge(klv::compute(B, per * 60, open, open + 300, 0.01), 0.01, 0), R = stm::apply(K, B, per * 60, open, open + 300, 0.01); const auto f2 = [](double x) { char c[32]; std::snprintf(c, sizeof c, "%.2f", x); return std::string(c); };
            ++n; if (get(R, "LonHI") != f2(hh) || get(R, "LonLO") != f2(ll) || get(R, "AsiaHI") != f2(ah) || get(R, "AsiaLO") != f2(al)) ++off; }
        ck(off == 0 && n == 40, "open " + std::to_string(open) + ", " + std::to_string(per) + " min: " + std::to_string(off) + " of 40 differ"); }
    { const std::vector<klv::Merged> R = stm::apply({ { "CWH", 81.5, false }, { "AsiaHI", 81.2, false }, { "PDH", 90, false } }, bars(d0, 3, 3, 960, [](int m) { return m == 21 ? 81.5 : 81.0; }, [](int) { return 80.0; }), 180, 480, 810, 0.01); bool f = false; for (const klv::Merged& m : R) f |= m.name == "AsiaHI/CWH"; ck(f, "one price: AsiaHI/CWH, as the shared levels name it"); }
    std::printf("t_sesstimes: %d passed, %d failed\n", ok, bad); return bad ? 1 : 0; }
