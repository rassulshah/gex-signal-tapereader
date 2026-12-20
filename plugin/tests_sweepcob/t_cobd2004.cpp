// t_cobd2004.cpp - Price Wave 2.0.4: Cobs follow the DAILY colour alone (Rassul 2026-12-16 08:21 CT "i also want to get the cob signals right but
// i think the alignment has to be specifically with only the dly timefram rotation specifically", 08:22 "the moving avg for the dly should be red
// meaning that the last close is below the 3ma and the rotation is dn", 08:31 "cobs require the daily to be favorable"). View::gateC judges a
// Cob, its Lvp, the tests of its pullbacks, their R, its test line and its TgPoc; View::gate (daily + 3-hour) everything else.
// Logic, SDK-free, on real fixtures (ES Nov 24 - Dec 11, 6E Nov 1 - Dec 16, the ES 3-hour): the two gates PARTITION what is drawn - with gate
// open / gateC shut and gate shut / gateC open, every Cob-side and every Rly / BO-side badge, R, TgPoc and test line is drawn exactly once
// between them, the same as with no gate at all; no gateC = gateC set to gate (2.0.3 output unchanged); pullParent agrees with the tests'
// forward rule; the pane tags; AlignRead showD / Reader::showD.
#include "../SweepCobLogic.h"
#include "../AlignRead.h"
#include <cstdio>
#include <fstream>
#include <map>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static std::vector<swc::Bar> load(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
static const char* const NAMES[] = { "Cob", "Rly", "Lvp", "Pb", "Tst", "Tbo", "Tor", "Tpoc", "TLpoc", "R", "Buy", "Sell", "TgPoc" };
struct Count { std::map<std::string, int> n; int lines = 0; };
static Count count(const std::vector<swc::Prim>& P) { Count c; for (const auto& p : P) { if (p.k == 1) for (const char* nm : NAMES) if (p.s == nm) c.n[nm]++;
        if (p.k == 2 && p.thin && p.col == swc::C_RLY) ++c.lines; } return c; }
