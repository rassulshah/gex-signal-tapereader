// t_opf.cpp - OptProfileLogic.h 1.2.0 tests (real GC dealer file 2026-12-09 + synthetic cases)
#include "../OptProfileLogic.h"
#include <cassert>
#include <fstream>
#include <iostream>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::cerr << "FAIL line " << __LINE__ << ": " #c "\n"; ++fails; } } while (0)
static ovl::Hist load(const char* p) { ovl::Hist H; std::ifstream f(p); std::string ln; while (std::getline(f, ln)) { if (!ln.empty() && ln.back() == '\r') ln.pop_back(); ovl::parseLine(H, ln); } return H; }
int main() {
    // 1. synthetic: 5 strikes, rows 30+ min apart
    ovl::Hist H;
    CHECK(ovl::parseLine(H, "OVK|100,105,110,115,120"));
    CHECK(ovl::parseLine(H, "OVH|36000|2026-12-09|10,10,10,10,10"));
    CHECK(ovl::parseLine(H, "OVP|36000|2026-12-09|5,5,5,5,5"));
    CHECK(ovl::parseLine(H, "OVH|37800|2026-12-09|20,50,12,90,11"));
    CHECK(ovl::parseLine(H, "OVP|37800|2026-12-09|10,45,6,5,5"));
    opf::Ctx c; c.dir = 1; c.org = 101; c.ext = 119;   // Rly up 101 -> 119: 38.2% = 112.1 -> edge 115
    opf::Out o = opf::build(H, 0, 112, 20, c);
    CHECK(o.ok && o.hasAdd);
    CHECK(o.rows[(size_t)o.up].k == 115);   // biggest above 112
    CHECK(o.rows[(size_t)o.dn].k == 105);   // biggest below
    CHECK(o.rows[1].add == 40 && o.rows[3].add == 80);
    // median tot of {20,50,12,90,11} = 20 -> 105 is 2.5x: the first 2.0x+ from the origin 101 inside [98.5, 115] = 105
    CHECK(o.rows[(size_t)o.poc].k == 105);
    CHECK(opf::stateOf(o, o.up) == 2);       // 80 / median(10,40,2,80,1)=10 -> 8x Building
    CHECK(opf::goodRes(o));                   // 115: puts 5 of 90 = calls 94%, Building -> good resistance
    // 2. offset: every chart price moves, strikes do not
    opf::Out o2 = opf::build(H, 69.25, 112 + 69.25, 20, opf::Ctx());
    CHECK(o2.rows[0].px == 169.25 && o2.rows[0].k == 100 && o2.poc < 0);
    // 3. no 30m row (only one row) -> hasAdd false, states unknown
    ovl::Hist H1; ovl::parseLine(H1, "OVK|100,105"); ovl::parseLine(H1, "OVH|36000|2026-12-09|1,2");
    opf::Out o3 = opf::build(H1, 0, 102, 10, opf::Ctx()); CHECK(o3.ok && !o3.hasAdd && opf::stateOf(o3, o3.up) == -1);
    // 4. empty
    opf::Out o4 = opf::build(ovl::Hist(), 0, 1, 1, opf::Ctx()); CHECK(!o4.ok);
    // 5. the real GC file: Cob down from 3841.7 to 3808.2, price 3806.8
    ovl::Hist G = load("tests_opf/gc.csv"); CHECK(G.ok());
    opf::Ctx cg; cg.dir = -1; cg.org = 3841.7; cg.ext = 3808.2;
    opf::Out og = opf::build(G, 0, 3806.8, 61.16, cg);
    CHECK(og.ok);
    std::cout << "GC up " << og.rows[(size_t)og.up].k << " dn " << og.rows[(size_t)og.dn].k << " poc " << (og.poc >= 0 ? og.rows[(size_t)og.poc].k : -1)
              << " window " << opf::hhmm(og.t0) << "-" << opf::hhmm(og.t1) << "\n";
    for (const opf::Line& l : opf::read(og, 3806.8, 0, 1, "\xB7")) std::cout << l.col << " " << l.text << "\n";
    CHECK(og.rows[(size_t)og.up].k == 3850 && og.rows[(size_t)og.dn].k == 3800 && og.rows[(size_t)og.poc].k == 3825);
    // 6. (1.0.1) the read is always 3 lines, the first OpRes, whole-point distance, the strike name
    std::vector<opf::Line> RL = opf::read(og, 3806.8, 0, 1, "|"); CHECK(RL.size() == 3);
    CHECK(RL[0].text.compare(0, 13, "opR 3850 +43 ") == 0 && RL[1].col == 3 && RL[2].text.compare(0, 12, "opS 3800 -7 ") == 0);
    // 7. (1.0.1) a 3-hour gap is no 30m change
    ovl::Hist H2; ovl::parseLine(H2, "OVK|100,105"); ovl::parseLine(H2, "OVH|30000|2026-12-09|1,2"); ovl::parseLine(H2, "OVH|40800|2026-12-09|5,9");
    CHECK(!opf::build(H2, 0, 102, 10, opf::Ctx()).hasAdd);
    // 8. (1.0.1) offset names: "7369.25 (7300)"
    CHECK(opf::pxName(o2.rows[0], 69.25, 2) == "169.25 (100)");
    // 9. (1.0.1) no strike above -> "opR - none within 1 EM", still 3 lines
    opf::Out o9 = opf::build(H, 0, 130, 20, opf::Ctx()); std::vector<opf::Line> R9 = opf::read(o9, 130, 0, 2, "|"); CHECK(R9.size() == 3 && R9[0].text == "opR - none within 1 EM" && R9[1].text == "OPoc - no Rly / Cob");
    // 10. (1.2.0) expiry reset: the real ES file ends on the 3:00 PM snapshot after the 0DTE expiry -> no change yet, reset 3:00
    { ovl::Hist E = load("tests_opf/es1209.csv"); CHECK(E.ok()); opf::Out oe = opf::build(E, 0, 7267.25, 94.23, opf::Ctx());
      CHECK(oe.ok && !oe.hasAdd && oe.reset == E.t.back() && !oe.sinceReset && opf::hhmm(oe.reset) == "3:00"); }
    // 11. (1.2.0) a snapshot after the reset counts from the reset ("since"), never negative; before the reset nothing changes
    { ovl::Hist R; ovl::parseLine(R, "OVK|100,105"); ovl::parseLine(R, "OVH|36000|2026-12-09|100,200"); ovl::parseLine(R, "OVH|37200|2026-12-09|140,260");
      ovl::parseLine(R, "OVH|37800|2026-12-09|50,90"); ovl::parseLine(R, "OVH|38100|2026-12-09|70,95");
      opf::Out orr = opf::build(R, 0, 102, 10, opf::Ctx()); CHECK(orr.hasAdd && orr.sinceReset && orr.t0 == R.t[2] && orr.rows[0].add == 20 && orr.rows[1].add == 5);
      ovl::Hist N; ovl::parseLine(N, "OVK|100,105"); ovl::parseLine(N, "OVH|36000|2026-12-09|100,200"); ovl::parseLine(N, "OVH|37800|2026-12-09|95,190");   // a 5% dip is no reset
      opf::Out on = opf::build(N, 0, 102, 10, opf::Ctx()); CHECK(on.hasAdd && !on.sinceReset && on.reset == 0); }
    // 12. (1.3.0) one compact line: "opR 3850 +43 Hold +.. C..%", no brackets / commas; on another contract the chart price only
    CHECK(RL[0].text.find('(') == std::string::npos && RL[0].text.find(',') == std::string::npos && RL[0].text.size() <= 32);
    { std::vector<opf::Line> RO = opf::read(o2, 112 + 69.25, 69.25, 2, "|"); CHECK(RO[0].text.compare(0, 11, "opR 184.25 ") == 0); }
    for (const auto& l : RL) std::cout << l.text << "\n";
    std::cout << (fails ? "FAILED " : "ALL PASS ") << fails << "\n"; return fails ? 1 : 0;
}
