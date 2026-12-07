// build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_srh.cpp -o t_srh && ./t_srh   (from plugin\tests_sweepcob)
// StopRunHL.h 1.0.0 (2026-12-05): the stats levels and their side of the open, the push (crossing, extreme, levels taken), the burst x,
// the depth cap in ADR, back inside, the nightly file (strict), the shared line round trip, the rows and the box layout.
#include "../StopRunHL.h"
#include <cstdio>
#include <cmath>
static int passes = 0, fails = 0;
#define C(x, m) do { if (x) ++passes; else { ++fails; std::printf("FAIL %s (line %d)\n", m, __LINE__); } } while (0)
static const long long D0 = 20790LL * 86400;   // 2026-12-03 00:00 local
static long long T(int h, int m) { return D0 + h * 3600 + m * 60; }
int main() {
    std::printf("[1] levels\n");
    std::vector<std::pair<std::string, double> > K{ { "ONH", 101.0 }, { "LonHI", 100.5 }, { "PDL", 95.0 }, { "DPoc", 99.0 }, { "PWH", 120.0 }, { "PHL", 98.0 } };
    std::vector<srh::Lv> L = srh::statLevels(K, 99.5);
    int hi = 0, lo = 0; for (auto& v : L) { if (v.side < 0) ++hi; else ++lo; }
    C(hi == 2 && lo == 3, "ONH / LonHI above the open (HOD side); PDL, DPoc, PHL below (LOD side); PWH is not a stats level");
    bool phl = false; for (auto& v : L) if (v.key == "PHL" && v.name == "PhrL") phl = true; C(phl, "PHL shows as PhrL");
    std::printf("[2] the push\n");
    std::vector<srh::Cdl> Cv;   // ES 3-min, END times, from 7:03 to 10:00
    for (long long t = T(7, 3); t <= T(10, 0); t += 180) { srh::Cdl c; c.t = t; c.o = 99.5; c.h = 99.75; c.l = 99.25; c.c = 99.5; c.buy = 100; c.sell = 100; Cv.push_back(c); }
    auto at = [&](int h, int m) -> srh::Cdl& { for (auto& c : Cv) if (c.t == T(h, m)) return c; return Cv[0]; };
    at(8, 30).h = 100.0;                                                   // (1.3.0) the last swing high before the push (the stops sit above it)
    at(9, 3).h = 101.0; at(9, 3).c = 100.6; at(9, 3).buy = 400;            // crosses LonHI (100.5) 2+ ticks, buyers 4x
    at(9, 6).h = 101.5; at(9, 6).c = 101.2; at(9, 6).buy = 300;             // and ONH (101.0): the push's extreme 101.5
    at(9, 9).h = 101.2; at(9, 9).c = 100.4; at(9, 12).c = 100.3; at(9, 15).c = 100.2;   // 3 closes back under LonHI
    double rh = 0, rl = 0;
    srh::Run r = srh::latest(Cv, L, "ES", 180, 0.25, 1.5, -1, -1, &rh, &rl);
    C(r.ok && r.dir == -1 && r.name == "ONH" && r.t == T(9, 6), "a HOD-side push, extreme 9:06, its level = ONH (nearest the extreme)");
    std::printf("  lv %d x %.2f t %lld back %d\n", r.lv, r.x, r.t, (int)r.back);
    C(r.lv == 2, "it took 2 levels"); C(r.x > 3.9 && r.x < 4.1, "the biggest burst 4.0x (the crossing candle)"); C(r.isExt && rh == 101.5, "the high so far");
    C(r.back, "closed back under ONH");
    C(r.hb >= 0 && r.hb < srh::HB_MIN && !r.absorbed, "no hit back (sellers flat after the high), not absorbed (the extreme candle closed above ONH)");
    { auto C2 = Cv; for (auto& c : C2) if (c.t == T(9, 9) || c.t == T(9, 12)) c.sell = 260;
      srh::Run h = srh::latest(C2, L, "ES", 180, 0.25, 1.5); C(h.hb > 2.4 && h.hb < 2.7 && srh::word(h.hb) == "Big", "sellers 2.6x after the high = a Big hit back"); }
    srh::Run r2 = srh::latest(Cv, L, "ES", 180, 0.25, 4.5); C(!r2.ok, "a 4.5x floor hides it");
    srh::Run r3 = srh::latest(Cv, L, "ES", 180, 0.25, 1.5, 0.05, 4.0); C(!r3.ok, "0.5 / 4.0 = 0.125 ADR deep > the 0.05 cap: hidden");
    srh::Run r4 = srh::latest(Cv, L, "ES", 180, 0.25, 1.5, 0.30, 4.0); C(r4.ok && r4.adrD > 0.12 && r4.adrD < 0.13, "under a 0.30 cap: shown, 0.125 ADR");
    {   // (1.2.0) a breakout that never closes back = no stop run, and the broken level gives no later push
        auto C3 = Cv; auto at3 = [&](int h, int m) -> srh::Cdl& { for (auto& c : C3) if (c.t == T(h, m)) return c; return C3[0]; };
        for (auto& c : C3) if (c.t >= T(9, 9)) { c.o = 101.6; c.h = 101.9; c.l = 101.3; c.c = 101.7; }   // stays above ONH / LonHI after 9:06
        srh::Run b = srh::latest(C3, L, "ES", 180, 0.25, 1.5); C(!b.ok, "(1.2.0) no close back within 3 candles = a breakout, not a stop run");
        for (auto& c : C3) if (c.t >= T(9, 30)) { c.o = 100.2; c.h = 100.4; c.l = 100.0; c.c = 100.2; }   // falls back below both
        at3(9, 45).h = 101.3; at3(9, 45).c = 100.4; at3(9, 45).buy = 500;                                   // then pokes ONH again and closes back
        srh::Run b2 = srh::latest(C3, L, "ES", 180, 0.25, 1.5); C(!b2.ok, "(1.2.0) ONH / LonHI broke at 9:03-9:06: a later poke through them is not a stop run"); }
    {   // (1.2.0) a close back on the 3rd candle after the extreme still counts; the 4th does not
        auto C4 = Cv; for (auto& c : C4) if (c.t >= T(9, 9) && c.t <= T(9, 15)) c.c = 101.2;
        for (auto& c : C4) if (c.t == T(9, 15)) c.c = 100.4;
        C(srh::latest(C4, L, "ES", 180, 0.25, 1.5).ok, "(1.2.0) closed back on the 3rd candle after the extreme: a stop run");
        for (auto& c : C4) if (c.t == T(9, 15)) c.c = 101.2;
        for (auto& c : C4) if (c.t == T(9, 18)) c.c = 100.4;
        C(!srh::latest(C4, L, "ES", 180, 0.25, 1.5).ok, "(1.2.0) only on the 4th: a breakout"); }
    {   // (1.3.0) a push through a level that does not run the last swing high (a lower high) is not a stop run
        auto C5 = Cv; for (auto& c : C5) { if (c.t == T(8, 30)) c.h = 101.75; }   // the last swing high 101.75 above the 9:06 extreme 101.5   // a swing high at 102 earlier (3 flat candles each side)
        C(!srh::latest(C5, L, "ES", 180, 0.25, 1.5).ok, "(1.3.0) the 9:06 extreme 101.5 stays under the 8:30 swing high 101.75: no stop run");
        for (auto& c : C5) if (c.t == T(8, 30)) c.h = 101.25;
        C(srh::latest(C5, L, "ES", 180, 0.25, 1.5).ok, "(1.3.0) swing high 101.25 run by 101.5: a stop run"); }
    {   // (1.4.0) the order feed: a stop run needs stops THROUGH its level on its first visit
        const long long e906 = T(9, 6);
        std::vector<srh::Stop> none{ srh::Stop{} }; none[0].end = e906; none[0].side = 1; none[0].px = 101.0; none[0].grade = 0; none[0].visit = 1;
        srh::Run n0 = srh::latest(Cv, L, "ES", 180, 0.25, 1.5, -1, -1, nullptr, nullptr, &none); C(!n0.ok, "(1.4.0) the feed saw NO stops through ONH: not a stop run");
        std::vector<srh::Stop> big = none; big[0].grade = 3; big[0].lots = 1200; big[0].thr = 800;
        srh::Run n1 = srh::latest(Cv, L, "ES", 180, 0.25, 1.5, -1, -1, nullptr, nullptr, &big); C(n1.ok && n1.mbo == 3 && n1.mboX > 1.49 && n1.mboX < 1.51, "(1.4.0) Big stops 1.5x through ONH: a stop run, graded by the feed");
        srh::Run n1b = srh::latest(Cv, L, "ES", 180, 0.25, 4.5, -1, -1, nullptr, nullptr, &big); C(n1b.ok, "(1.4.0) with the feed the volume-burst floor no longer decides");
        std::vector<srh::Stop> re = big; re[0].visit = 2;
        C(srh::latest(Cv, L, "ES", 180, 0.25, 1.5, -1, -1, nullptr, nullptr, &re).ok, "(1.4.0) a 2nd visit with stops (the engine counted only those beyond the earlier reach) is a stop run");
        std::vector<srh::Stop> far = big; far[0].px = 102.0;
        C(!srh::latest(Cv, L, "ES", 180, 0.25, 1.5, -1, -1, nullptr, nullptr, &far).ok, "(1.4.0) stops at another price (4 ticks away) do not belong to ONH");
        std::vector<srh::Stop> wrong = big; wrong[0].side = -1;
        C(!srh::latest(Cv, L, "ES", 180, 0.25, 1.5, -1, -1, nullptr, nullptr, &wrong).ok, "(1.4.0) sell stops do not make a run over a high");
        std::vector<srh::Stop> empty;
        C(srh::latest(Cv, L, "ES", 180, 0.25, 1.5, -1, -1, nullptr, nullptr, &empty).ok, "(1.4.0) no feed = the 1.3.0 rules");
        const std::string enc = srh::encode(5000, 1, n1); srh::Line Ln; C(srh::decode("ES", enc, 5000, Ln) && Ln.mbo == 3 && Ln.mboX > 1.49, "(1.4.0) the shared line carries the grade");
        std::vector<srh::Row> R = srh::rows({ Ln }, 0); C(R[0].l3.compare(0, 8, "Big 1.5x") == 0, "(1.4.0) line 3 = Big 1.5x");
        srh::Line Old; C(srh::decode("ES", "5000|1|-1|ONH|100|4.00|-1.000|2|1|1|0.00|0", 5000, Old) && Old.mbo == -1, "(1.4.0) a 12-field line from 1.3.0 still reads");
        std::vector<srh::Stop> ps; C(srh::parseStops("S1|2|100,1,101,3,1200,300,2,800,1;50,-1,95.25,0,10,0,0,800,2", ps) && ps.size() == 2 && ps[0].grade == 3 && ps[1].visit == 2 && ps[1].px == 95.25, "(1.4.0) the feed value parses");
        C(!srh::parseStops("junk", ps) && !srh::parseStops("S1|1|100,7,101,3,1,1,1,1,1", ps), "(1.4.0) a bad feed value is refused");
    }
    {   // (1.4.0, 09:44 "the SR Lon lo was already swept on the move lower") a level is run once a session
        auto C6 = Cv; auto at6 = [&](int h, int m) -> srh::Cdl& { for (auto& c : C6) if (c.t == T(h, m)) return c; return C6[0]; };
        for (auto& c : C6) if (c.t >= T(9, 30)) { c.o = 100.2; c.h = 100.4; c.l = 100.0; c.c = 100.2; }
        at6(9, 45).h = 101.3; at6(9, 45).c = 100.4; at6(9, 45).buy = 900;   // pokes ONH again later and closes back
        srh::Run a6 = srh::latest(C6, L, "ES", 180, 0.25, 1.5);
        C(a6.ok && a6.t == T(9, 6), "(1.4.0) the 9:45 poke through ONH / LonHI (already run at 9:03-9:06) is a re-test: the run stays the 9:06 one");
        at6(9, 45).h = 101.75;   // the 9:45 poke now goes 1 tick past the 9:06 reach (101.5): new stops can sit there
        srh::Run b6 = srh::latest(C6, L, "ES", 180, 0.25, 1.5);
        C(b6.ok && b6.t == T(9, 45), "(1.4.0) beyond the earlier reach: a stop run again");
    }
    std::printf("[3] the nightly file\n");
    srh::Par P; std::string why;
    C(srh::parse({ "VERSION,1", "MARKET,ES", "MIN_X,1.25", "MAX_ADR,0.32", "ADR,52.5,2026-12-07", "ASOF,2026-12-05" }, "ES", P, why) && P.tuned && P.minX == 1.25 && P.maxAdr == 0.32 && P.adr == 52.5, "good file");
    srh::Par Q; C(!srh::parse({ "VERSION,1", "MARKET,NQ", "MIN_X,1.25" }, "ES", Q, why) && !Q.tuned && Q.minX == srh::MIN_X_DEFAULT, "wrong market = compiled");
    C(!srh::parse({ "VERSION,1", "MARKET,ES", "MIN_X,9" }, "ES", Q, why), "MIN_X out of band refused");
    C(!srh::parse({ "MARKET,ES", "MIN_X,1.5" }, "ES", Q, why), "no VERSION refused");
    std::printf("[4] the shared line\n");
    srh::Line Lb; const std::string e = srh::encode(5000, srh::sessionOf(T(9, 6)), r4);
    C(srh::decode("ES", e, 6000, Lb) && Lb.dir == -1 && Lb.name == "ONH" && Lb.lv == 2 && Lb.back && Lb.isExt && Lb.t == T(9, 6), "round trip");
    C(!srh::decode("ES", "1|2|3", 6000, Lb) && !srh::decode("ES", e, srh::FRESH_MS + 6000, Lb), "short / old refused");
    srh::Line Ln; C(srh::decode("NQ", srh::encode(5000, srh::sessionOf(T(9, 6)), srh::Run()), 6000, Ln) && Ln.dir == 0, "no run yet");
    std::printf("[5] rows and the box\n");
    std::vector<srh::Line> lines{ Lb, Ln };
    auto R = srh::rows(lines, T(9, 30));
    std::printf("  [%s] [%s] [%s] none %d\n", R[0].l1.c_str(), R[0].l2.c_str(), R[0].l3.c_str(), (int)R[0].none);
    C(R.size() == 7 && R[0].mkt == "ES" && !R[0].none && R[0].l1 == "ONH" && R[0].l2 == "9:06 AM", "(1.1.0) ES tile: the level ONH, the time 9:06 AM under it");
    C(R[0].l3 == "SR 4.0x \xB7 No HB", "(1.1.0) line 3: SR size and the hit back (none here: the defenders traded 1.0x after the high)");
    { srh::Line hbL = Lb; hbL.hb = 2.13; std::vector<srh::Line> H1{ hbL }; auto Rh = srh::rows(H1, T(9, 30)); C(Rh[0].l3 == "SR 4.0x \xB7 HB 2.1x", "a 2.13x hit back reads HB 2.1x"); }
    C(R[1].none && R[1].l1 == "no SR yet" && R[6].mkt == "6E" && R[6].l1 == "-", "NQ no run yet; 6E no line");
    { auto Rw = srh::rows(lines, T(9, 30) + 2 * 86400); C(Rw[0].l1 == "no SR yet", "(1.6.0, was 1.0.4) two days later the run is over 90 minutes old: no SR"); C(srh::rowsWith(R).size() == 2, "rowsWith keeps ES and NQ"); }
    auto tw = [](const std::string& s, int k) { return (int)s.size() * (k == 5 ? 12 : 7); };
    srh::Layout Lo = srh::layout(R, 10, 100, 900, 15, tw);
    bool in = Lo.w > 0; for (auto& i : Lo.items) if (i.x0 < Lo.l || i.x1 > Lo.l + Lo.w || i.y0 < Lo.t || i.y1 > Lo.t + Lo.h) in = false;
    C(in, "every item inside the box");
    int big = 0, dim = 0; for (auto& i : Lo.items) { if (i.k == 5) ++big; if (i.k == 1 && i.col == srh::C_DIM) ++dim; } C(big == 1 && dim == 6, "(1.1.0) the run's market big; the 6 markets without a run = the name only, dimmed");
    { int ax = -1, lx = -1, lr = -1; for (auto& i : Lo.items) { if (i.k == 4) ax = i.x0; if (i.k == 1 && i.s == "ONH") { lx = i.x0; lr = i.x1; } } C(ax > lx && lr <= ax && Lo.l + Lo.w - ax <= 16, "(1.1.0) the arrow at the right edge, the level right-justified against it"); }
    { int ty = -1, tx = -1, my = -1, ly = -1; for (auto& i : Lo.items) { if (i.k == 1 && i.s == "9:06 AM") { ty = i.y0; tx = i.x0; } if (i.k == 5) my = i.y0; if (i.k == 1 && i.s == "ONH") ly = i.y0; }
      C(ty >= 0 && ty == ly && my > ty && tx < Lo.l + 8, "(1.1.1) line 1 = the time (left) with the level; the market big under it"); }
    C(srh::layout(R, 10, 100, 100, 15, tw).w == 0, "not enough height = no box");
    C(srh::layout(R, 10, 100, 230, 15, tw).w > 0, "(1.1.0) 1 tile + 6 thin rows fit 230 px");
    { int far = 0; for (auto& i : Lo.items) if (i.k == 1 || i.k == 2) far = std::max(far, i.x0 + tw(i.s, i.k));
      C(Lo.l + Lo.w - far <= 10, "(1.0.3) no spare room on the right: the longest line ends within 8 px of the edge"); }
    { bool edge = true; int rowsN = 0; for (auto& i : Lo.items) if (i.k == 0) { ++rowsN; if (i.x0 != Lo.l + 1 || i.x1 != Lo.l + Lo.w - 1) edge = false; }
      C(edge && rowsN == 7, "(1.0.1) every row fills the box edge to edge - no dark space on the left"); }
    C(srh::dateOf(20790) == "2026-12-03" && srh::sessionOf(T(18, 0)) == 20791 && srh::sessionOf(T(9, 0)) == 20790, "dates and sessions (17:00 starts the next)");
    C(srh::rthOpen(Cv, "ES", 180) == 99.5, "the RTH open = the 8:30 candle's open");
    std::printf("[6] (1.5.0) the Stop Spike line (15 fields)\n");
    { srh::Line L; C(srh::decode("GC", "5000|20000|1|LonLO|1728032400|2.09|-1.000|1|1|0|-1.00|0|2|2.09|2", 5000, L) && L.src == 2 && L.dir == 1 && L.mbo == 2 && L.name == "LonLO", "SRc line reads");
      auto R = srh::rows({ L }, 0); std::string l3; for (auto& r : R) if (!r.none) l3 = r.l3;
      C(l3 == "SRc \xB7 Moderate 2.1x", "line 3 = SRc \xB7 Moderate 2.1x");
      srh::Line L2; C(srh::decode("HG", "5000|20000|-1|AsiaHI|1728038520|30|-1.000|3|1|0|-1.00|0|3|30.00|1", 5000, L2), "SR line reads");
      auto R2 = srh::rows({ L2 }, 0); std::string m3; for (auto& r : R2) if (!r.none) m3 = r.l3;
      C(m3 == "SR \xB7 Big 10x+", "ratio capped at 10x+ like the pane's read box");
      srh::Line L3; C(!srh::decode("GC", "5000|20000|1|LonLO|1728032400|2.09|-1.000|1|1|0|-1.00|0|2|2.09|0", 5000, L3) && !srh::decode("GC", "5000|20000|1|LonLO|1728032400|2.09|-1.000|1|1|0|-1.00|0|2|2.09|x", 5000, L3), "src 0 / garbage refused");
      srh::Line L4; C(srh::decode("GC", "5000|20000|1|LonLO|1728032400|2.09|-1.000|1|1|0|-1.00|0|2|2.09", 5000, L4) && L4.src == 0, "a 14-field line is still the old rule (src 0)"); }
    std::printf("[7] (1.6.0) the 90-minute rule\n");
    { srh::Line L; C(srh::decode("GC", "5000|20000|1|LonLO|1728032400|2.09|-1.000|1|1|0|-1.00|0|2|2.09|2", 5000, L), "line reads");
      auto at = [&](long long clk) { for (auto& r : srh::rows({ L }, clk)) if (r.mkt == "GC") return r; return srh::Row(); };
      C(at(1728032400 + 5400).l3.compare(0, 3, "SRc") == 0 && at(1728032400 + 5400).l1 == "LonLO", "shown up to 90 minutes after the candle");
      C(at(1728032400 + 5401).l1 == "no SR yet" && at(1728032400 + 5401).l3.empty(), "after 90 minutes: no SR"); }
    std::printf("[8] (1.7.0) the newest stop run on top\n");
    { srh::Line a, b, c; C(srh::decode("GC", "5000|20000|1|S1|1728032400|2.09|-1.000|1|1|0|-1.00|0|2|2.09|1", 5000, a) && srh::decode("HG", "5000|20000|1|ONL|1728032760|2.09|-1.000|1|1|0|-1.00|0|2|2.09|2", 5000, b)
        && srh::decode("CL", "5000|20000|1|ONL|1728033120|2.09|-1.000|1|1|0|-1.00|0|2|2.09|1", 5000, c), "3 lines read");
      const auto R = srh::rows({ a, b, c }, 1728033200); std::string o; for (auto& r : R) o += r.mkt + (r.none ? "-" : "+") + " ";
      C(R.size() == 7 && R[0].mkt == "CL" && R[1].mkt == "HG" && R[2].mkt == "GC" && R[3].none && R[3].mkt == "ES" && R[4].mkt == "NQ", ("CL (newest), HG, GC, then ES NQ NG 6E with none: " + o).c_str());
      C(std::string(srh::VERSION) == "1.7.1", "version"); }
    { srh::Line L; C(srh::decode("GC", "5000|20000|1|1HL|1728032400|2.09|-1.000|1|1|0|-1.00|0|2|2.09|2|99|2.35", 5000, L) && L.bv == 99 && std::fabs(L.vth - 2.35) < 1e-9, "(1.7.0) 17 fields: BVMax + VolTH");
      std::string l3; for (auto& r : srh::rows({ L }, 0)) if (!r.none) l3 = r.l3; C(l3 == "Moderate 2.1x \xB7 BVM 99+", ("(1.7.1) line 3 = magnitude + BVMax: " + l3).c_str());
      srh::Line L2; C(srh::decode("GC", "5000|20000|1|1HL|1728032400|2.09|-1.000|1|1|0|-1.00|0|2|2.09|2|35", 5000, L2), "16 fields: BVMax only");
      std::string m3; for (auto& r : srh::rows({ L2 }, 0)) if (!r.none) m3 = r.l3; C(m3 == "Moderate 2.1x \xB7 BVM 35", ("line 3 = Moderate 2.1x \xB7 BVM 35: " + m3).c_str());
      srh::Line L4; C(srh::decode("GC", "5000|20000|1|1HL|1728032400|2.09|-1.000|1|1|0|-1.00|0|-1|-1|2|35", 5000, L4), "no grade"); std::string n3; for (auto& r : srh::rows({ L4 }, 0)) if (!r.none) n3 = r.l3; C(n3 == "BVM 35", ("no grade = BVMax only: " + n3).c_str());
      srh::Line L3; C(!srh::decode("GC", "5000|20000|1|1HL|1728032400|2.09|-1.000|1|1|0|-1.00|0|2|2.09|2|100|1.0", 5000, L3), "BVMax over 99 refused"); }
    std::printf("%d passed, %d failed\n", passes, fails);
    return fails ? 1 : 0;
}
