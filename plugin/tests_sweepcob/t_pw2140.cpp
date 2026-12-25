// t_pw2140.cpp - Price Wave 2.14.0 (Rassul 2026-12-21 18:40 CT "when i move the mouse on 3m ltf , it shows on the session chart , but not vice
// versa"): the price under the mouse on the Session Candles chart (lsSessionCandles 1.5.0, LRA_XHS_<market>) is drawn on the price chart as a thin
// grey line while the post is under 1.5 s old and newer than this chart's own mouse post; calc redraws the chart for a new post (at most every
// 180 ms) and once more to clear a stale line. Mock-SDK host test (ES 3-minute Dec 16):
//   g++ -std=c++17 -DLSPERF_FAKE -DHB_FAKE -fsanitize=address,undefined -Wall -Wextra -Wno-misleading-indentation -Wno-unknown-pragmas
//   -I../tests_liqprofile/mock -I.. t_pw2140.cpp -o x && ./x   (run from tests_sweepcob)
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static int xhsLines(const mock::Host& h, int y) { int n = 0; for (size_t i = 1; i < h.draws.size(); ++i) { const mock::Draw& a = h.draws[i - 1]; const mock::Draw& b = h.draws[i];
    if (a.type == "move" && b.type == "line" && b.pen == (COLOR)SWC_C_XHS && a.y == y && b.y == y && a.x <= h.paneLeft + 1 && b.x >= h.paneRight - 1) ++n; } return n; }
