// t_lvq.cpp - LevelLiqLogic.h + ProfileBoard.h tests (g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -I.. t_lvq.cpp)
#include "../LevelLiqLogic.h"
#include <cstdio>
static int fails = 0, n = 0;
#define CHECK(c) do { ++n; if (!(c)) { ++fails; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
static lqp::Ev ev(int a, int side, double px, long long sz, long long id, long long t) { lqp::Ev e; e.action = a; e.side = side; e.px = px; e.size = sz; e.id = id; e.t = t; return e; }
static std::vector<pfb::Level> lv(std::initializer_list<std::pair<const char*, double>> L) { std::vector<pfb::Level> v; for (auto& p : L) { pfb::Level x; x.name = p.first; x.px = p.second; v.push_back(x); } return v; }
[[maybe_unused]] static void dump(const lvq::Result& R) { for (const auto& g : R.groups) std::printf("  g side %d st %d lvl %d %.6g-%.6g %.2fx top %d\n", g.side, g.st, g.lvl, g.lo, g.hi, g.ratio, (int)g.top); std::printf("  read [%s] [%s]\n", R.read[0].c_str(), R.read[1].c_str()); }
static const lvq::Group* groupAt(const lvq::Result& R, int side, double px) { for (const auto& g : R.groups) if (g.side == side && px >= g.lo - 1e-9 && px < g.hi - 1e-9) return &g; return nullptr; }
int main() {
    using namespace lqp;
    // ---- ProfileBoard round trips, staleness, garbage
    { std::vector<pfb::Level> L = lv({ { "PDL", 1.0811 }, { "AsiaLO", 1.0802 } }); L[0].y = 120;
      const std::string s = pfb::encLevels(5000, L); std::vector<pfb::Level> o;
      CHECK(pfb::decLevels(s, 6000, o) && o.size() == 2 && o[0].name == "PDL" && o[0].y == 120 && std::fabs(o[1].px - 1.0802) < 1e-12);
      CHECK(!pfb::decLevels(s, 5000 + pfb::FRESH_MS + 1, o) && !pfb::decLevels(s, 4000, o) && pfb::decLevels(s, -1, o));
      CHECK(!pfb::decLevels("x|PDL@1@2", -1, o) && pfb::decLevels("1|PDL@1@2;bad;Q@nan@1;R@2@-5", -1, o) && o.size() == 1);
      pfb::Opt q; q.role = "opR"; q.px = 7300; q.ratio = 2.5; q.state = "Build"; std::vector<pfb::Opt> oo;
      CHECK(pfb::decOpts(pfb::encOpts(1, { q }), -1, oo) && oo.size() == 1 && oo[0].role == "opR" && oo[0].ratio == 2.5 && oo[0].state == "Build");
      pfb::Liq z; z.side = 'A'; z.lo = 26730; z.hi = 26735; z.ratio = 1.5; z.state = "filled"; z.level = "AsiaHI"; std::vector<pfb::Liq> zz;
      CHECK(pfb::decLiq(pfb::encLiq(1, { z }), -1, zz) && zz.size() == 1 && zz[0].side == 'A' && zz[0].level == "AsiaHI" && zz[0].state == "filled");
      CHECK(pfb::decLiq("1|", -1, zz) && zz.empty() && !pfb::decLiq(std::string(9000, '1'), -1, zz));
      CHECK(pfb::clean("a|b;c@d", 10) == "abcd"); }
    // ---- level ties: offers at / above, bids at / below, within REACH boxes, the nearest wins
    { std::vector<pfb::Level> L = lv({ { "AsiaHI", 26724 }, { "PDH", 26679 } }); const double bs = 5;
      CHECK(lvq::levelOf(L, 0, (long long)std::floor(26730 / bs), bs, 3) == 0);    // offers 26730, 2 boxes above AHI's box
      CHECK(lvq::levelOf(L, 0, (long long)std::floor(26745 / bs), bs, 3) == -1);   // 5 boxes above: none
      CHECK(lvq::levelOf(L, 1, (long long)std::floor(26730 / bs), bs, 3) == -1);   // bids above a level: not tied
      CHECK(lvq::levelOf(L, 1, (long long)std::floor(26665 / bs), bs, 3) == 1); }   // bids 3 boxes under PDH
    // ---- the 6E story (box 0.0002): pulled bids at ALO, the big node under it, the read "runs?"
    { Tracker T; T.big = 20; const double tk = 0.00005; lvq::Params P; P.boxTicks = 4; lvq::Memory M;
      std::vector<pfb::Level> L = lv({ { "AsiaLO", 1.0802 }, { "PDL", 1.0811 } });
      long long id = 1;
      for (int k = 0; k < 6; ++k) T.onEvent(ev(NEW, 1, 1.07965, 40, id++, 10000));                  // 240 lots under ALO all hour
      T.onEvent(ev(NEW, 1, 1.0802, 60, 100, 10000)); T.onEvent(ev(NEW, 1, 1.0801, 60, 101, 10000));  // bids AT ALO ...
      for (int k = 0; k < 8; ++k) T.onEvent(ev(NEW, 1, 1.0780 - 0.0006 * k, 20, 200 + k, 12000));    // thin bids elsewhere (the average)
      T.onEvent(ev(DEL, 1, 1.0802, 60, 100, 13300)); T.onEvent(ev(DEL, 1, 1.0801, 60, 101, 13320));  // ... pulled as price came down
      T.sortSegs();
      const lvq::Result R = lvq::build(T, L, 1.0803, tk, 13400, 1, P, M);
      const lvq::Group* big = groupAt(R, 1, 1.07965); const lvq::Group* at = groupAt(R, 1, 1.0801);
      CHECK(R.ok && big && big->ratio >= 2.0 && big->st == lvq::RESTING && big->lvl == 0 && big->top);
      CHECK(at && at->st == lvq::PULLED && at->lvl == 0 && at->ratio >= 1.5);
      CHECK(R.lvlBelow == 0 && R.lvlAbove == 1 && R.vBelow == lvq::V_RUNS && R.read[1] == "ALO \xB7 runs?" && R.read[0] == "PDL \xB7 no liq");
      // proven word: no "?"
      lvq::Params Q = P; Q.proven[lvq::V_RUNS] = true; lvq::Memory M2; const lvq::Result R2 = lvq::build(T, L, 1.0803, tk, 13400, 1, Q, M2);
      CHECK(R2.read[1] == "ALO \xB7 runs");
      // the board record
      const std::vector<pfb::Liq> b = lvq::board(R); bool sawPulled = false; for (const auto& q : b) if (q.state == "pulled" && q.level == "AsiaLO" && q.side == 'B') sawPulled = true;
      CHECK(sawPulled); }
    // ---- the NQ story (box 5): offers above AHI filled, price turned -> hollow "filled", "Abs?", kept after the window, broken when traded through
    { Tracker T; T.big = 5; const double tk = 0.25; lvq::Params P; P.boxTicks = 20; lvq::Memory M;
      std::vector<pfb::Level> L = lv({ { "AsiaHI", 26724 }, { "PDH", 26679 } });
      T.onEvent(ev(NEW, 0, 26730, 25, 1, 7000)); T.onEvent(ev(NEW, 0, 26735, 25, 2, 7000));
      T.onEvent(ev(NEW, 0, 26800, 5, 3, 7000)); T.onEvent(ev(NEW, 0, 26900, 5, 4, 7000)); T.onEvent(ev(NEW, 0, 26950, 5, 5, 7000));
      T.onEvent(ev(FILL, 1, 26730, 25, 1, 10700)); T.onEvent(ev(FILL, 1, 26735, 25, 2, 10710));
      T.sortSegs();
      lvq::Result R = lvq::build(T, L, 26710, tk, 10800, 7, P, M);
      const lvq::Group* f = groupAt(R, 0, 26732);
      CHECK(R.ok && f && f->st == lvq::FILLED && f->lvl == 0 && R.vAbove == lvq::V_ABS && R.read[0] == "AHI \xB7 Abs?" && M.filled.size() == 2);
      // (1.3.0) Result.all: every node of the span, shown or not, with its ratio / filled (the column's LRA_LQB_ post for Session Candles)
      { size_t notShown = 0; bool small = false, fill = false; for (const lvq::Node& x : R.all) { if (!x.shown) ++notShown;
            if (x.side == 0 && x.lo <= 26900 && 26900 < x.hi && x.ratio > 0 && x.ratio < 1 && !x.shown) small = true;
            if (x.side == 0 && x.lo <= 26730 && 26730 < x.hi && x.filled == 25 && x.st == lvq::FILLED) fill = true; }
        CHECK(R.all.size() > R.nodes.size() && notShown >= 3 && small && fill); }
      // 3 h later the window no longer holds those orders: the node is still there from the session memory
      R = lvq::build(T, L, 26700, tk, 10800 + 3 * 3600, 7, P, M);
      f = groupAt(R, 0, 26732); CHECK(f && f->st == lvq::FILLED);
      { bool old = false; for (const lvq::Node& x : R.all) if (x.side == 0 && x.lo <= 26730 && 26730 < x.hi && (x.filled > 0 || x.st == lvq::FILLED || x.kept)) old = true;
        CHECK(!old && R.t == 10800 + 3 * 3600); }   // (1.3.0 review M1) Result.all = the live values: a fill 3 hours old is not in it (the strip keeps it as its retest line)
      // traded a box through it: removed, AHI tagged broken
      R = lvq::build(T, L, 26746, tk, 10800 + 3 * 3600 + 60, 7, P, M);
      CHECK(!groupAt(R, 0, 26732) && M.filled.empty() && M.broken.count("AsiaHI") && R.vBelow == lvq::V_BROKEN && R.read[1] == "AHI \xB7 broken");
      // a new session forgets
      R = lvq::build(T, L, 26742, tk, 10800 + 3 * 3600 + 120, 8, P, M);
      CHECK(M.broken.empty()); }
    // ---- refilled: traded and new big orders rest again -> Def
    { Tracker T; T.big = 10; const double tk = 0.25; lvq::Params P; P.boxTicks = 4; lvq::Memory M;
      std::vector<pfb::Level> L = lv({ { "ONL", 7200.0 } });
      T.onEvent(ev(NEW, 1, 7200.0, 50, 1, 1000)); T.onEvent(ev(NEW, 1, 7190.0, 10, 2, 1000)); T.onEvent(ev(NEW, 1, 7185.0, 10, 3, 1000));
      T.onEvent(ev(FILL, 0, 7200.0, 50, 1, 2000)); T.onEvent(ev(NEW, 1, 7200.0, 40, 4, 2010));
      T.sortSegs();
      const lvq::Result R = lvq::build(T, L, 7201.0, tk, 2400, 1, P, M);
      const lvq::Group* g = groupAt(R, 1, 7200.0);
      CHECK(g && g->st == lvq::REFILLED && R.vBelow == lvq::V_DEF && R.read[1] == "ONL \xB7 Def?"); }
    // ---- 2.0x away from a level, 1.5x at one; merge of neighbours; the span limit
    { Tracker T; T.big = 10; const double tk = 1.0; lvq::Params P; P.boxTicks = 1; lvq::Memory M;
      std::vector<pfb::Level> L = lv({ { "PDH", 120.0 } });
      // offers: 120 (at PDH) 17 lots, 121 17 lots, 150 (away) 17 lots, 160 30 lots, 140 / 141 / 142 10 lots each
      T.onEvent(ev(NEW, 0, 120, 17, 1, 1000)); T.onEvent(ev(NEW, 0, 121, 17, 2, 1000)); T.onEvent(ev(NEW, 0, 150, 17, 3, 1000));
      T.onEvent(ev(NEW, 0, 160, 40, 4, 1000)); for (int k = 0; k < 3; ++k) T.onEvent(ev(NEW, 0, 140 + k, 10, 10 + k, 1000));
      T.onEvent(ev(NEW, 0, 500, 500, 99, 1000));                                                  // far beyond SPAN: ignored
      T.sortSegs();
      const lvq::Result R = lvq::build(T, L, 110.0, tk, 1000 + 3600, 1, P, M);
      // average of 7 boxes = (17+17+17+30+30)/7 lots ~ 15.9 -> 17 = 1.07x? use the real ratios
      double avg = (17 + 17 + 17 + 30 + 10 * 3) / 7.0; (void)avg;
      const lvq::Group* atL = groupAt(R, 0, 120.5); const lvq::Group* away = groupAt(R, 0, 150.5); const lvq::Group* big = groupAt(R, 0, 160.5);
      CHECK(big && big->ratio >= 2.0 && !away);   // 17 lots away from a level: under 2.0x, not shown
      CHECK(!atL);                                // 17 lots at the level: 1.07x, under 1.5x
      lvq::Params Q = P; Q.levelX = 0.9; lvq::Memory M2; const lvq::Result R2 = lvq::build(T, L, 110.0, tk, 1000 + 3600, 1, Q, M2);
      const lvq::Group* m = groupAt(R2, 0, 120.5); CHECK(m && m->lo == 120.0 && m->hi == 122.0);   // 120 and 121 merged (same side, state, level)
      bool far = false; for (const auto& g : R.groups) if (g.lo >= 499) far = true; CHECK(!far); }
    // ---- params file
    { lvq::Params P; std::string why;
      CHECK(lvq::parseParams("VERSION|1\nMARKET|ES\nSHOW_X|2.5\nLEVEL_X|1.7\nPROVEN|runs,Abs\n", "ES", P, why) && P.showX == 2.5 && P.levelX == 1.7 && P.proven[lvq::V_RUNS] && P.proven[lvq::V_ABS] && !P.proven[lvq::V_DEF]);
      lvq::Params Q; CHECK(!lvq::parseParams("VERSION|1\nMARKET|NQ\n", "ES", Q, why) && Q.showX == 2.0);
      CHECK(!lvq::parseParams("VERSION|1\nMARKET|ES\nSHOW_X|9\n", "ES", Q, why) && Q.showX == 2.0);
      CHECK(lvq::parseParams("VERSION|1\nMARKET|ES\nSHOW_X|1.2\nLEVEL_X|1.5\n", "ES", Q, why) && Q.levelX == 1.2); }   // LEVEL_X never above SHOW_X
    // ---- bad input never crashes
    { Tracker T; lvq::Params P; lvq::Memory M; std::vector<pfb::Level> L;
      CHECK(!lvq::build(T, L, NAN, 0.25, 1000, 1, P, M).ok && !lvq::build(T, L, 100, 0, 1000, 1, P, M).ok && lvq::build(T, L, 100, 0.25, 1000, 1, P, M).ok);
      CHECK(lvq::shortName("LonHI/ONH") == "LHI" && lvq::shortName("PDL") == "PDL" && lvq::boxTicksFor("NQ") == 20); }
    // ---- review fixes
    { Tracker T; T.big = 20; T.pullBox = 1.0;   // ES box 1 pt: a re-price inside the box is not a pull, out of it is
      T.onEvent(ev(NEW, 1, 7200.00, 50, 1, 1000)); T.onEvent(ev(MOD, 1, 7200.25, 50, 1, 1100));
      CHECK(T.pulls.empty() && T.live.size() == 1);
      T.onEvent(ev(MOD, 1, 7198.00, 50, 1, 1200)); CHECK(T.pulls.size() == 1); }
    { Tracker T; T.big = 5; const double tk = 0.25; lvq::Params P; P.boxTicks = 20; lvq::Memory M;   // filled AND traded through before any build: the level is broken
      std::vector<pfb::Level> L = lv({ { "PDH", 26724 } });
      T.onEvent(ev(NEW, 0, 26730, 25, 1, 7000)); T.onEvent(ev(NEW, 0, 26900, 5, 3, 7000)); T.onEvent(ev(NEW, 0, 26950, 5, 4, 7000));
      T.onEvent(ev(FILL, 1, 26730, 25, 1, 10700)); T.sortSegs();
      const lvq::Result R = lvq::build(T, L, 26760, tk, 10800, 7, P, M);
      CHECK(M.broken.count("PDH") == 1 && R.vBelow == lvq::V_BROKEN); }
    { Tracker T; T.big = 20; const double tk = 0.25; lvq::Params P; P.boxTicks = 4; lvq::Memory M;   // two levels in one box share its node in the read
      std::vector<pfb::Level> L = lv({ { "ONL", 7200.25 }, { "PDL", 7200.75 } });
      T.onEvent(ev(NEW, 1, 7200.0, 200, 1, 1000)); for (int k = 0; k < 6; ++k) T.onEvent(ev(NEW, 1, 7150.0 - 5 * k, 20, 10 + k, 1000)); T.sortSegs();
      const lvq::Result R = lvq::build(T, L, 7203, tk, 3000, 1, P, M);
      CHECK(R.lvlBelow == 1 && R.vBelow == lvq::V_HOLD); }
    { std::vector<pfb::Level> o; CHECK(pfb::decLevels("1000|PDH@7200@55@extra;ONL@7100@-1", 1000, o) && o.size() == 2);   // extra fields accepted
      std::vector<pfb::Level> e; e.push_back(pfb::Level()); e.back().name = "X"; e.back().px = NAN; e.push_back(pfb::Level()); e.back().name = "Y"; e.back().px = 5;
      CHECK(pfb::encLevels(7, e) == "7|Y@5@-1"); }
    { // (review L2) a 500-lot wall pulled, then one new 25-lot order there: still PULLED (only the re-arrived lots net out)
      lqp::Tracker T; T.big = 25; T.pullBox = 1.0;
      T.onEvent(ev(lqp::NEW, 1, 7199.0, 500, 1, 1000)); T.onEvent(ev(lqp::DEL, 1, 7199.0, 500, 1, 1600)); T.onEvent(ev(lqp::NEW, 1, 7199.0, 25, 2, 1650));
      for (int k = 0; k < 3; ++k) T.onEvent(ev(lqp::NEW, 1, 7195.0 + k, 25, 10 + k, 1000));   // other bid boxes (the strip's average)
      T.sortSegs(); lvq::Params P; P.boxTicks = 4; lvq::Memory M; std::vector<pfb::Level> L; pfb::Level l; l.name = "ONL"; l.px = 7199.5; L.push_back(l);
      const lvq::Result R = lvq::build(T, L, 7203.0, 0.25, 1700, 1, P, M);
      long long pulled = -1; for (const auto& x : R.nodes) if (x.side == 1 && 7199.0 >= x.lo && 7199.0 < x.hi) pulled = x.pulled;
      CHECK(pulled == 475); }
    std::printf(fails ? "FAILED %d of %d\n" : "ALL PASS: %d checks\n", fails ? fails : n, n);
    return fails ? 1 : 0;
}
