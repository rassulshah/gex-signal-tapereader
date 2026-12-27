// t_lvp130.cpp - LevelsProfLogic 1.3.1 (Limit Profile 3.0.1, Rassul 2026-12-26 15:23 - 16:21 CT): the liquidity bars left of the option bars, on ES of 2026-12-24 - his own dealer
// file and the big orders that rested then (lsLiquidityColumn's day file, lqn::restingAt -> LRA_LQR_). Every level's lots and ratio against a count made here another way.
//   g++ -std=c++17 -Wall -Wextra -I.. -I<LiqColumnNodes.h's folder> t_lvp130.cpp -o t && ./t <dealer file> <order file>
#include "../LevelsProfLogic.h"
#include "LiqColumnNodes.h"
#include <cstdio>
#include <fstream>
#include <map>
static int np = 0, nf = 0; static void C(bool ok, const std::string& s) { ok ? ++np : ++nf; std::printf("%s %s\n", ok ? "PASS" : "FAIL", s.c_str()); }
static int tw(const std::string& s, int pt, bool) { return (int)std::lround(s.size() * pt * 1.33 * 0.58); }
struct Bx { int l, t, r, b; bool q; };
int main(int ac, char** av) {
    if (ac < 3) return 2;
    kol::Parser P; { std::ifstream f(av[1]); std::string l; while (std::getline(f, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); P.line(l); } }
    const kol::Grid G = P.finish(); C(G.ok(), std::to_string(G.k.size()) + " strikes");
    lqp::Tracker T; std::vector<lqp::Seg> all; { std::ifstream f(av[2]); std::string l; while (std::getline(f, l)) { while (!l.empty() && l.back() == '\r') l.pop_back(); lqp::Seg s; lqp::Fill fi; long long h = 0; int k = 0; if (lqp::parseLine(l, s, fi, h, k) && k == 1) { T.addSeg(s, false); all.push_back(s); } } }
    T.sortSegs(); T.big = 25; int bad = 0, bars = 0, over = 0, out = 0, views = 0, noText = 0, own = 0; double top = 0;
    for (int hm = 0; hm < 40; ++hm) {
        const long long t = 1798070400LL + 8 * 3600 + 1800 + hm * 360; const std::vector<lqn::RestO> at = lqn::restingAt(T.segs, nullptr, T, 0.25, t);
        const lvp::Rest R = lvp::decRest(lqn::encRest(1000, t, 25, 4.8, at, 0.25, 7490.0), 1500, 600000); if (!R.on || R.t != t || R.at.size() != std::min<size_t>(400, at.size()) || R.why != "live") ++bad;
        for (const double off : { 0.0, 1.75 }) for (const double span : { 18.0, 45.0, 110.0 }) {
            ++views; const double lo = 7490 - span, hi = 7490 + span; std::vector<lvp::Lvl> lv(3); lv[0].name = "PhrH"; lv[0].px = 7499.75; lv[1].name = "VWAP"; lv[1].px = 7488.5; lv[2].name = "LonHI"; lv[2].px = 7466.5;
            lvp::In in; in.G = &G; in.off = off; in.last = 7490.25; in.L = 1000; in.R = 1194; in.top = 20; in.bot = 700; in.gridTime = "11:59 AM"; in.rest = &R;
            const auto Y = [&](double p) { return (int)std::lround(20 + (hi - p) / (hi - lo) * 680); }; const lvp::Out o = lvp::layout(in, lv, Y, tw); if (!o.ok) { ++bad; continue; }
            const auto shown = [&](double k) { const int y = Y(k + off); return y - 14 >= o.bandTop && y + 22 <= o.bandBot; };
            // by hand: each order to its nearest strike, or a key level nearer than that (then the strike row that level sits on)
            std::map<double, long long> lots; std::map<double, std::vector<std::pair<long long, long long> > > since; std::vector<lqp::Seg> lone;
            for (const auto& s : all) { if (s.t0 > t || s.t1 <= t || s.since + 30 > t) continue; double best = 1e9, k0 = 0; for (const double k : G.k) if (std::fabs(k + off - s.px) < best - 1e-9) { best = std::fabs(k + off - s.px); k0 = k; }
                for (const auto& q : lv) if (std::fabs(q.px - s.px) < best - 1e-9) { double b2 = 1e9, kk = 0; for (const double k : G.k) if (shown(k) && std::fabs(k + off - q.px) < b2 - 1e-9) { b2 = std::fabs(k + off - q.px); kk = k; } double nk = 1e9; for (const double k : G.k) nk = std::min(nk, std::fabs(k + off - q.px)); if (b2 < 1e8 && b2 <= std::max(5.0, nk) + 1e-6) { best = std::fabs(q.px - s.px); k0 = kk; } }
                if (best <= 2.4 + 1e-6) { lots[k0] += s.size; for (long long z = 0; z < s.size; z += 5) since[k0].push_back({ s.since, 5 }); } else lone.push_back(s); }
            std::vector<long long> v; for (const auto& q : lots) v.push_back(q.second); std::sort(v.begin(), v.end()); double norm = 25;
            if (!v.empty()) norm = std::max(25.0, v.size() % 2 ? (double)v[v.size() / 2] : (double)(v[v.size() / 2 - 1] + v[v.size() / 2]) / 2.0); if (!v.empty() && std::fabs(norm - o.liqNorm) > 1e-9) ++bad;
            struct W { long long n, age; bool own; }; std::map<int, W> want; const auto half = [&](const std::vector<std::pair<long long, long long> >& q, long long sum) { long long best = 0; for (const auto& a : q) { long long c = 0; for (const auto& b : q) if (b.first <= a.first) c += b.second; if (2 * c >= sum && (best == 0 || a.first < best)) best = a.first; } return (t - best) / 60; };
            for (const auto& q : lots) if ((double)q.second >= 2 * norm && shown(q.first)) { long long sum = 0; for (const auto& z : since[q.first]) sum += z.second; want[Y(q.first + off)] = W{ q.second, half(since[q.first], sum), false }; }
            size_t ownMax = 0; { std::vector<lqp::Seg> L = lone; while (!L.empty()) { std::map<double, long long> c; for (const auto& q : L) c[q.px] += q.size; double px = 0; long long m = 0; for (const auto& q : c) if (q.second > m) { m = q.second; px = q.first; } long long n = 0; std::vector<lqp::Seg> K; std::vector<std::pair<long long, long long> > ag; for (const auto& q : L) if (std::fabs(q.px - px) <= 1.2 + 1e-6) { n += q.size; for (long long z = 0; z < q.size; z += 5) ag.push_back({ q.since, 5 }); } else K.push_back(q); L.swap(K);
                const int y = Y(px); if ((double)n >= 2 * norm && y - 7 >= o.bandTop && y + 7 <= o.bandBot) { ++ownMax; if (!want.count(y)) { long long sum = 0; for (const auto& z : ag) sum += z.second; want[y] = W{ n, half(ag, sum), true }; } } } }
            int got = 0; const int hb = std::max(2, std::min(lvp::BAR_H, o.gap / 2 - 1)), dy = hb + 3 + lvp::LIQ_BH / 2;   // (1.4.0) a strike's bar: under its option bars; an own one at its price, up to 8 px off; a thin one on the row
            const auto fits = [&](int wy, bool ow, int cy, bool thin) { return thin ? std::abs(wy - cy) <= 1 : ow ? std::abs(wy - cy) <= 9 : std::abs(wy + dy - cy) <= 2 || std::abs(wy - cy) <= 1; };
            for (const lvp::Item& it : o.items) {
                if (it.k == 0 && it.fill == lvp::C_LIQ) { ++got; ++bars; bool f = false; const bool thin = it.b - it.t < 12; for (const auto& w : want) if (fits(w.first, w.second.own, (it.t + it.b) / 2, thin)) f = true; if (!f) ++bad; if (it.l < in.L + 4 + lvp::NAME_W + lvp::BADGE_W + lvp::TAG_W || it.r > in.R - 6 || it.t < o.bandTop || it.b > o.bandBot) ++out; }
                if (it.k == 1 && it.col == lvp::C_LIQ_TXT) { bool f = false; for (const auto& w : want) if (fits(w.first, w.second.own, it.t, false)) { char b[64]; std::snprintf(b, sizeof b, "%lldx-%lld", std::llround((double)w.second.n / norm), w.second.n);
                    if (it.s == b) f = true; else if (bad < 3) std::printf("   %s | by hand %s\n", it.s.c_str(), b); if (span == 18.0 && off == 0 && hm == 37 && w.second.n > 200) std::printf("   12:12 PM: %s\n", it.s.c_str()); top = std::max(top, (double)w.second.n / norm); } if (!f) ++bad; } }
            { size_t rowsWant = 0; for (const auto& w : want) rowsWant += !w.second.own; if (o.liq - o.liqOwn != (int)rowsWant - 0 && o.liqHid == 0) ++bad; if (got != o.liq || o.liqOwn > (int)ownMax || (o.liqHid == 0 && o.liqOwn != (int)ownMax)) ++bad; own += o.liqOwn; }
            noText += o.liqHid; std::vector<Bx> X;   // nothing over anything
            for (const lvp::Item& it : o.items) { if (it.t < o.bandTop || it.k == 2 || (it.k == 1 && it.col == lvp::C_LIQ_TXT)) continue; Bx b; b.q = it.k == 0 && it.fill == lvp::C_LIQ; if (it.k == 0) { b.l = it.l; b.t = it.t; b.r = it.r; b.b = it.b; } else { const int w = tw(it.s, it.fs, it.bold); b.l = it.align == 1 ? it.l - w : it.align == 2 ? it.l - w / 2 : it.l; b.r = b.l + w; b.t = it.t - 6; b.b = it.t + 6; } X.push_back(b); }
            for (const auto& p : o.pos) if (p.on && !p.merged) X.push_back(Bx{ p.x, p.y - 8, p.x + p.w, p.y + 8, false });
            for (size_t i = 0; i < X.size(); ++i) for (size_t j = 0; j < X.size(); ++j) if (i != j && X[i].q && X[i].l < X[j].r && X[j].l < X[i].r && X[i].t < X[j].b && X[j].t < X[i].b) ++over; } }
    C(bad == 0 && bars > 60, std::to_string(views) + " views: " + std::to_string(bars) + " bars, " + std::to_string(bad) + " wrong lots / ratio / row, " + std::to_string(own) + " away from every level; the biggest " + lvp::ratioText(top)); C(out == 0, "every bar from the right edge, right of the tags, inside the band"); C(over == 0, "nothing over a tag, a badge, a name or another bar (" + std::to_string(over) + "); " + std::to_string(noText) + " bars without text on squeezed rows");
    {   lvp::In in; in.G = &G; in.last = 7490.25; in.L = 1000; in.R = 1150; in.top = 20; in.bot = 700; const auto Y = [](double p) { return (int)std::lround(20 + (7510 - p) * 17); }; std::vector<lvp::Lvl> lv; const lvp::Out a = lvp::layout(in, lv, Y, tw);
        lvp::Rest R = lvp::decRest("1000|1798113600|25|4.8|7500=900@1798110000,7495=30@1798110000,7490=30@1798110000", 1000, 600000); in.rest = &R; const lvp::Out b = lvp::layout(in, lv, Y, tw); C(!a.ok && !b.ok, "a 150 px column (squeezed chart): the older badges"); in.R = 1194; const lvp::Out c = lvp::layout(in, lv, Y, tw); C(c.liq == 1 && c.liqMax == 900 && c.liqNorm == 30, "194 px: the bar"); }
    {   // (review) 900 lots at a key level under the header (its strike has no row): not on the first row below
        lvp::In in; in.G = &G; in.last = 7480; in.L = 1000; in.R = 1194; in.top = 20; in.bot = 700; const lvp::Rest R = lvp::decRest("1000|1798113600|25|4.8|7498=900@1798110000,7470=30@1798110000,7465=30@1798110000", 1000, 600000); in.rest = &R; const auto Y = [](double p) { return (int)std::lround(20 + (7500 - p) * 8); }; std::vector<lvp::Lvl> lv(1); lv[0].name = "ONH"; lv[0].px = 7498; const lvp::Out c = lvp::layout(in, lv, Y, tw); C(c.ok && c.liq == 0, "a level under the header: its orders are not drawn on another row"); }
    {   // (15:58 CT) crude's strikes are 0.25 - 0.50 apart: 542 lots at 81.44, nowhere near one, stand out at their own price; text and time
        kol::Grid H = G; for (double& k : H.k) k = 80 + (k - 7490) / 10; lvp::In in; in.G = &H; in.last = 81.2; in.L = 1000; in.R = 1194; in.top = 20; in.bot = 700; const lvp::Rest R = lvp::decRest("1000|1798113600|10|0.12|81.24=542@1798107000,81.25=8@1798113000,80.5=10@1798100000,81=12@1798100000,82=20@1798100000", 1000, 600000); in.rest = &R; const auto Y = [](double p) { return (int)std::lround(20 + (83 - p) * 200); }; std::vector<lvp::Lvl> lv; const lvp::Out c = lvp::layout(in, lv, Y, tw); bool f = false; for (const auto& it : c.items) if (it.k == 1 && it.col == lvp::C_LIQ_TXT && it.t == Y(81.24) && it.s == "46x-550") f = true;
        C(c.ok && c.liqOwn == 1 && f, "550 lots between two strikes: a bar of their own at 81.24, 46x-550"); }
    {   int cr = 0; const std::string g = "1000|1798113600|25|4.8|7500=900@1798110000,7495=30@1798110000"; for (size_t i = 0; i < g.size(); ++i) { std::string b = g; b[i] = 'z'; const lvp::Rest r = lvp::decRest(b, 1500, 600000); lvp::decRest(g.substr(0, i), 1500, 600000); cr += r.on; }
        C(cr == (int)g.size() && !lvp::decRest("", 1, 1).on && lvp::decRest(g, 900000, 600000).why == "old" && lvp::decRest(g, 900, 600000).at.empty() && lvp::decRest("5|0|0|0|", 5, 10).why == "no order record", "garbled, cut, old and empty records: no bars"); }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
