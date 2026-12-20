// t_cobsr260.cpp - Price Wave 2.6.0 (Rassul 2026-12-17 16:44 CT "its a sequence - stop run on the down wave, followed by a cob on the upwave",
// 16:48 "a stop run is required for a cob .. make the update"): a Cob needs a stop run on the wave before it (Engine::srBefore)
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <string>
static int passes = 0, fails = 0;
#define CHECK(c, msg) do { if (c) ++passes; else { ++fails; std::printf("FAIL %s (line %d)\n", msg, __LINE__); } } while (0)
static long long T(int d, int h, int m) { return 1797465600LL + (long long)(d - 17) * 86400 + h * 3600 + m * 60; }
static std::vector<swc::Bar> load(const char* f) { std::vector<swc::Bar> G; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) G.push_back(b); return G; }
static std::string cobsToday(const std::vector<swc::Bar>& G, const char* mkt, double tick, bool sr, long long* noSr = nullptr) {
    swc::Engine E; E.cobHH = false; /* (2.13.1) the SR rule on the 2.13.0 Cob set */ E.srRule = sr; E.setMarket(mkt, tick, 180); for (const swc::Bar& b : G) E.addBar(b);
    std::string g; for (const swc::Wave& w : E.W) if (w.cob && w.e >= 0 && E.B[(size_t)w.e].t > T(17, 0, 0) - 7 * 3600) { long long s = E.B[(size_t)w.e].t % 86400; char b[64];
        std::snprintf(b, sizeof b, "%s@%lld:%02lld ", w.lv.c_str(), s / 3600, s % 3600 / 60); g += b; }
    if (noSr) *noSr = E.noSr_;
    return g; }
int main() {
    CHECK(std::string(swc::VERSION) == "2.13.4", "Price Wave 2.9.0");
    {   swc::Engine E; CHECK(!E.srRule, "(2.12.6, Rassul 2026-12-19 10:1x \"30/60 close only\") the stop-run rule is OFF by default; the checks below turn it on"); }
    // GC Dec 17: SR LonLO 9:03 on the down wave, then the 9:21 Cob up (won, 1.33 at 11:03)
    const std::vector<swc::Bar> G = load("gc3m_1217.txt");
    const std::string g1 = cobsToday(G, "GC", 0.1, true), g0 = cobsToday(G, "GC", 0.1, false);
    std::printf("  GC today: rule on %s| off %s\n", g1.c_str(), g0.c_str());
    CHECK(g1.find("LonLO@9:21 ") != std::string::npos, "GC: the 9:21 Cob (SR LonLO 9:03 on the wave before) stays");
    {   // the same day with the 9:00 - 9:12 candles at an ordinary volume: no stop run on the wave before -> no Cob
        std::vector<swc::Bar> Q = G; for (swc::Bar& b : Q) if (b.t >= T(17, 9, 0) && b.t <= T(17, 9, 12)) b.v = 300;
        long long ns = 0; const std::string q1 = cobsToday(Q, "GC", 0.1, true, &ns), q0 = cobsToday(Q, "GC", 0.1, false);
        std::printf("  GC quiet sweep: rule on %s| off %s| turned away %lld\n", q1.c_str(), q0.c_str(), ns);
        CHECK(q0.find("LonLO@9:21 ") != std::string::npos && q1.find("LonLO@9:21 ") == std::string::npos && ns >= 1, "a quiet sweep (no SR): no Cob with the rule, a Cob without it"); }
    {   // (16:56 "the cob should close above the stoprun high volume bar, trapping the high volume") the 9:03 SR candle's high lifted to 3700:
        // no candle of the Cob wave (9:09 - 9:21, high 3696.2) closes over it -> not trapped -> no Cob
        std::vector<swc::Bar> Q = G; for (swc::Bar& b : Q) if (b.t == T(17, 9, 3)) b.h = 3700.0;
        const std::string q1 = cobsToday(Q, "GC", 0.1, true), q0 = cobsToday(Q, "GC", 0.1, false);
        std::printf("  GC untrapped: rule on %s| off %s\n", q1.c_str(), q0.c_str());
        CHECK(q0.find("LonLO@9:21 ") != std::string::npos && q1.find("LonLO@9:21 ") == std::string::npos, "the Cob wave never closed over the SR candle's high: no Cob"); }
    // 6E Dec 17: SR PHL 8:48 on the down wave, then the 9:15 Cob up (won, 1.33 at 10:21)
    const std::vector<swc::Bar> U = load("eu3m_1217.txt");
    const std::string u1 = cobsToday(U, "EU", 0.00005, true);
    std::printf("  6E today: %s\n", u1.c_str());
    CHECK(u1.find("PHL@9:15 ") != std::string::npos, "6E: the 9:15 Cob (SR PHL 8:48 on the wave before) stays");
    {   swc::Engine H; H.srRule = true; H.htfMode = true; H.setMarket("GC", 0.1, 10800); CHECK(H.htf() && H.srBefore(swc::Wave(), ""), "a 3-hour chart: the rule does not apply"); }
    {   // (2.6.3, Rassul 2026-12-17 18:07-18:08 CT "high volume at the origin or 2 bars before it that gets trapped", "we cap it to upto 2 bars prior",
        // 20:38 "SR cap - upto 2 bars") the SR candle = the origin or one of the 2 candles before it
        auto origins = [](const char* f, const char* mkt, double tick, long long from) { const std::vector<swc::Bar> Q = load(f); swc::Engine E; E.cobHH = false; /* (2.13.1) the SR rule on the 2.13.0 Cob set */ E.srRule = true; E.setMarket(mkt, tick, 180);
            for (const swc::Bar& b : Q) E.addBar(b);
            std::string g; for (const swc::Wave& w : E.W) if (w.cob && w.s >= 0 && E.B[(size_t)w.s].t >= from) { long long s = E.B[(size_t)w.s].t % 86400; char b[64];
                std::snprintf(b, sizeof b, "%s@%lld:%02lld ", w.lv.c_str(), s / 3600, s % 3600 / 60); g += b; }
            return g; };
        const std::string e2 = origins("es3m_1202.txt", "ES", 0.25, T(2, 0, 0) - 7 * 3600), u7 = origins("eu3m_1207.txt", "EU", 0.00005, T(7, 0, 0) - 7 * 3600);
        std::printf("  cap: ES Dec 2 %s| 6E Dec 7 %s\n", e2.c_str(), u7.c_str());
        CHECK(e2.find("PHL@8:42 ") != std::string::npos, "ES Dec 2: SR PHL 8:36 = 2 candles before the 8:42 origin (the down wave's own start candle): a Cob now");
        CHECK(u7.find("@9:08 ") == std::string::npos, "6E Dec 7: SR LOD 8:53 = 5 candles before the 9:08 origin: no Cob (was one before 2.6.3)"); }
    std::printf("%s %d pass, %d fail\n", fails ? "FAILED" : "ALL PASS", passes, fails);
    return fails ? 1 : 0;
}
