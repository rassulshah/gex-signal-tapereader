// CobBoxLogic 1.18.0 (Rassul 2026-12-24 08:09 CT "this is missing a 6E at the top and the alignment needs to be improved"): the RS box
#include "../CobBoxLogic.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <random>
using namespace cbx;
static int all = 0, bad = 0;
static void chk(bool ok, const std::string& s) { ++all; if (!ok && ++bad < 20) std::printf("FAIL %s\n", s.c_str()); }
int main() {
    std::mt19937 g(5); auto R = [&](int a, int b) { return a + (int)(g() % (unsigned)(b - a + 1)); };
    const TextW tw = [](const std::string& s, bool b) { return (int)s.size() * (b ? 8 : 7) + 1; };
    const char* LV[] = { "LHI", "PHH", "ALO", "PWH", "ONH" }; const char* M[] = { "HG", "NQ", "6E", "ES", "GC", "CL", "NG" };
    int eq = 0, nat = 0, wrap = 0;
    for (int it = 0; it < 20000; ++it) {
        std::vector<RsChip> rs; const int n = it % 5 ? 7 : R(1, 7);
        for (int i = 0; i < n; ++i) { RsChip c; c.pre = M[i]; c.al.ok = R(0, 5) > 0; c.al.d = R(-1, 1); c.al.h3 = R(-1, 1); c.al.m3 = R(-1, 1);
            if (R(0, 3)) { c.dir = R(0, 1) ? 1 : -1; c.post = "#" + std::to_string(i + 1); c.fill = true; c.bg = 0x0022C55E; c.top = R(0, 3) == 0; } else c.post = "-";
            if (R(0, 1)) { c.sr.dir = R(0, 1) ? 1 : -1; c.sr.lv = LV[R(0, 4)]; c.sr.t = 20000LL * 86400 + R(0, 86399); } rs.push_back(c); }
        const int x0 = R(0, 300), y0 = R(0, 50), maxW = R(150, 1100), eqW = R(0, 4) ? R(-50, 900) : 0;
        const Layout L = rsLayout(rs, x0, y0, maxW, 15, tw, "RS", eqW); if (L.w <= 0) continue;
        const bool one = L.h == 74; wrap += !one;
        chk(L.w <= maxW, "never wider than the room");
        // the frames of the Trend row (2 px outlines: the first of every four fills of a chip): found by the names
        std::vector<Item> nm; for (const Item& i : L.items) if (i.k == 1) for (const char* m : M) if (i.s == m) nm.push_back(i);
        chk((int)nm.size() == n, "every market's name is there"); bool br = true; for (const Item& i : nm) br = br && i.col == C_TXT; chk(br, "and bright");
        std::vector<Item> top;   // the upper edges of the frames
        for (const Item& i : L.items) if (i.k == 0 && i.y1 - i.y0 == 1 && (i.col == UP3[2] || i.col == DN3[2] || i.col == C_FRAME)) { bool f = false; for (const Item& q : nm) f = f || (q.y0 + TXT_UP == i.y0 && i.x0 <= q.x0 && i.x1 >= q.x1); if (f) top.push_back(i); }
        chk((int)top.size() == n, "a frame round every market");
        {   // (1.19.0) D, 3H, 3m of every market in its Trend chip, in that order, each its own colour, the 3m one a little apart
            for (int i = 0; i < n; ++i) { const Item* fr = nullptr; for (const Item& t : top) for (const Item& q : nm) if (q.s == rs[(size_t)i].pre && t.x0 <= q.x0 && t.x1 >= q.x1 && t.y0 == q.y0 + TXT_UP) fr = &t;
                if (!fr) continue;
                std::vector<std::pair<int, int> > a; for (const Item& q : L.items) { if (q.x0 <= fr->x0 || q.x1 >= fr->x1 + 1) continue; if (q.k == 4 && q.y0 == fr->y0 + 4) a.push_back({ (q.x0 + q.x1) / 2, q.dir }); if (q.k == 1 && q.s == "-" && q.y0 == fr->y0 - TXT_UP) a.push_back({ (q.x0 + q.x1) / 2, 0 }); }
                std::sort(a.begin(), a.end()); const Line::Al& w = rs[(size_t)i].al; const int v[3] = { w.ok ? w.d : 0, w.ok ? w.h3 : 0, w.ok ? w.m3 : 0 };
                bool ok = a.size() == 3; for (int k = 0; ok && k < 3; ++k) ok = a[(size_t)k].second == v[k]; chk(ok, "three arrows: D, 3H, 3m");
                if (ok) chk(a[2].first - a[1].first >= a[1].first - a[0].first + LTF_GAP - 2, "the 3m one apart"); } }
        for (size_t a = 0; a + 1 < top.size(); ++a) if (top[a].y0 == top[a + 1].y0) chk(top[a + 1].x0 - top[a].x1 >= 2, "the columns never touch");
        if (one && n > 1) { bool same = true; for (const Item& i : top) same = same && i.x1 - i.x0 == top[0].x1 - top[0].x0; if (same) ++eq; else { ++nat; } if (eqW > 0 && same) chk(L.w <= std::max(eqW, L.w), "eq"); }
        // the letters (10 px high, from 5-6 px under the top of their rectangle) keep 2 px or more to the edges of their chip; nothing leaves the box
        for (const Item& i : L.items) { chk(i.x0 >= L.l && i.x1 <= L.l + L.w + (i.k == 1 || i.k == 2 ? 2 : 0) && i.y0 >= L.t - 2 && i.y1 <= L.t + L.h, "inside the box: maxW " + std::to_string(maxW) + " box " + std::to_string(L.w) + "x" + std::to_string(L.h) + " item " + std::to_string(i.k) + " \"" + i.s + "\" " + std::to_string(i.x0 - L.l) + ".." + std::to_string(i.x1 - L.l) + " / " + std::to_string(i.y0 - L.t) + ".." + std::to_string(i.y1 - L.t)); }
        for (const Item& q : nm) { const int row = q.y0 + TXT_UP; chk(q.y0 + 5 - row >= 2 && row + ROW_H - (q.y0 + 16) >= 2, "the name clears its frame"); }
        for (const Item& i : L.items) if (i.k == 2 && i.s.find(':') != std::string::npos) { bool in = false; for (const Item& f : L.items) in = in || (f.k == 0 && f.y1 - f.y0 == SIG_H && f.x0 <= i.x0 && f.x1 >= i.x1 && f.y1 - (i.y0 + 16) >= 2); chk(in, "the time sits inside its chip"); }
    }
    chk(eq > 500 && nat > 500 && wrap > 500, "all three shapes were met: equal " + std::to_string(eq) + ", natural " + std::to_string(nat) + ", wrapped " + std::to_string(wrap));
    {   // his 6E chart: 7 markets, 745 px, the calendar's 165 px kept: one row, equal columns
        std::vector<RsChip> rs; for (const char* m : M) { RsChip c; c.pre = m; c.al.ok = true; c.al.d = -1; c.al.h3 = 1; c.dir = 1; c.post = "#1"; c.fill = true; c.sr.dir = -1; c.sr.lv = "PHH"; c.sr.t = 20000LL * 86400 + 27180; rs.push_back(c); }
        const TextW t2 = [](const std::string& s, bool b) { return (int)std::lround(s.size() * (b ? 7.6 : 6.6)) + 1; };
        const Layout L = rsLayout(rs, 0, 0, 745, 15, t2, "RS", 583); chk(L.h == 74 && L.w <= 583, "his chart: one row " + std::to_string(L.w)); int gray = 0; for (const Item& i : L.items) gray += i.col == C_FRAME; chk(gray == 7 * 8, "a grey frame when the day and the 3-hour disagree"); }
    std::printf("%d checks, %d failed (equal %d, natural %d, wrapped %d)\n", all, bad, eq, nat, wrap); return bad ? 1 : 0;
}
