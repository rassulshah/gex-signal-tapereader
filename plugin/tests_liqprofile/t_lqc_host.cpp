// t_lqc_host.cpp -- the WHOLE lsLiquidityColumn (LiquidityColumn.cpp) on the mock SDK: two charts on one DLL, the Limit Profile's slot,
// lsLiqProfile's record (fresh / stale / malformed / none), the boxes, ratios and LPoc line inside their places, a broken wave, low feed
// cover (its own bottom row), a down wave, decided boxes drawn as lsLiqProfile's traces, the LPoc line's start (the extreme candle) and end (the
// column, or before a Delta / BIG column), a symbol change, removal (the width request is cleared), the status file.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Imock -I.. -I<plugin> t_lqc_host.cpp ; run from tests_liqprofile
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../LiquidityColumn.cpp"
#include <cstdio>
#include <fstream>
#include <sstream>
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

static const unsigned long T0 = 1796860800UL;   // 2026-12-10 00:00 UTC (the mock's getLocaltime is gmtime: local seconds = epoch seconds)
static void bars(mock::Host& H, int n, unsigned long t0, int spb) {
    H.bars.clear(); for (int i = 0; i < n; ++i) { mock::Bar b; b.time = t0 + (unsigned long)(i + 1) * (unsigned long)spb; b.open = 104; b.high = 106; b.low = 103; b.close = 105; H.bars.push_back(b); }
}
static std::string key(const char* pfx, const mock::Host& H) { return bb::key(pfx, H.symbol, H.seconds, H.chart); }
static void slot(const mock::Host& H, int l, int r) { bb::Rect R; R.l = l; R.r = r; R.t = H.paneTop; R.b = H.paneBottom; bb::bbSet(key("LRA_LCR_", H), bb::encBanner(1, R)); }
static int count(const mock::Host& H, const char* type) { int k = 0; for (const mock::Draw& d : H.draws) if (d.type == type) ++k; return k; }
static bool hasText(const mock::Host& H, const std::string& t) { for (const mock::Draw& d : H.draws) if (d.type == "text" && d.text == t) return true; return false; }
static std::string get(const std::string& p) { std::ifstream f(p.c_str(), std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static void cycle(cppExtension* x, mock::Host& H) { mock::current = &H; H.draws.clear(); x->calc(0); x->draw(); }
static lqc::Col upCol(unsigned long t2) {   // Rly 100 -> 112 (box 1 point = 20 px on the mock): box 0 5.6x, box 3 1.5x, box 1 jump
    lqc::Col c; c.dir = 1; c.org = 100; c.ext = 112; c.t2 = (long long)t2; c.cover = 1; c.minBox = 1200;
    c.ls[0] = 6000; c.ls[1] = 0; c.ls[2] = 400; c.ls[3] = 2000; c.ls[4] = 300; c.ls[5] = 300; c.ls[6] = 300; c.ls[7] = 300;
    c.bp[0] = 100.25; c.bl[0] = 4000; c.bp[1] = 0; c.bl[1] = 0; c.bp[3] = 103.5; c.bl[3] = 2000;
    return c;
}

int main() {
    const std::string root = "lqc_host_tmp";
    setenv("USERPROFILE", root.c_str(), 1);
    const std::string statusES = root + "\\InvestorRT\\rtx\\lsFlexLevels\\LiquidityColumn.status-ESZ26-es3-180.txt";
    std::remove(statusES.c_str());
    mock::Host es, gc;
    es.symbol = "ESZ26"; es.root = "ES"; es.chart = "es3"; es.seconds = 180; es.tick = 0.25f; bars(es, 60, T0, 180);
    gc.symbol = "GCG27"; gc.root = "GC"; gc.chart = "gc3"; gc.seconds = 180; gc.tick = 0.1f; bars(gc, 40, T0, 180);
    for (const mock::Host* H : { &es, &gc }) for (const char* p : { "LRA_LCW_", "LRA_LCR_", "LRA_LCD_", "LRA_LVW_", "LRA_COLK_", "LRA_COLT_", "LRA_COLB_", "LRA_COLD_" }) bb::bbSet(key(p, *H), std::string());
    mock::current = &es; cppExtension* x = CreateExtension();
    x->setup(); x->init();
    // 1. the width request (130 px) on the first calc; no slot = nothing drawn
    cycle(x, es);
    { std::string v; CHECK(bb::bbGet(key("LRA_LCW_", es), v) && v.substr(v.find('|')) == "|130"); }
    CHECK(es.draws.empty());
    CHECK(get(statusES).find("VERSION,lsLiquidityColumn 1.0.0,LiqColumnLogic 1.0.0") == 0);
    // 2. a slot, no Liq Profile on the chart / Liq Profile but no wave
    slot(es, 1500, 1630);
    cycle(x, es);
    CHECK(hasText(es, "< Liquidity") && hasText(es, "no Liq Profile") && count(es, "box") == 1);   // the background only
    bb::bbSet(key("LRA_LVW_", es), "1|92");
    cycle(x, es); CHECK(hasText(es, "no Rly / Cob"));
    // 3. a record: the boxes at 1.5x+, the ratios, the header, the LPoc line from the extreme candle to the column
    const unsigned long t2 = es.bars[49].time;   // the Rly high candle = bar 49
    lqc::Col c = upCol(t2);
    const lqc::View v = lqc::view(c);
    CHECK(v.shown[0] && v.shown[3] && v.nShown == 2 && v.first == 0 && v.lpoc == 100.25);   // box 0 shown first: its own price beats box 1 (none)
    bb::bbSet(key("LRA_LCD_", es), lqc::enc(lqcNowMs(), c));
    cycle(x, es);
    CHECK(v.ratio[0] == 5.0 && v.ratio[3] == 1.7 && hasText(es, "Up " + lqc::hm12((long long)t2)));
    CHECK(hasText(es, "LPoc 100.25") && hasText(es, "5.0x") && hasText(es, "1.7x"));
    {   int violet = 0, lpocLines = 0; bool inside = true;
        for (const mock::Draw& d : es.draws) {
            if (d.type == "box" && d.color == C_VIOLET) { ++violet; if (d.x < 1500 || d.r > 1630 || d.y < es.paneTop || d.b > es.paneBottom) inside = false; }
            if (d.type == "text") { const int tx = d.width == 1 ? (d.x + d.r) / 2 : d.x; if (tx < 1500 || tx > 1630) inside = false; }
            if (d.type == "line" && d.pen == C_LPOC) ++lpocLines;
        }
        CHECK(violet == 2 && inside && lpocLines == 1);
        // the LPoc line: from bar 49's centre (x 50 + 49 x 10 on the mock) to the column at the LPoc's height
        bool ok = false; for (size_t i = 1; i < es.draws.size(); ++i) { const mock::Draw& d = es.draws[i];
            if (d.type == "line" && d.pen == C_LPOC) ok = es.draws[i - 1].type == "move" && es.draws[i - 1].x == 50 + 49 * 10 && d.x == 1499 && d.y == es.draws[i - 1].y && d.y == (short)(es.paneBottom - (100.25f - es.priceBase) * 20); }
        CHECK(ok);
        // box 0 = 100..101 on the mock scale (20 px a point), anchored at the right edge, pointing left
        bool b0 = false; for (const mock::Draw& d : es.draws) if (d.type == "box" && d.color == C_VIOLET && d.r == 1630 - 6 && d.y == 1000 - 21 * 20 + 1) b0 = true;
        CHECK(b0);
        // no ratio label overlaps a bar or another label
        std::vector<mock::Draw> R; for (const mock::Draw& d : es.draws) if ((d.type == "box" && d.color == C_VIOLET)) R.push_back(d);
        for (const mock::Draw& d : es.draws) if (d.type == "text" && d.text.back() == 'x') for (const mock::Draw& b : R) CHECK(!(d.x > b.x && d.x < b.r && d.y > b.y && d.y < b.b));
    }
    // 3b. a Delta column between the price area and the Levels column (published widths): the LPoc line stops before it
    {   const long long nm = lqcNowMs(); cb::publish(cb::LEVELS, es.symbol, es.seconds, es.chart, nm, 632); cb::publish(cb::DELTA, es.symbol, es.seconds, es.chart, nm, 80);
        cycle(x, es);   // axis 1978 (the mock's scale rect): Levels 1346-1978, Delta 1266-1346 -> the line ends at 1265
        bool ok = false; for (size_t i = 1; i < es.draws.size(); ++i) if (es.draws[i].type == "line" && es.draws[i].pen == C_LPOC) ok = es.draws[i].x == 1265 && es.draws[i - 1].x == 540;
        CHECK(ok);
        cb::clear(cb::DELTA, es.symbol, es.seconds, es.chart); cb::clear(cb::LEVELS, es.symbol, es.seconds, es.chart); cycle(x, es);
        ok = false; for (const mock::Draw& d : es.draws) if (d.type == "line" && d.pen == C_LPOC) ok = d.x == 1499; CHECK(ok); }
    // 3c. decided boxes are lsLiqProfile's traces: box 0 absorbed (held: a green outline, "A 2.6x 410 F"), box 3 broke with its orders pulled (grey)
    {   lqc::Col tcol = c; tcol.st[0] = 'A'; tcol.tr[0] = 2.6; tcol.fl[0] = 410; tcol.st[3] = 'P'; tcol.tr[3] = 1.9; tcol.pl[3] = 300;
        bb::bbSet(key("LRA_LCD_", es), lqc::enc(lqcNowMs(), tcol)); cycle(x, es);
        int g = 0, gr = 0, vi = 0; for (const mock::Draw& d : es.draws) if (d.type == "box") { if (d.border == C_TR_G && d.pat == PAT_HOLLOW) ++g; if (d.border == C_TR_X && d.pat == PAT_HOLLOW) ++gr; if (d.color == C_VIOLET) ++vi; }
        CHECK(g == 1 && gr == 1 && vi == 0);
        CHECK(hasText(es, "A 2.6x") && hasText(es, "410 F") && hasText(es, "P 1.9x") && !hasText(es, "300 pulled"));   // 60 px of lots in a 57 px outline: left out
        bool col = false, gry = false; for (const mock::Draw& d : es.draws) { if (d.type == "text" && d.text == "A 2.6x") col = d.color == C_TX_G; if (d.type == "text" && d.text == "P 1.9x") gry = d.color == C_TAG; }
        CHECK(col && gry);
        // the lots sit inside their own outline
        int bx0 = 0, bx1 = 0, by0 = 0, by1 = 0; for (const mock::Draw& d : es.draws) if (d.type == "box" && d.border == C_TR_G) { bx0 = d.x; bx1 = d.r; by0 = d.y; by1 = d.b; }
        bool in410 = false; for (const mock::Draw& d : es.draws) if (d.type == "text" && d.text == "410 F") in410 = d.x <= bx1 && d.x - 5 * 6 >= bx0 && d.y >= by0 - 8 && d.y <= by1; CHECK(in410);
        bb::bbSet(key("LRA_LCD_", es), lqc::enc(lqcNowMs(), c)); }
    // 4. a stale record (over 10 min): nothing but the reason
    bb::bbSet(key("LRA_LCD_", es), lqc::enc(lqcNowMs() - 601000, c));
    cycle(x, es); CHECK(hasText(es, "Liq Profile stopped") && count(es, "box") == 1 && count(es, "line") == 1);   // background + separator
    // 5. a malformed record
    bb::bbSet(key("LRA_LCD_", es), std::to_string(lqcNowMs()) + "|1|100|112");
    cycle(x, es); CHECK(hasText(es, "bad record: fields"));
    bb::bbSet(key("LRA_LCD_", es), "garbage");
    cycle(x, es); CHECK(hasText(es, "bad record"));
    // 6. a broken wave (frozen): "broken" in the header, the dim fill; low cover: "MBO 60% of pullback"
    lqc::Col f = c; f.frozen = true; f.cover = 0.6;
    bb::bbSet(key("LRA_LCD_", es), lqc::enc(lqcNowMs(), f));
    cycle(x, es);
    CHECK(hasText(es, "Up " + lqc::hm12((long long)t2) + " broken") && hasText(es, "MBO 60% of pullback"));
    {   int mboY = -1; for (const mock::Draw& d : es.draws) if (d.type == "text" && d.text == "MBO 60% of pullback") mboY = d.y;   // its own row: no bar reaches it
        bool clear = mboY > 0; for (const mock::Draw& d : es.draws) if (d.type == "box" && d.color != 0x00101010 && d.b > mboY - 8) clear = false; CHECK(clear); }
    { int dim = 0, full = 0; for (const mock::Draw& d : es.draws) if (d.type == "box") { if (d.color == C_VIOLET_DIM) ++dim; if (d.color == C_VIOLET) ++full; } CHECK(dim == 2 && full == 0); }
    // 7. the extreme candle off the chart (older than every bar): the line starts at the pane's left edge
    lqc::Col o = c; o.t2 = (long long)T0 - 3600;
    bb::bbSet(key("LRA_LCD_", es), lqc::enc(lqcNowMs(), o));
    cycle(x, es);
    { bool ok = false; for (size_t i = 1; i < es.draws.size(); ++i) if (es.draws[i].type == "line" && es.draws[i].pen == C_LPOC) ok = es.draws[i].x == 1499 && es.draws[i - 1].x == es.paneLeft + 1; CHECK(ok); }
    // 8. a down wave (Cob 112 -> 100, offers): box 0 = 111..112
    lqc::Col dn; dn.dir = -1; dn.org = 112; dn.ext = 100; dn.t2 = (long long)t2; dn.cover = 1; dn.minBox = 10;
    for (int i = 0; i < lqc::ZONE; ++i) { dn.ls[i] = 100; }
    dn.ls[0] = 900; dn.bp[0] = 111.5; dn.bl[0] = 600;
    bb::bbSet(key("LRA_LCD_", es), lqc::enc(lqcNowMs(), dn));
    cycle(x, es);
    CHECK(hasText(es, "Down " + lqc::hm12((long long)t2)) && hasText(es, "LPoc 111.50"));
    { bool b0 = false; for (const mock::Draw& d : es.draws) if (d.type == "box" && d.color == C_VIOLET && d.y == 1000 - 32 * 20 + 1 && d.b == 1000 - 31 * 20) b0 = true; CHECK(b0); }
    // 9. the second chart on the same DLL: its own state and keys (no slot there = nothing drawn); the ES chart is untouched
    cycle(x, gc);
    CHECK(gc.draws.empty() && gc.data != nullptr && gc.data != es.data);
    { std::string v2; CHECK(bb::bbGet(key("LRA_LCW_", gc), v2) && !v2.empty()); }
    slot(gc, 1400, 1530); cycle(x, gc); CHECK(hasText(gc, "no Liq Profile"));
    cycle(x, es); CHECK(hasText(es, "LPoc 111.50"));
    // 10. the status file
    {   LCState* S = static_cast<LCState*>(es.data); S->statusMs = -100000; cycle(x, es);
        const std::string st = get(statusES);
        CHECK(st.find("RECORD,ok") != std::string::npos && st.find("WAVE,down,origin 112,extreme 100") != std::string::npos && st.find("LPOC,111.50 box 0 (first highlighted 0)") != std::string::npos);
        CHECK(st.find("PLACE,Limit Profile slot 1500-1630") != std::string::npos); }
    // 11. a symbol change (a roll): the old width request is cleared, the new one posted, the cached record dropped
    {   const std::string oldKey = key("LRA_LCW_", es);
        es.symbol = "ESH27"; for (const char* p : { "LRA_LCW_", "LRA_LCR_", "LRA_LCD_" }) bb::bbSet(key(p, es), std::string());
        cycle(x, es);
        std::string v3; CHECK(!bb::bbGet(oldKey, v3)); CHECK(bb::bbGet(key("LRA_LCW_", es), v3) && !v3.empty());
        CHECK(es.draws.empty());   // no slot for the new contract yet
        LCState* S = static_cast<LCState*>(es.data); CHECK(S && !S->recOk && S->sym == "ESH27"); }
    // 12. a too narrow slot or one outside the pane: nothing drawn
    slot(es, 1500, 1560); cycle(x, es); CHECK(es.draws.empty());
    slot(es, -10, 120); cycle(x, es); CHECK(es.draws.empty());
    // 13. removal: the width request goes, the slot is released (both charts)
    mock::current = &es; x->destroy(); { std::string v4; CHECK(!bb::bbGet(key("LRA_LCW_", es), v4)); } CHECK(es.data == nullptr);
    mock::current = &gc; x->destroy(); { std::string v5; CHECK(!bb::bbGet(key("LRA_LCW_", gc), v5)); } CHECK(gc.data == nullptr);
    // 14. draw before any calc never creates the state
    { mock::Host h; h.symbol = "NQZ26"; h.chart = "n"; h.seconds = 180; bars(h, 5, T0, 180); mock::current = &h; x->draw(); CHECK(h.data == nullptr && h.draws.empty()); }
    delete static_cast<LiquidityColumn*>(x);
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
