// t_num.cpp - OptLeftLogic 1.5.1 (Rassul 2026-12-23 10:24 CT, his ES chart: a red "62.7k" beside a longer green bar at 7391): the number beside a strike is the longer
// bar's, in its colour; a PS / CR badge keeps its own side; the badge ratio goes above the badge where the HOD / LOD table cuts it. g++ -std=c++17 -I.. t_num.cpp
#include "../OptLeftLogic.h"
#include <cstdio>
#include <random>
static int n = 0, nf = 0;
#define C(c) do { ++n; if (!(c)) { ++nf; std::printf("FAIL %d %s\n", __LINE__, #c); } } while (0)
static const olp::Item* at(const olp::Draw& d, int y0, int y1, int x0, int x1) { for (const olp::Item& it : d.items) if (it.k == 1 && it.t >= y0 && it.t <= y1 && it.l >= x0 && it.l <= x1) return &it; return nullptr; }
static const olp::Item* txt(const olp::Draw& d, const std::string& s) { for (const olp::Item& it : d.items) if (it.k == 1 && it.s == s) return &it; return nullptr; }
static olp::Row row(double k, double pO, double pV, double cO, double cV) { olp::Row r; r.k = r.px = k; r.putOI = pO; r.putVol = pV; r.callOI = cO; r.callVol = cV; return r; }
int main()
{
    olp::Out o; o.ok = true; o.oiOk = true; o.dir = -1; o.tExt = 9 * 3600 + 21 * 60; o.src = "SPX";
    o.rows = { row(7386, 1300, 48000, 9000, 24000), row(7391, 40000, 34500, 18700, 44000), row(7396, 800, 27000, 5000, 46600), row(7401, 0, 21000, 200, 38100), row(7406, 400, 18000, 4900, 47700), row(7411, 0, 11000, 300, 42200) };
    o.ps = 0; o.cr = 4; o.gMax = 1; o.rows[1].mG = true; o.typP = 27000; o.typC = 37000; for (const auto& r : o.rows) o.mx = std::max(o.mx, std::max(olp::putInt(r), olp::callInt(r)));
    auto yOf = [](double p) { return 450 - (int)std::lround((p - 7386) * 8.6); };
    auto all = [](int, int, int, int) { return true; };
    {   const olp::Draw d = olp::layout(o, yOf, all, 5, 60, 480, 0, "");
        C(d.ok && d.shown == 6); C(txt(d, "74.5k") && txt(d, "74.5k")->col == olp::C_PUT && !txt(d, "62.7k"));   // his 7391
        C(txt(d, "52.6k") && txt(d, "52.6k")->col == olp::C_CALL && txt(d, "49.3k") && txt(d, "49.3k")->col == olp::C_PUT && txt(d, "51.6k")->col == olp::C_CALL);
        C(txt(d, "1.8x") && txt(d, "1.8x")->t == 466 && txt(d, "1.4x")->t == yOf(7406) + 16); }
    {   // the table starts at 465: the ratio goes above the PS badge
        const olp::Draw d = olp::layout(o, yOf, all, 5, 60, 465, 0, ""); C(txt(d, "1.8x") && txt(d, "1.8x")->t == 434 && txt(d, "1.4x")->t == yOf(7406) + 16);
        const olp::Draw e = olp::layout(o, yOf, [](int, int t, int, int b) { return b <= 466 || t >= 700; }, 5, 60, 730, 0, ""); C(txt(e, "1.8x") && txt(e, "1.8x")->t == 434); }
    {   // a badge keeps its own side even when the other bar is longer
        olp::Out q = o; q.rows[4] = row(7406, 90000, 1000, 5000, 47600); q.mx = 91000; const olp::Draw d = olp::layout(q, yOf, all, 5, 60, 480, 0, ""); C(txt(d, "52.6k") && txt(d, "52.6k")->col == olp::C_CALL && !txt(d, "91.0k")); }
    {   // (1.5.2) the zone: his CR 7396 (zone 7393.81 - 7396.00), the real 3-minute closes from the 9:21 low to 10:51
        olp::Out z; z.dir = -1; z.zone = true; z.zLo = 7393.81; z.zHi = 7396;
        std::vector<double> c = { 7381.5, 7384.25, 7389, 7387.75, 7391.75, 7390.25, 7388.5, 7392.25, 7393.5, 7396.5, 7393.5, 7392, 7386.75, 7385.75, 7388.25, 7391.25, 7390, 7388.75, 7389, 7387.5, 7392.75, 7392.25, 7393, 7394.25, 7397, 7395.25, 7397.5, 7396.75, 7396.75, 7395.5 };
        C(olp::zoneEnd(c, 0, z) == -1); c.push_back(7394.25); C(olp::zoneEnd(c, 0, z) == -1);   // under it: to the last candle
        c.push_back(7396.5); C(olp::zoneEnd(c, 0, z) == -1); c.push_back(7397); C(olp::zoneEnd(c, 0, z) == 31); c.push_back(7399); C(olp::zoneEnd(c, 0, z) == 31); c.push_back(7395); C(olp::zoneEnd(c, 0, z) == -1);   // one running candle over it: still on; two: ended at the first; back under: on again
        z.dir = 1; C(olp::zoneEnd({ 7400, 7393, 7392, 7395 }, 0, z) == -1 && olp::zoneEnd({ 7400, 7395, 7393, 7392 }, 0, z) == 2 && olp::zoneEnd({ 7390 }, 0, z) == -1 && olp::zoneEnd({}, 0, z) == -1 && olp::zoneEnd({ 7400, 7390, NAN, 7391 }, 0, z) == -1 && olp::zoneEnd({ 7400, 7390, 7391, NAN }, 0, z) == -1);
        z.zone = false; C(olp::zoneEnd(c, 0, z) == -1); }
    {   // (1.5.3) the closing grid: 12-24-2026 (Thursday) closes at noon, 12-25 is closed, 12-28 is Monday
        auto k = [](int mo, int d, int h, int m) { return ovl::ctKey(mo < 3 ? 2027 : 2026, mo, d, h * 3600 + m * 60); };
        C(olp::usable(k(12, 23, 14, 59), k(12, 23, 20, 0)) && olp::usable(k(12, 23, 14, 59), k(12, 24, 7, 0)) && !olp::usable(k(12, 23, 14, 59), k(12, 24, 9, 1)));
        C(olp::usable(k(12, 24, 11, 58), k(12, 24, 12, 20)) && olp::usable(k(12, 24, 11, 58), k(12, 24, 12, 31)) && olp::usable(k(12, 24, 11, 58), k(12, 24, 17, 30)) && olp::usable(k(12, 24, 11, 58), k(12, 25, 10, 0)) && olp::usable(k(12, 24, 11, 58), k(12, 27, 18, 0)) && olp::usable(k(12, 24, 11, 58), k(12, 28, 8, 29)) && !olp::usable(k(12, 24, 11, 58), k(12, 28, 8, 30)));
        C(!olp::usable(k(12, 24, 9, 58), k(12, 25, 10, 0)) && !olp::usable(k(12, 23, 14, 59), k(12, 25, 10, 0)) && !olp::usable(k(12, 24, 11, 0), k(12, 24, 12, 10)));
        C(olp::usable(k(12, 31, 14, 59), k(1, 1, 12, 0)) && olp::usable(k(12, 31, 14, 59), k(1, 3, 19, 0)) && olp::usable(k(12, 31, 14, 59), k(1, 4, 8, 0)) && !olp::usable(k(12, 30, 14, 59), k(1, 1, 12, 0))); }
    std::mt19937 g(7); int bad = 0, rows = 0;
    for (int t = 0; t < 4000; ++t) { olp::Out q; q.ok = q.oiOk = true; q.dir = g() % 2 ? 1 : -1; q.tExt = 36000; const int m = 3 + (int)(g() % 6);
        for (int i = 0; i < m; ++i) q.rows.push_back(row(7380 + 5 * i, g() % 90000, g() % 90000, g() % 90000, g() % 90000)); if (g() % 3) q.ps = (int)(g() % m); if (g() % 3) q.cr = (int)(g() % m); if (q.ps == q.cr) q.cr = -1;
        q.typP = q.typC = 20000; for (const auto& r : q.rows) q.mx = std::max(q.mx, std::max(olp::putInt(r), olp::callInt(r)));
        auto Y = [](double p) { return 420 - (int)((p - 7380) * 8); }; const olp::Draw d = olp::layout(q, Y, all, 0, 0, 480, 0, "");
        for (int i = 0; i < m; ++i) { const double P = q.rows[i].putOI + q.rows[i].putVol, K = q.rows[i].callOI + q.rows[i].callVol; const bool put = i == q.ps || (i != q.cr && P >= K); const int y = Y(q.rows[i].px); if (y < 44) continue;
            const olp::Item* it = at(d, y + (put ? 3 : -3), y + (put ? 3 : -3), 45, 70); ++rows; bool wide = false; for (const olp::Item& z : d.items) wide |= z.k == 1 && z.s == "mV,OI" && std::abs(z.t - y) < 8; if (!it || it->s != (wide ? olp::shortAmount(put ? P : K) : ovl::amountText(put ? P : K)) || it->col != (put ? olp::C_PUT : olp::C_CALL)) ++bad; } }
    C(bad == 0 && rows > 15000); std::printf("random rows %d, wrong %d\n%s: %d checks, %d failed\n", rows, bad, nf ? "FAILED" : "ALL PASS", n, nf); return nf;
}
