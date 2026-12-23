// t_sot2150.cpp - Price Wave 2.15.0, the SoT badge (Rassul 2026-12-22 10:44-10:50 CT "a badge that is displayed when a level is swept and the sot
// decreases and the bars high is above the prior thrust bars low and momentum is higher than the prior momentume low at the prior thrust", "the key
// level should also have had stops", "so it wasnt run before.. or this sweep is deeper", "Once you get the SoT remove Rly and Tgpoc and BO badges").
//   g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -I.. t_sot2150.cpp -o x && ./x   (from tests_sweepcob)
#include "../SweepCobLogic.h"
#include "../SotLogic.h"
#include <cstdio>
#include <fstream>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static std::vector<swc::Bar> load(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
static long long at(int h, int m) { return 1797897600LL + h * 3600 + m * 60; }   // 2026-12-22 00:00 (local seconds)
static const swc::Wave* wv(const swc::Engine& E, long long t) { for (const swc::Wave& w : E.W) if (w.e >= 0 && w.e < (int)E.B.size() && E.B[(size_t)w.e].t == t) return &w; return nullptr; }
static swc::Engine eng(const std::vector<swc::Bar>& B, size_t n) { swc::Engine E; E.setMarket("ES", 0.25, 180); for (size_t i = 0; i < n && i < B.size(); ++i) E.addBar(B[i]); return E; }
// the mirror image (high = K - low): every low rule must answer as the high rule does
static std::vector<swc::Bar> flip(const std::vector<swc::Bar>& B) { std::vector<swc::Bar> R = B; for (swc::Bar& b : R) { const swc::Bar a = b; b.o = 15000 - a.o; b.c = 15000 - a.c; b.h = 15000 - a.l; b.l = 15000 - a.h; } return R; }
static swc::View view(const swc::Engine& E, int n) { swc::View v; v.l = 0; v.r = 1600; v.t = 0; v.b = 700; v.last = (int)E.B.size() - 1; v.first = std::max(0, v.last - n + 1); v.bw = 8;
    double lo = 1e18, hi = -1e18; for (int i = v.first; i <= v.last; ++i) { lo = std::min(lo, E.B[(size_t)i].l); hi = std::max(hi, E.B[(size_t)i].h); }
    const int f = v.first; v.X = [f](int i) { return 20.0 + (i - f) * 12.0; }; v.Y = [lo, hi](double p) { return 560.0 - (p - lo) / (hi - lo) * 420.0; };
    v.textW = [](const std::string& s) { return (int)s.size() * 7; }; v.lastX = 1590; v.gate = [](long long, int) { return true; }; return v; }
