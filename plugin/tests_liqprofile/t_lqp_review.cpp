// t_lqp_review.cpp - LiqProfile 1.4.0: the independent review's scenarios (2026-12-10) and the Dec 8 exchange-replay findings, on the
// tested latch logic (lqp::latchOne / recheckLatches) - every check asserts the CORRECT behaviour.
// g++ -std=c++17 -O1 -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -I.. t_lqp_review.cpp -o tqr && ./tqr
#include "../LiqProfileLogic.h"
#include <array>
#include <cstdio>
#include <map>
static int fails = 0, n = 0;
#define CHECK(c) do { ++n; if (!(c)) { ++fails; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
using namespace lqp;
static Ev ev(int a, int side, double px, long long sz, long long id, long long t) { Ev e; e.action = a; e.side = side; e.px = px; e.size = sz; e.id = id; e.t = t; return e; }
static std::vector<Bar> mk(std::vector<std::array<double, 3> > v, long long t0 = 1000, long long step = 60) { std::vector<Bar> B; long long t = t0; for (auto& x : v) { Bar b; b.t = t; b.h = x[0]; b.l = x[1]; b.c = x[2]; B.push_back(b); t += step; } return B; }
static long long sumFills(const Tracker& T) { long long s = 0; for (const Fill& f : T.fills) s += f.lots; return s; }
static LatchIn inOf(const std::vector<Bar>& B, const std::vector<Fill>& F, const std::vector<Fill>* Q, long long now, long long readT, bool capped = false, const std::set<long long>* h = nullptr) {
    LatchIn in; in.B = &B; in.F = &F; in.Q = Q; in.heart = h; in.now = now; in.readT = readT; in.spb = 60; in.capped = capped; return in; }

