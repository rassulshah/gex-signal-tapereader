// t_hl2700.cpp -- lsHodLod 2.70.0 / OptProbe 1.0.0 (Rassul 2026-12-20 16:34 CT "is there a plugin you can create for linnsoft that
//   gets the data for the options using rightmic data ?", 17:05 "ok lets do the probe"): the candidate gold option symbols, the session
//   date / weekly code, the trading-hours block, the status text; the host wiring (guard, one chart, outside trading hours).
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2700.cpp -o t && ./t
#include "../HodLodLogic.h"
#include "../HodLodSettings.h"
#include "../OptProbe.h"
#include <cstdio>
#include <fstream>
#include <sstream>
static int np = 0, nf = 0;
static void C(bool ok, const std::string& m) { if (ok) np++; else { nf++; std::printf("FAIL %s\n", m.c_str()); } }
static std::string rd(const char* p) { std::ifstream f(p, std::ios::binary); std::stringstream b; b << f.rdbuf(); return b.str(); }
static bool hasSym(const std::vector<opb::Cand>& v, const std::string& s) { for (const opb::Cand& c : v) if (c.sym == s) return true; return false; }
int main() {
    C(std::string(opb::VERSION) == "1.2.0" && std::string(hl::HL_VERSION) == "2.70.7" && std::string(hlset::PLUGIN_VERSION) == hl::HL_VERSION, "OptProbe 1.2.0, lsHodLod 2.70.2 = settings");
    // session dates and weekly codes
    { const opb::Sess s = opb::sessionOf(1797786300LL);   // Sun 2026-12-20 17:05 CT -> Mon 12/21, the 3rd Monday
      C(s.y == 2026 && s.m == 12 && s.d == 21 && s.wd == 1 && s.nth == 3 && opb::weeklyRoot(s.wd, s.nth) == "G3M", "Sunday 5:05 PM -> Monday 12/21 G3M"); }
    { const opb::Sess s = opb::sessionOf(1797616800LL);   // Fri 12/18 6:00 PM -> Monday 12/21
      C(s.d == 21 && s.wd == 1, "Friday evening -> Monday"); }
    { const opb::Sess s = opb::sessionOf(1798707600LL);   // Thu 12/31 9:00 AM -> the 5th Thursday
      C(s.d == 31 && s.wd == 4 && s.nth == 5 && opb::weeklyRoot(s.wd, s.nth) == "G5R", "Thursday 12/31 = G5R"); }
    { const opb::Sess s = opb::sessionOf(1799083800LL);   // Mon 2027-01-04 5:30 PM -> Tue 1/5, the 1st Tuesday
      C(s.y == 2027 && s.m == 1 && s.d == 5 && opb::weeklyRoot(s.wd, s.nth) == "G1T", "Monday 5:30 PM -> Tuesday 1/5 G1T"); }
    C(opb::weeklyRoot(5, 2) == "OG2" && opb::weeklyRoot(3, 4) == "G4W" && opb::weeklyRoot(0, 1).empty(), "Friday OG<n>, Wednesday G<n>W");
    // trading hours are never probed
    C(!opb::allowed(1797847200LL) && opb::allowed(1797868800LL) && opb::allowed(1797681600LL) && opb::allowed(1797786300LL), "Mon 10:00 AM blocked; Mon 4 PM, Saturday, Sunday 5:05 PM allowed");
    C(opb::allowed(1797847200LL - (10 * 60 - 8 * 60 - 14) * 60) && !opb::allowed(1797847200LL - (10 * 60 - 8 * 60 - 15) * 60), "8:14 AM allowed, 8:15 AM blocked");
    // the candidates: GCG7 at 3668.4 on Sunday 12/20 5:05 PM
    int k = 0; const std::vector<opb::Cand> v = opb::candidates("GCG7", 1797786300LL, 3668.4, k);
    C(k == 3660 && v.size() == 27, "strike 3660, 27 symbols (" + std::to_string(v.size()) + ")");
    C(hasSym(v, "G3MZ6 P3660") && hasSym(v, "G3MZ6  P3660.COMEX") && hasSym(v, "G3MZ6   P3660-COMEX") && hasSym(v, "OGF7 P3660.COMEX") && hasSym(v, "OGG7  P3660") && hasSym(v, "OGG7   P3660-COMEX") && !hasSym(v, "G3MZ6P3660"),
      "(1.2.0) Rithmic's spelling: weekly G3MZ6 and monthly OGF7 / OGG7, 1-3 spaces, .COMEX / -COMEX / none");
    { int k2 = 0; const std::vector<opb::Cand> w = opb::candidates("GCF7", 1797786300LL, 3668.4, k2); C(hasSym(w, "OGZ6 P3660") && hasSym(w, "OGF7 P3660"), "GCF7: monthly OGZ6 and OGF7"); }
    { const std::vector<opb::Cand> L2 = opb::ladder("OGG7  P3660.COMEX", 3660);
      C(L2.size() == 5 && L2[0].sym == "OGG7  P3640.COMEX" && L2[4].sym == "OGG7  C3660.COMEX", "(1.2.0) the ladder keeps the spaces and the exchange suffix (COMEX's C is not the call)"); }

    { int k3 = 0; C(opb::candidates("ESH7", 1797786300LL, 6000, k3).empty() && opb::candidates("GCG7", 1797786300LL, NAN, k3).empty(), "not gold / no price: nothing"); }
    // found / status text
    opb::Res a; a.sym = "OGG7 P3660"; a.sectype = 5; opb::Res b; b.sym = "X"; b.last = 0; b.bid = NAN; opb::Res c; c.sym = "Y"; c.bid = 12.5;
    C(opb::found(a) && !opb::found(b) && opb::found(c), "found = futures option type or a live price");
    a.barsTried = true; a.bars = 30; a.buyV = 120; a.sellV = 80;
    const std::string t = opb::text("ran", 1797786300LL, "GCG7", 3668.4, 3660, 1, "Rithmic", { a, b, c });
    C(t.find("OPTPROBE,1.2.0\nSTATE,ran\nWHEN,2026-12-20 17:05:00 CT\nRUN,1 of 6\nCHART,GCG7 last 3668.40 strike 3660 (puts)\nDATA_SOURCE,Rithmic\nFOUND,2 of 3\n") == 0
      && t.find("SYM,FOUND | OGG7 P3660 | type 5") != std::string::npos && t.find("at the ask (buyers) 120, at the bid (sellers) 80") != std::string::npos && t.find("SYM,none  | X") != std::string::npos, "status text:\n" + t);
    // the strike ladder (1.1.0)
    { const std::vector<opb::Cand> L = opb::ladder("G3MZ6 P3660", 3660);
      C(L.size() == 5 && L[0].sym == "G3MZ6 P3640" && L[1].sym == "G3MZ6 P3650" && L[2].sym == "G3MZ6 P3670" && L[3].sym == "G3MZ6 P3680" && L[4].sym == "G3MZ6 C3660", "ladder in dollars, with the space");
      const std::vector<opb::Cand> M = opb::ladder("OGF7P36600", 3660);
      C(M.size() == 5 && M[0].sym == "OGF7P36400" && M[4].sym == "OGF7C36600", "ladder x10, no space");
      C(opb::ladder("", 3660).empty() && opb::ladder("OGF7 P3655", 3660).empty() && opb::ladder("OGF7 PX", 3660).empty(), "nothing found / other strike: no ladder"); }
    { const std::string h = rd("../HodLod.cpp"); C(h.find("for (const opb::Cand& c : opb::ladder(f1, strike))") != std::string::npos, "host: the ladder after the first pass"); }
    // the host
    { const std::string h = rd("../HodLod.cpp");
      C(h.find("#include \"OptProbe.h\"") != std::string::npos && h.find("if (S.opbOff || S.mkt != \"GC\") return;") != std::string::npos
        && h.find("if (optProbeOwner() && optProbeOwner() != &S) return;") != std::string::npos && h.find("if (!opb::allowed(now)) {") != std::string::npos
        && h.find("if (!hl::writeAtomic(F, gp, \"RUNNING \" + std::to_string(now) + \"\\n\")) return;") != std::string::npos
        && h.find("hl::writeAtomic(F, gp, \"DONE \" + std::to_string(now) + \"\\n\");") != std::string::npos
        && h.find("g.compare(0, 7, \"RUNNING\") == 0") != std::string::npos && h.find("RTBARS b(PD_INTRA, 1, true, t, false, 0, false);") != std::string::npos
        && h.find("if (S && optProbeOwner() == S) optProbeOwner() = nullptr;") != std::string::npos
        && h.find("try { x->optProbe(*S); } catch (...) { S->opbOff = true; }") != std::string::npos && h.find("p->setVersion(\"2.70.6\")") != std::string::npos,
        "host: gold only, one chart, outside trading hours, the guard around the IRT calls, setVersion 2.70.0"); }
    std::printf("t_hl2700: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
