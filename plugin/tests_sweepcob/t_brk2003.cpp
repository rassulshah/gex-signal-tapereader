// t_brk2003.cpp - Price Wave 2.0.3: the BO / BD breakout badge on the 3-minute chart (Rassul 2026-12-16 06:10-06:47 CT "the next step is to look
// for signals on the lower time frame starting with breakouts like this", "this bar is a breakdown because the htf daily and 3hr are rotating down,
// so on the 3 min , you need to mark the breakdowns"). Logic: brkSignals = an independent O(n^2) reference on two real fixtures (6E Nov 1 - Dec 16,
// ES Nov 24 - Dec 11), his 6E candle (Dec 15 5:39 PM, under the 0.2 high: BD 2.8x through the 5:30 PM low 1.08045), no repaint (every prefix
// decides the same signals); layout: only in the gate's direction, never on the 3-hour chart or without a gate, none on a candle with a B, inside
// the pane, never over another mark.
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <set>
#include <tuple>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static std::vector<swc::Bar> load(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
typedef std::tuple<int, int, double> Sig;   // bar, dir, pivot price
static std::set<Sig> ref(const swc::Engine& E) {   // straight from the words: every candle, every pivot, no shortcuts
    std::set<Sig> o; const int n = (int)E.B.size(); const bool ses = (int)E.cls.size() == n;
    std::vector<std::tuple<int, int, int, double> > pv; for (const auto& w : E.W) if (!w.live && w.e >= 0 && w.conf >= 0 && w.conf < n) pv.push_back(std::make_tuple(w.conf, w.e, w.dir > 0 ? 1 : -1, w.dir > 0 ? E.B[w.e].h : E.B[w.e].l));
    std::set<std::pair<int, int> > used;   // (pivot index, side) that already gave or lost its one chance
    for (int i = 1; i < n; ++i) { const auto& b = E.B[i]; const auto& p = E.B[i - 1];
        for (int side = -1; side <= 1; side += 2) {
            int last = -1; int lc = -1; for (int k = 0; k < (int)pv.size(); ++k) if (std::get<2>(pv[k]) == side && std::get<0>(pv[k]) <= i - 1 && std::get<0>(pv[k]) >= lc) { lc = std::get<0>(pv[k]); last = k; }
            if (last < 0 || used.count(std::make_pair(last, side))) continue;
            if (ses && E.cls[i].sess != E.cls[i - 1].sess) continue;
            if (!(b.h - b.l > p.h - p.l)) continue;
            const double px = std::get<3>(pv[last]); const int pb = std::get<1>(pv[last]), pc = std::get<0>(pv[last]);
            if (ses && E.cls[pb].sess != E.cls[i].sess && b.t - E.B[pb].t >= swc::BRK_PIV_AGE) continue;
            if (!(side < 0 ? b.c < px : b.c > px)) continue;
            used.insert(std::make_pair(last, side));
            bool earlier = false; for (int j = pc + 1; j < i; ++j) earlier = side < 0 ? E.B[j].c < px : E.B[j].c > px;   // (2.3.1) the last close before decides: a close back resets
            const double vw = E.VW[i]; const bool vwOk = !swc::BRK_VWAP || (vw > 0 && (side < 0 ? b.c < vw : b.c > vw));   // (07:24) closes beyond the Session VWAP; (2.13.0) only while BRK_VWAP
            if (!earlier && vwOk) o.insert(std::make_tuple(i, side, px)); } }
    return o; }
