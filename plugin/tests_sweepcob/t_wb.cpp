// t_wb.cpp - SweepCobLogic 1.65.0 THE WAVE BOXES (Rassul 2026-12-07 "build", mockup wave-boxes.html): the GC 12-07 Rly 11:57 -> 12:45
// (3774.4 -> 3793.0) cut into 12 boxes must match the mockup; the bearish mirror; the layout (column from the origin candle, P line after it)
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
static int pass = 0, fail = 0;
static void C(bool ok, const char* m) { if (ok) ++pass; else { ++fail; std::printf("FAIL %s\n", m); } }
int main() {
    swc::WavePoc P; P.dir = 1; P.org = 3774.4; P.ext = 3793.0; P.s = 10; P.e = 26;
    { std::ifstream in("gc_1207_rly_rows.txt"); double px, v; while (in >> px >> v) P.rows.push_back(std::make_pair(px, v)); }
    C(P.rows.size() > 150, "GC rows loaded");
    C(swc::wavePocPick(P, 0.1), "P picked");
    const std::vector<swc::WaveBox> B = swc::waveBoxes(P);
    C(B.size() == 12, "12 boxes");
    int top = 0, jump = 0; for (const auto& b : B) { if (b.kind == 1) ++top; if (b.kind == 2) ++jump; }
    C(top == 2 && B[6].kind == 1 && B[7].kind == 1, "green = 3783.7-3785.3 and 3785.3-3786.8 (the mockup's 1.7x 562 / 1.7x 547)");
    C(std::fabs(B[6].lo - 3783.7) < 0.01 && std::lround(B[6].vol) == 562 && std::lround(B[7].vol) == 547, "box 7 = 3783.7, 562 lots; box 8 547");
    C(jump == 1 && B[5].kind == 2 && std::lround(B[5].vol) == 326 && std::fabs(B[5].jx - 326.0 / 139.0) < 0.02, "cyan = 3782.2-3783.7 (139 -> 326, 2.3x)");
    C(swc::wbText(B[5]) == "2.3x 326" && swc::wbText(B[6]) == "1.7x 562" && swc::wbText(B[0]) == "374", "box texts");
    double tot = 0; for (const auto& b : B) tot += b.vol; double rt = 0; for (const auto& r : P.rows) rt += r.second; C(std::fabs(tot - rt) < 1e-6, "every lot in a box");
    // bearish mirror: prices flipped around 3800 -> the same boxes mirrored, the jump box now compares with the box ABOVE it
    swc::WavePoc Q = P; Q.dir = -1; Q.org = 7600 - 3774.4; Q.ext = 7600 - 3793.0; Q.rows.clear(); for (const auto& r : P.rows) Q.rows.push_back(std::make_pair(7600 - r.first, r.second));
    const std::vector<swc::WaveBox> R = swc::waveBoxes(Q);
    bool mir = R.size() == 12; for (int i = 0; mir && i < 12; ++i) mir = R[(size_t)i].kind == B[(size_t)(11 - i)].kind && std::fabs(R[(size_t)i].vol - B[(size_t)(11 - i)].vol) < 1e-6;
    C(mir, "bearish = the mirror (cyan compares with the box above)");
    // layout
    swc::View v; v.first = 0; v.last = 60; v.bw = 8; v.textH = 14; v.lastX = 700;
    v.X = [](int j) { return 20.0 + j * 10.0; }; v.Y = [](double p) { return 20.0 + (3796 - p) * 16.0; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; };
    P.endBar = -1; const std::vector<swc::Prim> L = swc::wavePocLayout(P, v, 0.1);
    int fills = 0, texts = 0, minX = 99999, colR = 0; bool lineAfter = false;
    for (const auto& p : L) { if (p.k == 0) { ++fills; colR = std::max(colR, p.x1); } if (p.k == 1 && p.ctr) ++texts; if (p.k != 1 || p.ctr) minX = std::min(minX, std::min(p.x0, p.x1));
        if (p.k == 2 && !p.thin && p.y0 == (int)std::lround(v.Y(P.pocPx)) && p.x1 == v.lastX) lineAfter = p.x0 > colR; }
    C(fills == 3 && texts == 12, "3 filled boxes (2 green + 1 cyan), 12 numbers");
    C(minX == (int)std::lround(v.X(P.s) - v.bw * 0.45), "the column starts at the origin candle");
    C(lineAfter, "the P line runs right from the column");
    // tiny rows: no numbers (row under textH - 3 px)
    swc::View s2 = v; s2.Y = [](double p) { return 20.0 + (3796 - p) * 4.0; };
    int t2 = 0; for (const auto& p : swc::wavePocLayout(P, s2, 0.1)) if (p.k == 1 && p.ctr) ++t2; C(t2 == 0, "boxes too short for text -> boxes only");
    // degenerate inputs
    swc::WavePoc E; C(swc::waveBoxes(E).empty(), "no rows -> no boxes"); swc::WavePoc F = P; F.ext = F.org; C(swc::waveBoxes(F).empty(), "flat wave -> no boxes");
    std::printf("t_wb: %d passed, %d failed\n", pass, fail); return fail ? 1 : 0;
}
