// t_why.cpp -- lsStopSpike 1.7.0 (Rassul 2026-12-11 "what is the better for understanding why the bar is green or red and explains its size",
// "a stop run strip at the bottom of the pane ... two lines ... letters", "Build"): the WHY bar (whyOf / whyRatio / whyLines) and the strip
// letters (stripOf) - logic only. Build (tests_ss/): g++ -std=c++17 -O1 -g -fsanitize=address,undefined -Wall -Wextra -Werror t_why.cpp -o tw && ./tw
#include "../StopSpikeLogic.h"
#include <cstdio>
static int fails = 0, passes = 0;
#define CHECK(c, m) do { if (c) ++passes; else { ++fails; std::printf("FAIL %d %s\n", __LINE__, std::string(m).c_str()); } } while (0)
static std::string text(const sspk::Line& L) { std::string t; for (const sspk::Piece& p : L) t += p.t; return t; }
int main() {
    using namespace sspk;
    CHECK(std::string(VERSION) == "1.7.1", "version 1.7.1");
    {   // the market part = buyers hit (resting offers filled) - sellers hit (resting bids filled); the limit part = bids (added - pulled) - offers (added - pulled)
        const Why a = whyOf(/*hitBid*/ 6852, /*hitAsk*/ 7862, /*addBid*/ 65622, /*pullBid*/ 58236, /*addAsk*/ 63152, /*pullAsk*/ 56166);   // ES 9:30 AM Dec 10 (the pane's record)
        CHECK(a.ok && a.mBuy == 1010 && a.mSell == 0 && a.lUp == 400 && a.lDn == 0 && a.green() == 1410 && a.red() == 0 && a.net() == 1410, "ES 9:30: buyers +1,010 hit, book up +400 -> green 1,410");
        const Why b = whyOf(7765, 7807, 57232, 51819, 61177, 51391);   // ES 10:00 AM: market +42, limit -4,373
        CHECK(b.mBuy == 42 && b.lDn == 4373 && b.lUp == 0 && b.green() == 42 && b.red() == 4373 && b.net() == -4331, "ES 10:00: a little buying, the book shifted down 4,373 -> red wins");
        const Why c = whyOf(10, 10, 5, 5, 7, 7);
        CHECK(c.ok && c.green() == 0 && c.red() == 0 && c.net() == 0, "even candle: both bars empty");
        const Why d = whyOf(500, 100, 0, 300, 0, 0);   // sellers hit 400 more, bids pulled 300
        CHECK(d.mSell == 400 && d.lDn == 300 && d.red() == 700 && d.green() == 0, "sellers hit + bids pulled = red 700");
        CHECK(!Why().ok, "a default Why is not ok");
    }
    {   // the ratio vs the last WHY_N candles: |net| / their median |net|; fewer than WHY_MIN or a zero median = n/a
        CHECK(WHY_N == 20 && WHY_MIN == 5 && WHY_SHOW == 3.0, "WHY_N 20, WHY_MIN 5, shown from 3.0x");
        CHECK(whyRatio(100, { 10, 20, 30, 40 }) < 0, "4 earlier candles: n/a");
        CHECK(whyRatio(100, { 0, 0, 0, 5, 7 }) < 0, "a zero median: n/a");
        CHECK(std::fabs(whyRatio(90, { 10, 50, 30, 20, 40 }) - 3.0) < 1e-12, "odd count: median 30 -> 3.0x");
        CHECK(std::fabs(whyRatio(-70, { 10, 20, 40, 30, 50, 60 }) - 2.0) < 1e-12, "even count: median (30 + 40) / 2 = 35 -> 2.0x, the sign ignored");
        std::vector<long long> v(20, 100); CHECK(std::fabs(whyRatio(350, v) - 3.5) < 1e-12, "20 candles of 100: 350 -> 3.5x");
    }
    {   // the box lines
        const std::vector<Line> L = whyLines(whyOf(6852, 7862, 65622, 58236, 63152, 56166), 3.14);
        CHECK(L.size() == 2 && text(L[0]) == "Why: Moderate buyers 3.1x (3.0x)" && text(L[1]) == "Hits: buyers +1,010 \xB7 Book: up +400", "box: '" + (L.size() > 1 ? text(L[0]) + "' / '" + text(L[1]) : std::string()) + "'");
        CHECK(L.size() == 2 && L[0][1].style == 4 && L[1][1].style == 4 && L[1][3].style == 4, "buyers in green (style 4)");
        const std::vector<Line> M = whyLines(whyOf(7765, 7807, 57232, 51819, 61177, 51391), -1);
        CHECK(M.size() == 2 && text(M[0]) == "Why: Sellers" && M[0][1].style == 5 && text(M[1]) == "Hits: buyers +42 \xB7 Book: down +4,373" && M[1][3].style == 5, "no ratio yet: 'Why: Sellers', the book in red");
        const std::vector<Line> N = whyLines(whyOf(10, 10, 5, 5, 7, 7), 0.0);
        CHECK(N.size() == 2 && text(N[0]) == "Why: even" && text(N[1]) == "Hits: even \xB7 Book: even", "an even candle");
        CHECK(whyLines(Why(), 2.0).empty(), "no record: no lines");
        CHECK(text(whyLines(whyOf(0, 0, 0, 0, 0, 900), 12.0)[0]) == "Why: Big buyers 10x+ (3.0x)", "10x and over: Big, 10x+");
        CHECK(text(whyLines(whyOf(300, 0, 0, 0, 0, 0), 1.2)[0]) == "Why: Light sellers 1.2x (3.0x)", "under 2x: Light (his size words)");
    }
    {   // (1.7.0) the part of the session the ratio window stays in (END times, local seconds; ES day 8:30 - 15:00, CL 8:00 - 13:30)
        const Mkt es = market("ES"), cl = market("CL"); const long long d = 20000LL * 86400;
        auto P = [&](int h, int m, const Mkt& M) { return whyPart(d + h * 3600LL + m * 60LL, 180, M); };
        CHECK(P(17, 3, es) % 4 == 1 && P(1, 57, es) % 4 == 1 && P(2, 0, es) % 4 == 1 && P(2, 3, es) % 4 == 2 && P(8, 30, es) % 4 == 2 && P(8, 33, es) % 4 == 3 && P(15, 0, es) % 4 == 3 && P(15, 3, es) % 4 == 0,
              "ES: Asia 17:03 - 2:00, London 2:03 - 8:30, day 8:33 - 15:00, after the close 15:03 (candle ENDs)");
        CHECK(P(8, 3, cl) % 4 == 3 && P(8, 0, cl) % 4 == 2, "CL: the day session from 8:00");
        CHECK(P(17, 0, es) / 4 + 1 == P(17, 3, es) / 4 && P(23, 0, es) / 4 == P(1, 0, es) / 4 + 1, "a new session number at 17:00 (the 17:00 candle is the old one's)"); }
    {   // the strip: line 1 = what spiked (S speed, B burst, T stops, Y tiny stops, V volume 99+), line 2 = the type (top two kinds)
        CHECK(PANE_LETTER[P_SPEED] == 'S' && PANE_LETTER[P_BURST] == 'B' && PANE_LETTER[P_STOPS] == 'T' && PANE_LETTER[P_TINY] == 'Y', "line 1 letters S B T Y");
        CHECK(KIND_LETTER[K_BIGLOTS] == 'L' && KIND_LETTER[K_BIGSWEEP] == 'W' && KIND_LETTER[K_ABSORBED] == 'A' && KIND_LETTER[K_TINY] == 'C' && KIND_LETTER[K_CASCADE] == 'K' && KIND_LETTER[K_FAST] == 'F', "line 2 letters L W A C K F");
        Call k; for (int q = 0; q < NPANE; ++q) k.p[q].on = true; k.kind[0] = K_TINY; k.kind[1] = K_CASCADE; k.vnb = 39;   // GC 9:33 AM Dec 10
        std::string a, b; stripOf(k, a, b); CHECK(a == "SBTY" && b == "CK", "GC 9:33: SBTY / CK ('" + a + "' / '" + b + "')");
        Call m; m.p[P_BURST].on = true; m.kind[0] = K_ABSORBED; m.vnb = 1;                          // ES 10:45 AM Dec 10
        stripOf(m, a, b); CHECK(a == "B" && b == "A", "ES 10:45: B / A");
        Call n; n.vnb = 99; n.kind[0] = -1;                                                         // CL 4:03 AM: volume only, no kind
        stripOf(n, a, b); CHECK(a == "V" && b.empty(), "volume 99+ only: V / (none)");
        Call o; o.p[P_SPEED].on = true; o.p[P_BURST].on = true; o.p[P_TINY].on = true; o.kind[0] = K_TINY; o.kind[1] = K_FAST; o.vnb = 120;
        stripOf(o, a, b); CHECK(a == "SBYV" && b == "CF", "ES 12:03 + volume: SBYV / CF");
        Call bad; bad.kind[0] = 9; bad.kind[1] = -3; stripOf(bad, a, b); CHECK(a.empty() && b.empty(), "an out-of-range kind is ignored");
    }
    {   // (1.7.0) THE READ (Rassul 10:04 "the price bar is what happened and the indicator explains why and how it happened"; 10:15 ratios)
        auto all = [](const std::vector<Line>& L) { std::string t; for (const Line& l : L) t += text(l) + "\n"; return t; };
        // ES 10:03 AM Dec 10 (the pane's record): up 27 ticks, buyers +589, book +1,410 (bids +9,075, offers +7,665), an SRc under ONL
        const Why es = whyOf(8094, 8683, 66883, 57808, 66360, 58695);
        std::vector<Why> prev(10, whyOf(1000, 1200, 6000, 0, 5000, 0));          // earlier candles: market +200, book +1,000, bids 6,000, offers 5,000
        const WhyX X = whyRatios(es, prev);
        CHECK(std::fabs(X.mkt - 589.0 / 200) < 1e-9 && std::fabs(X.book - 1.41) < 1e-9 && std::fabs(X.bid - 9075.0 / 6000) < 1e-9 && std::fabs(X.ask - 7665.0 / 5000) < 1e-9 && std::fabs(X.net - 1999.0 / 1200) < 1e-9,
              "each number vs the median of the same earlier candles");
        CHECK(whyRatios(es, std::vector<Why>(4, es)).net < 0 && whyRatios(es, std::vector<Why>(4, es)).bid < 0, "fewer than 5 earlier candles: no ratios");
        Call k; k.side = -1; k.tb = 0; k.lvl = "4HL / PFL / PDL / ONL/AsiaLO"; k.kind[0] = K_TINY; k.nstR = 1.03; k.p[P_TINY].on = true; k.p[P_TINY].r = 3.3;
        const std::vector<Line> R = whyRead("10:03 AM", 27, es, X, k.p, &k);
        CHECK(R.size() == 6 && text(R[0]) == "10:03 AM \xB7 up 27 ticks \xB7 Light buyers 1.7x" && text(R[1]) == "Why: buyers hit 2.9x \xB7 book up 1.4x"
              && text(R[2]) == "Book: net up 1.4x \xB7 bids stacked 1.5x \xB7 offers stacked 1.5x" && text(R[3]) == "How: bids stacked more than offers - the book lifted price, buyers helped"
              && text(R[4]) == "SRc \xB7 sell stops under ONL \xB7 Crowded Tiny Stops \xB7 stops Light 1.0x" && text(R[5]).compare(0, 6, "Pace: ") == 0, "the stop-run read in ratios, pace last:\n" + all(R));
        CHECK(R.size() == 6 && R[2][1].style == 4 && R[2][3].style == 4 && R[2][5].style == 5 && R[4][0].style == 2, "colours: buyers' side green, offers stacked red, the stop run in the box side");
        const std::vector<Line> N = whyRead("9:36 AM", 26, whyOf(1000, 827, 7640, 0, 5507, 0), WhyX(), nullptr, nullptr);   // no ratios yet: the lots
        CHECK(N.size() == 4 && text(N[0]) == "9:36 AM \xB7 up 26 ticks \xB7 Buyers" && text(N[1]) == "Why: sellers hit +173 \xB7 book up +2,133" && text(N[2]) == "Book: net up +2,133 \xB7 bids stacked 7,640 \xB7 offers stacked 5,507", "no ratio yet: the lots:\n" + all(N));
        WhyX x2; x2.net = 2.4; x2.mkt = 0.2; x2.book = 2.6; x2.bid = 0.9; x2.ask = 1.3;
        const std::vector<Line> P = whyRead("10:00 AM", -92, whyOf(7765, 7807, 57232, 51819, 61177, 51391), x2, nullptr, nullptr);
        CHECK(P.size() == 4 && text(P[0]) == "10:00 AM \xB7 down 92 ticks \xB7 Moderate sellers 2.4x" && text(P[3]) == "How: offers stacked more than bids - the book dropped price", "a plain candle: 4 lines, no pace:\n" + all(P));
        WhyX x3; x3.net = 0.1; CHECK(text(whyRead("x", -4, whyOf(6805, 7509, 34802, 28944, 34887, 27494), x3, nullptr, nullptr)[0]) == "x \xB7 down 4 ticks \xB7 Balanced 0.1x", "a push under 0.5x: Balanced");
        // how: absorption only when the losing part was at least half the winning one
        CHECK(howText(whyOf(0, 704, 0, 0, 800, 0), -4) == "buyers hit, but offers absorbed them and the book moved down - absorption", "704 against 800 offers ADDED: absorption");
        // (review) the same book move made by bids PULLING is not absorption - the text names the side that moved
        CHECK(howText(whyOf(0, 704, 0, 800, 0, 0), -4) == "buyers hit, but bids pulled below and the book moved down", "704 against 800 bids PULLED: not absorption");
        CHECK(howText(whyOf(704, 0, 800, 0, 0, 0), 4) == "sellers hit, but bids absorbed them and the book moved up - absorption" && howText(whyOf(704, 0, 0, 0, 0, 800), 4) == "sellers hit, but offers pulled above and the book moved up", "the mirror at a low");
        CHECK(howText(whyOf(0, 1000, 0, 600, 0, 0), 4) == "buyers lifted the offers while bids pulled under them" && howText(whyOf(0, 1000, 0, 0, 600, 0), 4) == "buyers lifted through offers stacking against them", "market-led: the book side named from its numbers");
        CHECK(sideWord(0, 1.0, "stacked", "pulled") == "even", "(review) nothing net on a side reads 'even'");
        CHECK(howText(whyOf(0, 243, 0, 1933, 0, 0), -25) == "bids were pulled - the book dropped price", "243 against 1,933: the book led, not absorption");
        CHECK(howText(whyOf(0, 900, 0, 0, 100, 0)) == "buyers lifted the offers", "market-led, the book barely against");
        CHECK(howText(whyOf(0, 900, 0, 0, 500, 0)) == "buyers lifted through offers stacking against them", "market-led through stacking offers");
        CHECK(howText(whyOf(0, 900, 300, 0, 0, 0)) == "buyers lifted the offers, the book followed", "both up, market bigger");
        CHECK(howText(whyOf(0, 551, 5788, 0, 6200, 0), -29) == "buyers lifted through offers stacking against them (the candle closed the other way)", "net buyers, candle down: says so");
        CHECK(howText(whyOf(0, 0, 0, 0, 0, 0)) == "even - neither side pushed", "even");
        CHECK(howText(whyOf(0, 0, 500, 0, 0, 200)) == "bids stacked and offers were pulled - the book lifted price", "both book sides with the move");
    }
    {   // (review) the BV rule: a push already called by a BV >= 20 candle never also logs an L line for a low-BV candle of its window
        Decider d; d.setMarket("ES"); d.spb = 180; d.levels.push_back(Level{ "PDH", 101, +1 });
        const long long base = 20000LL * 86400 + 9 * 3600;
        auto mk = [&](int k, long long o, long long h, long long l, long long c, long long vol, long long stops) {
            Candle x; x.end = base + 180LL * k; x.o = o; x.h = h; x.l = l; x.c = c; x.vol = vol; x.hasFlow = true; x.f.ok = true; x.f.s[0] = stops; x.f.s[1] = 1; x.f.ps = 1; x.f.bu[0] = 1; x.f.ct[0] = 1; return x; };
        int k = 0; for (; k < 70; ++k) d.add(mk(k, 99, 100, 98, 99, k == 65 ? 1000 : 100, 1));
        d.add(mk(k++, 100, 103, 99, 102, 500, 10));          // BV 4 (under 50): turned away
        const int B = k; d.add(mk(k++, 104, 105, 101, 101, 2000, 30));   // BV 71, red at a high: SRc at once
        const bool called = d.calls.size() == 1 && d.calls[0].srEnd == base + 180LL * B && d.calls[0].bv == 71; d.calls.clear();
        d.add(mk(k++, 101, 102, 99, 100, 100, 1)); d.add(mk(k++, 100, 101, 98, 99, 100, 1));
        CHECK(called && d.calls.empty() && d.bvDrops.empty(), "BV: the push called at BV 71; its BV 4 candle is not logged as turned away");
        CHECK(d.bvAt(0) == -1 || d.bvAt(0) == 0, "BV: the first candle has nothing before it"); }
    std::printf("%d passed, %d failed\n", passes, fails); return fails ? 1 : 0;
}
