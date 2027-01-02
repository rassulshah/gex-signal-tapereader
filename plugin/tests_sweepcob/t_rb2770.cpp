// t_rb2770.cpp - Price Wave 2.77.0 (Rassul 2027-01-01 15:52 CT, ES Dec 18 7:45 AM "you cannot have a dn rly when the hourly background candle is green"): every Rly, the easier one too, has the hourly candle behind it in its colour,
// live as well: it goes when the hour turns against it. 15:56 CT "lets also align bo and bd with the hourly candle along with buy and sell signals": the BO / BD, the trigger circle and the Buy / Sell the same. Build: g++ -std=c++17 -O2 -I.. t_rb2770.cpp -o t && ./t [folder with <MKT>.txt]
#include <cstdio>
#include <cstring>
#include <ctime>
#define SWC_BS_HOUR 1   // the rule before 2.79.0: the hourly candle too, no Rly pullback (t_rp2790 tests the new one)
#define SWC_BS_RLY 0
#include "SweepCobLogic.h"
static int P = 0, F = 0; static void ok(bool c, const std::string& s) { c ? ++P : ++F; std::printf("%s %s\n", c ? "ok  " : "FAIL", s.c_str()); }
static std::string tm_(long long t) { const time_t x = (time_t)t; char z[24]; std::strftime(z, 24, "%m-%d %I:%M %p", std::gmtime(&x)); return z; }
int main(int n, char** a) { const std::string dir = n > 1 ? a[1] : ""; struct M { const char* m; double tk; } ms[] = { { "ES", .25 }, { "NQ", .25 }, { "CL", .01 }, { "GC", .1 }, { "HG", .0005 }, { "EU", .00005 } };
    for (const M& q : ms) { std::vector<swc::Bar> B; swc::Bar b; if (FILE* f = std::fopen((dir + (n > 1 ? "" : "ez2700_") + q.m + ".txt").c_str(), "r")) { while (std::fscanf(f, "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) B.push_back(b); std::fclose(f); }
        if (B.size() < 500) { std::printf("skip %s\n", q.m); continue; }
        std::map<long long, std::pair<double, double> > H; for (const swc::Bar& x : B) { const long long h = (x.t - 1) / 3600; auto it = H.find(h); if (it == H.end()) H[h] = std::make_pair(x.o, x.c); else it->second.second = x.c; }   // the hourly candles by hand: first open, last close
        swc::Engine E; E.setMarket(q.m, q.tk, 180); for (const swc::Bar& x : B) E.addBar(x); const swc::Engine V = swc::liveView(E, nullptr); int r = 0, bad = 0;
        for (const swc::Wave& w : V.W) if (w.rly || w.rlyE) { ++r; const auto& h = H[(V.B[(size_t)w.e].t - 1) / 3600]; bad += (h.second >= h.first) != (w.dir > 0); }
        ok(r > 10 && !bad, std::string(q.m) + ": " + std::to_string(r) + " Rlys, " + std::to_string(bad) + " on an hour of the other colour");
        {   // BO / BD and Buy / Sell: by hand on the finished picture, then live on the last 300 candles
            const auto fin = [&](int i) { const auto& h = H[(V.B[(size_t)i].t - 1) / 3600]; return h.second >= h.first ? 1 : -1; }; const auto then = [&](int i) { return V.B[(size_t)i].c >= H[(V.B[(size_t)i].t - 1) / 3600].first ? 1 : -1; };
            int nb = 0, cb = 0, x = 0, nt = 0, y = 0, miss = 0; for (const swc::BrkSig& g : V.brk) { if (g.cbo) { ++cb; continue; } ++nb; x += fin(g.bar) != g.dir || then(g.bar) != g.dir; }
            for (int i = 0; i < (int)V.B.size(); ++i) { const int d = swc::bsSide(V, i), t = V.rr.rAt(i); const bool vw = t && V.VW[(size_t)i] > 0 && (t > 0 ? V.B[(size_t)i].c > V.VW[(size_t)i] : V.B[(size_t)i].c < V.VW[(size_t)i]); nt += d != 0; y += d && (fin(i) != d || then(i) != d); miss += vw && fin(i) == t && then(i) == t && !d; }
            ok(nb > 30 && !x, std::string(q.m) + ": " + std::to_string(nb) + " BO / BD (and " + std::to_string(cb) + " CBO / CBD), " + std::to_string(x) + " of the BO / BD against their hour"); ok(nt > 5 && !y && !miss, std::string(q.m) + ": " + std::to_string(nt) + " Buy / Sell triggers, " + std::to_string(y) + " against their hour, " + std::to_string(miss) + " left out wrongly");
            swc::Engine R; R.setMarket(q.m, q.tk, 180); std::map<int, int> was; int gone = 0, turned = 0, late = 0; const int N = (int)B.size();
            for (int i = 0; i < N; ++i) { R.addBar(B[(size_t)i]); if (i < N - 300) continue; const swc::Engine U = swc::liveView(R, nullptr); std::map<int, int> now; for (const swc::BrkSig& g : U.brk) if (!g.cbo) now[g.bar] = g.dir;
                const auto col = [&](int k) { const long long h = (B[(size_t)k].t - 1) / 3600; return B[(size_t)i].c >= H[h].first && (B[(size_t)i].t - 1) / 3600 == h ? 1 : (B[(size_t)i].t - 1) / 3600 == h ? -1 : H[h].second >= H[h].first ? 1 : -1; };
                for (const auto& g : was) if (!now.count(g.first)) { if (col(g.first) != g.second) ++turned; else ++gone; } if (!was.empty()) for (const auto& g : now) if (!was.count(g.first) && g.first != i && (B[(size_t)g.first].t - 1) / 3600 != (B[(size_t)i].t - 1) / 3600) ++late; was = now; }
            ok(!gone && !late, std::string(q.m) + ": live, a BO / BD comes at its own close and goes only with its hour's colour (" + std::to_string(turned) + " went, " + std::to_string(gone) + " without that, " + std::to_string(late) + " came late in another hour)"); }
        if (std::string(q.m) == "ES") {   // his picture, candle by candle
            const long long t0 = 1797579900LL;   // Dec 18 7:45 AM
            size_t i0 = 0; while (i0 < B.size() && B[i0].t != t0) ++i0; if (i0 >= B.size()) { std::printf("     (his candle is not in this file)\n"); continue; }
            swc::Engine L; L.setMarket("ES", .25, 180); for (size_t i = 0; i < i0; ++i) L.addBar(B[i]); int was = 0, wrong = 0; bool end = true; std::string s;
            for (size_t i = i0; i < B.size() && B[i].t <= t0 + 1800; ++i) { L.addBar(B[i]); const swc::Engine U = swc::liveView(L, nullptr); bool on = false; for (const swc::Wave& w : U.W) if (w.dir < 0 && (w.rly || w.rlyE) && w.e == (int)i0) on = true;
                const long long hh = (t0 - 1) / 3600; double o = 0, c = 0; bool f = false; for (const swc::Bar& x : U.B) if ((x.t - 1) / 3600 == hh) { if (!f) { o = x.o; f = true; } c = x.c; } const bool red = c < o; was += on; wrong += on && !red; end = on; s += std::string(" ") + tm_(B[i].t).substr(6, 5) + (red ? "r" : "g") + (on ? "*" : ""); }
            std::printf("     hour colour, * = the Rly is there:%s\n", s.c_str()); ok(!wrong && !end, "ES Dec 18 7:45 AM: never there on a green hour, gone once it is green (" + std::to_string(was) + " candles with it)"); } }
    std::printf("%d pass, %d fail\n", P, F); return F ? 1 : 0; }
