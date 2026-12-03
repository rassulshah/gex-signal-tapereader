// t_lqz.cpp -- LiqZoneLogic.h unit tests (g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror)
#include "LiqZoneLogic.h"
#include <cstdio>
#include <map>
static int fails = 0, passes = 0;
static void C(bool ok, const char* what) { if (ok) ++passes; else { ++fails; std::printf("FAIL %s\n", what); } }
struct Fills { std::map<std::pair<int, long long>, long long> f, c; long long fillAt(int s, long long px) const { auto it = f.find({ s, px }); return it == f.end() ? 0 : it->second; }
    long long cxlAt(int s, long long px) const { auto it = c.find({ s, px }); return it == c.end() ? 0 : it->second; } };
int main() {
    const long long MIN = 60000;
    // a book: bid 1000 / ask 1001 (ticks, band 8); offers 50 lots in every band above, 160 in band [1024,1031] (3.2x), all resting 10 min
    auto mk = [&](long long now, long long bigLots, long long ageMs) { lqz::Book B; B.bid = 1000; B.ask = 1001; B.atr = 12; B.last = 1000;
        for (long long b = 125; b < 140; ++b) { const long long px = b * 8 + 3; B.orders.push_back({ 1, px, b == 128 ? bigLots : 50, now - ageMs, 0 }); }
        for (long long b = 110; b < 125; ++b) { const long long px = b * 8 + 3; B.orders.push_back({ 0, px, 50, now - ageMs, 0 }); }
        return B; };
    Fills F; auto fa = [&](int s, long long px) { return F.fillAt(s, px); }; auto ca = [&](int s, long long px) { return F.cxlAt(s, px); };
    {   lqz::Engine E; E.setParams(lqz::forMarket("ES")); lqz::Ctx c; c.dir = 1; c.org = 900; c.ext = 1001; c.id = 1; c.active = false; E.setContext(c);
        long long t = 10 * MIN; E.step(t, mk(t, 160, 10 * MIN), fa, ca); auto z = E.shown();
        C(z.size() == 1 && z[0].kind == lqz::EXIT && z[0].side == 1 && z[0].lo == 1024 && z[0].ratio > 3.1 && z[0].ratio < 3.3, "EXIT: the 3.2x offer band above price after a bullish Rly");
        C(z.size() == 1 && z[0].line1() == "EXIT 3.2x" && z[0].line2() == "10m", "labels: EXIT 3.2x / 10m");
        lqz::Engine E2; E2.setContext(c); t = 10 * MIN; E2.step(t, mk(t, 160, 2 * MIN), fa, ca); C(E2.shown().empty(), "orders resting only 2 min: no zone (3-min floor)");
        lqz::Engine E3; E3.setContext(c); E3.step(t, mk(t, 90, 10 * MIN), fa, ca); C(E3.shown().empty(), "1.8x: under 2.0x, no zone");
        lqz::Params p; p.minAgeMs = 1000; lqz::Engine E4; E4.setParams(p); C(E4.P.minAgeMs == 180000, "the rest floor is never under 3 min");
        // it stops qualifying: stays 30 s, then gone
        E.step(t + 5000, mk(t + 5000, 50, 10 * MIN), fa, ca); C(E.shown().size() == 1, "weak for 5 s: still shown (30 s grace)");
        E.step(t + 40000, mk(t + 40000, 50, 10 * MIN), fa, ca); C(E.shown().empty(), "weak for 35 s: gone");
        auto ev = E.takeEvents(); C(ev.size() == 2 && ev[0].what == 'A' && ev[1].what == 'X', "events: appear then gone");
        // a 3-min close beyond it removes it at once
        lqz::Engine E5; E5.setContext(c); E5.step(t, mk(t, 160, 10 * MIN), fa, ca); E5.onBarClose(t + 1000, 1033); C(E5.shown().empty(), "a close above an EXIT offer zone: gone at once");
        // no context: no zones
        lqz::Engine E6; E6.step(t, mk(t, 160, 10 * MIN), fa, ca); C(E6.shown().empty(), "no Rly / Cob: no zones"); }
    {   // ENT: bullish Rly 900 -> 1100, pullback area 1023.6 .. 1061.8 -> bands 127 .. 132; price at 1040
        lqz::Engine E; lqz::Ctx c; c.dir = 1; c.org = 900; c.ext = 1100; c.id = 7; c.active = true; E.setContext(c);
        auto bk = [&](long long now, long long bidBig) { lqz::Book B; B.bid = 1040; B.ask = 1041; B.atr = 12; B.last = 1040;
            for (long long b = 115; b < 130; ++b) B.orders.push_back({ 0, b * 8 + 2, b == 128 ? bidBig : 40, now - 10 * MIN, 0 });
            for (long long b = 131; b < 140; ++b) B.orders.push_back({ 1, b * 8 + 2, 40, now - 10 * MIN, 0 });
            return B; };
        long long t = 20 * MIN; Fills G; auto ga = [&](int s, long long px) { return G.fillAt(s, px); }; auto gc = [&](int s, long long px) { return G.cxlAt(s, px); };
        E.step(t, bk(t, 40), ga, gc); bool ent = false; for (auto& z : E.shown()) if (z.kind == lqz::ENT) ent = true; C(!ent, "an even book in the pullback area: no ENT");
        // sellers hit band 128 (1024..1031): 160 lots filled against a band that never showed more than 40 -> 4.0x ice
        G.f[{ 0, 1026 }] = 160; E.step(t + 6000, bk(t + 6000, 40), ga, gc); const std::vector<lqz::Zone> sh = E.shown(); const lqz::Zone* iz = nullptr; for (auto& z : sh) if (z.kind == lqz::ENT) iz = &z;
        // first step baseline was 0 at t; the fill came after
        C(iz && iz->ice && iz->lo == 1024 && iz->ratio >= 3.9 && iz->line1() == "ENT 4.0x", "ice: sold 4x what it showed while holding -> ENT 4.0x ice");
        C(iz && iz->line2().substr(0, 4) == "ice ", "ice line 2 = ice + absorbing time");
        E.onBarClose(t + 9000, 1020); bool still = false; for (auto& z : E.shown()) if (z.kind == lqz::ENT) still = true; C(!still, "a 3-min close below the ENT zone: gone");
        lqz::Ctx c2 = c; c2.active = false; E.setContext(c2); for (auto& z : E.shown()) if (z.kind == lqz::ENT) still = true; C(!still, "pullback over: no ENT"); }
    {   // (1.1.0) three slots: Rly 900 -> 1100 (bull); slot 1 = 976.4..1023.6 (38-62% back), slot 2 = 900..976.4, slot 3 = VWAP 940 +- 3
        lqz::Engine E; lqz::Ctx c; c.dir = 1; c.org = 900; c.ext = 1100; c.id = 9; c.active = true; c.bo = { 955 }; c.vwap = 940; E.setContext(c);
        auto bk = [&](long long now) { lqz::Book B; B.bid = 1070; B.ask = 1071; B.atr = 12; B.last = 1070;
            for (long long b = 100; b < 134; ++b) { long long lots = 40;
                if (b == 126) lots = 100;            // slot 1: 2.5x (band 126 = 1008..1015)
                if (b == 114) lots = 90;             // slot 2: 2.25x, NOT at the breakout (912..919)
                if (b == 119) lots = 85;             // slot 2: 2.1x, at the breakout 955 (band 119 = 952..959)
                if (b == 117) lots = 110;            // slot 3: 2.75x (band 117 = 936..943, VWAP 940)
                B.orders.push_back({ 0, b * 8 + 2, lots, now - 10 * MIN, 0 }); }
            for (long long b = 135; b < 150; ++b) B.orders.push_back({ 1, b * 8 + 2, 40, now - 10 * MIN, 0 });
            return B; };
        Fills G; auto ga = [&](int sd, long long px) { return G.fillAt(sd, px); }; auto gc = [&](int sd, long long px) { return G.cxlAt(sd, px); };
        long long t = 30 * MIN; E.step(t, bk(t), ga, gc); std::map<int, long long> bySlot; int n = 0;
        for (auto& z : E.shown()) if (z.kind == lqz::ENT) { bySlot[z.slot] = z.lo; ++n; }
        C(n == 3 && bySlot[1] == 1008 && bySlot[3] == 936, "three slots, one zone each: 38-62% (2.5x) and VWAP (2.75x)");
        C(bySlot[2] == 952, "slot 2: the band at the broken pivot (2.1x) is picked before a bigger one away from it (2.25x)");
        lqz::Ctx c2 = c; c2.vwap = 1200; c2.id = 10; E.setContext(c2); E.step(t + 6000, bk(t + 6000), ga, gc); bool v3 = false;
        for (auto& z : E.shown()) { if (z.kind == lqz::ENT && z.slot == 3) v3 = true; }
        C(!v3, "VWAP outside the pullback: no slot 3"); }
    {   lqz::Params p; std::string f = "# x\nBAND,10\nRATIO,2.5\nMIN_AGE_S,60\nICE,4\nJUNK,3\n"; const int n = lqz::parseParams(f, p);
        C(n == 3 && p.band == 10 && p.ratioX == 2.5 && p.minAgeMs == 180000 && p.iceX == 4, "params file: values taken, 60 s rest refused (3-min floor)"); }
    std::printf("t_lqz: %d passed, %d failed\n", passes, fails); return fails ? 1 : 0;
}
