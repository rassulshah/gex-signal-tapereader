// t_trig280.cpp - Price Wave 2.8.0 / RangeRLogic 1.1.0 THE UNIVERSAL TRIGGER (Rassul 2026-12-18 09:55-10:01 CT "we will call condtion 1 expansion
// and condition 2 contraction. condition 3 is color . condition 4 is pivot", "call 5 strong close. so basically the trigger looks for expansion after
// contraction from a pivot and confirms with a strong close", "we will use this as a universal trigger. you can update the R after the pullback tests").
// Fixtures: his ES 3-minute bars (23,880 candles), ES / HG Dec 11 chart bars, his ES 3-hour chart Dec 1 - 15.
// (2026-12-26, RangeRLogic 1.6.0) this file tests the 1.5.0 trigger; the one in use now is tested by t_trg2230.cpp and tests_volrange/t_vr1330.cpp
#ifndef RGR_DS
#define RGR_DS false
#endif
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <string>
#include <map>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& w) { std::printf("%s %s\n", c ? "PASS" : "FAIL", w.c_str()); c ? ++np : ++nf; }
static swc::Engine load(const char* f, const char* m, double tick, int spb, bool gate) {
    swc::Engine E; E.rrGate = gate; if (spb == 10800) E.htfMode = true; E.setMarket(m, tick, spb); std::ifstream in(f); std::string line;
    while (std::getline(in, line)) { if (line.empty() || line[0] == '#') continue; swc::Bar b; if (std::sscanf(line.c_str(), "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) E.addBar(b); }
    return E;
}
static double rT(const swc::Engine& T, int i) { return rgr::ticksOf(T.B[(size_t)i].h, T.B[(size_t)i].l, T.tick); }
int main() {
    chk(std::string(rgr::VERSION) == "1.6.0" && !rgr::EXPANSION_ON, std::string("RangeRLogic 1.5.0 (no expansion; no POC in these fixtures = that check skipped), Price Wave ") + swc::VERSION);   // (RangeRLogic 1.5.0, Rassul 2026-12-24 19:32 CT "update R on the range to also include the condition of a close above the bars poc for bullish and vice versa.") was 1.4.0
    struct Fx { const char* f; const char* m; double tick; int spb; } fx[] = { { "es_bars.txt", "ES", 0.25, 180 }, { "es_1211_chart_bars.txt", "ES", 0.25, 180 },
        { "hg_1211_chart_bars.txt", "HG", 0.0005, 180 }, { "htf_es3h_1215.txt", "ES", 0.25, 10800 } };
    int totG = 0, totO = 0, notThrust = 0, notP = 0;
    for (const Fx& x : fx) {
        const swc::Engine G0 = load(x.f, x.m, x.tick, x.spb, true), O0 = load(x.f, x.m, x.tick, x.spb, false);
        const swc::Engine G = swc::liveView(G0, nullptr), O = swc::liveView(O0, nullptr); const int n = (int)G.B.size();
        const std::string tag = std::string(x.f) + " (" + std::to_string(n) + " candles, " + (x.spb == 10800 ? "3-hour" : "3-minute") + "): ";
        int g = 0, o = 0; bool every = true, cond = true;
        for (const swc::Wave& w : O.W) if (w.rev >= 0) ++o;
        for (const swc::Wave& w : G.W) if (w.rev >= 0) { ++g; const int q = w.rev, d = -w.dir;
            if (!swc::trigR(G, q, d, w.e) || q < w.e || q - w.e > swc::REV_LOOK) every = false;
            // the five conditions, re-checked from the bars: 1 expansion or 2 contraction (with expansion), 3 colour, 4 pivot, 5 strong close
            const swc::Bar& b = G.B[(size_t)q]; const swc::Bar& pv = G.B[(size_t)w.e]; const swc::Bar& pr = G.B[(size_t)q - 1];
            const size_t k = (size_t)q; const bool expn = !rgr::EXPANSION_ON || (rT(G, q) > rT(G, q - 1) && rT(G, q) > G.rr.A3[k] && G.rr.A3[k] > G.rr.A8[k]);   // (1.4.0) off
            const bool contr = true;   // (RangeRLogic 1.3.0, Rassul 18:42 "contraction is not required")
            const bool colour = d > 0 ? b.c > b.o : b.c < b.o, pivot = d > 0 ? b.l < pv.h : b.h > pv.l, strong = d > 0 ? b.c > pr.h : b.c < pr.l;
            if (!(expn && contr && colour && pivot && strong)) cond = false;
            if ((w.tst || w.bkt || w.toi) && !swc::revCandle(G, q, w.e, d)) ++notThrust;   // the 1.2x Thrust / PIC rule no longer needed
            double P = 0; { const auto it = G.poc.find(G.B[(size_t)0].t); (void)it; }
            if (w.tpoc) { for (const swc::Wave& r : G.W) if ((r.rly || r.cob) && r.dir == d && r.e < w.s + 1 && r.e >= 0) { const auto it = G.poc.find(G.B[(size_t)r.s].t); if (it != G.poc.end()) P = it->second; }
                if (P > 0 && !(d > 0 ? b.c > P : b.c < P)) ++notP; } }
        totG += g; totO += o;
        std::printf("%s R / blue dot: %d with the universal trigger, %d with the old rules (no Range R)\n", tag.c_str(), g, o);
        chk(every, tag + "every R is the universal trigger on its own test pivot, within REV_LOOK candles (" + std::to_string(g) + ")");
        chk(cond, tag + "every R re-checked from the bars (1.4.0): green, low under the pivot candle's high, close above the prior candle's high (red: mirror)");
    }
    std::printf("Tst / Tbo / Tor R's without the old 1.2x Thrust / PIC: %d; Tpoc R's that do not close past P: %d\n", notThrust, notP);
    chk(totG > 0 && notThrust > 0, "the R after a Tst / Tbo / Tor no longer needs the 1.2x Thrust / PIC (" + std::to_string(notThrust) + " R's would have failed it)");
    // (2.9.0, Rassul 10:5x CT "Trigger only") THE DELTA ARROW after a Tpoc / TLpoc = the universal trigger on that pivot; delta no longer needed (none
    // loaded here: the arrows still come, without a ratio); with rrGate off (the 1.99.4 rule) no delta = no arrow
    {   const swc::Engine G0 = load("es_bars.txt", "ES", 0.25, 180, true), O0 = load("es_bars.txt", "ES", 0.25, 180, false);
        swc::Engine G = swc::liveView(G0, nullptr), O = swc::liveView(O0, nullptr); const std::map<long long, double> none;
        // no Wave POC / LPoc in a logic-only run (they come from the chart): the pullbacks that got an R are marked Tpoc here (the same in both copies)
        int marked = 0; for (size_t k = 0; k < G.W.size(); ++k) { const bool t = G.W[k].rev >= 0; G.W[k].tpoc = t; G.W[k].tlpoc = false; if (t) ++marked;
            for (swc::Wave& w : O.W) if (w.e == G.W[k].e && w.dir == G.W[k].dir) { w.tpoc = t; w.tlpoc = false; } }
        for (swc::Wave& w : O.W) { bool t = false; for (const swc::Wave& g : G.W) if (g.e == w.e && g.dir == w.dir && g.tpoc) t = true; w.tpoc = t; w.tlpoc = false; }
        const std::vector<swc::DtMark> M = swc::deltaMarks(G, none, nullptr, (int)G.B.size()), MO = swc::deltaMarks(O, none, nullptr, (int)O.B.size());
        bool ok = true; for (const swc::DtMark& m : M) if (!swc::trigR(G, m.j, m.dir, m.i) || m.j < m.i || m.j - m.i > swc::DT_LOOK || m.x != 0 || swc::dtText(m) != "") ok = false;
        std::printf("ES delta arrows with no delta loaded (%d Tpoc pullbacks): %zu (trigger), %zu (the 1.99.4 rule)\n", marked, M.size(), MO.size());
        chk(!M.empty() && ok && MO.empty(), "delta arrow = the universal trigger on the Tpoc / TLpoc pivot, no delta needed (" + std::to_string(M.size()) + " arrows, no ratio without delta); the old rule needed delta (0)");
        std::map<long long, double> dl; for (const swc::Bar& b : G.B) dl[b.t] = 10; if (!M.empty()) dl[G.B[(size_t)M[0].j].t] = -30;   // a NEGATIVE delta on a bullish / bearish trigger candle: still the arrow, ratio 3.0x
        const std::vector<swc::DtMark> M2 = swc::deltaMarks(G, dl, nullptr, (int)G.B.size());
        bool same = M2.size() == M.size(); for (size_t k = 0; same && k < M.size(); ++k) same = M2[k].j == M[k].j && M2[k].i == M[k].i;
        chk(same && !M2.empty() && std::fabs(M2[0].x - 3.0) < 1e-9 && swc::dtText(M2[0]) == "3.0x", "with delta loaded: the same arrows (delta's sign does not matter), the ratio shown (" + (M2.empty() ? std::string() : swc::dtText(M2[0])) + ")"); }
    // made-up candles: ATR 3 already over ATR 8 on the candle before (RangeRLogic 1.3.0: no contraction needed - passes on expansion): ATR 3 already over ATR 8 on the candle before, which is smaller than the one before it
    {   std::vector<swc::Bar> Y; long long t = 1797465600; double p = 100;
        for (int i = 0; i < 30; ++i) { swc::Bar b; b.t = (t += 180); b.o = p; b.h = p + 2; b.l = p - 2; b.c = p + 0.5; b.v = 100; Y.push_back(b); p += 0.5; }
        swc::Engine A; A.setMarket("ES", 0.25, 180); for (const swc::Bar& b : Y) A.addBar(b);
        swc::Bar big = Y.back(); big.t += 180; big.o = p; big.h = p + 6; big.l = p - 6; big.c = p - 5; A.addBar(big); const int i0 = (int)A.B.size() - 1;      // expansion bar (ATR 3 crosses over ATR 8)
        swc::Bar sm = big; sm.t += 180; sm.o = p - 5; sm.h = p - 3; sm.l = p - 6.5; sm.c = p - 4; A.addBar(sm);                                              // contraction: smaller
        swc::Bar ex = sm; ex.t += 180; ex.o = p - 4; ex.h = p + 4; ex.l = p - 6.75; ex.c = p + 3.5; A.addBar(ex); const int i2 = (int)A.B.size() - 1;      // expansion after it
        struct Ac { const swc::Engine& E; int size() const { return (int)E.B.size(); } double v(int i) const { return rgr::ticksOf(E.B[(size_t)i].h, E.B[(size_t)i].l, E.tick); } double h(int i) const { return E.B[(size_t)i].h; } double l(int i) const { return E.B[(size_t)i].l; } double o(int i) const { return E.B[(size_t)i].o; } double c(int i) const { return E.B[(size_t)i].c; } bool dead(int) const { return false; } };
        const Ac a{ A }; const size_t k = (size_t)i2;
        chk(A.rr.A3[(size_t)i0] > A.rr.A8[(size_t)i0] && A.rr.A3[k - 1] >= A.rr.A8[k - 1] && a.v(i2 - 1) < a.v(i2 - 2) && rgr::rangeTest(A.rr, a, i2),
            "made-up candles (RangeRLogic 1.3.0, Rassul 18:42 \"no , i am saying that contraction is not required\"): ATR 3 already over ATR 8 on the candle before: contraction is not required (18:42), so the next bigger candle passes on expansion alone"); }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
