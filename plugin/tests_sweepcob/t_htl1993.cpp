// t_htl1993.cpp - Price Wave 1.99.3 (Rassul 2026-12-15 08:09 CT "the lpoc and p from the htf should also be shown on the ltf 3m charts right ?
// maybe make them a darker color of blue", 08:17 "yes, go"; combined-read-mockup v1.1): Price Wave HTF posts the 3-hour wave's P / LPoc / LPoc
// box / ATR as LRA_HTL_ (symbol-wide); the 3-minute Price Wave reads it and draws dark-blue lines (LPoc dashed, P solid), the box as a band and
// labels with the distance in points and 3-hour ATR ("AT" within 0.20 ATR), arrow labels for a level off the pane.
// Logic + mock-SDK host test (run from tests_sweepcob): g++ -std=c++17 -DLSPERF_FAKE -DHB_FAKE -fsanitize=address,undefined -Wall -Wextra
//   -Wno-misleading-indentation -Wno-unknown-pragmas -I../tests_liqprofile/mock -I.. t_htl1993.cpp -o x && ./x
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <sys/stat.h>
#include <set>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static void burn(double s) { const std::clock_t a = std::clock(); volatile double x = 0; while ((double)(std::clock() - a) / CLOCKS_PER_SEC < s) x += 1; }
static bool hasText(const mock::Host& h, const std::string& s) { for (const mock::Draw& d : h.draws) if (d.type == "text" && d.text.find(s) != std::string::npos) return true; return false; }
int main() {
    setenv("TZ", "UTC", 1); tzset();
    chk(std::string(swc::VERSION) == "2.13.6", "VERSION 1.99.3");
    // ---- the record -------------------------------------------------------------------------------------------------------------------------
    swc::LpFeed F; F.dir = -1; F.org = 3881.2; F.ext = 3662.3; F.h = { { 1000, 3780.0 }, { 2000, 3775.1 } };
    swc::HtfLv h = swc::htfLvOf(-1, 3881.2, 3662.3, 3800.0, F, 0.1, 33.5, true);
    chk(h.ok && h.lpoc == 3775.1 && std::fabs(h.bLo - 3771.75) < 0.01 && std::fabs(h.bHi - 3789.99) < 0.01 && h.P == 3800.0 && h.atr == 33.5 && h.act == 1,
        "the column's LPoc 3775.1 and its box 3771.75-3789.99 (the column's 6th box from the origin), P 3800, ATR 33.5");
    { swc::LpFeed G = F; G.org = 3870; swc::HtfLv k = swc::htfLvOf(-1, 3881.2, 3662.3, 3800.0, G, 0.1, 33.5, true);
      chk(k.ok && k.lpoc == 0 && k.bLo == 0 && k.P == 3800.0, "the column on another wave: P only"); }
    { swc::HtfLv k = swc::htfLvOf(-1, 3881.2, 3662.3, 0, swc::LpFeed(), 0.1, 33.5, true); chk(!k.ok, "no P and no column: nothing"); }
    const std::string rec = swc::encHtl(5000, h);
    { swc::HtfLv d; std::string why; chk(swc::decHtl(rec, 6000, 900000, d, why) && d.ok && d.lpoc == 3775.1 && d.P == 3800.0 && d.dir == -1 && d.bLo == h.bLo, "round trip: " + rec); }
    { swc::HtfLv d; std::string why; chk(!swc::decHtl(rec, 5000 + 900001, 900000, d, why) && why.find("stale") == 0, "15 min old: stale"); }
    { swc::HtfLv d; std::string why; chk(!swc::decHtl(rec, 4000, 900000, d, why), "from the future: no"); }
    { swc::HtfLv d; std::string why; chk(!swc::decHtl("", 0, 900000, d, why) && why == "no 3-hour Price Wave", "empty"); }
    { swc::HtfLv d; std::string why; chk(!swc::decHtl("5000|-1|3881.2|3662.3|3800|3775.1|3771.75|3790|33.5", 6000, 900000, d, why) && why == "fields", "a missing field"); }
    { swc::HtfLv d; std::string why; chk(!swc::decHtl("5000|-1|3881.2|3662.3|3800|4100|3771.75|3790|33.5|1", 6000, 900000, d, why) && why == "levels outside the wave", "an LPoc outside the wave"); }
    { swc::HtfLv d; std::string why; chk(!swc::decHtl("5000|-1|3881.2|3662.3|nan|3775.1|3771.75|3790|33.5|1", 6000, 900000, d, why), "NaN"); }
    { swc::HtfLv d; std::string why; chk(!swc::decHtl("5000|1|3881.2|3662.3|3800|3775.1|3771.75|3790|33.5|1", 6000, 900000, d, why) && why == "prices", "an up wave whose extreme is under its origin"); }
    // ---- the layout ---------------------------------------------------------------------------------------------------------------------------
    swc::View v; v.l = 0; v.t = 0; v.r = 1200; v.b = 600; v.lastX = 900; v.textH = 14; v.Y = [](double px) { return 300.0 - (px - 3760.0) * 10.0; };   // 3730 .. 3790 in view
    v.textW = [](const std::string& s) { return (int)s.size() * 6; };
    { const swc::HtfLvDraw o = swc::htfLvLayout(h, v, 3765.8, 0.1);
      int lines = 0, dashed = 0; bool lpLab = false, pLab = false;
      for (const swc::Prim& p : o.p) { if (p.k == 2) { ++lines; if (p.dash) ++dashed; chk(p.x0 == 0 && p.x1 == 900 && p.col == swc::C_HTFLV, "a line from the left to the last candle, dark blue"); }
          if (p.k == 1 && p.s.find("3H LPoc 3775.1") == 0) { lpLab = true; chk(p.s == "3H LPoc 3775.1 \xB7 +9.3 \xB7 0.28 ATR", "the LPoc label: " + p.s); chk(p.x0 == 906, "right of the last candle"); }
          if (p.k == 1 && p.s.find("3H P 3800.0") != std::string::npos) pLab = true; }
      chk(lines == 1 && dashed == 1 && lpLab, "in view: the LPoc line (dashed) + its label");
      chk(pLab, "P 3800 off the pane top (y -100): an arrow label instead of a line");
      bool arrowTop = false; for (const swc::Prim& p : o.p) if (p.k == 1 && p.s.find("3H P 3800.0") != std::string::npos && p.y0 <= 4) arrowTop = true;
      chk(arrowTop, "the arrow label at the top edge");
      chk(o.bandY0 == (int)std::lround(v.Y(3790.0)) && o.bandY1 == (int)std::lround(v.Y(3771.75)) && o.bandX0 == 0 && o.bandX1 == 900, "the LPoc box band"); }
    { const swc::HtfLvDraw o = swc::htfLvLayout(h, v, 3770.5, 0.1); int dash1 = 0; bool wide = false, at = false; std::set<int> ys;   // 4.6 from the LPoc = 0.14 ATR: AT
      for (const swc::Prim& p : o.p) { if (p.k == 2 && p.dash) { if (p.thin) { ++dash1; ys.insert(p.y0); } else wide = true; } if (p.k == 1 && p.s == "3H LPoc 3775.1 \xB7 AT") at = true; }
      chk(dash1 == 2 && ys.size() == 2 && !wide && at, "within 0.20 ATR: 'AT' and the LPoc line thicker as two 1 px dashed lines (never a 2 px dashed pen: review H2)"); }
    { const swc::HtfLvDraw o = swc::htfLvLayout(h, v, 3768.0, 0.1); bool at = false;   // 7.1 = 0.21 ATR: not AT
      for (const swc::Prim& p : o.p) if (p.k == 1 && p.s.find("AT") != std::string::npos && p.s.find("ATR") == std::string::npos) at = true;
      chk(!at, "0.21 ATR away: not AT"); }
    { swc::View w = v; swc::Prim k; k.k = 0; k.x0 = 900; k.x1 = 1100; k.y0 = 0; k.y1 = 600; w.keep.push_back(k);   // another indicator's box right of the last candle
      const swc::HtfLvDraw o = swc::htfLvLayout(h, w, 3765.8, 0.1); bool left = false; const int ly = (int)std::lround(v.Y(3775.1));
      for (const swc::Prim& p : o.p) if (p.k == 1 && p.s.find("3H LPoc 3775.1 \xB7 +9.3") == 0 && p.x1 == 898 && p.y1 <= ly) left = true;
      chk(left, "another indicator's box right of the last candle: the full label ends at the last candle, over its line"); }
    // (review H1) the label bound = the price area's right edge (the other indicators' columns start there)
    { const swc::HtfLvDraw o = swc::htfLvLayout(h, v, 3765.8, 0.1, 950); bool endAt = false, past = false;
      for (const swc::Prim& p : o.p) { if ((p.k == 0 || p.k == 1) && p.x1 > 948) past = true; if (p.k == 1 && p.s.find("3H LPoc 3775.1 \xB7") == 0 && p.x1 == 898) endAt = true; }
      chk(!past && endAt, "columns from x 950: no label past them; the LPoc label ends at the last candle"); }
    { const swc::HtfLvDraw o = swc::htfLvLayout(h, v, 3765.8, 0.1, 1000); bool shortForm = false, past = false;
      for (const swc::Prim& p : o.p) { if ((p.k == 0 || p.k == 1) && p.x1 > 998) past = true; if (p.k == 1 && p.s == "3H LPoc" && p.x0 == 906) shortForm = true; }
      chk(!past && shortForm, "columns from x 1000: the short form right of the last candle"); }
    // (review M3) every label inside the pane, never a blank box
    auto inside = [&](const swc::HtfLvDraw& o, const swc::View& w, int want, const std::string& nm) {
        int labs = 0; bool ok = true;
        for (const swc::Prim& p : o.p) { if (p.k == 1) { ++labs; if (p.y0 < w.t || p.y1 > w.b) ok = false; }
            if (p.k == 0) { bool txt = false; for (const swc::Prim& q : o.p) if (q.k == 1 && q.x0 == p.x0 && q.y0 == p.y0) txt = true; if (!txt) ok = false; } }
        for (size_t a = 0; a < o.p.size(); ++a) for (size_t b = a + 1; b < o.p.size(); ++b) { const swc::Prim& A = o.p[a]; const swc::Prim& B = o.p[b];
            if (A.k == 0 && B.k == 0 && A.x1 > B.x0 && B.x1 > A.x0 && A.y1 > B.y0 && B.y1 > A.y0) ok = false; }
        chk(ok && labs == want, nm + ": " + std::to_string(labs) + " labels, all inside the pane, none blank, none overlapping"); };
    { swc::HtfLv k = h; k.P = 3700; k.lpoc = 3705; k.bLo = 3701; k.bHi = 3712; inside(swc::htfLvLayout(k, v, 3765.8, 0.1), v, 2, "P and LPoc both under the pane"); }
    { swc::HtfLv k = h; k.lpoc = 3789.6; k.bLo = 3789.0; k.bHi = 3790.0; k.P = 0; inside(swc::htfLvLayout(k, v, 3765.8, 0.1), v, 1, "the LPoc 4 px under the pane top"); }
    { swc::HtfLv k = h; k.lpoc = 3730.8; k.P = 3731.4; k.bLo = 3730.0; k.bHi = 3731.0; inside(swc::htfLvLayout(k, v, 3765.8, 0.1), v, 2, "P and LPoc a few px over the pane bottom"); }
    // (review L6) no band when the LPoc box is over 35% of the pane tall
    { swc::View w = v; w.Y = [](double px) { return 300.0 - (px - 3780.0) * 20.0; }; const swc::HtfLvDraw o = swc::htfLvLayout(h, w, 3765.8, 0.1);
      chk(o.bandY0 < 0, "the LPoc box 365 px of 600 (61%): no band"); }
    { const swc::HtfLvDraw o = swc::htfLvLayout(h, v, 3765.8, 0.1); chk(o.bandY1 - o.bandY0 == 183, "the LPoc box 183 px of 600 (30%): the band"); }
    { const swc::HtfLvDraw o = swc::htfLvLayout(h, v, NAN, 0.1); chk(o.p.empty() && o.bandY0 < 0, "a NaN close: nothing"); }
    { swc::HtfLv k = h; k.lpoc = 0; k.bLo = k.bHi = 0; const swc::HtfLvDraw o = swc::htfLvLayout(k, v, 3765.8, 0.1); chk(o.bandY0 < 0, "no LPoc: no band"); }
    // ---- the hosts: Price Wave HTF posts, the 3-minute Price Wave draws ------------------------------------------------------------------------
    const std::string root = "htlhost_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    // the 3-minute chart: the post of a 3-hour chart of ESH7 (as Price Wave HTF writes it; its own host test is t_pba1992 + the post below)
    mock::Host m3; m3.symbol = "ESH7"; m3.root = "ES"; m3.chart = "es3m"; m3.seconds = 180; m3.tick = 0.25f; m3.barW = 8; m3.priceBase = 7080.0f; mock::current = &m3;
    { const unsigned long t0 = 1797260000UL - 1797260000UL % 180; for (int i = 0; i < 80; ++i) { mock::Bar b; b.time = t0 + (unsigned long)i * 180; const float p = 7100.0f + (float)((i % 10) - 5) * 0.5f;
        b.open = p; b.high = p + 1.0f; b.low = p - 1.0f; b.close = p + 0.25f; b.volume = 500; m3.bars.push_back(b); } }
    m3.visFrom = 0; m3.visTo = (int)m3.bars.size() - 1; swcTestClock = (long long)m3.bars.back().time + 60;
    swc::HtfLv e3; e3.ok = true; e3.dir = -1; e3.org = 7368; e3.ext = 6990.5; e3.P = 7150.0; e3.lpoc = 7120.5; e3.bLo = 7116.0; e3.bHi = 7147.5; e3.atr = 60.0; e3.act = 1;
    bb::bbSet(bb::key("LRA_HTL_", "ESH7", 0, std::string()), swc::encHtl(swcSteady(), e3));
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension());
    x->calc(0); burn(1.1); x->calc(0); m3.draws.clear(); x->draw();
    SWState* S = x->slot_.get(x, false);
    chk(S && S->htl.ok && S->htlWhy == "live" && S->htl.lpoc == 7120.5, "the 3-minute chart read the 3-hour levels: " + (S ? S->htlWhy : std::string("-")));
    chk(hasText(m3, "3H LPoc 7120.50"), "the LPoc label drawn");
    { bool dashLine = false, band = false; for (const mock::Draw& d : m3.draws) { if (d.type == "box" && d.color == (COLOR)swc::C_HTFLV_BAND && d.pat == PAT_SOLID && d.b > d.y) band = true; }
      int moves = 0; for (const mock::Draw& d : m3.draws) if (d.type == "move" && d.y == (int)(m3.paneBottom - (7120.5f - m3.priceBase) * 20)) ++moves; dashLine = moves >= 1;
      chk(dashLine, "the LPoc line drawn at its price"); chk(band, "the LPoc box band drawn"); }
    // a stale post: nothing
    bb::bbSet(bb::key("LRA_HTL_", "ESH7", 0, std::string()), swc::encHtl(swcSteady() - 900001, e3)); burn(1.1); x->calc(0); m3.draws.clear(); x->draw();
    chk(S && !S->htl.ok && S->htlWhy.find("stale") == 0 && !hasText(m3, "3H LPoc"), "15 min without a 3-hour post: nothing drawn");
    // another contract's post: not read
    bb::bbSet(bb::key("LRA_HTL_", "ESH7", 0, std::string()), std::string()); bb::bbSet(bb::key("LRA_HTL_", "ESZ6", 0, std::string()), swc::encHtl(swcSteady(), e3));
    burn(1.1); x->calc(0); m3.draws.clear(); x->draw(); chk(S && !S->htl.ok && !hasText(m3, "3H LPoc"), "another contract's 3-hour levels: not drawn");
    x->destroy(); delete x;
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
