// t_vr1330.cpp - RangeRLogic 1.6.0 / VolRangeLogic 1.33.0 / lsRangeRead 1.35.0 / SweepCobLogic 2.23.0 (Rassul 2026-12-26 10:00 - 10:04 CT): THE TRIGGER = demand / supply on a pullback.
// The rule is worked out again here from the bars alone (its own ZigZag, ATR 8, ratios and rounding) and compared candle by candle with the Range pane and with Price Wave; the drawing;
// the forming bar; nothing decided ever changes; the POC (above, under, on it, not loaded, asked only when everything else passes).
// Build: g++ -std=c++17 -Wall -Wextra -fsanitize=address,undefined -I.. t_vr1330.cpp -o t && ./t   (run from tests_volrange)
#include "../VolRangeLogic.h"
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
static int np = 0, nf = 0;
static void C(bool ok, const std::string& s) { if (ok) ++np; else ++nf; std::printf("%s %s\n", ok ? "PASS" : "FAIL", s.c_str()); }
static std::vector<vrr::Bar> load(const std::string& p) {   // t o h l c v (spaces)
    std::vector<vrr::Bar> B; std::ifstream f(p.c_str()); std::string l;
    while (std::getline(f, l)) { for (char& ch : l) if (ch == ',') ch = ' '; std::istringstream s(l); double t; vrr::Bar b; if (s >> t >> b.o >> b.h >> b.l >> b.c >> b.v) { b.t = (long long)t; B.push_back(b); } }
    return B; }
struct Hand { int side = 0, piv = -1; double vol = 0, rng = 0; };
// the whole rule by hand; poc(i) NAN = not loaded
template <class F> static std::vector<Hand> byHand(const std::vector<vrr::Bar>& B, double tick, F poc, int* far = nullptr, bool must = false) {
    const int n = (int)B.size(); std::vector<Hand> R((size_t)n); std::vector<int> x; int leg = 0, st = 0, ex = 0; double a8 = 0, pc = NAN; int fed = 0; std::set<std::pair<int, int> > used;
    auto dead = [&](int i) { return B[(size_t)i].h == 0 && B[(size_t)i].l == 0 && B[(size_t)i].c == 0; };
    auto one = [](double r) { return std::floor(r * 10 + 0.5) / 10; };
    for (int i = 0; i < n; ++i) { if (dead(i)) continue; const vrr::Bar& b = B[(size_t)i];
        const double before = a8; const int had = fed;                       // ATR 8 as it stood on the candle before
        double tr = b.h - b.l; if (std::isfinite(pc)) tr = std::max(tr, std::max(std::fabs(b.h - pc), std::fabs(b.l - pc))); tr /= tick; a8 = fed ? a8 + (tr - a8) * 2.0 / 9.0 : tr; ++fed; pc = b.c;
        x.push_back(i); const int j = (int)x.size() - 1; auto hh = [&](int k) { return B[(size_t)x[(size_t)k]].h; }; auto ll = [&](int k) { return B[(size_t)x[(size_t)k]].l; };
        if (j == 1) { leg = hh(1) >= hh(0) ? 1 : -1; st = ex = 0; }
        if (j >= 1) { if (leg > 0) { if (hh(j) > hh(ex)) ex = j; else if (j >= 3 && ll(j) < std::min(ll(j - 1), std::min(ll(j - 2), ll(j - 3)))) { st = ex; ex = j; leg = -1; } }
                      else { if (ll(j) < ll(ex)) ex = j; else if (j >= 3 && hh(j) > std::max(hh(j - 1), std::max(hh(j - 2), hh(j - 3)))) { st = ex; ex = j; leg = 1; } } }
        if (!leg || i < 1 || dead(i - 1) || had < 8 || b.c == b.o) continue;
        const int lowP = x[(size_t)(leg > 0 ? st : ex)], highP = x[(size_t)(leg < 0 ? st : ex)]; const int d = b.c > b.o ? 1 : -1, p = d > 0 ? lowP : highP;
        if (!(B[(size_t)i - 1].v > 0) || !(before > 0)) continue;
        const double vr = b.v / B[(size_t)i - 1].v, rr = (double)std::llround((b.h - b.l) / tick) / before;
        if (one(vr) < 1.2 - 1e-9 || one(rr) < 1.2 - 1e-9) continue;
        if (d > 0 ? !(b.l < B[(size_t)p].h) : !(b.h > B[(size_t)p].l)) continue;
        { const double away = d > 0 ? b.l - B[(size_t)p].l : B[(size_t)p].h - b.h; if (!((double)std::llround(away / tick) < before - 1e-9)) { if (far) ++*far; continue; } }   // (1.7.0, 11:00 CT) less than 1 ATR 8 from the pivot's low / high
        if (used.count({ d, p })) continue;
        const double q = poc(i); if (must && !std::isfinite(q)) continue;   // (1.8.0) no POC, no colour
        if (std::isfinite(q) && !(d > 0 ? std::llround(b.c / tick) > std::llround(q / tick) : std::llround(b.c / tick) < std::llround(q / tick))) continue;
        used.insert({ d, p }); Hand h; h.side = d; h.piv = p; h.vol = vr; h.rng = rr; R[(size_t)i] = h; }
    return R; }
