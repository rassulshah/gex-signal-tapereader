// t_brk2580.cpp - Price Wave 2.58.0 (Rassul 2026-12-29 16:05 CT "for there to be a sell signals , the last signal should have been a  BD not a BO"; 15:47 the prior session's POC / LPoc as levels): real ES and GC candles Dec 22 - 29
// (2.77.0) this test is about the rules before the hourly candle was asked of every BO / BD and Buy / Sell (t_rb2770 tests that one): it is off here
#define SWC_HOUR_ALIGN 0
#include "SweepCobLogic.h"
#include <cstdio>
#include <fstream>
static int np = 0, nf = 0; static void C(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static swc::Engine load(const char* f, const char* m, double tick) { swc::Engine E; E.setMarket(m, tick, 180); E.rr.pocMust = false; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) E.addBar(b); return E; }
int main() {
    const long long D29 = 1798502400; const std::vector<double> none; const std::map<long long, swc::WavePoc> W; std::vector<spc::Pk> P; { lln::Reader R; R.ses = true; R.poll("../tests_lqz/sess_es_1229.csv", "ES", 0); P = spc::all(R.f); } C(P.size() > 10, "the session lines");
    int all = 0, blocked = 0, bad = 0; for (int k = 0; k < 2; ++k) { const swc::Engine E = load(k ? "brk2580_GC.txt" : "brk2580_ES.txt", k ? "GC" : "ES", k ? .1 : .25), D = swc::liveView(E, nullptr); const std::vector<double> atr = swc::wilderAtr(D, swc::WP_ATR_N); C(D.brk.size() > 30, std::to_string(D.brk.size()) + " breakouts");
        for (int i = 20; i < (int)D.B.size(); ++i) { const int d = swc::bsSide(D, i); if (!d) continue; int l = 0; for (int j = i; j >= 0 && !l; --j) for (const swc::BrkSig& g : D.brk) if ((g.cbo ? std::max(g.bar, g.ok) : g.bar) == j) l = g.dir;   // by hand: back from the candle to the first breakout met
            std::vector<swc::BsZ> Z(1); Z[0].t = D.B[(size_t)i].t - 180; Z[0].atr = 1000; Z[0].cr = Z[0].ps = D.B[(size_t)i].c - d * D.tick;   // a CR / PS everywhere
            const std::string s = swc::bsLevel(D, i, W, atr, Z); ++all; if (l != d) ++blocked; if (l != swc::lastBrk(D, i) && !(l && swc::lastBrk(D, i))) ++bad; if ((l == d) == s.empty()) ++bad;
            // no look ahead: the same answer with the candles up to it alone
            if (all % 7 == 0) { swc::Engine F; F.setMarket(k ? "GC" : "ES", D.tick, 180); F.rr.pocMust = false; for (int j = 0; j <= i; ++j) F.addBar(E.B[(size_t)j]); const swc::Engine G = swc::liveView(F, nullptr); if (swc::lastBrk(G, i) != swc::lastBrk(D, i)) { ++bad; std::printf("  at %lld: %d then, %d now\n", D.B[(size_t)i].t, swc::lastBrk(G, i), swc::lastBrk(D, i)); } } }
        if (!k) { std::map<long long, int> ix; for (int i = 0; i < (int)D.B.size(); ++i) ix[D.B[(size_t)i].t] = i; const std::vector<swc::BsZ> Z; const auto at = [&](int h, int m) { return ix[D29 + h * 3600 + m * 60]; };
            C(swc::bsSide(D, at(8, 33)) == 1 && swc::lastBrk(D, at(8, 33)) == -1 && swc::bsLevel(D, at(8, 33), W, atr, Z, nullptr, &P).empty(), "ES 8:33 AM Buy trigger, the last breakout a BD (8:30): no badge");
            C(swc::bsLevel(D, at(8, 48), W, atr, Z, nullptr, &P) == "LnPoc" && swc::bsLevel(D, at(9, 9), W, atr, Z, nullptr, &P) == "LnPoc", "ES 8:48 and 9:09 AM Sells: at London's POC 7478, the last breakout a BD"); C(swc::bsLevel(D, at(8, 48), W, atr, Z).empty(), "without the session's levels: none"); } }
    C(all > 60 && blocked > 5 && bad == 0, std::to_string(all) + " triggers by hand, " + std::to_string(blocked) + " with the last breakout against them, " + std::to_string(bad) + " wrong");
    { swc::Engine E = load("brk2580_ES.txt", "ES", .25); C(E.brk.empty(), "no breakout list (closed candles alone): the rule waits, nothing is blocked"); swc::Engine Q; Q.B.resize(10); swc::BrkSig g; g.bar = 3; g.dir = 1; Q.brk.push_back(g); g.bar = 5; g.ok = 7; g.cbo = true; g.dir = -1; Q.brk.push_back(g); C(swc::lastBrk(Q, 2) == 0 && swc::lastBrk(Q, 3) == 1 && swc::lastBrk(Q, 6) == 1 && swc::lastBrk(Q, 7) == -1, "a CBD counts from the candle that made it one"); }
    swc::BsRec R; swc::bsParse("100,-1,LnPoc,7472.5\n200,1,ALPoc,7460\n300,-1,DyLPoc,1\n400,1,Lnpoc,1\n", R); C(R.size() == 3 && R[100].second == "LnPoc" && R[300].second == "DyLPoc", "the record keeps the new names");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
