#include "../GexColLogic.h"
#include <cstdio>
static int fails = 0, passes = 0;
#define C(x, m) do { if (x) ++passes; else { ++fails; std::printf("FAIL %s\n", m); } } while (0)
int main() {
    // ES net GEX per strike, LRA-Dealer-ES.csv 2026-12-03 09:12 CT (the mockup claude.ai/artifact/8ztLbPr8G7eENxspWg9Kch)
    std::vector<gxc::Strike> S = { { 7170.0, -2507561.0 }, { 7175.0, -2150430.0 }, { 7180.0, -2543328.0 }, { 7185.0, -12108640.0 }, { 7190.0, -3790857.0 }, { 7195.0, -1136085.0 }, { 7200.0, -2854766.0 }, { 7205.0, -2028491.0 }, { 7210.0, -35972645.0 }, { 7215.0, -1393313.0 }, { 7220.0, -2448119.0 }, { 7225.0, -406533.0 }, { 7230.0, -3486529.0 }, { 7235.0, -9179545.0 }, { 7240.0, -2843952.0 }, { 7245.0, -1742226.0 }, { 7250.0, -4199232.0 }, { 7255.0, -7079450.0 }, { 7260.0, -67999542.0 }, { 7265.0, -3284069.0 }, { 7270.0, -6474008.0 }, { 7275.0, -2591776.0 }, { 7280.0, -6261044.0 }, { 7285.0, -13544411.0 }, { 7290.0, -1908130.0 }, { 7295.0, -3511422.0 }, { 7300.0, -9398021.0 }, { 7305.0, -4628715.0 }, { 7310.0, -84762678.0 }, { 7315.0, -4867101.0 }, { 7320.0, -5481869.0 }, { 7325.0, -4392086.0 }, { 7330.0, -7760529.0 }, { 7335.0, -26339633.0 }, { 7340.0, -3236440.0 }, { 7345.0, -360387.0 }, { 7350.0, -9079343.0 }, { 7355.0, -2877662.0 }, { 7360.0, -48670511.0 }, { 7365.0, -1546306.0 }, { 7370.0, -4771653.0 }, { 7375.0, -1974162.0 }, { 7380.0, -9921195.0 }, { 7385.0, -97999.0 }, { 7390.0, -14944434.0 }, { 7395.0, -632169.0 }, { 7400.0, 701857.0 }, { 7405.0, -2808185.0 }, { 7410.0, -13944917.0 }, { 7415.0, -1496950.0 }, { 7420.0, 6359448.0 }, { 7425.0, -1015953.0 }, { 7430.0, 474662.0 }, { 7435.0, 6869082.0 }, { 7440.0, 5180127.0 }, { 7445.0, -266834.0 }, { 7450.0, 4336538.0 }, { 7455.0, 3028947.0 }, { 7460.0, 7036643.0 }, { 7465.0, 3939717.0 }, { 7470.0, 9165775.0 }, { 7475.0, 4340003.0 }, { 7480.0, 3318218.0 }, { 7485.0, 6342642.0 }, { 7490.0, 6132854.0 }, { 7495.0, 759557.0 }, { 7500.0, 3496025.0 }, { 7505.0, 2560862.0 }, { 7510.0, 13179452.0 }, { 7515.0, 2583398.0 }, { 7520.0, 6095898.0 }, { 7525.0, 2035970.0 }, { 7530.0, 3854523.0 }, { 7535.0, 1205452.0 }, { 7540.0, -2607213.0 }, { 7545.0, 1562512.0 }, { 7550.0, -3172834.0 }, { 7555.0, 826361.0 }, { 7560.0, 5162872.0 }, { 7565.0, 955548.0 }, { 7570.0, 4187709.0 }, { 7575.0, 320855.0 }, { 7580.0, 3314993.0 }, { 7585.0, 3251008.0 }, { 7590.0, 3405808.0 }, { 7595.0, 136884.0 }, { 7600.0, 2806268.0 } };
    gxc::Engine E; E.setStrikes(S);
    gxc::Ctx c; c.dir = 1; c.org = 7335.75; c.ext = 7367.75; c.pext = 7355; c.active = true; c.id = 1; E.setContext(c);
    C(E.due(), "pullback runs: GE read due"); E.update(); auto m = E.marks();
    C(m.size() == 2 && m[0].label() == "GE1" && m[0].px == 7350 && m[1].label() == "GE2" && m[1].px == 7335, "GE1 7350 / GE2 7335 (ES 12-03 mockup)");
    std::printf("GE1 %.1fx GE2 %.1fx\n", m[0].ratio, m[1].ratio);
    C(!E.due(), "GE frozen once shown"); long long r0 = E.reads; E.onBarClose(7358); C(!E.due() && E.reads == r0, "no read on the next candle");
    c.active = false; c.pconf = true; E.setContext(c); C(E.due(), "pullback confirmed: GT read due"); E.update(); m = E.marks();
    C(m.size() == 4 && m[2].label() == "GT1" && m[2].px == 7380 && m[3].label() == "GT2" && m[3].px == 7390, "GT1 7380 / GT2 7390");
    std::printf("GT1 %.1fx GT2 %.1fx\n", m[2].ratio, m[3].ratio);
    C(m[0].ratioText() == "2.8x" && gxc::amountText(m[0].gex) == "9.1M", "texts 2.8x / 9.1M");
    C(!E.due(), "GT read once"); E.onBarClose(7381); m = E.marks(); C(m.size() == 3 && m[2].label() == "GT2", "close above GT1: GT1 gone");
    E.onBarClose(7335); m = E.marks(); C(m.size() == 0, "close below the origin: all gone");
    gxc::Engine F; F.setStrikes(S); F.setContext(c); F.update(); c.id = 2; c.dir = -1; c.pconf = false; F.setContext(c); C(F.marks().empty(), "opposite Rly drops all");
    gxc::Engine G; std::vector<gxc::Strike> flat; for (int k = 0; k < 40; ++k) flat.push_back({ 7300.0 + 5 * k, 1e6 }); G.setStrikes(flat); gxc::Ctx d = gxc::Ctx(); d.dir = 1; d.org = 7335.75; d.ext = 7367.75; d.active = true; d.id = 3; G.setContext(d); G.update();
    C(G.marks().empty() && !G.due(), "flat GEX: nothing 2x, no second read on the same candle"); G.onBarClose(7360); C(G.due(), "none shown: read again next candle");
    std::printf("t_gxc: %d passed, %d failed\n", passes, fails); return fails ? 1 : 0;
}
