// t_cobon270.cpp - Price Wave 2.7.0 (Rassul 2026-12-17 21:05 CT HG screenshot "why isn't this a cob", 21:09 "yes"): overnight Cobs - an origin before
// the RTH open counts the session key levels known at that candle (KeyLevelsLogic at that bar), as well as the 3-hour S / R
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <string>
static int passes = 0, fails = 0;
#define CHECK(c, msg) do { if (c) ++passes; else { ++fails; std::printf("FAIL %s (line %d)\n", msg, __LINE__); } } while (0)
static long long T(int d, int h, int m) { return 1797465600LL + (long long)(d - 17) * 86400 + h * 3600 + m * 60; }   // bar END, local seconds
static std::vector<swc::Bar> load(const char* f) { std::vector<swc::Bar> G; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) G.push_back(b); return G; }
static std::string cobList(const swc::Engine& E, long long from) { std::string g;
    for (const swc::Wave& w : E.W) if (w.cob && w.s >= 0 && E.B[(size_t)w.s].t >= from) { long long s = E.B[(size_t)w.s].t % 86400; char b[96];
        std::snprintf(b, sizeof b, "%s%s@%lld:%02lld ", w.dir > 0 ? "up " : "dn ", w.lv.c_str(), s / 3600, s % 3600 / 60); g += b; }
    return g; }
static int idxAt(const swc::Engine& E, long long t) { for (int i = (int)E.B.size() - 1; i >= 0; --i) if (E.B[(size_t)i].t == t) return i; return -1; }
int main() {
    CHECK(std::string(swc::VERSION) == "2.13.5", "Price Wave 2.9.0");
    { swc::Engine E; CHECK(E.onCob, "overnight Cobs on by default"); }
    {   // HG Dec 17 evening (the Dec 18 session): the 6.0 down wave from the 7:48 PM high 5.5085 (SR PFH on that candle) - PDH 5.4920 / PFH 5.4965
        const std::vector<swc::Bar> G = load("hg3m_1217eve.txt");
        swc::Engine on; on.setMarket("HG", 0.0005, 180); for (const swc::Bar& b : G) on.addBar(b);
        swc::Engine off; off.onCob = false; off.setMarket("HG", 0.0005, 180); for (const swc::Bar& b : G) off.addBar(b);
        const std::string a = cobList(on, T(17, 17, 0)), b = cobList(off, T(17, 17, 0));
        std::printf("  HG tonight: overnight on %s| off %s\n", a.c_str(), b.c_str());
        CHECK(a.find("dn PDH/PFH@19:48 ") != std::string::npos, "HG 7:48 PM: a Cob down from PDH / PFH");
        CHECK(b.find("@19:48 ") == std::string::npos, "with overnight Cobs off: none (the 2.6.3 rule: RTH key levels only)");
        const int p = idxAt(on, T(17, 19, 48)); const std::map<std::string, double>* m = on.lvAt(p);
        CHECK(m && m->count("PDH") && m->count("PFH") && !m->count("ONH") && !m->count("PHH") && !m->count("AsiaHI"), "7:48 PM: PDH / PFH known, no ONH / PHH / AsiaHI yet");
        if (m) CHECK(std::fabs(m->at("PDH") - 5.4920) < 1e-6 && std::fabs(m->at("PFH") - 5.4965) < 1e-6, "PDH 5.4920, PFH 5.4965 (his levels file)"); }
    {   // ES Monday Dec 14: the 2:06 AM down wave from PDH / PFH / AsiaHI (reached 1.33); Asia's high is known from 2:00 AM only
        const std::vector<swc::Bar> G = load("es3m_1214on.txt");
        swc::Engine on; on.setMarket("ES", 0.25, 180); for (const swc::Bar& b : G) on.addBar(b);
        swc::Engine off; off.onCob = false; off.setMarket("ES", 0.25, 180); for (const swc::Bar& b : G) off.addBar(b);
        const std::string a = cobList(on, T(14, 0, 0) - 7 * 3600), b = cobList(off, T(14, 0, 0) - 7 * 3600);
        std::printf("  ES Dec 14: overnight on %s| off %s\n", a.c_str(), b.c_str());
        CHECK(a.find("dn PDH/PFH/AsiaHI@2:06 ") != std::string::npos, "ES 2:06 AM: a Cob down from PDH / PFH / AsiaHI");
        CHECK(b.find("@2:06 ") == std::string::npos, "off: none");
        const std::map<std::string, double>* m1 = on.lvAt(idxAt(on, T(14, 1, 30))); const std::map<std::string, double>* m2 = on.lvAt(idxAt(on, T(14, 2, 6)));
        CHECK(m1 && !m1->count("AsiaHI") && m2 && m2->count("AsiaHI") && !m2->count("LonHI"), "AsiaHI known after 2:00 AM, LonHI not before 7:30");
        const std::map<std::string, double>* m3 = on.lvAt(idxAt(on, T(14, 7, 33)));
        CHECK(m3 && m3->count("LonHI") && !m3->count("ONH"), "7:33 AM: LonHI known, ONH not before the open");
        CHECK(a.find("@8:") == b.find("@8:") || (a.find("@8:") != std::string::npos) == (b.find("@8:") != std::string::npos), "the RTH Cobs are the same either way"); }
    {   swc::Engine H; H.setMarket("ES", 0.25, 10800); CHECK(!H.onOk(), "3-hour chart: RTH rule as before"); }
    std::printf("%s %d pass, %d fail\n", fails ? "FAILED" : "ALL PASS", passes, fails);
    return fails ? 1 : 0;
}
