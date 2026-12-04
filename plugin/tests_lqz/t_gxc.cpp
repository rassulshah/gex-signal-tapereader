#include "../GexColLogic.h"
#include <cstdio>
static int fails = 0, passes = 0;
#define C(x, m) do { if (x) ++passes; else { ++fails; std::printf("FAIL %s\n", m); } } while (0)
int main() {
    // ES net GEX per strike, LRA-Dealer-ES.csv 2026-12-03 09:12 CT (the mockup claude.ai/artifact/8ztLbPr8G7eENxspWg9Kch)
    std::vector<gxc::Strike> S = { { 7170.0, -2507561.0 }, { 7175.0, -2150430.0 }, { 7180.0, -2543328.0 }, { 7185.0, -12108640.0 }, { 7190.0, -3790857.0 }, { 7195.0, -1136085.0 }, { 7200.0, -2854766.0 }, { 7205.0, -2028491.0 }, { 7210.0, -35972645.0 }, { 7215.0, -1393313.0 }, { 7220.0, -2448119.0 }, { 7225.0, -406533.0 }, { 7230.0, -3486529.0 }, { 7235.0, -9179545.0 }, { 7240.0, -2843952.0 }, { 7245.0, -1742226.0 }, { 7250.0, -4199232.0 }, { 7255.0, -7079450.0 }, { 7260.0, -67999542.0 }, { 7265.0, -3284069.0 }, { 7270.0, -6474008.0 }, { 7275.0, -2591776.0 }, { 7280.0, -6261044.0 }, { 7285.0, -13544411.0 }, { 7290.0, -1908130.0 }, { 7295.0, -3511422.0 }, { 7300.0, -9398021.0 }, { 7305.0, -4628715.0 }, { 7310.0, -84762678.0 }, { 7315.0, -4867101.0 }, { 7320.0, -5481869.0 }, { 7325.0, -4392086.0 }, { 7330.0, -7760529.0 }, { 7335.0, -26339633.0 }, { 7340.0, -3236440.0 }, { 7345.0, -360387.0 }, { 7350.0, -9079343.0 }, { 7355.0, -2877662.0 }, { 7360.0, -48670511.0 }, { 7365.0, -1546306.0 }, { 7370.0, -4771653.0 }, { 7375.0, -1974162.0 }, { 7380.0, -9921195.0 }, { 7385.0, -97999.0 }, { 7390.0, -14944434.0 }, { 7395.0, -632169.0 }, { 7400.0, 701857.0 }, { 7405.0, -2808185.0 }, { 7410.0, -13944917.0 }, { 7415.0, -1496950.0 }, { 7420.0, 6359448.0 }, { 7425.0, -1015953.0 }, { 7430.0, 474662.0 }, { 7435.0, 6869082.0 }, { 7440.0, 5180127.0 }, { 7445.0, -266834.0 }, { 7450.0, 4336538.0 }, { 7455.0, 3028947.0 }, { 7460.0, 7036643.0 }, { 7465.0, 3939717.0 }, { 7470.0, 9165775.0 }, { 7475.0, 4340003.0 }, { 7480.0, 3318218.0 }, { 7485.0, 6342642.0 }, { 7490.0, 6132854.0 }, { 7495.0, 759557.0 }, { 7500.0, 3496025.0 }, { 7505.0, 2560862.0 }, { 7510.0, 13179452.0 }, { 7515.0, 2583398.0 }, { 7520.0, 6095898.0 }, { 7525.0, 2035970.0 }, { 7530.0, 3854523.0 }, { 7535.0, 1205452.0 }, { 7540.0, -2607213.0 }, { 7545.0, 1562512.0 }, { 7550.0, -3172834.0 }, { 7555.0, 826361.0 }, { 7560.0, 5162872.0 }, { 7565.0, 955548.0 }, { 7570.0, 4187709.0 }, { 7575.0, 320855.0 }, { 7580.0, 3314993.0 }, { 7585.0, 3251008.0 }, { 7590.0, 3405808.0 }, { 7595.0, 136884.0 }, { 7600.0, 2806268.0 } };
    gxc::Engine E; E.setStrikes(S);
    gxc::Ctx c; c.dir = 1; c.org = 7335.75; c.ext = 7367.75; c.pext = 7355; c.active = true; c.id = 1; E.setContext(c);
    // 1.2.0 (Rassul 2026-12-04): ONE entry = the biggest |GEX| strike 38.2% .. 100% back (7335.75 .. 7355.5): 7350, 9.1M vs median 3.06M = 3.0x
    C(E.due(), "pullback runs: GE read due"); E.update(); auto m = E.marks();
    C(m.size() == 3 && m[0].label() == "GE1" && m[0].px == 7350 && m[0].ratioText() == "3.0x", "one GE: 7350 3.0x (1.3.0: the GTs read at identification too)");
    C(gxc::priceText(m[0].px, 0.25) == "7350.00" && gxc::priceText(7350, 5) == "7350" && gxc::priceText(1.0825, 0.00005) == "1.08250", "price text by tick");
    C(!E.due(), "GE frozen once shown"); long long r0 = E.reads; E.onBarClose(7358); C(!E.due() && E.reads == r0, "no read on the next candle");
    c.active = false; c.pconf = true; E.setContext(c); C(!E.due(), "1.3.0: pullback confirmed - nothing new to read (exits fixed at identification)"); E.update(); m = E.marks();
    C(m.size() == 3 && m[1].label() == "GT1" && m[1].px == 7380 && m[2].label() == "GT2" && m[2].px == 7390, "GT1 7380 / GT2 7390 (2 exits kept)");
    C(!E.due(), "GT read once"); E.onBarClose(7381); m = E.marks(); C(m.size() == 2 && m[1].label() == "GT2", "close above GT1: GT1 gone");
    E.onBarClose(7335); m = E.marks(); C(m.size() == 0, "close below the origin: all gone");
    gxc::Engine F; F.setStrikes(S); F.setContext(c); F.update(); c.id = 2; c.dir = -1; c.pconf = false; F.setContext(c); C(F.marks().empty(), "opposite Rly drops all");
    {   // no minimum: a flat profile still shows its biggest (the first in the zone) at 1.0x - a badge on every Rly
        gxc::Engine G; std::vector<gxc::Strike> flat; for (int k = 0; k < 40; ++k) flat.push_back({ 7300.0 + 5 * k, 1e6 }); G.setStrikes(flat);
        gxc::Ctx d; d.dir = 1; d.org = 7335.75; d.ext = 7367.75; d.active = true; d.pconf = true; d.id = 3; G.setContext(d); G.update(); auto q = G.marks();
        C(q.size() == 3 && q[0].kind == gxc::GE && q[0].ratioText() == "1.0x", "flat: 1 GE + 2 GT, no minimum"); }
    {   // one strike in the zone is enough
        gxc::Engine G; G.setStrikes({ { 7340, 5e6 }, { 7380, 1e6 } }); gxc::Ctx d; d.dir = 1; d.org = 7335.75; d.ext = 7367.75; d.active = true; d.pconf = true; d.id = 4; G.setContext(d); G.update();
        auto q = G.marks(); C(q.size() == 2 && q[0].px == 7340 && q[1].px == 7380, "a single strike per range shows"); }
    {   // the Vol use: the session set is thin above the Rly high -> the fallback (this + the prior session) is read; the zone keeps the session
        gxc::Engine V; std::vector<gxc::Strike> sess = { { 7340, 1, 500 }, { 7345, 1, 900 }, { 7350, 1, 400 }, { 7360, 1, 300 }, { 7368, 1, 50 } };
        std::vector<gxc::Strike> all = sess; all.push_back({ 7375, 1, 2000 }); all.push_back({ 7385, 1, 3000 }); all.push_back({ 7395, 1, 1000 });
        V.setStrikes(sess); V.setFallback(all); gxc::Ctx d; d.dir = 1; d.org = 7335.75; d.ext = 7367.75; d.active = true; d.pconf = true; d.id = 5; V.setContext(d); V.update();
        auto q = V.marks(); for (auto& x : q) std::printf("vol %s %.0f %.1fx\n", x.label().c_str(), x.px, x.ratio);
        C(q.size() == 3 && q[0].px == 7345 && q[1].px == 7375 && q[2].px == 7385, "Vol: entry from the session (7345), exits from session + prior (7375, 7385)"); }
    {   // 1.1.0 ABSOLUTE GEX (MenthorQ SPX abs_gex mapped to ES, 2026-12-03 10:52 CT): one GE (the biggest abs in 38.2-100%), the GTs by abs
        std::vector<gxc::Strike> A = { { 7290, -1072836, 14795625 }, { 7295, -1951700, 7998640 }, { 7300, -7537672, 17125450 }, { 7305, -2452344, 9237884 }, { 7310, -75760255, 157370369 }, { 7315, -2756723, 8974236 }, { 7320, -2565354, 15352771 }, { 7325, -2836386, 8380265 }, { 7330, -4035003, 44526258 }, { 7335, -20384968, 61511159 }, { 7340, -3096959, 19355580 }, { 7345, -1033879, 17227859 }, { 7350, -6350357, 23670930 }, { 7355, -1755528, 19712213 }, { 7360, -43271946, 160276900 }, { 7365, -1416148, 17194643 }, { 7370, -2847434, 28099255 }, { 7375, -1362683, 15810243 }, { 7380, -7406402, 26359280 }, { 7385, 385846, 62814017 }, { 7390, -15460783, 36403664 }, { 7395, -593679, 16418360 }, { 7400, 1542088, 26115588 }, { 7405, -4681640, 24033549 }, { 7410, -18695768, 359222051 }, { 7415, -4088995, 50472881 }, { 7420, 11671941, 54316876 }, { 7425, -2329517, 39588903 }, { 7430, 1814344, 47717216 }, { 7435, 14138742, 86106791 }, { 7440, 11332328, 43953814 }, { 7445, 1561109, 24805602 }, { 7450, 8552684, 32585271 }, { 7455, 7655169, 20436966 }, { 7460, 14525973, 157230428 }, { 7465, 8132618, 16488655 }, { 7470, 14883649, 30974648 }, { 7475, 8150560, 17757272 }, { 7480, 5837288, 16499701 } };
        gxc::Engine H; H.setStrikes(A); gxc::Ctx h; h.dir = 1; h.org = 7335.75; h.ext = 7367.75; h.pext = 7355; h.active = true; h.pconf = true; h.id = 9; H.setContext(h); H.update();
        auto mm = H.marks(); for (auto& q : mm) std::printf("abs %s %.0f %.1fx %s net %.0f\n", q.label().c_str(), q.px, q.ratio, gxc::amountText(q.size).c_str(), q.gex);
        C(mm.size() == 3 && mm[0].kind == gxc::GE && mm[1].label() == "GT1" && mm[1].px == 7385 && mm[1].gex > 0, "abs GEX: 1 GE + GT1 7385 (net +) + GT2");
        C(gxc::amountText(62.4e6) == "62M", "whole-number amount 62M"); }
    {   // 1.3.0 (Rassul 2026-12-04 09:55-10:00 CT) the Vol entry from the Rly's own candles; tick decimals; exits from their own set
        C(gxc::priceText(82.29999, (double)0.01f) == "82.30" && gxc::priceText(82.5, (double)0.01f) == "82.50" && gxc::tickDecimals((double)0.01f) == 2
          && gxc::tickDecimals(0.25) == 2 && gxc::tickDecimals(0.00005) == 5 && gxc::tickDecimals(5) == 0 && gxc::priceText(7350.25, 0.25) == "7350.25", "tick decimals from a float tick: 82.30, not 82.29999");
        // CL 2026-12-04 down Rly (his drawn profile): start 82.57, low 81.65; the candles' rows (float prices as IRT gives them)
        const std::vector<double> H = { 82.40f, 82.57f, 82.50f, 82.31f, 82.24f, 82.05f, 81.90f }, L = { 82.30f, 82.38f, 82.20f, 82.15f, 81.98f, 81.80f, 81.65f };
        C(gxc::originBar(H, L, 6, -1, 82.57, (double)0.01f) == 1, "start candle = the one whose high is the origin 82.57");
        C(gxc::originBar(H, L, 6, -1, 83.00, (double)0.01f) == -1 && gxc::originBar(H, L, 9, -1, 82.57, 0.01) == -1 && gxc::originBar(H, L, 6, 1, 81.65, 0.01) == 6, "not found / bad index / up Rly (low = origin)");
        std::vector<std::vector<std::pair<double, double> > > rows = {
            { { 82.57f, 40 }, { 82.50f, 120 }, { 82.45f, 150 }, { 82.40f, 90 } },
            { { 82.30f, 210 }, { 82.25f, 300 }, { 82.22f, 380 }, { 82.21999f, 140 }, { 82.20f, 260 } },   // 82.21999 = the same row as 82.22
            { { 82.22f, 200 }, { 82.15f, 310 }, { 82.10f, 280 } },
            { { 82.05f, 330 }, { 82.00f, 500 }, { 81.95f, 260 } },   // 82.00 sits ON the 38.2% line (82.00) - inside, but smaller than 82.22's 720
            { { 81.90f, 900 }, { 81.80f, 600 }, { 81.65f, 300 } } };   // the biggest overall is 81.90 - past the 38.2% line: not an entry
        const std::vector<gxc::Strike> R = gxc::rlyProfile(rows, (double)0.01f);
        double at22 = 0; for (const gxc::Strike& x : R) if (std::fabs(x.px - 82.22) < 0.005) at22 = x.abs;
        C(at22 == 720 && R.size() == 16, "1-tick rows, 82.21999 merged into 82.22 (720)");
        gxc::Engine V; V.setStrikes(R); V.setExitStrikes({ { 81.40, 1, 5000 }, { 81.20, 1, 9000 }, { 82.40, 1, 99999 } }, {});
        gxc::Ctx d; d.dir = -1; d.org = 82.57; d.ext = 81.65; d.active = true; d.id = 77; V.setContext(d); C(V.due(), "Rly identified: read due"); V.update();
        auto mm = V.marks();
        C(mm.size() == 3 && mm[0].kind == gxc::GE && gxc::priceText(mm[0].px, 0.01) == "82.22", "Vol entry = 82.22 (his yellow line), not 81.90 past the 38.2% line");
        C(gxc::priceText(mm[1].px, 0.01) == "81.40" && gxc::priceText(mm[2].px, 0.01) == "81.20", "exits from their own set, beyond the low (82.40 on the wrong side ignored)");
        V.setStrikes({ { 82.50, 1, 1e9 } }); V.onBarClose(81.80); V.update(); C(gxc::priceText(V.marks()[0].px, 0.01) == "82.22" && !V.due(), "fixed: later candles never move it");
        gxc::Engine W; W.setExitStrikes({ { 81.40, 1, 5000 } }, {}); W.setContext(d); C(W.due(), "no rows yet: due"); W.update(); C(W.due() == false && W.marks().size() == 1 && W.marks()[0].kind == gxc::GT, "no Rly rows yet: the exit shows, the entry tried once this candle"); W.onBarClose(81.9); C(W.due(), "tried again next candle");
        W.clearNodes(); C(W.strikes().empty(), "node lists released");
    }
    {   // 1.3.1 (2026-12-04 12:17 CT GC): IRT restarted after the pullback ended - the Rly still in play is read once
        gxc::Engine R; R.setStrikes(S); gxc::Ctx r; r.dir = 1; r.org = 7335.75; r.ext = 7367.75; r.pext = 7355; r.active = false; r.pconf = true; r.id = 11; R.setContext(r);
        C(R.due(), "restart after the pullback: read due"); R.update(); auto rm = R.marks(); C(rm.size() == 3 && rm[0].px == 7350, "restart: GE + 2 GT shown"); C(!R.due(), "restart: read once");
        gxc::Engine Z; gxc::Ctx z; Z.setContext(z); C(!Z.due(), "no Rly: nothing due");
    }
    std::printf("t_gxc: %d passed, %d failed\n", passes, fails); return fails ? 1 : 0;
}
