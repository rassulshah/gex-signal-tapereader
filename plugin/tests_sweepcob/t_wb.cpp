// t_wb.cpp - SweepCobLogic 1.65.0 THE WAVE BOXES (Rassul 2026-12-07 "build", mockup wave-boxes.html): the GC 12-07 Rly 11:57 -> 12:45
// (3774.4 -> 3793.0) cut into 12 boxes must match the mockup; the bearish mirror; the layout (column from the origin candle, P line after it)
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
static int pass = 0, fail = 0;
static void C(bool ok, const char* m) { if (ok) ++pass; else { ++fail; std::printf("FAIL %s\n", m); } }
static int tpocTests();
static int blockTests();
static int liveTests();
int main() {
    swc::WavePoc P; P.dir = 1; P.org = 3774.4; P.ext = 3793.0; P.s = 10; P.e = 26;
    { std::ifstream in("gc_1207_rly_rows.txt"); double px, v; while (in >> px >> v) P.rows.push_back(std::make_pair(px, v)); }
    C(P.rows.size() > 150, "GC rows loaded");
    C(swc::wavePocPick(P, 0.1), "P picked");
    const std::vector<swc::WaveBox> B = swc::waveBoxes(P);
    C(B.size() == 12, "12 boxes");
    int top = 0, jump = 0; for (const auto& b : B) { if (b.kind == 1) ++top; if (b.kind == 2) ++jump; }
    C(top == 2 && B[6].kind == 1 && B[7].kind == 1, "green = 3783.7-3785.3 and 3785.3-3786.8 (the mockup's 1.7x 562 / 1.7x 547)");
    C(std::fabs(B[6].lo - 3783.7) < 0.01 && std::lround(B[6].vol) == 562 && std::lround(B[7].vol) == 547, "box 7 = 3783.7, 562 lots; box 8 547");
    C(jump == 1 && B[5].kind == 2 && std::lround(B[5].vol) == 326 && std::fabs(B[5].jx - 326.0 / 139.0) < 0.02, "cyan = 3782.2-3783.7 (139 -> 326, 2.3x)");
    C(swc::wbText(B[5]) == "2.3x 326" && swc::wbText(B[6]) == "1.7x 562" && swc::wbText(B[0]) == "374", "box texts");
    double tot = 0; for (const auto& b : B) tot += b.vol; double rt = 0; for (const auto& r : P.rows) rt += r.second; C(std::fabs(tot - rt) < 1e-6, "every lot in a box");
    // bearish mirror: prices flipped around 3800 -> the same boxes mirrored, the jump box now compares with the box ABOVE it
    swc::WavePoc Q = P; Q.dir = -1; Q.org = 7600 - 3774.4; Q.ext = 7600 - 3793.0; Q.rows.clear(); for (const auto& r : P.rows) Q.rows.push_back(std::make_pair(7600 - r.first, r.second));
    const std::vector<swc::WaveBox> R = swc::waveBoxes(Q);
    bool mir = R.size() == 12; for (int i = 0; mir && i < 12; ++i) mir = R[(size_t)i].kind == B[(size_t)(11 - i)].kind && std::fabs(R[(size_t)i].vol - B[(size_t)(11 - i)].vol) < 1e-6;
    C(mir, "bearish = the mirror (cyan compares with the box above)");
    // layout
    swc::View v; v.first = 0; v.last = 60; v.bw = 8; v.textH = 14; v.lastX = 700;
    v.X = [](int j) { return 20.0 + j * 10.0; }; v.Y = [](double p) { return 20.0 + (3796 - p) * 16.0; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; };
    P.endBar = -1; const std::vector<swc::Prim> L = swc::wavePocLayout(P, v, 0.1);
    int fills = 0, texts = 0, minX = 99999, colR = 0; bool lineAfter = false;
    for (const auto& p : L) { if (p.k == 0) { ++fills; colR = std::max(colR, p.x1); } if (p.k == 1 && p.ctr) ++texts; if (p.k != 1 || p.ctr) minX = std::min(minX, std::min(p.x0, p.x1));
        if (p.k == 2 && !p.thin && p.y0 == (int)std::lround(v.Y(P.pocPx)) && p.x1 == v.lastX) lineAfter = p.x0 > colR; }
    C(fills == 3 && texts == 12, "3 filled boxes (2 green + 1 cyan), 12 numbers");
    C(minX == (int)std::lround(v.X(P.s) - v.bw * 0.45), "the column starts at the origin candle");
    C(lineAfter, "the P line runs right from the column");
    // (2.13.7, Rassul 2026-12-20 08:13 CT "draw the left border of the block profile the same color as the zig zag") a 2 px line at the column's left
    // edge, its full height, in the ZigZag's colour: bullish green, bearish red
    {   const int sx = (int)std::lround(v.X(P.s) - v.bw * 0.45), yTop = (int)std::lround(v.Y(3793.0)), yBot = (int)std::lround(v.Y(3774.4));
        bool up = false; for (const auto& p : L) if (p.k == 2 && !p.thin && p.x0 == sx && p.x1 == sx && p.col == swc::C_UP && std::min(p.y0, p.y1) == yTop && std::max(p.y0, p.y1) == yBot) up = true;
        C(up, "(2.13.7) the bullish column's left border: 2 px, green (the ZigZag's colour), the column's full height");
        swc::WavePoc Qd = Q; Qd.s = P.s; Qd.e = P.e; swc::wavePocPick(Qd, 0.1); Qd.endBar = -1;
        swc::View vq = v; vq.Y = [](double p) { return 20.0 + (3830 - p) * 16.0; };
        bool dn = false, green = false; for (const auto& p : swc::wavePocLayout(Qd, vq, 0.1)) if (p.k == 2 && !p.thin && p.x0 == sx && p.x1 == sx) { if (p.col == swc::C_DN) dn = true; if (p.col == swc::C_UP) green = true; }
        C(dn && !green, "(2.13.7) the bearish column's left border is red"); }
    // tiny rows: no numbers (row under textH - 3 px)
    swc::View s2 = v; s2.Y = [](double p) { return 20.0 + (3796 - p) * 4.0; };
    int t2 = 0; for (const auto& p : swc::wavePocLayout(P, s2, 0.1)) if (p.k == 1 && p.ctr) ++t2; C(t2 == 0, "boxes too short for text -> boxes only");
    // degenerate inputs
    swc::WavePoc E; C(swc::waveBoxes(E).empty(), "no rows -> no boxes"); swc::WavePoc F = P; F.ext = F.org; C(swc::waveBoxes(F).empty(), "flat wave -> no boxes");
    tpocTests();
    blockTests();
    liveTests();
    std::printf("t_wb: %d passed, %d failed\n", pass, fail); return fail ? 1 : 0;
}
// ---- (1.67.0) THE TPOC on CL 2026-12-03: the bearish Rly 6:33 -> 7:33 AM (85.82 -> 84.67), P 85.32; the 7:57 AM pullback topped at 85.31
// (56%, within 0.1 ATR = 0.016 of P) - a Tpoc although it never reached the B candle (85.36); no P = no Tpoc; P 5 cents away = no Tpoc
static int tpocTests() {
    int f0 = fail; swc::Engine E; E.rrGate = false; E.setMarket("CL", 0.01, 180); { std::ifstream in("cl_1203_bars.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) E.addBar(b); }
    auto find = [](const swc::Engine& V, int hh, int mm, bool rly) { for (size_t k = 0; k < V.W.size(); ++k) { const swc::Wave& w = V.W[k]; const int i = rly ? w.s : w.e; if (i < 0) continue;
        const long long t = V.B[(size_t)i].t; if (t % 86400 == hh * 3600 + mm * 60 && t / 86400 == 20790 && (!rly || w.rly)) return (int)k; } return -1; };
    swc::Engine V0 = swc::liveView(E, nullptr); const int r0 = find(V0, 6, 33, true), p0 = find(V0, 7, 57, false);
    C(r0 >= 0 && p0 > r0, "CL 12-03: the 6:33 Rly and the 7:57 pullback found");
    if (r0 < 0 || p0 < 0) return fail - f0;
    C(!V0.W[(size_t)p0].tpoc && !V0.W[(size_t)p0].tst && !V0.W[(size_t)p0].bkt && !V0.W[(size_t)p0].toi, "no P: the 7:57 pullback has no badge (as on his chart)");
    E.poc[V0.B[(size_t)V0.W[(size_t)r0].s].t] = 85.32;
    const swc::Engine V1 = swc::liveView(E, nullptr); const swc::Wave& p1 = V1.W[(size_t)p0];
    C(p1.tpoc && std::fabs(p1.ret - 0.5565) < 0.01, ("P 85.32: Tpoc 56% (ret " + std::to_string(p1.ret) + ")").c_str());
    E.poc[V0.B[(size_t)V0.W[(size_t)r0].s].t] = 85.36;
    const swc::Engine V2 = swc::liveView(E, nullptr); C(!V2.W[(size_t)p0].tpoc, "P 5 cents away (0.3 ATR): no Tpoc");
    // the badge is drawn: "Tpoc" over the 7:57 high
    E.poc[V0.B[(size_t)V0.W[(size_t)r0].s].t] = 85.32; const swc::Engine V3 = swc::liveView(E, nullptr);
    swc::View z; z.l = 0; z.t = 0; z.r = 30000; z.b = 3000; z.bw = 6; z.last = (int)V3.B.size() - 1; z.first = z.last - 200; z.textW = [](const std::string& s2) { return (int)s2.size() * 7; }; z.textH = 14;
    const int f = z.first; z.X = [f](int k) { return 10.0 + (k - f) * 9.0; }; z.Y = [](double px) { return 100.0 + (86.5 - px) * 1500.0; };
    bool badge = false; for (const swc::Prim& p : swc::zigLayout(E, z, nullptr, &V3)) if (p.k == 1 && p.s == "Tpoc" && std::abs(p.x0 + (p.x1 - p.x0) / 2 - (int)std::lround(z.X(V3.W[(size_t)p0].e))) <= 2) badge = true;   // the badge text sits centred on the pivot candle
    C(badge, "the Tpoc badge is drawn on the 7:57 pivot");
    C(V3.W[(size_t)p0].rev == V3.W[(size_t)p0].e, "(1.88.0) after a Tpoc the R is the first red candle with its high over the pivot candle's low and its close under P: the 7:57 pivot candle itself (close 85.17 < P 85.32)");   // (1.87.0: 8:06 by the 1.2x rule; 1.85.0-1.86.0: the pivot candle, low under P)
    return fail - f0;
}

// ---- (1.69.0, Rassul 2026-12-07 17:47-17:50 CT "the block profile should show for prior cob and rly", "day session has passed but i want to see its
// profiles of cobs and rly also") 6E 2026-12-07 (eu_1207_bars.txt, IRT 3-min, bar END local seconds): at 1:12 PM the day session's three waves -
// the bearish Rly 8:33 -> 9:09, the Cob 9:09 -> 9:39 (his screenshot) and the Rly 12:15 -> 12:48 - all keep a column, the overnight ones (before
// the 7:20 AM 6E RTH open) do not; at 1:00 AM the next night the day session's waves are still there; once the next RTH opens they are gone.
static int blockTests() {
    int f0 = fail; swc::Engine E; E.setMarket("6E", 0.00005, 180); std::vector<swc::Bar> all;
    { std::ifstream in("eu_1207_bars.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) all.push_back(b); }
    C(all.size() > 2000, "6E bars loaded");
    for (const swc::Bar& b : all) E.addBar(b);
    const swc::Engine V = swc::liveView(E, nullptr);
    const long long day = 20794LL * 86400;
    auto hm = [&](long long t) { return (int)((t - day) / 60); };
    C(swc::blockCutoff(V) == day + 7 * 3600 + 18 * 60, "cutoff = the candle before the first RTH candle (6E RTH opens 7:20 AM)");
    const std::vector<int> K = swc::blockWaves(V);
    std::string got; for (int k : K) { const swc::Wave& w = V.W[(size_t)k]; got += std::string(w.rly ? "R" : w.cob ? "C" : w.bko ? "B" : "?") + std::to_string(hm(V.B[(size_t)w.s].t)) + ">" + std::to_string(hm(V.B[(size_t)w.e].t)) + ";"; }
    // (2.2.0, Rassul 2026-12-16 18:12 "include waves that have breakouts even if they are not completed rly ... and we can have poc for breakout
    // waves also") + the BO / BD wave 7:27 -> 7:42 AM (w.bko, after the 7:20 open) gets its profile too
    {   // (2.13.6, Rassul 22:25 "yes" - the last 5 days) the last session's set as before, at the end; before it only the earlier days' Rlys / Cobs (after the 5th RTH open back)
        const std::string tail = "B447>462;R513>549;C549>579;R735>768;"; const long long c1 = swc::blockCutoff(V), c5 = swc::blockCutoff(V, swc::BLOCK_DAYS);
        bool older = true; int nOld = 0; for (int k : K) { const swc::Wave& w = V.W[(size_t)k]; const long long ts = V.B[(size_t)w.s].t; if (ts > c1) continue; ++nOld; if (!(w.rly || w.cob) || ts <= c5) older = false; }
        C(got.size() >= tail.size() && got.compare(got.size() - tail.size(), tail.size(), tail) == 0 && older && nOld > 0 && (int)K.size() <= swc::WB_MAXW_LTF,
          ("day session at 1:12 PM: the session's 4 as before (" + tail + "), before them " + std::to_string(nOld) + " Rly / Cob of the earlier days, " + std::to_string(K.size()) + " in all").c_str()); }
    swc::Engine V2 = V; V2.W = swc::Engine().W;   // no wave at all -> nothing
    C(swc::blockWaves(V2).empty(), "no waves -> no columns");
    C(swc::blockWaves(V, 2).size() == 2 && V.W[(size_t)swc::blockWaves(V, 2)[0]].cob, "the cap keeps the newest (cap 2: the Cob and the 12:15 Rly)");
    {   // (2.2.0 review M1) a BO / BD wave takes only a slot the Rlys / Cobs leave free: a newer BO wave (made one here) with a cap of 3 = the 3 Rly / Cob
        swc::Engine V3 = V; int nk = -1; for (size_t k = V3.W.size(); k-- > 0;) { const swc::Wave& w = V3.W[k]; if (!w.rly && !w.cob && !w.bko && w.s >= 0 && w.e > w.s && w.e < (int)V3.B.size()) { nk = (int)k; break; } }
        if (nk >= 0) V3.W[(size_t)nk].bko = true;
        std::string g3; for (int k : swc::blockWaves(V3, 3)) { const swc::Wave& w = V3.W[(size_t)k]; g3 += std::string(w.rly ? "R" : w.cob ? "C" : w.bko ? "B" : "?") + std::to_string(hm(V3.B[(size_t)w.s].t)) + ";"; }
        C(nk >= 0 && g3 == "R513;C549;R735;", ("cap 3 with a newer BO wave: the Rly / Cob keep their slots (" + g3 + ")").c_str());
        std::string g4; for (int k : swc::blockWaves(V3, 5)) { const swc::Wave& w = V3.W[(size_t)k]; g4 += std::string(w.rly ? "R" : w.cob ? "C" : w.bko ? "B" : "?"); }
        C(g4 == "BRCRB", ("cap 5: the BO waves in the slots left (" + g4 + ")").c_str()); }
    // the next night: the same history + overnight candles (flat copies of the last close, 17:03 PM -> 1:00 AM) -> the day session's waves stay
    { swc::Engine N; N.setMarket("6E", 0.00005, 180); for (const swc::Bar& b : all) N.addBar(b); const swc::Bar last = all.back();
      for (long long t = day + 17 * 3600 + 180; t <= day + 86400 + 3600; t += 180) { swc::Bar b = last; b.t = t; b.o = b.h = b.l = b.c = last.c; b.v = 10; N.addBar(b); }
      const swc::Engine NV = swc::liveView(N, nullptr); std::string g2; for (int k : swc::blockWaves(NV)) g2 += std::to_string(hm(NV.B[(size_t)NV.W[(size_t)k].s].t)) + ";";
      C(g2.find("513;") != std::string::npos && g2.find("549;") != std::string::npos, ("overnight 1:00 AM: the day session's waves still shown (" + g2 + ")").c_str());
      // the next RTH opens (8:33 AM candle): the cutoff moves, yesterday's waves drop
      for (long long t = day + 86400 + 3600 + 180; t <= day + 86400 + 8 * 3600 + 36 * 60; t += 180) { swc::Bar b = last; b.t = t; b.o = b.h = b.l = b.c = last.c; b.v = 10; N.addBar(b); }
      const swc::Engine NV2 = swc::liveView(N, nullptr); bool old = false; for (int k : swc::blockWaves(NV2)) if (NV2.B[(size_t)NV2.W[(size_t)k].s].t < day + 86400) old = true;
      bool oldBo = false, keptRc = false; for (int k : swc::blockWaves(NV2)) { const swc::Wave& w = NV2.W[(size_t)k]; if (NV2.B[(size_t)w.s].t < day + 86400) { if (!(w.rly || w.cob)) oldBo = true; else keptRc = true; } }
      C(swc::blockCutoff(NV2) == day + 86400 + 7 * 3600 + 18 * 60 && old && keptRc && !oldBo, "next RTH open: (2.13.6) yesterday's Rlys / Cobs kept (5 days), its BO waves dropped"); }
    // barAt finds candles by time; layouts of all three draw boxes from each origin
    C(swc::barAt(V, V.B[100].t) == 100 && swc::barAt(V, V.B[100].t + 1) == -1, "barAt by time");
    return fail - f0;
}

// ---- (1.69.1, Rassul 2026-12-07 20:20-20:21 CT "there is no box profile", "you should start drawing as soon at the rly starts to qualify") ES
// 2026-12-07 evening (es_1207_eve_bars.txt, IRT 3-min to 8:18 PM): the Rly 7:36 -> 8:12 PM was still provisional in the live view while its
// pullback ran (Tst 54% printed) - 1.69.0 drew nothing. Now: a column while it forms (8:12 PM, no pullback yet), it stays once the pullback starts,
// and it is waveDone (P / Tpoc) as soon as the pullback starts, not when the closed engine confirms it.
static int liveTests() {
    int f0 = fail; std::vector<swc::Bar> all; { std::ifstream in("es_1207_eve_bars.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) all.push_back(b); }
    C(all.size() > 250, "ES evening bars loaded");
    auto view = [&](size_t drop) { swc::Engine E; E.setMarket("ES", 0.25, 180); for (size_t i = 0; i + drop < all.size(); ++i) E.addBar(all[i]); return swc::liveView(E, nullptr); };
    auto findRly = [](const swc::Engine& V) { for (size_t k = 0; k < V.W.size(); ++k) { const swc::Wave& w = V.W[k]; if (w.rly && w.dir > 0 && V.B[(size_t)w.s].t % 86400 == 19 * 3600 + 36 * 60) return (int)k; } return -1; };
    const swc::Engine A = view(0), F = view(2);   // 8:18 PM (pullback under way) and 8:12 PM (the Rly's high candle, nothing after it)
    const int ka = findRly(A), kf = findRly(F);
    C(ka >= 0 && A.W[(size_t)ka].live, "8:18 PM: the 7:36 -> 8:12 PM Rly is still provisional in the live view (why 1.69.0 drew nothing)");
    C(ka >= 0 && swc::waveDone(A, (size_t)ka), "8:18 PM: it is done for P / Tpoc - the pullback wave has started");
    C(kf >= 0 && !swc::waveDone(F, (size_t)kf), "8:12 PM: still forming, not done");
    auto has = [](const swc::Engine& V, int k) { for (int x : swc::blockWaves(V)) if (x == k) return true; return false; };
    C(ka >= 0 && has(A, ka), "8:18 PM: the Rly has a block column");
    C(kf >= 0 && has(F, kf), "8:12 PM: the forming Rly already has its column (as soon as it qualifies)");
    C(swc::latestRlyCob(A) == ka, "the latest Rly / Cob (Limit Profile's P) = this Rly at 8:18 PM");
    return fail - f0;
}
