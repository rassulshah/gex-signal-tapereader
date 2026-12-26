// t_ses2220.cpp - Price Wave 2.22.0 / Wave Volume 3.8.0 (Rassul 2026-12-25 20:35 CT "can we use ratios that are based on waves from the same session", 20:42 "ok") + (20:42 "go back to CBO not
// requiring the daily rotation and it would be displayed instead of BO").
// g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. -I../tests_liqprofile/mock t_ses2220.cpp -o x && ./x <folder with b_ES.csv b_NQ.csv b_GC.csv b_CL.csv: "t,o,h,l,c,v", t = bar END, local seconds>
#include "../SweepCobLogic.h"
#include "../CobBoxLogic.h"
#include <cstdio>
#include <map>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static std::vector<swc::Bar> load(const std::string& p, size_t last, double tk) { auto R = [tk](double x) { return (double)std::llround(x / tk) * tk; };   // on the tick: Wave Volume compares ticks
    std::vector<swc::Bar> X; std::FILE* f = std::fopen(p.c_str(), "r"); if (!f) return X; double t, o, h, l, c, v;
    while (std::fscanf(f, "%lf,%lf,%lf,%lf,%lf,%lf", &t, &o, &h, &l, &c, &v) == 6) { swc::Bar b; b.t = (long long)t; b.o = R(o); b.h = R(h); b.l = R(l); b.c = R(c); b.v = v; X.push_back(b); } std::fclose(f);
    if (X.size() > last) X.erase(X.begin(), X.end() - (long)last); return X; }
