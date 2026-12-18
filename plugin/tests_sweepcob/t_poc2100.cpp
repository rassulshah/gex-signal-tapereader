// t_poc2100.cpp - Price Wave 2.10.0 / RangeRLogic 1.2.0 (Rassul 2026-12-18):
//  (A) 11:39 CT "i want to add 1 more thing about the universal trigger .. for bullish , price needs to close above the poc of the candle and vice
//      versa for bearish"; 12:1x "Skip the POC check" when the candle's volume at price is not loaded: the trigger's 6th condition.
//  (B) 11:42 / 12:1x "i want the same rule for poc , basically if the lpoc or poc is more than 80, move it higher , but still below 50": P's 80% rule.
// Fixtures: his ES 3-minute bars (23,880 candles) and the 3-hour ES chart; synthetic wave profiles for (B).
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <memory>
#include <string>
#include <vector>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& w) { std::printf("%s %s\n", c ? "PASS" : "FAIL", w.c_str()); c ? ++np : ++nf; }
static std::vector<swc::Bar> bars(const char* f) {
    std::vector<swc::Bar> B; std::ifstream in(f); std::string line;
    while (std::getline(in, line)) { if (line.empty() || line[0] == '#') continue; swc::Bar b; if (std::sscanf(line.c_str(), "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) B.push_back(b); }
    return B;
}
// kind: 0 no reader, 1 NAN for every candle, 2 the high, 3 the low, 4 the middle (rounded to the tick)
static swc::Engine run(const std::vector<swc::Bar>& B, double tick, int spb, int kind, long long* calls) {
    swc::Engine E; if (spb == 10800) E.htfMode = true; E.setMarket("ES", tick, spb);
    const std::vector<swc::Bar>* pb = &B;
    if (kind) E.cpocAt = [pb, kind, calls, tick](int j) -> double { if (calls) ++*calls; if (j < 0 || j >= (int)pb->size()) return NAN; const swc::Bar& b = (*pb)[(size_t)j];
        if (kind == 1) return NAN; if (kind == 2) return b.h; if (kind == 3) return b.l; return std::round((b.h + b.l) / 2 / tick) * tick; };
    for (const swc::Bar& b : B) E.addBar(b);
    return E;
}
static int count(const swc::Engine& E, int d) { int n = 0; for (signed char r : E.rr.rv) if (r == d) ++n; return n; }
static bool sameSide(const swc::Engine& A, const swc::Engine& B, int d) { if (A.rr.rv.size() != B.rr.rv.size()) return false;
    for (size_t i = 0; i < A.rr.rv.size(); ++i) if ((A.rr.rv[i] == d) != (B.rr.rv[i] == d)) return false; return true; }
static swc::WavePoc wp(int dir, const std::vector<std::pair<double, double> >& rows) {   // a 12-box wave 100 -> 112 (bull) / 112 -> 100 (bear)
    swc::WavePoc P; P.dir = dir; P.org = dir > 0 ? 100 : 112; P.ext = dir > 0 ? 112 : 100; P.rows = rows; swc::wavePocPick(P, 0.25); return P; }
static double ret(const swc::WavePoc& P, double px) { return (P.ext - px) / (P.ext - P.org); }

int main() {
    chk(std::string(swc::VERSION) == "2.10.0" && std::string(rgr::VERSION) == "1.2.0", "Price Wave 2.10.0, RangeRLogic 1.2.0");
    // (A) the 6th condition
    struct Fx { const char* f; double tick; int spb; } fx[] = { { "es_bars.txt", 0.25, 180 }, { "htf_es3h_1215.txt", 0.25, 10800 } };
    for (const Fx& x : fx) {
        const std::vector<swc::Bar> B = bars(x.f); const std::string tag = std::string(x.f) + " (" + std::to_string(B.size()) + " candles): ";
        long long cN = 0, cH = 0, cL = 0, cM = 0;
        const swc::Engine E0 = run(B, x.tick, x.spb, 0, nullptr), EN = run(B, x.tick, x.spb, 1, &cN), EH = run(B, x.tick, x.spb, 2, &cH), EL = run(B, x.tick, x.spb, 3, &cL), EM = run(B, x.tick, x.spb, 4, &cM);
        std::printf("%sR green / red: no reader %d / %d, not loaded %d / %d, POC = high %d / %d, POC = low %d / %d, POC = middle %d / %d; reader asked %lld times\n", tag.c_str(),
            count(E0, 1), count(E0, -1), count(EN, 1), count(EN, -1), count(EH, 1), count(EH, -1), count(EL, 1), count(EL, -1), count(EM, 1), count(EM, -1), cN);
        chk(E0.rr.rv == EN.rr.rv && count(E0, 1) > 0 && count(E0, -1) > 0, tag + "POC not loaded = the check skipped (the same R's as with no reader)");
        chk(count(EH, 1) == 0 && sameSide(EH, E0, -1), tag + "POC at the candle high: no green R (a close cannot be above it); the red R's unchanged");
        chk(count(EL, -1) == 0 && sameSide(EL, E0, 1), tag + "POC at the candle low: no red R; the green R's unchanged");
        bool past = true; int fewer = 0; for (size_t i = 0; i < EM.rr.rv.size(); ++i) { const int r = EM.rr.rv[i]; if (!r) continue; const swc::Bar& b = B[i];
            const long long ct = std::llround(b.c / x.tick), pt = std::llround(std::round((b.h + b.l) / 2 / x.tick)); if (!(r > 0 ? ct > pt : ct < pt)) past = false; }
        for (size_t i = 0; i < E0.rr.rv.size(); ++i) if (E0.rr.rv[i] && EM.rr.rv[i] != E0.rr.rv[i]) ++fewer;
        chk(past, tag + "POC in the middle: every R closes at least a tick past it (" + std::to_string(count(EM, 1) + count(EM, -1)) + " R's, " + std::to_string(fewer) + " of the 5-condition R's dropped)");
        chk(cN > 0 && cN * 5 < (long long)B.size(), tag + "the POC is asked only for candles that passed the other 5 (" + std::to_string(cN) + " of " + std::to_string(B.size()) + ")");
        chk(cH >= cN && cL >= cN, tag + "a candle failing only the POC does not use the pivot up: later candles of the window are asked too (" + std::to_string(cH) + " / " + std::to_string(cL) + " asks)");
        // the R after the tests and the delta arrow read the same R (trigR): with the POC at the high no green R after a test
        const swc::Engine V = swc::liveView(EH, nullptr); bool noGreen = true; for (const swc::Wave& w : V.W) if (w.rev >= 0 && -w.dir > 0) noGreen = false;
        chk(noGreen, tag + "the R after a test reads the same trigger (POC at the high: no green R after a test)");
    }
    // (B) P's 80% rule (bull wave 100 -> 112, 12 boxes of 1.0; the 50% = 106)
    {   std::vector<std::pair<double, double> > R; for (double p = 100; p < 112; p += 0.25) R.push_back(std::make_pair(p, 10.0));
        auto with = [&](std::vector<std::pair<double, double> > r, double px, double v) { for (auto& q : r) if (std::fabs(q.first - px) < 1e-9) q.second = v; return r; };
        // box 0 heavy (P at 100.5 = 95.8% back), box 3 heavy (103.5 = 70.8%)
        std::vector<std::pair<double, double> > a = with(with(R, 100.5, 400), 103.5, 300);
        swc::WavePoc P = wp(1, a);
        chk(P.ok && std::fabs(P.pocPx - 103.5) < 1e-9 && std::fabs(P.poc0 - 100.5) < 1e-9 && ret(P, P.pocPx) <= 0.80 && ret(P, P.pocPx) >= 0.5,
            "80% rule: P 100.5 (96% back) moves up to the next highlighted box, 103.5 (71% back), still at or below the 50% (got " + std::to_string(P.pocPx) + ")");
        swc::WavePoc Q = wp(1, with(R, 100.5, 400));
        chk(Q.ok && std::fabs(Q.pocPx - 100.5) < 1e-9 && !std::isfinite(Q.poc0), "80% rule: no other highlighted box in the origin half = P stays (100.5)");
        swc::WavePoc S2 = wp(1, with(with(R, 102.75, 400), 104.5, 300));
        chk(S2.ok && std::fabs(S2.pocPx - 102.75) < 1e-9 && !std::isfinite(S2.poc0), "80% rule: P 102.75 (77% back, not deeper than 80%) stays");
        swc::WavePoc S4 = wp(1, with(with(R, 102.25, 400), 104.5, 300));
        chk(S4.ok && std::fabs(S4.pocPx - 104.5) < 1e-9, "80% rule: P 102.25 (81% back) moves up to 104.5 (63% back)");
        swc::WavePoc S3 = wp(1, with(with(R, 101.0, 400), 101.75, 350));
        chk(S3.ok && ret(S3, S3.pocPx) >= 0.5, "80% rule: the move never goes past the 50%");
        swc::WavePoc T = wp(1, with(with(R, 100.5, 400), 108.5, 300));
        chk(T.ok && std::fabs(T.pocPx - 100.5) < 1e-9, "80% rule: a highlighted box past the 50% is not used (P stays 100.5)");
        // bear mirror: 112 -> 100, box 11 (111-112) heavy at 111.5, box 8 (108-109) heavy at 108.5 (70.8% back)
        swc::WavePoc Bm = wp(-1, with(with(R, 111.5, 400), 108.5, 300));
        chk(Bm.ok && std::fabs(Bm.pocPx - 108.5) < 1e-9 && std::fabs(Bm.poc0 - 111.5) < 1e-9, "80% rule, bear: P 111.5 (96% back) moves down to 108.5 (71% back) (got " + std::to_string(Bm.pocPx) + ")");
        swc::WavePoc Bs = wp(-1, with(R, 108.5, 400));
        chk(Bs.ok && std::fabs(Bs.pocPx - 108.5) < 1e-9 && !std::isfinite(Bs.poc0), "80% rule, bear: a P no deeper than 80% is not moved");
    }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf);
    return nf ? 1 : 0;
}
