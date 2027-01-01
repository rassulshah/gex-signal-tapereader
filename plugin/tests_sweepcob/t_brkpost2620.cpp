// t_brkpost2620.cpp - Price Wave 2.72.0 (2.62.0): the break candles for the strips (brkPost): every BO / BD and (2.72.0) every other candle that breaks the last swing, the newest first, each once.
// The swings are checked with a 3-bar High / Low ZigZag of the test's own. Real candles: brkpost_EU.txt (to Dec 31, 4:00 PM) and ez2700_*.txt. Times = the candle's END, as on his chart.
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <set>
static int P = 0, F = 0; static void ok(bool c, const std::string& t) { if (c) ++P; else { ++F; std::printf("FAIL %s\n", t.c_str()); } }
int main() { struct M { const char* m; double tk; const char* f; }; const M A[] = { { "EU", .00005, "brkpost_EU.txt" }, { "ES", .25, "ez2700_ES.txt" }, { "NQ", .25, "ez2700_NQ.txt" }, { "CL", .01, "ez2700_CL.txt" }, { "GC", .1, "ez2700_GC.txt" }, { "HG", .0005, "ez2700_HG.txt" } };
    for (const M& q : A) { const std::string m = q.m; swc::Engine E; E.setMarket(m, q.tk, 180); std::vector<swc::Bar> B; { std::ifstream in(q.f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) { B.push_back(b); E.addBar(b); } } const int N = (int)B.size(); ok(N > 1500, m + ": data");
        const swc::Engine D = swc::liveView(E, nullptr); std::map<long long, int> at; for (int i = 0; i < N; ++i) at[B[(size_t)i].t] = i; std::vector<int> up(N, -1), dn(N, -1);   // the last up / down pivot confirmed by each close
        int d = 0, S = -1, X = 0, lu = -1, ld = -1; for (int j = 0; j < N; ++j) { if (j == 1) d = B[1].h >= B[0].h ? 1 : -1; if (j >= 1) { if (d > 0) { if (B[j].h > B[X].h) X = j; else if (j >= 3 && j != X && B[j].l < std::min(B[j - 1].l, std::min(B[j - 2].l, B[j - 3].l))) { lu = X; X = j; d = -1; } }
            else { if (B[j].l < B[X].l) X = j; else if (j >= 3 && j != X && B[j].h > std::max(B[j - 1].h, std::max(B[j - 2].h, B[j - 3].h))) { ld = X; X = j; d = 1; } } } up[j] = lu; dn[j] = ld; } (void)S;
        std::set<int> bo; for (const swc::BrkSig& g : D.brk) bo.insert(g.bar); std::set<int> got; std::map<int, int> per; int more = 0, wrong = 0, swing = 0; bool order = true; long long last = 1LL << 60; std::istringstream f(swc::brkPost(D)); std::string x; size_t k = 0;
        while (std::getline(f, x, ';')) { ++k; const long long t = std::atoll(x.c_str()); const int s = std::atoi(x.c_str() + x.find(',') + 1); order = order && t < last; last = t; if (!at.count(t)) { ++wrong; continue; } const int i = at[t]; got.insert(i); const swc::Bar& b = B[(size_t)i]; if (!(s > 0 ? b.c > b.o : b.c < b.o)) ++wrong; if (bo.count(i)) continue;
            ++more; const int pv = i > 0 ? (s > 0 ? up[i - 1] : dn[i - 1]) : -1; if (pv < 0 || !(s > 0 ? b.h > B[pv].h : b.l < B[pv].l) || !(b.h - b.l > B[i - 1].h - B[i - 1].l)) ++swing; else if (++per[pv * 2 + (s > 0)] > 1) ++swing; }
        int lost = 0; const int from = got.empty() ? 0 : *got.begin(); for (int i : bo) if (i >= from && !got.count(i)) ++lost; std::printf("%s: %zu BO / BD, %zu sent, %d more\n", q.m, bo.size(), k, more);
        ok(!lost && bo.size() > 30, m + ": every BO / BD is sent"); ok(more > 20 && !swing, m + ": every other one trades through the last confirmed swing, with a bigger range than the candle before, one per swing (" + std::to_string(swing) + " wrong)"); ok(!wrong && order && k <= 300 && swc::brkPost(D).size() < 16000, m + ": a candle of its colour, the newest first, fits the board");
        if (m == "EU") { const int i = at.count(1798731360LL) ? at[1798731360LL] : -1; ok(i > 0 && std::fabs(B[(size_t)i].c - 1.05735) < 1e-9 && got.count(i) && !bo.count(i) && up[i - 1] >= 0 && B[(size_t)up[i - 1]].t == 1798730460LL, "his candle (Dec 31, 3:36 PM) breaks the 3:21 PM swing high: sent, and still no BO"); }
        // never repainted: what was sent at any candle stays
        if (m == "EU") { swc::Engine R; R.setMarket(m, q.tk, 180); std::set<std::pair<int, int> > seen; int gone = 0; for (int i = 0; i < N; ++i) { R.addBar(B[(size_t)i]); if (i < N - 260) continue; const std::vector<std::pair<int, int> > w = swc::swingBreaks(R); const std::set<std::pair<int, int> > now(w.begin(), w.end()); for (const auto& g : seen) if (!now.count(g)) ++gone; seen = now; } ok(!gone && seen.size() > 50, "candle by candle: nothing sent is taken back"); } }
    std::printf("t_brkpost2620: %d pass, %d fail\n", P, F); return F ? 1 : 0; }
