// t_px2120.cpp - Price Wave 2.12.0 (Rassul 2026-12-18 17:08 CT "the zig zags should have price not the ratio" [GC 3-hour], 17:09 "3-hour only"
// [the 3-hour and the daily; the 3-minute keeps the ratios], "also you need to tpt the labels like tst  sp ut so they do not overlay the prices").
//  [1] pivotPx: the market's decimals   [2] 3-hour layout: every pivot label is the pivot's price, no ratio; nothing of ours overlaps a price label
//  [3] the 3-minute layout keeps the ratios   [4] the daily (zigRatios) labels: prices
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& w) { std::printf("%s %s\n", c ? "PASS" : "FAIL", w.c_str()); c ? ++np : ++nf; }
static std::vector<swc::Bar> bars(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); std::string l;
    while (std::getline(in, l)) { if (l.empty() || l[0] == '#') continue; swc::Bar b; if (std::sscanf(l.c_str(), "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) B.push_back(b); } return B; }
// 3-hour candles made from his 3-minute bars (t = the candle's END): 17:00, 20:00, ... CT blocks (the 3-minute t is the bar end, local time as UTC)
static std::vector<swc::Bar> to3h(const std::vector<swc::Bar>& M) { std::vector<swc::Bar> H; long long cur = -1;
    for (const swc::Bar& b : M) { const long long st = b.t - 180, k = (st - 17 * 3600) >= 0 ? (st - 17 * 3600) / 10800 : -1 - (-(st - 17 * 3600) - 1) / 10800;
        if (k != cur) { swc::Bar n = b; n.t = 17 * 3600 + (k + 1) * 10800; H.push_back(n); cur = k; }
        else { swc::Bar& h = H.back(); h.h = std::max(h.h, b.h); h.l = std::min(h.l, b.l); h.c = b.c; h.v += b.v; } }
    return H; }
static bool ov(const swc::Prim& a, const swc::Prim& b) { return a.x0 < b.x1 && b.x0 < a.x1 && a.y0 < b.y1 && b.y0 < a.y1; }
static swc::View view(const swc::Engine& T, int first, int last, double pxH) {
    double lo = 1e300, hi = -1e300; for (int i = first; i <= last; ++i) { lo = std::min(lo, T.B[(size_t)i].l); hi = std::max(hi, T.B[(size_t)i].h); }
    swc::View v; v.l = 0; v.r = 20000; v.t = 0; v.b = (int)pxH + 120; v.first = first; v.last = last; v.bw = 7; v.lastX = 20000;
    v.X = [first](int i) { return 20.0 + (i - first) * 14.0; }; v.Y = [lo, hi, pxH](double p) { return 60 + (hi - p) / (hi - lo) * pxH; };
    v.textW = [](const std::string& s) { return (int)s.size() * 7 + 2; }; v.textH = 13; return v; }
int main() {
    chk(std::string(swc::VERSION) == "2.13.9", "Price Wave 2.12.0");
    // (2.12.1, Rassul 17:51 "why did you put so many decimals when gold only has 1") IRT's SYM_TICKINCR and prices are floats: 0.1f = 0.100000001
    chk(swc::pivotPx((float)3739.6, (float)0.1) == "3739.6" && swc::pivotPx((float)7379.5, (float)0.25) == "7379.50" && swc::pivotPx((float)81.25, (float)0.01) == "81.25"
        && swc::pivotPx((float)1.0753, (float)0.00005) == "1.07530" && swc::pivotPx((float)5.1235, (float)0.0005) == "5.1235" && swc::pivotPx((float)4.123, (float)0.001) == "4.123"
        && swc::pivotPx((float)28091.25, (float)0.25) == "28091.25" && swc::pivotPx((float)3680.9, (float)0.1) == "3680.9", "[1b] float ticks / prices as IRT gives them: GC 3739.6 (not 3739.600098), ES, CL, 6E, HG, NG, NQ");
    chk(swc::pivotPx(3739.6, 0.1) == "3739.6" && swc::pivotPx(7379.5, 0.25) == "7379.50" && swc::pivotPx(1.0753, 0.00005) == "1.07530" && swc::pivotPx(5.1235, 0.0005) == "5.1235"
        && swc::pivotPx(57.12, 0.01) == "57.12" && swc::pivotPx(4.123, 0.001) == "4.123" && swc::pivotPx(28091.25, 0.25) == "28091.25", "[1] the price in the market's decimals (GC, ES, 6E, HG, CL, NG, NQ)");
    {   // [2] the 3-hour
        const std::vector<swc::Bar> B = to3h(bars("es_bars.txt")); swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, 10800); for (const swc::Bar& b : B) E.addBar(b);
        const swc::Engine T = swc::liveView(E, nullptr); const int n = (int)T.B.size(), first = std::max(0, n - 160), last = n - 1;
        const swc::View v = view(T, first, last, 2400); const std::vector<swc::Prim> L = swc::zigLayout(E, v, nullptr, &T);
        int piv = 0, price = 0, ratio = 0, overl = 0, labels = 0;
        std::vector<swc::Prim> priceL; for (const swc::Prim& p : L) if (p.k == 1 && p.bar >= 0 && p.bar < n) {
            for (const swc::Wave& w : T.W) if (w.e == p.bar && w.dr > 0) { const double px = w.dir > 0 ? T.B[(size_t)w.e].h : T.B[(size_t)w.e].l;
                if (p.s == swc::pivotPx(px, 0.25)) { ++price; priceL.push_back(p); } if (p.s == swc::ratioText(w.dr, true, w.dir)) ++ratio; } }
        for (const swc::Wave& w : T.W) if (w.dr > 0 && w.e >= first && w.e <= last && !w.live) ++piv;
        for (const swc::Prim& a : priceL) for (const swc::Prim& b : L) { if (&a == &b || !(b.k == 0 || b.k == 1)) continue; if (b.k == 1 && b.s == a.s && b.x0 == a.x0 && b.y0 == a.y0) continue; if (b.k == 1 || b.k == 0) { if (ov(a, b) && b.s != "") ++overl; } }
        for (const swc::Prim& p : L) if (p.k == 1) ++labels;
        std::printf("  ES 3-hour, last 160 candles: %d pivots, %d price labels, %d ratio labels, %d labels in all\n", piv, price, ratio, labels);
        chk(piv > 5 && price >= piv - 1 && ratio == 0, "[2] the 3-hour pivots carry their price, no ratio");
        chk(overl == 0, "[2] no badge or text of ours overlaps a price label (" + std::to_string(overl) + ")"); }
    {   // [3] the 3-minute keeps the ratios
        const std::vector<swc::Bar> B = bars("es_bars.txt"); swc::Engine E; E.setMarket("ES", 0.25, 180); for (size_t i = B.size() - 3000; i < B.size(); ++i) E.addBar(B[i]);
        const swc::Engine T = swc::liveView(E, nullptr); const int n = (int)T.B.size(); const swc::View v = view(T, n - 400, n - 1, 3000);
        int ratio = 0, price = 0; for (const swc::Prim& p : swc::zigLayout(E, v, nullptr, &T)) if (p.k == 1 && p.bar >= 0 && p.bar < n)
            for (const swc::Wave& w : T.W) if (w.e == p.bar && w.dr > 0) { if (p.s == swc::ratioText(w.dr, true, w.dir)) ++ratio; if (p.s == swc::pivotPx(w.dir > 0 ? T.B[(size_t)w.e].h : T.B[(size_t)w.e].l, 0.25)) ++price; }
        chk(ratio > 10 && price == 0, "[3] the 3-minute keeps the ratios (" + std::to_string(ratio) + ")"); }
    {   // [4] the daily
        const std::vector<swc::Bar> B = to3h(bars("es_bars.txt")); swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, 10800); for (const swc::Bar& b : B) E.addBar(b);
        const swc::Engine T = swc::liveView(E, nullptr); const int n = (int)T.B.size(); const swc::View v = view(T, std::max(0, n - 160), n - 1, 2400);
        int price = 0, all = 0; for (const swc::Prim& p : swc::zigRatios(T, v, (int)T.B.size())) { ++all; for (const swc::Wave& w : T.W) if (w.e == p.bar && p.s == swc::pivotPx(w.dir > 0 ? T.B[(size_t)w.e].h : T.B[(size_t)w.e].l, 0.25)) { ++price; break; } }
        chk(all > 5 && price == all, "[4] the daily labels are the pivot prices (" + std::to_string(price) + " of " + std::to_string(all) + ")"); }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf);
    return nf ? 1 : 0;
}
