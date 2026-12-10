// t_review140.cpp - independent review probes for LiqProfileLogic 1.4.0 (build: g++ -std=c++17 -O1 -fsanitize=address,undefined -I.. t_review140.cpp)
#include "../LiqProfileLogic.h"
#include <cstdio>
#include <map>
static int fails = 0, passes = 0;
#define CHECK(c, m) do { if (c) { ++passes; std::printf("ok    %s\n", m); } else { ++fails; std::printf("FAIL  %s\n", m); } } while (0)
static lqp::Ev ev(int a, int side, double px, long long sz, long long id, long long t) { lqp::Ev e; e.action = a; e.side = side; e.px = px; e.size = sz; e.id = id; e.t = t; return e; }
static long long sumLots(const std::vector<lqp::Fill>& v) { long long n = 0; for (auto& f : v) n += f.lots; return n; }
int main() {
    using namespace lqp;
    // R1: the bar feed leads the order feed by > THRU_GRACE_S: the order is ended, and its real FILL that arrives later is lost
    { Tracker T; T.big = 25;
      T.onEvent(ev(NEW, 1, 100.0, 50, 7, 1000));                     // bid 50 @100, resting long before the candle
      const long long bs = 1800, be = 1980;                            // candle 1800..1980
      T.tradedThrough(be, bs, 99.75 + 0.125, 100.5 - 0.125, 1900);    // the bars show 99.75 printed: thruT = 1900
      T.tradedThrough(be, bs, 99.75 + 0.125, 100.5 - 0.125, 1906);    // 6 s later, still no FILL read: ended
      T.onEvent(ev(FILL, 0, 100.0, 50, 7, 1907));                      // the real FILL (aggressor sold) read at 1907
      CHECK(sumLots(T.fills) == 50, "R1 a real FILL read 7 s after the bars printed through the bid is still booked (got fills=" );
      std::printf("      fills booked %lld lots (expected 50)\n", sumLots(T.fills)); }
    // R2: a pull of an order that rested 1 s counts against fills (flicker): 2 flickers of 50 outweigh a 60-lot real fill
    { Tracker T; T.big = 25;
      T.onEvent(ev(NEW, 1, 100.0, 60, 1, 1000));
      for (int k = 0; k < 2; ++k) { T.onEvent(ev(NEW, 1, 100.0, 50, 10 + k, 1100 + k * 2)); T.onEvent(ev(DEL, 1, 100.0, 50, 10 + k, 1101 + k * 2)); }
      T.onEvent(ev(FILL, 0, 100.0, 60, 1, 1150));
      std::sort(T.pulls.begin(), T.pulls.end(), [](const Fill& a, const Fill& b) { return a.t < b.t; });
      const long long f = fillsIn(T.fills, 1, 99.0, 101.0, 1050, 1200), q = pullsIn(T.pulls, 1, 99.0, 101.0, 1050 - PULL_PRE_S, 1200);
      std::printf("      filled %lld, pulled %lld (orders that rested 1 s)\n", f, q);
      CHECK(f >= q, "R2 a 1-second flicker (never counted as resting) does not outweigh a real fill of a 30 s+ order"); }
    // R3: recheckLatches erases a pending target latch while iterating, with neighbours on both sides (ASan / UBSan)
    { std::vector<Bar> B; for (int i = 0; i < 20; ++i) { Bar b; b.t = 1000 + 180 * (i + 1); b.h = 101; b.l = 99; b.c = 100; B.push_back(b); }
      B[5].l = 95; B[5].c = 95.5;                                       // a close through a support box 96..97
      std::vector<Fill> F, Q; std::set<long long> H;
      std::map<std::string, Latch> M;
      for (int k = 0; k < 5; ++k) { Latch L; L.lo = 96; L.hi = 97; L.sup = true; L.tgt = (k % 2) == 1; L.st = 0; L.a = B[3].t; L.tTouch = B[4].t; L.seq = k; M["k" + std::to_string(k)] = L; }
      LatchIn in; in.B = &B; in.F = &F; in.Q = &Q; in.heart = &H; in.now = B.back().t; in.readT = B.back().t + 100; in.spb = 180;
      recheckLatches(M, in);
      int tg = 0; for (auto& kv : M) if (kv.second.tgt) ++tg;
      CHECK(M.size() == 3 && tg == 0, "R3 pending target latches decided B / P are erased mid-iteration safely, the others decided"); }
    // R4: an old day file (no Q lines, an H line on the wall clock, an old S line without `since`) loads
    { Seg s; Fill f; long long h = 0, oid = 0, sv = 0; int k = 0; Open op;
      CHECK(parseLine("S|100|200|1|5000.25|30", s, f, h, k, &oid, &op, &sv) && k == 1 && s.since == 100 - MIN_REST_S, "R4a old S line");
      CHECK(parseLine("H|1796662860", s, f, h, k, &oid, &op, &sv) && k == 3, "R4b old H line");
      CHECK(parseLine("F|150|1|5000.25|30", s, f, h, k, &oid, &op, &sv) && k == 2 && std::isnan(f.to), "R4c F line (to stays NAN)");
      CHECK(parseLine("Q|150|1|5000.25|30|-", s, f, h, k, &oid, &op, &sv) && k == 5 && std::isnan(f.to), "R4d Q cancelled");
      CHECK(parseLine("Q|150|1|5000.25|30|5001", s, f, h, k, &oid, &op, &sv) && k == 5 && f.to == 5001, "R4e Q moved");
      CHECK(!parseLine("Q|150|1|5000.25|30", s, f, h, k, &oid, &op, &sv), "R4f Q without `to` refused"); }
    // R5: a reloaded (unconfirmed) order re-saved at the next unload gets a fresh 10 min each restart (rT reset) - never confirmed
    { Tracker T; T.big = 25; Open o; o.side = 1; o.px = 100; o.size = 50; o.since = 1000; o.t0 = 1000; T.reopen(9, o, 2000);
      std::vector<std::string> lines; T.openLines(2500, lines);
      CHECK(lines.empty(), "R5 an unconfirmed (never heard of) order is not saved again at the unload (it would live 10 more min per restart)"); }
    // R6: suspendAll then the same order speaks: confirmed, its rest from the event on
    { Tracker T; T.big = 25; T.onEvent(ev(NEW, 1, 100, 50, 3, 1000)); T.suspendAll(1100, 1400); T.onEvent(ev(MOD, 1, 100, 60, 3, 1500));
      CHECK(T.live.count(3) && T.live[3].conf && T.live[3].t0 == 1500, "R6 a suspended order heard of again goes on from that event"); }
    std::printf("%d passed, %d failed\n", passes, fails);
    return 0;
}
