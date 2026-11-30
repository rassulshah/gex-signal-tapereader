// t_wavestory.cpp - WaveStory.h 1.1.0: the Trend, the event line, the Wave Volume lines.  g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -I<plugin> t_wavestory.cpp
#include "WaveStory.h"
#include <cassert>
#include <cstdio>
using namespace wvs;
static W w(int d, double x) { W a; a.dir = d; a.x = x; return a; }
static PW p(int d, double dr, double vx, double o, double e, double c, bool live = false) { PW a; a.dir = d; a.dr = dr; a.vx = vx; a.origin = o; a.ext = e; a.close = c; a.live = live; a.t = 1795602600; return a; }
int main() {
    // Trend: his crude chart 6:12 AM - up 0.8, 0.9, 1.5 against down 1.8, 1.4, 2.1 = sellers 1.7x
    { std::vector<W> v = { w(-1, 1.6), w(1, 1.4), w(-1, 1.8), w(1, 0.8), w(-1, 1.4), w(1, 0.9), w(-1, 2.1), w(1, 1.5) }; const Trend t = trend(v);
      assert(t.ok && t.side == -1 && std::fabs(t.ratio - 5.3 / 3.2) < 1e-9); assert(trendText(t) == "Trend: sellers 1.7x (down 5.3 v up 3.2), steady."); }
    { std::vector<W> v = { w(1, 1), w(-1, 1), w(1, 1), w(-1, 1), w(1, 1), w(-1, 1.1) }; const Trend t = trend(v); assert(t.ok && t.side == 0); assert(trendText(t) == "Trend: even (up 3.0 v down 3.1)."); }
    { std::vector<W> v = { w(1, 30), w(-1, 20), w(1, 40), w(-1, 25), w(1, 26), w(-1, 29) }; assert(trendText(trend(v), 1) == "Trend: buyers 1.3x (up 96 v down 74 ticks), steady."); }
    { std::vector<W> v = { w(1, 18000), w(-1, 26000), w(1, 1200), w(-1, 26000), w(1, 34800), w(-1, 26000) }; assert(trendText(trend(v), 2) == "Trend: sellers 1.4x (down 78k v up 54k), steady."); assert(amount(950, 2) == "950" && amount(1234, 2) == "1.2k" && amount(1234567, 2) == "1.2M"); }
    { std::vector<W> v = { w(1, 1), w(-1, 1) }; assert(!trend(v).ok && trendText(trend(v)).empty()); }
    { std::vector<W> v = { w(1, 1), w(-1, 3), w(1, 1), w(-1, 3), w(1, 1), w(-1, 3), w(1, 9) }; const Trend t = trend(v); assert(t.side == 1 && t.chg == 2); }   // flipped
    { std::vector<W> v = { w(1, 2), w(-1, 1), w(1, 2), w(-1, 1), w(1, 2), w(-1, 1), w(1, 4) }; const Trend t = trend(v); assert(t.side == 1 && t.chg == 1); }   // widening
    // digits / prices
    assert(px(84.1, 0.01) == "84.10" && px(1.09755, 0.00005) == "1.09755" && px(7335.5, 0.25) == "7335.50" && px(4056.4, 0.1) == "4056.4");
    std::vector<Lv> L = { { "LonHI", 84.10 }, { "LonLO", 83.40 } };
    // a break through a level: 1.8x+ distance, 2.0x+ volume, closed beyond
    { std::vector<PW> v = { p(1, 1.0, 1, 83.5, 83.8, 83.7), p(-1, 0.8, 1, 83.8, 83.6, 83.65), p(1, 2.4, 3.6, 83.6, 84.4, 84.35, true) }; const Ev e = eventOf(v, L, 0.4, 0.01);
      assert(e.kind == 1 && e.side == 1); assert(e.text == "BREAK  demand: up 2.4 through LonHI 84.10."); }
    // the same wave on light volume is only a level line
    { std::vector<PW> v = { p(1, 1.0, 1, 83.5, 83.8, 83.7), p(-1, 0.8, 1, 83.8, 83.6, 83.65), p(1, 2.4, 1.2, 83.6, 84.4, 84.35, true) }; const Ev e = eventOf(v, L, 0.4, 0.01);
      assert(e.kind == 2 && e.text == "Broke above LonHI 84.10: up 2.4."); }
    // a sweep: through the level and closed back
    { std::vector<PW> v = { p(1, 1.0, 1, 83.5, 83.9, 83.8), p(-1, 1.2, 1, 83.9, 83.37, 83.45, true) }; const Ev e = eventOf(v, L, 0.4, 0.01);
      assert(e.kind == 2 && e.side == 1 && e.text == "Swept LonLO 83.40 by 3 ticks, closed back above."); }
    // a break is dropped once half of it is retraced
    { std::vector<PW> v = { p(-1, 1, 1, 84.0, 83.7, 83.75), p(1, 1, 1, 83.7, 83.9, 83.85), p(-1, 2.0, 2.5, 83.9, 83.5, 83.52), p(1, 1.0, 1, 83.5, 83.75, 83.7, true) }; const Ev e = eventOf(v, {}, 0.4, 0.01); assert(e.kind != 1); }
    { std::vector<PW> v = { p(-1, 1, 1, 84.0, 83.7, 83.75), p(1, 1, 1, 83.7, 83.9, 83.85), p(-1, 2.0, 2.5, 83.9, 83.5, 83.52), p(1, 0.4, 1, 83.5, 83.6, 83.58, true) }; const Ev e = eventOf(v, {}, 0.4, 0.01);
      assert(e.kind == 1 && e.side == -1 && e.text == "BREAK  supply: down 2.0, new low 10:30 AM."); }
    // (1.1.0) shortening of the thrust, high to high, with the effort of the last push; merged with a level that is near
    { std::vector<PW> v = { p(1, 1, 1, 82.5, 83.00, 82.9), p(-1, 1, 1, 83.0, 82.8, 82.85), p(1, 1, 1, 82.8, 83.50, 83.4), p(-1, 1, 1, 83.5, 83.2, 83.25), p(1, 1, 1, 83.2, 83.80, 83.7), p(-1, 1, 1, 83.8, 83.6, 83.65), p(1, 1, 2.1, 83.6, 83.98, 83.9), p(-1, 0.5, 1, 83.98, 83.9, 83.92, true) };
      const Thrust t = thrustOf(v, 1); assert(t.ok && t.shorter && std::fabs(t.g[0] - 0.5) < 1e-9 && std::fabs(t.g[2] - 0.18) < 1e-9 && t.vx == 2.1);
      const Ev e = eventOf(v, {}, 0.4, 0.01); assert(e.kind == 3 && e.text == "Shortening: highs +50, +30, +18; push 2.1x - effort, little reward.");
      const Ev e2 = eventOf(v, L, 0.8, 0.01); assert(e2.kind == 3 && e2.text == "Shortening into LonHI 84.10: highs +50, +30, +18; push 2.1x - effort, little reward."); }
    { std::vector<PW> v = { p(-1, 1, 1, 84.5, 84.00, 84.1), p(1, 1, 1, 84.0, 84.2, 84.15), p(-1, 1, 1, 84.2, 83.90, 83.95), p(1, 1, 1, 83.9, 84.1, 84.05), p(-1, 1, 1, 84.1, 83.84, 83.9), p(1, 1, 1, 83.84, 84.0, 83.95), p(-1, 1, 0.6, 84.0, 83.82, 83.85, true) };
      const Ev e = eventOf(v, {}, 0.4, 0.01); assert(e.kind == 3 && e.text == "Shortening: lows -10, -6, -2; push 0.6x - no effort."); }
    { std::vector<PW> v = { p(1, 1, 1, 82.5, 83.00, 82.9), p(-1, 1, 1, 83.0, 82.8, 82.85), p(1, 1, 1, 82.8, 83.50, 83.4), p(-1, 1, 1, 83.5, 83.2, 83.25), p(1, 1, 1, 83.2, 83.80, 83.7), p(-1, 1, 1, 83.8, 83.6, 83.65), p(1, 1, 1.1, 83.6, 84.30, 84.2, true) };
      assert(!thrustOf(v, 1).shorter); }   // the last push added more: not shortening
    { std::vector<PW> v = { p(-1, 1, 1, 83.9, 83.6, 83.65), p(1, 1.0, 1, 83.6, 84.02, 83.98, true) }; const Ev e = eventOf(v, L, 0.4, 0.01); assert(e.kind == 4 && e.text == "Near LonHI 84.10 (8 ticks)."); }
    { std::vector<PW> v = { p(-1, 1, 1, 83.9, 83.6, 83.65), p(1, 1.0, 1, 83.6, 83.95, 83.9, true) }; assert(eventOf(v, L, 0.4, 0.01).kind == 0); }   // 15 ticks away is not near any more
    { std::vector<PW> v; assert(eventOf(v, L, 0.4, 0.01).kind == 0); std::vector<PW> u = { p(1, 1, 1, 83.6, 83.7, 83.65) }; assert(eventOf(u, L, 0, 0.01).kind == 0); }
    // Wave Volume lines
    assert(waveLine(1, 3.8, 7, false, 50, false, 100, 100) == "Up wave 3.8x, count 7 = 1.0x the down wave.");
    assert(waveLine(-1, 0.6, 0, false, 50, true, 27, 100) == "Down wave 0.6x = 0.27x the up wave (0.33) - light so far.");
    assert(waveLine(1, 5.0, 50, true, 50, false, 0, 0) == "Up wave 5.0x, count 50+.");
    assert(flowLine(-1, false, 2.9, 2, "", true, true) == "Last down wave: stops Big 2.9x (2 bursts), climax.");
    assert(flowLine(1, true, 0.4, 0, "", false, true).empty() && flowLine(1, true, 5.0, 1, "", false, false).empty());
    assert(flowLine(-1, false, 0, 0, "WPoc", false, true) == "Last down wave: run at WPoc.");
    auto tw = [](const std::string& s) { return (int)s.size() * 7; };
    assert(fit(std::string("abcdefghij"), 70, tw) == "abcdefghij" && fit(std::string("abcdefghij"), 49, tw) == "abcd..." && fit(std::string("abc"), 0, tw).empty());
    std::puts("t_wavestory: all passed"); return 0;
}
