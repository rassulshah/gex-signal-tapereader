// HitBack.h 1.2.0 (lsRevRead 0.49.1): the nightly's tuned thresholds (LRA-RevReadTune-<MKT>.csv from lra.revread_review) - strict parse,
// bands around the compiled values, all or nothing; the H rule follows Par.hRatio / hLots.
// Build + run:  g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror t_tune.cpp -o t_tune && ./t_tune
#include "../HitBack.h"
#include <cassert>
#include <cstdio>
#include <iostream>
static std::vector<std::string> F(const char* a, const char* b, const char* c, const char* d, const char* e, const char* f, const char* g = "ASOF,2026-11-28") {
  std::vector<std::string> L; for (const char* p : {a, b, c, d, e, f, g}) if (p) L.push_back(p); return L; }
int main() {
  using namespace hbk;
  const Par D = parFor("ES"); std::string why;
  { Par P = D; assert(tune(F("VERSION,1", "MARKET,ES", "SR_MIN,1.000", "H_RATIO,2.000", "H_LOTS,1039", "TOD_X,2.070"), "ES", P, why) && why.empty());
    assert(P.srMin == 1.0 && P.hRatio == 2.0 && P.hLots == 1039 && P.tod == 2.07 && P.big == D.big && P.ok()); }
  { Par P = D; assert(tune(F("VERSION,1\r", "MARKET,ES\r", "SR_MIN,0.750\r", "H_RATIO,2.500\r", "H_LOTS,1559\r", "TOD_X,1.863\r", "ASOF,2026-11-28\r"), "ES", P, why));
    assert(P.srMin == 0.75 && P.hRatio == 2.5 && P.hLots == 1559 && std::fabs(P.tod - 1.863) < 1e-12); }
  // every file the Python side can write at the grid's edges is accepted (H_LOTS 0.5x / 2x, TOD_X 0.8x / 1.3x of the compiled value, rounded to 3 places)
  for (const char* m : {"ES", "NQ", "CL", "GC", "HG", "NG", "EU"}) { const Par d = parFor(m);
    for (double hl : {0.5, 0.75, 1.0, 1.5, 2.0}) for (double td : {0.8, 0.9, 1.0, 1.15, 1.3}) for (double sr : {0.5, 2.0}) for (double hr : {1.5, 3.0}) {
      char a[64], b[64], c[64], e[64]; std::snprintf(a, 64, "SR_MIN,%.3f", sr); std::snprintf(b, 64, "H_RATIO,%.3f", hr);
      std::snprintf(c, 64, "H_LOTS,%d", (int)std::lround(std::round(hl * (double)d.hLots * 1000.0) / 1000.0)); std::snprintf(e, 64, "TOD_X,%.3f", std::round(td * d.tod * 1000.0) / 1000.0);
      Par P = d; const std::string mk = std::string("MARKET,") + m; const bool ok = tune(F("VERSION,1", mk.c_str(), a, b, c, e), m, P, why);
      if (!ok) { std::cerr << m << " " << a << " " << b << " " << c << " " << e << ": " << why << "\n"; return 1; } } }
  { Par P = parFor("6E"); assert(P.ok() && tune(F("VERSION,1", "MARKET,EU", "SR_MIN,1.000", "H_RATIO,2.000", "H_LOTS,133", "TOD_X,2.740"), "6E", P, why)); }
  // refused - and P is left exactly as it came in
  auto bad = [&](std::vector<std::string> L, const char* m = "ES") { Par P = parFor(m); const Par B = P; const bool ok = tune(L, m, P, why);
    return !ok && !why.empty() && P.srMin == B.srMin && P.hRatio == B.hRatio && P.hLots == B.hLots && P.tod == B.tod; };
  assert(bad({}));
  assert(bad(F("MARKET,ES", "VERSION,1", "SR_MIN,1.000", "H_RATIO,2.000", "H_LOTS,1039", "TOD_X,2.070")));       // VERSION not first
  assert(bad(F("VERSION,2", "MARKET,ES", "SR_MIN,1.000", "H_RATIO,2.000", "H_LOTS,1039", "TOD_X,2.070")));
  assert(bad(F("VERSION,1", "MARKET,NQ", "SR_MIN,1.000", "H_RATIO,2.000", "H_LOTS,1039", "TOD_X,2.070")));       // another market's file
  assert(bad(F("VERSION,1", "MARKET,ES", "SR_MIN,1.000", "H_RATIO,2.000", "H_LOTS,1039", nullptr)));              // a value missing
  assert(bad(F("VERSION,1", "MARKET,ES", "SR_MIN,1.000", "SR_MIN,1.000", "H_RATIO,2.000", "H_LOTS,1039", "TOD_X,2.070")));
  assert(bad(F("VERSION,1", "MARKET,ES", "SR_MIN,0.400", "H_RATIO,2.000", "H_LOTS,1039", "TOD_X,2.070")));       // out of band, each key
  assert(bad(F("VERSION,1", "MARKET,ES", "SR_MIN,2.600", "H_RATIO,2.000", "H_LOTS,1039", "TOD_X,2.070")));
  assert(bad(F("VERSION,1", "MARKET,ES", "SR_MIN,1.000", "H_RATIO,1.400", "H_LOTS,1039", "TOD_X,2.070")));
  assert(bad(F("VERSION,1", "MARKET,ES", "SR_MIN,1.000", "H_RATIO,3.100", "H_LOTS,1039", "TOD_X,2.070")));
  assert(bad(F("VERSION,1", "MARKET,ES", "SR_MIN,1.000", "H_RATIO,2.000", "H_LOTS,400", "TOD_X,2.070")));
  assert(bad(F("VERSION,1", "MARKET,ES", "SR_MIN,1.000", "H_RATIO,2.000", "H_LOTS,2200", "TOD_X,2.070")));
  assert(bad(F("VERSION,1", "MARKET,ES", "SR_MIN,1.000", "H_RATIO,2.000", "H_LOTS,1039", "TOD_X,1.500")));
  assert(bad(F("VERSION,1", "MARKET,ES", "SR_MIN,1.000", "H_RATIO,2.000", "H_LOTS,1039", "TOD_X,2.800")));
  for (const char* g : {"SR_MIN,abc", "SR_MIN,1.0x", "SR_MIN,-1", "SR_MIN,1e0", "SR_MIN,nan", "SR_MIN,inf", "SR_MIN,", "SR_MIN,1,2", "SR_MIN", "SR_MIN, 1.0", "SR_MIN,1..0"})
    assert(bad(F("VERSION,1", "MARKET,ES", g, "H_RATIO,2.000", "H_LOTS,1039", "TOD_X,2.070")));
  assert(bad(F("VERSION,1", "MARKET,ES", "SR_MIN,1.000", "H_RATIO,2.000", "H_LOTS,1039", "TOD_X,2.070", "SURPRISE,1")));
  { std::vector<std::string> L(40, "ASOF,x"); L[0] = "VERSION,1"; assert(bad(L)); }
  { std::string big(200, '9'); assert(bad(F("VERSION,1", "MARKET,ES", ("SR_MIN," + big).c_str(), "H_RATIO,2.000", "H_LOTS,1039", "TOD_X,2.070"))); }
  { Par P; const bool ok = tune(F("VERSION,1", "MARKET,XX", "SR_MIN,1.000", "H_RATIO,2.000", "H_LOTS,10", "TOD_X,2.000"), "XX", P, why); assert(!ok); }   // no compiled values
  // the H rule follows the tuned ratio and size: 1,200 defending lots against 500
  { std::vector<Cx> C(3); for (int i = 0; i < 3; ++i) { C[(size_t)i].ok = true; C[(size_t)i].sess = 1; C[(size_t)i].ord = true; C[(size_t)i].v.ext = true; C[(size_t)i].h = 100 + i; C[(size_t)i].l = 90 + i; }
    C[0].v.b = 1200; C[0].v.s = 500; C[0].v.lb = 1200; C[0].v.ls = 500;
    Par P = D; std::vector<HPair> R = hitBack(C, P); assert(R[0].lo.on && R[0].lo.met && R[0].lo.mark);                 // 2.4x >= 2.0, 1,200 >= 1,039
    P.hRatio = 2.5; R = hitBack(C, P); assert(R[0].lo.on && !R[0].lo.met && R[0].lo.score < 1.0);                       // 2.4x < 2.5
    P = D; P.hLots = 1500; R = hitBack(C, P); assert(!R[0].lo.met);
    P = D; P.hRatio = 1.5; P.hLots = 600; R = hitBack(C, P); assert(R[0].lo.met && R[0].lo.score >= 1.0); }
  std::puts("t_tune: all passed");
  return 0;
}
