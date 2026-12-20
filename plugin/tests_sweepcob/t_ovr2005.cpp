// t_ovr2005.cpp - Price Wave 2.0.5 / AlignRead 1.3.0: THE OVERRIDES (Rassul 2026-12-16 10:31 CT "the bo would need to close below the 3hr that
// closed above and for gold the 3 hr would need to close below the daily that closed above the 3ma", 10:34 "it could also be a 3min close below the
// daily bar that closed abvoe the ma too", 10:36 "i'll take your recommendation", 11:00 "The point is for the rotations to be in the same
// direction"). Logic, SDK-free: ovAt / at() / the post codec (a 1.2.0 7-field post still reads); alOverrides against an independent reference on
// ES (Nov 1 - Dec 16 10:09 AM, the March contract; before Dec 11 the December one + 66.5) and GC (Nov 27 - Dec 16 9:57 AM); his two cases:
// ES 3-hour red from the 8:33 AM 3-minute close (6986.50 < the 8 AM candle's low 6987.25), GC daily red from 4:30 AM (3673.1 < Dec 15's low
// 3673.3); the ES 8:48 AM BD drawn with the override, not without it.
#include "../SweepCobLogic.h"
#include "../AlignRead.h"
#include <cstdio>
#include <fstream>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static std::vector<swc::Bar> load(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
// the reference: straight from the words, O(n^2)
static std::vector<aln::Ov> ref(const std::vector<swc::Bar>& B, const std::vector<swc::HtfC>& C, bool day) {
    std::vector<aln::Ov> o;
    for (size_t i = 0; i < B.size(); ++i) { const long long k = day ? aln::sess(B[i].t) : aln::bkey(B[i].t);
        bool seen = false; for (const auto& x : o) if (x.key == k) seen = true; if (seen) continue;
        const swc::HtfC* c = nullptr; for (const auto& q : C) if (q.key < k) c = &q;
        if (!c || c->side == 0) continue;
        const bool dn = c->side > 0 && B[i].c < c->lo, up = (c->side < 0 || c->side == 2) && B[i].c > c->hi;   // (2.0.9) side = the colour; grey (2) either way
        if (dn || up) { aln::Ov x; x.key = k; x.t = B[i].t; x.col = dn ? -1 : 1; o.push_back(x); } }
    return o; }
