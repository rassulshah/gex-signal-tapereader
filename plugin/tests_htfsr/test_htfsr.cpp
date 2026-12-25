// HtfSr.h 1.0.0: parity with lsCobSignal's Htf on every recorded bar, the standing list, the join into a level list
#include "../HtfSr.h"
#include "CobSignalLogic.h"
#include <cstdio>
#include <fstream>
static int ok = 0, bad = 0;
#define CHECK(c) do { if (c) ++ok; else { ++bad; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
struct M { std::string name; double price; bool pivotOnly; };
static bool same(double a, double b) { return (std::isnan(a) && std::isnan(b)) || a == b; }
int main(int argc, char** argv)
{
    // 1. parity on real bars: argv = files of "t,o,h,l,c,v"
    for (int a = 1; a < argc; ++a) {
        std::ifstream f(argv[a]); std::string l; cobs::Htf H; hsr::Walk W; long n = 0, diff = 0; hsr::Snap last;
        while (std::getline(f, l)) { cobs::Bar b; if (std::sscanf(l.c_str(), "%lld,%lf,%lf,%lf,%lf,%lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) != 6) continue;
            const cobs::HSnap x = H.add(b, 180); hsr::Bar q; q.t = b.t; q.h = b.h; q.l = b.l; q.c = b.c; const hsr::Snap y = W.add(q, 180); ++n; last = y;
            if (!(same(x.r1, y.r1) && same(x.r2, y.r2) && same(x.s1, y.s1) && same(x.s2, y.s2) && x.r1ok == y.r1ok && x.r2ok == y.r2ok && x.s1ok == y.s1ok && x.s2ok == y.s2ok && x.dir == y.dir && x.ext == y.ext)) ++diff; }
        std::printf("%s bars %ld differences %ld | %s\n", argv[a], n, diff, hsr::statusText(last, 0.25, (int)W.HB.size(), 180).c_str());
        CHECK(n > 1000); CHECK(diff == 0);
    }
    // 2. a hand-made walk: (1.2.0) 4-hour bars fed as 4-hour bars (a 240-min chart) - (1.1.0) the 3-BAR walk: a swing turns only when a bar takes out the
    //    lows / highs of the 3 bars before it
    {   hsr::Walk W; long long t = 86400LL * 100 + 21 * 3600;   // a bar ending 21:00 = the 17-21 bar
        struct R { double h, l, c; }; const R r[] = { {100,95,99}, {104,98,103}, {103,97,98}, {102,96,97}, {101,94,95}, {99,92,93}, {98,93,97}, {103,95,102}, {105,100,104} };
        hsr::Snap s; for (const R& x : r) { hsr::Bar b; b.t = t; b.h = x.h; b.l = x.l; b.c = x.c; s = W.add(b, 14400); t += 14400; }
        // up to 104 (bar 1); bars 2 / 3 do not take out the 3 lows before them; bar 4 does -> pivot high 104; down to 92 (bar 5); bar 7 takes out the 3 highs -> pivot low 92; bar 8 (forming) 105
        CHECK(W.piv.size() == 2); CHECK(s.r1 == 104); CHECK(s.r2 == 104); CHECK(s.s1 == 92); CHECK(s.s2 == 92); CHECK(s.dir == 1); CHECK(s.ext == 105);
        CHECK(s.r1ok && s.s1ok);
        CHECK((int)W.HB.size() == 9);
        auto v = hsr::standing(s, 0.25); CHECK(v.size() == 2); CHECK(v[0].name == "R1" && v[0].px == 104 && v[0].side == 1); CHECK(v[1].name == "S1" && v[1].px == 92 && v[1].side == -1);
        CHECK(hsr::statusText(s, 0.25, 9, 14400).find("3-bar High/Low ZigZag") != std::string::npos);
        // a completed bar closing above R1 breaks it once a later bar exists
        hsr::Bar b; b.t = t; b.h = 106; b.l = 103; b.c = 105.5; s = W.add(b, 14400); t += 14400;
        b.t = t; b.h = 106.5; b.l = 104; b.c = 104.5; s = W.add(b, 14400);
        std::printf("after break: r1 %.2f ok %d r2 %.2f ok %d s1 %.2f ok %d\n", s.r1, s.r1ok, s.r2, s.r2ok, s.s1, s.s1ok);
        CHECK(!(s.r1 == 104 && s.r1ok)); CHECK(s.s1 == 92 && s.s1ok);
    }
    // 2b. (review) a 4-hour chart: the short last bar of the session (13:00 - 16:00, stamped 16:00) is its own bar, never merged into 9 - 13
    {   hsr::Walk W; hsr::Bar b; const long long day = 86400LL * 200;
        b.t = day + 13 * 3600; b.h = 10; b.l = 5; b.c = 9; W.add(b, 14400); b.t = day + 16 * 3600; b.h = 12; b.l = 8; b.c = 11; W.add(b, 14400); b.t = day + 21 * 3600; b.h = 13; b.l = 9; b.c = 12; W.add(b, 14400);
        CHECK(W.HB.size() == 3); CHECK(W.HB[0].h == 10 && W.HB[1].h == 12 && W.HB[2].h == 13);
        hsr::Walk V; b.t = day + 13 * 3600 - 180; b.h = 10; b.l = 5; b.c = 9; V.add(b, 180); b.t = day + 13 * 3600; b.h = 11; b.l = 6; b.c = 9; V.add(b, 180); b.t = day + 13 * 3600 + 180; b.h = 12; b.l = 7; b.c = 9; V.add(b, 180);
        CHECK(V.HB.size() == 2 && V.HB[0].h == 11 && V.HB[1].h == 12); }   // 3-min bars: 12:57-13:00 ends the 9-13 bar, 13:00-13:03 starts the next
    // 3. periods
    CHECK(hsr::periodOk(180)); CHECK(hsr::periodOk(3600)); CHECK(hsr::periodOk(14400)); CHECK(!hsr::periodOk(10800)); CHECK(!hsr::periodOk(28800)); CHECK(!hsr::periodOk(0)); CHECK(!hsr::periodOk(420));
    {   hsr::Walk W; hsr::Bar b; b.t = 1000; b.h = NAN; b.l = 1; b.c = 1; hsr::Snap s = W.add(b, 180); CHECK(s.dir == 0 && W.HB.empty()); }
    // 4. standing: broken levels dropped, R2 on R1's price dropped, rounded to the tick
    {   hsr::Snap s; s.r1 = 7649.75; s.r1ok = true; s.r2 = 7649.75; s.r2ok = true; s.s1 = 7598.5; s.s1ok = false; s.s2 = 7572.0000001; s.s2ok = true;
        auto v = hsr::standing(s, 0.25); CHECK(v.size() == 2); CHECK(v[0].name == "R1"); CHECK(v[1].name == "S2" && v[1].px == 7572.0);
        s.r1ok = false; v = hsr::standing(s, 0.25); CHECK(v.size() == 2 && v[0].name == "R2" && v[0].px == 7649.75);   // R1 broken, R2 standing on the same price is still shown
        hsr::Snap e; CHECK(hsr::standing(e, 0.25).empty()); }
    // 5. names
    CHECK(hsr::onlyHtf("R1")); CHECK(hsr::onlyHtf("R1/S2")); CHECK(!hsr::onlyHtf("ONH/R1")); CHECK(!hsr::onlyHtf("")); CHECK(!hsr::onlyHtf("PDH"));
    CHECK(hsr::hasHtf("ONH/R1")); CHECK(hsr::hasHtf("S2")); CHECK(!hsr::hasHtf("ONH/PHH")); CHECK(!hsr::hasHtf("R10"));
    // 6. the join
    {   std::vector<M> V = { {"ONH/PHH", 7669.25, false}, {"AsiaHI", 7649.75, false}, {"VWAP", 7598.5, false}, {"PDL", 7581.5, false} };
        std::vector<hsr::Lv> L; hsr::Lv q; q.name = "R1"; q.px = 7649.75; q.side = 1; L.push_back(q); q.name = "S1"; q.px = 7598.5; q.side = -1; L.push_back(q); q.name = "S2"; q.px = 7572.0; L.push_back(q);
        CHECK(hsr::addTo(V, L, 0.25) == 3); CHECK(V.size() == 6);
        CHECK(V[1].name == "AsiaHI/R1"); CHECK(V[2].name == "VWAP"); CHECK(V[4].name == "S1" && V[4].price == 7598.5); CHECK(V[5].name == "S2");
        CHECK(hsr::addTo(V, L, 0.25) == 3); CHECK(V[1].name == "AsiaHI/R1");   // twice = no double name (S1 / S2 join their own rows)
        CHECK(V.size() == 6); CHECK(hsr::addTo(V, L, 0) == 0); }
    // 7. the lines: standing values only, stepped, named at the right end, inside the pane
    {   std::vector<hsr::Snap> hs(10); for (int i = 0; i < 10; ++i) { hs[i].r1 = i < 5 ? 110 : 108; hs[i].r1ok = i != 7; hs[i].r2 = 110; hs[i].r2ok = true; hs[i].s1 = 100; hs[i].s1ok = true; hs[i].s2 = 100; hs[i].s2ok = true; }
        hsr::View v; v.l = 0; v.t = 0; v.r = 200; v.b = 200; v.first = 0; v.last = 9; v.X = [](int j) { return 5.0 + j * 10.0; }; v.Y = [](double p) { return 200.0 - (p - 95.0) * 10.0; }; v.textW = [](const std::string& s) { return (int)s.size() * 6; };
        const std::vector<hsr::Prim> P = hsr::layout(hs, 0.25, v); int lines = 0, texts = 0, out = 0; std::string names;
        for (const hsr::Prim& p : P) { if (p.line) ++lines; else { ++texts; names += p.text + " "; } if (p.x0 < v.l || p.x1 > v.r || p.y0 < v.t || p.y1 > v.b) ++out; }
        std::printf("lines %d texts %d (%s) outside %d\n", lines, texts, names.c_str(), out);
        // R1: 110 over bars 0-4, 108 over 5-6, (7 broken = gap), 108 over 8-9 = 3 pieces; R2: hidden on bars 0-4 (same as R1), 110 over 5-9 = 1 piece (bar 7: R1 broken, so R2 shows; same price, one piece); S1 1 piece; S2 none
        // (1.0.1) ONE line per level at where it stands at the last bar on screen (bar 9: R1 108, R2 110, S1 100; S2 = S1 hidden), from the pane's left edge
        CHECK(lines == 3); CHECK(texts == 3); CHECK(names == "R1 R2 S1 "); CHECK(out == 0);
        { bool left = true; int y108 = 0; for (const hsr::Prim& p : P) if (p.line) { left = left && p.x0 == v.l; if (p.y0 == 70) ++y108; } CHECK(left); CHECK(y108 == 1); }
        { hsr::View w = v; w.last = 7; int ln = 0; for (const hsr::Prim& p : hsr::layout(hs, 0.25, w)) if (p.line) ++ln; CHECK(ln == 2); }   // bar 7: R1 broken -> R2 and S1 only
        CHECK(std::isnan(hsr::shown(hs[7], 0, 0.25))); CHECK(hsr::shown(hs[7], 1, 0.25) == 110); CHECK(std::isnan(hsr::shown(hs[0], 1, 0.25))); CHECK(std::isnan(hsr::shown(hs[0], 3, 0.25)));
        v.first = 20; CHECK(hsr::layout(hs, 0.25, v).empty()); v.first = 0; CHECK(hsr::layout(hs, 0, v).empty()); }
    // 8. (1.0.2, Rassul 2026-11-22 19:41 CT "the R1 R2 and S1 and S2 levels should be colored. R should be red and S should be green", 20:22 "A")
    //    R1 / R2 red, S1 / S2 green - the line and its name; rsSide / rsColour, which the Limit Profile uses for a key-level line that carries R / S
    {   std::vector<hsr::Snap> hs(10); for (int i = 0; i < 10; ++i) { hs[i].r1 = 108; hs[i].r1ok = true; hs[i].r2 = 110; hs[i].r2ok = true; hs[i].s1 = 100; hs[i].s1ok = true; hs[i].s2 = 97; hs[i].s2ok = true; }
        hsr::View v; v.l = 0; v.t = 0; v.r = 200; v.b = 200; v.first = 0; v.last = 9; v.X = [](int j) { return 5.0 + j * 10.0; }; v.Y = [](double p) { return 200.0 - (p - 95.0) * 10.0; }; v.textW = [](const std::string& s) { return (int)s.size() * 6; };
        const std::vector<hsr::Prim> P = hsr::layout(hs, 0.25, v); int red = 0, green = 0, other = 0, namesOk = 0, names = 0; unsigned long lastLine = 0;
        for (const hsr::Prim& p : P) {
            if (p.line) { lastLine = p.col; if (p.col == hsr::C_RES) ++red; else if (p.col == hsr::C_SUP) ++green; else ++other; }
            else { ++names; if (!p.text.empty() && p.col == lastLine && p.col == (p.text[0] == 'R' ? hsr::C_RES : hsr::C_SUP)) ++namesOk; } }
        std::printf("colours: red lines %d green lines %d other %d names %d (right colour %d)\n", red, green, other, names, namesOk);
        CHECK(red == 2); CHECK(green == 2); CHECK(other == 0); CHECK(names == 4); CHECK(namesOk == 4);
        { int yR = -1, yS = 1000; for (const hsr::Prim& p : P) if (p.line) { if (p.col == hsr::C_RES) yR = std::max(yR, p.y0); else yS = std::min(yS, p.y0); } CHECK(yR < yS); }   // resistance above support
        CHECK(hsr::C_RES == 0x00EF4444UL); CHECK(hsr::C_SUP == 0x0022C55EUL);
        CHECK(hsr::rsSide("R1") == 1); CHECK(hsr::rsSide("R2") == 1); CHECK(hsr::rsSide("S1") == -1); CHECK(hsr::rsSide("S2") == -1);
        CHECK(hsr::rsSide("PFH/PDH/R2") == 1); CHECK(hsr::rsSide("ONH/AsiaHI/R1") == 1); CHECK(hsr::rsSide("ONL/S1") == -1); CHECK(hsr::rsSide("S2/PDL") == -1);
        CHECK(hsr::rsSide("PDH") == 0); CHECK(hsr::rsSide("") == 0); CHECK(hsr::rsSide("VWAP") == 0); CHECK(hsr::rsSide("PFH/PDH") == 0);
        CHECK(hsr::rsSide("R10") == 0); CHECK(hsr::rsSide("S1x") == 0); CHECK(hsr::rsSide("PR1") == 0); CHECK(hsr::rsSide("CR0") == 0); CHECK(hsr::rsSide("PS0") == 0); CHECK(hsr::rsSide("r1") == 0);
        CHECK(hsr::rsSide("R1/S2") == 1); CHECK(hsr::rsSide("S2/R1") == -1);   // both on one price: the first R / S name decides
        CHECK(hsr::rsSide("/R1/") == 1); CHECK(hsr::rsSide("//") == 0);
        CHECK(hsr::rsColour(1, 0x123456UL) == hsr::C_RES); CHECK(hsr::rsColour(-1, 0x123456UL) == hsr::C_SUP); CHECK(hsr::rsColour(0, 0x123456UL) == 0x123456UL);
        CHECK(std::string(hsr::VERSION) != "1.0.0" && std::string(hsr::VERSION) != "1.0.1"); }
    std::printf("%d passed, %d failed\n", ok, bad); return bad ? 1 : 0;
}