static std::string rd(const char* p) { std::ifstream f(p, std::ios::binary); std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()); return s; }
int main() {
    chk(std::string(swc::VERSION) == "2.21.0", "Price Wave 2.21.0");
    {   const std::string src = rd("../SweepCob.cpp"); size_t n = 0, p = 0; while ((p = src.find("p->setVersion(\"2.21.0\")", p)) != std::string::npos) { ++n; ++p; }
        chk(n == 6, "the six builds say 2.21.0 (" + std::to_string(n) + ")"); }
    const std::string root = "pw2140_tmp"; mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir((root + "/InvestorRT/rtx/lsFlexLevels").c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "es3"; es.seconds = 180; es.tick = 0.25f; es.barW = 3; mock::current = &es;
    { std::ifstream in("es3m_1216.txt"); long long t; double o, h, l, c, v; std::vector<mock::Bar> all;
      while (in >> t >> o >> h >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; all.push_back(b); }
      es.bars.assign(all.end() - 1500, all.end()); }
    float lo = 1e9f, hi = -1e9f; for (size_t i = es.bars.size() - 300; i < es.bars.size(); ++i) { lo = std::min(lo, es.bars[i].low); hi = std::max(hi, es.bars[i].high); }
    es.paneTop = 0; es.paneBottom = 800; es.paneLeft = 0; es.paneRight = 1800; es.priceBase = lo; es.ppp = 800.0f / (hi - lo);
    es.visFrom = (int)es.bars.size() - 300; es.visTo = (int)es.bars.size() - 1;
    swcTestClock = (long long)es.bars.back().time + 600;
    SweepCobZig* x = static_cast<SweepCobZig*>(CreateExtension());
    x->calc(0); x->calc(0);
    SWState* S = x->slot_.get(x, false); chk(S != nullptr, "state");
    if (!S) return 1;
    const float px = (lo + hi) / 2; const int y = (int)(es.paneBottom - (px - lo) * es.ppp);
    char b[32]; std::snprintf(b, sizeof b, "%.10g", (double)px);
    // a fresh post from the session chart: the line across the pane at its price
    bb::bbSet("LRA_XHS_ES", std::to_string(cbxSteadyMs()) + "|" + b); es.draws.clear(); x->draw();
    chk(xhsLines(es, y) == 1 && S->xsDrawn, "the session chart's mouse price: one grey line across the pane at y " + std::to_string(y));
    // the mouse moved onto this chart (its own post is newer): no line
    {   RTX_EVENT e; std::memset(&e, 0, sizeof e); e.type = E_MOUSE_MOVE; e.v.mouse.price = px + 3; S->xhMs = -100000; x->mouse(&e);
        es.draws.clear(); x->draw(); chk(xhsLines(es, y) == 0 && !S->xsDrawn, "the mouse on this chart (its own post newer): no line"); S->xhMs = -100000; }
    // stale (1.6 s): no line
    bb::bbSet("LRA_XHS_ES", std::to_string(cbxSteadyMs() - 1600) + "|" + b); es.draws.clear(); x->draw(); chk(xhsLines(es, y) == 0, "a post over 1.5 s old: no line");
    // another market: no line; garbled: no line
    bb::bbSet("LRA_XHS_ES", std::string()); bb::bbSet("LRA_XHS_NQ", std::to_string(cbxSteadyMs()) + "|" + b); es.draws.clear(); x->draw(); chk(xhsLines(es, y) == 0, "another market's post: no line");
    bb::bbSet("LRA_XHS_NQ", std::string()); bb::bbSet("LRA_XHS_ES", std::to_string(cbxSteadyMs()) + "|abc"); es.draws.clear(); x->draw(); chk(xhsLines(es, y) == 0, "a garbled post: no line");
    // outside the pane: no line
    bb::bbSet("LRA_XHS_ES", std::to_string(cbxSteadyMs()) + "|" + std::to_string(hi + 500)); es.draws.clear(); x->draw(); chk(!S->xsDrawn, "a price off the pane: no line");
    // calc: a new post -> one redraw; the same post again -> none; a stale line -> one redraw to clear it
    {   S->xsPollMs = -100000; S->xsInvMs = -100000; S->xsPx = 0; const int i0 = es.invalidates;
        bb::bbSet("LRA_XHS_ES", std::to_string(cbxSteadyMs()) + "|" + b); x->calc(0); chk(es.invalidates == i0 + 1, "calc: a new session-chart post redraws this chart");
        S->xsPollMs = -100000; x->calc(0); chk(es.invalidates == i0 + 1, "calc: the same post: no second redraw");
        es.draws.clear(); x->draw(); chk(S->xsDrawn, "drawn");
        bb::bbSet("LRA_XHS_ES", std::to_string(cbxSteadyMs() + 0) + "|" + std::to_string(px + 1)); S->xsPollMs = -100000; x->calc(0); chk(es.invalidates == i0 + 1, "calc: a newer price within 180 ms of the last redraw waits");
        S->xsInvMs -= 200; S->xsPollMs = -100000; x->calc(0); chk(es.invalidates == i0 + 2, "calc: after 180 ms it redraws for the newer price");
        bb::bbSet("LRA_XHS_ES", std::to_string(cbxSteadyMs() - 2000) + "|" + b); S->xsPollMs = -100000; x->calc(0); chk(es.invalidates == i0 + 3 && !S->xsDrawn, "calc: the line went stale: one redraw to clear it");
        S->xsPollMs = -100000; x->calc(0); chk(es.invalidates == i0 + 3, "calc: nothing more after it is cleared"); }
    // (2.15.0, Rassul 2026-12-22 09:17-09:28 CT "i should see something like a cross hair or highlight on the 3 min chart ltf") calc comes only every
    // few seconds: a 200 ms clock of its own looks for the session chart's mouse; the price stands on the line; the mouse resting = no redraws
    {   chk(S->xtOn && mock::timers().count(S->xtId) == 1 && mock::timers()[S->xtId] == 200, "its own 200 ms clock runs on the price chart");
        RTX_EVENT t; std::memset(&t, 0, sizeof t); t.type = 0; t.v.timer.id = S->xtId; auto tick = [&]() { S->xsPollMs = -100000; return x->timer(&t); };
        S->xsInvMs = -100000; S->xsPx = 0; int i0 = es.invalidates; bb::bbSet("LRA_XHS_ES", std::to_string(cbxSteadyMs()) + "|" + b);
        chk(tick() == RTX_OK && es.invalidates == i0 + 1, "the clock alone (no calc) redraws for the session chart's mouse");
        es.draws.clear(); x->draw(); chk(xhsLines(es, y) == 1 && S->xsDrawn, "drawn at its price");
        int lab = 0; const std::string want = swc::pivotPx((double)px, 0.25); for (const mock::Draw& q : es.draws) if (q.type == "text" && q.text == want && std::abs((q.y) - y) <= 8) ++lab; chk(lab == 1, "the price on the line: " + want);
        S->xsInvMs = -100000; i0 = es.invalidates; bb::bbSet("LRA_XHS_ES", std::to_string(cbxSteadyMs() + 0) + "|" + b); tick(); chk(es.invalidates == i0, "the same price posted again (the mouse rests): no redraw");
        bb::bbSet("LRA_XHS_ES", std::to_string(cbxSteadyMs() - 2000) + "|" + b); tick(); chk(es.invalidates == i0 + 1 && !S->xsDrawn, "the mouse left: one redraw clears the line");
        tick(); tick(); chk(es.invalidates == i0 + 1, "nothing to show: the clock never redraws");
        t.v.timer.id = 1; chk(x->timer(&t) == RTX_FAIL, "another indicator's timer is not used up"); }
    {   RTX_EVENT t; std::memset(&t, 0, sizeof t); t.v.timer.id = S->xtId; bb::bbSet("LRA_XHS_ES", std::to_string(cbxSteadyMs()) + "|" + std::to_string(hi + 500)); S->xsInvMs = -100000; S->xsPx = 0; const int i0 = es.invalidates;
        for (int k = 0; k < 5; ++k) { S->xsPollMs = S->xsInvMs = -100000; x->timer(&t); es.draws.clear(); x->draw(); } chk(es.invalidates == i0 + 1 && !S->xsDrawn, "a price off this pane: one redraw, then nothing"); }
    bb::bbSet("LRA_XHS_ES", std::string());
    const int tid = S->xtId;
    x->destroy(); chk(mock::timers().count(tid) == 0 && SweepCobZig::xhsTimers().empty(), "the clock stops with the indicator"); 
    { RTX_EVENT t; std::memset(&t, 0, sizeof t); t.v.timer.id = tid; chk(x->timer(&t) == RTX_FAIL, "a late tick after it is gone does nothing"); }
    delete x; mock::current = nullptr;
    std::printf("t_pw2140: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
