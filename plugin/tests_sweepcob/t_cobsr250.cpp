// t_cobsr250.cpp - Price Wave 2.5.0 / BarStopRun 1.5.0 (Rassul 2026-12-17 15:13 CT "make sure you look for the stoprun no matter the level around the
// origin of the cobs", 15:32 "Yes"; cob-origin-sr-mockup.html): a stop run at every Cob origin, whatever level it swept
#include "../SweepCobLogic.h"
#include "../BarStopRun.h"
#include <cstdio>
#include <fstream>
#include <string>
static int passes = 0, fails = 0;
#define CHECK(c, msg) do { if (c) ++passes; else { ++fails; std::printf("FAIL %s (line %d)\n", msg, __LINE__); } } while (0)
static long long T(int d, int h, int m) { return 1797465600LL + (long long)(d - 17) * 86400 + h * 3600 + m * 60; }
static std::string str(const std::vector<spm::Mark>& Q) { std::string g; for (const spm::Mark& m : Q) { long long s2 = m.t % 86400; char b[64];
    std::snprintf(b, sizeof b, "%s%s@%lld:%02lld ", m.c ? "c" : (m.self ? "SRc" : "SR"), m.c ? "" : ("[" + m.lvl + "]").c_str(), s2 / 3600, s2 % 3600 / 60); g += b; } return g; }
