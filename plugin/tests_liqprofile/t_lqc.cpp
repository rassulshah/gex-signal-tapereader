// t_lqc.cpp - LiqColumnLogic.h tests + parity with lsLiqProfile's build()
// (g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -I.. t_lqc.cpp)
#include "../LiqProfileLogic.h"
#include "../LiqColumnLogic.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmisleading-indentation"   // SweepCobLogic.h's own style; this file and LiqColumnLogic.h are checked with it on
#include "SweepCobLogic.h"   // the volume P (swc::waveBoxes / wavePocPick): the LPoc follows its rules
#pragma GCC diagnostic pop
#include <random>
#include <cstdio>
#include <algorithm>
#include <map>
#include <set>
static int fails = 0, n = 0;
#define CHECK(c) do { ++n; if (!(c)) { ++fails; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

static lqc::Col upCol() {   // Rly 100 -> 112: box size 1, zone = boxes 0..7 (100..108), the 50% = 106
    lqc::Col c; c.dir = 1; c.org = 100; c.ext = 112; c.t2 = 1000; c.frozen = false; c.cover = 1; c.minBox = 1200;
    return c;
}
static std::string rec(long long ms, const lqc::Col& c) { return lqc::enc(ms, c); }

int main() {
    using namespace lqc;
    // ---- the record: round trip
    {   Col c = upCol(); c.ls[0] = 10000; c.ls[3] = 2500.5; c.bp[0] = 100.25; c.bl[0] = 6000; c.bp[3] = 103.5; c.bl[3] = 2500.5; c.frozen = true; c.cover = 0.625;
        Col d; std::string why;
        CHECK(dec(rec(5000, c), 5000, 30000, d, why) && why.empty());
        CHECK(d.dir == 1 && d.org == 100 && d.ext == 112 && d.t2 == 1000 && d.frozen && d.cover == 0.625 && d.minBox == 1200);
        CHECK(d.ls[0] == 10000 && d.ls[3] == 2500.5 && d.bp[0] == 100.25 && d.bl[0] == 6000 && d.bp[3] == 103.5 && d.bl[3] == 2500.5 && d.ls[7] == 0);
        CHECK(dec(rec(5000, c), -1, 0, d, why));                     // no age check when nowMs < 0
        // a down wave (Cob 112 -> 100: offers, origin on top)
        Col e; e.dir = -1; e.org = 112; e.ext = 100; e.t2 = 77; e.ls[1] = 5; Col f;
        CHECK(dec(rec(1, e), 1, 10, f, why) && f.dir == -1 && f.org == 112 && f.ls[1] == 5);
    }
    // ---- the record: every malformed field refused (strict), with its reason
    {   const Col c = upCol(); Col d; std::string why; const std::string g = rec(5000, c);
        CHECK(!dec("", 5000, 30000, d, why) && why == "empty");
        CHECK(!dec(std::string(MAX_LEN + 1, '1'), 5000, 30000, d, why) && why == "too long");
        CHECK(!dec("5000|1|100|112", 5000, 30000, d, why) && why == "fields");
        CHECK(!dec(g + "|1|1", 5000, 30000, d, why) && why == "fields");   // (1.1.0) 13 fields = + the normal box
        CHECK(!dec("x" + g, 5000, 30000, d, why) && why == "stamp");
        CHECK(!dec(g, 5000 + 30001, 30000, d, why) && why == "stale");
        CHECK(!dec(g, 4999, 30000, d, why) && why == "stale");          // the clock went back
        Col b = c; b.dir = 0; CHECK(!dec(rec(5000, b), 5000, 30000, d, why) && why == "direction");
        b = c; b.ext = 99; CHECK(!dec(rec(5000, b), 5000, 30000, d, why) && why == "prices");   // an up wave below its origin
        b = c; b.dir = -1; CHECK(!dec(rec(5000, b), 5000, 30000, d, why) && why == "prices");
        b = c; b.org = 0; CHECK(!dec(rec(5000, b), 5000, 30000, d, why) && why == "prices");
        b = c; b.t2 = 0; CHECK(!dec(rec(5000, b), 5000, 30000, d, why) && why == "time");
        b = c; b.cover = 1.5; CHECK(!dec(rec(5000, b), 5000, 30000, d, why) && why == "cover");
        b = c; b.minBox = -1; CHECK(!dec(rec(5000, b), 5000, 30000, d, why) && why == "minBox");
        b = c; b.ls[2] = -1; CHECK(!dec(rec(5000, b), 5000, 30000, d, why) && why == "boxes");
        std::string h = g; h.replace(h.find("|0|1|1200|"), 10, "|2|1|1200|"); CHECK(!dec(h, 5000, 30000, d, why) && why == "frozen");
        std::string k = g; k.replace(k.rfind('|', k.rfind('|') - 1), 1, "|nan;"); CHECK(!dec(k, 5000, 30000, d, why) && why == "boxes");
        std::string m = g; m.replace(m.rfind('|', m.rfind('|') - 1), 1, "|1e999;"); CHECK(!dec(m, 5000, 30000, d, why) && why == "boxes");
        std::string q = g; q.insert(q.rfind('|'), ";0"); CHECK(!dec(q, 5000, 30000, d, why) && why == "boxes");   // 9 values
        CHECK(d.dir == 0 && d.ls[0] == 0);   // a refused record leaves an empty Col
    }
    // ---- a best price outside its own box or past the 50% is dropped (never trusted)
    {   Col c = upCol(); c.ls[2] = 3000; c.bp[2] = 104.0; c.bl[2] = 3000;   // box 2 = 102..103: 104 is not in it
        c.ls[5] = 3000; c.bp[5] = 105.75; c.bl[5] = 3000;                   // box 5 = 105..106: fine
        c.ls[6] = 3000; c.bp[6] = 106.5; c.bl[6] = 3000;                    // box 6 = 106..107: past the 50%
        c.ls[1] = 3000; c.bp[1] = 101.5; c.bl[1] = 0;                       // a price with no lots
        Col d; std::string why; CHECK(dec(rec(1, c), 1, 10, d, why));
        CHECK(d.bp[2] == 0 && d.bl[2] == 0 && d.bp[5] == 105.75 && d.bp[6] == 0 && d.bp[1] == 0 && d.ls[2] == 3000);
        c = upCol(); c.ls[6] = 3000; c.bp[6] = 106.0; c.bl[6] = 3000;        // exactly the 50% (the box 6 boundary): kept
        CHECK(dec(rec(1, c), 1, 10, d, why) && d.bp[6] == 106.0);
    }
    // ---- the view: shown at 1.5x+, ratios exactly as lsLiqProfile, minBox gating
    {   Col c = upCol(); c.minBox = 1200;
        c.ls[0] = 6000; c.ls[3] = 1500; c.ls[5] = 1000;   // sum 8500, avg 1062.5
        const View v = view(c);
        CHECK(v.ok && v.ratio[0] == std::floor(6000 / 1062.5 * 10 + 0.5) / 10 && v.ratio[0] == 5.6);
        CHECK(v.ratio[3] == 1.4 && !v.shown[3] && v.ratio[5] == 0);       // 1000 < minBox: no ratio
        CHECK(v.shown[0] && v.nShown == 1 && v.maxRatio == 5.6);
        CHECK(v.first == 0 && v.hl[0]);
        CHECK(!std::isfinite(v.lpoc) && v.lbox == -1);                    // no busiest price published: no LPoc
    }
    // ---- the LPoc = the volume-P rules: the first highlighted box (shown, or a jump GREATER than 1.75x the box below) in the lower half,
    //      the busiest price in it or the box above, never past the 50%
    {   Col c = upCol(); c.minBox = 100;
        c.ls[0] = 200; c.ls[1] = 200; c.ls[2] = 500; c.ls[3] = 300; c.ls[4] = 300; c.ls[5] = 300; c.ls[6] = 300; c.ls[7] = 300;   // avg 300
        c.bp[2] = 102.25; c.bl[2] = 300; c.bp[3] = 103.75; c.bl[3] = 250;
        View v = view(c);
        CHECK(v.ratio[2] == 1.7 && v.shown[2] && v.first == 2 && v.lbox == 2 && v.lpoc == 102.25);   // box 2 shown; its price beats box 3's
        c.bl[3] = 299; v = view(c); CHECK(v.lpoc == 102.25);                                  // still busier
        c.bl[3] = 301; c.ls[3] = 301; v = view(c); CHECK(v.lpoc == 103.75 && v.lbox == 3);    // the box above is busier: its price
        // a jump without being shown: box 1 = 2.0x box 0 (over 1.75x), under 1.5x the average
        Col j = upCol(); j.minBox = 100; for (int i = 0; i < ZONE; ++i) j.ls[i] = 1000; j.ls[0] = 400; j.ls[1] = 800;   // avg 900
        j.bp[1] = 101.5; j.bl[1] = 800; v = view(j);
        CHECK(!v.shown[1] && v.hl[1] && v.first == 1 && v.lpoc == 101.5);
        CHECK(JUMP_X == swc::WB_JUMP);
        j.ls[1] = 700; j.bl[1] = 700; v = view(j); CHECK(!v.hl[1] && v.first == -1);                 // exactly 1.75x: no jump (it has to be greater)
        CHECK(v.fallback && v.lpoc == 101.5 && v.lbox == 1);                                            // then the volume P's fallback: the busiest price to the 50%
        j.ls[1] = 701; j.bl[1] = 701; v = view(j); CHECK(v.hl[1] && v.first == 1 && !v.fallback && v.lpoc == 101.5);
        j.ls[1] = 700; j.bl[1] = 50; v = view(j); CHECK(v.first == -1 && !std::isfinite(v.lpoc));     // the fallback needs real size (minBox) at the price
        // a jump needs real size (minBox) and a box below with something in it
        Col z = upCol(); z.minBox = 1000; z.ls[0] = 0; z.ls[1] = 900; z.ls[2] = 100; v = view(z); CHECK(!v.hl[1] && !v.hl[2]);
        // only the lower half (boxes 0..5) can hold the first highlighted box
        Col hgh = upCol(); hgh.minBox = 10; for (int i = 0; i < ZONE; ++i) hgh.ls[i] = 100; hgh.ls[6] = 900; hgh.bp[6] = 106.0; hgh.bl[6] = 900;
        v = view(hgh); CHECK(v.shown[6] && v.first == -1 && v.fallback && v.lpoc == 106.0);          // box 6 is past the half: the fallback (its 50% price)
        hgh.bp[6] = 106.5; v = view(hgh); CHECK(v.first == -1 && !std::isfinite(v.lpoc));           // nothing at / below the 50%
        // first = box 5: box 6 holds only the 50% price itself
        Col f5 = upCol(); f5.minBox = 10; for (int i = 0; i < ZONE; ++i) f5.ls[i] = 100; f5.ls[5] = 900; f5.ls[6] = 900;
        f5.bp[5] = 105.25; f5.bl[5] = 400; f5.bp[6] = 106.0; f5.bl[6] = 500;
        v = view(f5); CHECK(v.first == 5 && v.lpoc == 106.0 && v.lbox == 6);
        f5.bp[6] = 106.25; v = view(f5); CHECK(v.lpoc == 105.25 && v.lbox == 5);            // 106.25 is past the 50%
    }
    // ---- a down wave mirrors it: boxes go down from the origin
    {   Col c; c.dir = -1; c.org = 112; c.ext = 100; c.t2 = 5; c.minBox = 10;
        CHECK(boxHi(c, 0) == 112 && boxLo(c, 0) == 111 && boxLo(c, 7) == 104 && atOrBelowHalf(c, 106) && !atOrBelowHalf(c, 105.75));
        for (int i = 0; i < ZONE; ++i) { c.ls[i] = 100; }
        c.ls[1] = 400; c.bp[1] = 110.5; c.bl[1] = 300; c.bp[2] = 109.25; c.bl[2] = 50;
        const View v = view(c); CHECK(v.first == 1 && v.lpoc == 110.5);
        Col d; std::string why; CHECK(dec(rec(1, c), 1, 10, d, why) && d.bp[1] == 110.5 && d.bp[2] == 109.25);
        c.bp[3] = 109.5; c.bl[3] = 10; CHECK(dec(rec(1, c), 1, 10, d, why) && d.bp[3] == 0);   // box 3 = 108..109
    }
    // ---- a box price reached and decided: lsLiqProfile's trace (letter, ratio frozen at the touch, lots), never the live ratio
    {   Col c = upCol(); c.minBox = 100;
        for (int i = 0; i < ZONE; ++i) { c.ls[i] = 1000; }
        c.ls[2] = 1100; c.st[2] = 'A'; c.tr[2] = 2.1; c.fl[2] = 410;      // live 1.1x now, 2.1x when it was reached
        c.ls[4] = 5000; c.st[4] = 'P'; c.tr[4] = 3.4; c.pl[4] = 300; c.fl[4] = 20;
        c.bp[2] = 102.5; c.bl[2] = 900;
        View v = view(c);
        CHECK(v.shown[2] && v.disp[2] == 2.1 && v.ratio[2] == 0.7 && v.hl[2] && v.first == 2 && v.lpoc == 102.5);   // the trace ratio is what counts
        CHECK(v.shown[4] && v.disp[4] == 3.4 && v.maxRatio == 3.4);
        Col d; std::string why; CHECK(dec(rec(1, c), 1, 10, d, why));
        CHECK(d.st[2] == 'A' && d.tr[2] == 2.1 && d.fl[2] == 410 && d.pl[2] == 0 && d.st[4] == 'P' && d.pl[4] == 300 && d.fl[4] == 20 && d.st[0] == 0);
        c.st[1] = '?'; c.tr[1] = 1.6; CHECK(dec(rec(1, c), 1, 10, d, why) && d.st[1] == '?');
        // malformed traces
        std::string g = rec(1, c); const size_t k = g.rfind('|');
        std::string t1 = g.substr(0, k + 1) + "88:1:0:0" + g.substr(g.find(';', k)); CHECK(!dec(t1, 1, 10, d, why) && why == "traces");   // 'X' is no letter
        std::string t2 = g.substr(0, k + 1) + "65:1:0" + g.substr(g.find(';', k)); CHECK(!dec(t2, 1, 10, d, why) && why == "traces");     // 3 parts
        std::string t3 = g.substr(0, k + 1) + "65:-1:0:0" + g.substr(g.find(';', k)); CHECK(!dec(t3, 1, 10, d, why) && why == "traces");
        std::string t4 = g.substr(0, k + 1) + "65:1:-5:0" + g.substr(g.find(';', k)); CHECK(!dec(t4, 1, 10, d, why) && why == "traces");
        std::string t5 = g.substr(0, k); CHECK(!dec(t5, 1, 10, d, why) && why == "fields");                                            // the old 11-field record
        std::string t6 = g.substr(0, k + 1) + "0:7:9:9" + g.substr(g.find(';', k)); CHECK(dec(t6, 1, 10, d, why) && d.st[0] == 0 && d.tr[0] == 0 && d.fl[0] == 0);   // undecided: no numbers kept
    }
    // ---- parity with the volume P (swc::wavePocPick) on the same boxes: the same first box and the same price, both directions, 20,000 waves
    {   std::mt19937 rng(7); std::uniform_real_distribution<double> U(0, 1);
        int same = 0, compared = 0, skipped = 0, fb = 0, moved = 0;
        for (int it = 0; it < 20000; ++it) {
            const int dir = it % 2 ? 1 : -1; const double org = dir > 0 ? 100 : 112, ext = dir > 0 ? 112 : 100;
            double vol[12] = {0}; for (int i = 0; i < 8; ++i) vol[i] = U(rng) < 0.25 ? 0 : std::pow(10, 1 + 3 * U(rng));
            double s8 = 0; for (int i = 0; i < 8; ++i) s8 += vol[i]; if (!(s8 > 0)) continue;
            for (int i = 8; i < 12; ++i) vol[i] = s8 / 8;   // so the 12-box average = the zone's average
            bool edge = false; for (int i = 0; i < 8; ++i) { const double x = vol[i] / (s8 / 8); if (x >= 1.44 && x < 1.5) edge = true;
                if (i > 0 && vol[i - 1] > 0 && std::fabs(vol[i] / vol[i - 1] - 1.75) < 1e-6) edge = true; }
            if (edge) { ++skipped; continue; }
            swc::WavePoc P; P.dir = dir; P.org = org; P.ext = ext; Col c; c.dir = dir; c.org = org; c.ext = ext; c.t2 = 1; c.minBox = 0;
            for (int i = 0; i < 12; ++i) { if (!(vol[i] > 0)) continue;   // box i from the origin, one price in its middle
                const double mid = org + dir * (i + 0.5); P.rows.push_back(std::make_pair(mid, vol[i]));
                if (i < 8) { c.ls[i] = vol[i]; c.bp[i] = mid; c.bl[i] = vol[i]; } }
            std::sort(P.rows.begin(), P.rows.end());
            const bool okP = swc::wavePocPick(P, 0.25); const View v = view(c); ++compared;
            if (v.fallback) ++fb;
            const double lp = std::isfinite(v.lpoc0) ? v.lpoc0 : v.lpoc; if (std::isfinite(v.lpoc0)) ++moved;   // (1.1.0) the volume P has no 80% rule yet: compare before it
            if (okP == std::isfinite(lp) && (!okP || P.pocPx == lp)) ++same;
            else if (fails < 30) std::printf("parity: dir %d P %d %.3f LPoc %.3f first %d\n", dir, okP, P.pocPx, v.lpoc, v.first);
        }
        CHECK(compared > 15000 && same == compared && fb > 100 && moved > 100);
        std::printf("parity with the volume P: %d of %d waves identical (%d with the fallback, %d on a rounding edge skipped; %d LPocs moved up by the 80%% rule)\n", same, compared, fb, skipped, moved);
    }
    // ---- helpers
    CHECK(barLen(3.0, 6.0, 80) == 40 && barLen(6.0, 6.0, 80) == 80 && barLen(0.1, 6.0, 80) == 4 && barLen(9, 6, 80) == 80 && barLen(1, 0, 80) == 4 && barLen(1, 1, 3) == 3 && barLen(1, 1, -5) == 0);
    CHECK(decimalsOf(0.25) == 2 && decimalsOf(0.0005) == 4 && decimalsOf(0.00005) == 5 && decimalsOf(0.1) == 1 && decimalsOf(1) == 0 && decimalsOf(0.001) == 3 && decimalsOf(0.01) == 2 && decimalsOf(NAN) == 2 && decimalsOf(-1) == 2);
    CHECK(hm12(0) == "12:00 AM" && hm12(20 * 3600 + 15 * 60) == "8:15 PM" && hm12(12 * 3600 + 5 * 60) == "12:05 PM" && hm12(86400 * 3 + 9 * 3600 + 33 * 60 + 59) == "9:33 AM" && hm12(-60) == "11:59 PM");
    CHECK(priceText(5.5725, 4) == "5.5725" && priceText(7130.25, 2) == "7130.25" && priceText(3795, 1) == "3795.0" && priceText(1.5, 9) == "1.500000");
    {   const long long T[5] = { 100, 200, 0, 400, 500 };   // a bad time (0) is skipped
        auto at = [&](long i) { return T[i]; };
        CHECK(barBack(5, 450, at) == 3 && barBack(5, 500, at) == 4 && barBack(5, 99, at) == -1 && barBack(5, 300, at) == 1 && barBack(0, 300, at) == -1); }

    // ---- parity with lsLiqProfile's build(): every box's ratio / shown, and the busiest price per box at / below the 50%
    {   using namespace lqp;
        Tracker P; P.big = 10;
        auto seg = [&](long long t0, long long t1, int side, double px, long long size) { Seg x; x.t0 = t0; x.t1 = t1; x.since = t0 - 100; x.side = side; x.px = px; x.size = size; P.addSeg(x, false); };
        seg(1000, 2000, 1, 100.5, 20); seg(1000, 2000, 1, 100.25, 20); seg(1000, 1600, 1, 100.75, 25);   // box 0: 100.75 busiest after 100.5 / 100.25? (20000, 20000, 15000)
        seg(1000, 2000, 1, 103.25, 12); seg(1000, 1500, 1, 103.5, 30);                                     // box 3: 12000 / 15000
        seg(1000, 2000, 1, 105.75, 40); seg(1000, 2000, 1, 106.0, 50);                                      // box 5 and the 50% price (box 6)
        seg(1000, 2000, 1, 107.5, 99);                                                                      // box 7: past the 50%
        seg(1000, 2000, 0, 101.0, 99);                                                                      // offers: the other side
        std::vector<Bar> B; for (int i = 0; i < 20; ++i) { Bar b; b.t = 900 + i * 60; b.h = 111; b.l = 104; b.c = 105; B.push_back(b); }
        std::set<long long> heart; for (long long m = 0; m <= 3000 / 60; ++m) heart.insert(m);
        P.sortSegs();
        const Profile R = build(P, 100, 800, 112, 1000, B, 2000, heart, true);
        CHECK(build(P, 100, 800, 112, 1000, B, 2000, heart).bestPx[0] == 0);   // only the published wave computes the busiest prices
        CHECK(R.ok && R.dir == 1);
        // the busiest price per box by brute force, ties to the price nearer the origin
        CHECK(R.bestPx[0] == 100.75 && R.bestLots[0] == 25 && R.bestPx[3] == 103.5 && R.bestLots[3] == 30);   // (LiqProfile 1.9.0) peak lots per price
        CHECK(R.bestPx[5] == 105.75 && R.bestPx[6] == 106.0 && R.bestLots[6] == 50 && R.bestPx[7] == 0 && R.bestPx[1] == 0);
        CHECK(R.lots[0] == 65 && R.lots[3] == 42);   // box 0: 20 + 20 + 25 at once (1000-1600); box 3: 12 + 30
        Col c; c.dir = R.dir; c.org = 100; c.ext = 112; c.t2 = 1000; c.frozen = R.frozen; c.cover = R.cover; c.minBox = P.boxMinOver(R.w0, R.w1); c.norm = R.norm;
        for (int i = 0; i < ZONE; ++i) { c.ls[i] = R.lots[i]; c.bp[i] = R.bestPx[i]; c.bl[i] = R.bestLots[i]; }
        Col d; std::string why; CHECK(dec(enc(3000, c), 3000, 30000, d, why));
        const View v = view(d);
        for (int i = 0; i < lqc::ZONE; ++i) { CHECK(v.ratio[i] == R.ratio[i]); CHECK(v.shown[i] == (R.ratio[i] >= lqp::SHOW_X)); CHECK(d.bp[i] == R.bestPx[i]); }
        int firstShown = -1; for (int i = 0; i < ZONE; ++i) if (R.ratio[i] >= lqp::SHOW_X) { firstShown = i; break; }
        CHECK(firstShown == R.lpoc);   // lsLiqProfile's old LPoc box = the first shown box
        // the new LPoc: the first highlighted lower-half box and the busiest price in it or the box above
        CHECK(v.first >= 0 && v.first <= 5 && std::isfinite(v.lpoc) && atOrBelowHalf(d, v.lpoc));
        double best = 0, bp = 0; for (int j = v.first; j <= v.first + 1; ++j) if (d.bl[j] > best && d.bp[j] > 0) { best = d.bl[j]; bp = d.bp[j]; }
        CHECK(v.lpoc == bp);
        // a Cob (down wave) parity too: offers
        Tracker Q; Q.big = 10;
        auto sq = [&](long long t0, long long t1, int side, double px, long long size) { Seg x; x.t0 = t0; x.t1 = t1; x.since = t0 - 100; x.side = side; x.px = px; x.size = size; Q.addSeg(x, false); };
        sq(1000, 2000, 0, 111.5, 40); sq(1000, 2000, 0, 111.75, 40); sq(1000, 2000, 0, 108.25, 10); sq(1000, 2000, 1, 111.0, 99);
        std::vector<Bar> B2; for (int i = 0; i < 20; ++i) { Bar b; b.t = 900 + i * 60; b.h = 108; b.l = 101; b.c = 105; B2.push_back(b); }
        Q.sortSegs();
        const Profile D = build(Q, 112, 800, 100, 1000, B2, 2000, heart, true);
        CHECK(D.ok && D.dir == -1 && D.bestPx[0] == 111.75);   // a tie: the price nearer the origin (112)
        Col e; e.dir = -1; e.org = 112; e.ext = 100; e.t2 = 1000; e.cover = D.cover; e.minBox = Q.boxMinOver(D.w0, D.w1);
        for (int i = 0; i < ZONE; ++i) { e.ls[i] = D.lots[i]; e.bp[i] = D.bestPx[i]; e.bl[i] = D.bestLots[i]; }
        CHECK(dec(enc(3000, e), 3000, 30000, d, why));
        const View w2 = view(d); for (int i = 0; i < ZONE; ++i) CHECK(w2.ratio[i] == D.ratio[i]);
        CHECK(w2.first == 0 && w2.lpoc == 111.75);
        // (1.1.0) the normal box in the record: parity with build() when the tracker has one; a 12-field record = norm 0
        { Tracker N = P; N.normPbAsia = 30;   // t 1000-2000 = 00:16-00:33, the Asia session
          const Profile Rn = build(N, 100, 800, 112, 1000, B, 2000, heart, true); CHECK(Rn.norm == 30 && Rn.denom > 30 - 1e-9);
          Col cn = c; cn.norm = Rn.norm; for (int i = 0; i < ZONE; ++i) cn.ls[i] = Rn.lots[i];
          Col dn; CHECK(dec(enc(3000, cn), 3000, 30000, dn, why) && dn.norm == 30);
          const View vn = view(dn); for (int i = 0; i < ZONE; ++i) CHECK(vn.ratio[i] == Rn.ratio[i]);
          std::string old = enc(3000, c); CHECK(std::count(old.begin(), old.end(), '|') == 11);   // no normal box: the 1.0.0 record (12 fields)
          Col d0; CHECK(dec(old, 3000, 30000, d0, why) && d0.norm == 0);
          CHECK(!dec(old + "|-1", 3000, 30000, d0, why) && why == "norm"); CHECK(!dec(old + "|x", 3000, 30000, d0, why)); CHECK(!dec(enc(3000, cn) + "|5", 3000, 30000, d0, why)); }
    }
    // ---- (1.1.0) the biggest box is always shown (under 1.5x with a normal box); not counted as highlighted for the LPoc
    {   Col c; c.dir = 1; c.org = 100; c.ext = 112; c.t2 = 1000; c.minBox = 10; c.norm = 100;
        c.ls[2] = 30; c.bp[2] = 102.5; c.bl[2] = 30; c.ls[4] = 40; c.bp[4] = 104.5; c.bl[4] = 40;
        View v = view(c); CHECK(v.big == 4 && v.shown[4] && !v.shown[2] && v.ratio[4] == 0.4 && v.ratio[2] == 0.3 && v.nShown == 1 && !v.hl[4] && v.first < 0);
        { Col h = c; h.norm = 100000; const View w = view(h); CHECK(w.ratio[4] == 0.1 && w.ratio[2] == 0.1 && w.big == 4 && w.shown[4]); }   // (review M6) real size never 0.0x
        CHECK(v.fallback && v.lpoc == 104.5);   // no highlighted box: the volume P's fallback (the busiest price to the 50%)
        c.ls[4] = 5; c.bl[4] = 5; v = view(c); CHECK(v.big == 2 && !v.shown[4]);   // under minBox: no real size, never the biggest
        Col e; e.dir = 1; e.org = 100; e.ext = 112; e.t2 = 1; v = view(e); CHECK(v.big == -1 && v.nShown == 0); }
    // ---- (1.1.0) THE 80% RULE: an LPoc deeper than the 80% retracement moves to the next highlighted box higher, at / below the 50%
    {   Col c; c.dir = 1; c.org = 100; c.ext = 112; c.t2 = 1000; c.minBox = 10;   // box = 1.0: box 0 = 92-100% retracement, box 2 = 75-83%, box 5 = 50-58%
        c.ls[0] = 50; c.bp[0] = 100.5; c.bl[0] = 50;      // the first highlighted box: 95.8% retracement
        c.ls[3] = 40; c.bp[3] = 103.5; c.bl[3] = 40;      // the next highlighted box: 70.8%
        View v = view(c); CHECK(v.first == 0 && v.lpoc == 103.5 && v.lbox == 3 && v.lpoc0 == 100.5);
        CHECK(std::fabs(retraceOf(c, 100.5) - 0.9583333) < 1e-6 && retraceOf(c, 112) == 0 && retraceOf(c, 100) == 1);
        Col k = c; k.ls[3] = 0; k.bp[3] = 0; k.bl[3] = 0; v = view(k); CHECK(v.lpoc == 100.5 && !std::isfinite(v.lpoc0));   // nothing higher: it stays
        k = c; k.ls[2] = 40; k.bp[2] = 102.9; k.bl[2] = 40; k.ls[3] = 0; k.bp[3] = 0; k.bl[3] = 0;   // the next box: 75.8% - still above 50%: it moves there
        v = view(k); CHECK(v.lpoc == 102.9 && v.lbox == 2);
        k = c; k.ls[1] = 50; k.bp[1] = 101.8; k.bl[1] = 60; v = view(k);   // the first box's pick is box 1's price (85%): still past 80% -> box 3
        CHECK(v.lpoc == 103.5 && v.lpoc0 == 101.8);
        k = c; k.ls[0] = 50; k.bp[0] = 0; k.bl[0] = 0; k.ls[1] = 0; k.ls[3] = 0; k.bp[3] = 0; k.bl[3] = 0; k.ls[4] = 40; k.bp[4] = 104.6; k.bl[4] = 40;   // box 0 highlighted, its pick from box 1 = none
        v = view(k); CHECK(!std::isfinite(v.lpoc) || v.lpoc == 104.6);
        // (review L11) the first higher pick no deeper than 80% wins over one still deeper (box 2's 81.7% vs box 4's 61.7%); only a deeper one = that one
        k = c; k.ls[3] = 0; k.bp[3] = 0; k.bl[3] = 0; k.ls[2] = 40; k.bp[2] = 102.2; k.bl[2] = 40; k.ls[4] = 40; k.bp[4] = 104.6; k.bl[4] = 40;
        v = view(k); CHECK(v.hl[2] && v.hl[4] && v.lpoc == 104.6 && v.lbox == 4 && v.lpoc0 == 100.5);
        k.ls[4] = 0; k.bp[4] = 0; k.bl[4] = 0; v = view(k); CHECK(v.lpoc == 102.2 && v.lbox == 2);
        Col dn; dn.dir = -1; dn.org = 112; dn.ext = 100; dn.t2 = 1000; dn.minBox = 10;   // a Cob: offers, the origin above
        dn.ls[0] = 50; dn.bp[0] = 111.5; dn.bl[0] = 50; dn.ls[4] = 40; dn.bp[4] = 107.5; dn.bl[4] = 40;
        v = view(dn); CHECK(v.lpoc == 107.5 && v.lpoc0 == 111.5 && std::fabs(retraceOf(dn, 107.5) - 0.625) < 1e-9);
    }
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", n, fails); return fails ? 1 : 0;
}