int main() {
    C(std::string(rgr::VERSION) == "1.8.1" && rgr::DS_ON && std::string(vrr::VERSION) == "1.36.0" && std::string(swc::VERSION) == "2.29.0", "RangeRLogic 1.8.0, VolRangeLogic 1.35.0, SweepCobLogic 2.23.2");
    for (const char* f : { "es_1211.txt", "hg_1211.txt", "nq_1215.txt", "hg_1217eve.txt" }) { const std::vector<vrr::Bar> B = load(f); const std::string nm = f; const double tick = f[0] == 'h' ? 0.0005 : 0.25; const int n = (int)B.size();
        const std::string mk = f[0] == 'h' ? "HG" : f[0] == 'n' ? "NQ" : "ES";
        for (int mm = 0; mm < 5; ++mm) { const int md = mm < 3 ? mm : mm - 2; const bool must = mm >= 3;   // 0 = no POC loaded, 1 = a POC on every candle, 2 = on two of three; 3, 4 = 1, 2 as on his charts: no POC, no colour (1.8.0)
            auto poc = [&](int i) -> double { if (md == 0 || i < 0 || i >= n || (md == 2 && i % 3 == 0)) return NAN; const vrr::Bar& b = B[(size_t)i]; return b.l + tick * std::floor((b.h - b.l) / tick * ((i * 7) % 11) / 10.0); };
            vrr::Engine E; E.mode = vrr::RANGE; E.tick = tick; E.spb = 180; E.mkt = mk; E.hlOn = true; int asked = 0, wasted = 0; E.cpocAt = [&](int i) { ++asked; return poc(i); };
            swc::Engine W; W.setMarket(mk, tick, 180); W.cpocAt = [&](int i) { return poc(i); };
            int far = 0; const std::vector<Hand> H = byHand(B, tick, poc, &far, must); E.pocMust = must; W.rr.pocMust = must; std::vector<int> first; bool moved = false; int nPass = 0;
            for (int i = 0; i < n; ++i) { const int a0 = asked; E.addBar(B[(size_t)i], B[(size_t)i].t); swc::Bar w; w.t = B[(size_t)i].t; w.o = B[(size_t)i].o; w.h = B[(size_t)i].h; w.l = B[(size_t)i].l; w.c = B[(size_t)i].c; w.v = B[(size_t)i].v; W.addBar(w);
                first.push_back(E.rAt(i)); if (asked > a0 + 1) ++wasted; if (asked > a0) ++nPass; if (i % 40 == 0) for (int q = 0; q <= i; ++q) if (E.rAt(q) != first[(size_t)q]) moved = true; }
            if (must) for (int z = 0; z < 70 * 12; ++z) { E.rePoc(0); rgr::rePoc(W.rr, swc::RAcc{ W.B, W.tick, &W.cpocAt }, W.tick, 0); }   // (1.8.1) a candle after one whose POC never loads waits until that one is given up
            int g = 0, r = 0, off = 0, offW = 0, offP = 0; std::map<std::pair<int, int>, int> per; for (int i = 0; i < n; ++i) { const int e = E.rAt(i); if (e > 0) ++g; else if (e < 0) ++r; if (e != H[(size_t)i].side) ++off; if (W.rr.rAt(i) != e) ++offW;
                if (e) { ++per[{ e, H[(size_t)i].piv }]; if ((e > 0 ? E.pUp : E.pDn)[(size_t)i] != H[(size_t)i].piv) ++offP; } }
            bool one = true; for (const auto& q : per) if (q.second != 1) one = false;
            C(n > 200 && g + r > (must ? 1 : 5) && off == 0 && offP == 0, nm + (md == 0 ? " (no POC)" : md == 1 ? " (POC)" : " (POC on 2 of 3)") + (must ? " (must)" : "") + ": " + std::to_string(g) + " green, " + std::to_string(r) + " red, the same as by hand on every candle (" + std::to_string(off) + " off); " + std::to_string(far) + " more were 1 ATR or further from the pivot");
            C(offW == 0, nm + ": Price Wave decides the same candles (" + std::to_string(offW) + " off)");
            C(one && !moved, nm + ": one green a down pivot, one red an up pivot; no decided candle ever changed");
            C(wasted == 0 && (md != 1 || nPass < n / 5), nm + ": the POC is asked at most once a candle, only for a candle that passed the rest (" + std::to_string(nPass) + " of " + std::to_string(n) + ")");
            if (mm == 1) {   // the drawing: colours, no letter, the forming bar grey; the read
                int wrong = 0, letters = 0, views = 0, bars = 0, form = 0; for (int z = 60; z <= n; z += 23) { vrr::View v; v.l = 0; v.t = 0; v.r = 1400; v.b = 130; v.bw = 15; v.textH = 11; v.first = z - 60; v.last = z - 1; const int g0 = v.first; v.X = [=](int j) { return 10.0 + (j - g0) * 16.0; };
                    v.readX = (int)v.X(v.last) + 26; v.textW = [](const std::string& s) { return (int)s.size() * 6; }; v.stripW = [](const std::string& s, int pt) { return (int)std::ceil(s.size() * pt * 0.7); }; ++views; const std::vector<vrr::Prim> P = vrr::layout(E, v, nullptr, -1);
                    for (int j = v.first; j <= v.last; ++j) for (const vrr::Prim& q : P) if (q.fill && !false && q.y1 == v.b && q.x0 <= v.X(j) && q.x1 >= v.X(j)) { ++bars; const int e = E.rAt(j); if (q.col != (e > 0 ? vrr::C_UP : e < 0 ? vrr::C_DN : vrr::C_GREY)) ++wrong; break; }
                    for (const vrr::Prim& q : P) if (q.text == "R" || q.text == "B") ++letters; }
                {   vrr::Engine F; F.mode = vrr::RANGE; F.tick = tick; F.spb = 180; F.mkt = mk; F.hlOn = true; F.cpocAt = poc; int seen = 0; for (int i = 0; i + 1 < n; ++i) { F.addBar(B[(size_t)i], B[(size_t)i].t); if (!E.rAt(i + 1) || i < 40) continue; ++seen; vrr::View v; v.l = 0; v.t = 0; v.r = 1400; v.b = 130; v.bw = 15; v.textH = 11; v.first = i - 30; v.last = i + 1; const int g0 = v.first; v.X = [=](int j) { return 10.0 + (j - g0) * 16.0; }; v.readX = 560; v.textW = [](const std::string& s) { return (int)s.size() * 6; };
                        for (const vrr::Prim& q : vrr::layout(F, v, &B[(size_t)i + 1], -1)) if (q.fill && !false && q.y1 == v.b && q.x0 <= v.X(i + 1) && q.x1 >= v.X(i + 1) && q.col != vrr::C_GREY) ++form; } C(seen > 3 && form == 0, nm + ": a candle that will be coloured is grey until it closes (" + std::to_string(seen) + ")"); }
                C(views > 5 && bars > 300 && wrong == 0 && letters == 0, nm + ": " + std::to_string(bars) + " bars drawn, " + std::to_string(wrong) + " in the wrong colour, " + std::to_string(letters) + " R / B letters");
                int rd = 0, bad = 0; for (int i = 60; i < n; ++i) { vrr::View v; v.l = 0; v.t = 0; v.r = 1600; v.b = 130; v.bw = 15; v.textH = 11; v.first = i - 40; v.last = i; const int g0 = v.first; v.X = [=](int j) { return 10.0 + (j - g0) * 16.0; }; v.readX = 700; v.textW = [](const std::string& s) { return (int)s.size() * 6; };
                    bool dem = false, sup = false, nothing = false; for (const vrr::Prim& q : vrr::layout(E, v, nullptr, i)) { if (q.text.find("Demand on the pullback") != std::string::npos) dem = q.col == vrr::C_UP; if (q.text.find("Supply on the pullback") != std::string::npos) sup = q.col == vrr::C_DN; if (q.text.find("Nothing to act on") != std::string::npos) nothing = true; }
                    const int e = E.rAt(i); if (e) ++rd; if (dem != (e > 0) || sup != (e < 0) || (e && nothing)) ++bad; }
                C(rd > 3 && bad == 0, nm + ": the read of a coloured bar says Demand / Supply on the pullback, of no other bar (" + std::to_string(rd) + " read, " + std::to_string(bad) + " wrong)");
                const std::string s = vrr::statusText(E, mk, mk + "Z6", 180); C(s.find("\nDS,RangeRLogic 1.8.1 ") != std::string::npos && s.find(",green " + std::to_string(g) + ",red " + std::to_string(r) + "\n") != std::string::npos && s.find("\nDSW,") != std::string::npos && s.find("\nRB,") == std::string::npos, nm + ": the status line"); } } }
    // (1.8.0) the POCs that load late: with none at first nothing is coloured; when they arrive and are asked again the bars are the very ones of a chart that had them from the start
    for (const char* f : { "es_1211.txt", "nq_1215.txt", "hg_1217eve.txt" }) { const std::vector<vrr::Bar> B = load(f); const double tick = f[0] == 'h' ? 0.0005 : 0.25; const int n = (int)B.size(); bool have = false; int asked = 0;
        auto poc = [&](int i) -> double { const vrr::Bar& b = B[(size_t)i]; return b.l + tick * std::floor((b.h - b.l) / tick * ((i * 7) % 11) / 10.0); };
        vrr::Engine E, G; for (vrr::Engine* q : { &E, &G }) { q->mode = vrr::RANGE; q->tick = tick; q->spb = 180; q->mkt = "ES"; q->pocMust = true; } E.cpocAt = [&](int i) { ++asked; return have ? poc(i) : NAN; }; G.cpocAt = poc; for (const vrr::Bar& b : B) { E.addBar(b, b.t); G.addBar(b, b.t); }
        int c0 = 0, c1 = 0, cg = 0, off = 0, two = 0; for (int i = 0; i < n; ++i) c0 += E.rAt(i) != 0; const size_t wait = E.pend.size(); const bool a0 = E.rePoc(0); const size_t still = E.pend.size(); have = true; const bool a1 = E.rePoc(0); std::map<std::pair<int, int>, int> per;
        for (int i = 0; i < n; ++i) { const int e = E.rAt(i); c1 += e != 0; cg += G.rAt(i) != 0; if (e != G.rAt(i)) ++off; if (e && ++per[{ e, (e > 0 ? E.pUp : E.pDn)[(size_t)i] }] > 1) ++two; }
        C(c0 == 0 && wait > 5 && !a0 && still == wait && a1 && E.pend.empty() && c1 == cg && off == 0 && two == 0 && asked <= 3 * (int)wait, std::string(f) + ": POCs loaded late: 0 coloured without them (" + std::to_string(wait) + " waiting), " + std::to_string(c1) + " once they are there, the same bars as with them from the start (" + std::to_string(off) + " off), one a pivot");
        vrr::Engine K; K.mode = vrr::RANGE; K.tick = tick; K.spb = 180; K.mkt = "ES"; K.pocMust = true; K.cpocAt = [](int) { return NAN; }; for (const vrr::Bar& b : B) K.addBar(b, b.t); K.rePoc(n - 50); bool old = false; for (const auto& e : K.pend) if (e.i < n - 50) old = true; C(!old, std::string(f) + ": candles out of reach are given up"); for (int z = 0; z < 70; ++z) K.rePoc(0); C(K.pend.empty(), std::string(f) + ": a POC that never loads is not asked for more than 60 times"); }
    // (1.8.1) the POCs load in any order and the two indicators ask at different times: every bar is the one of a chart that had them all from the start
    { int charts = 0, off = 0, diff = 0, col = 0; for (const char* f : { "es_1211.txt", "nq_1215.txt", "hg_1217eve.txt" }) for (unsigned sd = 1; sd <= 25; ++sd) { const std::vector<vrr::Bar> B = load(f); const double tick = f[0] == 'h' ? 0.0005 : 0.25; const int n = (int)B.size(); unsigned x = sd * 7919u; auto rnd = [&]() { x = x * 1103515245u + 12345u; return (x >> 16) & 0x7fff; };
        auto poc = [&](int i) -> double { const vrr::Bar& b = B[(size_t)i]; return b.l + tick * std::floor((b.h - b.l) / tick * ((i * 7) % 11) / 10.0); }; std::vector<int> at(n); for (int i = 0; i < n; ++i) at[(size_t)i] = sd % 3 == 0 ? (n - i) / 40 : (int)(rnd() % 40); int now = 0;
        vrr::Engine E, F, G; for (vrr::Engine* q : { &E, &F, &G }) { q->mode = vrr::RANGE; q->tick = tick; q->spb = 180; q->mkt = "ES"; q->pocMust = true; } G.cpocAt = poc; E.cpocAt = F.cpocAt = [&](int i) { return at[(size_t)i] <= now ? poc(i) : NAN; }; for (const vrr::Bar& b : B) { E.addBar(b, b.t); F.addBar(b, b.t); G.addBar(b, b.t); }
        for (now = 0; now < 45; ++now) { if (rnd() % 2) E.rePoc(0); if (rnd() % 3 == 0) F.rePoc(0); } now = 100; for (int z = 0; z < 5; ++z) { E.rePoc(0); F.rePoc(0); } ++charts; for (int i = 0; i < n; ++i) { if (G.rAt(i)) ++col; if (E.rAt(i) != G.rAt(i)) ++off; if (E.rAt(i) != F.rAt(i)) ++diff; } }
      C(charts == 75 && col > 1000 && off == 0 && diff == 0, "(1.8.1) 75 charts with the POCs loading in a random order, two indicators asking at different times: " + std::to_string(col) + " coloured bars, " + std::to_string(off) + " differ from a chart that had them from the start, " + std::to_string(diff) + " between the two"); }
    // made-up candles: each condition alone
    {   auto run = [](double c, double l, double vol, double h, double poc, double o) { vrr::Engine E; E.mode = vrr::RANGE; E.tick = 0.25; E.spb = 180; E.mkt = "ES"; E.cpocAt = [=](int) { return poc; }; long long t = 0; auto add = [&](double o_, double h_, double l_, double c_, double v_) { vrr::Bar b; b.t = t += 180; b.o = o_; b.h = h_; b.l = l_; b.c = c_; b.v = v_; E.addBar(b, b.t); };
            for (int i = 0; i < 12; ++i) { const double p = 100 - i; add(p, p + 0.5, p - 1.5, p - 1, 100); }   // a down-leg, 2.00 a candle; the last low 87.5 (candle 11: high 89.5)
            add(o, h, l, c, vol); return E.rAt(12); };
        // the candle after the low: 88 -> 91, low 87.75, high 91.25 (3.50 = 14 ticks; ATR 8 = 8 ticks: 1.75 -> 1.8), volume 150 (1.5)
        C(run(91, 87.75, 150, 91.25, 89, 88) == 1, "made up: all conditions met = green");
        C(run(91, 87.75, 114, 91.25, 89, 88) == 0 && run(91, 87.75, 115, 91.25, 89, 88) == 1, "volume 1.14 = 1.1: no; 1.15 = 1.2 as printed: yes");
        C(run(89.5, 87.75, 150, 90, 89, 88) == 0 && run(89.75, 87.75, 150, 90.25, 89, 88) == 1, "range 9 ticks / ATR 8 = 1.1: no; 10 ticks = 1.3: yes");
        C(run(91, 89.5, 150, 93, 90, 90) == 0 && run(91, 89.25, 150, 92.75, 90, 90) == 1, "the low at the pivot candle's high: no; a tick under it: yes");
        C(run(91, 87.75, 150, 91.25, 91, 88) == 0 && run(91, 87.75, 150, 91.25, 90.75, 88) == 1 && run(91, 87.75, 150, 91.25, NAN, 88) == 1, "the close on its POC: no; a tick above: yes; not loaded: skipped");
        C(run(88, 87.75, 150, 91.25, NAN, 88) == 0, "open = close: no colour"); }
    {   // (1.7.0) the 1 ATR alone: a tall pivot candle (its high far over its low), the bar's low under that high at 7 and at 8 ticks over the pivot's low, ATR 8 = 8.x ticks
        auto go = [](double up, bool red) { vrr::Engine E; E.mode = vrr::RANGE; E.tick = 0.25; E.spb = 180; E.mkt = "ES"; long long t = 0; auto add = [&](double o, double h, double l, double c, double v) { if (red) { o = 400 - o; const double hh = 400 - l; l = 400 - h; h = hh; c = 400 - c; } vrr::Bar b; b.t = t += 180; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; E.addBar(b, b.t); };
            for (int i = 0; i < 14; ++i) { const double p = 100 - i; add(p, p + 0.5, p - 1.5, p - 1, 100); } add(86.5, 89.5, 84.5, 86, 100);   // the pivot candle: high 89.5, low 84.5 (20 ticks)
            const double a8 = E.A8.back(), lo = 84.5 + std::floor(a8 + up) * 0.25; add(lo + 0.25, lo + 4.0, lo, lo + 3.75, 200); return std::make_pair(E.rAt((int)E.V.size() - 1), lo < 89.5); };
        const auto a = go(0, false), b = go(1, false), c = go(0, true), d = go(1, true); C(a.second && b.second && a.first == 1 && b.first == 0 && c.first == -1 && d.first == 0, "the low under the pivot candle's high: less than 1 ATR 8 over the pivot's low = green, a tick further = none; red the mirror"); }
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