int main() {
    CHECK(std::string(bsr::VERSION) == "1.5.0" && std::string(swc::VERSION) == "2.13.1", "BarStopRun 1.5.0, Price Wave 2.5.0");
    // a quiet tape, a Cob up from 9:30 that swept S1 99.2 (not a session / RTH extreme rule: cobRuns does not ask)
    std::vector<bsr::Bar> B; for (int k = 0; k < 400; ++k) { bsr::Bar b; b.t = T(17, 0, 0) - 7 * 3600 + 180 * (k + 1); b.o = b.c = 100.0; b.h = 100.5; b.l = 99.5; b.v = 100; B.push_back(b); }
    auto idx = [&](int hh, int mm) { for (int i = 0; i < (int)B.size(); ++i) if (B[(size_t)i].t == T(17, hh, mm)) return i; return -1; };
    B[(size_t)idx(8, 0)].v = 5000;   // a bigger candle 30 back: BV / BVMax at 9:30 stay under 50 / 99 (only VolTH can pass)
    const int o = idx(9, 30); B[(size_t)o].o = 99.6; B[(size_t)o].l = 99.0; B[(size_t)o].c = 99.8; B[(size_t)o].v = 250;   // green, VolTH 2.5x, past 99.2, closed back over it
    bsr::CobO c; c.t = T(17, 9, 30); c.side = -1; c.px = 99.2; c.name = "S1";
    std::vector<bsr::Why> W;
    CHECK(str(bsr::cobRuns(B, { c }, 0.01, {}, &W)) == "SRc[S1]@9:30 ", "the origin candle with the volume, green, back over S1: SRc S1");
    { spm::Mark m; m.t = T(17, 9, 27); m.side = -1; m.lvl = "LonLO"; m.sr = m.t; CHECK(bsr::cobRuns(B, { c }, 0.01, { m }).empty(), "an SR of its side already within 2 candles: left alone"); }
    { spm::Mark m; m.t = T(17, 9, 30); m.side = 1; m.lvl = "PDH"; m.sr = m.t; CHECK(!bsr::cobRuns(B, { c }, 0.01, { m }).empty(), "an SR of the other side does not count"); }
    { std::vector<bsr::Bar> B2 = B; B2[(size_t)o].v = 150; W.clear(); CHECK(bsr::cobRuns(B2, { c }, 0.01, {}, &W).empty() && !W.empty() && W.back().why.find("no volume") != std::string::npos, "no volume: none (why: no volume)"); }
    { std::vector<bsr::Bar> B2 = B; B2[(size_t)o].c = 99.1; B2[(size_t)o].o = 99.05; for (int d = 1; d <= 2; ++d) { B2[(size_t)o + d].o = 99.1; B2[(size_t)o + d].c = 99.15; B2[(size_t)o + d].l = 99.0; }
      W.clear(); CHECK(bsr::cobRuns(B2, { c }, 0.01, {}, &W).empty() && !W.empty() && W.back().why.find("no close back") != std::string::npos, "green but no close back over S1: none"); }
    { std::vector<bsr::Bar> B2 = B; B2[(size_t)o].l = 99.25; CHECK(bsr::cobRuns(B2, { c }, 0.01, {}).empty(), "the origin did not trade past the level: none"); }
    {   // the spike: a red volume candle before the origin that stopped short of S1; the origin ran it on small volume and closed back
        std::vector<bsr::Bar> B2 = B; B2[(size_t)o].v = 100; B2[(size_t)o - 1].o = 99.9; B2[(size_t)o - 1].c = 99.3; B2[(size_t)o - 1].l = 99.25; B2[(size_t)o - 1].v = 300;
        CHECK(str(bsr::cobRuns(B2, { c }, 0.01, {})) == "SR[S1]@9:27 c@9:30 ", "a spike SR candle at 9:27, c on the origin"); }
    {   // a Cob from a high (side +1), mirror
        std::vector<bsr::Bar> B2 = B; B2[(size_t)o].o = 100.4; B2[(size_t)o].h = 101.0; B2[(size_t)o].l = 100.0; B2[(size_t)o].c = 100.2; B2[(size_t)o].v = 250;
        bsr::CobO h = c; h.side = 1; h.px = 100.8; h.name = "R1"; CHECK(str(bsr::cobRuns(B2, { h }, 0.01, {})) == "SRc[R1]@9:30 ", "a high origin: SRc R1"); }
    // the engine: GC Dec 17 (fixture), the 9:21 Cob up from 9:03 swept LonLO; nearestSwept names it, and the level run SR LonLO 9:03 already
    // there means no second badge
    {   std::vector<swc::Bar> G; { std::ifstream in("gc3m_1217.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) G.push_back(b); }
        swc::Engine E; E.setMarket("GC", 0.1, 180); for (const swc::Bar& b : G) E.addBar(b);
        int nc = 0; std::string nm; double px = 0; long long ot = 0; int side = 0;
        for (const swc::Wave& w : E.W) if (w.cob && w.s >= 0 && w.e >= 0 && E.B[(size_t)w.e].t == T(17, 9, 21)) { ++nc; const auto ns = E.nearestSwept(w); nm = ns.first; px = ns.second; ot = E.B[(size_t)w.s].t; side = -w.dir; }
        std::printf("  GC Cob origin %lld:%02lld: %s %.1f\n", ot % 86400 / 3600, ot % 3600 / 60, nm.c_str(), px);
        CHECK(G.size() == 2000 && nc == 1 && ot == T(17, 9, 9) && nm == "LonLO" && std::fabs(px - 3689.4) < 0.05, "GC Dec 17: the 9:21 Cob's origin 9:09 swept LonLO 3689.4 (nearestSwept)");
        std::vector<bsr::Bar> GB; for (const swc::Bar& b : G) { bsr::Bar x; x.t = b.t; x.o = b.o; x.h = b.h; x.l = b.l; x.c = b.c; x.v = b.v; GB.push_back(x); }
        bsr::CobO g; g.t = ot; g.side = side; g.px = px; g.name = nm;
        const std::string g1 = str(bsr::cobRuns(GB, { g }, 0.1, {})); std::printf("  GC alone: %s\n", g1.c_str());
        CHECK(g1 == "SR[LonLO]@9:03 c@9:09 ", "alone, the check finds SR LonLO 9:03 + c 9:09 (the same as the level run)");
        spm::Mark have; have.t = T(17, 9, 3); have.side = -1; have.lvl = "LonLO"; have.sr = have.t;
        CHECK(bsr::cobRuns(GB, { g }, 0.1, { have }).empty(), "with the level run's SR LonLO 9:03: no second badge"); }
    std::printf("%s %d pass, %d fail\n", fails ? "FAILED" : "ALL PASS", passes, fails);
    return fails ? 1 : 0;
}
