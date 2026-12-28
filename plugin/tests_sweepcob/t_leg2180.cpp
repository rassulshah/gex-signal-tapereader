// t_leg2180: the rotation chips of 2.18.0 (legWalk): the newest ZigZag leg, "-" until a close confirms it
#define SWC_CHIP_ZZ 0   // (2.41.0) the rules of 2.18.0 - 2.40.0, no longer on the chart (t_zz2410.cpp tests the chips now)
#include "SweepCobLogic.h"
#include "CobBoxLogic.h"
#include <cstdio>
#include <fstream>
#include <random>
#include <sstream>
static int bad = 0, okN = 0;
static void chk(bool c, const std::string& s) { if (c) ++okN; else ++bad; std::printf("%s %s\n", c ? "PASS" : "FAIL", s.c_str()); }
typedef std::vector<swc::Bar> V;
static swc::Bar B(double o, double h, double l, double c, long long t = 0) { swc::Bar b; b.o = o; b.h = h; b.l = l; b.c = c; b.t = t; b.v = 1; return b; }
#include "leg_ref.h"
static int ref(const V& H, const swc::Bar* f) { return legRef(H, f); }
static int now(const V& H, const swc::Bar* f) { swc::Zz z; V A; for (const auto& b : H) { swc::zzStep(A, b, z); A.push_back(b); } return A.size() < 8 ? 0 : swc::legOf(A, z, f, true).col(); }
static V load(const char* f) { V o; std::ifstream in(f); std::string l; while (std::getline(in, l)) { for (char& c : l) if (c == ',') c = ' '; std::istringstream s(l); swc::Bar b; if (s >> b.t >> b.o >> b.h >> b.l >> b.c) { s >> b.v; o.push_back(b); } } return o; }
int main(int argc, char** argv) {
    // ---- 1. his gold example, the daily candles of Dec 9 - 24 2026
    V G = { B(3619.8,3634.7,3564,3593.4), B(3592.8,3712.8,3583.9,3681.1), B(3684.1,3731.3,3634.6,3653.2), B(3653,3704.2,3613.1,3632), B(3633,3706,3594.8,3686.1), B(3687.1,3803.6,3662.9,3758.8), B(3759.1,3821.8,3653.6,3820.1), B(3825.6,3847.8,3771.6,3805.7), B(3805.2,3826.3,3778.9,3783.6), B(3784.1,3881.2,3740,3858.8) };
    chk(now(G, nullptr) == 1, "Dec 9: up and confirmed = green");
    { swc::Bar f = B(3857.7, 3867.1, 3702.9, 3705.4); chk(now(G, &f) == 0, "Dec 10 while it trades: under the lows of the 2 days before, no close under 3740.0 yet = \"-\""); G.push_back(f); }
    chk(now(G, nullptr) == -1, "Dec 10 closed at 3705.4, under the uppivot day's low 3740.0 = red");
    const V r = { B(3704.9,3763.1,3662.3,3753.4), B(3756.3,3770.5,3675.8,3686.5), B(3687.4,3748.2,3673.3,3724.9), B(3725,3727.2,3632.7,3676.5), B(3675.7,3739.1,3671,3714.2), B(3717.5,3731.8,3644.2,3675.1), B(3677.9,3708,3628.8,3634.6), B(3635.6,3646.4,3583.9,3615.8), B(3616.1,3642.2,3581.6,3641.4) };
    for (const auto& b : r) G.push_back(b);
    chk(now(G, nullptr) == -1, "Dec 23 closed: the down leg to 3581.6 = red");
    { swc::Bar f = B(3642.9, 3646.0, 3621.4, 3640); chk(now(G, &f) == -1, "Dec 24 up to 3646.0: not over the highs of the last 2 days (3646.4) yet = still red"); f.c = 3645; chk(now(G, &f) == 0, "(2.38.0) it trades over Dec 23's high 3642.2 on a 3-minute close: the down rotation is negated = \"-\""); f.h = 3677.6; chk(now(G, &f) == 0, "Dec 24 up to 3677.6: turned, not confirmed = \"-\"");
      f.c = 3650; chk(now(G, &f) == 0, "a price over 3642.2 inside the day is not a close: \"-\""); V X = G; X.push_back(f); chk(now(X, nullptr) == 1, "a daily close at 3650.0, over the dnpivot day's high 3642.2 = green");
      f.c = 3642.2; X.back() = f; chk(now(X, nullptr) == -1, "(2.40.0) a close at 3642.2 exactly is not above it: the down rotation stands"); f.l = 3580; chk(now(G, &f) == -1, "a new low (3580.0) the same day: the down leg goes on = red"); }
    { V X = G; X.back().c = 3646.5; swc::Bar f = B(3647, 3677.6, 3640, 3660); chk(now(X, &f) == 1, "the exception: a green dnpivot day closed over the high before it (3646.4) = confirmed as soon as it turns"); X.back().o = 3650; chk(now(X, &f) == 0, "the same close but a red candle: no exception"); }
    { V M; for (const auto& b : G) M.push_back(B(8000 - b.o, 8000 - b.l, 8000 - b.h, 8000 - b.c)); swc::Bar f = B(8000 - 3642.9, 8000 - 3621.4, 8000 - 3677.6, 8000 - 3650); chk(now(M, nullptr) == 1 && now(M, &f) == 0, "the mirror: green, then \"-\""); M.push_back(f); chk(now(M, nullptr) == -1, "the mirror: a close under the uppivot day's low = red"); }
    // ---- 1b. (2.38.0) copper, Dec 28 2026: up, today closes (3-minute) under Thursday's low, not under Wednesday's: not a turn, but negated
    { V C; for (int i = 0; i < 6; ++i) C.push_back(B(5.60 - .05 * i, 5.62 - .05 * i, 5.52 - .05 * i, 5.54 - .05 * i)); C.push_back(B(5.30, 5.42, 5.2455, 5.33)); C.push_back(B(5.33, 5.50, 5.32, 5.48)); C.push_back(B(5.48, 5.51, 5.415, 5.49)); C.push_back(B(5.49, 5.52, 5.485, 5.51));
      chk(now(C, nullptr) == 1, "copper: up and confirmed = green"); swc::Bar f = B(5.55, 5.5925, 5.46, 5.4645); chk(now(C, &f) == 0, "a close under the day before's low (5.485): \"-\""); f.c = 5.486; chk(now(C, &f) == 1, "back inside that day's range: green again"); f.c = 5.485; chk(now(C, &f) == 1, "exactly at the low is not under it");
      f.c = 5.4645; V X = C; X.push_back(f); chk(now(X, nullptr) == 0, "the day closed there: \"-\""); swc::Bar g = B(5.47, 5.50, 5.465, 5.49); chk(now(X, &g) == 0, "the next day inside it: still \"-\""); X.push_back(g); swc::Bar h = B(5.49, 5.51, 5.48, 5.505); chk(now(X, &h) == 1, "a close over the high of the day before (5.50): green again"); }
    // ---- 1c. (2.40.0) copper, Dec 15 - 28 2026, his "why is dec 22 and 23 down ?": up from Dec 17 on, "-" only on Dec 28
    { V C = { B(5.6535,5.729,5.6155,5.683), B(5.686,5.7005,5.4935,5.6765), B(5.6535,5.7085,5.543,5.5765), B(5.572,5.661,5.557,5.581), B(5.581,5.704,5.5405,5.6905), B(5.687,5.69,5.5035,5.5045), B(5.5055,5.5645,5.4225,5.4885), B(5.488,5.5165,5.2935,5.2995), B(5.2965,5.424,5.2455,5.3125), B(5.323,5.372,5.2665,5.337), B(5.334,5.4965,5.3315,5.487), B(5.483,5.5085,5.4255,5.4665), B(5.4645,5.546,5.462,5.4985), B(5.4965,5.511,5.409,5.481), B(5.4835,5.5095,5.4185,5.5085), B(5.5005,5.548,5.473,5.5125) };
      const int want[] = { -1, -1, 1, 1, 1, 1, 1, 1 }; std::string got; bool ok = true; for (size_t n = 9; n <= C.size(); ++n) { const int c = now(V(C.begin(), C.begin() + (long)n), nullptr); got += c > 0 ? "up " : c < 0 ? "dn " : "- "; if (n - 9 < 8 && c != want[n - 9]) ok = false; }
      chk(ok, "copper Dec 15 - 24: " + got); swc::Bar f = B(5.58, 5.5925, 5.4415, 5.454); chk(now(C, &f) == 0, "Dec 28 at 5.4540, under Dec 24's low 5.4730: \"-\""); }
    // ---- 2. random candles: the rule = the independent one, the engine's own ZigZag = zzStep
    { std::mt19937 g(7); std::normal_distribution<double> N(0, 1); long diff = 0, n = 0, zd = 0, c3[3] = { 0, 0, 0 };
      for (int r2 = 0; r2 < 40; ++r2) { V H; swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, 86400); swc::Zz z; V A; double p = 5000;
          for (int i = 0; i < 160; ++i) { const double o = p + N(g) * 2; double c = o + N(g) * 12; const double h = std::round((std::max(o, c) + std::fabs(N(g)) * 6) * 4) / 4, l = std::round((std::min(o, c) - std::fabs(N(g)) * 6) * 4) / 4; swc::Bar b = B(o, h, l, c, 86400LL * (20000 + i)); p = c;
              if (now(H, &b) != ref(H, &b)) ++diff; swc::zzStep(A, b, z); A.push_back(b); H.push_back(b); E.addBar(b); const int q = now(H, nullptr); if (q != ref(H, nullptr) || (H.size() >= 8 && q != swc::legLast(E))) ++diff; ++c3[q + 1]; ++n;
              if (i > 0 && (E.d != z.d || E.ext != z.ext || (E.start != z.start))) ++zd; } }
      chk(diff == 0 && c3[0] > 500 && c3[1] > 500 && c3[2] > 500, "6,400 random candles: every chip = an independent version (" + std::to_string(diff) + " differ; red " + std::to_string(c3[0]) + ", - " + std::to_string(c3[1]) + ", green " + std::to_string(c3[2]) + ")");
      chk(zd == 0, "the ZigZag it reads = the one the chart draws (" + std::to_string(zd) + " differ of " + std::to_string(n) + ")"); }
    // ---- 3. real 3-minute candles: the chip at every candle = the independent one; no repaint; the timeline posted and read back
    const V M = load(argc > 1 ? argv[1] : "es3m_align_1211.txt"); chk(M.size() > 2000, std::to_string(M.size()) + " real 3-minute candles");
    for (long long P : { 86400LL, 14400LL, 1800LL }) { swc::LegWalk W; swc::legWalk(M, nullptr, 180, "ES", P, nullptr, W); aln::Tl T = swc::legTl(W); const std::string nm = P == 86400 ? "daily" : P == 14400 ? "4-hour" : "30-minute";
        auto key = [&](long long t) { return P == 86400 ? aln::sess(t) : swc::hrKey(t, P); }; auto at = [&](long long t) { const long long k = key(t); return aln::ovAt(T.OH, k, t, k >= T.curK ? T.hNow : aln::before(T.H, k)); };
        V H; swc::Bar c; long long kk = -1; bool have = false; long diff = 0, n = 0, dash = 0; const long long st0 = P == 86400 ? -7 * 3600 : swc::hrOff(P);
        for (const auto& b : M) { const long long k = key(b.t); if (!have && b.t - 180 > k * P + st0) continue; if (!have || k != kk) { if (have) H.push_back(c); have = true; kk = k; c = b; } else { c.h = std::max(c.h, b.h); c.l = std::min(c.l, b.l); c.c = b.c; }
            const int a = at(b.t), q = legRef(H, &c, P == 86400); if (H.size() < 8) { if (a != 0) ++diff; continue; } ++n; dash += q == 0; if (a != q) ++diff; }
        chk(diff == 0 && n > 100, nm + ": the chip at all " + std::to_string(n) + " candles = the independent one (" + std::to_string(diff) + " differ; \"-\" " + std::to_string(100 * dash / std::max(1L, n)) + "%)");
        long rep = 0; for (size_t cut = M.size() / 2; cut < M.size(); cut += 97) { const V S(M.begin(), M.begin() + (long)cut); swc::LegWalk X; const swc::Bar fb = M[cut]; swc::legWalk(S, &fb, 180, "ES", P, nullptr, X); const aln::Tl Y = swc::legTl(X); auto ay = [&](long long t) { const long long k = key(t); return aln::ovAt(Y.OH, k, t, k >= Y.curK ? Y.hNow : aln::before(Y.H, k)); };
            for (size_t i = 0; i < cut; i += 7) if (ay(M[i].t) != at(M[i].t)) ++rep; }
        chk(rep == 0, nm + ": no repaint (the past chips the same when read earlier; " + std::to_string(rep) + " differ)");
        aln::Tl Z; Z.ms = 5; Z.curS = 1; Z.curK = T.curK; Z.hNow = T.hNow; Z.H = T.H; Z.OH = T.OH; Z.OD = T.OH; if (Z.H.size() > 300) { Z.H.erase(Z.H.begin(), Z.H.end() - 300); } while (aln::encode(Z).size() > 30000 && Z.OH.size() > 2) { Z.OH.erase(Z.OH.begin(), Z.OH.begin() + (long)Z.OH.size() / 2); Z.OD = Z.OH; }
        aln::Tl R; chk(aln::decode(aln::encode(Z), 6, 1000, R) && R.OH == Z.OH && R.OD == Z.OD && R.H == Z.H, nm + ": posted and read back (" + std::to_string(Z.OH.size()) + " changes)"); }
    // ---- 4. the daily chart's post / the colour before a restart decides a day's start
    { swc::LegWalk W; swc::legWalk(M, nullptr, 180, "ES", 86400, nullptr, W); bool any = false; for (size_t i = 0; i + 1 < W.tl.size() && !any; ++i) if (W.tl[i].second != 0) { any = true; std::vector<std::pair<long long, int> > U = W.tl; U[i].second = 0; swc::LegWalk X; swc::legWalk(M, nullptr, 180, "ES", 86400, &U, X); const long long k = W.tl[i + 1].first; bool z0 = true; for (const auto& o : X.ov) if (o.key == k && o.col == W.tl[i].second) { bool turned = false; for (const auto& q : X.ov) if (q.key == k && q.t < o.t) turned = true; z0 = turned; }
            chk(z0 && X.tl == W.tl, "a day the daily chart had as \"-\" starts as \"-\" (the closed days' own colours unchanged)"); swc::LegWalk Y; swc::legWalk(M, nullptr, 180, "ES", 86400, &W.tl, Y); chk(Y.ov == W.ov, "the same colours posted: the same changes"); } chk(any, "a coloured day found"); }
    // (review 1) a day the daily chart had the OTHER way: that colour holds from its start until this chart's own legs say the same; the same start for the chip and the changes
    { swc::LegWalk W; swc::legWalk(M, nullptr, 180, "ES", 86400, nullptr, W); int seen = 0, off = 0; for (size_t i = 0; i + 1 < W.tl.size(); ++i) { if (W.tl[i].second == 0) continue; std::vector<std::pair<long long, int> > U = W.tl; const int u = -U[i].second; U[i].second = u; swc::LegWalk X; swc::legWalk(M, nullptr, 180, "ES", 86400, &U, X); const long long k = W.tl[i + 1].first; ++seen; const aln::Ov* f = nullptr; for (const auto& o : X.ov) if (o.key == k) { f = &o; break; }
            if (f) { V H; swc::Bar c; long long kk = -1; for (const auto& b : M) { const long long q = aln::sess(b.t); if (q < k) continue; if (q > k || b.t > f->t) break; if (kk != q) { kk = q; c = b; } else { c.h = std::max(c.h, b.h); c.l = std::min(c.l, b.l); } } if (f->col == u) ++off; } }
      chk(seen > 0 && off == 0, "a day the daily chart had the other way keeps that colour until the own legs agree (" + std::to_string(seen) + " days)"); }
    // (review 3) the forming candle's high and low moving out by the same amount is seen
    { const V S(M.begin(), M.begin() + 4000); int stale = 0, n = 0; for (int i = 3000; i < 5000; i += 3) { const V Q(M.begin(), M.begin() + i); swc::Bar f = M[(size_t)i]; f.h = f.l = f.c = f.o; swc::LegWalk A, Z; swc::legWalk(Q, &f, 180, "ES", 1800, nullptr, A); f.h += 6; f.l -= 6; swc::legWalk(Q, &f, 180, "ES", 1800, nullptr, A); swc::legWalk(Q, &f, 180, "ES", 1800, nullptr, Z); ++n; stale += A.now != Z.now; } chk(stale == 0, "equal moves of the forming high and low: never an old chip (" + std::to_string(n) + ")"); }
    // ---- 5. the market closed: the last candle counts; empty input
    { const V S(M.begin(), M.end() - 1); const swc::Bar f = M.back(); int bad5 = 0; for (long long P : { 86400LL, 14400LL, 1800LL }) { V H; swc::Bar c; long long kk = -1; bool have = false; for (const auto& b : M) { const long long k = P == 86400 ? aln::sess(b.t) : swc::hrKey(b.t, P); if (!have && b.t - 180 > k * P + (P == 86400 ? -7 * 3600 : swc::hrOff(P))) continue; if (!have || k != kk) { if (have) H.push_back(c); have = true; kk = k; c = b; } else { c.h = std::max(c.h, b.h); c.l = std::min(c.l, b.l); c.c = b.c; } } H.push_back(c); if (swc::legClosedNow(S, &f, 180, "ES", P) != ref(H, nullptr)) ++bad5; } chk(bad5 == 0, "the market closed: the chips with the last candle closed");
      const V none; swc::LegWalk W; swc::legWalk(none, nullptr, 180, "ES", 86400, nullptr, W); chk(W.last == 0 && W.now == 0 && swc::legClosedNow(none, nullptr, 180, "ES", 1800) == 0, "no candles: \"-\""); swc::legWalk(M, nullptr, 420, "ES", 1800, nullptr, W); chk(W.last == 0 && W.tl.empty(), "a chart period that does not fit: \"-\""); }
    // ---- 6. the daily chart: a leg and its price are grey until confirmed
    { swc::Engine E; E.htfMode = true; E.setMarket("GC", 0.1, 86400); for (size_t i = 0; i < G.size(); ++i) { G[i].t = 86400LL * (20800 + (long)i); E.addBar(G[i]); } swc::Bar f = B(3642.9, 3677.6, 3621.4, 3647.8, 86400LL * 20900); const swc::Engine T = swc::liveView(E, &f);
      swc::View v; v.l = 0; v.t = 0; v.r = 800; v.b = 600; v.first = 0; v.last = (int)G.size(); v.X = [](int i) { return 20.0 + 25 * i; }; v.Y = [](double p) { return 600 - (p - 3400) * 1.1; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; }; v.textH = 14; v.lastX = 790;
      auto L = swc::zigLines(T, v, (int)G.size()); chk(L.size() >= 3 && L.back().col == swc::C_MA_GREY && L[L.size() - 2].col == swc::C_DN && L[L.size() - 3].col == swc::C_UP, "gold's daily ZigZag: the new up leg grey, the down leg red, the up leg before it green");
      swc::Engine TR = T; for (auto& w : TR.W) w.dr = 1;   // few waves here: no size ratio yet
      auto R = swc::zigRatios(TR, v, (int)G.size()); bool g = false, d = false; for (const auto& p : R) { if (p.s == "3677.6") g = p.col == swc::C_MA_GREY; if (p.s == "3581.6") d = p.col == swc::C_DN; } chk(g && d, "its price 3677.6 grey, 3581.6 red");
      f.c = 3650; const swc::Engine T2 = swc::liveView(E, &f); chk(swc::zigLines(T2, v, (int)G.size()).back().col == swc::C_MA_GREY && swc::zigLines(T2, v, (int)G.size() + 1).back().col == swc::C_UP, "the day closed over 3642.2: green"); }
    std::printf("%d ok, %d failed\n", okN, bad); return bad ? 1 : 0; }
