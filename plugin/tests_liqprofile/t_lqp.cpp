// t_lqp.cpp - LiqProfileLogic.h tests (g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -I.. t_lqp.cpp)
#include "../LiqProfileLogic.h"
#include <cstdio>
#include <algorithm>
#include <array>
static int fails = 0, n = 0;
#define CHECK(c) do { ++n; if (!(c)) { ++fails; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
static lqp::Ev ev(int a, int side, double px, long long sz, long long id, long long t) { lqp::Ev e; e.action = a; e.side = side; e.px = px; e.size = sz; e.id = id; e.t = t; return e; }
static std::vector<lqp::Bar> bars(double h, double l, int k = 40) { std::vector<lqp::Bar> B; for (int i = 0; i < k; ++i) { lqp::Bar x; x.t = 900 + i * 60; x.h = h; x.l = l; x.c = (h + l) / 2; B.push_back(x);   /* (1.15.0) a close: the windows end at a CLOSE past the origin */ } return B; }
static std::set<long long> heartAll() { std::set<long long> h; for (long long m = 0; m <= 5000 / 60; ++m) h.insert(m); return h; }
int main() {
    using namespace lqp;
    CHECK(bigLotsFor("ES") == 25 && bigLotsFor("NQ") == 5 && bigLotsFor("EU") == 20 && bigLotsFor("XX") == 10);
    // --- basic life: small ignored, short pull not counted, fill keeps the rest clock
    Tracker T; T.big = 10;
    T.onEvent(ev(NEW, 1, 100.0, 12, 1, 1000));
    T.onEvent(ev(NEW, 1, 100.0, 5, 2, 1000));
    T.onEvent(ev(NEW, 1, 101.0, 15, 3, 1000));
    T.onEvent(ev(DEL, 1, 101.0, 15, 3, 1010));          // pulled after 10 s: never counted
    CHECK(T.live.size() == 1 && T.segs.empty() && T.dropShort == 1);
    T.onEvent(ev(FILL, 0, 100.0, 1, 1, 1100));          // 1 lot filled: piece 1000-1100 x12, 11 left >= big: keeps resting
    CHECK(T.segs.size() == 1 && T.segs[0].size == 12 && T.segs[0].since == 1000 && T.fills.size() == 1 && T.live.count(1) && T.live[1].size == 11 && T.live[1].since == 1000);
    T.onEvent(ev(MOD, 1, 100.0, 11, 1, 1100));          // IRT's MOD to the rest after a fill: nothing changes
    CHECK(T.segs.size() == 1 && T.live[1].t0 == 1100);
    T.onEvent(ev(FILL, 0, 100.0, 2, 1, 1110));          // 9 left < big: no longer counted as resting, (1.4.0) followed for its fills
    CHECK(T.segs.size() == 2 && T.live.size() == 1 && T.live[1].remnant);
    T.onEvent(ev(FILL, 0, 100.0, 9, 1, 1120));          // (1.4.0, review M1) the remainder's fills count too
    CHECK(T.fills.size() == 3 && T.fills[2].lots == 9 && T.live.empty() && T.segs.size() == 2);
    // --- review #1: a 100-lot bid hit for 1 lot every 10 s for 615 s keeps counting (was 0 lot-seconds)
    Tracker H; H.big = 10;
    H.onEvent(ev(NEW, 1, 200.0, 100, 7, 1000));
    long long sz = 100; for (long long t = 1010; t <= 1615; t += 10) { H.onEvent(ev(FILL, 0, 200.0, 1, 7, t)); --sz; H.onEvent(ev(MOD, 1, 200.0, sz, 7, t)); }
    { Profile P = build(H, 199.0, 900, 211.0, 1000, bars(212, 205), 1615, heartAll());
      double ls = 0; for (int i = 0; i <= ZONE_TOP; ++i) ls += P.lots[i];
      CHECK(P.ok && ls == 97 && P.filled[1] == 61); }   // (1.9.0) PEAK lots: counted from 1030 (30 s rest), when 97 were left (was ~ (1615-1030) x ~70 lots x s)
    // --- iceberg size MODs at the same price keep the clock; a new price restarts it
    Tracker I; I.big = 10;
    I.onEvent(ev(NEW, 1, 50.0, 20, 9, 0 + 1000));
    I.onEvent(ev(MOD, 1, 50.0, 25, 9, 1020));          // size up after 20 s: same price, clock keeps 1000
    CHECK(I.live[9].since == 1000 && I.segs.empty());  // the first 20 s piece cannot count (under 30 s at the price by 1020)
    I.onEvent(ev(MOD, 1, 49.0, 25, 9, 1100));          // moved: piece 1020-1100 counted, since restarts at 1100
    CHECK(I.segs.size() == 1 && I.segs[0].t0 == 1020 && I.segs[0].since == 1000 && I.live[9].since == 1100);
    I.onEvent(ev(MOD, 1, 49.0, 3, 9, 1200));           // under big: no longer resting, (1.4.0) followed; 22 lots cut = pulled
    CHECK(I.live.size() == 1 && I.live[9].remnant && I.segs.size() == 2 && !I.pulls.empty() && I.pulls.back().lots == 22);
    I.onEvent(ev(DEL, 1, 49.0, 3, 9, 1210)); CHECK(I.live.empty() && I.segs.size() == 2);   // a followed remainder's DEL is not a pull
    // --- unseen order MODded to big is tracked; garbage counted
    Tracker U; U.big = 10; U.onEvent(ev(MOD, 0, 102.0, 30, 11, 1300)); CHECK(U.live.count(11) && U.live[11].side == 0);
    U.onEvent(ev(7, 1, 100, 1, 1, 1)); CHECK(U.bad == 1);
    // --- review #3: traded through / stale / silence
    Tracker Z; Z.big = 10; Z.onEvent(ev(NEW, 1, 100.0, 50, 1, 1000)); Z.onEvent(ev(NEW, 0, 110.0, 50, 2, 1000));
    Z.tradedThrough(1100, 1000, 100.5, 109.5, 1100); CHECK(Z.live.size() == 2);
    Z.tradedThrough(1100, 1000, 99.75, 109.5, 1100); CHECK(Z.live.size() == 2 && Z.live[1].thruT == 1100);   // (1.4.0) waits for its own FILL / DEL
    Z.tradedThrough(1100, 1000, 99.75, 109.5, 1104); CHECK(Z.live.size() == 2);
    Z.tradedThrough(1100, 1000, 99.75, 109.5, 1105); CHECK(Z.live.size() == 1 && Z.live.count(2) && Z.through == 1 && Z.segs.size() == 1 && Z.segs[0].t1 == 1100);
    // (1.4.0, the exchange replay) traded through = ENDED, never booked as filled: no fill, no F line
    CHECK(Z.fills.empty() && Z.throughLots == 50); { bool fl = false; for (const auto& l : Z.out) if (l.rfind("F|", 0) == 0) fl = true; CHECK(!fl); }
    { // a support box judged: touched, closed through, nothing filled -> P (was B with invented lots in 1.3.5)
      std::vector<Bar> Bb; Bar x; x.t = 1080; x.h = 102; x.l = 100.6; x.c = 101; Bb.push_back(x);
      x.t = 1140; x.h = 101; x.l = 99.5; x.c = 99.6; Bb.push_back(x);
      const Trace tr = judge(Bb, 99.9, 100.5, true, 1000, Z.fills, 1200, 1); CHECK(tr.st == 'P' && tr.filled == 0); }
    { // its real FILL inside the grace is booked and the order ends there; nothing is ended twice
      Tracker Y; Y.big = 10; Y.onEvent(ev(NEW, 1, 100.0, 50, 5, 1000));
      Y.tradedThrough(1100, 1000, 99.75, 120, 1100); Y.onEvent(ev(FILL, 1, 100.0, 50, 5, 1101)); Y.tradedThrough(1100, 1000, 99.75, 120, 1106);
      CHECK(Y.live.empty() && Y.through == 0 && Y.fills.size() == 1 && Y.fills[0].lots == 50);
      // capped (events unread): nothing is decided
      Tracker Y2; Y2.big = 10; Y2.onEvent(ev(NEW, 1, 100.0, 50, 6, 1000)); Y2.tradedThrough(1100, 1000, 99.0, 120, 1100, true); CHECK(Y2.live[6].thruT == 0);
      // placed INSIDE the candle: only a new low past the candle's range when first seen counts
      Tracker Y3; Y3.big = 10; Y3.onEvent(ev(NEW, 1, 100.0, 50, 7, 1050));
      Y3.tradedThrough(1100, 1000, 99.5, 120, 1060); CHECK(Y3.live[7].thruT == 0);
      Y3.tradedThrough(1100, 1000, 99.5, 120, 1070); CHECK(Y3.live[7].thruT == 0);
      Y3.tradedThrough(1100, 1000, 99.25, 120, 1080); CHECK(Y3.live[7].thruT == 1080);
      // a move to a new price clears the mark
      Y3.onEvent(ev(MOD, 1, 98.0, 50, 7, 1081)); CHECK(Y3.live[7].thruT == 0); }
    Z.dropStale(1000 + MAX_AGE_S + 10); CHECK(Z.live.size() == 1 && Z.stale == 0);   // (1.4.0) a quiet confirmed order is kept
    Z.onEvent(ev(NEW, 1, 90.0, 50, 3, 2000)); Z.endAll(2100); CHECK(Z.live.empty());
    // --- review #10: the cap evicts the oldest only
    Tracker C; C.big = 1; for (long long i = 0; i < (long long)LIVE_CAP; ++i) C.onEvent(ev(NEW, 1, 100.0, 5, i, 1000 + i));
    C.onEvent(ev(NEW, 1, 100.0, 5, 999999, 900000)); CHECK(C.live.size() == LIVE_CAP && !C.live.count(0) && C.live.count(1) && C.evicted == 1);
    // --- records round-trip (S with since, old 5-field S, F, H, O)
    Seg s; Fill f; long long h = 0, oid = 0, saved = 0; int k = 0; Open op;
    CHECK(parseLine(Tracker::segLine(T.segs[0]), s, f, h, k) && k == 1 && s.t0 == 1000 && s.t1 == 1100 && s.since == 1000 && s.px == 100.0 && s.size == 12);
    CHECK(parseLine("S|1000|1100|1|100|12", s, f, h, k) && k == 1 && s.since == 1000 - MIN_REST_S);
    CHECK(parseLine("F|1100|1|100|4", s, f, h, k) && k == 2 && f.lots == 4);
    CHECK(parseLine("H|600", s, f, h, k) && k == 3 && h == 600);
    CHECK(!parseLine("S|5|4|1|100|3", s, f, h, k) && !parseLine("S|5|9|2|100|3", s, f, h, k) && !parseLine("garbage", s, f, h, k) && !parseLine("S|5|9|1|100|3|", s, f, h, k));
    // --- review #2: open orders saved at an unload and taken back
    Tracker R; R.big = 10; R.onEvent(ev(NEW, 1, 100.0, 40, 77, 1000));
    R.closeOpenPieces(2000); std::vector<std::string> lines; R.openLines(2000, lines);
    CHECK(R.segs.size() == 1 && R.segs[0].t1 == 2000 && lines.size() == 1);
    CHECK(parseLine(lines[0], s, f, h, k, &oid, &op, &saved) && k == 4 && oid == 77 && saved == 2000 && op.since == 1000 && op.size == 40 && op.side == 1);
    // (1.4.0) taken back UNCONFIRMED: no resting time until the exchange speaks of it; a DEL as its first event is a pull, no piece
    Tracker R2; R2.big = 10; op.t0 = 2100; R2.reopen(oid, op, 2100); CHECK(!R2.live[oid].conf);
    R2.onEvent(ev(DEL, 1, 100.0, 40, 77, 2500)); CHECK(R2.segs.empty() && R2.live.empty() && R2.pulls.size() == 1 && R2.pulls[0].lots == 40);
    Tracker R3; R3.big = 10; R3.reopen(oid, op, 2100); R3.onEvent(ev(MOD, 1, 100.0, 40, 77, 2500)); R3.onEvent(ev(DEL, 1, 100.0, 40, 77, 2600));
    CHECK(R3.segs.size() == 1 && R3.segs[0].t0 == 2500 && R3.segs[0].t1 == 2600);   // counted from the confirming event
    Tracker R4; R4.big = 10; R4.reopen(oid, op, 2100); R4.dropStale(2100 + UNCONF_S - 1); CHECK(R4.live.size() == 1); R4.dropStale(2100 + UNCONF_S + 1); CHECK(R4.live.empty() && R4.stale == 1);
    // (1.9.1) a reloaded order's end is marked: heard of and gone before resting again = a Gone at that event (recorded); never heard of = unseen
    // at its last known time (the unload, not recorded); one that rested again ends as a normal piece (no Gone)
    CHECK(R2.gones.size() == 1 && R2.gones[0].t == 2500 && !R2.gones[0].unseen && R2.gones[0].size == 40 && R2.gones[0].px == 100.0
          && std::count(R2.out.begin(), R2.out.end(), std::string("G|2500|1|100|40|0")) == 1);
    CHECK(R3.gones.empty());
    CHECK(R4.gones.size() == 1 && R4.gones[0].unseen && R4.gones[0].t == op.t0 && R4.out.empty());   // saved not given: its t0
    { Tracker R6; R6.big = 10; R6.reopen(oid, op, 2100, 2000); R6.dropStale(2100 + UNCONF_S + 1); CHECK(R6.gones.size() == 1 && R6.gones[0].t == 2000 && R6.gones[0].unseen); }
    { Tracker R7; R7.big = 10; R7.reopen(oid, op, 2100, 2000); R7.onEvent(ev(FILL, 1, 100.0, 40, 77, 2300));
      CHECK(R7.segs.empty() && R7.gones.size() == 1 && R7.gones[0].t == 2300 && R7.fills.size() == 1 && R7.fills[0].lots == 40); }
    { Tracker R8; R8.big = 10; R8.reopen(oid, op, 2100, 2000); R8.onEvent(ev(FILL, 1, 100.0, 35, 77, 2300));   // filled under big: counting ends there
      CHECK(R8.gones.size() == 1 && R8.gones[0].t == 2300 && R8.live.count(oid) && R8.live[oid].remnant); }
    { Tracker R9; R9.big = 10; R9.reopen(oid, op, 2100, 2000); R9.onEvent(ev(MOD, 1, 101.0, 40, 77, 2300));    // moved: a Gone at the old price; a normal order after
      CHECK(R9.gones.size() == 1 && R9.gones[0].px == 100.0 && R9.live[oid].rT == 0); R9.onEvent(ev(DEL, 1, 101.0, 40, 77, 2310)); CHECK(R9.gones.size() == 1); }
    { Tracker Rt; Rt.big = 10; Rt.reopen(oid, op, 2100, 2000);   // traded through while unconfirmed: a Gone at the candle that went through
      Rt.tradedThrough(2220, 2160, 99.5, 100.5, 2220); Rt.tradedThrough(2400, 2340, 99.5, 100.5, 2400);
      CHECK(Rt.live.empty() && Rt.gones.size() == 1 && Rt.gones[0].t == 2220 && !Rt.gones[0].unseen); }
    { Gone gn; CHECK(parseLine("G|2500|1|100|40|0", s, f, h, k, nullptr, nullptr, nullptr, &gn) && k == 7 && gn.t == 2500 && gn.side == 1 && gn.px == 100.0 && gn.size == 40 && !gn.unseen);
      CHECK(!parseLine("G|2500|2|100|40|0", s, f, h, k, nullptr, nullptr, nullptr, &gn) && !parseLine("G|2500|1|100|0|0", s, f, h, k) && !parseLine("G|2500|1|100|40", s, f, h, k)); }
    // (1.4.0, review M3) the feed went dark: what rested is ended at the last event and unconfirmed until heard of again
    Tracker R5; R5.big = 10; R5.onEvent(ev(NEW, 1, 100.0, 40, 8, 1000)); R5.suspendAll(1500, 3000); CHECK(R5.segs.size() == 1 && R5.segs[0].t1 == 1500 && !R5.live[8].conf);
    R5.onEvent(ev(MOD, 1, 100.0, 40, 8, 3100)); R5.onEvent(ev(DEL, 1, 100.0, 40, 8, 3200)); CHECK(R5.segs.size() == 2 && R5.segs[1].t0 == 3100);
    CHECK(!parseLine("O|1|0|5|5|1|100|3", s, f, h, k, &oid, &op, &saved));
    // --- profile: Rly 100 -> 112 (bs 1), window from t2 = 1000
    Tracker P; P.big = 10;
    auto seg = [&](long long t0, long long t1, int side, double px, long long size) { Seg x; x.t0 = t0; x.t1 = t1; x.since = t0 - 100; x.side = side; x.px = px; x.size = size; P.addSeg(x, false); };
    seg(900, 2000, 1, 100.5, 20); seg(1000, 1500, 1, 103.2, 10); seg(1000, 2000, 0, 101, 99); seg(1000, 2000, 1, 109.5, 99);
    Fill fl; fl.t = 1500; fl.side = 1; fl.px = 103.2; fl.lots = 7; P.addFill(fl, false);
    std::vector<Bar> B = bars(111, 104, 20);
    P.sortSegs();
    Profile Rp = build(P, 100, 800, 112, 1000, B, 2000, heartAll());
    CHECK(Rp.ok && Rp.dir == 1 && Rp.w0 == 1000 && Rp.w1 == 2000 && !Rp.frozen);
    CHECK(Rp.ratio[0] == 5.3 && Rp.ratio[3] == 2.7 && Rp.ratio[1] == 0 && Rp.lpoc == 0 && Rp.shown == 2 && Rp.filled[3] == 7 && Rp.cover > 0.99);   // (1.9.0) peaks 20 / 10 of an average 3.75
    CHECK(Rp.lots[0] == 20 && Rp.lots[3] == 10 && Rp.denom == 3.75 && Rp.norm == 0);
    // the rest clock: a piece whose order reached 30 s at its price only at 1500 counts from 1500
    Tracker Q2; Q2.big = 10; Seg y; y.t0 = 1000; y.t1 = 2000; y.since = 1470; y.side = 1; y.px = 100.5; y.size = 10; Q2.addSeg(y, false);
    Seg y2; y2.t0 = 1000; y2.t1 = 2000; y2.since = 0; y2.side = 1; y2.px = 103.5; y2.size = 10; Q2.addSeg(y2, false);
    { Profile Pq = build(Q2, 100, 800, 112, 1000, B, 2000, heartAll()); CHECK(Pq.ok && Pq.lots[0] == 10 && Pq.lots[3] == 10); }
    { Profile Pq = build(Q2, 100, 800, 112, 1000, B, 1499, heartAll()); CHECK(Pq.ok && Pq.lots[0] == 0 && Pq.lots[3] == 10); }   // (1.9.0) not before its 30 s
    // (1.15.0, Rassul 2026-12-17 "a low is allowed but not a close") a wick through the origin keeps the window; a CLOSE through it freezes it
    { const Bar keep = B[10]; B[10].l = 99.5; { Profile F = build(P, 100, 800, 112, 1000, B, 2000, heartAll()); CHECK(!F.frozen && F.w1 == 2000); }
      B[10].c = 99.75; { Profile F = build(P, 100, 800, 112, 1000, B, 2000, heartAll()); CHECK(F.frozen && F.w1 == B[10].t); }
      B[10] = keep; }
    // review #12: point 2 dragged left of point 1 -> the window starts after both
    { Profile W = build(P, 100, 1200, 112, 1000, B, 2000, heartAll()); CHECK(W.ok && W.w0 == 1200); }
    // Cob down 112 -> 100: offers, origin 112
    Tracker Q; Q.big = 10; { Seg o; o.t0 = 1000; o.t1 = 1600; o.since = 0; o.side = 0; o.px = 111.5; o.size = 10; Q.addSeg(o, false); }
    { Profile Cb = build(Q, 112, 800, 100, 1000, bars(108, 101), 2000, heartAll()); CHECK(Cb.ok && Cb.dir == -1 && Cb.ratio[0] == 8.0 && Cb.lpoc == 0); }
    // box 7 / 8 boundary: 100 + 8 x 1 = 108 is box 8 (outside the zone)
    CHECK(boxOf(107.99, 100, 1, 1) == 7 && boxOf(108.0, 100, 1, 1) == 8 && boxOf(99.9, 100, 1, 1) == -1 && boxOf(112.5, 100, 1, 1) == -1);
    // no window yet / bad input
    CHECK(!build(P, 100, 800, 112, 2000, B, 2000, heartAll()).ok && !build(P, 100, 800, 100, 1000, B, 2000, heartAll()).ok);
    // live (still resting) orders count once they rested 30 s at the price
    Tracker Lv; Lv.big = 10; Lv.onEvent(ev(NEW, 1, 101.5, 10, 5, 1500));
    { Profile Lp = build(Lv, 100, 800, 112, 1000, B, 1520, heartAll()); CHECK(Lp.ok && Lp.shown == 0); }
    { Profile Lp = build(Lv, 100, 800, 112, 1000, B, 1530, heartAll()); CHECK(Lp.ok && Lp.ratio[1] == 0 && Lp.shown == 0); }   // (1.9.0) 30 s at its price, not yet counting
    { Profile Lp = build(Lv, 100, 800, 112, 1000, B, 1531, heartAll()); CHECK(Lp.ok && Lp.ratio[1] == 8.0 && Lp.lpoc == 1 && Lp.lots[1] == 10); }   // (1.9.0) no 2-minute minimum
    { Profile Lp = build(Lv, 100, 800, 112, 1000, B, 1700, heartAll()); CHECK(Lp.ok && Lp.ratio[1] == 8.0 && Lp.lpoc == 1); }
    // (1.9.0) the normal box: the divisor is the bigger of the zone average (1.25) and the normal; 1500 s = 00:25 = the Asia session
    { Tracker Nv = Lv; Nv.normPbAsia = 20; Profile Lp = build(Nv, 100, 800, 112, 1000, B, 1700, heartAll()); CHECK(Lp.ok && Lp.norm == 20 && Lp.denom == 20 && Lp.ratio[1] == 0.5 && Lp.shown == 0 && Lp.lpoc < 0);
      Nv.normPbAsia = 5; Lp = build(Nv, 100, 800, 112, 1000, B, 1700, heartAll()); CHECK(Lp.norm == 5 && Lp.ratio[1] == 2.0 && Lp.lpoc == 1);
      Nv.normPbAsia = 0; Nv.normPbLon = 5; Nv.normPb = 20; Lp = build(Nv, 100, 800, 112, 1000, B, 1700, heartAll()); CHECK(Lp.norm == 0 && Lp.denom == 1.25);   // (review H3) no Asia normal: none - never London's or the day's
      Nv.normPbAsia = 0.5; Lp = build(Nv, 100, 800, 112, 1000, B, 1700, heartAll()); CHECK(Lp.denom == 1.25 && Lp.ratio[1] == 8.0);   // a smaller normal: the zone average
      Nv.normPbAsia = 1000; Lp = build(Nv, 100, 800, 112, 1000, B, 1700, heartAll()); CHECK(Lp.ratio[1] == 0.1 && Lp.big == 1);   // (review M6) real size never reads 0.0x; still the biggest
      Tracker Dv = Lv; Dv.normPb = 20; CHECK(Dv.normAt(9 * 3600, false) == 20 && Dv.normAt(17 * 3600, false) == 0 && Dv.normAt(3 * 3600, false) == 0 && Dv.normAt(9 * 3600, true) == 0); }
    // (1.9.0) the biggest box: always shown (Profile::big), under 1.5x too; a tie = nearer the origin; none without real size
    { CHECK(Rp.big == 0);   // 20 lots at 100.5 vs 10 at 103.2
      Tracker Nv = Lv; Nv.normPbAsia = 20; const Profile Lp = build(Nv, 100, 800, 112, 1000, B, 1700, heartAll()); CHECK(Lp.ratio[1] == 0.5 && Lp.shown == 0 && Lp.big == 1);
      Tracker Tie; Tie.big = 10; { Seg x; x.t0 = 1000; x.t1 = 2000; x.since = 0; x.side = 1; x.px = 104.5; x.size = 10; Tie.addSeg(x, false); x.px = 101.5; Tie.addSeg(x, false); } Tie.sortSegs();
      CHECK(build(Tie, 100, 800, 112, 1000, B, 2000, heartAll()).big == 1);
      Tracker E0; E0.big = 10; CHECK(build(E0, 100, 800, 112, 1000, B, 2000, heartAll()).big == -1);
      // the latch: a forced (biggest) box under 1.5x is latched; a plain one is not
      std::map<std::string, Latch> M; long long seq = 0; std::vector<Bar> Bt = bars(111, 104, 20); Bt[12].l = 101.0; Bt[12].c = 101.5; Bt[13].c = 103; Bt[13].l = 102.5;
      LatchIn in; in.B = &Bt; in.F = &Nv.fills; in.Q = &Nv.pulls; in.now = 2200; in.readT = 2200; in.spb = 60;
      CHECK(latchOne(M, seq, "a", false, 101, 102, 0.5, true, 1000, 1, in).st == 0 && M.empty());
      latchOne(M, seq, "b", false, 101, 102, 0.5, true, 1000, 1, in, true); CHECK(M.count("b") == 1); }
    // (1.9.0) the box rest by session (MIN_BOX_S_ASIA): 60 s -> counts from 1560
    { Tracker Rv = Lv; Rv.boxSAsia = 60; CHECK(Rv.restFor(1500) == 60 && Rv.restFor(9 * 3600) == 30);
      CHECK(build(Rv, 100, 800, 112, 1000, B, 1559, heartAll()).lots[1] == 0 && build(Rv, 100, 800, 112, 1000, B, 1561, heartAll()).lots[1] == 10);
      Rv.boxS = 120; Rv.boxSAsia = 0; CHECK(Rv.restFor(1500) == 30 && Rv.restFor(9 * 3600) == 120);   // (review H3) the day's rest is not Asia's
      Rv.boxS = 10; CHECK(Rv.restFor(9 * 3600) == 30); }   // never under MIN_REST_S
    // (1.9.1 review) a box is tested from when it first held enough to be shown (1.5x the divisor, or its own peak if under) - an earlier
    // small order does not start it; an earlier order big enough does (a 40-lot tested, then more came)
    {   Tracker Fs; Fs.big = 10; Fs.onEvent(ev(NEW, 1, 101.5, 10, 70, 1100)); Fs.onEvent(ev(DEL, 1, 101.5, 10, 70, 1250));   // 10 lots: under 1.5x
        Fs.onEvent(ev(NEW, 1, 101.5, 40, 71, 1500)); Fs.onEvent(ev(DEL, 1, 101.5, 40, 71, 1650));
        Fs.onEvent(ev(NEW, 1, 104.5, 20, 72, 1000)); Fs.onEvent(ev(DEL, 1, 104.5, 20, 72, 1800)); Fs.sortSegs();   // box 4: divisor (40 + 20) / 8 = 7.5, 1.5x = 11.25
        const Profile Ps = build(Fs, 100, 800, 112, 1000, bars(111, 106, 20), 1900, heartAll());
        CHECK(Ps.lots[1] == 40 && Ps.first[1] == 1530 && Ps.lots[4] == 20 && Ps.first[4] == 1030);
        PeakAcc pa; pa.add(10, 50, 5); pa.add(20, 30, 7); pa.add(60, 90, 12); CHECK(pa.peak() == 12 && pa.reachAt(12) == 20 && pa.reachAt(5) == 10 && pa.reachAt(13) == 0); }
    // (1.9.1) a box is tested only from when its first big order started counting (ES Dec 13: "P 3.2x" from a crossing 26 min before its offer)
    {   std::vector<Bar> Bx = bars(111, 106, 20);   // window from t2 = 1000; candles end 960 + 60 k
        Bx[3].l = 101.2; Bx[3].c = 101.5; Bx[4].l = 101.1; Bx[4].c = 100.5;          // price crosses box 1 (101-102) and closes through it at 1140-1200
        Tracker Fb; Fb.big = 10; Fb.onEvent(ev(NEW, 1, 101.5, 20, 71, 1500)); Fb.onEvent(ev(DEL, 1, 101.5, 20, 71, 1650)); Fb.sortSegs();   // the bid comes at 1500
        const Profile Pf = build(Fb, 100, 800, 112, 1000, Bx, 1900, heartAll());
        CHECK(Pf.first[1] == 1530 && Pf.first[0] == 0 && Pf.lots[1] == 20 && Pf.ratio[1] == 8.0);
        std::map<std::string, Latch> M; long long seq = 0; LatchIn in; in.B = &Bx; in.F = &Fb.fills; in.Q = &Fb.pulls; in.now = 1900; in.readT = 1900; in.spb = 60;
        CHECK(latchOne(M, seq, "old", false, 101, 102, Pf.ratio[1], true, Pf.w0, 1, in).st == 'P');                        // judged from the window start: the 1140 crossing (the 1.9.0 bug)
        CHECK(latchOne(M, seq, "new", false, 101, 102, Pf.ratio[1], true, std::max(Pf.w0, Pf.first[1]), 1, in).st == 0 && !M.count("new"));   // from 1530: no test yet
        Bx[12].l = 101.6; Bx[12].c = 101.8; Bx[13].c = 103; Bx[13].l = 102.5;          // a real test after the bid came (1680-1740): held
        CHECK(latchOne(M, seq, "new", false, 101, 102, Pf.ratio[1], true, std::max(Pf.w0, Pf.first[1]), 1, in).st == 'H');
        Targets Tf = buildTargets(Fb, 100, 800, 112, 1000, Bx, 1900); CHECK(Tf.first[0] == 0); }
    // (1.9.0) PEAK lots: two orders one after the other = the bigger, at the same time = the sum; one order's size change is never counted twice
    { Tracker Pk; Pk.big = 10; Pk.minRest = 30;
      Pk.onEvent(ev(NEW, 1, 101.2, 20, 61, 1000)); Pk.onEvent(ev(DEL, 1, 101.2, 20, 61, 1200));
      Pk.onEvent(ev(NEW, 1, 101.6, 15, 62, 1300)); Pk.onEvent(ev(DEL, 1, 101.6, 15, 62, 1500));
      Pk.sortSegs(); CHECK(build(Pk, 100, 800, 112, 1000, B, 1600, heartAll()).lots[1] == 20);
      Pk.onEvent(ev(NEW, 1, 101.4, 12, 63, 1350)); Pk.onEvent(ev(MOD, 1, 101.4, 30, 63, 1450));   // overlaps 62: 15 + 12, then 15 + 30
      Pk.sortSegs(); CHECK(build(Pk, 100, 800, 112, 1000, B, 1600, heartAll()).lots[1] == 45);
      CHECK(build(Pk, 100, 800, 112, 1000, B, 1449, heartAll()).lots[1] == 27);
      PeakAcc a; a.add(10, 20, 5); a.add(20, 30, 7); a.add(15, 25, 1); a.add(30, 30, 99); a.add(5, 4, 99); CHECK(a.peak() == 8); }
    // coverage: half the minutes alive -> 0.5; shut minutes are not counted (review #9)
    { std::set<long long> hh; for (long long m = 1000 / 60; m <= 1500 / 60; ++m) hh.insert(m); Profile Cv = build(P, 100, 800, 112, 1000, B, 2000, hh); CHECK(Cv.cover > 0.4 && Cv.cover < 0.6); }
    // 2026-12-09 (Wednesday) 16:30 = shut, 15:00 = open; Saturday shut; Sunday 16:59 shut, 17:00 open
    { const long long day = 20796;   // days from 1970-01-01 to 2026-12-09
      CHECK(marketShut(day * 1440 + 16 * 60 + 30) && !marketShut(day * 1440 + 15 * 60));
      CHECK(marketShut((day + 3) * 1440 + 600) && marketShut((day + 4) * 1440 + 16 * 60 + 59) && !marketShut((day + 4) * 1440 + 17 * 60)); }
    // sorted pieces: a piece added out of order is sorted before the binary search
    { Tracker So; So.big = 1; Seg a; a.t0 = 100; a.t1 = 5000; a.side = 1; a.px = 100.5; a.size = 5; Seg b2 = a; b2.t1 = 200; b2.t0 = 150; So.addSeg(a, false); So.addSeg(b2, false);
      CHECK(!So.sorted); So.sortSegs(); CHECK(So.sorted && So.segs[0].t1 == 200); }
    // event time: IRT's stamp when near the chart estimate, else the estimate; never backwards
    CHECK(eventTime(1000, 1002, 0) == 1000 && eventTime(500, 1002, 0) == 500 && eventTime(500, 1002 + 7 * 3600, 0) == 1002 + 7 * 3600 && eventTime(1000, 1002, 1001) == 1001);
    // params
    long long big = 10, mr = 30; std::string why;
    CHECK(parseParams("VERSION|1\nMARKET|ES\nBIG_LOTS|40\nMIN_REST_S|20\n", "ES", big, mr, why) && big == 40 && mr == 20);
    {   // (1.5.0, Rassul 2026-12-11 09:11 CT "the only thing that should have changed is the overnight values for the boxes ... because of the session differences")
        long long b2 = 25, r2 = 30, ba = -9, bl = -9; std::string w2;
        CHECK(parseParams("VERSION|1\nMARKET|ES\nBIG_LOTS|25\nMIN_REST_S|30\nBIG_LOTS_ASIA|15\nBIG_LOTS_LON|12\n", "ES", b2, r2, w2, &ba, &bl) && b2 == 25 && ba == 15 && bl == 12);
        ba = -9; bl = -9; CHECK(parseParams("VERSION|1\nMARKET|ES\nBIG_LOTS|25\n", "ES", b2, r2, w2, &ba, &bl) && ba == 0 && bl == 0);   // none in the file: 0
        ba = -9; CHECK(parseParams("VERSION|1\nMARKET|ES\nBIG_LOTS_ASIA|0\nBIG_LOTS_LON|x\n", "ES", b2, r2, w2, &ba, &bl) && ba == 0 && bl == 0);   // bad values ignored
        Tracker S; S.big = 25; S.bigDay = 25; S.bigAsia = 15; S.bigLon = 12; S.openMin = 510;
        const long long D = 1796000000 - (1796000000 % 86400);   // a midnight on the CT clock
        CHECK(S.bySession() && S.bigAt(D + 20 * 3600) == 15 && S.bigAt(D + 1 * 3600) == 15 && S.bigAt(D + 3 * 3600) == 12 && S.bigAt(D + 8 * 3600 + 29 * 60) == 12 && S.bigAt(D + 8 * 3600 + 30 * 60) == 25 && S.bigAt(D + 16 * 3600 + 59 * 60) == 25);
        CHECK(S.bigMin() == 12);
        S.onEvent(ev(NEW, 1, 100.0, 16, 1, D + 20 * 3600));          // Asia: 16 lots >= 15 counts
        S.onEvent(ev(NEW, 1, 100.0, 16, 2, D + 10 * 3600));          // day: 16 lots < 25 does not
        S.onEvent(ev(NEW, 1, 100.0, 13, 3, D + 3 * 3600));           // London: 13 >= 12 counts
        CHECK(S.live.count(1) && !S.live.count(2) && S.live.count(3) && S.big == 12);
        S.onEvent(ev(MOD, 1, 100.0, 14, 1, D + 9 * 3600));           // the Asia order changes size in the day session: 14 < 25, followed only (remnant)
        CHECK(S.live.count(1) && S.live[1].remnant && S.big == 25);
        {   // (review) an overnight-size order resting quietly across the open stops counting at the first day-session event, its piece kept
            Tracker Q; Q.big = 25; Q.bigDay = 25; Q.bigAsia = 15; Q.bigLon = 12; Q.openMin = 510;
            Q.onEvent(ev(NEW, 1, 100.0, 13, 9, D + 7 * 3600));                       // London 07:00: 13 >= 12 counts
            Q.onEvent(ev(NEW, 0, 120.0, 30, 10, D + 8 * 3600 + 40 * 60));          // a day event at 08:40: the 13-lot order is cut at 08:40
            CHECK(Q.live.count(9) && Q.live[9].remnant && Q.segs.size() == 1 && Q.segs[0].t1 == D + 8 * 3600 + 40 * 60 && Q.segs[0].size == 13 && Q.live.count(10) && !Q.live[10].remnant);
            CHECK(Q.bigMinOver(D + 9 * 3600, D + 10 * 3600) == 25 && Q.bigMinOver(D + 7 * 3600, D + 9 * 3600) == 12 && Q.bigMinOver(D + 1 * 3600, D + 1 * 3600 + 600) == 15 && Q.bigMinOver(D, D + 12 * 3600) == 12);
        }
        Tracker O; O.big = 10; CHECK(!O.bySession() && O.bigAt(D + 20 * 3600) == 10 && O.bigMin() == 10);   // no session sizes: as before
        CHECK(rthOpenMin("ES") == 510 && rthOpenMin("CL") == 480 && rthOpenMin("GC") == 440 && rthOpenMin("EU") == 420);
    }
    big = 10; CHECK(!parseParams("VERSION|1\nMARKET|NQ\nBIG_LOTS|40\n", "ES", big, mr, why) && big == 10);
    CHECK(!parseParams("MARKET|ES\nBIG_LOTS|40\n", "ES", big, mr, why));
    big = 10; CHECK(parseParams("VERSION|1\nMARKET|ES\nBIG_LOTS|-3\n", "ES", big, mr, why) && big == 10);
    CHECK(ratioText(2.66) == "2.7x");
    // --- (1.1.0) target boxes: a Rly 100 -> 112 (box 1.0): big OFFERS above 112 out to 120 (8 boxes = 1.67 extension)
    { Tracker G; G.big = 10;
      G.onEvent(ev(NEW, 0, 115.5, 40, 21, 1000));        // box 3 (115-116), rests the whole window
      G.onEvent(ev(NEW, 0, 113.2, 10, 22, 1000));        // box 1, rests 300 s
      G.onEvent(ev(DEL, 0, 113.2, 10, 22, 1300));
      G.onEvent(ev(NEW, 1, 116.0, 50, 23, 1000));        // a BID above: the wrong side for a Rly target, never counted
      G.onEvent(ev(NEW, 0, 125.0, 50, 24, 1000));        // beyond 1.67: never counted
      Targets T = buildTargets(G, 100.0, 900, 112.0, 1000, bars(111, 104), 1900);
      CHECK(T.ok && T.dir == 1 && T.bs == 1.0 && !T.frozen);
      const int b3 = (int)std::floor((115.5 - 112.0) / T.bs), b1 = (int)std::floor((113.2 - 112.0) / T.bs);
      CHECK(T.lots[b3] == 40 && T.lots[b1] == 10 && T.top == b3 && T.ratio[b3] >= SHOW_X && T.ratio[b1] < T.ratio[b3]);   // (1.9.0) peak lots
      double tot = 0; for (int i = 0; i < TGT_BOXES; ++i) tot += T.lots[i];
      CHECK(tot == T.lots[b3] + T.lots[b1] && T.denom == 6.25 && T.ratio[b3] == 6.4);
      CHECK(T.big == b3);
      { Tracker Gn = G; Gn.normTgAsia = 50; Targets N = buildTargets(Gn, 100.0, 900, 112.0, 1000, bars(111, 104), 1900); CHECK(N.ok && N.denom == 50 && N.ratio[b3] == 0.8 && N.shown == 0 && N.top < 0 && N.big == b3);
        Gn.normPbAsia = 1; N = buildTargets(Gn, 100.0, 900, 112.0, 1000, bars(111, 104), 1900); CHECK(N.denom == 50); }   // the target normal, not the pullback one
      CHECK(std::fabs(Targets::extOf(0) - (1.0 + 0.5 / 12)) < 1e-9 && std::fabs(Targets::extOf(TGT_BOXES - 1) - (1.0 + 7.5 / 12)) < 1e-9);
      CHECK(T.boxLo(0) == 112.0 && T.boxHi(0) == 113.0);
      CHECK(T.boxOf(112.0) == 0 && T.boxOf(113.0) == 1 && T.boxOf(111.9) == -1 && T.boxOf(120.0) == -1);
      // the pullback trades below the origin: frozen at that bar (the target window ends there)
      { std::vector<Bar> R = bars(111, 104); R[7].h = 112.5;          // (review) the run past point 2 starts: the boxes stop there
        Targets Q = buildTargets(G, 100.0, 900, 112.0, 1000, R, 1900); CHECK(Q.ok && Q.frozen && Q.w1 == R[6].t); }
      std::vector<Bar> B = bars(111, 104); B[5].l = 99.0;   // (1.15.0) a wick below the origin: the targets stay
      { Targets W = buildTargets(G, 100.0, 900, 112.0, 1000, B, 1900); CHECK(W.ok && !W.frozen && W.w1 == T.w1); }
      B[5].c = 99.5;                                         // a CLOSE below it: frozen at that candle's start
      Targets F = buildTargets(G, 100.0, 900, 112.0, 1000, B, 1900);
      CHECK(F.ok && F.frozen && F.w1 == B[4].t && F.w1 < T.w1 && F.lots[b3] == 40);
      // a Cob 112 -> 100: big BIDS below 100
      Tracker C; C.big = 10; C.onEvent(ev(NEW, 1, 97.2, 30, 31, 1000)); C.onEvent(ev(NEW, 0, 97.0, 30, 32, 1000));
      Targets D = buildTargets(C, 112.0, 900, 100.0, 1000, bars(108, 101), 1900);
      CHECK(D.ok && D.dir == -1 && D.top == (int)std::floor((100.0 - 97.2) / D.bs) && D.boxHi(0) == 100.0 && D.boxOf(100.0) == 0 && D.boxOf(99.0) == 1);
      // (review) a Cob: a trade back above its origin ends the boxes; a bid exactly on a box edge goes in the upper box only
      { std::vector<Bar> R = bars(108, 101); R[4].h = 112.5; Targets W = buildTargets(C, 112.0, 900, 100.0, 1000, R, 1900); CHECK(W.ok && !W.frozen);   // (1.15.0) a wick: kept
        R[4].c = 112.25; Targets E = buildTargets(C, 112.0, 900, 100.0, 1000, R, 1900); CHECK(E.ok && E.frozen && E.w1 == R[3].t); }   // a close above the origin
      { Tracker K; K.big = 10; K.onEvent(ev(NEW, 0, 114.0, 30, 41, 1000)); Targets Q = buildTargets(K, 100.0, 900, 112.0, 1000, bars(111, 104), 1900);
        CHECK(Q.ok && Q.top == 2 && Q.lots[1] == 0); }
      // nothing yet (now at point 2) and bad input
      CHECK(!buildTargets(G, 100.0, 900, 112.0, 1000, bars(111, 104), 1000).ok && !buildTargets(G, 100.0, 900, 100.0, 1000, bars(111, 104), 1900).ok); }
    CHECK(keyNames("PFH/PDH/R1") == "PFH PDH" && keyNames("Call Resistance") == "" && keyNames("ONL") == "ONL" && keyNames("LonLO+ONL") == "LonLO ONL" && keyNames("") == "");
    // (1.3.0) judge(): A / H / B / P and the lots at the touch
    { auto mk = [](std::vector<std::array<double,3> > v) { std::vector<lqp::Bar> B; long long t = 1000; for (auto& x : v) { lqp::Bar b; b.t = t; b.h = x[0]; b.l = x[1]; b.c = x[2]; B.push_back(b); t += 60; } return B; };
      // support box 100-101 (bids), window from t=1000 (bar 0 ends there)
      std::vector<lqp::Bar> B = mk({{105,104,104.5},{104,102,102.5},{102,100.5,101.5},{103,101,102.8}});
      std::vector<lqp::Fill> F; lqp::Fill f; f.t = 1100; f.side = 1; f.px = 100.75; f.lots = 340; F.push_back(f);
      lqp::Trace t = lqp::judge(B, 100, 101, true, 1000, F, 5000);
      CHECK(t.st == 'A' && t.touch == 2 && t.bar == 2 && t.filled == 340);          // touched, filled, closed back above in the same candle
      t = lqp::judge(B, 100, 101, true, 1000, std::vector<lqp::Fill>(), 5000); CHECK(t.st == 'H' && t.filled == 0);
      std::vector<lqp::Fill> G = F; G[0].side = 0; t = lqp::judge(B, 100, 101, true, 1000, G, 5000); CHECK(t.st == 'H');   // offers' fills do not count
      std::vector<lqp::Bar> C = mk({{105,104,104.5},{104,100.5,100.8},{101,99,99.2}});
      t = lqp::judge(C, 100, 101, true, 1000, F, 5000); CHECK(t.st == 'B' && t.bar == 2 && t.filled == 340);
      t = lqp::judge(C, 100, 101, true, 1000, std::vector<lqp::Fill>(), 5000); CHECK(t.st == 'P');
      std::vector<lqp::Bar> D = mk({{105,104,104.5},{104,100.5,100.8},{101,100.2,100.6}});
      t = lqp::judge(D, 100, 101, true, 1000, F, 5000); CHECK(t.st == 0 && t.touch == 1 && t.bar == -1 && t.filled == 340);   // not decided yet
      t = lqp::judge(D, 100, 101, true, 1000, F, 1050); CHECK(t.st == 0 && t.touch == -1);   // a candle after now is not seen
      // late turn (more than 3 candles after the touch) with fills = H
      std::vector<lqp::Bar> E = mk({{105,104,104.5},{104,100.5,100.8},{101,100.2,100.6},{101,100.2,100.6},{101,100.2,100.6},{101,100.2,100.6},{102,100.5,101.5}});
      t = lqp::judge(E, 100, 101, true, 1000, F, 9000); CHECK(t.st == 'H' && t.filled == 340);
      // resistance box 110-111 (offers): touched from below, closes back under = A
      std::vector<lqp::Bar> R = mk({{105,104,104.5},{110.5,105,109}}); std::vector<lqp::Fill> O; lqp::Fill o; o.t = 1050; o.side = 0; o.px = 110.25; o.lots = 50; O.push_back(o);
      t = lqp::judge(R, 110, 111, false, 1000, O, 5000); CHECK(t.st == 'A' && t.filled == 50);
      // a fill before the touch candle started does not count
      std::vector<lqp::Fill> Pf = F; Pf[0].t = 1050; t = lqp::judge(B, 100, 101, true, 1000, Pf, 5000); CHECK(t.st == 'H' && t.filled == 0);
      t = lqp::judge(B, 101, 100, true, 1000, F, 5000); CHECK(t.st == 0 && t.touch == -1);   // bad box
      CHECK(lqp::lotsText(340) == "340" && lqp::lotsText(1300) == "1.3k" && lqp::lotsText(12000) == "12k"); }
    // (1.3.3) a fill on the line between two boxes counts once
    { std::vector<lqp::Fill> F; lqp::Fill f; f.t = 100; f.side = 1; f.px = 101.0; f.lots = 9; F.push_back(f);
      CHECK(lqp::fillsIn(F, 1, 100, 101, 0, 200, 1) == 0 && lqp::fillsIn(F, 1, 101, 102, 0, 200, 1) == 9);     // rising wave: [lo, hi)
      CHECK(lqp::fillsIn(F, 1, 100, 101, 0, 200, -1) == 9 && lqp::fillsIn(F, 1, 101, 102, 0, 200, -1) == 0);    // falling wave: (lo, hi]
      CHECK(lqp::fillsIn(F, 1, 100, 101, 0, 200) == 9 && lqp::fillsIn(F, 1, 101, 102, 0, 200) == 9); }          // edge 0: both
    std::printf("%s: %d checks, %d failed\n", fails ? "FAIL" : "ALL PASS", n, fails);
    return fails ? 1 : 0;
}