static bool same(const std::vector<swc::Prim>& a, const std::vector<swc::Prim>& b) { if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) { const auto& x = a[i]; const auto& y = b[i]; if (x.k != y.k || x.x0 != y.x0 || x.y0 != y.y0 || x.x1 != y.x1 || x.y1 != y.y1 || x.col != y.col || x.s != y.s) return false; } return true; }
static void run(const char* name, const swc::Engine& E, bool htf) {
    const swc::Engine T = swc::liveView(E, nullptr); const int n = (int)E.B.size(), a = std::max(0, n - (htf ? 300 : 1500));
    swc::View v; v.l = 0; v.t = 0; v.r = 40000; v.b = 6000; v.first = a; v.last = n - 1; v.bw = 12; v.textH = 14; v.htf = htf;
    double lo = 1e18, hi = -1e18; for (int i = a; i < n; ++i) { lo = std::min(lo, E.B[i].l); hi = std::max(hi, E.B[i].h); }
    v.X = [a](int j) { return 20.0 + (j - a) * 24.0; }; v.Y = [lo, hi](double p) { return 40.0 + (hi - p) / (hi - lo) * 5900.0; };
    v.textW = [](const std::string& s) { return (int)s.size() * 7 + 2; }; v.lastX = (int)v.X(n - 1) + 13;
    auto yes = [](long long, int) { return true; }; auto no = [](long long, int) { return false; };
    Count all = count(swc::zigLayout(E, v, nullptr));   // no gate: everything
    v.gate = no; v.gateC = yes; Count cobSide = count(swc::zigLayout(E, v, nullptr));
    v.gate = yes; v.gateC = no; Count rlySide = count(swc::zigLayout(E, v, nullptr));
    int vis = 0; for (const auto& w : T.W) if (w.cob && w.e >= a && w.e < n) ++vis;
    chk(all.n["Cob"] > 0 || vis == 0, std::string(name) + ": Cobs in view (" + std::to_string(vis) + ")");
    chk(cobSide.n["Cob"] == all.n["Cob"] && rlySide.n["Cob"] == 0, std::string(name) + ": the Cob badge follows gateC only (" + std::to_string(cobSide.n["Cob"]) + ")");
    chk(cobSide.n["Rly"] == 0 && rlySide.n["Rly"] == all.n["Rly"], std::string(name) + ": the Rly badge follows gate only (" + std::to_string(rlySide.n["Rly"]) + ")");
    chk(rlySide.n["Lvp"] == 0 && cobSide.n["Lvp"] == all.n["Lvp"], std::string(name) + ": the Lvp (a Cob's pullback) follows gateC (" + std::to_string(all.n["Lvp"]) + ")");
    int tot = 0, cobTests = 0;
    for (const char* nm : { "Pb", "Tst", "Tbo", "Tor", "Tpoc", "TLpoc", "R", "Buy", "Sell", "TgPoc" }) { tot += all.n[nm]; cobTests += cobSide.n[nm];
        chk(cobSide.n[nm] + rlySide.n[nm] == all.n[nm], std::string(name) + ": " + nm + " drawn once between the two gates (" + std::to_string(cobSide.n[nm]) + " + " + std::to_string(rlySide.n[nm]) + " = " + std::to_string(all.n[nm]) + ")"); }
    chk(tot > 0, std::string(name) + ": pullback badges in view (" + std::to_string(tot) + ", " + std::to_string(cobTests) + " of a Cob)");
    chk(cobSide.lines + rlySide.lines == all.lines && all.lines > 0, std::string(name) + ": the test lines partitioned (" + std::to_string(cobSide.lines) + " Cob + " + std::to_string(rlySide.lines) + " Rly = " + std::to_string(all.lines) + ")");
    // no gateC = gateC equal to gate: 2.0.3's output unchanged for any gate
    for (int dir = -1; dir <= 1; dir += 2) { const long long mid = E.B[(size_t)(a + (n - a) / 2)].t;
        auto g = [dir, mid](long long t, int d) { return d == (t < mid ? dir : -dir); };
        swc::View v1 = v; v1.gate = g; v1.gateC = nullptr; swc::View v2 = v; v2.gate = g; v2.gateC = g;
        chk(same(swc::zigLayout(E, v1, nullptr), swc::zigLayout(E, v2, nullptr)), std::string(name) + ": no gateC = gateC set to gate (dir " + std::to_string(dir) + ")"); }
    // pullParent: every tested pullback (not a BO / BD's) has a Rly / Cob / BO / BD parent the other way, before it; an Lvp's parent is its Cob
    int tested = 0, bad = 0, lvp = 0, lvpOk = 0;
    for (size_t k = 0; k < T.W.size(); ++k) { const swc::Wave& w = T.W[k]; const int p = swc::pullParent(T, k);
        if ((w.tst || w.bkt || w.toi || w.tpoc || w.tlpoc) && w.bkoT == 0) { ++tested; if (!(p >= 0 && (size_t)p < k && swc::parW(T.W[(size_t)p]) && T.W[(size_t)p].dir == -w.dir)) ++bad; }
        if (w.lvp) { ++lvp; if (p >= 0 && T.W[(size_t)p].cob && T.W[(size_t)p].dir == -w.dir) ++lvpOk; } }
    chk(tested > 0 && bad == 0, std::string(name) + ": every tested pullback has its parent (" + std::to_string(tested) + ", " + std::to_string(bad) + " without)");
    chk(lvpOk == lvp, std::string(name) + ": every Lvp's parent is a Cob (" + std::to_string(lvpOk) + " of " + std::to_string(lvp) + ")");
    // the pane's Cob / Lvp tags
    if (!htf) { swc::View p = v; p.gate = no; p.gateC = yes; int c1 = 0; for (const auto& q : swc::paneLayout(E, p, nullptr, nullptr)) if (q.k == 1 && q.s.rfind("Cob ", 0) == 0) ++c1;
        p.gate = yes; p.gateC = no; int c2 = 0; for (const auto& q : swc::paneLayout(E, p, nullptr, nullptr)) if (q.k == 1 && q.s.rfind("Cob ", 0) == 0) ++c2;
        chk(c1 > 0 && c2 == 0, std::string(name) + ": the pane's Cob tags follow gateC (" + std::to_string(c1) + ")"); }
}
int main() {
    chk(std::string(swc::VERSION) == "2.13.7" && std::string(aln::VERSION) == "1.5.0", "Price Wave 2.3.2, AlignRead 1.5.0");
    { const auto B = load("es3m_align_1211.txt"); swc::Engine E; E.setMarket("ES", 0.25, 180); for (const auto& b : B) E.addBar(b); run("ES 3m", E, false); }
    { const auto B = load("eu3m_1216.txt"); swc::Engine E; E.cobHH = false; /* (2.13.1) this fixture's Cobs make no higher high: the gating checks on the 2.13.0 Cob set */ E.setMarket("EU", 0.00005, 180); for (const auto& b : B) E.addBar(b); run("6E 3m", E, false); }
    { const auto B = load("es3h_1214_bars.txt"); swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, 10800); for (const auto& b : B) E.addBar(b); if (E.B.size() > 60) run("ES 3h", E, true); else chk(false, "ES 3h fixture"); }
    {   // (review H1) a Cob's pullback test after the Cob's BO wave belongs to the Cob, not the BO: ES Oct 23 - the bullish Cob 9:30 - 9:57 AM, its BO
        // up-wave to 10:36, the Tbo at 11:27 and its R at 11:36 - on a daily-green / 3-hour-red day both drawn (they were hidden)
        const auto B = load("es_bars.txt"); swc::Engine E; E.stopsRule = false; E.srRule = false; /* (2.1.0) this Oct 23 Cob swept levels already taken: the parent / test mechanics on the 2.0.9 Cob set */ E.setMarket("ES", 0.25, 180); for (const auto& b : B) E.addBar(b); const swc::Engine T = swc::liveView(E, nullptr);
        int jw = -1; for (size_t k = 0; k < T.W.size(); ++k) if (T.W[k].e >= 0 && T.B[(size_t)T.W[k].e].t == 1792754820LL && T.W[k].bkt) jw = (int)k;
        chk(jw > 0 && T.W[(size_t)jw].rev >= 0 && T.B[(size_t)T.W[(size_t)jw].rev].t == 1792755360LL, "ES Oct 23: the 11:27 AM Tbo and its 11:36 AM R found");
        if (jw > 0) { const swc::Wave& w = T.W[(size_t)jw]; const int par = swc::pullParent(T, (size_t)jw);
            chk(par >= 0 && T.W[(size_t)par].cob && !T.W[(size_t)par].bko, "its parent = the Cob (not the BO wave between them)");
            int bkoOnly = 0; for (size_t k = 0; k < T.W.size(); ++k) { const int q = swc::pullParent(T, k); if (q >= 0 && !T.W[(size_t)q].rly && !T.W[(size_t)q].cob) ++bkoOnly; }
            chk(bkoOnly == 0, "pullParent never returns a BO / BD-only wave");
            swc::View v; v.l = 0; v.t = 0; v.r = 200000; v.b = 6000; v.first = std::max(0, w.s - 200); v.last = std::min((int)T.B.size() - 1, w.e + 60); v.bw = 12; v.textH = 14;
            double lo = 1e18, hi = -1e18; for (int i = v.first; i <= v.last; ++i) { lo = std::min(lo, T.B[i].l); hi = std::max(hi, T.B[i].h); }
            const int a = v.first; v.X = [a](int j) { return 20.0 + (j - a) * 24.0; }; v.Y = [lo, hi](double p) { return 40.0 + (hi - p) / (hi - lo) * 5900.0; };
            v.textW = [](const std::string& s) { return (int)s.size() * 7 + 2; }; v.lastX = 199000;
            const int xw = (int)std::lround(v.X(w.e)), xr = (int)std::lround(v.X(w.rev));
            auto cnt = [&](bool g, bool gc) { swc::View u = v; u.gate = [g](long long, int) { return g; }; u.gateC = [gc](long long, int) { return gc; }; int tb = 0, r = 0;
                for (const auto& p : swc::zigLayout(E, u, nullptr)) if (p.k == 1) { const int xc = (p.x0 + p.x1) / 2; if (p.s == "Tbo" && std::abs(xc - xw) <= 30) ++tb; if ((p.s == "Buy" || p.s == "Sell") && std::abs(xc - xr) <= 12) ++r; } return tb * 10 + r; };
            chk(cnt(false, true) == 11 && cnt(true, false) == 0, "daily only: the Cob's Tbo and R drawn; daily + 3-hour only: not"); } }
    {   // (AlignRead 1.4.0, Price Wave 2.0.9) showD = the Cob gate: 9:30 AM - 4 PM CT, the 3-hour with the Cob, the daily not against it; show = daily + 3-hour
        aln::Tl T; T.ms = 1; const long long t = 1795426380; T.curS = aln::sess(t); T.curK = aln::bkey(t);   // Mon 11/23 9:33 AM
        T.dNow = 1; T.hNow = -1; chk(!aln::showD(T, t, 1) && !aln::showD(T, t, -1) && !aln::show(T, t, 1) && aln::show(T, t, -1), "D green, 3H red: no Cob (bull: 3H against; bear: daily against); (2.3.2) the bearish 3H signals yes");
        T.dNow = -1; T.hNow = 1; chk(!aln::showD(T, t, -1) && !aln::showD(T, t, 1), "D red, 3H green: no Cob");
        T.dNow = 0; T.hNow = 1; chk(aln::showD(T, t, 1) && !aln::showD(T, t, -1), "grey daily, 3H green: the bullish Cob (the daily not against it)");
        T.dNow = 0; T.hNow = 0; chk(!aln::showD(T, t, 1) && !aln::showD(T, t, -1), "grey 3-hour: no Cob");
        T.dNow = 1; T.hNow = 1; chk(aln::showD(T, t, 1) && aln::show(T, t, 1), "both green: both gates bullish");
        {   const long long t8 = t - 63 * 60, t4 = t - 9 * 3600 - 33 * 60 + 16 * 3600, t329 = t - 4 * 60;   // 8:30 AM, 4:00 PM, 9:29 AM
            chk(!aln::showD(T, t8, 1) && !aln::showD(T, t329, 1) && !aln::showD(T, t4, 1) && aln::showD(T, t - 3 * 60, 1) && aln::cobWindow(t4 - 60), "the window: 9:30 AM (a candle ending 9:30) - 3:59 PM; before 9:30 and from 4 PM none"); }
        aln::Tl H = T; H.curS = T.curS + 1; H.curK = T.curK + 8; H.dNow = 1; H.hNow = 1; H.D.push_back(std::make_pair(T.curS - 2, 1)); H.D.push_back(std::make_pair(T.curS - 1, -1)); H.D.push_back(std::make_pair(T.curS, 1));   // the day closed before its session (key s - 1) was red
        H.H.push_back(std::make_pair(T.curK - 1, -1));
        chk(aln::showD(H, t, -1) && !aln::showD(H, t, 1), "an earlier candle: the colours of its own time (the day and the 3-hour candle closed before it: red / red)");
        aln::Reader R; chk(R.showD(t, 1) && R.showD(t, -1), "no post read yet: drawn as before");
        aln::Tl P = T; P.dNow = 0; P.hNow = -1; const std::string ps = aln::encode(P); R.read(&ps, 2); chk(R.ever && R.showD(t, -1) && !R.showD(t, 1) && R.show(t, -1) && !R.show(t, 1), "Reader: D grey 3H red - the bearish Cob yes, (2.3.2) the bearish 3H signals yes");
        chk(!R.showD(t + 3 * 3600, -1), "Reader: a candle newer than the post's 3-hour candle hidden"); }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
