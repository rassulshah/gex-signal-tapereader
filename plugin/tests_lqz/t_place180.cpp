// t_place180.cpp - LevelsProfLogic 1.8.0 (Limit Profile 3.7.2, Rassul 2026-12-31 08:32 CT, LonHI circled on his copper chart: "the levels should not move from their actual place"): every level name at its own price.
// Fixture: copper's own dealer file of that morning and its key levels; the pixel scale read off his picture (6.2000 at y 177, 6.1500 at 289).
#include "../LevelsProfLogic.h"
#include <cstdio>
#include <fstream>
#include <random>
static int pass = 0, fail = 0;
#define CHECK(c, m) do { if (c) ++pass; else { ++fail; std::printf("FAIL %d %s\n", __LINE__, std::string(m).c_str()); } } while (0)
static kol::Grid load(const char* p) { std::ifstream f(p); std::string l; kol::Parser P; while (std::getline(f, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); P.line(l); } return P.finish(); }
static int tw(const std::string& s, int pt, bool) { return (int)std::lround(s.size() * pt * 1.33 * 0.58); }
static double TOP = 6.2790, PPX = 2240.0; static int yOf(double p) { return (int)std::lround((TOP - p) * PPX); }
static lvp::Lvl mk(const char* n, double px, bool key = true) { lvp::Lvl x; x.name = n; x.px = px; x.key = key; return x; }
int main() {
    const kol::Grid G = load("place180_HG.csv"); CHECK(G.ok(), "copper's grid parses");
    lvp::In in; in.G = &G; in.off = 0; in.last = 5.9725; in.L = 1046; in.R = 1240; in.top = 92; in.bot = 556; in.kf = 9; in.bh = 16; in.gridTime = "8:25 AM"; in.typP = in.typC = 100; in.upRows = 1;
    in.ps.on = true; in.ps.ps = true; in.ps.k = 6.0; in.ps.ratio = 3.5; in.psName = "";
    {   // his picture: LonHI 6.1935 was on 6.15's row
        std::vector<lvp::Lvl> lv; lv.push_back(mk("LonHI", 6.1935)); const lvp::Out o = lvp::layout(in, lv, yOf, tw);
        std::printf("copper: header to %d, LonHI at %d (its price %d), rows %d, ratios %d\n", o.bandTop, o.pos[0].y, yOf(6.1935), o.rows, o.lvR);
        CHECK(o.ok && o.pos[0].on && o.pos[0].y == yOf(6.1935) && !o.pos[0].moved, "LonHI stands at 6.1935");
        CHECK(o.lvR == 0, "the grid ends at " + kol::strikeText(G.k.back()) + ": no other strike's ratio beside LonHI");
        lv[0].px = 6.1390; const lvp::Out q = lvp::layout(in, lv, yOf, tw); CHECK(q.pos[0].y == yOf(6.1390) && q.lvR == 1, "a level between two strikes at its own price, 6.15's ratio on 6.15's row");
        bool at = false; for (const lvp::Item& it : q.items) if (it.k == 1 && it.t == yOf(6.15) && it.l < in.L + 90 && it.s.size() && it.s.back() == 'x') at = true; CHECK(at, "the ratio stays on the strike's row"); }
    {   // two at one price: one over the other, both touching their line; three: the third in the "+"
        std::vector<lvp::Lvl> lv; lv.push_back(mk("Open", 6.10)); lv.push_back(mk("PhrH", 6.10)); lvp::Out o = lvp::layout(in, lv, yOf, tw); const int y = yOf(6.10);
        CHECK(o.pos[0].on && o.pos[1].on && !o.pos[0].merged && !o.pos[1].merged && std::abs(o.pos[0].y - o.pos[1].y) == 16 && std::abs(o.pos[0].y - y) == 8 && std::abs(o.pos[1].y - y) == 8, "two at one price, half a badge up and down");
        lv.push_back(mk("ONH", 6.10)); lv.push_back(mk("G2", 6.10, false)); lv.push_back(mk("LnPoc", 6.1005)); o = lvp::layout(in, lv, yOf, tw); int own = 0, plus = 0, on = 0; for (const lvp::Pos& p : o.pos) { on += p.on; own += p.on && !p.merged; plus += p.plus; }
        CHECK(on == 5 && own == 2 && plus >= 1 && o.namesCut == 3 && o.hidden == 0, "five at one price: two badges, the others in a +");
        CHECK(!o.pos[2].merged && !o.pos[4].merged, "ONH and the London POC stay; Open, the prior hour and the gamma line step back"); }
    {   // 10 px apart: 3 px each; far enough: none moves
        std::vector<lvp::Lvl> lv; lv.push_back(mk("A", TOP - 400 / PPX)); lv.push_back(mk("B", TOP - 410 / PPX)); lv.push_back(mk("C", TOP - 426 / PPX)); const lvp::Out o = lvp::layout(in, lv, yOf, tw);
        CHECK(o.pos[0].y == 396 && o.pos[1].y == 412 && o.pos[2].y == 428, "10 and 16 px apart: 2 to 4 px each: " + std::to_string(o.pos[0].y) + " " + std::to_string(o.pos[1].y) + " " + std::to_string(o.pos[2].y)); }
    {   // behind the header, below the band, NaN
        std::vector<lvp::Lvl> lv; lv.push_back(mk("ONH", TOP - 150 / PPX)); lv.push_back(mk("PDL", TOP - 700 / PPX)); lv.push_back(mk("N", std::nan(""))); lv.push_back(mk("X", 6.05)); const lvp::Out o = lvp::layout(in, lv, yOf, tw);
        CHECK(o.edge[0] == 1 && o.edge[1] == 2 && o.edges == 2 && !o.pos[0].on && !o.pos[1].on && !o.pos[2].on && !o.edge[2] && o.pos[3].on, "behind the header / under the band: for the edge markers"); }
    {   // zoomed in between two strikes: the same panel, the levels at their prices, no bars
        const double t0 = TOP, x0 = PPX; TOP = 6.1490; PPX = 14000; std::vector<lvp::Lvl> lv; lv.push_back(mk("LonHI", 6.1290)); lv.push_back(mk("PDL", 6.1285)); lv.push_back(mk("ONL", 6.1201)); lvp::Rest rs; rs.on = true; rs.ms = rs.t = 1; rs.atr = 0.02; rs.big = 5; lvp::Rest::O od; od.px = 6.1240; od.n = 90; od.line = true; rs.at.push_back(od); lvp::In z = in; z.rest = &rs;
        const lvp::Out o = lvp::layout(z, lv, yOf, tw); bool mine = o.ok && o.rows == 0; for (size_t i = 0; i < lv.size(); ++i) mine = mine && o.pos[i].on && !o.pos[i].merged && std::abs(o.pos[i].y - yOf(lv[i].px)) <= 8; CHECK(mine && o.lvR == 0, "no strike on the screen: the panel stays, the levels at their prices"); TOP = t0; PPX = x0; }
    {   // 40,000 random screens against the rule itself
        std::mt19937 r(7); long bad = 0, n = 0, cut = 0, mv = 0, over = 0, lost = 0, plusBad = 0, better = 0; const char* nm[] = { "ONH", "LonHI", "Open", "PhrL", "LnPoc", "G2", "PDL", "VAL", "AsiaHI", "DPoc" };
        for (int k = 0; k < 40000; ++k) {
            lvp::In q = in; q.bh = 14 + (int)(r() % 5); q.upRows = (int)(r() % 3); q.dnRows = (int)(r() % 3); std::vector<lvp::Lvl> lv; const int m = 1 + (int)(r() % 12); double c = TOP - (300 + (int)(r() % 200)) / PPX; const int spread = 10 + (int)(r() % 400);
            for (int i = 0; i < m; ++i) { lvp::Lvl x = mk(nm[r() % 10], c + ((int)(r() % (2 * spread)) - spread) / PPX, r() % 5 != 0); x.chip = r() % 12 == 0; lv.push_back(x); }
            const lvp::Out o = lvp::layout(q, lv, yOf, tw); if (!o.ok) continue; ++n; const int D = (q.bh + 1) / 2;
            for (size_t i = 0; i < lv.size(); ++i) { const lvp::Pos& p = o.pos[i]; const int y = yOf(lv[i].px); if (o.edge[i]) { if (p.on || (y >= o.bandTop && y <= o.bandBot)) ++bad; continue; }
                if (!p.on) { ++lost; continue; } if (p.merged) { ++cut; continue; } mv += p.moved;
                if (std::abs(p.y - y) > D) ++bad; if (p.y - q.bh / 2 < o.bandTop || p.y + q.bh / 2 > o.bandBot || p.x < q.L + 4 || p.x + p.w > q.L + 4 + lvp::NAME_W) ++bad;
                bool alone = true; for (size_t j = 0; j < lv.size(); ++j) if (j != i && o.pos[j].on && !o.pos[j].merged && std::abs(yOf(lv[j].px) - y) < 3 * q.bh) alone = false;
                if (alone && p.y != std::max(o.bandTop + q.bh / 2, std::min(o.bandBot - q.bh / 2, y))) ++better;   // nothing near it: exactly on its price
                for (size_t j = i + 1; j < lv.size(); ++j) { const lvp::Pos& b = o.pos[j]; if (b.on && !b.merged && std::abs(b.y - p.y) < q.bh) ++over; if (b.on && !b.merged && (lv[i].px - lv[j].px) * (p.y - b.y) > 0 && y != yOf(lv[j].px)) ++bad; } }
            int pl = 0, mg = 0; for (const lvp::Pos& p : o.pos) { pl += p.plus; mg += p.merged; } if ((pl > 0) != (mg > 0)) ++plusBad; }
        std::printf("%ld screens: moved %ld, in a + %ld, further than half a badge / out of the panel / out of order %ld, overlaps %ld, lost %ld, moved with nothing near %ld, + without a reason %ld\n", n, mv, cut, bad, over, lost, better, plusBad);
        CHECK(n > 39000 && bad == 0 && over == 0 && lost == 0 && better == 0 && plusBad == 0, "every badge on its own line, none over another, none lost"); }
    std::printf("t_place180: %d pass, %d fail\n", pass, fail); return fail != 0; }
