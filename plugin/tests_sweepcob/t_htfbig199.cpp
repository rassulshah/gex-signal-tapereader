// t_htfbig199.cpp - Price Wave 1.99.0 (Rassul 2026-12-14 21:13-21:22 CT "I also want a block profile on any wave that is above 3 atr", "i wanted it
// to draw this one also", "ok do it"): on the 3-hour chart a block profile + P on every ZigZag wave over 3x the 10-candle ATR, not only Rlys / Cobs.
// ES 3-hour candles Dec 1-14 (es3h_1214_bars.txt, your chart's ChartView export, bar END times) + the 3-minute candles for the volume at price.
// Build: g++ -std=c++17 -O1 -g -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -I.. -I<plugin> t_htfbig199.cpp
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <map>
#include <array>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static swc::Engine load(bool htf, int spb) { swc::Engine E; E.htfMode = htf; E.setMarket("ES", 0.25, spb); std::ifstream in("es3h_1214_bars.txt"); long long t; double o, h, l, c, v;
    while (in >> t >> o >> h >> l >> c >> v) { swc::Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; E.addBar(b); } return E; }
static double px(const swc::Engine& T, int i, bool hi) { return hi ? T.B[(size_t)i].h : T.B[(size_t)i].l; }
int main() {
    const swc::Engine E = load(true, 10800); chk(E.B.size() == 80 && E.htf(), "80 ES 3-hour candles, the 3-hour rules");
    const swc::Engine T = swc::liveView(E, nullptr);
    const std::vector<int> K = swc::blockWaves(T);
    // the waves by their origin / extreme prices
    auto find = [&](double org, double ext) { for (size_t k = 0; k < T.W.size(); ++k) { const swc::Wave& w = T.W[k]; if (w.s < 0 || w.e < 0) continue;
        if (px(T, w.s, w.dir < 0) == org && px(T, w.e, w.dir > 0) == ext) return (int)k; } return -1; };
    auto in = [&](int k) { for (int x : K) if (x == k) return true; return false; };
    const int up = find(6990.50, 7197.75), dn = find(7197.75, 7038.75), rly1 = find(7368.00, 6990.50), rly2 = find(7432.25, 7209.50);
    const int s1 = find(7209.50, 7277.50), s2 = find(7277.50, 7212.00), s3 = find(7212.00, 7368.00);
    chk(up >= 0 && dn >= 0 && rly1 >= 0 && rly2 >= 0 && s1 >= 0 && s2 >= 0 && s3 >= 0, "the waves found (" + std::to_string(up) + " " + std::to_string(dn) + " " + std::to_string(rly1) + ")");
    chk(T.W[(size_t)rly1].rly && T.W[(size_t)rly2].rly && in(rly1) && in(rly2), "the two down Rlys keep their profiles");
    chk(!T.W[(size_t)up].rly && !T.W[(size_t)up].cob && swc::bigWave(T, (size_t)up) && in(up), "6990.50 -> 7197.75 (3.3x ATR, not a Rly): a profile now");
    chk(!T.W[(size_t)dn].rly && T.W[(size_t)dn].live && swc::bigWave(T, (size_t)dn) && in(dn), "7197.75 -> 7038.75 (3.5x ATR, still forming): a profile now");
    chk(!in(s1) && !in(s2) && !in(s3) && !swc::bigWave(T, (size_t)s1) && !swc::bigWave(T, (size_t)s3), "the Dec 7-9 waves (2.1-2.3x ATR): no profile");
    chk(!in((int)T.W.size() - 1), "the newest small wave (7038.75 -> 7096, 1.3x): no profile");
    chk((int)K.size() <= swc::WB_MAXW, "at most the newest 12");
    { bool sorted = true; for (size_t i = 1; i < K.size(); ++i) if (K[i] <= K[i - 1]) sorted = false; chk(sorted, "oldest first"); }
    // every block wave is a Rly / Cob or over 3 ATR, by the same 10-candle ATR as the Rly rule
    { bool ok = true; for (int k : K) { const swc::Wave& w = T.W[(size_t)k]; if (w.rly || w.cob) continue;
          const int c = std::min(w.conf >= 0 ? w.conf : (int)T.B.size() - 1, (int)T.B.size() - 1); double tr = 0; for (int i = c - 9; i <= c; ++i) { const swc::Bar& b = T.B[(size_t)i]; const double pc = T.B[(size_t)i - 1].c; tr += std::max(b.h, pc) - std::min(b.l, pc); } tr /= 10;
          const double sz = w.dir > 0 ? T.B[(size_t)w.e].h - T.B[(size_t)w.s].l : T.B[(size_t)w.s].h - T.B[(size_t)w.e].l; if (!(sz > 3 * tr)) ok = false; }
      chk(ok, "every non-Rly profile wave is over 3x the 10-candle ATR"); }
    // the 3-minute chart and the normal Price Wave on a 3-hour chart: unchanged (Rlys / Cobs only)
    { const swc::Engine N = swc::liveView(load(false, 10800), nullptr); bool ok = true; for (int k : swc::blockWaves(N)) if (!(N.W[(size_t)k].rly || N.W[(size_t)k].cob)) ok = false;
      for (size_t k = 0; k < N.W.size(); ++k) if (swc::bigWave(N, k)) ok = false; chk(ok, "the normal Price Wave (not HTF): Rlys / Cobs only, bigWave never"); }
    { const swc::Engine M = swc::liveView(load(true, 180), nullptr); bool ok = !M.htf(); for (size_t k = 0; k < M.W.size(); ++k) if (swc::bigWave(M, k)) ok = false; chk(ok, "a 3-minute chart: bigWave never"); }
    // no new tests / R from the new waves: their flags stay off
    // badges unchanged from 1.98.0 (checked wave by wave against the 1.98.0 engine: only the profile list differs): the up wave keeps its Tbo + R
    // as a pullback of the down Rly; the waves after it get NO test from the new profiles (the tests stay tied to Rlys / Cobs)
    chk(T.W[(size_t)up].bkt && T.W[(size_t)up].rev == 75 && !T.W[(size_t)up].tst && !T.W[(size_t)up].tpoc, "the up wave keeps its 1.98.0 Tbo + R (a pullback of the down Rly)");
    { bool none = true; for (size_t k = (size_t)up + 1; k < T.W.size(); ++k) { const swc::Wave& w = T.W[k]; if (w.tst || w.bkt || w.toi || w.tpoc || w.tlpoc || w.pb || w.rev >= 0 || w.tgp >= 0) none = false; }
      chk(none, "no test / R / Pb from the new profiles (waves after the up wave)"); }
    // the profile itself: boxes + P from the 3-minute volume
    {   std::vector<std::array<double, 4> > M; std::ifstream in3("es3m_1214.txt"); double mt, mh, ml, mv; while (in3 >> mt >> mh >> ml >> mv) M.push_back({ mt, mh, ml, mv });
        const swc::Wave& w = T.W[(size_t)up]; swc::WavePoc P; P.ts = T.B[(size_t)w.s].t; P.te = T.B[(size_t)w.e].t; P.s = w.s; P.e = w.e; P.dir = w.dir; P.org = 6990.50; P.ext = 7197.75;
        std::map<long long, double> acc; for (const auto& m : M) { if (m[0] < P.ts - 10800 || m[0] >= P.te || !(m[3] > 0)) continue; const long long a = std::llround(m[2] / 0.25), b = std::llround(m[1] / 0.25); for (long long q = a; q <= b; ++q) acc[q] += m[3] / (double)(b - a + 1); }
        for (const auto& q : acc) P.rows.push_back({ q.first * 0.25, q.second });
        const bool ok = swc::wavePocPick(P, 0.25); const std::vector<swc::WaveBox> B = swc::waveBoxes(P); int hl = 0; for (const auto& b : B) if (b.kind) ++hl;
        chk(ok && B.size() == 12 && hl >= 2 && P.pocPx >= 6990.50 && P.pocPx <= 7094.125, "the up wave's 12 boxes, highlighted ones, P in its lower half (" + std::to_string(P.pocPx) + ")");
        swc::View vw; vw.l = 0; vw.t = 0; vw.r = 1240; vw.b = 760; vw.first = 0; vw.last = 79; vw.bw = 12; vw.htf = true; vw.X = [](int j) { return 16.0 + j * 12; }; vw.Y = [](double p) { return 10 + (7600 - p) * 0.9; };
        vw.textW = [](const std::string& s) { return (int)s.size() * 7; }; vw.lastX = 16 + 79 * 12 + 7;
        const std::vector<swc::Prim> L = swc::wavePocLayout(P, vw, 0.25); int pl = 0; std::string pt; for (const auto& q : L) if (q.s.find("% POC ") != std::string::npos) { ++pl; pt = q.s; }
        chk(!L.empty() && pl == 1 && pt.find("\xB7") == std::string::npos, "drawn: boxes + one compact POC label (" + pt + ")");
        chk(pt == swc::wpPocText(P, 0.25) && pt.find("% POC ") > 0 && pt.find("% POC ") <= 3, "(2.13.8) 3-hour label = \"<NN>% POC <price>\", no lots (" + pt + ")"); }
    // bad input
    { swc::Engine Z; Z.htfMode = true; Z.setMarket("ES", 0.25, 10800); chk(!swc::bigWave(Z, 0) && swc::blockWaves(Z).empty(), "no candles: nothing"); }
    chk(!swc::bigWave(T, T.W.size() + 5), "out of range: false");
    { swc::Engine Bd = E; for (size_t i = 0; i < Bd.B.size(); ++i) Bd.B[i].h = std::nan(""); const swc::Engine Tb = swc::liveView(Bd, nullptr); bool any = false; for (size_t k = 0; k < Tb.W.size(); ++k) if (swc::bigWave(Tb, k)) any = true; chk(!any, "NaN highs: never big"); }
    // ---- the size test itself, on made-up 3-hour candles (flat candles, true range 1.00 each unless said) ----
    {   auto mk = [](int n) { swc::Engine Z; Z.htfMode = true; Z.setMarket("ES", 0.25, 10800);
            for (int i = 0; i < n; ++i) { swc::Bar b; b.t = 1000000000LL + i * 10800LL; b.o = 100; b.h = 100.5; b.l = 99.5; b.c = 100; b.v = 1000; Z.B.push_back(b); } return Z; };
        auto wave = [](swc::Engine& Z, int s, int e, int conf, double top) { swc::Wave w; w.s = s; w.e = e; w.conf = conf; w.dir = 1; Z.B[(size_t)e].h = top; Z.W.push_back(w); return (size_t)Z.W.size() - 1; };
        { swc::Engine Z = mk(60); const size_t a1 = wave(Z, 10, 14, 30, 99.5 + 2.95), a2 = wave(Z, 15, 18, 34, 99.5 + 3.05), a3 = wave(Z, 20, 22, 40, 99.5 + 3.0);
          chk(!swc::bigWave(Z, a1) && swc::bigWave(Z, a2) && !swc::bigWave(Z, a3), "2.95x no, 3.05x yes, exactly 3.0x no (over 3, as the Rly)"); }
        { swc::Engine Z = mk(60); Z.B[25].l = 103.5; Z.B[25].h = 104.5; Z.B[25].o = Z.B[25].c = 104;   // a gap candle: high - low 1, true range 4.5 (and 4.5 on the candle after)
          const size_t g = wave(Z, 10, 14, 30, 99.5 + 4.0); chk(!swc::bigWave(Z, g), "true range, not high - low: a gap candle in the 10 raises the ATR to 1.7 (4.0 < 5.1)"); }
        { swc::Engine Z = mk(60); Z.B[33].h = 110; Z.B[33].l = 100;   // a big candle between the pivot (31) and the confirming candle (34)
          const size_t c = wave(Z, 28, 31, 34, 99.5 + 4.5); chk(!swc::bigWave(Z, c), "the ATR at the confirming candle, not at the pivot (4.5 < 3 x 1.95)"); }
        { swc::Engine Z = mk(60); const size_t c = wave(Z, 2, 5, 9, 105); chk(!swc::bigWave(Z, c), "under 10 candles before the confirming one: never big"); }
        { swc::Engine Z = mk(60); Z.htfMode = false; const size_t c = wave(Z, 15, 18, 34, 120); chk(!swc::bigWave(Z, c), "not the 3-hour rules: never big"); }
        // the 12 profile slots: a Rly / Cob is never pushed out by a big wave
        {   swc::Engine Z = mk(80); std::vector<size_t> R;
            for (int i = 0; i < 13; ++i) { const size_t k = wave(Z, 4 + i * 5, 6 + i * 5, 7 + i * 5, 100.5); Z.W[k].rly = true; R.push_back(k); }
            const size_t b1 = wave(Z, 70, 72, 79, 110); chk(swc::bigWave(Z, b1), "(the newest wave is big)");
            const std::vector<int> K2 = swc::blockWaves(Z); bool hasBig = false; for (int k : K2) if ((size_t)k == b1) hasBig = true;
            chk(K2.size() == 12 && !hasBig && K2.front() == (int)R[1] && K2.back() == (int)R[12], "13 Rlys + 1 big wave: the 12 newest Rlys keep the slots"); }
        {   swc::Engine Z = mk(80); std::vector<size_t> R, G;
            for (int i = 0; i < 10; ++i) { const size_t k = wave(Z, 2 + i * 4, 3 + i * 4, 4 + i * 4, 100.5); Z.W[k].rly = true; R.push_back(k); }
            for (int i = 0; i < 4; ++i) G.push_back(wave(Z, 44 + i * 8, 46 + i * 8, 47 + i * 8, 112));
            int nb = 0, nr = 0; bool newest2 = true; const std::vector<int> K2 = swc::blockWaves(Z);
            for (int k : K2) { if (Z.W[(size_t)k].rly) ++nr; else { ++nb; if ((size_t)k != G[2] && (size_t)k != G[3]) newest2 = false; } }
            chk(K2.size() == 12 && nr == 10 && nb == 2 && newest2, "10 Rlys + 4 big waves: the 10 Rlys + the 2 newest big waves"); }
    }
    // every 3-hour Rly passes the same size test
    { bool ok = true; for (size_t k = 0; k < T.W.size(); ++k) if (T.W[k].rly && !swc::bigWave(T, k)) ok = false; chk(ok, "every 3-hour Rly is also over 3 ATR"); }
    // ---- the drawing: no column over another column or a ZigZag badge, no P label over a column / badge, a P line stops at the next column ----
    {   std::vector<std::array<double, 4> > M; std::ifstream in3("es3m_1214.txt"); double mt, mh, ml, mv; while (in3 >> mt >> mh >> ml >> mv) M.push_back({ mt, mh, ml, mv });
        std::map<long long, swc::WavePoc> all;
        for (int k : K) { const swc::Wave& w = T.W[(size_t)k]; swc::WavePoc P; P.ts = T.B[(size_t)w.s].t; P.te = T.B[(size_t)w.e].t; P.s = w.s; P.e = w.e; P.dir = w.dir;
            P.org = w.dir > 0 ? T.B[(size_t)w.s].l : T.B[(size_t)w.s].h; P.ext = w.dir > 0 ? T.B[(size_t)w.e].h : T.B[(size_t)w.e].l;
            std::map<long long, double> acc; for (const auto& m : M) { if (m[0] < P.ts - 10800 || m[0] >= P.te || !(m[3] > 0)) continue; const long long a = std::llround(m[2] / 0.25), b = std::llround(m[1] / 0.25); for (long long q = a; q <= b; ++q) acc[q] += m[3] / (double)(b - a + 1); }
            for (const auto& q : acc) P.rows.push_back({ q.first * 0.25, q.second });
            swc::wavePocPick(P, 0.25); P.endBar = swc::wavePocEnd(T, P, &P.endWhy); all[P.ts] = P; }
        for (const int bw : { 20, 12, 8 }) {
            swc::View vw; vw.l = 0; vw.t = 0; vw.r = 16 + 80 * bw + 120; vw.b = 760; vw.first = 0; vw.last = 79; vw.bw = bw; vw.htf = true;
            vw.X = [bw](int j) { return 16.0 + j * bw; }; vw.Y = [](double p) { return 10 + (7460 - p) * 1.45; }; vw.textW = [](const std::string& s) { return (int)s.size() * 7; }; vw.lastX = 16 + 79 * bw + 7;
            const std::vector<swc::Prim> Z = swc::zigLayout(E, vw, nullptr, &T); const std::vector<swc::Prim> L = swc::wavePocLayoutAll(all, vw, 0.25, Z);
            std::map<int, swc::Prim> col;   // the columns as drawn, by their left edge
            for (const auto& q : L) { const bool pl = q.k == 1 && q.col == 0x0022D3EE; const bool line = q.k == 2 && !q.thin; if (pl || line) continue;
                auto it = col.find(q.x0); if (it == col.end()) { swc::Prim c = q; c.y0 = std::min(q.y0, q.y1); c.y1 = std::max(q.y0, q.y1); col[q.x0] = c; }
                else { swc::Prim& c = it->second; c.x1 = std::max(c.x1, q.x1); c.y0 = std::min({ c.y0, q.y0, q.y1 }); c.y1 = std::max({ c.y1, q.y0, q.y1 }); } }
            // (vertical edges at a column's right side start at x1 = their x0: merge them into the column whose left edge is nearest on the left)
            std::vector<swc::Prim> C; for (const auto& c : col) { bool inside = false; for (const auto& d : col) if (d.first < c.first && c.first <= d.second.x1 && c.second.x1 == c.first) inside = true; if (!inside) C.push_back(c.second); }
            int colHit = 0, lblHit = 0, lineHit = 0, badgeHit = 0;
            for (size_t i = 0; i < C.size(); ++i) for (size_t j = i + 1; j < C.size(); ++j) if (swc::primHit(C[i], C[j])) ++colHit;
            for (const auto& q : L) if (q.k == 1 && q.col == 0x0022D3EE) { for (const auto& c : C) if (swc::primHit(q, c)) ++lblHit; for (const auto& z : Z) if (z.k != 2 && swc::primHit(q, z)) ++lblHit; }
            for (const auto& q : L) if (q.k == 2 && !q.thin && q.y0 == q.y1) for (const auto& c : C) if (q.x0 < c.x1 && c.x0 < q.x1 && q.y0 > c.y0 && q.y0 < c.y1) ++lineHit;
            for (const auto& c : C) for (const auto& z : Z) if (z.k != 2 && z.x0 > c.x0 + 4 && swc::primHit(c, z)) ++badgeHit;
            chk(C.size() == all.size(), std::to_string(bw) + " px: " + std::to_string(C.size()) + " columns drawn of " + std::to_string(all.size()));
            chk(colHit == 0 && lineHit == 0 && badgeHit == 0, std::to_string(bw) + " px: no column over another, no P line through a column, no column over a badge (" + std::to_string(colHit) + "/" + std::to_string(lineHit) + "/" + std::to_string(badgeHit) + ")");
            if (bw >= 12) chk(lblHit == 0, std::to_string(bw) + " px: no P label over a column or a badge (" + std::to_string(lblHit) + ")");
            else std::printf("   (8 px: %d P label overlaps left - no clear place)\n", lblHit);
        }
        // other charts: exactly the old drawing (each profile on its own, by origin time)
        {   swc::View vw; vw.l = 0; vw.t = 0; vw.r = 1400; vw.b = 760; vw.first = 0; vw.last = 79; vw.bw = 12; vw.htf = false;
            vw.X = [](int j) { return 16.0 + j * 12; }; vw.Y = [](double p) { return 10 + (7460 - p) * 1.45; }; vw.textW = [](const std::string& s) { return (int)s.size() * 7; }; vw.lastX = 16 + 79 * 12 + 7;
            std::vector<swc::Prim> old; for (const auto& q : all) { const std::vector<swc::Prim> Q = swc::wavePocLayout(q.second, vw, 0.25); old.insert(old.end(), Q.begin(), Q.end()); }
            const std::vector<swc::Prim> nw = swc::wavePocLayoutAll(all, vw, 0.25, swc::zigLayout(E, vw, nullptr, &T)); bool same = old.size() == nw.size();
            for (size_t i = 0; same && i < old.size(); ++i) { const swc::Prim& a = old[i]; const swc::Prim& b = nw[i]; same = a.k == b.k && a.x0 == b.x0 && a.x1 == b.x1 && a.y0 == b.y0 && a.y1 == b.y1 && a.s == b.s && a.col == b.col; }
            chk(same && !old.empty(), "not a 3-hour chart: the profiles drawn exactly as 1.98.0"); }
    }
    chk(std::string(swc::VERSION) == "2.13.9", "version 1.99.3");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