int main() {
    chk(std::string(swc::VERSION) == "2.13.5" && std::string(aln::VERSION) == "1.5.0", "Price Wave 2.3.2, AlignRead 1.5.0");
    {   // ovAt / at / codec
        aln::Tl T; T.ms = 5; const long long t = 1797409980; T.curS = aln::sess(t); T.curK = aln::bkey(t); T.dNow = -1; T.hNow = 1;
        aln::Ov o; o.key = T.curK; o.t = t; o.col = -1; T.OH.push_back(o);
        int d = 0, h = 0; aln::at(T, t - 180, d, h); chk(d == -1 && h == 1, "before the flip: the 3-hour's own colour (green)");
        aln::at(T, t, d, h); chk(d == -1 && h == -1, "from the flip candle on: red");
        chk(aln::show(T, t + 900, -1) && !aln::show(T, t - 180, -1), "the gate: a BD after the flip in sync, before it not");
        chk(aln::ovAt(T.OH, T.curK + 1, t + 99999, 1) == 1, "another period: no override");
        aln::Tl R; chk(aln::decode(aln::encode(T), 5, 1000, R) && R.OH.size() == 1 && R.OH[0] == o && R.OD.empty() && R.dNow == -1 && R.hNow == 1, "the post: the override round-trips");
        std::string old = aln::encode(T); for (int k = 0; k < 2; ++k) old = old.substr(0, old.rfind('|'));
        chk(aln::decode(old, 5, 1000, R) && R.OH.empty() && R.hNow == 1, "a 1.2.0 post (7 fields): read, no overrides");
        std::string bad = aln::encode(T); bad.replace(bad.rfind(":-1"), 3, ":0"); chk(!aln::decode(bad, 5, 1000, R), "an override colour other than -1 / +1: rejected");
        aln::Reader Rd; const std::string pv = aln::encode(T); Rd.read(&pv, 5); chk(Rd.show(t + 300, -1) && !Rd.show(t - 180, -1) && Rd.showD(t + 300, -1) == aln::cobWindow(t + 300), "the reader (lsCobSignal, the pane): the same (2.0.9: the Cob gate also 9:30 AM - 4 PM)");
    }
    struct Fx { const char* f; const char* m; double tick; };
    for (const Fx fx : { Fx{ "es3m_1216.txt", "ES", 0.25 }, Fx{ "gc3m_1216.txt", "GC", 0.1 } }) {
        std::vector<swc::Bar> B = load(fx.f); chk(B.size() > 5000, std::string(fx.m) + " fixture (" + std::to_string(B.size()) + ")");
        const swc::Bar form = B.back(); B.pop_back();
        swc::AlignCache C; swc::alignOf(B, &form, 180, fx.m, fx.tick, C);
        chk(!C.cD.empty() && !C.c3.empty(), std::string(fx.m) + ": the walk keeps the candles (" + std::to_string(C.cD.size()) + " days, " + std::to_string(C.c3.size()) + " 3-hour)");
        const auto oD = swc::alOverrides(B, C.cD, true), oH = swc::alOverrides(B, C.c3, false), rD = ref(B, C.cD, true), rH = ref(B, C.c3, false);
        chk(oD.size() == rD.size() && std::equal(oD.begin(), oD.end(), rD.begin()), std::string(fx.m) + ": the days' overrides = the reference (" + std::to_string(oD.size()) + ")");
        chk(oH.size() == rH.size() && std::equal(oH.begin(), oH.end(), rH.begin()), std::string(fx.m) + ": the 3-hour overrides = the reference (" + std::to_string(oH.size()) + ")");
        bool asc = true; for (size_t i = 1; i < oD.size(); ++i) if (oD[i].key <= oD[i - 1].key) asc = false; for (size_t i = 1; i < oH.size(); ++i) if (oH[i].key <= oH[i - 1].key) asc = false;
        chk(asc, std::string(fx.m) + ": one per period, ascending");
        {   bool same = true; for (size_t cut = B.size() / 2; cut < B.size(); cut += B.size() / 7) { std::vector<swc::Bar> P(B.begin(), B.begin() + (long)cut);
                for (const auto& o : swc::alOverrides(P, C.cD, true)) { bool f = false; for (const auto& q : oD) if (q == o) f = true; if (!f) same = false; } }
            chk(same, std::string(fx.m) + ": no repaint - every prefix gives overrides the full run keeps"); }
        if (std::string(fx.m) == "ES") {
            const long long k = aln::bkey(1797409980LL); bool hit = false; for (const auto& o : oH) if (o.key == k && o.t == 1797409980LL && o.col == -1) hit = true;
            chk(hit, "ES: the 3-hour red from the 8:33 AM 3-minute close (6986.50 under the 8 AM candle's low 6987.25)");
            // the 8:48 AM BD: drawn with the override, not without it (daily red, 3-hour green)
            swc::Engine E; E.setMarket("ES", 0.25, 180); for (const auto& b : B) E.addBar(b);
            aln::Tl T; T.ms = 1; T.curS = aln::sess(form.t); T.curK = aln::bkey(form.t); T.dNow = -1; T.hNow = 1;
            const int n = (int)E.B.size(); int a = 0; while (a < n && E.B[(size_t)a].t < 1797404400LL) ++a;   // from 7 AM
            swc::View v; v.l = 0; v.t = 0; v.r = 20000; v.b = 4000; v.first = a; v.last = n - 1; v.bw = 12; v.textH = 14;
            double lo = 1e18, hi = -1e18; for (int i = a; i < n; ++i) { lo = std::min(lo, E.B[i].l); hi = std::max(hi, E.B[i].h); }
            v.X = [a](int j) { return 20.0 + (j - a) * 24.0; }; v.Y = [lo, hi](double p) { return 40.0 + (hi - p) / (hi - lo) * 3900.0; };
            v.textW = [](const std::string& s) { return (int)s.size() * 7 + 2; }; v.lastX = (int)v.X(n - 1) + 13;
            auto bds = [&](const aln::Tl& L) { swc::View u = v; u.gate = [&L](long long t, int d) { return aln::show(L, t, d); }; u.gateC = [&L](long long t, int d) { return aln::showD(L, t, d); };
                int c = 0, at848 = 0; const int x848 = (int)std::lround(v.X([&]() { int i = a; while (i < n && E.B[(size_t)i].t < 1797410880LL) ++i; return i; }()));
                for (const auto& p : swc::zigLayout(E, u, nullptr)) if (p.k == 1 && p.s == "BD" && !p.brk) { ++c; if (std::abs((p.x0 + p.x1) / 2 - x848) <= 14) ++at848; } return std::make_pair(c, at848); };
            const auto none = bds(T); aln::Tl T2 = T; T2.OH = oH; const auto with = bds(T2);
            // (Price Wave 2.6.2, Rassul 2026-12-17 19:36 CT "when there is a bo and a rly , only show Rly") the 8:48 AM BD sits inside the down wave that
            // gets the Rly (the 8:45 - 9:00 AM wave, ratio 3.5): with the override that Rly is drawn and the BD is not; without it neither
            auto rlyOn848 = [&](const aln::Tl& L) { swc::View u = v; u.gate = [&L](long long t, int d) { return aln::show(L, t, d); }; u.gateC = [&L](long long t, int d) { return aln::showD(L, t, d); };
                int i848 = a; while (i848 < n && E.B[(size_t)i848].t < 1797410880LL) ++i848; int we = -1;
                for (const swc::Wave& w : E.W) if (w.dir < 0 && w.s < i848 && i848 <= w.e) we = w.e;
                int c = 0; if (we >= 0) for (const auto& p : swc::zigLayout(E, u, nullptr)) if (p.k == 1 && p.s == "Rly" && std::abs((p.x0 + p.x1) / 2 - (int)std::lround(v.X(we))) <= 14) ++c;
                return c; };
            // (2.13.2) BRK_BIG: without the override the 8:48 AM BD shows anyway - its wave is 3.5x (1.8x+), the hourly against it
            chk(none.second == 1 && with.second == 0 && rlyOn848(T2) == 1 && rlyOn848(T) == 0, "ES: the 8:48 AM BD's wave gets its Rly with the override (" + std::to_string(with.first) + " BD from 7 AM: none at 8:48, the Rly only); without it the BD of the 3.5x wave (2.13.2), no Rly");
        } else {
            // (2.0.9) by the prior-candle rule Dec 15's day is already RED (rotation down, its close under Dec 14's low): the 4:30 AM 3-minute close changes nothing
            const long long k = aln::sess(1797395400LL); bool any = false; for (const auto& o : oD) if (o.key == k) any = true;
            chk(aln::before(C.tlD, k) == -1 && !any, "GC: the daily already red from Dec 15's close (2.0.5: red from the 4:30 AM 3-minute close) - no override needed");
        }
    }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
