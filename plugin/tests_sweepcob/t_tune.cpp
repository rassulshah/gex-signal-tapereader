// t_tune.cpp -- SweepCobLogic.h 1.1.0: the tuned thresholds. (1) with the defaults every wave is exactly as before; (2) the strict
// file check; (3) a tuned value changes only what it should; (4) scan = true adds the sweep / extreme flags and changes nothing else.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_tune.cpp -o t_tune && ./t_tune
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
static int fails = 0, passes = 0;
static void C(bool ok, const char* what) { if (ok) ++passes; else { ++fails; std::printf("FAIL %s\n", what); } }
static std::vector<swc::Bar> load(const char* p) { std::vector<swc::Bar> v; std::ifstream in(p); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) v.push_back(b); return v; }
static bool same(const swc::Wave& a, const swc::Wave& b) { return a.s == b.s && a.e == b.e && a.conf == b.conf && a.dir == b.dir && a.size == b.size && a.dr == b.dr && a.cob == b.cob && a.lvp == b.lvp && a.fail == b.fail && a.pbOf == b.pbOf && a.lv == b.lv; }
static bool T(std::initializer_list<const char*> l, const char* m, double& c, double& v, std::string& why) { std::vector<std::string> L; for (const char* s : l) L.push_back(s); return swc::tune(L, m, c, v, why); }
int main() {
    const std::vector<swc::Bar> B = load("es_bars.txt"); C(B.size() > 20000, "real bars loaded");
    swc::Engine D; D.setMarket("ES", 0.25, 180); for (const swc::Bar& b : B) D.addBar(b);
    C(D.cobDr == 1.8 && D.lvpDr == 0.7, "defaults are his 1.8 / 0.7");
    C(D.cobs_ == 81 && D.lvps_ == 26 && D.fails_ == 34 && D.offExt_ == 64, "defaults give the 1.0.5 counts (81 Cobs, 26 Lvp, 34 Fail, 64 not at the extreme)");
    {   // scan adds the flags, changes nothing else; every Cob has its flags set
        swc::Engine S; S.scan = true; S.setMarket("ES", 0.25, 180); C(S.scan, "scan survives setMarket"); for (const swc::Bar& b : B) S.addBar(b);
        bool eq = S.W.size() == D.W.size(), flags = true; long sw = 0, cand = 0;
        for (size_t k = 0; eq && k < S.W.size(); ++k) { if (!same(S.W[k], D.W[k])) eq = false; const swc::Wave& w = S.W[k]; if (w.cob && (w.sw != w.lv || !w.ext)) flags = false; if (!w.sw.empty()) ++sw;
            if (!w.sw.empty() && w.ext && w.dr >= 1.8 - 1e-9) { ++cand; if (!w.cob) flags = false; } }
        C(eq, "scan = true: every wave identical"); C(flags && cand == 81, "the flags rebuild the Cob set: swept + at the extreme + 1.8 = the 81 Cobs"); C(sw > 81, "sweeps under 1.8 are recorded for the grid");
        for (size_t k = 0; k < D.W.size(); ++k) if (!D.W[k].sw.empty() || D.W[k].ext || D.W[k].sl) { C(false, "the chart engine (scan off) leaves the flags empty"); break; }
        // (1.1.1) the local-sweep flag: the origin is beyond an earlier same-side pivot at most 30 bars back and the pivot bar closed back through it
        long nl = 0, badl = 0;
        for (size_t k = 0; k < S.W.size(); ++k) { const swc::Wave& w = S.W[k]; if (!w.sl) continue; ++nl; bool ok = false;
            for (size_t q = k; q-- > 0;) { const swc::Wave& p = S.W[q]; if (p.dir != w.dir) continue; if (w.s - p.s > swc::LOCAL_BARS) break;
                if (w.dir > 0 ? (w.origin < p.origin && S.B[(size_t)w.e].c > p.origin) : (w.origin > p.origin && S.B[(size_t)w.e].c < p.origin)) { ok = true; break; } }
            if (!ok) ++badl; }
        C(nl > 500 && badl == 0, "every local-sweep flag has its swept pivot within 30 bars and the close back through it");
    }
    {   // a tuned value: 2.2 keeps only the Cobs of 2.2+, and every one of them was a Cob at 1.8
        swc::Engine H; H.cobDr = 2.2; H.setMarket("ES", 0.25, 180); C(H.cobDr == 2.2, "a tuned value survives setMarket / reset"); for (const swc::Bar& b : B) H.addBar(b);
        long n = 0, bad = 0; for (size_t k = 0; k < H.W.size(); ++k) if (H.W[k].cob) { ++n; if (H.W[k].dr < 2.2 - 1e-9 || !D.W[k].cob) ++bad; }
        long want = 0; for (const swc::Wave& w : D.W) if (w.cob && w.dr >= 2.2 - 1e-9) ++want;
        C(n == want && bad == 0 && n > 0 && n < 81, "COB_DR 2.2: exactly the 1.8 Cobs that reach 2.2");
        swc::Engine V; V.lvpDr = 0.5; V.setMarket("ES", 0.25, 180); for (const swc::Bar& b : B) V.addBar(b);
        C(V.cobs_ == 81 && V.lvps_ < 26 && V.lvps_ > 0, "LVP_DR 0.5: same Cobs, fewer Lvp");
    }
    {   // the file check
        double c = 0, v = 0; std::string why;
        C(T({ "VERSION,1", "MARKET,ES", "COB_DR,2.0", "LVP_DR,0.6", "ASOF,2026-11-29" }, "ES", c, v, why) && c == 2.0 && v == 0.6, "a good file is read");
        C(T({ "VERSION,1\r", "MARKET,ES\r", "COB_DR,1.5\r", "LVP_DR,0.9\r" }, "ES", c, v, why) && c == 1.5 && v == 0.9, "CRLF and the band edges are fine");
        c = 7; v = 7;
        C(!T({ "MARKET,ES", "VERSION,1", "COB_DR,2.0", "LVP_DR,0.6" }, "ES", c, v, why), "VERSION must be first");
        C(!T({ "VERSION,2", "MARKET,ES", "COB_DR,2.0", "LVP_DR,0.6" }, "ES", c, v, why), "another version is refused");
        C(!T({ "VERSION,1", "MARKET,NQ", "COB_DR,2.0", "LVP_DR,0.6" }, "ES", c, v, why), "another market is refused");
        C(!T({ "VERSION,1", "MARKET,ES", "COB_DR,2.6", "LVP_DR,0.6" }, "ES", c, v, why), "COB_DR over the band is refused");
        C(!T({ "VERSION,1", "MARKET,ES", "COB_DR,1.4", "LVP_DR,0.6" }, "ES", c, v, why), "COB_DR under the band is refused");
        C(!T({ "VERSION,1", "MARKET,ES", "COB_DR,2.0", "LVP_DR,1.0" }, "ES", c, v, why), "LVP_DR over the band is refused");
        C(!T({ "VERSION,1", "MARKET,ES", "COB_DR,2.0x", "LVP_DR,0.6" }, "ES", c, v, why), "a half-number is refused");
        C(!T({ "VERSION,1", "MARKET,ES", "COB_DR,nan", "LVP_DR,0.6" }, "ES", c, v, why), "nan is refused");
        C(!T({ "VERSION,1", "MARKET,ES", "COB_DR,2.0" }, "ES", c, v, why), "a missing value is refused");
        C(!T({ "VERSION,1", "MARKET,ES", "COB_DR,2.0", "COB_DR,2.1", "LVP_DR,0.6" }, "ES", c, v, why), "a doubled line is refused");
        C(!T({ "VERSION,1", "MARKET,ES", "COB_DR,2.0", "LVP_DR,0.6", "EXTRA,1" }, "ES", c, v, why), "an unknown line is refused");
        C(!T({}, "ES", c, v, why), "an empty file is refused");
        C(c == 7 && v == 7, "a refused file changes nothing");
    }
    std::printf("t_tune: %d passed, %d failed\n", passes, fails); return fails ? 1 : 0;
}
