// t_vr1300.cpp - VolRangeLogic 1.30.0 / RangeRLogic 1.2.0 / lsRangeRead 1.31.0 (Rassul 2026-12-18 11:39 CT "i want to add 1 more thing about the
// universal trigger .. for bullish , price needs to close above the poc of the candle and vice versa for bearish"; 12:1x "Skip the POC check" when not
// loaded, "Read it themselves"): the Range pane's R also closes past the candle's own volume POC (Engine::cpocAt; lsRangeRead reads IRT's).
// Fixtures: ES Dec 11 (es_1211.txt), HG Dec 11 (hg_1211.txt) 3-minute bars from his charts.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. -I<plugin> t_vr1300.cpp -o t && ./t
#include "../VolRangeLogic.h"
#include <cstdio>
#include <fstream>
static int np = 0, nf = 0;
static void C(bool c, const std::string& w) { std::printf("%s %s\n", c ? "PASS" : "FAIL", w.c_str()); c ? ++np : ++nf; }
static std::vector<vrr::Bar> load(const char* f) {
    std::vector<vrr::Bar> B; std::ifstream in(f); std::string l;
    while (std::getline(in, l)) { if (l.empty() || l[0] == '#') continue; vrr::Bar b; if (std::sscanf(l.c_str(), "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) B.push_back(b); }
    return B;
}
// kind 0 no reader, 1 not loaded (NAN), 2 the high, 3 the low, 4 the middle (rounded to the tick)
static vrr::Engine build(const std::vector<vrr::Bar>& B, const char* m, double tick, int kind, long long* asks) {
    vrr::Engine E; E.mode = vrr::RANGE; E.tick = tick; E.spb = 180; E.mkt = m; E.hlOn = true;
    const std::vector<vrr::Bar>* pb = &B;
    if (kind) E.cpocAt = [pb, kind, tick, asks](int j) -> double { if (asks) ++*asks; if (j < 0 || j >= (int)pb->size()) return NAN; const vrr::Bar& b = (*pb)[(size_t)j];
        return kind == 1 ? NAN : kind == 2 ? b.h : kind == 3 ? b.l : std::round((b.h + b.l) / 2 / tick) * tick; };
    for (const vrr::Bar& b : B) E.addBar(b, b.t);
    return E;
}
static int cnt(const vrr::Engine& E, int d) { int n = 0; for (signed char r : E.rv) if (r == d) ++n; return n; }
static bool same(const vrr::Engine& A, const vrr::Engine& B, int d) { if (A.rv.size() != B.rv.size()) return false; for (size_t i = 0; i < A.rv.size(); ++i) if ((A.rv[i] == d) != (B.rv[i] == d)) return false; return true; }
int main() {
    C(std::string(vrr::VERSION) == "1.30.0" && std::string(rgr::VERSION) == "1.5.0" && rgr::POC_ON, "VolRangeLogic 1.30.0, RangeRLogic 1.5.0 (the POC check on)");   // (RangeRLogic 1.5.0, Rassul 2026-12-24 19:32 CT "update R on the range to also include the condition of a close above the bars poc for bullish and vice versa.") was 1.4.0, off
    struct Fx { const char* f; const char* m; double tick; } fx[] = { { "es_1211.txt", "ES", 0.25 }, { "hg_1211.txt", "HG", 0.0005 } };
    for (const Fx& x : fx) {
        const std::vector<vrr::Bar> B = load(x.f); const std::string tag = std::string(x.m) + " (" + std::to_string(B.size()) + " candles): ";
        long long aN = 0;
        const vrr::Engine E0 = build(B, x.m, x.tick, 0, nullptr), EN = build(B, x.m, x.tick, 1, &aN), EH = build(B, x.m, x.tick, 2, nullptr), EL = build(B, x.m, x.tick, 3, nullptr), EM = build(B, x.m, x.tick, 4, nullptr);
        std::printf("%sR green / red: no reader %d / %d, not loaded %d / %d, POC high %d / %d, POC low %d / %d, POC middle %d / %d; asked %lld\n", tag.c_str(),
            cnt(E0, 1), cnt(E0, -1), cnt(EN, 1), cnt(EN, -1), cnt(EH, 1), cnt(EH, -1), cnt(EL, 1), cnt(EL, -1), cnt(EM, 1), cnt(EM, -1), aN);
        C(E0.rv == EN.rv && cnt(E0, 1) + cnt(E0, -1) > 0, tag + "POC not loaded = skipped: the same R's as before");
        // (1.5.0) the POC counts again (1.4.0: the same R's wherever the POC was, never asked)
        C(cnt(EH, 1) == 0 && same(EH, E0, -1), tag + "POC at the candle high: no green R (a close is never above it), the red R's as before");
        C(cnt(EL, -1) == 0 && same(EL, E0, 1), tag + "POC at the candle low: no red R, the green R's as before");
        bool past = true; for (size_t i = 0; i < EM.rv.size(); ++i) if (EM.rv[i]) { const long long ct = std::llround(B[i].c / x.tick), pt = std::llround((B[i].h + B[i].l) / 2 / x.tick); if (!(EM.rv[i] > 0 ? ct > pt : ct < pt)) past = false; }
        C(past && cnt(EM, 1) + cnt(EM, -1) > 0, tag + "POC in the middle: every R closes past it");
        C(aN == cnt(EN, 1) + cnt(EN, -1), tag + "the POC is asked once per candle that passed the other rules (" + std::to_string(aN) + ")");
        // the Volume pane keeps no R (unchanged)
        vrr::Engine V; V.mode = vrr::VOL; V.tick = x.tick; V.spb = 180; V.mkt = x.m; long long aV = 0; V.cpocAt = [&aV](int) { ++aV; return NAN; }; for (const vrr::Bar& b : B) V.addBar(b, b.t);
        C(aV == 0, tag + "the Volume pane never asks for a POC");
    }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf);
    return nf ? 1 : 0;
}
