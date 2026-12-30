// t_side1140.cpp - OptLeftLogic 1.14.0 with KeyOptLogic 1.6.2 (Rassul 2026-12-29 19:44 CT, gold 3560: CR on the left, PS in the Levels panel, "should this be CR"): the left column and the Levels
// panel give a strike the same side, always - it changes when a candle closes through it.   g++ -std=c++17 -I.. t_side1140.cpp && ./a.out   (from tests_optprofile)
#include "OptLeftLogic.h"
#include "KeyOptLogic.h"
#include <cstdio>
#include <random>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
int main() {
    // gold's strikes 3500 .. 3625: 3560 with 6,556 puts and 1,414 calls, 3550 with 4,234 puts (his chart); the rest small
    ovl::Hist H; olp::Snap N; for (double k = 3500; k <= 3625; k += 5) { H.k.push_back(k); }
    const size_t n = H.k.size(); H.t.assign(2, 0); H.t[0] = ovl::ctKey(2026, 12, 29, 7 * 3600); H.t[1] = ovl::ctKey(2026, 12, 29, 19 * 3600); H.v.assign(2, std::vector<double>(n, 0.0)); H.p = H.v; N.ok = true; N.t = H.t[1];
    std::vector<double> co(n, 300), po(n, 500); for (size_t i = 0; i < n; ++i) { if (H.k[i] == 3560) { po[i] = 6556; co[i] = 1414; } if (H.k[i] == 3550) { po[i] = 4234; co[i] = 400; } if (H.k[i] == 3600) co[i] = 5700; }
    N.callOI = co; N.putOI = po; N.gex.assign(n, 0.0);
    const double atr = 4.17; auto left = [&](int dir, double org, double ext, double px, double c1, double cx) { return olp::build(H, N, ovl::ctKey(2026, 12, 29, 19 * 3600), 0.0, dir, org, ext, atr, px, std::nan(""), cx, 54.0, std::vector<olp::Move>(), c1); };
    auto name = [](const olp::Out& o, int i) { return i < 0 ? 0.0 : o.rows[(size_t)i].px; };
    { const olp::Out o = left(-1, 3562.4, 3541.3, 3559.6, 3562.0, 3563.8); chk(o.ok && name(o, o.cr) != 3560, "7:44 PM, price 3559.6, the last candle closed at 3562.0: 3560 is not the CR (was CR: his picture)"); }
    { const olp::Out o = left(-1, 3562.4, 3541.3, 3558.6, 3559.8, 3563.8); chk(o.ok && name(o, o.cr) == 3560, "after the 7:45 close at 3559.8: 3560 is the CR"); }
    { const olp::Out o = left(-1, 3562.4, 3541.3, 3561.5, 3559.8, 3561.5); chk(o.ok && name(o, o.cr) == 3560, "price pokes over it inside a candle: still the CR"); }
    { const olp::Out o = left(+1, 3545.0, 3563.8, 3549.0, 3551.0, 3549.0); chk(o.ok && name(o, o.ps) == 3550, "an up wave: price dips under 3550 inside a candle: still the PS"); }
    { const olp::Out o = left(+1, 3545.0, 3563.8, 3549.0, 3549.0, 3549.0); chk(o.ok && name(o, o.ps) != 3550, "a candle closed under 3550: not the PS any more"); }
    { const olp::Out o = left(-1, 3562.4, 3541.3, 3559.6, std::nan(""), 3560.0); chk(o.ok && name(o, o.cr) == 3560, "no completed candle known: price decides, as before"); }
    // the same side on both: any price, any close, any wave - the left's badge at a strike never says the other thing than the panel's rule
    kol::Grid G; G.k = H.k; G.vol.assign(n, 0.0); G.put.assign(n, 0.0); G.oiC = co; G.oiP = po; G.key = H.t[1];
    std::mt19937 rg(7); std::uniform_real_distribution<double> U(-1, 1); int seen = 0, clash = 0, same = 0;
    for (int q = 0; q < 20000; ++q) { const double c1 = 3555 + 30 * U(rg), px = c1 + 9 * U(rg); const int dir = U(rg) > 0 ? 1 : -1; const double ext = dir > 0 ? std::max(px, c1) + 6 * (1 + U(rg)) : std::min(px, c1) - 6 * (1 + U(rg)), org = ext - dir * (15 + 10 * (1 + U(rg))), cx = dir > 0 ? std::min(px, c1) : std::max(px, c1);
        const olp::Out o = left(dir, org, ext, px, c1, cx); if (!o.ok) continue; const kol::Walls w = kol::walls(G, {}, px, std::nan(""), std::nan(""), 41, c1, atr);
        for (int b = 0; b < 2; ++b) { const int i = b ? o.cr : o.ps; if (i < 0) continue; ++seen; const double k = o.rows[(size_t)i].px; const kol::Chip &same_ = b ? w.cr.c : w.ps.c, &other = b ? w.ps.c : w.cr.c; if (other.on && other.k == k) { if (++clash < 4) std::printf("  clash: strike %g left %s, price %.2f close %.2f dir %d kept %d\n", k, b ? "CR" : "PS", px, c1, dir, (int)o.kept); } if (same_.on && same_.k == k) ++same; } }
    chk(seen > 5000 && clash == 0, "20,000 random moments: the two sides never call one strike PS and CR (" + std::to_string(seen) + " badges, " + std::to_string(same) + " the same strike on both, " + std::to_string(clash) + " against)");
    std::printf("t_side1140: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