static std::set<Sig> got(const swc::Engine& E) { std::set<Sig> o; for (const auto& g : swc::brkSignals(E)) o.insert(std::make_tuple(g.bar, g.dir, g.piv)); return o; }
int main() {
    chk(std::string(swc::VERSION) == "2.13.4" && swc::BRK_ON, "Price Wave 2.0.3, the breakout badge on");
    struct Fx { const char* f; const char* m; double tick; } FX[2] = { { "eu3m_1216.txt", "EU", 0.00005 }, { "es3m_align_1211.txt", "ES", 0.25 } };
    for (const Fx& fx : FX) {
        const auto B = load(fx.f); swc::Engine E; E.setMarket(fx.m, fx.tick, 180); for (const auto& b : B) E.addBar(b);
        const auto G = swc::brkSignals(E); const std::set<Sig> R = ref(E), Gs = got(E);
        chk(B.size() > 2000 && G.size() > 50 && Gs == R, std::string(fx.m) + ": brkSignals = the reference (" + std::to_string(G.size()) + " signals, reference " + std::to_string(R.size()) + ")");
        int bad = 0; std::set<std::pair<double, int> > per;
        for (const auto& g : G) { const auto& b = E.B[g.bar]; const auto& p = E.B[g.bar - 1];
            if (!(b.h - b.l > p.h - p.l) || !(g.dir < 0 ? b.c < g.piv : b.c > g.piv) || g.pivBar >= g.bar || !(g.th >= 0) || (swc::BRK_VWAP && !(E.VW[g.bar] > 0 && (g.dir < 0 ? b.c < E.VW[g.bar] : b.c > E.VW[g.bar])))) ++bad;   // (2.13.0) the VWAP close only while BRK_VWAP
            if (!per.insert(std::make_pair(g.piv, g.pivBar)).second) ++bad; }
        chk(bad == 0, std::string(fx.m) + ": every signal: a bigger range than the candle before, closed through the pivot (2.13.0: no VWAP close needed), one per pivot (" + std::to_string(bad) + " bad)");
        // no repaint: the engine fed only up to a candle decides the same signals before it
        int rep = 0, cuts = 0; for (size_t cut = 600; cut < B.size(); cut += B.size() / 9) { ++cuts; swc::Engine P; P.setMarket(fx.m, fx.tick, 180); for (size_t i = 0; i < cut; ++i) P.addBar(B[i]);
            std::set<Sig> a, b; for (const auto& s : got(P)) a.insert(s); for (const auto& s : Gs) if (std::get<0>(s) < (int)cut) b.insert(s); if (a != b) ++rep; }
        chk(rep == 0, std::string(fx.m) + ": no repaint - " + std::to_string(cuts) + " prefixes decide the same signals (" + std::to_string(rep) + " differ)");
        if (std::string(fx.m) == "EU") {   // his candle: Dec 15 5:39 PM (END), the swing low 1.08045 of the 5:30 PM candle
            bool his = false; double th = 0; for (const auto& g : G) { const long long t = E.B[g.bar].t; if (g.dir < 0 && t % 86400 == 17 * 3600 + 39 * 60 && t / 86400 == 1797350400LL / 86400 && std::fabs(g.piv - 1.08045) < 0.00002) { his = true; th = g.th; } }
            chk(his && th > 2.5 && th < 3.1, "6E Dec 15 5:39 PM: BD through the 5:30 PM swing low 1.08045, Thrust " + std::to_string(th)); }
        // (06:58 "now add the other pullback tests") the BO / BD wave's pullbacks: tested as a Rly's, each remembering its breakout candle
        {   const swc::Engine T = swc::liveView(E, nullptr); int tested = 0, badT = 0;
            std::set<long long> sigT; for (const auto& g : G) sigT.insert(E.B[g.bar].t);
            for (const auto& w : T.W) if (w.bkoT) { ++tested; if (!(w.tst || w.bkt || w.toi || w.rev >= 0) || !sigT.count(w.bkoT)) ++badT; }
            int bko = 0; for (const auto& w : T.W) if (w.bko) { ++bko; if (w.rly || w.cob || w.bkoBar <= w.s || w.bkoBar > w.e) ++badT; }
            int ruleBad = 0, ruleN = 0;   // each BO / BD test by the Rly rules against the BO / BD wave it belongs to (the nearest one before it the other way)
            for (size_t j = 0; j < T.W.size(); ++j) { const auto& p = T.W[j]; if (!p.bkoT) continue;
                for (size_t k = j; k-- > 0;) { const auto& r = T.W[k]; if (r.dir == p.dir) continue; if (!r.bko || T.B[r.bkoBar].t != p.bkoT) break; ++ruleN;
                    if (!swc::inBreak(T, p, r, r.bkoBar)) ++ruleBad;
                    if ((p.tst || p.bkt) && !swc::pullOk(T, p, r)) ++ruleBad;
                    if (p.toi) { const double og = r.dir > 0 ? T.B[r.s].l : T.B[r.s].h;   // (2.3.0) a Tor may wick past the origin, never CLOSE past it
                        for (int q = r.e; q >= 0 && q <= p.e; ++q) if (r.dir > 0 ? T.B[q].c < og : T.B[q].c > og) { ++ruleBad; break; } }
                    break; } }
            chk(ruleN > 10 && ruleN <= tested && ruleBad == 0, std::string(fx.m) + ": every BO / BD test keeps the Rly test rules against its own BO / BD wave (" + std::to_string(ruleN) + " checked, " + std::to_string(ruleBad) + " break them)");
            chk(tested > 10 && bko > 50 && badT == 0, std::string(fx.m) + ": BO / BD waves " + std::to_string(bko) + ", their tested pullbacks " + std::to_string(tested) + " - each a test of a real breakout candle, never a Rly / Cob wave (" + std::to_string(badT) + " bad)");
            if (std::string(fx.m) == "EU") {   // his 5:39 PM BD: the 6:09 PM pullback = Tbo, 6:33 PM = Tor, R at 6:39 PM
                auto endAt = [&](int h, int mi) { for (int i = 0; i < (int)T.B.size(); ++i) if (T.B[i].t == 1797292800LL + h * 3600 + mi * 60) return i; return -1; };
                const int iBD = endAt(17, 39), i1 = endAt(18, 9), i2 = endAt(18, 33), iR = endAt(18, 39); bool par = false, tbo = false, tor = false, rr = false;
                for (const auto& w : T.W) { if (w.bko && w.bkoBar == iBD && w.dir < 0) par = true; if (w.e == i1 && w.bkt && w.bkoT == T.B[iBD].t) tbo = true; if (w.e == i2 && w.toi && w.bkoT == T.B[iBD].t) tor = true; if (w.rev == iR) rr = true; }
                chk(iBD > 0 && par && tbo && tor && rr, "6E Dec 15: the 5:39 PM BD wave, its 6:09 PM pullback a Tbo, 6:33 PM a Tor, the R at 6:39 PM");
                {   // (07:09 "arent these also tests ?") the 7:09 PM pullback = a 2nd Tor of the 5:39 PM BD; the 7:33 PM BD's 7:51 PM pullback = a Tst, R 7:54 PM
                    const int j1 = endAt(19, 9), iBD2 = endAt(19, 33), j2 = endAt(19, 51), iR2 = endAt(19, 54); bool tor2 = false, tst2 = false, r2 = false;
                    for (const auto& w : T.W) { if (w.e == j1 && w.toi && w.bkoT == T.B[iBD].t) tor2 = true; if (w.e == j2 && w.tst && iBD2 > 0 && w.bkoT == T.B[iBD2].t) tst2 = true; if (w.rev == iR2) r2 = true; }
                    chk(tor2 && tst2 && r2, "6E Dec 15: 7:09 PM a 2nd Tor (5:39 PM BD), 7:51 PM a Tst of the 7:33 PM BD, R 7:54 PM (an older Rly's limit does not wipe them)"); }
                swc::View v2; v2.l = 0; v2.t = 0; v2.r = 6000; v2.b = 2000; v2.first = iBD - 20; v2.last = iR + 10; v2.bw = 12; v2.textH = 14; double lo2 = 1e18, hi2 = -1e18; for (int i = v2.first; i <= v2.last; ++i) { lo2 = std::min(lo2, T.B[i].l); hi2 = std::max(hi2, T.B[i].h); }
                v2.X = [&v2](int j) { return 20.0 + (j - v2.first) * 12.0; }; v2.Y = [lo2, hi2](double p) { return 40.0 + (hi2 - p) / (hi2 - lo2) * 1900.0; }; v2.textW = [](const std::string& s) { return (int)s.size() * 7 + 2; }; v2.lastX = 100000;
                auto has = [&](const char* nm, int bar) { for (const auto& p : swc::zigLayout(E, v2, nullptr)) if (p.k == 1 && p.s == nm) { if (bar < 0) return true; const int xc = (int)std::lround(v2.X(bar)); if (std::abs((p.x0 + p.x1) / 2 - xc) <= 8) return true; } return false; };
                v2.gate = [](long long, int d) { return d < 0; };
                chk(has("BD", iBD) && has("Tbo", i1) && has("Tor", i2) && has("Sell", iR), "both down: BD, Tbo, Tor and the Sell (2.11.0, was R) drawn");
                const long long tBD = T.B[iBD].t; v2.gate = [tBD](long long t, int d) { return d < 0 && t != tBD; };
                chk(!has("BD", iBD) && !has("Tbo", i1) && !has("Tor", i2) && !has("Sell", iR) && !has("R", iR), "the BD not in sync: its tests and R are not drawn either"); }
            swc::Engine H; H.htfMode = true; H.setMarket(fx.m, fx.tick, 10800); for (int i = 0; i < 300 && i < (int)E.B.size(); ++i) H.addBar(E.B[i]);
            swc::Engine Hc = H; chk(!swc::markBko(Hc, H), std::string(fx.m) + ": a 3-hour engine never has BO / BD waves"); }
        // layout: the badge follows the gate
        const int n = (int)E.B.size(), a = n - 400; swc::View v; v.l = 0; v.t = 0; v.r = 6000; v.b = 2000; v.first = a; v.last = n - 1; v.bw = 12; v.textH = 14; v.htf = false;
        double lo = 1e18, hi = -1e18; for (int i = a; i < n; ++i) { lo = std::min(lo, E.B[i].l); hi = std::max(hi, E.B[i].h); }
        v.X = [a](int j) { return 20.0 + (j - a) * 12.0; }; v.Y = [lo, hi](double p) { return 40.0 + (hi - p) / (hi - lo) * 1900.0; }; v.textW = [](const std::string& s) { return (int)s.size() * 7 + 2; }; v.lastX = (int)v.X(n - 1) + 7;
        auto count = [&](const std::string& s) { int c = 0; for (const auto& p : swc::zigLayout(E, v, nullptr)) if (p.k == 1 && p.s == s && !p.brk) ++c; return c; };   // (2.7.2) not the Rly's break badge (also BO / BD now)
        // (2.13.2) BRK_BIG: a BO / BD whose wave is 1.8x+ shows whatever the gate - against the gate only those may be drawn
        std::set<int> big; for (const auto& g : G) if (g.bar >= a) for (const swc::Wave& w : E.W) if (w.dir == g.dir && w.s < g.bar && g.bar <= w.e) { if (w.dr >= swc::BRK_BIG_DR - 1e-9) big.insert(g.bar); break; }
        auto onBig = [&](const std::string& s) { int c = 0, off = 0; for (const auto& p : swc::zigLayout(E, v, nullptr)) if (p.k == 1 && p.s == s && !p.brk) { ++c; bool ok = false;
                for (int j : big) if (std::abs((int)std::lround(v.X(j)) - (p.x0 + p.x1) / 2) <= 8) { ok = true; break; } if (!ok) ++off; } return std::make_pair(c, off); };
        v.gate = [](long long, int d) { return d < 0; }; const int bdOnly = count("BD"); const auto boAg = onBig("BO");
        int inView = 0; for (const auto& g : G) if (g.bar >= a && g.dir < 0) ++inView;
        chk(bdOnly > 0 && boAg.second == 0 && bdOnly <= inView, std::string(fx.m) + ": daily + 3-hour down - BD (" + std::to_string(bdOnly) + " of " + std::to_string(inView) + " in view); a BO only in a 1.8x+ wave (" + std::to_string(boAg.first) + ")");
        v.gate = [](long long, int d) { return d > 0; }; { const auto bdAg = onBig("BD"); chk(count("BO") > 0 && bdAg.second == 0, std::string(fx.m) + ": both up - BO; a BD only in a 1.8x+ wave (" + std::to_string(bdAg.first) + ")"); }
        v.gate = [](long long, int) { return false; }; { const auto x1 = onBig("BO"), x2 = onBig("BD"); chk(x1.second + x2.second == 0 && x1.first + x2.first <= (int)big.size(), std::string(fx.m) + ": not in sync - only the 1.8x+ waves' (" + std::to_string(x1.first + x2.first) + " of " + std::to_string(big.size()) + ")"); }
        v.gate = nullptr; chk(count("BD") + count("BO") == 0, std::string(fx.m) + ": no Trend timeline - none");
        v.gate = [](long long, int) { return true; }; v.htf = true; chk(count("BD") + count("BO") == 0, std::string(fx.m) + ": a 3-hour chart - none"); v.htf = false;
        {   const auto P = swc::zigLayout(E, v, nullptr); int out = 0, clash = 0, onB = 0, nb = 0; std::vector<swc::Prim> boxes, texts;
            for (const auto& p : P) { if (p.k == 0) boxes.push_back(p); if (p.k == 1) texts.push_back(p); }
            { int nbk = 0, okk = 0; for (const auto& t : texts) if (t.brk) { ++nbk; if (t.s == "BO" || t.s == "BD") ++okk; }
              chk(nbk == okk, std::string(fx.m) + ": (2.7.2, Rassul 2026-12-18 06:28 CT \"b dn BD should both be BD\") the Rly break badges read BO / BD (" + std::to_string(okk) + " of " + std::to_string(nbk) + ")"); }
            for (const auto& t : texts) if ((t.s == "BD" || t.s == "BO") && !t.brk) { ++nb;
                if (t.x0 < v.l || t.y0 < v.t || t.y1 > v.b || t.x1 > v.lastX + 20) ++out;
                for (const auto& q : texts) if (&q != &t && q.bar != t.bar && swc::hits(t, q)) ++clash;
                for (const auto& q : texts) if (q.brk && q.bar == t.bar) ++onB;
                for (const auto& q : boxes) if (q.bar != t.bar && swc::hits(t, q)) ++clash; }
            {   // (2.6.2, Rassul 2026-12-17 19:36 CT "when there is a bo and a rly , only show Rly") no BO / BD badge on a candle inside a Rly wave of its
                // direction whose Rly badge is drawn; and with the rule off (no Rly drawn) the same BO / BD would show
                int inRly = 0, rlyN = 0, wouldBe = 0;
                for (const auto& f : texts) if (f.s == "Rly") for (const swc::Wave& w : E.W) if (w.e >= a && w.s >= 0 && std::abs((f.x0 + f.x1) / 2 - (int)std::lround(v.X(w.e))) <= 8) { ++rlyN;
                    for (const auto& q : texts) if (!q.brk && ((q.s == "BO" && w.dir > 0) || (q.s == "BD" && w.dir < 0)) && q.bar > w.s && q.bar <= w.e) ++inRly;
                    for (const auto& g : G) if (g.dir == w.dir && g.bar > w.s && g.bar <= w.e) ++wouldBe; }
                std::printf("  %s: %d Rly drawn, %d BO / BD signals inside them, %d BO / BD badges drawn inside them\n", fx.m, rlyN, wouldBe, inRly);
                chk(rlyN > 0 && inRly == 0, std::string(fx.m) + ": no BO / BD badge inside a drawn Rly wave of its direction"); }
            chk(nb > 0 && out == 0 && clash == 0 && onB == 0, std::string(fx.m) + ": all badges (" + std::to_string(nb) + ") inside the pane, over no other mark, none on a B candle (out " + std::to_string(out) + ", clash " + std::to_string(clash) + ", on B " + std::to_string(onB) + ")"); }
    }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0; }
