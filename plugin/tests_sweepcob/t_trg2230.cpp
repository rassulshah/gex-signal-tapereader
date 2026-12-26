// t_trg2230.cpp - SweepCobLogic 2.23.0 (Rassul 2026-12-26 09:49 - 10:04 CT): the Buy / Sell = the Range pane's coloured bar of the tested pivot; a CBO / CBD needs a clean sweep.
// The Buys / Sells and the sweeps are checked again here from the candles. Build: as the others (tests_sweepcob).
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <vector>
static int np = 0, nf = 0; static void C(bool ok, const std::string& s) { ok ? ++np : ++nf; std::printf("%s %s\n", ok ? "PASS" : "FAIL", s.c_str()); }
static std::string hm(long long t) { char b[24]; std::snprintf(b, sizeof b, "%d:%02d", (int)(t % 86400 / 3600), (int)(t % 3600 / 60)); return b; }
// the wave a pullback belongs to, a BO / BD wave too (as t_simple2160): the first Rly / Cob the other way, or the last BO / BD wave before it
static int parentOf(const swc::Engine& T, size_t j) { int k = -1; for (size_t i = j; i-- > 0;) { const auto& q = T.W[i]; if (!(q.rly || q.cob || q.bko)) continue; if (q.dir != T.W[j].dir) k = (int)i; if (q.dir != T.W[j].dir || !q.bko) break; } return k; }
int main() {
    C(std::string(swc::VERSION) == "2.26.0" && std::string(rgr::VERSION) == "1.8.0", std::string("Price Wave 2.23.0, RangeRLogic 1.6.0; the clean-sweep rule ") + (swc::SWEEP_CLEAN ? "ON (test build)" : "off"));
    const long long D24 = 1798070400;   // Dec 24, 2026 (chart time)
    struct M { const char* f; const char* m; double tk; }; for (const M& q : { M{ "cl3m_1224.txt", "CL", 0.01 }, M{ "es3m_1224.txt", "ES", 0.25 } }) {
        swc::Engine E; E.setMarket(q.m, q.tk, 180); std::ifstream f(q.f); double t, o, h, l, c, v; std::vector<std::string> stay; std::map<long long, int> buys; int gone = 0, k = 0;
        while (f >> t >> o >> h >> l >> c >> v) { swc::Bar b; b.t = (long long)t; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; E.addBar(b); ++k; }
        const swc::Engine V = swc::liveView(E, nullptr); const int n = (int)E.B.size(); const std::string nm = q.m; C(n > 2500, nm + ": " + std::to_string(n) + " candles");
        // the Buys / Sells
        int nb = 0, bad = 0, shallow = 0, late = 0; std::set<int> piv; for (const swc::Wave& w : V.W) { if (w.rev < 0) continue; ++nb; const int d = -w.dir, i = w.rev; const swc::Bar& b = V.B[(size_t)i];
            if (V.rr.rAt(i) != d || !(d > 0 ? b.c > b.o : b.c < b.o) || (d > 0 ? V.rr.pUp : V.rr.pDn)[(size_t)i] != w.e || !(w.tst || w.bkt || w.toi || w.tpoc || w.tlpoc) || !piv.insert(w.e * 2 + (d > 0)).second) ++bad;
            for (int z = w.e + 1; z <= i; ++z) if (d > 0 ? V.B[(size_t)z].l < V.B[(size_t)w.e].l : V.B[(size_t)z].h > V.B[(size_t)w.e].h) ++bad;
            const int p = parentOf(V, (size_t)(&w - &V.W[0])); if (p < 0 || !(swc::pullRet(V, w, V.W[(size_t)p]) > 0.5)) ++shallow; if (i - w.e > 3) ++late; }
        C(nb > 5 && bad == 0 && shallow == 0, nm + ": " + std::to_string(nb) + " Buys / Sells, each the coloured bar of its own tested pivot, one a pivot, after more than half given back (" + std::to_string(bad) + " / " + std::to_string(shallow) + " wrong), " + std::to_string(late) + " more than 3 candles after it");
        // none missing: a tested pivot deep enough with a coloured bar before its low is passed, before a newer pivot, has its Buy unless the move was already over (then said)
        int miss = 0, over = 0; for (size_t j = 0; j < V.W.size(); ++j) { const swc::Wave& w = V.W[j]; if (w.rev >= 0 || !(w.tst || w.bkt || w.toi || w.tpoc || w.tlpoc) || w.e < 0) continue; const int p = parentOf(V, j); if (p < 0 || !(swc::pullRet(V, w, V.W[(size_t)p]) > 0.5 + 1e-9)) continue; const int d = -w.dir; int hit = -1;
            for (int z = w.e; z < n && hit < 0; ++z) { if ((d > 0 ? V.rr.pUp : V.rr.pDn)[(size_t)z] != w.e) break; if (V.rr.rAt(z) == d) hit = z; } if (hit < 0) continue;
            const swc::Wave& r = V.W[(size_t)p]; const double org = d > 0 ? V.B[(size_t)r.s].l : V.B[(size_t)r.s].h; bool dead = r.cut >= 0 && hit > r.cut; for (int z = r.e; z <= hit; ++z) if (d > 0 ? V.B[(size_t)z].c < org : V.B[(size_t)z].c > org) dead = true; if (swc::oppRlyBy(V, d, w.e, hit)) dead = true; dead ? ++over : ++miss; }
        C(miss == 0, nm + ": no coloured bar of a deep tested pullback without its Buy / Sell (" + std::to_string(miss) + "; " + std::to_string(over) + " after the move was over)");
        // (2.26.0, Rassul 2026-12-26 13:21 CT "now i want you to put a dot on bars that qualify for the trigger") a dot in the middle of every trigger candle and no
        // other, green / red with a white ring; no Buy / Sell badge, no painted candle; none on the forming candle, none on a 4-hour chart
        {   swc::View v; v.l = 0; v.t = 0; v.r = 1 << 20; v.b = 1 << 20; v.first = 0; v.last = n - 1; v.bw = 22; v.X = [](int j) { return 40.0 + j * 40.0; }; v.Y = [&](double p) { return 500000.0 - (p - V.B.back().c) / q.tk * 20.0; }; v.textW = [](const std::string& s) { return (int)s.size() * 6; };
            int words = 0, texts = 0, bad = 0, buy = 0, sell = 0, onTop = 0; std::map<int, std::vector<swc::Prim> > at; const std::vector<swc::Prim> Q = swc::zigLayout(E, v, nullptr, &V); bool textSeen = false; for (const swc::Prim& p : Q) { if (!p.s.empty()) { ++texts; textSeen = true; } if (p.s.find("Buy") != std::string::npos || p.s.find("Sell") != std::string::npos) ++words; if (p.k == 5) { at[p.bar].push_back(p); if (textSeen) ++onTop; } }
            for (int i = 0; i < n; ++i) { const int d = V.rr.rAt(i); const auto z = at.find(i); if (!d) { if (z != at.end()) ++bad; continue; } d > 0 ? ++buy : ++sell; if (z == at.end() || z->second.size() != 2) { ++bad; continue; } const swc::Prim &r = z->second[0], &o = z->second[1]; const int ym = (int)std::lround(v.Y((V.B[(size_t)i].h + V.B[(size_t)i].l) / 2)), xm = (int)std::lround(v.X(i));
                if (r.col != 0x00FFFFFF || o.col != (d > 0 ? swc::C_UP : swc::C_DN) || o.x0 != xm - 4 || o.x1 != xm + 4 || o.y0 != ym - 4 || o.y1 != ym + 4 || r.x0 != xm - 5 || r.y1 != ym + 5) ++bad; }
            C(texts > 50 && words == 0 && bad == 0 && buy > 20 && sell > 20 && onTop == 0, nm + ": a dot on each of the " + std::to_string(buy) + " buy and " + std::to_string(sell) + " sell trigger candles and on no other (" + std::to_string(bad) + " wrong), under the badges; no Buy / Sell badge");
            int early = 0, seen = 0; for (int i = 400; i < n && seen < 4; ++i) if (V.rr.rAt(i)) { ++seen; swc::Engine F; F.setMarket(q.m, q.tk, 180); for (int j = 0; j < i; ++j) F.addBar(E.B[(size_t)j]); const swc::Bar fb = E.B[(size_t)i]; const swc::Engine Vf = swc::liveView(F, &fb); v.last = i; for (const swc::Prim& p : swc::zigLayout(F, v, &fb, &Vf)) if (p.k == 5 && p.bar == i) ++early; } C(seen == 4 && early == 0, nm + ": no dot while the candle still forms");
            v.last = n - 1; v.htf = true; int h4 = 0; for (const swc::Prim& p : swc::zigLayout(E, v, nullptr, &V)) if (p.k == 5) ++h4; C(h4 == 0, nm + ": no dot on a 4-hour chart"); }
        // the breaks
        const std::vector<swc::BrkSig> K = swc::brkSignals(E, &V); int cb = 0, past = 0, nolv = 0, second = 0; std::string day, day0; for (const swc::BrkSig& g : K) { if (E.B[(size_t)g.bar].t > D24 && E.B[(size_t)g.bar].t % 86400 >= 9 * 3600) day += hm(E.B[(size_t)g.bar].t) + (g.cbo ? "C" : "") + (g.dir > 0 ? "BO " : "BD ");
            if (!g.cbo) continue; ++cb; if (g.org < 0 || g.swept.empty()) { ++nolv; continue; } const double x = g.dir > 0 ? E.B[(size_t)g.org].l : E.B[(size_t)g.org].h;
            for (int z = g.org + 1; z <= g.bar; ++z) if (g.dir > 0 ? E.B[(size_t)z].l < x : E.B[(size_t)z].h > x) { ++past; break; }
            // the first trade through: with the levels as they stood at the origin, at least one named level untouched since the last leg's start back to the session's first candle after it was set
            const std::map<std::string, double>* L = E.lvAt(g.org); if (!L) continue; bool any = false; std::string s = g.swept + "/"; for (size_t a = 0, e; (e = s.find('/', a)) != std::string::npos; a = e + 1) { const auto it = L->find(s.substr(a, e - a)); if (it == L->end()) { any = true; continue; } const double lv = it->second; if (g.dir > 0 ? x < lv : x > lv) any = true; } if (!any) ++second; }
        C(cb > 3 && (past == 0 || !swc::SWEEP_CLEAN) && nolv == 0 && second == 0, nm + ": " + std::to_string(cb) + " CBO / CBD: price past the sweep's extreme before the break " + std::to_string(past) + ", no level " + std::to_string(nolv) + ", level not swept " + std::to_string(second));
        if (nm == "CL") C(day == (swc::SWEEP_CLEAN ? "9:12CBO 11:15BO 11:54BD " : "9:12CBO 10:09CBD 11:15BO 11:54CBD "), "crude Dec 24 - " + day);
        // decided candles do not change: the breaks and Buys known at the end were the same when their candle closed (closed candles only)
        swc::Engine F; F.setMarket(q.m, q.tk, 180); int off = 0, chk = 0; std::map<int, int> want; for (const swc::BrkSig& g : K) want[g.bar] = g.dir * (g.cbo ? 2 : 1); for (int i = 0; i < n; ++i) { F.addBar(E.B[(size_t)i]); if (i < n - 260) continue; const swc::Engine W = swc::liveView(F, nullptr); int got = 0; for (const swc::BrkSig& g : swc::brkSignals(F, &W)) if (g.bar == i) got = g.dir * (g.cbo ? 2 : 1); ++chk; if (got != (want.count(i) ? want[i] : 0)) ++off; if (F.rr.rAt(i) != E.rr.rAt(i)) ++off; }
        C(chk == 260 && off == 0, nm + ": the last 260 candles decided at their close as they stand at the end (" + std::to_string(off) + " off)"); }
    // (review) a failed later turn does not wipe an earlier sweep whose own low still stands: es_bars.txt, the low at 7851.50 swept ONL, a higher low 7851.75 is taken out (not the sweep's), then the break
    {   swc::Engine E; E.setMarket("ES", 0.25, 180); std::ifstream f("es_bars.txt"); std::string ln; int k = 0; while (std::getline(f, ln)) { if (k++ < 6000) continue; if (k > 12000) break; for (char& ch : ln) if (ch == ',') ch = ' '; double t, o, h, l, c, v; if (std::sscanf(ln.c_str(), "%lf %lf %lf %lf %lf %lf", &t, &o, &h, &l, &c, &v) != 6) continue; swc::Bar b; b.t = (long long)t; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; E.addBar(b); }
        const swc::Engine V = swc::liveView(E, nullptr); std::string got; for (const swc::BrkSig& g : swc::brkSignals(E, &V)) if (g.org >= 0 && E.B[(size_t)g.org].l == 7851.5 && g.dir > 0) got += (g.cbo ? "CBO " : "BO ") + g.swept + " "; C(got.find("CBO") != std::string::npos, "an earlier clean sweep keeps its CBO after a failed higher low (" + got + ")"); }
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
