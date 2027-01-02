// 2.79.0 (Rassul 2027-01-01 19:42 CT "remove rule 7 and rule 6 or if there is a rally and there is a pullback that is 50% or more within the next 3 dnwaves that dont go below the rally low and none of the waves are
// bigger than the rally wave"): the circle and the Buy / Sell = a trigger on its side of the VWAP, or the turn of a 50% pullback after a Rly; the hourly candle does not count.
// g++ -std=c++17 -w -O1 -fsanitize=address,undefined -I.. t_rp2790.cpp && ./a.out
#include <cstring>
#include "SweepCobLogic.h"
#include <cstdio>
static int ok = 0, bad = 0; static void chk(bool c, const std::string& s) { c ? ++ok : ++bad; std::printf("%s %s\n", c ? "ok  " : "FAIL", s.c_str()); }
static std::vector<swc::Bar> rd(const char* p) { std::vector<swc::Bar> R; swc::Bar b; long long q; FILE* f = std::fopen(p, "r"); if (!f) return R; while (std::fscanf(f, "%lld %lf %lf %lf %lf %lf %lld", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v, &q) == 7) R.push_back(b); std::fclose(f); return R; }
static long long at(int d, int h, int m) { return 1798588800LL + (d - 30) * 86400LL + h * 3600 + m * 60; }   // December 2026, the chart's own clock
static int ix(const swc::Engine& E, long long t) { for (size_t i = 0; i < E.B.size(); ++i) if (E.B[i].t == t) return (int)i; return -1; }
static swc::Engine mk(const std::vector<swc::Bar>& B, const char* m, double tick, int n = -1) { swc::Engine E; E.setMarket(m, tick, 180); for (int i = 0; i < (n < 0 ? (int)B.size() : n); ++i) E.addBar(B[(size_t)i]); return E; }
// the rule again, written the plain way: every up wave before the low p, the whole list, no search, no early end
static bool hand(const swc::Engine& V, int i, int d) {
    const int p = d > 0 ? V.rr.pUp[i] : V.rr.pDn[i]; if (p < 1) return false; const double T = V.tick; auto H = [&](int x) { return std::llround((d > 0 ? V.B[x].h : -V.B[x].l) / T); }; auto L = [&](int x) { return std::llround((d > 0 ? V.B[x].l : -V.B[x].h) / T); };
    for (size_t k = 0; k < V.W.size(); ++k) { const swc::Wave& r = V.W[k]; if (r.dir != d || r.e >= p || r.s < 0) continue;
        std::vector<long long> dn; bool reached = false; for (size_t j = k + 1; j < V.W.size() && V.W[j].s < p; ++j) if (V.W[j].dir == -d) { reached = V.W[j].e >= p; dn.push_back(H(V.W[j].s) - L(reached ? p : V.W[j].e)); } if (!reached || dn.empty() || dn.size() > 3) continue;
        const long long size = H(r.e) - L(r.s); bool good = 2 * (H(r.e) - L(p)) >= size; for (long long z : dn) good = good && z <= size; for (int x = r.e + 1; x <= i; ++x) good = good && L(x) >= L(r.s); if (!good || r.conf > i) continue;
        // the Rly as it stood at i: the same two rules on an engine that ends there
        std::vector<swc::Bar> B(V.B.begin(), V.B.begin() + i + 1); const swc::Engine E0 = mk(B, V.mkt.c_str(), T), Q = swc::liveView(E0, nullptr); for (const swc::Wave& w : Q.W) if (w.s == r.s && w.e == r.e && w.dir == d && (w.rly || w.rlyE)) return true; }
    return false; }
int main() {
    const auto C = rd("cl_1231.txt"), S = rd("es_1231.txt"); chk(C.size() > 1000 && S.size() > 1000, "the candles"); const swc::Engine E = mk(C, "CL", .01), Q = mk(S, "ES", .25), c = swc::liveView(E, nullptr), s = swc::liveView(Q, nullptr);
    {   const int i = ix(s, at(31, 13, 42)), k = swc::bsRly(s, i, 1); chk(i > 0 && s.B[i].c < s.VW[i] && swc::bsSide(s, i) == 1, "ES 1:42 PM: under the VWAP, now a green circle");
        chk(k >= 0 && s.B[s.W[k].e].t == at(31, 13, 9) && s.B[s.W[k].s].l == 7287.5 && s.B[s.W[k].e].h == 7302.5, "its Rly: 7287.50 to 7302.50, the high at 1:09 PM"); chk(k >= 0 && s.B[s.rr.pUp[i]].l == 7292.25, "the pullback low 7292.25 = 68% of it, the 1st down wave"); }
    {   const int i = ix(s, at(31, 6, 15)); chk(swc::bsSide(s, i) == -1 && swc::hrCandle(s, i) == 1, "ES 6:15 AM: a red circle in an hour that was still green"); }
    {   const int i = ix(c, at(31, 11, 36)); chk(swc::bsSide(c, i) == -1 && swc::hrCandle(c, i) == 1, "crude 11:36 AM: a red circle in an hour that was still green"); chk(swc::bsSide(c, ix(c, at(30, 20, 3))) == 1, "crude 8:03 PM: a green circle"); }
    for (const swc::Engine* e : { &c, &s }) { int n = 0, vw = 0, rl = 0, off = 0, none = 0; for (int i = 0; i < (int)e->B.size(); ++i) { const int d = e->rr.rAt(i), b = swc::bsSide(*e, i); if (!d) { off += b != 0; continue; } ++n; const bool v = e->VW[i] > 0 && (d > 0 ? e->B[i].c > e->VW[i] : e->B[i].c < e->VW[i]), h = hand(*e, i, d); off += (swc::bsRly(*e, i, d) >= 0) != h; off += b != (v || h ? d : 0); vw += v; rl += h && !v; none += !v && !h; }
        chk(off == 0 && n > 50 && rl > 0 && none > 10, e->mkt + ": " + std::to_string(n) + " triggers, " + std::to_string(vw) + " on their side of the VWAP, " + std::to_string(rl) + " more after a Rly, " + std::to_string(none) + " without a circle; by hand " + std::to_string(off) + " different"); }
    // nothing changes afterwards: what stood when the candle closed is what the finished chart shows
    for (int q = 0; q < 2; ++q) { const auto& B = q ? S : C; const swc::Engine& F = q ? s : c; swc::Engine G; G.setMarket(q ? "ES" : "CL", q ? .25 : .01, 180); int n = 0, off = 0; for (size_t i = 0; i < B.size(); ++i) { G.addBar(B[i]); if (!G.rr.rAt((int)i)) continue; ++n; const swc::Engine V = swc::liveView(G, nullptr); off += swc::bsSide(V, (int)i) != swc::bsSide(F, (int)i); }
        chk(n > 50 && off == 0, std::string(q ? "ES" : "CL") + ": " + std::to_string(n) + " triggers, " + std::to_string(off) + " changed after their close"); }
    // bounds
    chk(swc::bsRly(s, -1, 1) == -1 && swc::bsRly(s, (int)s.B.size(), 1) == -1 && swc::bsRly(s, 5, 0) == -1 && swc::bsSide(s, 1 << 30) == 0, "out of range: none"); { swc::Engine Z; Z.setMarket("ES", .25, 180); chk(swc::bsRly(Z, 0, 1) == -1, "no candles: none"); }
    std::printf("%d passed, %d failed\n", ok, bad); return bad; }
