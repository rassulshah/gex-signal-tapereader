// CobBoxLogic 1.33.0 (Rassul 2027-01-02 09:58 CT "switch the positions where the candle chips are on top of the rotation chips", 09:59 "build"): in each market's Trend box the three candle squares stand over the three rotation arrows.
// g++ -std=c++17 -w -fsanitize=address,undefined -I.. t_tr2810.cpp && ./a.out [items.txt]
#include <cstring>
#include "CobBoxLogic.h"
#include <cstdio>
#include <fstream>
static int ok = 0, bad = 0; static void chk(bool c, const std::string& s) { c ? ++ok : ++bad; std::printf("%s %s\n", c ? "ok  " : "FAIL", s.c_str()); }
int main(int n, char** a) {
    const char* M[] = { "HG", "CL", "GC", "NG", "6E", "ES", "NQ" }; const int D[7][3] = { { 1, 0, 0 }, { 0, 1, -1 }, { 0, 1, -1 }, { 0, 0, 0 }, { 0, 0, 0 }, { -1, -1, 1 }, { -1, -1, 1 } }, C[7][3] = { { 1, -1, 1 }, { 1, -1, 1 }, { 1, -1, 1 }, { 0, 0, 0 }, { 0, 0, 0 }, { -1, 1, -1 }, { -1, 1, -1 } };
    std::vector<cbx::RsChip> R; for (int i = 0; i < 7; ++i) { cbx::RsChip c; c.pre = M[i]; c.none = true; c.al.ok = true; c.al.d = D[i][0]; c.al.h3 = D[i][1]; c.al.m3 = D[i][2]; c.al.cOk = i != 3 && i != 4; for (int k = 0; k < 3; ++k) c.al.c[k] = C[i][k]; R.push_back(c); }
    auto tw = [](const std::string& s, bool b) { return (int)(s.size() * (b ? 8 : 7)); };
    for (int lh : { 15, 17, 19 }) for (int mw : { 400, 560, 700, 1200 }) { const cbx::Layout L = cbx::rsLayout(R, 10, 20, mw, lh, tw, "RS Asia", mw); int box = 0, sq = 0, ar = 0, over = 0, out = 0, wrong = 0, apart = 99;
        // the Trend box of a market = its four outline fills: take the squares (8 x 8 fills) and the arrows by column
        std::vector<cbx::Item> S, A; for (const auto& i : L.items) { if (i.k == 0 && i.x1 - i.x0 == 8 && i.y1 - i.y0 == 8) S.push_back(i); if (i.k == 4) A.push_back(i); }
        for (const auto& s : S) for (const auto& w : A) { const bool col = std::abs((s.x0 + s.x1) / 2 - (w.x0 + w.x1) / 2) <= 1, near = std::abs(s.y0 - w.y0) < 20; if (col && near) { ++box; if (!(s.y1 <= w.y0)) ++wrong; apart = std::min(apart, w.y0 - s.y1); } if (s.x0 <= w.x1 && w.x0 <= s.x1 && s.y0 < w.y1 && w.y0 < s.y1) ++over; }
        for (const auto& i : L.items) if (i.x0 < 10 || i.x1 > 10 + L.w + 1 || i.y0 < 20 || i.y1 > 20 + L.h + 3) ++out;
        chk(S.size() == 15 && A.size() == 11 && box == 11 && wrong == 0 && over == 0 && apart >= 1, "line " + std::to_string(lh) + ", box " + std::to_string(mw) + ": 15 squares, " + std::to_string(box) + " with an arrow right under them, " + std::to_string(apart) + " px apart, none overlaps"); chk(out == 0, "all inside the box");
        int lo = 0; for (const auto& w : A) { bool in = false; for (const auto& s : S) if (std::abs((s.x0 + s.x1) / 2 - (w.x0 + w.x1) / 2) <= 1 && w.y1 <= s.y0 + 20 && w.y0 > s.y0) in = true; lo += !in; } chk(lo == 0, "every arrow ends inside its market's box");
        if (lh == 17 && mw == 700 && n > 1) { std::ofstream f(a[1]); f << 10 << ' ' << 20 << ' ' << 10 + L.w << ' ' << 20 + L.h << "\n"; for (const auto& i : L.items) f << i.k << ' ' << i.x0 << ' ' << i.y0 << ' ' << i.x1 << ' ' << i.y1 << ' ' << i.col << ' ' << i.dir << ' ' << (i.s.empty() ? "." : i.s) << "\n"; } }
    // a market whose candles are not known: no squares, its arrows / dashes where they always were
    { std::vector<cbx::RsChip> Q(1, R[5]); Q[0].al.cOk = false; const auto L = cbx::rsLayout(Q, 10, 20, 400, 17, tw); int s = 0, y = -1, top = 1 << 30; for (const auto& i : L.items) { if (i.k == 0 && i.x1 - i.x0 == 8 && i.y1 - i.y0 == 8) ++s; if (i.k == 4 && y < 0) y = i.y0; if (i.k == 0 && i.x1 - i.x0 > 20) top = std::min(top, i.y0); } chk(s == 0 && y > 0 && y - top <= 5, "no candle known: no squares, the arrows on the first line (" + std::to_string(y - top) + " px under the edge)"); }
    std::printf("%d passed, %d failed\n", ok, bad); return bad; }
