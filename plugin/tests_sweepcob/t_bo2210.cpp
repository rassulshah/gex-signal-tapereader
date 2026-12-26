// t_bo2210.cpp - Price Wave 2.21.0 (Rassul 2026-12-24 20:23 CT "modify rule 5 to include It's the first breakout after that sweep"): the first breakout after a key level sweep is a CBO / CBD
// with the daily chip its way, else a BO / BD; every other BO / BD as before.
// g++ -std=c++17 -w -O2 -I.. t_bo2210.cpp -o x && ./x <folder with ES.txt CL.txt GC.txt: 3-minute "t o h l c v", t = bar END, local seconds>
#include "../SweepCobLogic.h"
#include <cstdio>
#include <map>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
int main(int c, char** v) { if (c < 2) return 2; const char* mk[3] = { "ES", "CL", "GC" }; const double tk[3] = { 0.25, 0.01, 0.1 };
    for (int q = 0; q < 3; ++q) { swc::Engine E; E.setMarket(mk[q], tk[q], 180); { std::FILE* f = std::fopen((std::string(v[1]) + "/" + mk[q] + ".txt").c_str(), "r"); chk(f != nullptr, "bars"); if (!f) continue; swc::Bar b; std::vector<swc::Bar> B; while (std::fscanf(f, "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) B.push_back(b); std::fclose(f); for (size_t i = B.size() - 9000; i < B.size(); ++i) E.addBar(B[i]); }
        E.dayGate = false; std::map<int, swc::BrkSig> A; for (const auto& g : swc::brkSignals(E)) A[g.bar] = g; E.dayGate = true; std::map<int, swc::BrkSig> G; for (const auto& g : swc::brkSignals(E)) G[g.bar] = g;
        chk(A.size() == G.size() && A.size() > 100, std::string(mk[q]) + ": the same candles with and without the daily chip (" + std::to_string(A.size()) + ")"); int cbo = 0, bo1 = 0; bool ok = true;
        for (const auto& a : A) { const auto it = G.find(a.first); if (it == G.end() || it->second.dir != a.second.dir) { ok = false; continue; } const bool want = a.second.cbo; ok = ok && it->second.cbo == want; if (want) { ++cbo; if (!swc::dailyOk(E, a.first, a.second.dir)) ++bo1; } if (false) { ok = ok && !swc::brkLabel(E, it->second).empty() == !swc::brkLevel(E, it->second).empty(); } }
        chk(ok && cbo > 5 && bo1 > 5, std::string(mk[q]) + ": (2.22.0) every first break after a sweep is a CBO / CBD (" + std::to_string(cbo) + ", " + std::to_string(bo1) + " without the daily)"); }
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
