// t_dt1994.cpp - Price Wave 1.99.4 (Rassul 2026-12-15 09:18-09:32 CT "a buy or sell trigger which is based on delta ... If there is a tpoc or tlpoc that
// is a bullish , and the candle low is below the high of the dnpivot and has positive delta , give a buy signal. 1 signal per pivot", picks "Pivot
// candle + next 3", "Any positive delta but also indicate the change in delta ratio", "Small arrow only", "Delta ratio", "A pivot at the 3H level",
// "\"3H\" before the ratio", the 3-hour chart too; delta-trigger-mockup v1.2): THE DELTA ARROW.
// Logic (dtTrigger / deltaMarks / dtText / dtLayout) + a mock-SDK host test (the 3-minute chart: a pivot low at the 3-hour LPoc with positive delta).
// g++ -std=c++17 -DLSPERF_FAKE -DHB_FAKE -fsanitize=address,undefined -Wall -Wextra -Wno-misleading-indentation -Wno-unknown-pragmas
//   -I../tests_liqprofile/mock -I.. t_dt1994.cpp -o x && ./x   (run from tests_sweepcob)
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static void burn(double s) { const std::clock_t a = std::clock(); volatile double x = 0; while ((double)(std::clock() - a) / CLOCKS_PER_SEC < s) x += 1; }
static bool hasText(const mock::Host& h, const std::string& s) { for (const mock::Draw& d : h.draws) if (d.type == "text" && d.text.find(s) != std::string::npos) return true; return false; }
// 40 flat candles (delta +-10) and a down pullback (a bullish Tpoc) whose pivot candle (25) has low 99 / high 101
static swc::Engine mk(std::map<long long, double>& dl) {
    swc::Engine D; D.rrGate = false; dl.clear();   // (2.9.0) the 1.99.4 delta rule (rrGate off); the universal-trigger arrow: t_trig280
    for (int i = 0; i < 40; ++i) { swc::Bar b; b.t = 1000 + i * 180; b.o = 100.5; b.h = 101.5; b.l = 100; b.c = 101; b.v = 500; D.B.push_back(b); dl[b.t] = (i % 2) ? 10 : -10; }
    D.B[25].l = 99; D.B[25].h = 101;
    swc::Wave p; p.s = 20; p.e = 25; p.dir = -1; p.tpoc = true; D.W.push_back(p);
    return D;
}
int main() {
    setenv("TZ", "UTC", 1); tzset();
    chk(std::string(swc::VERSION) == "2.13.1", "VERSION 1.99.4");
    std::map<long long, double> dl;
    // ---- the trigger ------------------------------------------------------------------------------------------------------------------------
    {   swc::Engine D = mk(dl); dl[D.B[25].t] = 30;   // the pivot candle +30; the 20 candles before |10| each -> 3.0x
        const auto M = swc::deltaMarks(D, dl, nullptr, 40);
        chk(M.size() == 1 && M[0].j == 25 && M[0].dir == 1 && M[0].d == 30 && std::fabs(M[0].x - 3.0) < 1e-9 && !M[0].h3, "a bullish Tpoc, its pivot candle +30: a Buy on the pivot candle, 3.0x");
        chk(M.size() == 1 && swc::dtText(M[0]) == "3.0x", "the text = the delta ratio"); }
    {   swc::Engine D = mk(dl); dl[D.B[25].t] = -30; dl[D.B[26].t] = -5; dl[D.B[27].t] = 20; D.B[27].l = 100.5;
        const auto M = swc::deltaMarks(D, dl, nullptr, 40);
        chk(M.size() == 1 && M[0].j == 27 && M[0].d == 20, "pivot -30, next -5, then +20 with its low under the pivot high: the Buy on the 2nd candle after"); }
    {   swc::Engine D = mk(dl); dl[D.B[25].t] = -30; dl[D.B[26].t] = 15; D.B[26].l = 101.2; dl[D.B[27].t] = -10; dl[D.B[28].t] = -10;
        const auto M = swc::deltaMarks(D, dl, nullptr, 40);
        chk(M.empty(), "a +15 candle whose low (101.2) stays over the pivot high (101): not near the pivot - no Buy"); }
    {   swc::Engine D = mk(dl); dl[D.B[25].t] = -30; D.B[26].l = 98.5; dl[D.B[26].t] = -20; dl[D.B[27].t] = 40;
        const auto M = swc::deltaMarks(D, dl, nullptr, 40);
        chk(M.empty(), "the pivot low taken out first (98.5 under 99): no Buy after it"); }
    {   swc::Engine D = mk(dl); for (int i = 25; i <= 28; ++i) dl[D.B[(size_t)i].t] = -10; dl[D.B[29].t] = 50;
        const auto M = swc::deltaMarks(D, dl, nullptr, 40);
        chk(M.empty(), "no positive delta on the pivot candle or the next 3 (the 4th after is too late)"); }
    {   swc::Engine D = mk(dl); dl.erase(D.B[25].t); dl[D.B[26].t] = 12;
        const auto M = swc::deltaMarks(D, dl, nullptr, 40);
        chk(M.size() == 1 && M[0].j == 26, "the pivot candle's delta unknown (volume at price not loaded): the next candle can trigger"); }
    {   swc::Engine D = mk(dl); dl[D.B[25].t] = 30; D.W[0].tpoc = false;
        chk(swc::deltaMarks(D, dl, nullptr, 40).empty(), "no Tpoc / TLpoc: no arrow");
        D.W[0].tlpoc = true; chk(swc::deltaMarks(D, dl, nullptr, 40).size() == 1, "a TLpoc: the arrow");
        D.W[0].tlpoc = false; D.W[0].tst = true; chk(swc::deltaMarks(D, dl, nullptr, 40).empty(), "a Tst alone: no arrow");
        D.W[0].tst = false; D.W[0].tpoc = true; D.W[0].live = true; chk(swc::deltaMarks(D, dl, nullptr, 40).size() == 1, "(1.99.8, Rassul 18:42 'yes') a provisional (live) pivot: the arrow too");
        chk(swc::deltaMarks(D, dl, nullptr, 25).empty(), "a live pivot whose candle is still forming (not closed): no arrow");
        D.W[0].live = false; chk(swc::deltaMarks(D, dl, nullptr, 25).empty(), "the pivot candle still forming (not closed): no arrow");
        D.W.push_back(D.W[0]); chk(swc::deltaMarks(D, dl, nullptr, 40).size() == 1, "one per pivot"); }
    {   swc::Engine D = mk(dl); D.W[0].dir = 1; D.B[25].h = 102; D.B[25].l = 100.2; dl[D.B[25].t] = -40;   // a bearish Tpoc: an UP pullback's high
        const auto M = swc::deltaMarks(D, dl, nullptr, 40);
        chk(M.size() == 1 && M[0].dir == -1 && M[0].j == 25 && std::fabs(M[0].x - 4.0) < 1e-9, "bearish: the up-pivot candle -40: a Sell, 4.0x");
        dl[D.B[25].t] = 40; dl[D.B[26].t] = 10; dl[D.B[27].t] = -15; D.B[27].h = 100.6;
        const auto N = swc::deltaMarks(D, dl, nullptr, 40);
        chk(N.size() == 1 && N[0].j == 27 && N[0].d == -15, "bearish: the first candle with its high over the pivot candle's low (100.2) and negative delta"); }
    // ---- the 3-hour P / LPoc on the 3-minute chart ------------------------------------------------------------------------------------------
    {   swc::Engine D = mk(dl); D.W[0].tpoc = false;   // the same pivot low 99, now a plain wave end
        swc::HtfLv h; h.ok = true; h.dir = -1; h.ext = 90; h.lpoc = 99.3; h.P = 105; h.atr = 2.0; dl[D.B[25].t] = 25;   // 0.3 from the LPoc, the allowance 0.20 x 2.0 = 0.4; the 3-hour low (90) not on this chart
        D.B[20].h = 101.5;   // the wave starts at 101.5: outside the band (99.3 + 0.4)
        auto M = swc::deltaMarks(D, dl, &h, 40);
        chk(M.size() == 1 && M[0].h3 && M[0].dir == 1 && swc::dtText(M[0]) == "3H 2.5x", "a pivot low 0.3 from the 3-hour LPoc (allowance 0.4), +25: \"3H 2.5x\"");
        h.lpoc = 99.5; chk(swc::deltaMarks(D, dl, &h, 40).empty(), "0.5 away: not at the 3-hour level");
        h.lpoc = 0; h.P = 98.7; chk(swc::deltaMarks(D, dl, &h, 40).size() == 1, "the 3-hour P counts too");
        h.P = 0; h.lpoc = 99.3; D.B[20].h = 99.5; chk(swc::deltaMarks(D, dl, &h, 40).empty(), "(review S3) the wave started inside the band (99.5): it did not come to the level - none");
        D.B[20].h = 101.5; h.ext = 99.0; chk(swc::deltaMarks(D, dl, &h, 40).empty(), "(review S3) the 3-hour low printed on this pivot candle (99.0): pivots after it only - none");
        D.B[30].l = 99.0; chk(swc::deltaMarks(D, dl, &h, 40).empty(), "(review S3) the 3-hour low printed later (candle 30): none before it");
        D.B[30].l = 100; h.ext = 90; h.P = 105;
        h.ok = false; chk(swc::deltaMarks(D, dl, &h, 40).empty(), "no 3-hour record: none");
        h.ok = true; D.W[0].tpoc = true; M = swc::deltaMarks(D, dl, &h, 40); chk(M.size() == 1 && !M[0].h3, "a Tpoc pivot at the 3-hour level: one arrow (the Tpoc's, no 3H)");
        D.W[0].tpoc = false; for (int i = 40; i < 230; ++i) { swc::Bar b = D.B.back(); b.t += 180; D.B.push_back(b); dl[b.t] = 5; }
        chk(swc::deltaMarks(D, dl, &h, (int)D.B.size()).empty(), "a pivot older than 160 candles: no 3-hour arrow (the 3-hour levels have no history)"); }
    // ---- the layout -----------------------------------------------------------------------------------------------------------------------
    {   swc::Engine D = mk(dl); dl[D.B[25].t] = 30; const auto M = swc::deltaMarks(D, dl, nullptr, 40);
        swc::View v; v.l = 0; v.t = 0; v.r = 1000; v.b = 600; v.first = 0; v.last = 39; v.lastX = 900; v.textH = 14; v.bw = 10;
        v.X = [](int j) { return 20.0 + j * 20.0; }; v.Y = [](double px) { return 300.0 - (px - 100.0) * 50.0; }; v.textW = [](const std::string& s) { return (int)s.size() * 6; };
        std::vector<swc::Prim> Z;
        auto o = swc::dtLayout(M, D, v, Z);
        int rows = 0, top = 9999; std::string t; for (const swc::Prim& p : o) { if (p.k == 0) { ++rows; top = std::min(top, p.y0); chk(p.col == swc::C_DT_UP && p.bar == 25, "green, on the label board at its candle"); } if (p.k == 1) t = p.s; }
        chk(rows == 6 && top == (int)std::lround(v.Y(99.0)) + 3 + 4 && t == "3.0x", "a 6-row up arrow under the candle's low (the unit 3 px under it, 14 px tall), its ratio next to it");
        { int w0 = -1, w5 = -1; for (const swc::Prim& p : o) if (p.k == 0) { if (p.y0 == top) w0 = p.x1 - p.x0; if (p.y0 == top + 5) w5 = p.x1 - p.x0; } chk(w0 == 0 && w5 == 10, "its tip at the top, 11 px wide at the base"); }
        swc::Prim badge; badge.k = 0; badge.x0 = 510; badge.x1 = 540; badge.y0 = (int)std::lround(v.Y(99.0)) + 2; badge.y1 = badge.y0 + 15; Z.push_back(badge);   // a Tpoc badge under the candle
        o = swc::dtLayout(M, D, v, Z); top = 9999; for (const swc::Prim& p : o) if (p.k == 0) top = std::min(top, p.y0);
        chk(top == badge.y1 + 2 + 4, "under the Tpoc badge, never on it");
        { const auto q = swc::dtLayout(M, D, v, Z); bool on = false; for (const swc::Prim& p : q) if (p.y1 >= badge.y0 && p.y0 <= badge.y1 && p.x1 >= badge.x0 && p.x0 <= badge.x1) on = true; chk(!on, "the ratio text clear of the badge too (one unit)"); }
        { swc::Prim lab; lab.k = 0; lab.x0 = 515; lab.x1 = 700; lab.y0 = badge.y1 + 1; lab.y1 = badge.y1 + 17; std::vector<swc::Prim> Z2 = Z; Z2.push_back(lab);   // (review S1) a 3-hour label under the badge
          const auto q = swc::dtLayout(M, D, v, Z2); int t2 = 9999; for (const swc::Prim& p : q) if (p.k == 0) t2 = std::min(t2, p.y0); chk(t2 == lab.y1 + 2 + 4, "under the 3-hour label passed as an obstacle"); }
        { const auto q = swc::dtLayout(M, D, v, Z, 540); bool left = false, past = false; for (const swc::Prim& p : q) { if (p.k == 1 && p.x1 <= 520 - 5) left = true; if (p.x1 > 538) past = true; }
          chk(left && !past, "(review S2) the ratio would pass the label bound: it goes left of the arrow"); }
        { std::map<long long, double> d2; for (int i = 0; i < 40; ++i) d2[D.B[(size_t)i].t] = 0; d2[D.B[25].t] = 30; const auto M2 = swc::deltaMarks(D, d2, nullptr, 40);
          chk(M2.size() == 1 && swc::dtText(M2[0]).empty() && swc::dtLayout(M2, D, v, std::vector<swc::Prim>()).size() == 6, "(review L2) no earlier delta: the arrow alone, no \"0.0x\""); }
        v.first = 30; chk(swc::dtLayout(M, D, v, Z).empty(), "its candle scrolled off: nothing"); }
    // ---- the host: the 3-minute chart, a pivot low at the 3-hour LPoc ------------------------------------------------------------------------
    const std::string root = "dt_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host m3; m3.symbol = "ESH7"; m3.root = "ES"; m3.chart = "es3m"; m3.seconds = 180; m3.tick = 0.25f; m3.barW = 8; m3.priceBase = 7065.0f; mock::current = &m3;   // the pane shows 7065 .. 7115
    const unsigned long t0 = 1797260000UL - 1797260000UL % 180; int piv = -1;
    for (int i = 0; i < 80; ++i) { mock::Bar b; b.time = t0 + (unsigned long)i * 180;
        const float p = i < 40 ? 7110.0f - (float)i * 0.75f : 7080.75f + (float)(i - 40) * 0.75f;   // down to a low at candle 40, then up
        b.open = p + 0.25f; b.high = p + 1.0f; b.low = p - 0.5f; b.close = p; b.volume = 500;
        b.rows.push_back(mock::Price(p, i % 2 ? 260 : 240, i % 2 ? 240 : 260, 500)); m3.bars.push_back(b); }
    { float lo = 1e9f; for (int i = 0; i < 80; ++i) if (m3.bars[(size_t)i].low < lo) { lo = m3.bars[(size_t)i].low; piv = i; } }
    m3.bars[(size_t)piv].rows[0] = mock::Price(m3.bars[(size_t)piv].close, 400, 100, 500);   // the pivot candle: +300 (the 20 before: 20 each -> 15.0x)
    m3.visFrom = 0; m3.visTo = (int)m3.bars.size() - 1; swcTestClock = (long long)m3.bars.back().time + 60;
    swc::HtfLv e3; e3.ok = true; e3.dir = -1; e3.org = 7368; e3.ext = 6990.5; e3.P = 7150.0; e3.lpoc = (double)m3.bars[(size_t)piv].low + 1.0; e3.bLo = e3.lpoc - 10; e3.bHi = e3.lpoc + 20; e3.atr = 60.0; e3.act = 1;
    bb::bbSet(bb::key("LRA_HTL_", "ESH7", 0, std::string()), swc::encHtl(swcSteady(), e3));
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension());
    x->calc(0); { SWState* S0 = x->slot_.get(x, false); if (S0) { S0->E.rrGate = false; S0->V.rrGate = false; } }   /* (2.9.0) the host path of the 1.99.4 delta rule (rrGate off); the universal-trigger arrow: t_trig280 */ burn(1.1); x->calc(0); burn(1.1); x->calc(0); m3.draws.clear(); x->draw();
    SWState* S = x->slot_.get(x, false);
    chk(S && S->htl.ok && S->dl.size() >= 70, "the candles' delta read from IRT's volume at price: " + std::to_string(S ? S->dl.size() : 0));
    bool got = false; if (S) for (const swc::DtMark& m : S->dt) if (m.h3 && m.dir == 1 && m.pt == S->E.B[(size_t)piv].t) got = true;
    chk(got, "the pivot low at the 3-hour LPoc with +300 delta: a 3H Buy (pivot candle " + std::to_string(piv) + ", marks " + std::to_string(S ? S->dt.size() : 0) + ")");
    if (getenv("DUMP")) { for (const mock::Draw& d : m3.draws) if (d.type == "text" || d.color == (COLOR)swc::C_DT_UP) std::printf("%s %d %d %06x %s\n", d.type.c_str(), d.x, d.y, (unsigned)d.color, d.text.c_str()); if (S) for (const swc::DtMark& m : S->dt) std::printf("mark j %d x %.2f h3 %d d %.0f\n", m.j, m.x, m.h3, m.d); }
    { int green = 0; for (const mock::Draw& d : m3.draws) if (d.type == "box" && d.color == (COLOR)swc::C_DT_UP && d.y > 150) ++green;   /* (2.0.0) 80 candles: no daily / 3-hour colours known */
      chk(S && green == 0 && !hasText(m3, "3H 15.0x"), "(2.0.0) rotations not known (not in sync): the arrow is not drawn"); }
    if (S) { aln::Tl G; G.curS = 0; G.curK = 0; G.dNow = 1; G.hNow = 1; S->tl = G; S->tlOk = true; S->tl1 = G; S->tl1Ok = true; S->alMs = swcSteady() + 100000; m3.draws.clear(); x->draw(); }   // (2.0.0) D and 3H both green
    { int green = 0; for (const mock::Draw& d : m3.draws) if (d.type == "box" && d.color == (COLOR)swc::C_DT_UP && d.y > 150) ++green;   /* (1.99.7) below the RS box: its Align row has green arrow heads too */ chk(green == 6 && hasText(m3, "3H 15.0x"), "drawn: the green arrow (6 rows) and \"3H 15.0x\""); }
    if (S) { aln::Tl G = S->tl; G.dNow = -1; G.hNow = -1; S->tl = G; S->tl1 = G; m3.draws.clear(); x->draw(); int green = 0; for (const mock::Draw& d : m3.draws) if (d.type == "box" && d.color == (COLOR)swc::C_DT_UP && d.y > 150) ++green;
      chk(green == 0 && !hasText(m3, "3H 15.0x"), "(2.0.0) D and 3H both red: the bullish 3H Buy is not drawn"); S->alMs = -100000; }
    bb::bbSet(bb::key("LRA_HTL_", "ESH7", 0, std::string()), std::string()); burn(1.1); x->calc(0); m3.draws.clear(); x->draw();
    chk(S && S->dt.empty() && !hasText(m3, "3H 15.0x"), "no 3-hour levels: no 3H arrow");
    x->destroy(); delete x;
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
