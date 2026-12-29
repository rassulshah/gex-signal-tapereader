// t_simple2160.cpp - Price Wave 2.16.0, the simple rules (Rassul 2026-12-23 13:34 CT "lets simplify the rules to something like this green bar High above the last confirmed ZigZag
// swing high. A wick through does count. bullish breakouts require to be above vwap and vice versa / Its range is bigger than the candle before it. / One BO per swing high. / In the
// case of a reversal from a key level , it doenst need to be above vwap and it is labeled CBO instead of BO", 13:38 "simplify for Rly also"). Replaces the BO / Rly checks of
// t_brk2003, t_cbo2130 and t_lvl2133 (the hourly colour, the close through the swing, the 1.8x exception).
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
// (2026-12-26, Price Wave 2.24.0) no Buy / Sell badge, dot or painted candle in the code any more
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include "leg_ref.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <tuple>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static std::vector<swc::Bar> bars(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
typedef std::tuple<int, int, double, bool, std::string> Sig;   // bar, side, the swing, CBO, the swept level
static std::set<Sig> set(const std::vector<swc::BrkSig>& S) { std::set<Sig> o; for (const auto& g : S) o.insert(std::make_tuple(g.bar, g.dir, g.piv, g.cbo, g.swept)); return o; }
// straight from his words, every candle against every swing and every turn, no shortcuts
static std::set<Sig> ref(const swc::Engine& E) {
    std::set<Sig> o; const aln::Tl HR = swc::hrTimelineOf(E); const swc::Engine V = swc::liveView(E, nullptr); const int n = (int)E.B.size(); std::set<int> used; std::map<int, int> turn = { { 1, -1 }, { -1, -1 } };
    for (int i = 1; i < n; ++i) { const auto& b = E.B[(size_t)i]; const auto& p = E.B[(size_t)i - 1]; const int d = b.c > b.o ? 1 : b.c < b.o ? -1 : 0; if (!d || E.cls[(size_t)i].sess != E.cls[(size_t)i - 1].sess) continue;
        int k = -1, kc = -1; for (int j = 0; j < (int)E.W.size(); ++j) { const auto& w = E.W[(size_t)j]; if (w.live || w.dir != d || w.conf < 0 || w.conf > i - 1) continue; if (w.conf >= kc) { kc = w.conf; k = j; } }   // the last confirmed swing of that side
        if (k < 0 || used.count(k)) continue; const auto& w = E.W[(size_t)k]; const double L = d > 0 ? E.B[(size_t)w.e].h : E.B[(size_t)w.e].l;
        if (E.cls[(size_t)w.e].sess != E.cls[(size_t)i].sess && b.t - E.B[(size_t)w.e].t >= swc::BRK_PIV_AGE) continue;
        const bool over = d > 0 ? b.h > L : b.l < L, bigger = b.h - b.l > p.h - p.l;
        if (!over || !bigger) continue;
        int org = -1; std::string lv; for (int j = k; j < (int)V.W.size(); ++j) { swc::Wave q = V.W[(size_t)j]; if (q.s < 0 || q.s >= i) continue;
            if (q.dir != d) { if (q.e < i) continue; int lo = q.s + 1; for (int a = q.s + 1; a <= i; ++a) if (d > 0 ? E.B[(size_t)a].l < E.B[(size_t)lo].l : E.B[(size_t)a].h > E.B[(size_t)lo].h) lo = a; if (lo >= i) continue; q.dir = d; q.s = lo; q.e = i + 1; q.conf = i; }   // the leg against it had not ended yet
            if (q.e > i) { double x = d > 0 ? -1e300 : 1e300; for (int a = q.s + 1; a <= i; ++a) { const double y = d > 0 ? E.B[(size_t)a].h : E.B[(size_t)a].l; if (d > 0 ? y > x : y < x) { x = y; q.e = a; } } }
            q.conf = q.conf < 0 ? i : std::min(q.conf, i); const swc::Wave& q0 = V.W[(size_t)j]; const int leg = q0.dir != d ? q0.s : j > 0 ? V.W[(size_t)j - 1].s : -1;   // (2.39.0) the leg into this turn
            bool fail = false; for (int a = q.s + 1; a <= i; ++a) if (d > 0 ? E.B[(size_t)a].l < E.B[(size_t)q.s].l : E.B[(size_t)a].h > E.B[(size_t)q.s].h) fail = true; if (fail) continue; { std::stringstream ss(V.sweptBy(q, -1, true)); std::string t, o2; while (std::getline(ss, t, '/')) if (t != "PHL" && t != "PHH" && t.size() != 2) o2 += (o2.empty() ? "" : "/") + t; q.lv = o2; }   /* (2.41.0, 09:20 CT "should not be prhh or prhl", "a key level like session overnight daily weekly") nor S1 S2 R1 R2 */ if (!q.lv.empty() && !swc::cobKey(q).empty()) { org = q.s; lv = swc::cobKey(q); } }
        const bool first = org >= 0 && org != turn[d]; int stop = n; for (const auto& z : E.W) if (!z.live && z.dir == d && z.conf > i) stop = std::min(stop, z.conf);   // (2.37.0, Rassul 2026-12-27 05:43 CT) "the cbo has to close above or there needs to be a green bar that closes above in the same wave"
        bool closed = d * (b.c - L) > 0; for (int a = i + 1; a < stop && !closed; ++a) closed = d * (E.B[(size_t)a].c - L) > 0 && d * (E.B[(size_t)a].c - E.B[(size_t)a].o) > 0;
        int dd = 0, dh = 0; swc::dhAt(E, i, dd, dh); const bool cbo = first && closed && (!E.dayGate || dd == d); const int tOrg = org;   // (2.39.0, Rassul 2026-12-28 07:52 CT) the daily chip its way; was: (2.22.0, Rassul 2026-12-25 20:42 CT) the first breakout after a sweep = a CBO / CBD whatever the daily says. was: (2.19.1, 18:48 CT "take it off Boand BD") the daily chip its way: a CBO / CBD only; (2.21.0, 20:23 CT "modify rule 5 to include It's the first breakout after that sweep") without it: a BO / BD
        if (first && closed) turn[d] = org;   // that turn has had its break, CBO or not
        const double vw = E.VW[(size_t)i]; if (!cbo && !first && !(vw > 0 && (d > 0 ? b.c > vw : b.c < vw)) && swc::ltfAt(E, i) != d) continue;   // (2.42.0, Rassul 2026-12-28 09:46 CT) or a sweep like the CBO;    // (2.17.0) the VWAP or the hourly colour
        used.insert(k); if (cbo) turn[d] = org; (void)tOrg; o.insert(std::make_tuple(i, d, L, cbo, cbo ? lv : std::string())); }
    return o; }
