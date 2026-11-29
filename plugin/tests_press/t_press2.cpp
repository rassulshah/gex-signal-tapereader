// PressRead.h 1.0.13 (lsRevRead 0.48.1): the stop-run words, price levels only, the SR mark at Moderate+ (1.0x). ES 2026-11-27 data of tests_press.
// Build + run:  g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror t_press2.cpp -o t_press2 && ./t_press2
#include "../PressRead.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <sstream>
int main() {
  using namespace prd;
  assert(srWord(0.49) == "" && srWord(0.5) == "Light" && srWord(0.99) == "Light" && srWord(1.0) == "Moderate" && srWord(1.49) == "Moderate" && srWord(1.5) == "Strong" && srWord(2.5) == "Big" && srWord(4) == "Huge");
  assert(SR_MIN_REL == 1.0 && SR_SHOW_REL == 0.5);
  assert(priceName("PDL") == "PDL" && priceName("CR/CR0/GW0").empty() && priceName("HVL").empty() && priceName("G2").empty() && priceName("G10").empty() && priceName("1DH").empty());
  assert(priceName("VWAP+1").empty() && priceName("VWAP").empty() && priceName("VWAP+1+CR/CR0/GW0").empty() && priceName("HVL0").empty());
  assert(priceName("DPoc+G2") == "DPoc" && priceName("G2+PDH") == "PDH" && priceName("LL/HrLO+LonLO") == "LonLO" && priceName("PHL+PHL") == "PhrL" && priceName("PFH/PDH+PFH") == "PFH");
  assert(priceName("Open") == "Open" && priceName("VAH") == "VAH" && priceName("AsiaLO+AL") == "AsiaLO" && priceName("CWH+CWH") == "CWH" && priceName("").empty() && priceName("GC1") == "GC1");
  std::vector<Cdl> C; std::vector<long long> K; std::vector<std::string> L; std::string line;
  { std::ifstream f("cdl.txt"); assert(f); while (std::getline(f, line)) { std::istringstream s(line); Cdl c; long long key; std::string lab; int bk;
      s >> key >> lab >> c.o >> c.h >> c.l >> c.c >> c.buy >> c.sell >> bk >> c.nb >> c.na >> c.iceB >> c.iceA; c.ok = true; c.book = bk != 0; C.push_back(c); K.push_back(key); L.push_back(lab); } }
  std::vector<KeyRun> R; { std::ifstream g("runs.txt"); assert(g); while (std::getline(g, line)) { std::istringstream s(line); KeyRun r; s >> r.end >> r.lvl >> r.px >> r.side >> r.x >> r.vol >> r.ovol >> r.reach; R.push_back(r); } }
  std::map<long long, std::pair<double, double> > BU; { std::ifstream g("burst.txt"); assert(g); while (std::getline(g, line)) { std::istringstream s(line); long long e; double u, d; s >> e >> u >> d; BU[e] = std::make_pair(u, d); } }
  auto burst = [&](long long e, int side) -> double { const auto it = BU.find(e); return it == BU.end() ? -1.0 : side < 0 ? it->second.second : it->second.first; };
  auto clock = [&](int k) { return L[(size_t)k]; };
  const LocalTable T = localTable(C, K, burst);
  int nKey = 0, nLocal = 0, nMq = 0, marks = 0;
  for (int i = 0; i < (int)C.size(); ++i) for (int dir = -1; dir <= 1; dir += 2) {
    const Ctx x = context(C, K, i, R, T, clock, dir, 0.25);
    if (x.ok) { assert(x.rel >= SR_SHOW_REL); assert(!srWord(x.rel).empty());
      if (x.key) { ++nKey; assert(!x.lvl.empty() && !notPriceToken(x.lvl)); assert(x.text.find(srWord(x.rel)) == 0); } else ++nLocal; }
    if (srMark(C, K, i, R, T, clock, 0.25, dir)) { ++marks; const Ctx y = context(C, K, i, R, T, clock, dir, 0.25); assert(y.ok && y.rel >= 1.0);
      std::cout << "SR mark " << L[(size_t)i] << (dir > 0 ? " up  " : " dn  ") << y.text << "\n"; }
  }
  for (const KeyRun& r : R) if (priceName(r.lvl).empty()) ++nMq;
  std::cout << "runs " << R.size() << " (not a price level: " << nMq << "), key contexts " << nKey << ", local contexts " << nLocal << ", SR marks " << marks << "\nt_press2 OK\n";
  return 0;
}
