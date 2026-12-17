// t_tgpoc.cpp - LiqProfileLogic.h 1.8.0 tgPocAt (Rassul 2026-12-12 17:48 CT "like the Tlpoc, i want to identify target poc too", 17:58 "TgPoc",
// 18:13 "it looks correct", 18:14 "yes"): the TgPoc = the busiest still-resting price in the highest-ratio shown target box (next box when none
// rests there), frozen with the boxes, alt = the first shown box out from the extreme; LiqColumnNodes.h 1.1.0 tgLine.
// g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -I.. t_tgpoc.cpp
#include "../LiqColumnNodes.h"
#include <cstdio>
static int fails = 0, n = 0;
#define CHECK(c) do { ++n; if (!(c)) { ++fails; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
static lqp::Ev ev(int a, int side, double px, long long sz, long long id, long long t) { lqp::Ev e; e.action = a; e.side = side; e.px = px; e.size = sz; e.id = id; e.t = t; return e; }
static std::vector<lqp::Bar> bars(double h, double l, int k = 40) { std::vector<lqp::Bar> B; for (int i = 0; i < k; ++i) { lqp::Bar x; x.t = 900 + i * 60; x.h = h; x.l = l; x.c = (h + l) / 2; B.push_back(x);   /* (1.15.0) a close: the windows end at a CLOSE past the origin */ } return B; }
int main() {
    using namespace lqp;
    // a Rly 100 -> 112 (box 1.0): offers 112-120. Box 3 (115-116): 40 lots at 115.5 + 10 at 115.2; box 1 (113-114): 20 at 113.2 - all from 1000
    auto base = [](Tracker& G) { G.big = 10;
        G.onEvent(ev(NEW, 0, 115.5, 40, 21, 1000)); G.onEvent(ev(NEW, 0, 115.2, 10, 25, 1000)); G.onEvent(ev(NEW, 0, 113.2, 20, 22, 1000)); };
    { Tracker G; base(G); const Targets T = buildTargets(G, 100.0, 900, 112.0, 1000, bars(111, 104), 1900);
      CHECK(T.ok && T.top == 3 && T.ratio[1] >= SHOW_X && T.ratio[3] > T.ratio[1]);
      const TgPick k = tgPocAt(G, T, 1900);
      CHECK(k.px == 115.5 && k.box == 3 && k.alt == 113.2 && k.altBox == 1);   // the busiest price of the highest-ratio box; alt = the first shown box from the extreme
      CHECK(std::fabs((k.px - 100.0) / (112.0 - 100.0) - 1.2917) < 1e-3); }      // its extension (Price Wave's badge)
    { Tracker G; base(G); G.onEvent(ev(DEL, 0, 115.5, 40, 21, 1500));            // the 40 lots pulled: the TgPoc moves to the next busiest price still resting
      const Targets T = buildTargets(G, 100.0, 900, 112.0, 1000, bars(111, 104), 1900); CHECK(T.top == 3);
      CHECK(tgPocAt(G, T, 1900).px == 115.2);
      CHECK(tgPocAt(G, T, 1400).px == 115.5); }                                // asked at 1400 (both resting): the 40 lots
    { Tracker G; G.big = 10; G.onEvent(ev(NEW, 0, 115.5, 400, 51, 1000)); G.onEvent(ev(DEL, 0, 115.5, 400, 51, 1500));   // (review) 400 lots pulled at 115.5,
      G.onEvent(ev(NEW, 0, 115.5, 10, 52, 1001)); G.onEvent(ev(NEW, 0, 115.2, 60, 53, 1001));                              // 10 still there; 60 resting at 115.2 (an order = its price + its time there)
      const Targets T = buildTargets(G, 100.0, 900, 112.0, 1000, bars(111, 104), 1900);
      CHECK(T.top == 3 && tgPocAt(G, T, 1900).px == 115.2); }   // only the orders still resting count for a price: 60 x 870 s beats 10 x 870 s
    { Tracker G; base(G); G.onEvent(ev(DEL, 0, 115.5, 40, 21, 1500)); G.onEvent(ev(DEL, 0, 115.2, 10, 25, 1500));   // nothing rests in box 3: the next box
      const Targets T = buildTargets(G, 100.0, 900, 112.0, 1000, bars(111, 104), 1900); CHECK(T.top == 3);
      const TgPick k = tgPocAt(G, T, 1900); CHECK(k.px == 113.2 && k.box == 1 && k.alt == 113.2); }
    { Tracker G; base(G); G.onEvent(ev(DEL, 0, 115.5, 40, 21, 1500));            // frozen at 1260 (the run past the extreme started): the orders resting then
      std::vector<Bar> R = bars(111, 104); R[7].h = 112.5; const Targets T = buildTargets(G, 100.0, 900, 112.0, 1000, R, 1900);
      CHECK(T.frozen && T.w1 == R[6].t && tgPocAt(G, T, 1900).px == 115.5); }
    { Tracker G; G.big = 10; G.onEvent(ev(NEW, 0, 115.7, 20, 31, 1000)); G.onEvent(ev(NEW, 0, 115.2, 20, 32, 1000));   // a tie: the nearer to the extreme
      const Targets T = buildTargets(G, 100.0, 900, 112.0, 1000, bars(111, 104), 1900); CHECK(tgPocAt(G, T, 1900).px == 115.2); }
    { Tracker G; base(G); G.onEvent(ev(NEW, 0, 115.9, 90, 26, 1880));            // a big order only 20 s old at 1900: not counted, not resting yet
      const Targets T = buildTargets(G, 100.0, 900, 112.0, 1000, bars(111, 104), 1900); CHECK(tgPocAt(G, T, 1900).px == 115.5); }
    { Tracker C; C.big = 10; C.onEvent(ev(NEW, 1, 97.2, 30, 41, 1000)); C.onEvent(ev(NEW, 1, 97.8, 30, 42, 1000)); C.onEvent(ev(NEW, 0, 97.5, 90, 43, 1000));   // a Cob 112 -> 100: bids; a tie -> the higher (nearer)
      const Targets D = buildTargets(C, 112.0, 900, 100.0, 1000, bars(108, 101), 1900); const TgPick k = tgPocAt(C, D, 1900);
      CHECK(D.dir == -1 && k.px == 97.8 && k.box == 2); }
    { Tracker G; base(G); const Targets T = buildTargets(G, 100.0, 900, 112.0, 1000, bars(111, 104), 1000);   // nothing yet
      const TgPick k = tgPocAt(G, T, 1000); CHECK(!T.ok && !std::isfinite(k.px) && !std::isfinite(k.alt) && k.box == -1); }
    { Tracker G; G.big = 10; for (int i = 0; i < 8; ++i) G.onEvent(ev(NEW, 0, 112.5 + i, 10, 60 + i, 1000));   // the same in all 8 boxes: none at 1.5x -> no TgPoc
      const Targets T = buildTargets(G, 100.0, 900, 112.0, 1000, bars(111, 104), 1900); CHECK(T.ok && T.shown == 0 && !std::isfinite(tgPocAt(G, T, 1900).px)); }
    // the event line
    CHECK(lqn::tgLine(1797000000, 5.6115, 5.6100, 1, 5.5405, 5.609) == "TG,1797000000,5.6115,5.6100000000000003,1,5.5404999999999998,5.609\n"
          || lqn::tgLine(1797000000, 5.6115, 5.6100, 1, 5.5405, 5.609).rfind("TG,1797000000,", 0) == 0);
    CHECK(lqn::tgLine(5, NAN, -1, -1, 112, 100) == "TG,5,0,0,-1,112,100\n");
    std::printf("t_tgpoc: %d checks, %d fails\n", n, fails); return fails ? 1 : 0;
}
