// LiqProfile 1.4.0: kept as a regression test (every former BUG line must print "fixed")
// t_review_lvq.cpp - independent review 2026-12-10: LevelLiqLogic.h (the level strip) scenario tests.
// g++ -std=c++17 -O1 -fsanitize=address,undefined -Wall -Wextra -Wno-misleading-indentation -I.. t_review_lvq.cpp -o trv && ./trv
#include "../LevelLiqLogic.h"
#include <cstdio>
static int bugs = 0, oks = 0, okFails = 0;
#define BUGCHK(name, c) do { if (c) std::printf("fixed  %s\n", name); else { ++bugs; std::printf("BUG    %s\n", name); } } while (0)
#define OKCHK(name, c) do { if (c) { ++oks; std::printf("ok     %s\n", name); } else { ++okFails; std::printf("FAIL   %s\n", name); } } while (0)
using namespace lqp;
static Ev ev(int a, int side, double px, long long sz, long long id, long long t) { Ev e; e.action = a; e.side = side; e.px = px; e.size = sz; e.id = id; e.t = t; return e; }
static std::vector<pfb::Level> lv(const char* n, double px) { std::vector<pfb::Level> v; pfb::Level x; x.name = n; x.px = px; v.push_back(x); return v; }
static const lvq::Node* nodeAt(const lvq::Result& R, int side, double px) { for (const auto& x : R.nodes) if (x.side == side && px >= x.lo - 1e-9 && px < x.hi - 1e-9) return &x; return nullptr; }
static void filler(Tracker& T) { for (int k = 0; k < 6; ++k) T.onEvent(ev(NEW, 1, 7150.0 - 5 * k, 20, 500 + k, 1000)); }   // thin bids elsewhere (the side's average)
int main() {
    const double tk = 0.25;
    { // L1 MEDIUM 'refilled' (Def) when nothing new arrived: one of two bids in the box filled, the other was there all along
      Tracker T; T.big = 20; lvq::Params P; P.boxTicks = 4; lvq::Memory M; filler(T);
      T.onEvent(ev(NEW, 1, 7200.00, 50, 1, 1000)); T.onEvent(ev(NEW, 1, 7200.50, 30, 2, 1000));
      T.onEvent(ev(FILL, 0, 7200.50, 30, 2, 2000)); T.onEvent(ev(DEL, 1, 7200.50, 30, 2, 2000)); T.sortSegs();
      const lvq::Result R = lvq::build(T, lv("ONL", 7200.0), 7201.5, tk, 2100, 1, P, M); const lvq::Node* x = nodeAt(R, 1, 7200.0);
      std::printf("       L1 state %s\n", x ? lvq::stWord(x->st) : "(none)");
      BUGCHK("L1 30 lots taken, the untouched 50 still there, no new order = filled (Abs), not refilled (Def)", x && x->st == lvq::FILLED); }
    { // L2 MEDIUM 'filled' beats 'pulled' whatever the size: 25 lots filled, 300 lots pulled -> read "Abs"
      Tracker T; T.big = 20; lvq::Params P; P.boxTicks = 4; lvq::Memory M; filler(T);
      T.onEvent(ev(NEW, 1, 7200.0, 25, 1, 1000)); for (int k = 0; k < 3; ++k) T.onEvent(ev(NEW, 1, 7200.25 + 0.25 * k, 100, 10 + k, 1000));
      for (int k = 0; k < 3; ++k) T.onEvent(ev(DEL, 1, 7200.25 + 0.25 * k, 100, 10 + k, 1950));
      T.onEvent(ev(FILL, 0, 7200.0, 25, 1, 2000)); T.sortSegs();
      const lvq::Result R = lvq::build(T, lv("ONL", 7200.0), 7201.5, tk, 2100, 1, P, M); const lvq::Node* x = nodeAt(R, 1, 7200.0);
      std::printf("       L2 state %s, read below [%s]\n", x ? lvq::stWord(x->st) : "(none)", R.read[1].c_str());
      BUGCHK("L2 300 lots pulled vs 25 filled = pulled (runs), not filled (Abs)", x && x->st == lvq::PULLED); }
    { // L3 MEDIUM pulled then re-posted the same size (or moved out of the box and back) stays 'pulled' for 10 min
      Tracker T; T.big = 20; T.pullBox = 1.0; lvq::Params P; P.boxTicks = 4; lvq::Memory M; filler(T);
      T.onEvent(ev(NEW, 1, 7200.0, 80, 1, 1000)); T.onEvent(ev(MOD, 1, 7195.0, 80, 1, 1800)); T.onEvent(ev(MOD, 1, 7200.0, 80, 1, 1900));   // out and back
      T.sortSegs();
      const lvq::Result R = lvq::build(T, lv("ONL", 7200.0), 7201.5, tk, 2000, 1, P, M); const lvq::Node* x = nodeAt(R, 1, 7200.0);
      std::printf("       L3 state %s\n", x ? lvq::stWord(x->st) : "(none)");
      BUGCHK("L3 the 80-lot bid resting at the level again is not 'pulled' (runs)", x && x->st != lvq::PULLED); }
    { // L4 LOW 'broken' is session-final: price reclaims the level and new bids defend it - still "broken"
      Tracker T; T.big = 20; lvq::Params P; P.boxTicks = 4; lvq::Memory M; filler(T);
      T.onEvent(ev(NEW, 1, 7200.0, 80, 1, 1000)); T.onEvent(ev(FILL, 0, 7200.0, 80, 1, 2000)); T.sortSegs();
      lvq::build(T, lv("ONL", 7200.0), 7201.0, tk, 2050, 1, P, M);
      lvq::build(T, lv("ONL", 7200.0), 7197.0, tk, 2100, 1, P, M);          // traded a box through: ONL broken
      T.onEvent(ev(NEW, 1, 7200.0, 150, 2, 2200)); T.sortSegs();              // reclaimed; 150 lots of new bids at ONL
      const lvq::Result R = lvq::build(T, lv("ONL", 7200.0), 7202.0, tk, 2400, 1, P, M);
      std::printf("       L4 read below [%s]\n", R.read[1].c_str());
      BUGCHK("L4 a reclaimed level with new bids is not read 'broken'", R.vBelow != lvq::V_BROKEN); }
    { // correct: refilled = traded and NEW big orders rest again (Def)
      Tracker T; T.big = 20; lvq::Params P; P.boxTicks = 4; lvq::Memory M; filler(T);
      T.onEvent(ev(NEW, 1, 7200.0, 50, 1, 1000)); T.onEvent(ev(FILL, 0, 7200.0, 50, 1, 2000)); T.onEvent(ev(NEW, 1, 7200.0, 60, 2, 2010)); T.sortSegs();
      const lvq::Result R = lvq::build(T, lv("ONL", 7200.0), 7201.5, tk, 2400, 1, P, M); const lvq::Node* x = nodeAt(R, 1, 7200.0);
      OKCHK("OK-L1 filled then re-posted = refilled", x && x->st == lvq::REFILLED && R.vBelow == lvq::V_DEF); }
    { // correct: pulled before price came = pulled (runs)
      Tracker T; T.big = 20; lvq::Params P; P.boxTicks = 4; lvq::Memory M; filler(T);
      T.onEvent(ev(NEW, 1, 7200.0, 80, 1, 1000)); T.onEvent(ev(DEL, 1, 7200.0, 80, 1, 1900)); T.sortSegs();
      const lvq::Result R = lvq::build(T, lv("ONL", 7200.0), 7201.5, tk, 2000, 1, P, M); const lvq::Node* x = nodeAt(R, 1, 7200.0);
      OKCHK("OK-L2 pulled before the touch = pulled / runs", x && x->st == lvq::PULLED && R.vBelow == lvq::V_RUNS); }
    std::printf("%d bug tests failing on the current code, %d correct-behaviour tests passed, %d failed\n", bugs, oks, okFails);
    return (okFails || bugs) ? 1 : 0;
}
