// t_bpt120.cpp (2026-12-08 17:08 CT) lsBlockProfile 1.2.0: an overlapping new drawing replaces the old one; Rly + pullback sharing one candle both stay;
// his saved ES 3-hour file (6 tools, 2 overlapping) -> 5; the 3-hour view shows the ratio only and P's price only.
// Build: g++ -std=c++17 -fsanitize=address,undefined -Werror -Wall -Wextra -Wno-misleading-indentation -I.. t_bpt120.cpp -o t120 && ./t120
#include "../BlockProfileLogic.h"
#include <cstdio>
static int pass = 0, fail = 0;
static void C(bool ok, const char* what) { if (ok) ++pass; else { ++fail; std::printf("FAIL %s\n", what); } }
static bpt::Tool mk(long long a, double pa, long long b, double pb) { bpt::Tool t; t.t1 = a; t.p1 = pa; t.t2 = b; t.p2 = pb; return t; }
int main() {
    C(std::string(bpt::VERSION) == "1.2.2", "version");
    const long long H = 10800;
    { std::vector<bpt::Tool> T; bpt::addTool(T, mk(10 * H, 7320, 13 * H, 7205), H);
      bpt::addTool(T, mk(10 * H, 7319, 12 * H, 7222), H);              // redrawn over the same wave, one candle shorter
      C(T.size() == 1 && T[0].t2 == 12 * H, "overlap replaces"); }
    { std::vector<bpt::Tool> T; bpt::addTool(T, mk(10 * H, 7200, 13 * H, 7320), H);
      bpt::addTool(T, mk(13 * H, 7320, 16 * H, 7250), H);              // the pullback from the Rly's top candle
      C(T.size() == 2, "rly + pullback sharing the turn candle both stay"); }
    { std::vector<bpt::Tool> T; bpt::addTool(T, mk(10 * H, 7200, 13 * H, 7320), H);
      bpt::addTool(T, mk(12 * H, 7300, 16 * H, 7250), H);              // starts inside the first one
      C(T.size() == 1 && T[0].t1 == 12 * H, "overlap by 1 candle inside replaces"); }
    { std::vector<bpt::Tool> T; bpt::addTool(T, mk(10 * H, 7200, 11 * H, 7220), H);
      bpt::addTool(T, mk(10 * H, 7201, 11 * H, 7221), H);              // a one-candle tool drawn again (sameSpot)
      C(T.size() == 1 && T[0].p1 == 7201, "same spot still replaces"); }
    { const char* f = "BlockProfile 1.1.4\n1796659200 7319.5 1796641200 7206 7230.75 7235 ESZ6\n1796306400 7427.25 1796349600 7310.75 7399.5 7332.75 ESZ6\n"
        "1796371200 7370 1796587200 7265.5 7361.5 7293 ESZ6\n1795485600 7284 1795507200 7139.25 7267.25 7158.25 ESZ6\n1795190400 6879.5 1795431600 7311 6966.75 7268 ESZ6\n"
        "1796619600 7319.75 1796641200 7222 7294 7235 ESZ6\n";
      const std::vector<bpt::Tool> R = bpt::parse(f); const std::vector<bpt::Tool> D = bpt::dedupe(R, H);
      C(R.size() == 6 && D.size() == 5, "his ES 3-hour file: 6 -> 5"); C(D.back().t1 == 1796619600, "the latest drawing kept"); }
    {   // 3-hour view: compact text
      swc::WaveBox b; b.kind = 1; b.x = 2.13; C(swc::wbText(b, true) == "2.1x", "ratio only on htf");
      swc::WaveBox c; c.kind = 0; C(swc::wbText(c, true).empty(), "plain box: no text on htf"); }
    {   // P's line: no 1-hour cap on a 3-hour engine
      swc::Engine D; D.perSec = 10800; D.htfMode = true; C(D.htf(), "engine htf");
      swc::Engine E; E.perSec = 180; E.htfMode = true; C(!E.htf(), "3-min engine not htf"); }
    { std::vector<bpt::Tool> T; T.push_back(mk(1,1,2,2)); T.push_back(mk(3,3,4,4)); T.push_back(mk(5,5,6,6)); bpt::oneOnly(T); C(T.size() == 1 && T[0].t1 == 5, "(1.2.1) 3-hour: only the latest kept");
      std::vector<bpt::Tool> E; bpt::oneOnly(E); C(E.empty(), "(1.2.1) empty ok"); }
    std::printf("t_bpt120: %d pass, %d fail\n", pass, fail); return fail ? 1 : 0;
}