int main() {
    { // (1.9.1 re-check H) a pending test keeps its own start: the box's start moving later as lots stack must not leave it undecided
      std::vector<Bar> B = mk({{105,104,104.5},{104,100.5,100.8}}, 1060); std::vector<Fill> F, Q; std::map<std::string, Latch> M, R; long long seq = 0, sr = 0;
      latchOne(M, seq, "P|1", false, 100, 101, 2.0, true, 1000, 1, inOf(B, F, &Q, 1125, 1125)); latchOne(R, sr, "P|1", false, 100, 101, 2.0, true, 1000, 1, inOf(B, F, &Q, 1125, 1125));
      CHECK(M.count("P|1") && M["P|1"].st == 0);
      std::vector<Bar> B2 = mk({{105,104,104.5},{104,100.5,100.8},{103.5,101.6,103.2}}, 1060);
      const Trace a = latchOne(M, seq, "P|1", false, 100, 101, 2.0, true, 1150, 1, inOf(B2, F, &Q, 1300, 1300));   // the box's start moved to 1150
      const Trace b = latchOne(R, sr, "P|1", false, 100, 101, 2.0, true, 1000, 1, inOf(B2, F, &Q, 1300, 1300));
      CHECK(a.st != 0 && a.st == b.st && M["P|1"].st == R["P|1"].st); }
    { // (1.9.1 re-check M) a reloaded order that rested again is a normal order: a same-second fill then cancel makes no Gone
      Tracker T; T.big = 10; Open o; o.side = 1; o.px = 100; o.size = 40; o.since = 900; o.t0 = 2100; T.reopen(7, o, 2100, 2000);
      T.onEvent(ev(MOD, 1, 100, 41, 7, 2200)); T.onEvent(ev(FILL, 0, 100, 10, 7, 2300)); T.onEvent(ev(DEL, 1, 100, 31, 7, 2300));
      CHECK(T.gones.empty() && T.segs.size() == 1 && T.segs[0].t0 == 2200 && T.segs[0].t1 == 2300); }
    { // B1 a bid placed AFTER the forming candle made its low is not "traded through"
      Tracker T; T.big = 10; T.onEvent(ev(NEW, 1, 100.0, 50, 7, 1100));
      T.tradedThrough(1180, 1000, 99.125, 100.875, 1110); T.tradedThrough(1180, 1000, 99.125, 100.875, 1120);
      CHECK(T.live.count(7) == 1 && T.live[7].thruT == 0 && T.fills.empty()); }
    { // B2 a reopened order never heard of again, then price trades through: ended, NOT 40 lots filled
      Tracker T; T.big = 10; Open o; o.side = 1; o.px = 100.0; o.size = 40; o.since = 1000; o.t0 = 5000; T.reopen(77, o, 5000);
      T.tradedThrough(5640, 5580, 99.5, 101.0, 5600); T.tradedThrough(5640, 5580, 99.5, 101.0, 5606);
      CHECK(sumFills(T) == 0 && T.live.empty() && T.unconfThrough == 1 && T.segs.empty()); }
    { // B3 / M1 partial fill leaves the order under BIG: the rest's fills still count (15 = 6 + 9)
      Tracker T; T.big = 10; T.onEvent(ev(NEW, 1, 100.0, 15, 9, 1000));
      T.onEvent(ev(FILL, 0, 100.0, 6, 9, 1100)); T.onEvent(ev(MOD, 1, 100.0, 9, 9, 1100));
      T.onEvent(ev(FILL, 0, 100.0, 9, 9, 1105)); T.onEvent(ev(DEL, 1, 100.0, 9, 9, 1105));
      CHECK(sumFills(T) == 15 && T.pulls.empty() && T.live.empty()); }
    { // B4 / M2 an untouched big order resting 8 h+ is kept; its FILL counts
      Tracker T; T.big = 10; T.onEvent(ev(NEW, 1, 100.0, 50, 5, 1000)); T.dropStale(1000 + MAX_AGE_S + 60);
      T.onEvent(ev(FILL, 0, 100.0, 50, 5, 1000 + MAX_AGE_S + 120)); CHECK(sumFills(T) == 50); }
    { // B5 the breaking candle's fills stamped seconds after its close still count
      std::vector<Bar> B = mk({{105,104,104.5},{104,99.5,99.6},{100,99,99.4}}, 1060);
      std::vector<Fill> F; Fill f; f.t = 1125; f.side = 1; f.px = 100.25; f.lots = 120; F.push_back(f);
      const Trace t = judge(B, 100, 101, true, 1000, F, 1300, 1); CHECK(t.st == 'B' && t.filled == 120); }
    { // B6 / H3 no letter before the feed is read past the deciding candle; then B 80
      std::vector<Bar> B = mk({{105,104,104.5},{104,99.5,99.6}}, 1060); std::vector<Fill> F; std::map<std::string, Latch> M; long long seq = 0;
      Trace t = latchOne(M, seq, "P|3", false, 100, 101, 2.4, true, 1000, 1, inOf(B, F, nullptr, 1121, 1121));
      CHECK(!t.st && M.count("P|3") && M["P|3"].st == 0);                              // touched, waiting
      t = latchOne(M, seq, "P|3", false, 100, 101, 2.4, true, 1000, 1, inOf(B, F, nullptr, 1126, 1126, true));
      CHECK(!t.st);                                                                     // capped (unread events): still waiting
      Fill f; f.t = 1110; f.side = 1; f.px = 100.5; f.lots = 80; F.push_back(f);
      t = latchOne(M, seq, "P|3", false, 100, 101, 2.4, true, 1000, 1, inOf(B, F, nullptr, 1126, 1126));
      CHECK(t.st == 'B' && t.filled == 80 && t.ratio == 2.4); }
    { // a P latched, its fills read late (inside one candle after the break): becomes B
      std::vector<Bar> B = mk({{105,104,104.5},{104,99.5,99.6},{100,99,99.4}}, 1060); std::vector<Fill> F; std::map<std::string, Latch> M; long long seq = 0;
      Trace t = latchOne(M, seq, "P|1", false, 100, 101, 2.0, true, 1000, 1, inOf(B, F, nullptr, 1130, 1130)); CHECK(t.st == 'P');
      Fill f; f.t = 1118; f.side = 1; f.px = 100.5; f.lots = 33; F.push_back(f);
      recheckLatches(M, inOf(B, F, nullptr, 1150, 1150)); CHECK(M["P|1"].st == 'B' && M["P|1"].filled == 33); }
    { // B7 / M5 a box whose ratio sinks under 1.5x while price sits in it is still decided - and "mostly pulled" = P with both numbers
      Tracker T; T.big = 10;
      for (int b = 0; b < 3; ++b) T.onEvent(ev(NEW, 1, 100.5 + b, 100, 10 + b, 970));
      T.onEvent(ev(NEW, 1, 103.5, 200, 20, 970));
      T.onEvent(ev(FILL, 0, 103.5, 50, 20, 1600)); T.onEvent(ev(DEL, 1, 103.5, 150, 20, 1600));
      T.sortSegs();
      std::vector<std::array<double,3> > v; v.push_back({111,105,110});
      for (int k = 0; k < 9; ++k) v.push_back({110,105,106});
      v.push_back({104.5,103.2,103.6});
      for (int k = 0; k < 19; ++k) v.push_back({103.9,103.1,103.5});
      v.push_back({103.4,102.2,102.4});
      std::vector<Bar> B = mk(v, 1000);
      std::map<std::string, Latch> M; long long seq = 0; Trace t; double r0 = 0, r1 = 0;
      for (long long now = 1610; now <= 2810; now += 120) { const Profile P = build(T, 100, 900, 112, 1000, B, now, std::set<long long>()); if (now == 1610) r0 = P.ratio[3]; r1 = P.ratio[3];
          t = latchOne(M, seq, "P|3", false, P.boxLo(3), P.boxHi(3), P.ratio[3], true, P.w0, 1, inOf(B, T.fills, &T.pulls, now, now)); }
      CHECK(r0 >= SHOW_X && r1 == r0);   // (LiqProfile 1.9.0) peak lots: the box keeps its peak after the order left (lots x seconds decayed)
      CHECK(t.st == 'P' && t.filled == 50 && t.pulled == 150 && t.ratio == r0); }   // the ratio when it was first shown
    { // replay finding 3: B / A only when lots taken >= lots pulled
      std::vector<Bar> B = mk({{105,104,104.5},{104,99.5,99.6}}, 1060);
      std::vector<Fill> F, Q; Fill f; f.t = 1100; f.side = 1; f.px = 100.5; f.lots = 212; F.push_back(f); f.lots = 890; f.t = 1090; Q.push_back(f);
      const Trace p = judge(B, 100, 101, true, 1000, F, 1300, 1, &Q); CHECK(p.st == 'P' && p.filled == 212 && p.pulled == 890);
      Q[0].lots = 100; const Trace b = judge(B, 100, 101, true, 1000, F, 1300, 1, &Q); CHECK(b.st == 'B' && b.pulled == 100);
      Q[0].lots = 890; Q[0].to = 100.75; const Trace m = judge(B, 100, 101, true, 1000, F, 1300, 1, &Q); CHECK(m.st == 'B' && m.pulled == 0); }   // moved inside the box: not a pull
    { // replay finding 2: the feed dark over the test -> '?', never a made-up letter; a pullback '?' is kept, a target '?' is not
      std::vector<Bar> B = mk({{105,104,104.5},{104,99.5,99.6}}, 1060); std::vector<Fill> F; std::set<long long> h; h.insert(1000 / 60);   // minutes 17, 18 missing
      std::map<std::string, Latch> M; long long seq = 0;
      Trace t = latchOne(M, seq, "P|2", false, 100, 101, 2.0, true, 1000, 1, inOf(B, F, nullptr, 1200, 1200, false, &h)); CHECK(t.st == '?' && M["P|2"].st == '?');
      t = latchOne(M, seq, "T|2", true, 100, 101, 2.0, true, 1000, 1, inOf(B, F, nullptr, 1200, 1200, false, &h)); CHECK(t.st == '?' && !M.count("T|2"));
      for (long long m = 0; m < 100; ++m) h.insert(m);
      t = latchOne(M, seq, "P|4", false, 100, 101, 2.0, true, 1000, 1, inOf(B, F, nullptr, 1200, 1200, false, &h)); CHECK(t.st == 'P'); }
    { // held then broken with fills = B with the lots (from the touch to the breaking candle)
      std::vector<Bar> B = mk({{105,104,104.5},{104,100.5,101.5},{103,101.2,102.5},{102.5,101.5,101.8},{101.8,99.2,99.4}}, 1060);
      std::vector<Fill> F; std::map<std::string, Latch> M; long long seq = 0;
      Trace t = latchOne(M, seq, "P|3", false, 100, 101, 2.0, true, 1000, 1, inOf(B, F, nullptr, 1180, 1180)); CHECK(t.st == 'H' && t.filled == 0);
      Fill f; f.t = 1290; f.side = 1; f.px = 100.5; f.lots = 210; F.push_back(f);
      recheckLatches(M, inOf(B, F, nullptr, 1302, 1302)); CHECK(M["P|3"].st == 'H');   // the break's fills may not be read yet (< +5 s)
      recheckLatches(M, inOf(B, F, nullptr, 1400, 1400)); CHECK(M["P|3"].st == 'B' && M["P|3"].filled == 210 && M["P|3"].tBar == 1300);
      t = latchOne(M, seq, "P|3", false, 100, 101, 0.5, true, 1000, 1, inOf(B, F, nullptr, 1400, 1400)); CHECK(t.st == 'B' && t.ratio == 2.0); }
    { // an H whose turn candle's fills are read late -> A
      std::vector<Bar> B = mk({{105,104,104.5},{104,100.25,101.6}}, 1060); std::vector<Fill> F; std::map<std::string, Latch> M; long long seq = 0;
      latchOne(M, seq, "P|5", false, 100, 101, 2.0, true, 1000, 1, inOf(B, F, nullptr, 1130, 1130)); CHECK(M["P|5"].st == 'H');
      Fill f; f.t = 1112; f.side = 1; f.px = 100.5; f.lots = 20; F.push_back(f);
      recheckLatches(M, inOf(B, F, nullptr, 1140, 1140)); CHECK(M["P|5"].st == 'A' && M["P|5"].filled == 20); }
    { // OK2 pulled before price came = P (the pull is recorded)
      Tracker T; T.big = 10; T.onEvent(ev(NEW, 1, 100.5, 60, 1, 900)); T.onEvent(ev(DEL, 1, 100.5, 60, 1, 1090));
      std::vector<Bar> B = mk({{105,104,104.5},{104,101.5,102},{102,99,99.3}}, 1060);
      const Trace t = judge(B, 100, 101, true, 1000, T.fills, 1300, 1, &T.pulls);
      CHECK(t.st == 'P' && T.pulls.size() == 1 && t.pulled == 60 && sumFills(T) == 0); }
    { // OK3 partial fill then refill: A 20, the order still tracked at 60 with its rest clock
      Tracker T; T.big = 10; T.onEvent(ev(NEW, 1, 100.5, 60, 1, 900));
      T.onEvent(ev(FILL, 0, 100.5, 20, 1, 1100)); T.onEvent(ev(MOD, 1, 100.5, 40, 1, 1100)); T.onEvent(ev(MOD, 1, 100.5, 60, 1, 1105));
      std::vector<Bar> B = mk({{105,104,104.5},{104,100.25,101.6}}, 1060);
      const Trace t = judge(B, 100, 101, true, 1000, T.fills, 1300, 1, &T.pulls);
      CHECK(t.st == 'A' && t.filled == 20 && T.live.count(1) && T.live[1].size == 60 && T.live[1].since == 900 && T.pulls.empty()); }
    { // OK5 restart: the day file reloads to the same judgement; Q lines round-trip; a reopened order's DEL is matched
      Tracker T; T.big = 10; T.onEvent(ev(NEW, 1, 100.5, 60, 1, 900)); T.onEvent(ev(FILL, 0, 100.5, 60, 1, 1100));
      T.onEvent(ev(NEW, 1, 99.5, 30, 2, 950)); T.onEvent(ev(NEW, 1, 100.75, 40, 3, 950)); T.onEvent(ev(DEL, 1, 100.75, 40, 3, 1095));
      T.closeOpenPieces(1150); std::vector<std::string> lines = T.out; T.openLines(1150, lines);
      Tracker R; R.big = 10; Seg s; Fill f; long long h = 0, oid = 0, sv = 0; int k = 0; Open op;
      for (const std::string& l : lines) if (parseLine(l, s, f, h, k, &oid, &op, &sv)) { if (k == 1) R.addSeg(s, false); else if (k == 2) R.addFill(f, false); else if (k == 5) R.addPull(f.t, f.side, f.px, f.lots, f.to, false); else if (k == 4) { op.t0 = 1200; R.reopen(oid, op, 1200); } }
      std::vector<Bar> B = mk({{105,104,104.5},{104,100.25,101.6}}, 1060);
      const Trace a = judge(B, 100, 101, true, 1000, T.fills, 1300, 1, &T.pulls), b = judge(B, 100, 101, true, 1000, R.fills, 1300, 1, &R.pulls);
      R.onEvent(ev(DEL, 1, 99.5, 30, 2, 1250));
      CHECK(a.st == b.st && a.filled == b.filled && a.pulled == b.pulled && b.pulled == 40 && R.live.empty() && R.pulls.size() == 2); }
    { // OK6 a fill then traded through of the same order never double counts
      Tracker T; T.big = 10; T.onEvent(ev(NEW, 1, 100.0, 50, 3, 1000)); T.onEvent(ev(FILL, 0, 100.0, 50, 3, 1100)); T.onEvent(ev(DEL, 1, 100.0, 50, 3, 1100));
      T.tradedThrough(1120, 1060, 99.5, 101, 1110); T.tradedThrough(1120, 1060, 99.5, 101, 1116);
      CHECK(sumFills(T) == 50 && T.through == 0 && T.pulls.empty()); }
    { // OK7 Cob box edge (lo, hi]: 108 belongs to box 107-108 only - fills and pulls alike
      std::vector<Fill> F; Fill f; f.t = 100; f.side = 0; f.px = 108.0; f.lots = 9; F.push_back(f);
      CHECK(fillsIn(F, 0, 107, 108, 0, 200, -1) == 9 && fillsIn(F, 0, 108, 109, 0, 200, -1) == 0 && pullsIn(F, 0, 107, 108, 0, 200, -1) == 9 && pullsIn(F, 0, 108, 109, 0, 200, -1) == 0); }
    { // touched, undecided, then its wave was replaced (latchOne never called again): recheck decides it from its own touch candle
      std::vector<Bar> B = mk({{105,104,104.5},{104,100.5,100.8},{101,100.2,100.6},{100.8,99.2,99.4}}, 1060); std::vector<Fill> F, Q; std::map<std::string, Latch> M; long long seq = 0;
      latchOne(M, seq, "P|6", false, 100, 101, 2.0, true, 1000, 1, inOf(B, F, &Q, 1125, 1125)); CHECK(M["P|6"].st == 0);
      Fill f; f.t = 1200; f.side = 1; f.px = 100.25; f.lots = 70; F.push_back(f);
      recheckLatches(M, inOf(B, F, &Q, 1250, 1250)); CHECK(M["P|6"].st == 'B' && M["P|6"].filled == 70 && M["P|6"].tBar == 1240);
      latchOne(M, seq, "T|6", true, 100, 101, 2.0, true, 1000, 1, inOf(B, F, &Q, 1125, 1125)); CHECK(M.count("T|6"));
      recheckLatches(M, inOf(B, F, &Q, 1250, 1250)); CHECK(!M.count("T|6")); }   // a target the run went through is not kept
    { // review M2: a hidden chart's queued events keep their own (past) stamps, in order; a garbage / future stamp falls back to the chart's time
      CHECK(eventTime(1000, 1300, 900) == 1000 && eventTime(1001, 1300, 1000) == 1001 && eventTime(990, 1300, 1000) == 1300 && eventTime(5000, 1300, 1000) == 1300);
      CHECK(eventTime(1300 - 7 * 3600, 1300, 0) == 1300); }   // over 6 h old: not trusted
    { // review L3: a partial fill inside the candle does not reset the traded-through baseline
      Tracker T; T.big = 10; T.onEvent(ev(NEW, 1, 100.0, 50, 9, 900)); T.onEvent(ev(FILL, 0, 100.0, 10, 9, 1050));
      T.tradedThrough(1100, 1000, 99.5, 101, 1060); CHECK(T.live.count(9) && T.live[9].thruT == 1060); }
    { // review M1: an ended order's late DEL = pulled; a same-price MOD = it is still there (tracked again); a new-price MOD = pulled + re-tracked
      Tracker T; T.big = 10; T.onEvent(ev(NEW, 1, 100.0, 50, 1, 900)); T.onEvent(ev(NEW, 1, 100.0, 40, 2, 900)); T.onEvent(ev(NEW, 1, 100.0, 30, 3, 900));
      T.tradedThrough(1100, 1000, 99.5, 101, 1060); T.tradedThrough(1100, 1000, 99.5, 101, 1066); CHECK(T.live.empty() && T.ended.size() == 3);
      T.onEvent(ev(DEL, 1, 100.0, 50, 1, 1080)); CHECK(T.pulls.size() == 1 && T.pulls[0].lots == 50 && T.lateDels == 1 && !T.ended.count(1));
      T.onEvent(ev(MOD, 1, 100.0, 35, 2, 1090)); CHECK(T.live.count(2) && T.live[2].size == 35 && T.live[2].t0 == 1090 && T.live[2].since == 900);
      T.onEvent(ev(MOD, 1, 98.0, 30, 3, 1095)); CHECK(T.pulls.size() == 2 && T.pulls[1].lots == 30 && T.live.count(3) && T.live[3].px == 98.0);
      T.onEvent(ev(NEW, 1, 101.0, 20, 4, 1096)); T.tradedThrough(1280, 1100, 100.5, 102, 1150); T.tradedThrough(1280, 1100, 100.5, 102, 1160);
      T.onEvent(ev(FILL, 0, 101.0, 20, 4, 1150 + ENDED_S + 5)); CHECK(T.lateFills == 0 && !T.ended.count(4)); }   // too late: not booked, forgotten
    { // latch cap: never more than LATCH_CAP, the oldest goes
      std::vector<Bar> B = mk({{105,104,104.5},{104,99.5,99.6}}, 1060); std::vector<Fill> F; std::map<std::string, Latch> M; long long seq = 0;
      for (size_t i = 0; i < LATCH_CAP + 20; ++i) latchOne(M, seq, "K" + std::to_string(i), false, 100, 101, 2.0, true, 1000, 1, inOf(B, F, nullptr, 1200, 1200));
      CHECK(M.size() == LATCH_CAP && !M.count("K0") && M.count("K" + std::to_string(LATCH_CAP + 19))); }
    std::printf("%s: %d checks, %d failed\n", fails ? "FAIL" : "ALL PASS", n, fails);
    return fails ? 1 : 0;
}
