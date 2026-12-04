// t_tst.cpp - lsSweepCobZig 1.27.0 Tst (Rassul 2026-12-03 18:03-18:05 CT): the CL Dec 2 evening case, plus rule checks on edited bars.
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
static int fails = 0;
static void ok(bool c, const char* w) { if (!c) { ++fails; std::printf("FAIL %s\n", w); } }
static std::vector<swc::Bar> load(const char* p) { std::vector<swc::Bar> B; std::ifstream in(p); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
static swc::Engine run(const std::vector<swc::Bar>& B, size_t n) { swc::Engine E; E.setMarket("CL", 0.01, 180); for (size_t i = 0; i < n && i < B.size(); ++i) E.addBar(B[i]); return swc::liveView(E, nullptr); }
static const swc::Wave* waveEndingAt(const swc::Engine& T, long long tEnd) { for (const swc::Wave& w : T.W) if (w.e >= 0 && T.B[(size_t)w.e].t == tEnd) return &w; return nullptr; }
int main() {
    std::vector<swc::Bar> B = load("cl_1202_bars.txt"); ok(B.size() > 880, "fixture loaded");
    const long long tTst = 1796247360;   // the 0.9 up-wave pivot candle (21:33-21:36 CT Dec 2; t = bar END)
    { const swc::Engine T = run(B, B.size()); const swc::Wave* w = waveEndingAt(T, tTst);
      ok(w != nullptr, "the 0.9 pivot is a wave end");
      if (w) { ok(w->tst, "Tst on the 0.9 pullback that tagged the 87.09 break line"); ok(!w->pb, "not a Pb"); ok(w->rev > w->e, "a Rev after the Tst"); }
      int nT = 0; for (const swc::Wave& x : T.W) if (x.tst && x.pb) ++nT; ok(nT == 0, "a Pb is never also a Tst"); }
    // the pivot trades above the break candle's high -> no Tst
    { std::vector<swc::Bar> C = B; for (swc::Bar& b : C) if (b.t == tTst) b.h = 87.30;
      const swc::Engine T = run(C, C.size()); const swc::Wave* w = waveEndingAt(T, tTst); ok(!w || !w->tst, "no Tst above the break candle's high"); }
    // the pullback never reaches the line -> no Tst
    { std::vector<swc::Bar> C = B; for (swc::Bar& b : C) if (b.t == tTst) { b.h = 87.05; b.c = std::min(b.c, 87.04); b.o = std::min(b.o, 87.05); }
      const swc::Engine T = run(C, C.size()); const swc::Wave* w = waveEndingAt(T, tTst); ok(!w || !w->tst, "no Tst short of the line"); }
    // no look-ahead into the drawing: a layout never throws and draws one Tst badge
    { const swc::Engine T = run(B, B.size()); swc::View v; v.l = 0; v.r = 2000; v.t = 0; v.b = 800; v.first = (int)B.size() - 104; v.last = (int)B.size() - 1; v.bw = 7;
      v.X = [&](int i) { return 10.0 + (i - v.first) * 18.0; }; v.Y = [](double p) { return 40 + (87.6 - p) * 500; }; v.textW = [](const std::string& s) { return (int)s.size() * 7 + 2; }; v.textH = 13;
      int n = 0; for (const swc::Prim& p : swc::zigLayout(T, v, nullptr)) if (p.k == 1 && p.s == "Tst") ++n; ok(n == 1, "one Tst badge drawn"); }
    std::printf("%s %d\n", fails ? "FAILED" : "all passed", fails); return fails ? 1 : 0; }
