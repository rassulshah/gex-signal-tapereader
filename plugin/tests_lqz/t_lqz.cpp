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
    {   lqz::Engine E; E.setParams(lqz::forMarketV13("ES")); lqz::Ctx c; c.dir = 1; c.org = 900; c.ext = 1001; c.id = 1; c.active = false; E.setContext(c);
        long long t = 10 * MIN; E.step(t, mk(t, 160, 10 * MIN), fa, ca); auto z = E.shown();
        C(z.size() == 1 && z[0].kind == lqz::EXIT && z[0].side == 1 && z[0].lo == 1024 && z[0].ratio > 3.1 && z[0].ratio < 3.3, "EXIT: the 3.2x offer band above price after a bullish Rly");
        C(z.size() == 1 && z[0].line1() == "EXIT 3.2x" && z[0].line2() == "10m", "labels: EXIT 3.2x / 10m");
        lqz::Engine E2; E2.setContext(c); t = 10 * MIN; E2.step(t, mk(t, 160, 2 * MIN), fa, ca); C(E2.shown().empty(), "orders resting only 2 min: no zone (3-min floor)");
        lqz::Engine E3; E3.setContext(c); E3.step(t, mk(t, 90, 10 * MIN), fa, ca); C(E3.shown().empty(), "1.8x: under 2.0x, no zone");
        lqz::Params p; p.minAgeMs = 1000; lqz::Engine E4; E4.setParams(p); C(E4.P.minAgeMs == 180000, "the rest floor is never under 3 min");
        // it stops qualifying: stays 30 s, then gone
        E.step(t + 5000, mk(t + 5000, 50, 10 * MIN), fa, ca); C(E.shown().size() == 1, "weak for 5 s: still shown (30 s grace)");
        E.step(t + 40000, mk(t + 40000, 50, 10 * MIN), fa, ca); C(E.shown().empty(), "weak for 35 s: gone");
        auto ev0 = E.takeEvents(); std::vector<lqz::Event> ev; for (auto& e : ev0) if (e.what != 'S') ev.push_back(e);   // V13: shadow lines aside
        C(ev.size() == 2 && ev[0].what == 'A' && ev[1].what == 'X', "events: appear then gone");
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
    {   // ===== V12 (1.2.0): per-market rules. Bullish Rly 900 -> 1100 (band 8); bids below price
        const long long MIN = 60000;
        auto bk = [&](long long now, long long bid, std::vector<std::pair<long long,long long>> big, long long ageMs, long long oldBig) {
            lqz::Book B; B.bid = bid; B.ask = bid + 1; B.atr = 12; B.last = bid;
            for (long long b = 100; b < bid / 8; ++b) { long long lots = 20; for (auto& p : big) if (p.first == b) lots = p.second;
                B.orders.push_back({ 0, b * 8 + 2, lots, now - ageMs, 0 }); }
            if (oldBig > 0) B.orders.push_back({ 0, 120 * 8 + 3, oldBig, now - 120 * MIN, 0 });   // a big OLD bid order (2 h) in band 120
            for (long long b = bid / 8 + 2; b < bid / 8 + 12; ++b) B.orders.push_back({ 1, b * 8 + 2, 20, now - ageMs, 0 });
            return B; };
        Fills G; auto ga = [&](int sd, long long px) { return G.fillAt(sd, px); }; auto gc = [&](int sd, long long px) { return G.cxlAt(sd, px); };
        lqz::Ctx c; c.dir = 1; c.org = 900; c.ext = 1100; c.id = 21; c.active = true; c.ctMin = 600;
        auto entOf = [](const lqz::Engine& E) { const lqz::Zone* r = nullptr; static std::vector<lqz::Zone> keep; keep = E.shown(); for (auto& z : keep) if (z.kind == lqz::ENT) r = &z; return r; };
        // ES: price 1040 = 30% back (under 62%): no ENT yet even with a 3x band at 1000
        lqz::Engine E; E.setParams(lqz::forMarketV13("ES")); E.setContext(c); long long t = 50 * MIN;
        E.step(t, bk(t, 1040, { { 125, 60 } }, 20 * MIN, 0), ga, gc); C(!entOf(E), "ES: ENT waits for the 62% depth");
        // price 970 = 65% back: the biggest FRESH band (band 117 = 936..943, 70 lots, 20 min) is the zone; the 2-hour order in band 120 does not count
        t += 6000; E.step(t, bk(t, 970, { { 117, 70 } }, 20 * MIN, 300), ga, gc); const lqz::Zone* z = entOf(E);
        C(z && z->lo == 936 && z->ratio > 3.0 && !z->solid(), "ES: the biggest fresh band is the ENT zone, old orders ignored, faded");
        C(z && z->line1() == "ENT 3.5x?" && z->line2() == "20m", "label ENT 3.5x? / 20m (size ENT not proven yet)");
        // price trades into it (bid 940), little traded there, then a 3-min close back above it: confirmed (sellers ran out)
        t += 6000; E.step(t, bk(t, 940, { { 117, 70 } }, 20 * MIN, 300), ga, gc); E.onBarClose(t + 1000, 950); z = entOf(E);
        C(z && z->confirmed && z->solid(), "ES: thin prints + a close back above = solid");
        // the same but heavy selling into it (fills > half its lots): not confirmed
        lqz::Engine E2; E2.setParams(lqz::forMarketV13("ES")); E2.setContext(c); Fills H; auto ha = [&](int sd, long long px) { return H.fillAt(sd, px); }; auto hc = [&](int sd, long long px) { return H.cxlAt(sd, px); };
        long long u = 50 * MIN; E2.step(u, bk(u, 970, { { 117, 70 } }, 20 * MIN, 0), ha, hc); u += 6000; E2.step(u, bk(u, 940, { { 117, 70 } }, 20 * MIN, 0), ha, hc);
        H.f[{ 0, 938 }] = 60; u += 6000; E2.step(u, bk(u, 940, { { 117, 70 } }, 20 * MIN, 0), ha, hc); E2.onBarClose(u + 1000, 950); z = entOf(E2);
        C(z && !z->confirmed, "ES: heavy selling into it = not confirmed");
        // CL: any depth; confirmed when the defenders get filled (real trading)
        lqz::Engine E3; E3.setParams(lqz::forMarketV13("CL")); E3.setContext(c); Fills K; auto ka = [&](int sd, long long px) { return K.fillAt(sd, px); }; auto kc = [&](int sd, long long px) { return K.cxlAt(sd, px); };
        long long v = 50 * MIN; E3.step(v, bk(v, 1060, { { 128, 60 } }, 20 * MIN, 0), ka, kc); z = entOf(E3); C(z && z->lo == 1024, "CL: ENT at 20% depth (any depth)");
        v += 6000; E3.step(v, bk(v, 1030, { { 128, 60 } }, 20 * MIN, 0), ka, kc); K.f[{ 0, 1026 }] = 40; v += 6000; E3.step(v, bk(v, 1030, { { 128, 60 } }, 20 * MIN, 0), ka, kc); z = entOf(E3);
        C(z && z->confirmed, "CL: defenders filled = solid");
        // HG: confirmed when fresh orders stack there (lots under 3 min >= the zone's lots)
        lqz::Engine E4; E4.setParams(lqz::forMarketV13("HG")); E4.setContext(c); long long w = 50 * MIN;
        E4.step(w, bk(w, 990, { { 120, 60 } }, 20 * MIN, 0), ga, gc); z = entOf(E4); C(z && z->lo == 960 && !z->confirmed, "HG: ENT faded first");
        w += 6000; { lqz::Book B = bk(w, 962, { { 120, 60 } }, 20 * MIN, 0); B.orders.push_back({ 0, 960, 70, w - 30000, 0 }); E4.step(w, B, ga, gc); } z = entOf(E4);
        C(z && z->confirmed, "HG: fresh stacking = solid");
        // a release window: no new zone
        lqz::Engine E5; E5.setParams(lqz::forMarketV13("ES")); lqz::Ctx cn = c; cn.news = true; E5.setContext(cn); long long x = 50 * MIN;
        E5.step(x, bk(x, 970, { { 117, 70 } }, 20 * MIN, 0), ga, gc); C(!entOf(E5), "release window: no new ENT");
        // GC after 10:45: no new ENT; before: yes
        lqz::Engine E6; E6.setParams(lqz::forMarketV13("GC")); lqz::Ctx cg = c; cg.ctMin = 650; E6.setContext(cg); E6.step(x, bk(x, 1000, { { 118, 70 } }, 20 * MIN, 0), ga, gc); C(!entOf(E6), "GC after 10:45: no ENT");
        lqz::Engine E7; E7.setParams(lqz::forMarketV13("GC")); lqz::Ctx cg2 = c; cg2.ctMin = 600; cg2.id = 22; E7.setContext(cg2); E7.step(x, bk(x, 1000, { { 118, 70 } }, 20 * MIN, 0), ga, gc); C(entOf(E7) != nullptr, "GC before 10:45: ENT");
        // 6E: no ENT; EXIT = the biggest band of OLD orders above price, with "?"
        lqz::Engine E8; E8.setParams(lqz::forMarketV13("EU")); lqz::Ctx ce = c; ce.active = false; E8.setContext(ce);
        { lqz::Book B; B.bid = 1000; B.ask = 1001; B.atr = 12; B.last = 1000;
          for (long long b = 126; b < 140; ++b) B.orders.push_back({ 1, b * 8 + 3, b == 131 ? 200 : 40, x - 20 * MIN, 0 });   // biggest band, but young
          for (long long b = 126; b < 140; ++b) B.orders.push_back({ 1, b * 8 + 4, b == 129 ? 90 : 10, x - 90 * MIN, 0 });  // biggest OLD band = 129
          E8.step(x, B, ga, gc); }
        const std::vector<lqz::Zone> sh = E8.shown(); C(sh.size() == 1 && sh[0].kind == lqz::EXIT && sh[0].lo == 129 * 8 && sh[0].line1().back() == '?', "6E: EXIT = biggest old band, shown with ?");
        lqz::Engine E9; E9.setParams(lqz::forMarketV13("EU")); E9.setContext(c); E9.step(x, bk(x, 970, { { 117, 200 } }, 20 * MIN, 0), ga, gc); C(!entOf(E9), "6E: no ENT size boxes");
        // NG: a big band alone is no ENT; an iceberg is
        lqz::Engine E10; E10.setParams(lqz::forMarketV13("NG")); E10.setContext(c); Fills N; auto na = [&](int sd, long long px) { return N.fillAt(sd, px); }; auto nc = [&](int sd, long long px) { return N.cxlAt(sd, px); };
        long long y = 50 * MIN; E10.step(y, bk(y, 1000, { { 118, 200 } }, 20 * MIN, 0), na, nc); C(!entOf(E10), "NG: size alone = no ENT");
        N.f[{ 0, 962 }] = 100; y += 6000; E10.step(y, bk(y, 1000, { { 120, 20 } }, 20 * MIN, 0), na, nc); z = entOf(E10); C(z && z->ice && z->solid(), "NG: iceberg = ENT ice, solid");
        // GC (12-01 refine): an iceberg in the pullback beats the size band and shows solid without "?"
        lqz::Engine E11; E11.setParams(lqz::forMarketV13("GC")); lqz::Ctx cg3 = c; cg3.id = 23; E11.setContext(cg3); Fills Q; auto qa = [&](int sd, long long px) { return Q.fillAt(sd, px); }; auto qc = [&](int sd, long long px) { return Q.cxlAt(sd, px); };
        long long q = 50 * MIN; E11.step(q, bk(q, 1000, { { 118, 70 } }, 20 * MIN, 0), qa, qc); Q.f[{ 0, 970 }] = 150; q += 6000; E11.step(q, bk(q, 1000, { { 118, 70 } }, 20 * MIN, 0), qa, qc); z = entOf(E11);
        C(z && z->ice && z->solid() && z->line1().back() != '?' && z->lo == 970, "GC: iceberg ENT beats the size band, solid, no ?");
        // params + record
        lqz::Params p; const int n = lqz::parseParams("ENT_RULE,1\nEXIT_RULE,2\nENT_DEPTH,0.5\nENT_CUTOFF_MIN,700\nENT_RULE,7\nFRESH_MAX_S,10\n", p);
        C(n == 4 && p.entRule == 1 && p.exitRule == 2 && p.entDepth == 0.5 && p.entCutoffMin == 700 && p.freshMaxMs == 3600000, "V12 params taken, bad ones refused");
        lqz::Event e{ 1, 'C', *entOf(E3) }; const std::string rl = lqz::recLine(100, e, c, 0.01, nullptr, 1); int bars = 0; for (char ch : rl) if (ch == '|') ++bars;
        C(bars == 20 && rl.substr(rl.size() - 9) == "|1|1|1|-1", "record line carries confirmed / test / rule / pick"); }
    {   // ===== V13 (1.3.0): EXIT = the NEAREST qualifying band; the biggest is recorded as a shadow 'S' (never drawn)
        const long long MIN = 60000; Fills G; auto ga = [&](int sd, long long px) { return G.fillAt(sd, px); }; auto gc = [&](int sd, long long px) { return G.cxlAt(sd, px); };
        auto bk = [&](long long now) { lqz::Book B; B.bid = 1000; B.ask = 1001; B.atr = 12; B.last = 1000;
            for (long long b = 126; b < 142; ++b) B.orders.push_back({ 1, b * 8 + 3, b == 128 ? 45 : b == 134 ? 120 : 20, now - 20 * MIN, 0 });
            for (long long b = 110; b < 124; ++b) B.orders.push_back({ 0, b * 8 + 3, 20, now - 20 * MIN, 0 });
            return B; };
        lqz::Ctx c; c.dir = 1; c.org = 900; c.ext = 1000; c.id = 31; c.active = false; c.ctMin = 600;
        auto exits = [](const lqz::Engine& E) { std::vector<lqz::Zone> v; for (auto& z : E.shown()) if (z.kind == lqz::EXIT) v.push_back(z); return v; };
        lqz::Engine E; E.setParams(lqz::forMarketV13("ES")); E.setContext(c); long long t = 50 * MIN; E.step(t, bk(t), ga, gc);
        std::vector<lqz::Zone> x = exits(E); C(x.size() == 1 && x[0].lo == 128 * 8 && x[0].ratio > 2.0, "ES: EXIT = the nearest band >= 1.3x (45 lots), not the biggest further out");
        std::vector<lqz::Event> ev = E.takeEvents(); int sh = 0; long long shLo = 0; for (auto& e : ev) if (e.what == 'S') { ++sh; shLo = e.z.lo; }
        C(sh == 1 && shLo == 134 * 8, "the biggest band (120 lots) is recorded once as the shadow S");
        t += 6000; E.step(t, bk(t), ga, gc); ev = E.takeEvents(); sh = 0; for (auto& e : ev) if (e.what == 'S') ++sh;
        C(sh == 0, "same biggest band next step: no new shadow line");
        lqz::Params p = lqz::forMarketV13("ES"); C(lqz::parseParams("EXIT_PICK,0\nEXIT_PICK,5\n", p) == 1 && p.exitPick == 0, "EXIT_PICK,0 taken, 5 refused");
        lqz::Engine E2; E2.setParams(p); E2.setContext(c); E2.step(t, bk(t), ga, gc); x = exits(E2); C(x.size() == 1 && x[0].lo == 134 * 8, "EXIT_PICK,0: back to the biggest band");
        ev = E2.takeEvents(); sh = 0; shLo = 0; for (auto& e : ev) if (e.what == 'S') { ++sh; shLo = e.z.lo; } C(sh == 1 && shLo == 128 * 8, "EXIT_PICK,0: the nearest band becomes the shadow");
        lqz::Engine E3; E3.setParams(lqz::forMarketV13("NG")); E3.setContext(c); E3.step(t, bk(t), ga, gc); x = exits(E3);
        C(x.size() == 1 && x[0].lo == 128 * 8, "NG (2x rule): the nearest 2x band, one zone");
        ev = E3.takeEvents(); sh = 0; shLo = 0; for (auto& e : ev) if (e.what == 'S') { ++sh; shLo = e.z.lo; } C(sh == 1 && shLo == 134 * 8, "NG: the strongest 2x band is the shadow");
        lqz::Ctx cn = c; cn.news = true; cn.id = 32; lqz::Engine E4; E4.setParams(lqz::forMarketV13("ES")); E4.setContext(cn); E4.step(t, bk(t), ga, gc); ev = E4.takeEvents(); sh = 0;
        for (auto& e : ev) { if (e.what == 'S') ++sh; }
        C(sh == 0 && exits(E4).empty(), "release window: no EXIT, no shadow");
        lqz::Event se{ 1, 'S', x[0] }; const std::string rl = lqz::recLine(100, se, c, 0.25, nullptr, 0, 1);
        C(rl.substr(0, 6) == "Z|100|" && rl[6] == 'S' && rl.substr(rl.size() - 4) == "|0|1", "shadow record line: what S, rule, pick"); }
    {   // V14 (1.4.0): ONE PRICE each - EXIT read once at the confirmed pullback, S1 / S2 per closed candle, the book walked only then
        const long long M = 60000; Fills F2; auto fa2 = [&](int s, long long px) { return F2.fillAt(s, px); }; auto ca2 = [&](int s, long long px) { return F2.cxlAt(s, px); };
        auto bk = [&](long long now, long long ageMs) { lqz::Book B; B.bid = 960; B.ask = 961; B.atr = 10; B.last = 960;
            for (long long px = 961; px <= 1150; ++px) B.orders.push_back({ 1, px, px == 975 ? 25 : px == 990 ? 60 : px == 1020 ? 50 : px == 1080 ? 80 : 10, now - ageMs, 0 });
            for (long long px = 840; px <= 960; ++px) B.orders.push_back({ 0, px, px == 950 ? 40 : px == 910 ? 70 : 10, now - ageMs, 0 });
            return B; };
        auto g4 = [](const char* m) { lqz::Params p = lqz::forMarket(m); p.exitRule = 4; p.exitTest = std::string(m) == "ES"; return p; };
        lqz::Engine E; E.setParams(g4("GC")); lqz::Ctx c; c.dir = 1; c.org = 900; c.ext = 1000; c.id = 7; c.active = true; c.pext = 960; c.pconf = false; E.setContext(c);
        long long t = 30 * M; C(E.needsBook(), "V14: the pullback starts - the spots need the book");
        E.step(t, bk(t, 10 * M), fa2, ca2); auto z = E.shown(); long long s0 = E.scans;
        int ns = 0; for (auto& q : z) if (q.kind == lqz::ENT) { ++ns; if (q.slot == 1) C(q.lo == 950 && q.hi == 950 && q.line1() == "Lm1 4.0x" && q.line2() == "10m", "V14: S1 = the biggest price 38-62% back, one price, S1 4.0x / 10m");
            if (q.slot == 2) C(q.lo == 910 && q.line1() == "Lm2 7.0x", "V14: S2 = the biggest price 62% back to the origin"); }
        C(ns == 2, "V14: two spots"); C(z.size() == 2, "V14: no EXIT before the pullback is confirmed");
        C(!E.needsBook(), "V14: same candle, nothing to read - the book is not copied");
        E.step(t + 6000, bk(t + 6000, 10 * M), fa2, ca2); C(E.scans == s0, "V14: no walk of the book again on the same candle");
        E.onBarClose(t + 9000, 965); C(!E.needsBook(), "V14b: spots shown = frozen, no read on the next candle");
        E.step(t + 12000, bk(t + 12000, 10 * M), fa2, ca2); C(E.scans == s0, "V14b: no walk of the book while the spots are frozen");
        {   lqz::Engine K; K.setParams(g4("GC")); lqz::Ctx k = c; k.id = 9; K.setContext(k); lqz::Book W = bk(t, 10 * M); for (auto& o : W.orders) if (o.side == 0) o.sz = 10;
            K.step(t, W, fa2, ca2); C(K.shown().empty(), "V14b: no price 2x+ = no spot drawn"); K.onBarClose(t + 1000, 965); C(K.needsBook(), "V14b: none shown yet - read again on the next candle");
            K.step(t + 6000, bk(t + 6000, 10 * M), fa2, ca2); C(K.shown().size() == 2, "V14b: the spots appear when the orders do"); }
        c.pconf = true; E.setContext(c); C(E.needsBook(), "V14: the pullback confirmed - the EXIT read is due");
        E.step(t + 18000, bk(t + 18000, 10 * M), fa2, ca2); z = E.shown(); const lqz::Zone* ex = nullptr; for (auto& q : z) if (q.kind == lqz::EXIT) ex = &q;
        C(ex && ex->lo == 975 && ex->hi == 975 && ex->side == 1 && ex->line1() == "EXIT 2.5x" && ex->line2() == "10m", "V14: EXIT = the NEAREST 2x price above the pullback low (975 2.5x, not the bigger 990)");
        C(!E.needsBook(), "V14: the EXIT is read once - the book is not copied again");
        lqz::Book B2 = bk(t + 24000, 10 * M); for (auto& o : B2.orders) if (o.px == 975) o.sz = 10;
        E.step(t + 24000, B2, fa2, ca2); z = E.shown(); ex = nullptr; for (auto& q : z) if (q.kind == lqz::EXIT) ex = &q; C(ex && ex->lo == 975, "V14: the EXIT is frozen once read");
        c.active = false; E.setContext(c); E.step(t + 30000, bk(t + 30000, 10 * M), fa2, ca2); z = E.shown(); ex = nullptr; int ne = 0;
        for (auto& q : z) { if (q.kind == lqz::EXIT) ex = &q; else ++ne; } C(ex && ne == 2, "V14c: the pullback ended: Lm1 / Lm2 stay with the EXIT");
        E.onBarClose(t + 40000, 976); z = E.shown(); C(z.size() == 2 && z[0].kind == lqz::ENT, "V14: a 3-min close above the EXIT: the EXIT is gone (reached), Lm1 / Lm2 stay");
        E.onBarClose(t + 50000, 899); C(E.shown().empty(), "V14c: a close back below the Rly's origin: Lm1 / Lm2 gone");
        // a close back below the origin ends it; an opposite Rly ends it
        lqz::Engine F; F.setParams(g4("GC")); lqz::Ctx c2 = c; c2.pconf = true; c2.active = false; F.setContext(c2); F.step(t, bk(t, 10 * M), fa2, ca2);
        C(F.shown().size() == 1, "V14: EXIT read on a confirmed pullback"); F.onBarClose(t + 1000, 899); C(F.shown().empty(), "V14: a close below the Rly's origin: the EXIT is gone");
        lqz::Engine G; G.setParams(g4("GC")); G.setContext(c2); G.step(t, bk(t, 10 * M), fa2, ca2); lqz::Ctx c3 = c2; c3.dir = -1; c3.id = 8; c3.pconf = false; G.setContext(c3);
        G.step(t + 6000, bk(t + 6000, 10 * M), fa2, ca2); C(G.shown().empty(), "V14: an opposite Rly: the EXIT is gone");
        // orders resting under 3 min do not count; too thin a book = no EXIT
        lqz::Engine H; H.setParams(g4("GC")); H.setContext(c2); H.step(t, bk(t, 2 * M), fa2, ca2); C(H.shown().empty() && !H.needsBook(), "V14: orders 2 min old: no EXIT, and no second try");
        // ES = "?", 6E = the retest of the extreme
        lqz::Engine I; I.setParams(g4("ES")); I.setContext(c2); I.step(t, bk(t, 10 * M), fa2, ca2); C(I.shown().size() == 1 && I.shown()[0].line1() == "EXIT 2.5x?", "V14: ES EXIT shows ?");
        lqz::Engine J; { lqz::Params pj = lqz::forMarket("6E"); pj.exitRule = 5; pj.exitTest = false; J.setParams(pj); } J.setContext(c2); J.step(t, bk(t, 10 * M), fa2, ca2);
        C(J.shown().size() == 1 && J.shown()[0].lo == 1000 && J.shown()[0].line1() == "EXIT" && J.shown()[0].line2() == "retest", "V14: 6E EXIT = the retest of the Rly extreme");
        {   // V14d rule 6 (the default now): E1 / E2 = the two biggest prices beyond the Rly extreme up to 200%, E1 the nearer, "?"
            lqz::Engine R6; R6.setParams(lqz::forMarket("GC")); R6.setContext(c2); R6.step(t, bk(t, 10 * M), fa2, ca2); auto zz = R6.shown(); std::vector<lqz::Zone> ex6;
            for (auto& q : zz) if (q.kind == lqz::EXIT) ex6.push_back(q);
            C(ex6.size() == 2 && ex6[0].lo == 1020 && ex6[0].line1() == "E1 5.0x?" && ex6[1].lo == 1080 && ex6[1].line1() == "E2 8.0x?", "V14d: E1 1020 5.0x? / E2 1080 8.0x? (the 1150 offers are past 200%)");
            R6.onBarClose(t + 1000, 1021); int ne6 = 0; for (auto& q : R6.shown()) if (q.kind == lqz::EXIT) ++ne6; C(ne6 == 1, "V14d: a close above E1: E1 gone, E2 stays");
            R6.onBarClose(t + 2000, 899); C(R6.shown().empty(), "V14d: a close below the origin: all gone"); }
        // the nightly can switch back to the bands
        lqz::Params pp = lqz::forMarket("GC"); C(lqz::parseParams("EXIT_RULE,1\nENT_RULE,1\nEXIT_X,3\n", pp) == 3 && pp.exitRule == 1 && pp.entRule == 1 && pp.exitX == 3.0, "V14: params EXIT_RULE / ENT_RULE / EXIT_X");
    }
    std::printf("t_lqz: %d passed, %d failed\n", passes, fails); return fails ? 1 : 0;
}
