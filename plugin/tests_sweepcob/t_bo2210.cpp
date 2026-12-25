// t_bo2210.cpp - Price Wave 2.21.1 (Rassul 2026-12-24 20:50 CT "lets turn it back for BO and CBO"): the first breakout after a key level sweep is a CBO / CBD with the daily chip its way, else
// nothing; every BO / BD the same with and without the daily chip.
// g++ -std=c++17 -w -O2 -I.. t_bo2210.cpp -o x && ./x <folder with ES.txt CL.txt GC.txt: 3-minute "t o h l c v", t = bar END, local seconds>
#include "../SweepCobLogic.h"
#include <cstdio>
#include <map>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
int main(int c, char** v) { if (c < 2) return 2; const char* mk[3] = { "ES", "CL", "GC" }; const double tk[3] = { 0.25, 0.01, 0.1 };
    for (int q = 0; q < 3; ++q) { swc::Engine E; E.setMarket(mk[q], tk[q], 180); { std::FILE* f = std::fopen((std::string(v[1]) + "/" + mk[q] + ".txt").c_str(), "r"); chk(f != nullptr, "bars"); if (!f) continue; swc::Bar b; std::vector<swc::Bar> B; while (std::fscanf(f, "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) B.push_back(b); std::fclose(f); for (size_t i = B.size() - 9000; i < B.size(); ++i) E.addBar(B[i]); }
        E.dayGate = false; std::map<int, swc::BrkSig> A; for (const auto& g : swc::brkSignals(E)) A[g.bar] = g; E.dayGate = true; std::map<int, swc::BrkSig> G; for (const auto& g : swc::brkSignals(E)) G[g.bar] = g;
         int cbo = 0, bo1 = 0; bool ok = true;
        for (const auto& a : A) { const auto it = G.find(a.first); const bool out = a.second.cbo && !swc::dailyOk(E, a.first, a.second.dir); if (out) { ++bo1; ok = ok && it == G.end(); continue; } ok = ok && it != G.end() && it->second.dir == a.second.dir && it->second.cbo == a.second.cbo; if (a.second.cbo) ++cbo; }
        chk(ok && cbo > 5 && bo1 > 5 && A.size() == G.size() + (size_t)bo1, std::string(mk[q]) + ": CBO / CBD only with the daily (" + std::to_string(cbo) + "), the other first breaks not drawn (" + std::to_string(bo1) + ")"); }
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