static int cnt(const std::vector<swc::Prim>& P, const char* s, int bar = -1) { int n = 0; for (const swc::Prim& p : P) if (p.k == 1 && p.s == s && (bar < 0 || p.bar == bar || p.bar < 0)) ++n; return n; }
int main() {
    chk(std::string(swc::VERSION) == "2.15.3", "Price Wave 2.15.3");
    const std::vector<swc::Bar> B = load("es3m_1222.txt"); chk(B.size() == 3115, "fixture ES 3-minute Dec 13 5 PM - Dec 22 10:45 AM"); if (B.size() < 3000) return 1;
    const swc::Engine E = eng(B, B.size());
    // his example
    const swc::Wave* a = wv(E, at(10, 27)); chk(a && a->dir < 0 && a->sot && a->sotLv == "ONL", "10:27 AM low: SoT ONL");
    chk(a && std::fabs(a->th - 1.5) < 1e-9 && std::fabs(a->thRef - 7357) < 1e-9, "its thrust: 1.50 past 7357.00 (the SOT pane's box)");
    const swc::Wave* c = wv(E, at(9, 9)); chk(c && std::fabs(c->th - 16.5) < 1e-9 && !c->sot, "9:09 AM low: a shorter thrust (16.50 after 19.50) whose bar high 7364.25 is under the prior thrust bar's low 7366.25 - no SoT");
    const swc::Wave* d = wv(E, at(7, 18)); chk(d && d->th > 19 && !d->sot, "7:18 AM low: the thrust got longer - no SoT");
    // the thrusts are lsSOT's own (SotLogic.h), pivot for pivot
    {   std::vector<sot::Bar> S; for (const swc::Bar& b : B) { sot::Bar x; x.t = b.t; x.o = b.o; x.h = b.h; x.l = b.l; x.c = b.c; S.push_back(x); }
        const std::vector<sot::Th> T = sot::thrusts(sot::pivots(S, true)); const swc::Engine V = swc::liveView(E, nullptr); std::map<int, double> mine; for (const swc::Wave& w : V.W) if (w.th > 0) mine[w.e] = w.dir * w.th;
        int same = 0, off = 0; for (const sot::Th& t : T) { const auto it = mine.find(t.bar); if (it != mine.end() && std::fabs(it->second - t.pts) < 1e-9) ++same; else if (t.bar > 40) ++off; }
        chk(same > 150 && off == 0 && (int)mine.size() == same, "every thrust equals the SOT pane's (" + std::to_string(same) + " same, " + std::to_string(off) + " off, " + std::to_string(mine.size()) + " mine)");
        int mo = 0; for (int i = 32; i < (int)B.size(); i += 7) if (std::fabs(E.momAt(i) - sot::momentumAt(S, i)) > 1e-9) ++mo;
        chk(mo == 0, "Momentum = the pane's grey line"); }
    // every SoT obeys all five rules, checked here from the bars alone
    int n = 0, bad = 0; for (size_t k = 0; k < E.W.size(); ++k) { const swc::Wave& w = E.W[k]; if (!w.sot) continue; ++n; const bool dn = w.dir < 0;
        const swc::Wave* p = nullptr; for (size_t q = k; q-- > 0;) if (E.W[q].th > 0) { if (E.W[q].dir == w.dir) p = &E.W[q]; break; }   // (2.15.1) the thrust just before, either side
        const swc::Bar& x = E.B[(size_t)w.e]; bool ok = p && w.th < p->th && !w.sotLv.empty() && sot::sessionOf(E.B[(size_t)p->e].t) == sot::sessionOf(x.t);
        if (ok) { const swc::Bar& y = E.B[(size_t)p->e]; ok = dn ? x.h > y.l : x.l < y.h; double m = E.momAt(p->e); for (int i = p->e - 3; i <= p->e + 3; ++i) if (std::isfinite(E.momAt(i)) && i < w.e) m = dn ? std::min(m, E.momAt(i)) : std::max(m, E.momAt(i));
            ok = ok && (dn ? E.momAt(w.e) > m : E.momAt(w.e) < m); }
        if (!ok) ++bad; }
    chk(n >= 2 && bad == 0, "all " + std::to_string(n) + " SoTs of the 7 sessions keep the rules");
    // (2.15.1, Rassul 2026-12-23 08:18 CT, his CL 8:09 AM low) an up thrust between the two down thrusts: not consecutive, no SoT
    {   std::vector<swc::Bar> C = B; double hi = 0; int hb = -1; for (int i = c->e + 1; i < a->e; ++i) if (B[(size_t)i].h > hi) { hi = B[(size_t)i].h; hb = i; }
        double p2 = 0; int np2 = 0; for (size_t k = E.W.size(); k-- > 0 && np2 < 2;) if (E.W[k].dir > 0 && E.W[k].e < hb) { p2 = std::max(p2, B[(size_t)E.W[k].e].h); ++np2; }
        C[(size_t)hb].h = p2 + 1;   // the bounce goes 1 point past the two highs before it: a blue bar
        const swc::Engine F = eng(C, C.size()); int up = 0; for (const swc::Wave& w : F.W) if (w.dir > 0 && w.th > 0 && w.e > c->e && w.e < a->e) ++up;
        const swc::Wave* q = wv(F, at(10, 27)); chk(up == 1 && q && std::fabs(q->th - 1.5) < 1e-9 && !q->sot, "an up thrust in between: the 10:27 low keeps its thrust, no SoT"); }
    // stops: the level run before by a deeper low = no stops left. ONL 7366.25 with the low taken 2 points deeper at 9:09 -> the 10:27 low is not deeper
    {   std::vector<swc::Bar> C = B; for (swc::Bar& b : C) if (b.t == at(9, 9)) b.l = 7355.25;
        const swc::Engine F = eng(C, C.size()); const swc::Wave* q = wv(F, at(10, 27)); chk(!q || !q->sot, "10:27 not under the 9:09 low: no thrust, no SoT"); }
    {   const swc::Engine F = eng(B, B.size()); const int e = a->e, s = a->s; chk(F.sotSwept(s, e, true).find("ONL") != std::string::npos, "ONL run at 9:09, deeper at 10:27: still counts");
        std::vector<swc::Bar> C = B; for (swc::Bar& b : C) if (b.t == at(8, 45)) b.l = 7350; const swc::Engine G = eng(C, C.size());   // a deeper low after the open ran ONL (and more)
        chk(G.sotSwept(s, e, true).find("ONL") == std::string::npos, "ONL run deeper before: no stops left"); }
    // the mirror (highs) gives the same marks. PDL ... read PDH ...
    {   const swc::Engine M = eng(flip(B), B.size()); int same = 0, off = 0; for (const swc::Wave& w : E.W) if (w.th > 0) { const swc::Wave* m = wv(M, E.B[(size_t)w.e].t); if (m && m->sot == w.sot && std::fabs(m->th - w.th) < 1e-6) ++same; else ++off; }
        chk(same > 150 && off <= 2, "highs are the mirror of lows (" + std::to_string(same) + " same, " + std::to_string(off) + " off)");
        const swc::Wave* m = wv(M, at(10, 27)); chk(m && m->sot && m->sotLv == "ONH", "the mirrored 10:27 high: SoT ONH"); }
    // no repaint once the pivot is confirmed; live before that
    {   size_t i0 = 0; while (i0 < B.size() && B[i0].t < at(8, 30)) ++i0; bool ok = true; std::map<long long, bool> seen; swc::Engine F = eng(B, i0);
        for (size_t i = i0; i < B.size(); ++i) { F.addBar(B[i]); for (const swc::Wave& w : F.W) { const long long t = F.B[(size_t)w.e].t; if (seen.count(t) && seen[t] != w.sot) ok = false; seen[t] = w.sot; } }
        chk(ok, "a decided SoT never changes as candles are added"); 
        size_t k = 0; while (k < B.size() && B[k].t < at(10, 27)) ++k; const swc::Engine H = eng(B, k); const swc::Engine V = swc::liveView(H, &B[k]);   // the 10:27 candle still forming
        const swc::Wave* q = wv(V, at(10, 27)); chk(q && q->live && q->sot, "live: the SoT shows on the 10:27 candle itself, before the ZigZag turns");
        swc::Bar f = B[k]; f.l = 7339; const swc::Engine V2 = swc::liveView(H, &f); const swc::Wave* q2 = wv(V2, at(10, 27)); chk(q2 && !q2->sot && std::fabs(q2->th - 18) < 1e-9, "live: the low runs 18 past (longer than 16.50) - the SoT goes"); }
    // the badge: green under the low, its level under it; the Rly, TgPoc and BO / BD of that move not drawn, the others stay
    {   swc::Engine F = eng(B, B.size()); const swc::Wave* q = wv(F, at(10, 27)); swc::Engine V = swc::liveView(F, nullptr); size_t ki = 0; for (size_t k = 0; k < V.W.size(); ++k) if (V.B[(size_t)V.W[k].e].t == at(10, 27) && V.W[k].dir < 0) ki = k;
        V.W[ki].rly = true; for (size_t k = 0; k < V.W.size(); ++k) if (V.B[(size_t)V.W[k].e].t == at(9, 9)) { V.W[k].rly = true; V.W[k].tgp = q->e; V.W[k].tge = 1.02; }
        const swc::View v = view(V, 110); const std::vector<swc::Prim> P = swc::zigLayout(F, v, nullptr, &V);
        const swc::Prim* bx = nullptr; for (const swc::Prim& p : P) if (p.k == 0 && p.bar == q->e && p.col == swc::C_UP) bx = &p;
        chk(cnt(P, "SoT") == 1 && bx, "one SoT badge, green"); chk(bx && bx->y0 > v.Y(B[(size_t)q->e].l), "under the low");
        int rl = 0; for (const swc::Prim& p : P) if (p.k == 0 && p.col == swc::C_RLY && p.bar == q->e) ++rl;
        chk(rl == 0, "no Rly badge on the SoT's pivot"); chk(cnt(P, "TgPoc") == 0, "no TgPoc badge in the SoT's move");
        chk(cnt(P, "Rly") >= 1, "the 9:09 Rly stays");
        int inBd = 0; for (const swc::Prim& p : P) if (p.k == 1 && (p.s == "BD" || p.s == "BO") && p.bar > V.W[ki].s && p.bar <= V.W[ki].e) ++inBd; chk(inBd == 0, "no BO / BD badge in the SoT's move");
        V.W[ki].sot = false; const std::vector<swc::Prim> Q = swc::zigLayout(F, v, nullptr, &V); chk(cnt(Q, "SoT") == 0 && cnt(Q, "TgPoc") == 1 && cnt(Q, "Rly") == cnt(P, "Rly") + 1, "without the SoT they are drawn as before");
        V.W[ki].sot = true; swc::View g = v; g.gate = [](long long, int) { return false; }; chk(cnt(swc::zigLayout(F, g, nullptr, &V), "SoT") == 1, "the rotation gate does not hold it back"); }
    // (review) no room under the low: no SoT badge, and then the Rly / TgPoc / BD are not hidden either
    {   swc::Engine F = eng(B, B.size()); swc::Engine V = swc::liveView(F, nullptr); size_t ki = 0; for (size_t k = 0; k < V.W.size(); ++k) if (V.B[(size_t)V.W[k].e].t == at(10, 27) && V.W[k].dir < 0) ki = k;
        for (size_t k = 0; k < V.W.size(); ++k) if (V.B[(size_t)V.W[k].e].t == at(9, 9)) { V.W[k].rly = true; V.W[k].tgp = V.W[ki].e - 3; V.W[k].tge = 1.02; }
        swc::View v = view(V, 110); const int yl = (int)v.Y(V.B[(size_t)V.W[ki].e].l); v.b = yl + 40; const std::vector<swc::Prim> P = swc::zigLayout(F, v, nullptr, &V);
        const int sh = cnt(P, "SoT"); swc::Engine V0 = V; V0.W[ki].sot = false; const std::vector<swc::Prim> Q = swc::zigLayout(F, v, nullptr, &V0);
        chk(sh == 0 && cnt(P, "TgPoc") == cnt(Q, "TgPoc") && cnt(P, "BD") == cnt(Q, "BD") && cnt(P, "BO") == cnt(Q, "BO") && cnt(P, "Rly") == cnt(Q, "Rly"), "no room for the SoT: nothing is hidden for it"); }
    // (review) after the day session's close the session's key levels still count (gold closes 12:30 PM)
    {   swc::Engine F; F.setMarket("ES", 0.25, 180); F.closeMin = 600; for (const swc::Bar& b : B) F.addBar(b); const swc::Wave* q = wv(F, at(10, 27)); chk(q && q->sot && q->sotLv == "ONL", "a low after the day session's close: SoT ONL as well"); }
    // not on the 3-hour / 30-minute charts; the status file names it
    {   swc::Engine F; F.setMarket("ES", 0.25, 1800); for (const swc::Bar& b : B) F.addBar(b); int k = 0; for (const swc::Wave& w : F.W) if (w.sot || w.th > 0) ++k; chk(k == 0, "none on a 30-minute chart");
        const std::string st = swc::statusText(E, "ESH7"); chk(st.find("SOT," + std::to_string(at(10, 27)) + ",UP,1.5,7357,ONL\n") != std::string::npos, "status: SOT line"); }
    std::printf("t_sot2150: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
