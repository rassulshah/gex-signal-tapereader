// t_bo231.cpp - Price Wave 2.3.2 (Rassul 2026-12-17 07:10-07:12 CT "you can have tpoc tlpoc for breakout waves , which means your can also have
// reversals", "go", "isn't this a breakout", "Yes, include it", "since it is more, we will leave it") on ES Dec 15 5:03 PM - Dec 17 7:06 AM
// (es3m_1217.txt, IRT store): the 12:27 AM BO after the 12:15 AM one-tick close and the close back under; a BO wave's Tpoc and its R; the
// 6:27 AM BO wave's pullbacks stay without a test (the bigger-wave stop on printed ratios).
#include "SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <string>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); if (c) ++np; else ++nf; }
static long long ct(int d, int h, int m) { return (long long)(1797465600LL + (long long)(d - 17) * 86400 + h * 3600 + m * 60); }   // 2026-12-17 00:00 local as epoch
int main() {
    chk(std::string(swc::VERSION) == "2.12.3", "SweepCobLogic 2.3.1");
    swc::Engine E; E.rrGate = false; E.setMarket("ES", 0.25, 180);
    { std::ifstream in("es3m_1217.txt"); std::string line; while (std::getline(in, line)) { if (line.empty() || line[0] == '#') continue; swc::Bar b; if (std::sscanf(line.c_str(), "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) E.addBar(b); } }
    chk(E.B.size() == 743, "ES Dec 15 5:03 PM - Dec 17 7:06 AM read (" + std::to_string(E.B.size()) + " candles)");
    auto bar = [&](const swc::Engine& X, long long t) { for (size_t i = 0; i < X.B.size(); ++i) if (X.B[i].t == t) return (int)i; return -1; };
    // ---- the BO after a close back under the swing high
    {   int n27 = 0, n15 = 0, nPiv = 0; double th = 0;
        for (const auto& g : swc::brkSignals(E)) { const long long t = E.B[(size_t)g.bar].t;
            if (g.dir > 0 && std::fabs(g.piv - 7077.75) < 1e-9) ++nPiv;
            if (t == ct(17, 0, 27) && g.dir > 0) { ++n27; th = g.th; } if (t == ct(17, 0, 15)) ++n15; }
        chk(n27 == 1 && th > 4, "12:27 AM: BO through the 11:42 PM swing high 7,077.75 (the 12:15 AM one-tick close was followed by closes back under it), Thrust " + std::to_string(th));
        chk(n15 == 0 && nPiv == 1, "12:15 AM (range not bigger) no BO; one BO for that swing high");
        // a close that stays through blocks a later one, as before: none at 12:36 AM (bigger range, still over 7,077.75)
        bool b36 = false; for (const auto& g : swc::brkSignals(E)) if (E.B[(size_t)g.bar].t == ct(17, 0, 36)) b36 = true;
        chk(!b36, "12:36 AM: no second BO on the same swing"); }
    // ---- a BO wave's Tpoc and its R: the 11:48 PM - 12:27 AM BO wave; its 12:33 AM pullback (low 7,075.75, pivot candle 7,079.50 - 7,075.75, 77%)
    // with a P at 7,078.00 (set here - the host takes it from the volume at price): Tpoc; the R = the first green candle from the pivot candle on with
    // its low under the pivot candle's high and a close over P = the pivot candle itself (12:33 AM closed green at 7,079.25)
    {   const int s = bar(E, ct(16, 23, 48)); chk(s >= 0, "the BO wave's origin candle (11:48 PM)");
        if (s >= 0) { E.poc[E.B[(size_t)s].t] = 7078.00;
            const swc::Engine T = swc::liveView(E, nullptr); int k = -1, j = -1;
            for (size_t q = 0; q < T.W.size(); ++q) { const swc::Wave& w = T.W[q]; if (w.s == s && w.dir > 0) k = (int)q; if (k >= 0 && (int)q > k && w.dir < 0 && w.e >= 0 && T.B[(size_t)w.e].t == ct(17, 0, 33)) { j = (int)q; break; } }
            chk(k >= 0 && T.W[(size_t)k].bko && !T.W[(size_t)k].rly && !T.W[(size_t)k].cob, "11:48 PM - 12:27 AM: a BO wave (not a Rly / Cob)");
            chk(j >= 0 && T.W[(size_t)j].tpoc && T.W[(size_t)j].bkoT == ct(17, 0, 27), "12:33 AM pullback: Tpoc of the BO wave (its test remembers the 12:27 AM BO candle)");
            chk(j >= 0 && T.W[(size_t)j].rev >= 0 && T.B[(size_t)T.W[(size_t)j].rev].t == ct(17, 0, 33), "its R: the pivot candle itself, 12:33 AM (green, low 7,075.75 under its own high, close 7,079.25 over P)");
            E.poc.clear();
            const swc::Engine U = swc::liveView(E, nullptr); bool any = false; for (const auto& w : U.W) if (w.tpoc) any = true;
            chk(!any, "no P from the host yet: no Tpoc"); } }
    // ---- the 6:09 - 6:27 AM BO wave (P 7,120.00 on his chart): its 6:39 AM pullback prints a bigger distance ratio than the BO wave, so the look
    // stops there (Rassul 07:31 "since it is more, we will leave it") - no Tpoc in the view; the Tpoc rule alone would have passed it
    {   const int s = bar(E, ct(17, 6, 9)); chk(s >= 0, "the 6:09 AM origin");
        if (s >= 0) { E.poc[E.B[(size_t)s].t] = 7120.00;
            swc::Engine T = swc::liveView(E, nullptr); int k = -1, j = -1;
            for (size_t q = 0; q < T.W.size(); ++q) { const swc::Wave& w = T.W[q]; if (w.s == s && w.dir > 0) k = (int)q; if (k >= 0 && (int)q > k && w.dir < 0 && w.e >= 0 && T.B[(size_t)w.e].t == ct(17, 6, 39)) { j = (int)q; break; } }
            chk(k >= 0 && j >= 0 && T.W[(size_t)k].bko && !T.W[(size_t)j].tpoc && !T.W[(size_t)j].tst && !T.W[(size_t)j].toi, "6:39 AM pullback (-1.0 vs the BO wave's 0.8): no test - the bigger-wave stop stays");
            if (k >= 0 && j >= 0) { swc::markTpoc(T); chk(T.W[(size_t)j].tpoc, "the Tpoc rule itself passes it on the BO wave (reaches P 7,120.00, 88%)"); } } }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