// the session by the clock alone, written again here: the market's own day hours (Central), Asia from 5 PM, London from 2 AM
static int clockPart(long long tEnd, int open, int close) { const int m = (int)(((tEnd - 180) % 86400) / 60); return m >= 17 * 60 || m < 120 ? 0 : m < open ? 1 : m + 3 <= close ? 2 : 3; }
int main(int c, char** v) { if (c < 2) { std::printf("needs the bar folder\n"); return 2; }
    struct M { const char* m; double tick; int open, close; } MK[4] = { { "ES", 0.25, 510, 900 }, { "NQ", 0.25, 510, 900 }, { "GC", 0.1, 440, 750 }, { "CL", 0.01, 480, 810 } };
    for (const M& k : MK) { const std::string nm = k.m; const std::vector<swc::Bar> X = load(std::string(v[1]) + "/b_" + nm + ".csv", 6000, k.tick); chk(X.size() == 6000, nm + ": bars"); if (X.empty()) continue;
        swc::Engine E; E.setMarket(k.m, k.tick, 180); for (const swc::Bar& b : X) E.addBar(b); const swc::Engine T = swc::liveView(E, nullptr); const std::vector<double> vr = swc::volRatios(T);
        // 1. both ratios of every wave, worked out again from the bars and the clock
        int n = 0, bad = 0, none = 0, wrongP = 0, diff = 0; const size_t W = T.W.size(); std::vector<double> sz(W), vo(W); std::vector<int> pt(W);
        for (size_t i = 0; i < W; ++i) { const auto& w = T.W[i]; const swc::Bar &a = T.B[(size_t)w.s], &b = T.B[(size_t)w.e]; sz[i] = w.dir > 0 ? b.h - a.l : a.h - b.l; vo[i] = 0; const int to = w.live && i + 1 == W ? (int)T.B.size() - 1 : w.e; for (int q = w.s + 1; q <= to; ++q) vo[i] += T.B[(size_t)q].v; pt[i] = clockPart(b.t, k.open, k.close); if (pt[i] == 3 && clockPart(a.t, k.open, k.close) == 2) pt[i] = 2; /* started in the day session = a day wave */ if (pt[i] != T.partW(w)) ++wrongP; }
        for (size_t i = 0; i < W; ++i) { double s = 0, u = 0; int m = 0; for (size_t j = i; j-- > 0 && m < (pt[i] == 3 ? 10 : 20);) if (T.W[j].dir == T.W[i].dir && pt[j] == pt[i]) { s += sz[j]; u += vo[j]; ++m; }
            const double r = m >= 5 ? sz[i] / (s / m) : 0, q = m >= 5 && u > 0 ? vo[i] / (u / m) : 0; ++n; if (m < 5) ++none; if (std::fabs(r - T.W[i].dr) > 1e-6 || std::fabs(q - vr[i]) > 1e-6) ++bad;
            double sa = 0; int ma = 0; for (size_t j = i; j-- > 0 && ma < 20;) if (T.W[j].dir == T.W[i].dir) { sa += sz[j]; ++ma; } if (ma >= 5 && std::fabs(sz[i] / (sa / ma) - T.W[i].dr) > 0.05) ++diff; }
        chk(n > 700 && bad == 0 && wrongP == 0, nm + ": " + std::to_string(n) + " waves, both ratios = the last 20 same-way waves of their session (" + std::to_string(bad) + " wrong, " + std::to_string(wrongP) + " sessions wrong)");
        chk(none <= 40 && diff > n / 2, nm + ": only the first waves have none (" + std::to_string(none) + "); " + std::to_string(diff) + " differ from the old average");
        // 2. Wave Volume's own engine gives the same volume ratios (from the 250th wave: its very first wave counts one candle more)
        for (const std::string& root : { nm, "Q" + nm }) {   // his charts' roots are QGC / QCL / QHG (review)
            zzd::Engine Z; Z.reset(); Z.revBars = zzd::COMBO_REV_BARS; Z.segFill = true; Z.base20 = true; Z.setMarket(root, 180); for (const swc::Bar& b : X) { zzd::Bar z; z.t = b.t; z.h = (long long)std::llround(b.h / k.tick); z.l = (long long)std::llround(b.l / k.tick); z.vol = (long long)b.v; Z.addBar(z); }
            std::map<long long, double> A; for (const auto& w : Z.W) if (w.e >= 0 && w.hasV && w.medV > 0) A[Z.B[(size_t)w.e].t * 2 + (w.dir > 0)] = (double)w.vol / w.medV; int both = 0, off = 0;
            for (size_t i = 250; i < W; ++i) if (!T.W[i].live && vr[i] > 0) { const auto it = A.find(T.B[(size_t)T.W[i].e].t * 2 + (T.W[i].dir > 0)); if (it == A.end()) continue; ++both; if (std::fabs(it->second - vr[i]) > 0.01 * vr[i] + 1e-6) ++off; }
            chk(both > 500 && off == 0, root + ": Wave Volume prints the same ratio on " + std::to_string(both) + " waves (" + std::to_string(off) + " off)"); }
        // 3. nothing decided changes later: the engine bar by bar = the engine at the end; the live wave = that wave once it is complete
        {   swc::Engine R; R.setMarket(k.m, k.tick, 180); std::map<long long, double> seen; int ch = 0, lv = 0, lbad = 0;
            for (size_t i = 0; i < X.size(); ++i) { if (i > 4000 && i + 1 < X.size()) { const swc::Live L = swc::liveWave(R, &X[i]); swc::Engine R2 = R; R2.addBar(X[i]); const swc::Live L2 = swc::liveWave(R2, nullptr); if (L.ok && L2.ok && L.dir == L2.dir && L.e == L2.e && R2.W.size() == R.W.size()) { ++lv; if (std::fabs(L.dr - L2.dr) > 1e-9) ++lbad; } if (i % 7) { R = R2; } else R.addBar(X[i]); } else R.addBar(X[i]);
                for (size_t q = R.W.size() > 3 ? R.W.size() - 3 : 0; q < R.W.size(); ++q) { const long long key = R.B[(size_t)R.W[q].e].t * 2 + (R.W[q].dir > 0); const auto it = seen.find(key); if (it == seen.end()) seen[key] = R.W[q].dr; else if (std::fabs(it->second - R.W[q].dr) > 1e-12) ++ch; } }
            chk(ch == 0 && lv > 500 && lbad == 0, nm + ": a finished wave's ratio never changes; the forming candle's ratio = the closed one's (" + std::to_string(lv) + " checked, " + std::to_string(lbad) + " off)"); }
        // 3a. the waves in progress too: Wave Volume's live view = Price Wave's, on every candle of the last 3 days (session and volume ratio of the last 3 waves)
        {   swc::Engine R; R.setMarket(k.m, k.tick, 180); zzd::Engine Z; Z.reset(); Z.revBars = zzd::COMBO_REV_BARS; Z.segFill = true; Z.base20 = true; Z.setMarket("Q" + nm, 180); int n3 = 0, off = 0;
            for (size_t i = 0; i < X.size(); ++i) { zzd::Bar z; z.t = X[i].t; z.h = (long long)std::llround(X[i].h / k.tick); z.l = (long long)std::llround(X[i].l / k.tick); z.vol = (long long)X[i].v;
                if (i + 1400 >= X.size()) { const swc::Engine V = swc::liveView(R, &X[i]); const std::vector<double> q = swc::volRatios(V); const std::vector<zzd::Wave> P = Z.view(&z);
                    for (size_t a = 1; a <= 3 && a <= V.W.size() && a <= P.size(); ++a) { const auto& w = V.W[V.W.size() - a]; const auto& p = P[P.size() - a]; if (w.dir != p.dir) break; ++n3; const double r = p.hasV && p.medV > 0 ? (double)p.vol / p.medV : 0; if (p.part != V.partW(w) || std::fabs(r - q[V.W.size() - a]) > 0.01 * r + 1e-6) ++off; } }
                R.addBar(X[i]); Z.addBar(z); }
            chk(n3 > 3500 && off == 0, nm + ": the waves in progress agree in both indicators (" + std::to_string(n3) + ", " + std::to_string(off) + " off)"); }
        // 3b. a restart loads fewer old candles (the newest 5,000 of 6,000): the finished waves of the last 5 sessions keep their ratios
        {   swc::Engine R; R.setMarket(k.m, k.tick, 180); for (size_t i = 1000; i < X.size(); ++i) R.addBar(X[i]); std::map<long long, double> A; for (const auto& w : R.W) A[R.B[(size_t)w.e].t * 2 + (w.dir > 0)] = w.dr; int nw = 0, ch = 0; const long long from = X.back().t - 6 * 86400;
            for (const auto& w : E.W) if (E.B[(size_t)w.e].t > from) { const auto it = A.find(E.B[(size_t)w.e].t * 2 + (w.dir > 0)); ++nw; if (it == A.end() || std::fabs(it->second - w.dr) > 1e-9) ++ch; }
            chk(nw > 200 && ch == 0, nm + ": after a restart the last 6 days' waves keep their ratio (" + std::to_string(nw) + ", " + std::to_string(ch) + " changed)"); }
        // 3c. the pullback limit: a pullback in the Rly's own session by its printed ratio, one in another session against the Rly's session
        {   int same = 0, other = 0, badS = 0, badO = 0; for (size_t i = 60; i < W; ++i) if (T.W[i - 1].dir != T.W[i].dir && T.W[i - 1].dr > 0) { const auto& r = T.W[i - 1]; const auto& p = T.W[i]; const double d = swc::sameBaseD(T, i, r), q = swc::sameBaseV(T, i, r, vr[i]);
                if (pt[i] == pt[i - 1]) { ++same; if (d != p.dr || q != vr[i]) ++badS; continue; } double s = 0, u = 0; int m = 0; for (size_t j = i; j-- > 0 && m < (pt[i - 1] == 3 ? 10 : 20);) if (T.W[j].dir == p.dir && pt[j] == pt[i - 1]) { s += sz[j]; for (int z = T.W[j].s + 1; z <= T.W[j].e; ++z) u += T.B[(size_t)z].v; ++m; }
                double pv = 0; for (int z = p.s + 1; z <= (p.live && i + 1 == W ? (int)T.B.size() - 1 : p.e); ++z) pv += T.B[(size_t)z].v; if (m < 5) continue; ++other; if (std::fabs(d - sz[i] / (s / m)) > 1e-6 || std::fabs(q - pv / (u / m)) > 1e-6) ++badO; }
            chk(same > 500 && other > 20 && badS == 0 && badO == 0, nm + ": the pullback limit compares like with like (" + std::to_string(same) + " in the same session, " + std::to_string(other) + " in another, " + std::to_string(badS + badO) + " wrong)"); }
        // 4. 30-minute candles and up: no sessions, the last 20 waves as before
        for (int per : { 1800, 14400 }) { std::vector<swc::Bar> H; for (const swc::Bar& b : X) { const long long e = ((b.t - 1) / per + 1) * per; if (H.empty() || H.back().t != e) { swc::Bar x = b; x.t = e; H.push_back(x); } else { H.back().h = std::max(H.back().h, b.h); H.back().l = std::min(H.back().l, b.l); H.back().c = b.c; H.back().v += b.v; } }
            swc::Engine G; G.setMarket(k.m, k.tick, per); swc::Engine O = G; O.sesAvg = false; for (const swc::Bar& b : H) { G.addBar(b); O.addBar(b); } bool eq = G.W.size() == O.W.size() && G.W.size() > (per == 1800 ? 60u : 8u); for (size_t i = 0; i < G.W.size() && eq; ++i) eq = G.W[i].dr == O.W[i].dr; chk(eq, nm + ": " + std::to_string(per / 60) + "-minute candles keep the last 20 waves (" + std::to_string(G.W.size()) + ")"); }
        // 5. the first breakout after a sweep = CBO / CBD whatever the daily chip says
        {   std::vector<swc::BrkSig> A = swc::brkSignals(E, &T); int cb = 0, against = 0, noLv = 0, dup = 0; std::map<int, int> turn; for (const auto& g : A) { if (!g.cbo) { if (g.org >= 0 || !g.swept.empty()) ++noLv; continue; } ++cb; if (g.org < 0 || g.swept.empty()) ++noLv; if (turn[g.org * 2 + (g.dir > 0)]++) ++dup; if (!swc::dailyOk(E, g.bar, g.dir)) ++against; }
            chk(A.size() > 200 && cb > 15 && against > 5 && noLv == 0 && dup == 0, nm + ": " + std::to_string(cb) + " CBO / CBD of " + std::to_string(A.size()) + " breakouts, " + std::to_string(against) + " against or without the daily, each with its level, one per turn"); } }
    // 6. the Signal row: a CBO needs no daily; a Cob and a Rly do
    for (int d = -1; d <= 1; ++d) for (const char k : { 'B', 'C', 'R' }) { cbx::Line L; L.mkt = "ES"; L.now = 1798104600; L.sess = cbx::sessionStart("ES", L.now); L.hasRs = true; L.rs = 0.2; L.sig.k = k; L.sig.dir = 1; L.sig.t = L.now - 600; L.sig.lv = "ONL"; L.al.ok = true; L.al.d = d; L.al.h3 = 1; L.al.m3 = 1;
        const cbx::RsChip x = cbx::rsChip("ES", &L, L.now); const bool want = k == 'B' || d == 1; chk((x.sig.k == k) == want, std::string("the Signal row: ") + k + " with the daily " + std::to_string(d) + (want ? " shows" : " does not show")); }
    { cbx::Line L; L.mkt = "ES"; L.now = 1798104600; L.sess = cbx::sessionStart("ES", L.now); L.hasRs = true; L.sig.k = 'B'; L.sig.dir = -1; L.sig.t = L.now - 600; const cbx::RsChip x = cbx::rsChip("ES", &L, L.now); chk(x.sig.k == 'B' && x.sigTop() == "CBD", "no daily chip yet: a CBD still shows"); }
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
