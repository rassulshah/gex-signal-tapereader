// tests_sot/t_sot.cpp (2026-12-13, SotLogic 1.0.0; 1.1.0 2026-12-14 + (7) Momentum 40) - lsSOT's engine on the real ES / NQ 3-min candles (es_1201, nq_1201, es_1203):
// (1) the ZigZag = swd::pivots (Price Wave / lsMFI), pivot for pivot, plus the dynamic last leg; (2) every candle's value = his two RTL formulas
// evaluated independently, bar by bar, with Signal Statistics semantics (Ups#k / Dns#k = bars since the k-th most recent pivot signal at or before
// the candle); (3) up values > 0 only on pivot highs, down < 0 only on pivot lows; (4) the ratio = |pts| / the previous same-side |pts|;
// (5) layout: bars inside the pane, up above the zero line, down below, no ratio labels (1.0.2), the box inside the pane; (6) the box picks the
// latest thrust at or before the hovered candle.
// Build: g++ -std=c++17 -O1 -fsanitize=address,undefined -Werror -Wall -Wextra -Wno-misleading-indentation -I.. -I<plugin> t_sot.cpp -o t && ./t es_1201.csv nq_1201.csv es_1203.csv
#include "../SotLogic.h"
#include "SweepDiv.h"
#include <fstream>
#include <map>
#include <sstream>
static int fails = 0, checks = 0;
static void ok(bool c, const std::string& m) { ++checks; if (!c) { ++fails; if (fails < 30) std::printf("FAIL %s\n", m.c_str()); } }
static std::vector<sot::Bar> load(const char* p) { std::vector<sot::Bar> B; std::ifstream f(p); std::string l; while (std::getline(f, l)) { sot::Bar b; char c; double v; std::stringstream s(l); if (s >> b.t >> c >> b.o >> c >> b.h >> c >> b.l >> c >> b.c >> c >> v) B.push_back(b); } return B; }
// his formulas, bar by bar, from the pivot signal series (the final ZigZag incl. the dynamic last leg)
static std::vector<double> rtl(const std::vector<sot::Bar>& B, const std::vector<sot::Piv>& P) {
    const int n = (int)B.size(); std::vector<int> up(n, 0), dn(n, 0); for (const sot::Piv& p : P) (p.side > 0 ? up : dn)[(size_t)p.bar] = 1;
    std::vector<double> v(n, 0.0);
    for (int i = 0; i < n; ++i) {
        auto since = [&](const std::vector<int>& s, int k) { int c = 0; for (int j = i; j >= 0; --j) if (s[(size_t)j] && ++c == k) return i - j; return -1; };
        const int u1 = since(up, 1), u2 = since(up, 2), u3 = since(up, 3), d1 = since(dn, 1), d2 = since(dn, 2), d3 = since(dn, 3);
        double hv = 0, lv = 0;
        if (u1 == 0 && u2 > 0 && u3 > 0) { const double m = std::max(B[(size_t)(i - u2)].h, B[(size_t)(i - u3)].h); if (B[(size_t)i].h > m) hv = B[(size_t)i].h - m; }
        if (d1 == 0 && d2 > 0 && d3 > 0) { const double m = std::min(B[(size_t)(i - d2)].l, B[(size_t)(i - d3)].l); if (B[(size_t)i].l < m) lv = B[(size_t)i].l - m; }
        v[(size_t)i] = hv + lv;
    }
    return v;
}
int main(int argc, char** argv) {
    for (int a = 1; a < argc; ++a) {
        const std::vector<sot::Bar> B = load(argv[a]); const int n = (int)B.size(); const std::string f = argv[a]; ok(n > 400, f + " fixture");
        // (1) the ZigZag
        std::vector<swd::Bar> S; for (const sot::Bar& b : B) { swd::Bar x; x.t = b.t; x.o = b.o; x.h = b.h; x.l = b.l; x.c = b.c; S.push_back(x); }
        const std::vector<swd::Piv> W = swd::pivots(S); const std::vector<sot::Piv> P0 = sot::pivots(B, false), P = sot::pivots(B, true);
        bool same = W.size() == P0.size(); for (size_t i = 0; same && i < W.size(); ++i) same = W[i].bar == P0[i].bar && W[i].side == P0[i].side;
        ok(same, f + " pivots = swd::pivots (" + std::to_string(P0.size()) + ")");
        ok(P.size() == P0.size() + 1 && P.back().live && P.back().side == -P0.back().side, f + " one dynamic last leg, the other side");
        // (2) his formulas
        const std::vector<sot::Th> T = sot::thrusts(P); const std::vector<double> V = sot::values(n, T), R = rtl(B, P);
        int bad = 0, nz = 0, ups = 0, dns = 0; for (int i = 0; i < n; ++i) { if (std::fabs(V[(size_t)i] - R[(size_t)i]) > 1e-9) ++bad; if (V[(size_t)i] != 0) ++nz; if (V[(size_t)i] > 0) ++ups; if (V[(size_t)i] < 0) ++dns; }
        ok(bad == 0, f + " every candle = his RTL formulas (" + std::to_string(bad) + " differ, " + std::to_string(nz) + " thrusts)");
        ok(ups > 5 && dns > 5, f + " up and down thrusts present (" + std::to_string(ups) + " / " + std::to_string(dns) + ")");
        // (3) sides
        std::map<int, int> side; for (const sot::Piv& p : P) side[p.bar] = p.side; bool sd = true;
        for (const sot::Th& t : T) sd = sd && side.count(t.bar) && side[t.bar] == t.side && (t.side > 0 ? t.pts > 0 : t.pts < 0) && (t.side > 0 ? B[(size_t)t.bar].h == t.px : B[(size_t)t.bar].l == t.px);
        ok(sd, f + " up thrusts on pivot highs (> 0), down on pivot lows (< 0)");
        // (4) ratios
        double lu = 0, ld = 0; long long su = -1, sd2 = -1; bool rr = true; int firsts = 0;
        for (const sot::Th& t : T) { double& l = t.side > 0 ? lu : ld; long long& ss = t.side > 0 ? su : sd2; const long long se = sot::sessionOf(B[(size_t)t.bar].t);
            const double want = se == ss ? l : 0.0; rr = rr && std::fabs(t.prev - want) < 1e-12; if (want == 0) ++firsts; l = std::fabs(t.pts); ss = se; }
        ok(rr, f + " prev = the previous same-side thrust of the same session (" + std::to_string(firsts) + " firsts)");
        // (5) layout
        sot::View v; v.l = 0; v.t = 0; v.r = 1200; v.b = 160; v.bw = 8; v.first = n - 150; v.last = n - 1; v.readX = 1100; v.X = [&](int i) { return (double)((i - v.first) * 7 + 4); }; v.textW = [](const std::string& s) { return (int)s.size() * 6; };
        const std::vector<sot::Prim> L = sot::layout(B, T, v, -1, 0.25);
        bool inside = true, signs = true, noOverlap = true; int bars = 0, labels = 0; std::vector<sot::Prim> lb, br; const int y0 = (v.t + v.b) / 2;
        for (const sot::Prim& p : L) { inside = inside && p.x0 >= v.l && p.x1 <= v.r && p.y0 >= v.t && p.y1 <= v.b;
            if (p.fill && (p.col == sot::C_UPB || p.col == sot::C_DNB)) { ++bars; br.push_back(p); signs = signs && (p.col == sot::C_UPB ? p.y1 == y0 && p.y0 < y0 : p.y0 == y0 && p.y1 > y0); }
            if (!p.fill && p.text.size() && p.text.back() == 'x') { ++labels; lb.push_back(p); } }
        auto hit = [](const sot::Prim& a, const sot::Prim& b) { return a.x0 <= b.x1 && b.x0 <= a.x1 && a.y0 <= b.y1 && b.y0 <= a.y1; };
        for (size_t i = 0; i < lb.size(); ++i) { for (size_t j = i + 1; j < lb.size(); ++j) if (hit(lb[i], lb[j])) noOverlap = false; for (const sot::Prim& b : br) if (hit(lb[i], b)) noOverlap = false; }
        ok(inside && bars > 0, f + " everything inside the pane (" + std::to_string(bars) + " bars)");
        ok(signs, f + " up bars above the zero line, down below");
        { int zl = 0; size_t zi = L.size(), fb = L.size(); for (size_t i = 0; i < L.size(); ++i) { const sot::Prim& p = L[i]; if (p.fill && p.col == sot::C_ZERO) { ++zl; zi = i; if (!(p.y0 == y0 && p.y1 == y0 && p.x0 == v.l && p.x1 == v.r)) zl += 100; } if (p.fill && (p.col == sot::C_UPB || p.col == sot::C_DNB) && fb == L.size()) fb = i; }
          ok(zl == 1 && zi < fb, f + " (1.0.1) one grey zero line across the pane at the zero, drawn under the bars"); }
        ok(labels == 0 && noOverlap, f + " (1.0.2) no ratio labels on the bars (" + std::to_string(labels) + ")");
        // (review) his pane: about 100 px high, 22 px candles - the tallest visible thrust keeps its label; the box clear of the bars when there is room
        { sot::View h = v; h.b = 100; h.bw = 22; h.first = n - 50; h.last = n - 1; h.X = [&](int i) { return (double)((i - h.first) * 22 + 11); }; h.readX = 50 * 22 + 20; h.r = h.readX + 400;
          const std::vector<sot::Prim> Q = sot::layout(B, T, h, -1, 0.25); int want = 0, got = 0; double big = 0; int bigBar = -1;
          for (const sot::Th& t : T) if (t.bar >= h.first && t.bar <= h.last) { if (t.prev > 0) ++want; if (std::fabs(t.pts) > big) { big = std::fabs(t.pts); bigBar = t.bar; } }
          std::vector<sot::Prim> bx, bb2, tl; for (const sot::Prim& p : Q) { if (p.fill && (p.col == sot::C_UPB || p.col == sot::C_DNB)) bb2.push_back(p); else if (p.fill && (p.col == sot::C_BOXBG)) bx.push_back(p); else if (!p.fill && p.text.size() && p.text.back() == 'x') { ++got; tl.push_back(p); } }
          bool bigLbl = false; const sot::Th* bt = nullptr; for (const sot::Th& t : T) if (t.bar == bigBar) bt = &t;
          if (bt && bt->prev > 0) { const int bxm = (int)h.X(bigBar); for (const sot::Prim& p : tl) if (std::abs((p.x0 + p.x1) / 2 - bxm) < 40) bigLbl = true; } else bigLbl = true;
          bool clear = !bx.empty(); for (const sot::Prim& b : bb2) if (hit(bx[0], b)) clear = false;
          (void)want; (void)bigLbl; ok(got == 0, f + " (1.0.2) 100 px pane: no ratio labels (" + std::to_string(got) + ")");
          ok(clear, f + " the box clear of the bars when there is room right of the last candle"); }
        // (7) (1.1.0) Momentum 40, 3-candle simple average, on its own scale sharing the zero line
        { const std::vector<double> M = sot::momentum(B);
          bool val = (int)M.size() == n; int nan0 = 0; for (int i = 0; i < n && i < 42; ++i) if (!std::isfinite(M[(size_t)i])) ++nan0;
          for (int i = 42; val && i < n; ++i) { const double want = ((B[(size_t)i].c - B[(size_t)i - 40].c) + (B[(size_t)i - 1].c - B[(size_t)i - 41].c) + (B[(size_t)i - 2].c - B[(size_t)i - 42].c)) / 3.0;
              val = std::fabs(M[(size_t)i] - want) < 1e-9; }
          ok(val && nan0 == 42, f + " (1.1.0) momentum = (close - close 40 back), 3-candle simple average; none on the first 42 candles");
          const std::vector<sot::Prim> Lm = sot::layout(B, T, v, -1, 0.25, &M);
          int segs = 0, mi = -1, fb = -1, ins = 1, topY = 1 << 30, botY = -(1 << 30); size_t idx = 0; std::string lab; sot::Prim lp;
          double mm = 0; for (int i = v.first; i <= v.last; ++i) if (std::isfinite(M[(size_t)i])) mm = std::max(mm, std::fabs(M[(size_t)i]));
          for (const sot::Prim& p : Lm) { if (p.line) { ++segs; if (mi < 0) mi = (int)idx; ins &= p.x0 >= v.l && p.x1 <= v.r && p.y0 >= v.t && p.y1 <= v.b && p.col == sot::C_MOM && p.w == 2;
              topY = std::min(topY, std::min(p.y0, p.y1)); botY = std::max(botY, std::max(p.y0, p.y1)); }
            if (p.fill && (p.col == sot::C_UPB || p.col == sot::C_DNB) && fb < 0) fb = (int)idx;
            if (!p.fill && !p.line && p.text.rfind("Mom 40 (3) ", 0) == 0) { lab = p.text; lp = p; } ++idx; }
          int cnt = 0; for (int i = v.first; i <= v.last; ++i) if (i > 0 && std::isfinite(M[(size_t)i]) && std::isfinite(M[(size_t)i - 1]) && i - 1 >= v.first) ++cnt;
          ok(segs == cnt && segs > 0 && ins, f + " (1.1.0) one dark grey 2 px segment per pair of visible candles, inside the pane (" + std::to_string(segs) + ")");
          ok(fb < 0 || mi < fb, f + " (1.1.0) the line is drawn under the bars");
          const int half = (v.b - v.t) / 2 - 4; ok(topY >= y0 - half - 1 && botY <= y0 + half + 1 && (topY <= y0 - half + 1 || botY >= y0 + half - 1), f + " (1.1.0) own scale: the biggest visible value reaches the edge less 4 px");
          const double lastV = M[(size_t)v.last]; char want[64]; std::snprintf(want, sizeof want, "Mom 40 (3) %s%.2f", lastV > 0 ? "+" : "", lastV);
          ok(lab == want && lp.x1 <= (int)v.X(v.last), f + " (1.1.0) the last value, left of the last candle (" + lab + " / " + want + ")");
          // (review) the label never touches a SOT bar, a Momentum segment or the box - every window end, a 100 px pane, 8 px candles, live edge and scrolled back
          { auto touch = [](const sot::Prim& lb, const std::vector<sot::Prim>& Q) {
                for (const sot::Prim& q : Q) {
                    if (q.fill && (q.col == sot::C_UPB || q.col == sot::C_DNB || q.col == sot::C_BOXBG)) { if (lb.x0 <= q.x1 && lb.x1 >= q.x0 && lb.y0 <= q.y1 && lb.y1 >= q.y0) return true; }
                    else if (q.line) { const int sx0 = std::min(q.x0, q.x1), sx1 = std::max(q.x0, q.x1); const int o0 = std::max(sx0, lb.x0), o1 = std::min(sx1, lb.x1); if (o0 > o1) continue;
                        double ya, yb; if (q.x1 == q.x0) { ya = q.y0; yb = q.y1; } else { const double k = (double)(q.y1 - q.y0) / (q.x1 - q.x0); ya = q.y0 + k * (o0 - q.x0); yb = q.y0 + k * (o1 - q.x0); }
                        if (std::max(ya, yb) >= lb.y0 && std::min(ya, yb) <= lb.y1) return true; } }
                return false; };
            int wins = 0, shown = 0, bad = 0;
            for (int scrolled = 0; scrolled < 2; ++scrolled) for (int e = 160; e < n; e += 3) {
                sot::View w; w.l = 0; w.t = 0; w.b = 100; w.bw = 8; w.first = e - 120; w.last = e; w.X = [&w](int i) { return (double)((i - w.first) * 8 + 4); };
                w.textW = [](const std::string& s) { return (int)s.size() * 6; }; w.readX = (int)w.X(e) + 20; w.r = scrolled ? (int)w.X(e) + 40 : w.readX + 350;
                const std::vector<sot::Bar> Bw(B.begin(), B.begin() + e + 1); const std::vector<sot::Th> Tw = sot::thrusts(sot::pivots(Bw, true)); const std::vector<double> Mw = sot::momentum(Bw);
                const std::vector<sot::Prim> Q = sot::layout(Bw, Tw, w, -1, 0.25, &Mw); ++wins;
                for (const sot::Prim& q : Q) if (!q.fill && !q.line && q.text.rfind("Mom 40 (3) ", 0) == 0) { ++shown; if (touch(q, Q)) ++bad; } }
            ok(bad == 0 && shown * 2 > wins, f + " (review) the label touches nothing (" + std::to_string(bad) + " bad), shown in " + std::to_string(shown) + " of " + std::to_string(wins) + " windows"); }
          // (review) a pane that does not start at y 0: the line inside it, zero on the pane's middle
          { sot::View w = v; w.t = 300; w.b = 460; const std::vector<sot::Prim> Q = sot::layout(B, T, w, -1, 0.25, &M); bool in = true; int nl = 0;
            for (const sot::Prim& q : Q) if (q.line) { ++nl; in = in && q.y0 >= w.t && q.y0 <= w.b && q.y1 >= w.t && q.y1 <= w.b; }
            std::vector<double> Z0(n, 0.0); bool mid = true; for (const sot::Prim& q : sot::layout(B, T, w, -1, 0.25, &Z0)) if (q.line) mid = mid && q.y0 == 380 && q.y1 == 380;
            ok(in && nl > 0, f + " (review) pane at y 300-460: the line inside it"); ok(mid, f + " (review) zero momentum on that pane's zero line"); }
          // (review) zoomed out (0.3 px per candle): candles in one pixel column merge - at most 2 segments per column
          { sot::View w = v; w.first = 0; w.last = n - 1; w.X = [](int i) { return (double)(4 + i * 0.3); }; w.readX = (int)w.X(n - 1) + 20; w.r = w.readX + 350;
            const std::vector<sot::Prim> Q = sot::layout(B, T, w, -1, 0.25, &M); int nl = 0; for (const sot::Prim& q : Q) if (q.line) ++nl;
            const int cols = (int)w.X(n - 1) - (int)w.X(42) + 1;
            ok(nl > 0 && nl <= 2 * cols, f + " (review) zoomed out: " + std::to_string(nl) + " segments for " + std::to_string(cols) + " pixel columns (" + std::to_string(n - 42) + " candles)"); }
          // (review) the value text: to the tick, no '+0.00' / '-0.00'
          ok(sot::fmtMom(0.001, 0.25) == "0.00" && sot::fmtMom(-0.004, 0.01) == "0.00" && sot::fmtMom(1.5, 0.25) == "+1.50" && sot::fmtMom(-39.1666, 0.25) == "-39.17", f + " (review) fmtMom signs");
          // (review) a broken (0) close is no value - no full-price spike
          { std::vector<sot::Bar> Bz = B; Bz[10].c = 0; const std::vector<double> Mz = sot::momentum(Bz); bool nn = !std::isfinite(Mz[50]) && !std::isfinite(Mz[52]) && std::isfinite(Mz[53]);
            ok(nn, f + " (review) a broken close: no momentum on the candles that use it"); }
          // zero momentum sits on the zero line; the sign follows the side
          std::vector<double> Z(n, 0.0); Z[(size_t)v.last] = 5; Z[(size_t)v.last - 1] = -5; const std::vector<sot::Prim> Lz = sot::layout(B, T, v, -1, 0.25, &Z);
          bool zr = true; int sgn = 0; for (const sot::Prim& p : Lz) if (p.line) { if (p.x1 < (int)v.X(v.last - 2)) zr &= p.y0 == y0 && p.y1 == y0; if (p.x1 == (int)std::lround(v.X(v.last))) sgn = (p.y1 < y0 ? 1 : 0) + (p.y0 > y0 ? 2 : 0); }
          ok(zr && sgn == 3, f + " (1.1.0) zero on the zero line; +5 above it, -5 below");
          // the status line
          const std::string st = sot::statusText("SOT 1.1.0", "ES", "ESH7", 180, B, P, T, 0.25, &M);
          ok(st.find("MOM,close - close 40 candles back, 3-candle simple average,") != std::string::npos, f + " (1.1.0) status MOM line");
          // too few candles: no line, no label, no crash
          std::vector<sot::Bar> Sh(B.begin(), B.begin() + 30); const std::vector<double> Ms = sot::momentum(Sh); sot::View vs = v; vs.first = 0; vs.last = 29;
          int sl = 0; for (const sot::Prim& p : sot::layout(Sh, sot::thrusts(sot::pivots(Sh, true)), vs, -1, 0.25, &Ms)) if (p.line || p.text.rfind("Mom", 0) == 0) ++sl;
          ok(sl == 0, f + " (1.1.0) under 43 candles: no momentum drawn");
          // a momentum vector of the wrong size is ignored
          std::vector<double> bad(5, 1.0); int bl = 0; for (const sot::Prim& p : sot::layout(B, T, v, -1, 0.25, &bad)) if (p.line) ++bl; ok(bl == 0, f + " (1.1.0) a wrong-size momentum is ignored"); }
        // (6) the box
        const sot::Th* lastT = &T.back(); const std::vector<std::pair<std::string, unsigned> > b0 = sot::boxRows(B, T, -1, 0.25);
        ok(b0.size() == 2 && b0[0].first.find(lastT->side > 0 ? "Up thrust" : "Down thrust") == 0 && b0[0].first.find("SOT") == std::string::npos, f + " box: the latest thrust, no title row");
        ok(b0.size() == 2 && (b0[1].first.rfind("Shortening", 0) == 0 || b0[1].first.rfind("Lengthening", 0) == 0 || b0[1].first.rfind("First", 0) == 0) && b0[1].first.find('x') == std::string::npos, f + " box line 2 = the conclusion, no ratio number");
        const sot::Th& mid = T[T.size() / 2]; const std::vector<std::pair<std::string, unsigned> > b1 = sot::boxRows(B, T, mid.bar + 1, 0.25);
        const sot::Th* expect = nullptr; for (const sot::Th& t : T) if (t.bar <= mid.bar + 1) expect = &t;
        ok(b1.size() == 2 && b1[0].first.find(sot::clock12(B[(size_t)expect->bar].t)) != std::string::npos, f + " box: the latest thrust at or before the hovered candle");
        const std::vector<std::pair<std::string, unsigned> > b2 = sot::boxRows(B, T, 0, 0.25); ok(b2.size() == 1 && b2[0].first == "No thrust yet", f + " box before any thrust");
        const std::vector<std::pair<std::string, unsigned> > b3 = sot::boxRows(B, T, -2, 0.25); ok(b3.size() == 1 && b3[0].first == "No thrust yet", f + " box: a candle older than the ones kept");
    }
    // small cases
    ok(sot::pivots(std::vector<sot::Bar>(1)).empty(), "one candle: nothing");
    ok(sot::thrusts(std::vector<sot::Piv>()).empty(), "no pivots: nothing");
    ok(sot::clock12(10 * 3600 + 24 * 60) == "10:24 AM" && sot::clock12(12 * 3600) == "12:00 PM" && sot::clock12(0) == "12:00 AM", "12-hour clock");
    ok(sot::fmtPts(2.25, 0.25) == "2.25" && sot::fmtPts(0.0123, 0.0005) == "0.0123" && sot::fmtPts(3, 1) == "3", "price decimals from the tick");
    // (review) IRT hands the tick as a FLOAT: CL 0.01, GC 0.1, HG / 6E 0.0005, NG 0.001, ES 0.25, NQ 0.25
    { const float tk[6] = { 0.01f, 0.1f, 0.0005f, 0.001f, 0.25f, 1.0f }; const int dd[6] = { 2, 1, 4, 3, 2, 0 }; const double ex[6] = { 0.01, 0.1, 0.0005, 0.001, 0.25, 1.0 }; bool g = true;
      for (int k = 0; k < 6; ++k) g = g && sot::decimalsFor((double)tk[k]) == dd[k] && sot::cleanTick((double)tk[k]) == ex[k];
      ok(g, "float ticks: decimals and the snapped tick");
      const double cl = sot::cleanTick((double)0.01f); ok(sot::fmtPts((double)58.63f, cl) == "58.63" && sot::fmtPts((double)4321.1f, sot::cleanTick((double)0.1f)) == "4321.1" && sot::fmtPts((double)0.0645833f, sot::cleanTick((double)0.0005f)) == "0.0646", "float prices print to the tick's decimals"); }
    ok(sot::fmtX(0.04) == "0.04x" && sot::fmtX(0.6) == "0.6x" && sot::fmtX(12.3) == "12x", "ratio formats");
    // (review) strict beyond: a pivot equal to the higher of the 2 before it is no thrust; equal highs: the first one is the pivot
    { auto mk = [](std::vector<double> h, std::vector<double> l) { std::vector<sot::Bar> B; for (size_t i = 0; i < h.size(); ++i) { sot::Bar b; b.t = 36000 + (long long)i * 180; b.h = h[i]; b.l = l[i]; b.o = b.c = (h[i] + l[i]) / 2; B.push_back(b); } return B; };
      // three swings up to 10, 12, then 12 again (equal to the higher of the 2 before) -> no thrust on the third
      const std::vector<sot::Bar> B = mk({ 5, 7, 10, 8, 6, 5, 8, 12, 9, 7, 6, 9, 12, 9, 7, 6, 5 }, { 4, 6, 9, 7, 5, 4, 7, 11, 8, 6, 5, 8, 11, 8, 6, 5, 4 });
      const std::vector<sot::Th> T = sot::thrusts(sot::pivots(B, true)); bool none = true; for (const sot::Th& t : T) if (t.side > 0 && t.bar == 12) none = false;
      ok(none, "a pivot equal to the higher of the 2 before it: no thrust (strict >)");
      const std::vector<sot::Bar> E = mk({ 5, 7, 9, 9, 8, 6, 5, 4 }, { 4, 6, 8, 8, 7, 5, 4, 3 }); const std::vector<sot::Piv> PE = sot::pivots(E, false);
      ok(!PE.empty() && PE[0].side == 1 && PE[0].bar == 2, "equal highs: the first is the pivot (as swd::pivots / Price Wave)"); }
    // (review) the session: the first thrust after 17:00 CT has no ratio
    { std::vector<sot::Th> T; sot::Piv a; std::vector<sot::Piv> P; double px[6] = { 10, 11, 13, 9, 10, 15 }; long long tt[6] = { 50000, 52000, 54000, 70000, 72000, 75000 };
      for (int i = 0; i < 6; ++i) { a.bar = i; a.side = 1; a.px = px[i]; a.t = tt[i]; P.push_back(a); }   // up pivots only: 13 beyond 10/11 (prev none), 15 beyond 9/10 after 17:00 (70000 s = 7:26 PM, the next session)
      T = sot::thrusts(P); bool g = T.size() == 2 && T[0].prev == 0 && T[1].prev == 0; ok(g, "the first thrust of a new session has no previous thrust (" + std::to_string(T.size()) + ")"); }
    std::printf("t_sot: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