int main() {
    setvbuf(stdout, NULL, _IONBF, 0);
    chk(std::string(swc::VERSION) == "2.58.1", std::string("Price Wave ") + swc::VERSION);
    struct Fx { const char* f; const char* m; double tick; } FX[4] = { { "es3m_align_1211.txt", "ES", 0.25 }, { "eu3m_1216.txt", "EU", 0.00005 }, { "cl3m_1211_1218.txt", "CL", 0.01 }, { "hg3m_1211_1218.txt", "HG", 0.0005 } };
    int nrAll = 0, nDay = 0;
    for (const Fx& fx : FX) { const std::string M = std::string(fx.m) + ": ";
        std::vector<swc::Bar> B = bars(fx.f); if (B.size() > 4500) B.erase(B.begin(), B.end() - 4500); swc::Engine E; E.setMarket(fx.m, fx.tick, 180); for (const auto& b : B) E.addBar(b);
        {   // (2.17.9, Rassul 2026-12-24 10:18 CT "the starting point will be the dly rotaion chip") with the daily first: the same rules, only the candles with the daily chip their way
            const swc::Engine Q = swc::liveView(E, nullptr); const auto R1 = ref(E), G1 = set(Q.brk); int against = 0; int boAg = 0; std::set<std::pair<int, int> > bG, bN; for (const auto& g : Q.brk) { int a = 0, h3 = 0; swc::dhAt(E, g.bar, a, h3); if (g.cbo) against += a != g.dir; else { boAg += a != g.dir; bG.insert(std::make_pair(g.bar, g.dir)); } }
            {   // (2.39.0) a CBO / CBD only with the daily chip; one without it is a BO / BD (its own rule) or nothing; every other BO / BD the same
                swc::Engine N = E; N.dayGate = false; int cN = 0, cG = 0, lost = 0; std::set<std::pair<int, int> > cS; for (const auto& g : swc::liveView(N, nullptr).brk) { if (g.cbo) { ++cN; cS.insert(std::make_pair(g.bar, g.dir)); } else bN.insert(std::make_pair(g.bar, g.dir)); }
                for (const auto& g : Q.brk) cG += g.cbo; for (const auto& x : bN) lost += !bG.count(x); int odd = 0; for (const auto& x : bG) odd += !bN.count(x) && !cS.count(x);
                chk(against == 0 && cG <= cN && boAg > 0 && odd <= 3 && lost <= 3, M + "(2.39.0) no CBO / CBD against the daily chip: " + std::to_string(cG) + " of " + std::to_string(cN) + "; BO / BD " + std::to_string(bG.size()) + " (" + std::to_string(boAg) + " not with it), " + std::to_string(odd) + " new, " + std::to_string(lost) + " gone"); }
            against = 0; for (const auto& w : Q.W) if (w.cob) { int a = 0, h3 = 0; swc::dhAt(E, w.conf, a, h3); against += a != w.dir; }
            nDay += (int)G1.size(); chk(G1 == R1 && against == 0, M + "with the daily chip: " + std::to_string(G1.size()) + " breakouts = his words, " + std::to_string(against) + " Cobs against it"); }
        E.dayGate = false;   // the rest: the other rules on their own (the files hold about 10 days, the first 8 have no daily chip yet)
        const swc::Engine T = swc::liveView(E, nullptr); const auto R = ref(E), G = set(T.brk); int cbo = 0, wick = 0, under = 0; for (const auto& g : T.brk) { const auto& b = E.B[(size_t)g.bar]; cbo += g.cbo; wick += g.dir > 0 ? b.c <= g.piv : b.c >= g.piv; under += g.cbo && (g.dir > 0 ? b.c < E.VW[(size_t)g.bar] : b.c > E.VW[(size_t)g.bar]); }
        chk(B.size() > 2000 && G.size() > 40 && G == R && set(swc::brkSignals(E)) == R, M + "the breakouts = his words (" + std::to_string(G.size()) + ", reference " + std::to_string(R.size()) + ")");
        chk(cbo > 0 && wick > 0 && under > 0, M + std::to_string(cbo) + " CBO / CBD (" + std::to_string(under) + " on the other side of the VWAP), " + std::to_string(wick) + " by a wick only");
        const aln::Tl HRT = swc::hrTimelineOf(E); int byHr = 0; for (const auto& g : T.brk) { const auto& b = E.B[(size_t)g.bar]; const double vw = E.VW[(size_t)g.bar]; byHr += !g.cbo && !(vw > 0 && (g.dir > 0 ? b.c > vw : b.c < vw)); } chk(byHr > 0, M + std::to_string(byHr) + " BO / BD on the wrong side of the VWAP with the hourly colour (2.17.0)");
        std::set<std::pair<int, int> > piv, org; int twice = 0, bad = 0, bySw = 0; for (const auto& g : T.brk) { if (!piv.insert(std::make_pair(g.pivBar, g.dir)).second) ++twice; if (g.cbo && !org.insert(std::make_pair(g.org, g.dir)).second) ++twice;
            const auto& b = E.B[(size_t)g.bar]; const double vw = E.VW[(size_t)g.bar]; if (!(g.dir > 0 ? b.c > b.o : b.c < b.o) || g.pivBar >= g.bar || g.cbo != !g.swept.empty() || !(g.th >= 0)) ++bad; bySw += !g.cbo && !(g.dir > 0 ? b.c > vw : b.c < vw) && swc::ltfAt(E, g.bar) != g.dir; }   // (2.42.0) by the sweep alone: held to the rule by the reference above
        chk(twice == 0 && bad == 0 && bySw * 5 < (int)T.brk.size(), M + "one per swing, one CBO per turn; green over / red under; a BO above the VWAP, with a green hourly or after a sweep (" + std::to_string(bySw) + " by the sweep alone; BD: the mirror); a CBO names its level");
        {   // (review 4) an overnight breakout's level is the same before and after the 8:30 open
            int dif = 0, on = 0; for (size_t c = 900; c < B.size(); c += 97) { swc::Engine P; P.dayGate = false; P.setMarket(fx.m, fx.tick, 180); for (size_t i = 0; i < c; ++i) P.addBar(B[i]); const auto L = swc::liveView(P, nullptr).brk; for (size_t z = L.size() > 4 ? L.size() - 4 : 0; z < L.size(); ++z) { ++on; if (swc::brkLabel(P, L[z]) != swc::brkLabel(E, L[z])) ++dif; } }
            chk(on > 50 && dif == 0, M + "the level named on a breakout never changes later (" + std::to_string(dif) + " of " + std::to_string(on) + ")"); }
        int rep = 0, cuts = 0; for (size_t c = 900; c < B.size(); c += B.size() / 25) { ++cuts; swc::Engine P; P.dayGate = false; P.setMarket(fx.m, fx.tick, 180); for (size_t i = 0; i < c; ++i) P.addBar(B[i]);
            std::set<Sig> a = set(swc::liveView(P, nullptr).brk), f = set(swc::liveView(P, &B[c]).brk), z; for (const auto& s : G) if (std::get<0>(s) < (int)c) z.insert(s); if (a != z || f != z) ++rep; }
        chk(rep == 0, M + "no repaint: the chart cut at " + std::to_string(cuts) + " candles shows the same ones, with the forming candle too");
        // the Rly: his rules, written again from his list; (2.17.9) rule 1 = the daily and the 4-hour chip its way at the candle that confirms it: here each day's / 4-hour candle built by hand, its colour
        // (2.18.0) by the independent legRef
        std::vector<int> cD(T.B.size(), 0), cH(T.B.size(), 0), cM(T.B.size(), 0);
        for (int z = 0; z < 3; ++z) { const long long per = z == 2 ? 3600 : 14400;   /* (2.43.0) + the hourly */ std::vector<int>& out = z == 2 ? cM : z ? cH : cD; auto key = [z, per](long long t) { if (!z) return aln::sess(t); const long long ss = aln::sess(t) * 86400 - 7 * 3600; return aln::sess(t) * 64 + (t - 1 - ss) / per; };   /* (2.17.9) 4-hour candles counted from 5 PM */ std::vector<swc::Bar> X; swc::Bar cur; long long ck = LLONG_MIN; bool cut = false;
            const long long s0 = aln::sess(T.B[0].t) * 86400 - 7 * 3600, p0 = z ? s0 + (T.B[0].t - 1 - s0) / per * per : s0; cut = T.B[0].t - 180 > p0; const long long k0 = key(T.B[0].t);
            for (size_t i = 0; i < T.B.size(); ++i) { const auto& b = T.B[i]; const long long k = key(b.t); if (cut && k == k0) continue;
                if (k != ck) { if (ck != LLONG_MIN) X.push_back(cur); ck = k; cur = b; } else { cur.h = std::max(cur.h, b.h); cur.l = std::min(cur.l, b.l); cur.c = b.c; }
                out[i] = legRef(X, &cur, z == 0); } }   // (2.18.0) the newest ZigZag leg, "-" until a close confirms it
        int dhBad = 0, dhSeen = 0; for (size_t i = 0; i < T.B.size(); ++i) { int a = 0, h3 = 0; swc::dhAt(T, (int)i, a, h3); ++dhSeen; if (a != cD[i] || h3 != cH[i] || swc::ltfAt(T, (int)i) != cM[i]) ++dhBad; }
        int nr = 0, wr = 0; for (size_t k = 2; k < T.W.size(); ++k) { const auto& w = T.W[k]; const auto& q = T.W[k - 2]; if (w.conf < swc::RLY_HI_N || w.e < 1 || q.dir != w.dir) continue; const double a = w.dir > 0 ? T.B[(size_t)w.e].h : T.B[(size_t)w.e].l, l = w.dir > 0 ? T.B[(size_t)q.e].h : T.B[(size_t)q.e].l;
            bool vw = false; for (int i = w.s + 1; i <= std::min((int)T.B.size() - 1, w.e + 2); ++i) if (T.VW[(size_t)i] > 0 && (w.dir > 0 ? T.B[(size_t)i].c > T.VW[(size_t)i] : T.B[(size_t)i].c < T.VW[(size_t)i])) vw = true;
            bool want = (w.dir > 0 ? a > l : a < l) && vw && std::round(w.dr * 10 + 1e-7) >= 10;
            const int cf = w.conf; const auto& P = T.B[(size_t)w.e]; const double Q = l, st = w.dir > 0 ? T.B[(size_t)w.s].l : T.B[(size_t)w.s].h, sz = std::fabs(a - st);
            if (cD[(size_t)cf] != w.dir || cH[(size_t)cf] != w.dir || cM[(size_t)cf] != w.dir) want = false; if (w.dir > 0 ? P.l <= Q : P.h >= Q) want = false; double xt = w.dir > 0 ? -1e300 : 1e300, tr = 0; for (int i = cf - 19; i <= cf; ++i) xt = w.dir > 0 ? std::max(xt, T.B[(size_t)i].h) : std::min(xt, T.B[(size_t)i].l); if (xt != a) want = false;
            for (int i = cf - 9; i <= cf; ++i) tr += std::max(T.B[(size_t)i].h, T.B[(size_t)i - 1].c) - std::min(T.B[(size_t)i].l, T.B[(size_t)i - 1].c); if (!(sz * 10 >= 3 * tr) || !(std::fabs(a - Q) > 0.33 * sz)) want = false; nr += w.rly; wr += want != w.rly; }
        nrAll += nr; chk(wr == 0, M + "every Rly = his seven rules (" + std::to_string(nr) + ", " + std::to_string(wr) + " different)"); chk(dhBad == 0, M + "the daily / 4-hour chips, worked out by hand: " + std::to_string(dhBad) + " of " + std::to_string(dhSeen) + " different");
        // the drawing: the hourly colour hides no Rly / BO / CBO; nothing over another badge
        const int n = (int)E.B.size(), a = n - 350; swc::View v; v.l = 0; v.t = 0; v.r = 6000; v.b = 3000; v.first = a; v.last = n - 1; v.bw = 12; v.textH = 14; double lo = 1e18, hi = -1e18; for (int i = a; i < n; ++i) { lo = std::min(lo, E.B[(size_t)i].l); hi = std::max(hi, E.B[(size_t)i].h); }
        v.X = [a](int j) { return 20.0 + (j - a) * 12.0; }; v.Y = [lo, hi](double p) { return 400.0 + (hi - p) / (hi - lo) * 2200.0; }; v.textW = [](const std::string& s) { return (int)s.size() * 7 + 2; }; v.lastX = (int)v.X(n - 1) + 6; v.gateC = [](long long, int) { return true; };
        auto draw = [&](int col, std::map<std::string, int>* by) { v.gate = [col](long long, int d) { return d == col; }; const auto P = swc::zigLayout(E, v, nullptr, &T); std::string s; for (const auto& p : P) if (p.k == 1 && (p.s == "BO" || p.s == "BD" || p.s == "CBO" || p.s == "CBD" || p.s == "Rly")) { s += p.s + "@" + std::to_string(p.x0) + " "; if (by) (*by)[p.s]++; } return s; };
        std::map<std::string, int> by; const std::string g1 = draw(1, &by), g2 = draw(-1, nullptr), g3 = draw(0, nullptr); auto cnt = [](const std::string& s) { return std::count(s.begin(), s.end(), '@'); };
        int want = 0; for (const auto& g : T.brk) if (g.bar >= a) { bool sot = false; for (const auto& w : T.W) if (w.sot && w.dir == g.dir && w.s < g.bar && g.bar <= w.e) sot = true; want += !sot; }
        const int got = by["BO"] + by["BD"] + by["CBO"] + by["CBD"];
        chk(std::abs((long)(cnt(g1) - cnt(g2))) <= 2 && std::abs((long)(cnt(g1) - cnt(g3))) <= 2 && got <= want && got >= want - 4 && want > 5, M + "drawn whatever the hourly colour: " + std::to_string(got) + " of " + std::to_string(want) + " breakouts, " + std::to_string(by["Rly"]) + " Rly");
        {   v.gate = [](long long, int) { return true; }; const auto P = swc::zigLayout(E, v, nullptr, &T); int clash = 0, side = 0; std::vector<swc::Prim> X; for (const auto& p : P) if (p.k == 1) X.push_back(p);
            for (const auto& t : X) if (t.s == "BO" || t.s == "CBO" || t.s == "BD" || t.s == "CBD") { for (const auto& q : X) if (&q != &t && q.bar != t.bar && swc::hits(t, q)) ++clash; const bool up = t.s == "BO" || t.s == "CBO"; if (up ? t.y1 > v.Y(E.B[(size_t)t.bar].h) : t.y0 < v.Y(E.B[(size_t)t.bar].l)) ++side; }
            chk(clash == 0 && side == 0, M + "no badge on another; (14:12 CT) BO / CBO over the candle, BD / CBD under it"); }
        {   // (13:55 CT) one candle, one tag: a Rly whose pivot is its own BO / CBO candle shows the BO only
            v.gate = [](long long, int) { return true; }; const auto P = swc::zigLayout(E, v, nullptr, &T); std::set<std::pair<int, int> > bo; for (const auto& g : T.brk) bo.insert(std::make_pair(g.bar, g.dir)); int same = 0, both = 0, missed = 0, shown = 0;
            for (const auto& w : T.W) { if (!w.rly || w.cob || w.e < a || w.sot) continue; const bool b = bo.count(std::make_pair(w.e, w.dir)) > 0; same += b; bool r = false; for (const auto& p : P) if (p.k == 1 && p.s == "Rly" && std::abs((p.x0 + p.x1) / 2 - (int)v.X(w.e)) <= 2 && (w.dir > 0 ? p.y1 <= v.Y(E.B[(size_t)w.e].h) : p.y0 >= v.Y(E.B[(size_t)w.e].l))) r = true; if (b && r) ++both; if (!b) { ++shown; if (!r) ++missed; } }
            chk(both == 0 && missed <= 2, M + "a Rly and a BO on one candle: the BO only (" + std::to_string(same) + "), the other Rlys drawn (" + std::to_string(shown - missed) + " of " + std::to_string(shown) + ")"); }
        v.htf = true; v.gate = [](long long, int) { return true; }; { int c = 0; for (const auto& p : swc::zigLayout(E, v, nullptr, &T)) if (p.k == 1 && (p.s == "BO" || p.s == "BD" || p.s == "CBO" || p.s == "CBD")) ++c; chk(c == 0, M + "a 3-hour chart: none"); }
        {   // (2.17.0, 15:11 CT) Buy / Sell only after a tested pullback deeper than 50% of its Rly / Cob / BO wave
            int nb = 0, bad = 0, tests = 0, shallow = 0, noGreen = 0; for (size_t j = 1; j < T.W.size(); ++j) { const auto& p = T.W[j]; const bool ts = p.tst || p.bkt || p.toi || p.tpoc || p.tlpoc; int k = -1; for (size_t i = j; i-- > 0;) { const auto& q = T.W[i]; if (!(q.rly || q.cob || q.bko)) continue; if (q.dir != p.dir) k = (int)i; if (q.dir != p.dir || !q.bko) break; } if (k < 0) continue; const auto& r = T.W[(size_t)k];
                const double X = r.dir > 0 ? T.B[(size_t)r.e].h : T.B[(size_t)r.e].l, O = r.dir > 0 ? T.B[(size_t)r.s].l : T.B[(size_t)r.s].h, Y = r.dir > 0 ? T.B[(size_t)p.e].l : T.B[(size_t)p.e].h, back = (X - Y) / (X - O); if (ts) { ++tests; shallow += back <= 0.5; }
                if (p.rev < 0) continue; ++nb; if (!ts || !(back > 0.5)) ++bad; const auto& b = T.B[(size_t)p.rev]; const auto& q = T.B[(size_t)p.rev - 1]; if (r.dir > 0 ? !(b.c > b.o) : !(b.c < b.o)) ++noGreen; else if (!(b.v >= 1.14 * q.v)) ++noGreen;   /* (2.23.0) the coloured Range bar: t_trg2230 */ }
            chk(nb > 3 && bad == 0 && noGreen == 0 && shallow > 0, M + std::to_string(nb) + " Buy / Sell, all after a test deeper than 50% on a candle of its colour with more volume than the one before (" + std::to_string(shallow) + " of " + std::to_string(tests) + " tests were shallower: none; " + std::to_string(bad) + " wrong, " + std::to_string(noGreen) + " not)"); }
        E.reset(); chk(E.brk.empty(), M + "reset clears them"); }
    // his examples: CL 12/18 the 9:24 high swept PDH, HG 12/18 the 9:09 low swept ONL (copper was under its VWAP)
    auto find = [](const char* f, const char* m, double tk, long long t0, long long t1, int d) { swc::Engine E; E.dayGate = false; E.setMarket(m, tk, 180); for (const auto& b : bars(f)) E.addBar(b); std::string s; for (const auto& g : swc::brkSignals(E)) { const long long t = E.B[(size_t)g.bar].t; if (t < t0 || t > t1 || g.dir != d) continue; const long long z = t % 86400; char c[64]; std::snprintf(c, sizeof c, "%lld:%02lld %s %s %s; ", z / 3600, z % 3600 / 60, g.cbo ? (d > 0 ? "CBO" : "CBD") : d > 0 ? "BO" : "BD", swc::brkLabel(E, g).c_str(), E.B[(size_t)g.bar].c < E.VW[(size_t)g.bar] ? "under VWAP" : "over VWAP"); s += c; } return s; };
    const std::string cl = find("cl3m_1211_1218.txt", "CL", 0.01, 1797587640 - 1800, 1797587640 + 360, -1), hg = find("hg3m_1211_1218.txt", "HG", 0.0005, 1797579900 - 720, 1797579900 + 5760 + 360, 1);
    chk(cl.find("CBD PDH") != std::string::npos, "CL 12/18: the drop from the 9:24 high reads CBD PDH (" + cl + ")"); chk(hg.find("7:45 CBO ONL") != std::string::npos && hg.find("9:21 CBO ONL") != std::string::npos, "HG 12/18 (2.47.0): the first push through ONL (7:36) reads CBO ONL at 7:45, the second, lower one (9:09) at 9:21 (" + hg + ")");
    // small made-up cases: each rule alone
    chk(nDay > 20, "breakouts with the daily first in the four files: " + std::to_string(nDay));
    chk(nrAll >= 4, "Rlys seen in the four files (the first 8 days have no daily chip yet): " + std::to_string(nrAll));
    chk(swc::rlyDr(0.95) && swc::rlyDr(1.0) && !swc::rlyDr(0.94) && !swc::rlyDr(NAN) && !swc::rlyDr(0), "(13:53 CT) 0.95 prints 1.0: a Rly; 0.94 prints 0.9: not");
    { swc::Engine E; E.setMarket("ES", 0.25, 180); chk(swc::brkSignals(E).empty() && swc::liveView(E, nullptr).brk.empty(), "no candles: none"); swc::Bar b; b.t = 1797585660; b.o = b.h = b.l = b.c = 100; b.v = 1; for (int i = 0; i < 40; ++i) { b.t += 180; E.addBar(b); } chk(swc::brkSignals(E).empty(), "flat candles: none"); }
    // the host: copper's CBO on the chart with the hourly colour red
    {   setenv("TZ", "UTC", 1); tzset(); const std::string root = "simple2160_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels"; mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755); setenv("USERPROFILE", root.c_str(), 1);
        mock::Host hg2; hg2.symbol = "HGH7"; hg2.root = "HG"; hg2.chart = "hg3m"; hg2.seconds = 180; hg2.tick = 0.0005f; hg2.barW = 8; mock::current = &hg2; for (const auto& b : bars("hg3m_1211_1218.txt")) { mock::Bar m; m.time = (unsigned long)b.t; m.open = (float)b.o; m.high = (float)b.h; m.low = (float)b.l; m.close = (float)b.c; m.volume = (unsigned long)b.v; hg2.bars.push_back(m); }
        swcTestClock = (long long)hg2.bars.back().time + 60; SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false); if (!S) { chk(false, "state"); return 1; }
        S->E.dayGate = false; S->vForce = true; x->calc(0);   // (2.17.9) the file has no daily chip yet
        int j = -1; std::string want; for (const auto& g : S->V.brk) if (g.cbo && g.dir > 0 && std::llabs(S->V.B[(size_t)g.bar].t - 1797579900LL) <= 720) { j = g.bar; want = g.swept; }
        chk(j > 0 && want == "ONL", "the chart's own live view holds it");
        if (j > 0) { hg2.visFrom = std::max(0, j + S->off - 40); hg2.visTo = std::min((int)hg2.bars.size() - 1, j + S->off + 25); float lo = 1e9f, hi = -1e9f; for (int i = hg2.visFrom; i <= hg2.visTo; ++i) { lo = std::min(lo, hg2.bars[(size_t)i].low); hi = std::max(hi, hg2.bars[(size_t)i].high); } hg2.priceBase = lo - 0.3f * (hi - lo); hg2.ppp = (float)(hg2.paneBottom - hg2.paneTop) / (1.6f * (hi - lo)); hg2.xFrom = hg2.visFrom;
            for (int c : { 1, -1 }) { aln::Tl G; G.curK = 0; G.hNow = c; S->tl1 = G; S->tl1Ok = true; S->alMs = swcSteady() + 100000; hg2.draws.clear(); x->draw(); const int xc = 50 + (j + S->off - hg2.xFrom) * hg2.barW; int y1 = -1, y2 = -1; for (const auto& d : hg2.draws) if (d.type == "text" && std::abs(d.x - xc) < 30) { if (d.text == "CBO") y1 = d.y; else if (d.text == "ONL") y2 = d.y; }
                chk(y1 >= 0 && y2 > y1, std::string("drawn with the hourly colour ") + (c > 0 ? "green" : "red") + ": CBO, ONL under it"); } }
        S->alMs = -100000; x->destroy(); delete x; }
    std::printf("t_simple2160: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
