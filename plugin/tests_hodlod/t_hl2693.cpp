// t_hl2693.cpp -- lsHodLod 2.69.3 / NowLevels 1.12.0 (Rassul 2026-12-20 15:28 CT, screenshot "↓ CWL stops  ↑ ALO swept",
//   "update to only have the nearest level that has stops"): the Level line's level chips = ONE chip, the nearest level whose
//   stops are still there; a swept level is skipped and the next level out is looked at; no Stops state = the old two chips.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2693.cpp -o t && ./t
#include "../HodLodLogic.h"
#include "../HodLodSettings.h"
#include "../HodLodStops.h"
#include "../NowLevels.h"
#include <cstdio>
#include <fstream>
#include <sstream>
static int np = 0, nf = 0;
static void C(bool ok, const std::string& m) { if (ok) np++; else { nf++; std::printf("FAIL %s\n", m.c_str()); } }
static std::string chips(const std::vector<nowl::Seg>& v) { std::string s; for (const nowl::Seg& g : v) if (g.chip) s += (g.arrow < 0 ? "v" : g.arrow > 0 ? "^" : "-") + g.s2 + " "; return s; }
static std::string rd(const char* p) { std::ifstream f(p, std::ios::binary); std::stringstream b; b << f.rdbuf(); return b.str(); }
static stp::Lvl L(const char* nm, bool run) { stp::Lvl x; x.name = nm; x.order = stp::defOf(nm); x.run = run; return x; }
int main() {
    C(std::string(nowl::VERSION) == "1.12.0" && std::string(hl::HL_VERSION) == "2.70.5" && std::string(hlset::PLUGIN_VERSION) == hl::HL_VERSION, "NowLevels 1.12.0, lsHodLod 2.69.3 = settings");
    C(stp::defOf("CWL") >= 0 && stp::defOf("ALO") >= 0 && stp::defOf("PDH") >= 0 && stp::defOf("PDL") >= 0, "the stop levels are known by their short names");
    // price 100 in a quiet range (98.5 - 101.5); levels: ALO 102 (swept), PDH 106 (stops), CWL 97 (stops), PDL 93 (stops), ONL 98 (swept)
    std::vector<nowl::Bar> B; for (int i = 0; i < 12; i++) { nowl::Bar b; b.t = 1797760000LL + 180 * i; b.o = 100; b.h = 101.5; b.l = 98.5; b.c = 100; b.v = 100; B.push_back(b); }
    const std::vector<nowl::Key> K = { { "AsiaLO", 102 }, { "PDH", 106 }, { "CWL", 97 }, { "PDL", 93 }, { "ONL", 98 } };
    stp::Out O; O.ok = true; O.all = { L("AsiaLO", true), L("PDH", false), L("CWL", false), L("PDL", false), L("ONL", true) };
    std::function<int(const std::string&)> st = [&](const std::string& n) { return stp::status(O, n); };
    C(st("ALO") == 1 && st("CWL") == 0 && st("ONL") == 1 && st("VAH") == -1, "status: ALO swept, CWL stops, ONL swept, VAH not a stop level");
    {   const nowl::Out o = nowl::compute(B, {}, K, 100, 0.25);   // no Stops state: the nearest level each side (as 1.11.0)
        const std::string c = chips(nowl::segments(o, nowl::Liq(), false));
        C(o.up.ok && o.up.name == "ALO" && o.dn.ok && o.dn.name == "ONL" && c == "vONL ^ALO ", "no Stops state: both sides, swept or not: " + c); }
    {   const nowl::Out o = nowl::compute(B, {}, K, 100, 0.25, -2, st);
        const std::string c = chips(nowl::segments(o, nowl::Liq(), false));
        C(!o.up.ok && o.dn.ok && o.dn.name == "CWL" && c == "vCWL ", "the screenshot: ALO / ONL swept are skipped, CWL (3 away) beats PDH (6 away): one chip: " + c); }
    {   const nowl::Out o = nowl::compute(B, {}, K, 104, 0.25, -2, st);   // price 104: PDH 2 away, CWL 7 away
        C(o.up.ok && o.up.name == "PDH" && !o.dn.ok && chips(nowl::segments(o, nowl::Liq(), false)) == "^PDH ", "nearer above: only PDH"); }
    {   stp::Out O2 = O; for (stp::Lvl& x : O2.all) x.run = true;   // every stop level swept
        std::function<int(const std::string&)> st2 = [&](const std::string& n) { return stp::status(O2, n); };
        const nowl::Out o = nowl::compute(B, {}, K, 100, 0.25, -2, st2);
        C(!o.up.ok && !o.dn.ok && chips(nowl::segments(o, nowl::Liq(), false)).empty(), "all swept: no chip"); }
    {   const std::vector<nowl::Key> K2 = { { "PDH", 103 }, { "PDL", 97 } };   // a tie: the one below
        const nowl::Out o = nowl::compute(B, {}, K2, 100, 0.25, -2, st);
        C(o.dn.ok && o.dn.name == "PDL" && !o.up.ok, "tie: the level below"); }
    {   const std::string h = rd("../HodLod.cpp");
        C(h.find("nowl::rthOpenMin(S->mkt), stopsOf);") != std::string::npos && h.find("if (S->stOut.ok) { const stp::Out* sp = &S->stOut;") != std::string::npos
          && h.find("p->setVersion(\"2.70.1\")") != std::string::npos, "host: the Stops state goes to the Level line; setVersion 2.69.3"); }
    std::printf("t_hl2693: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
