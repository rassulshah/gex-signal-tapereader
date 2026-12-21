// test_bo1300_trig.cpp -- lsBreakout 1.31.0 / BreakoutLogic 1.30.0 ([7] the 6th condition, close past the candle POC); lsBreakout 1.30.0 / BreakoutLogic 1.29.0 (Rassul 2026-12-18 10:01 CT "we will use this as a universal trigger ...
// anywhere we use a trgger", 10:5x "Use the trigger" for the PB Rev): the Rev after a Pb (and the Rly Pboc thrust, BRO) = THE UNIVERSAL TRIGGER.
// Real 3-minute bars (ES / NQ / GC week, ES 10-28..30, 6E 11-04..05), one straight pass and a bar-by-bar replay.
//  [1] every Rev / BRO re-checked by an independent rule (own ATR 3 / ATR 8, own range ticks): expansion after contraction, colour, the Pb
//      pivot bar or one of the 3 after it, low under the pivot bar's high and within 1 x ATR 8 of its low (bear mirror), close past the prior bar
//  [2] it is the FIRST bar from the pivot that passes        [3] trigger Revs exist in every market; old-rule counts printed beside them
//  [4] BKO_REV_TRIG / revTrig = false gives the 1.27.4 thrust Revs (the old suites build with it)
//  [5] bar-by-bar replay = one straight pass, a decided Rev never changes (no repaint)      [6] version 1.30.0
//  [7] (1.30.0) the close past the candle's volume POC: not loaded = skipped; POC at the high = no bull Rev; at the low = no bear Rev
#include "BreakoutLogic.h"
#include <fstream>
#include <cstdio>
#include <cstring>
#include <set>
static int fails = 0, passes = 0;
#define CHECK(c, m) do { if (c) ++passes; else { ++fails; std::printf("FAIL %s\n", std::string(m).c_str()); } } while (0)
static const long long OFF = 2082844800LL;
static std::vector<bko::In> load(const std::string& f) {
    std::vector<bko::In> B; std::ifstream in(f); std::string l;
    while (std::getline(in, l)) {
        int y, mo, d, h, mi, se; double o, hi, lo, c, v;
        const char* s = l.c_str(); if (l.size() > 2 && l[1] == '|') s += 2;
        if (std::sscanf(s, "%d-%d-%d %d:%d:%d|%lf|%lf|%lf|%lf|%lf", &y, &mo, &d, &h, &mi, &se, &o, &hi, &lo, &c, &v) != 11) continue;
        bko::In b; b.days = svl::daysFromCivil(y, mo, d); b.endSec = h * 3600 + mi * 60 + se; b.t = (long long)b.days * 86400 + b.endSec + OFF;
        b.ok = true; b.o = o; b.h = hi; b.l = lo; b.c = c; b.vol = (long long)v; B.push_back(b);
    }
    return B;
}
static std::string hm(long long t) { const long long s = (t - OFF) % 86400; char b[16]; std::snprintf(b, sizeof b, "%02lld:%02lld", s / 3600, (s / 60) % 60); return b; }
// the independent rule: own exponential ATR 3 / ATR 8 of the true range in ticks, own whole-tick ranges
struct Ind { std::vector<double> a3, a8, v; };
static Ind ind(const std::vector<bko::In>& B, double tk) {
    Ind X; double pc = NAN;
    for (const bko::In& b : B) {
        const double r = b.h - b.l; double tr = r; if (std::isfinite(pc)) tr = std::max(r, std::max(std::fabs(b.h - pc), std::fabs(b.l - pc))); pc = b.c;
        const double t = tr / tk;
        if (X.a3.empty()) { X.a3.push_back(t); X.a8.push_back(t); } else { X.a3.push_back(X.a3.back() + 0.5 * (t - X.a3.back())); X.a8.push_back(X.a8.back() + 2.0 / 9.0 * (t - X.a8.back())); }
        X.v.push_back(r > 0 ? (double)std::llround(r / tk) : 0.0);
    }
    return X;
}
static bool passes_(const std::vector<bko::In>& B, const Ind& X, double tk, int p, int j, int d, std::string* why) {
    auto no = [&](const char* w) { if (why) *why = w; return false; };
    if (j < 1 || j < p || j - p > 3) return no("not the pivot bar or one of the 3 after it");
    const bko::In& b = B[(size_t)j]; const bko::In& pr = B[(size_t)j - 1]; const bko::In& pv = B[(size_t)p];
    if (!(d > 0 ? b.c > b.o : b.c < b.o)) return no("colour");
    if (rgr::EXPANSION_ON && !(X.v[(size_t)j] > X.v[(size_t)j - 1] && X.v[(size_t)j] > X.a3[(size_t)j] + 1e-9 && X.a3[(size_t)j] > X.a8[(size_t)j] + 1e-12)) return no("expansion");   // (RangeRLogic 1.4.0, Rassul 2026-12-21 04:42 CT "update universal trigger to green bar , close above high and vice versa": no expansion, no POC)
    // (RangeRLogic 1.3.0, Rassul 2026-12-18 18:42 CT "contraction is not required") no contraction test
    if (!(d > 0 ? b.l < pv.h - tk * 0.1 : b.h > pv.l + tk * 0.1)) return no("not under the pivot bar's high");
    const double a8 = X.a8[(size_t)j] * tk + 1e-9;
    if (d > 0 ? b.l - pv.l > a8 : pv.h - b.h > a8) return no("more than 1 x ATR 8 from the pivot");
    if (!(d > 0 ? b.c > pr.h + 1e-9 : b.c < pr.l - 1e-9)) return no("no strong close");
    return true;
}
static int idx(const std::vector<bko::In>& B, long long t) { for (size_t i = 0; i < B.size(); ++i) if (B[i].t == t) return (int)i; return -1; }

int main() {
    std::printf("test_bo1300_trig (BreakoutLogic %s)\n", bko::VERSION);
    CHECK(std::string(bko::VERSION) == "1.30.0", "[6] version 1.30.0");
    struct M { const char* f; double tk; const char* name; } MK[] = { { "wk_ES_3m.txt", 0.25, "ES wk" }, { "wk_NQ_3m.txt", 0.25, "NQ wk" }, { "wk_GC_3m.txt", 0.1, "GC wk" },
        { "es_2026-10-28_30_3m.txt", 0.25, "ES 10-28" }, { "eu_1104_1105_3m.txt", 0.00005, "6E 11-04" } };
    int allT = 0, allL = 0;
    for (const M& m : MK) {
        const std::vector<bko::In> B = load(m.f); CHECK(B.size() > 300, std::string("[0] fixture ") + m.f);
        if (B.size() < 300) continue;
        bko::Engine E; E.update(B, (long)B.size(), B[0].t, m.tk, 180, 510, 900);
        bko::Engine L; L.revTrig = false; L.update(B, (long)B.size(), B[0].t, m.tk, 180, 510, 900);
        CHECK(E.revTrig && !L.revTrig, "[4] the switch");
        const Ind X = ind(B, m.tk);
        int nT = 0, bad = 0, notFirst = 0, same = 0;
        auto chk = [&](const std::map<long long, bko::RevMark>& R, const char* kind) {
            for (const auto& kv : R) { const bko::RevMark& r = kv.second; ++nT;
                const int p = idx(B, r.tp), j = idx(B, r.tr); std::string why;
                if (p < 0 || j < 0 || !passes_(B, X, m.tk, p, j, r.dir, &why)) { ++bad; if (bad <= 3) std::printf("  %s %s Rev %s (pivot %s): %s\n", m.name, kind, hm(r.tr).c_str(), hm(r.tp).c_str(), why.c_str()); continue; }
                for (int k = p; k < j; ++k) if (passes_(B, X, m.tk, p, k, r.dir, nullptr)) { ++notFirst; std::printf("  %s %s Rev %s: %s passed first\n", m.name, kind, hm(r.tr).c_str(), hm(B[(size_t)k].t).c_str()); break; }
            } };
        chk(E.rev, "Rev"); chk(E.rro, "BRO");
        for (const auto& kv : E.rev) { const auto it = L.rev.find(kv.first); if (it != L.rev.end() && it->second.tr == kv.second.tr) ++same; }
        const int nL = (int)(L.rev.size() + L.rro.size());
        std::printf("  %s: trigger Rev %zu + BRO %zu | old rule Rev %zu + BRO %zu | same Rev bar %d\n", m.name, E.rev.size(), E.rro.size(), L.rev.size(), L.rro.size(), same);
        CHECK(bad == 0, std::string("[1] every trigger Rev / BRO passes the independent rule, ") + m.name + " (" + std::to_string(bad) + " of " + std::to_string(nT) + " fail)");
        CHECK(notFirst == 0, std::string("[2] the first bar from the pivot that passes, ") + m.name);
        CHECK(!E.rev.empty(), std::string("[3] trigger Revs exist, ") + m.name);
        CHECK(nL > 0, std::string("[4] the old rule still fires with revTrig false, ") + m.name);
        allT += nT; allL += nL;
    }
    std::printf("  all: trigger %d, old rule %d\n", allT, allL);
    {   // [5] bar-by-bar replay (ES 10-28..30): every Rev decided once and kept; the end = one straight pass
        const std::vector<bko::In> B = load("es_2026-10-28_30_3m.txt");
        bko::Engine R; std::map<long long, long long> first; int changed = 0;
        for (size_t k = 3; k <= B.size(); ++k) {
            std::vector<bko::In> P(B.begin(), B.begin() + (long)k);
            R.update(P, (long)P.size(), B[0].t, 0.25, 180, 510, 900);
            for (const auto& kv : R.rev) { const auto f = first.find(kv.first); if (f == first.end()) first[kv.first] = kv.second.tr; else if (f->second != kv.second.tr) ++changed; }
        }
        bko::Engine S; S.update(B, (long)B.size(), B[0].t, 0.25, 180, 510, 900);
        bool eq = S.rev.size() == R.rev.size(); for (const auto& kv : S.rev) { const auto it = R.rev.find(kv.first); if (it == R.rev.end() || it->second.tr != kv.second.tr) eq = false; }
        CHECK(changed == 0, "[5] no decided Rev changed in the replay (" + std::to_string(changed) + ")");
        CHECK(eq, "[5] the replay ends = one straight pass (" + std::to_string(R.rev.size()) + " vs " + std::to_string(S.rev.size()) + ")");
        CHECK(first.size() == S.rev.size(), "[5] no Rev seen in the replay that the straight pass lacks");
    }
    {   // [7] (1.30.0, Rassul 11:39 CT) the 6th condition: the close past the candle's own volume POC (rows from vapAt; none = skipped)
        for (const M& m : MK) {
            const std::vector<bko::In> B = load(m.f); if (B.size() < 300) continue;
            auto run = [&](int kind, int* asks) { bko::Engine E; E.vapAt = [&B, kind, asks, &m](int j, std::vector<wpc::VRow>& out) -> int { out.clear(); if (asks) ++*asks; if (kind == 0 || j < 0 || j >= (int)B.size()) return 0;
                    const bko::In& b = B[(size_t)j]; long long lo = 0, hi = 0; if (!wpc::toTicks(b.l, m.tk, lo) || !wpc::toTicks(b.h, m.tk, hi)) return 0;
                    const long long pk = kind == 1 ? hi : kind == 2 ? lo : (lo + hi) / 2;
                    for (long long t = lo; t <= hi; ++t) { wpc::VRow r; r.tick = t; r.vol = t == pk ? 100 : 10; out.push_back(r); } return 1; };
                E.update(B, (long)B.size(), B[0].t, m.tk, 180, 510, 900); E.vapAt = nullptr; return E; };
            int a0 = 0; const bko::Engine E0 = run(0, &a0), EH = run(1, nullptr), EL = run(2, nullptr), EM = run(3, nullptr); bko::Engine EN; EN.update(B, (long)B.size(), B[0].t, m.tk, 180, 510, 900);
            auto sideSet = [](const bko::Engine& E, int d) { std::set<std::pair<long long, long long> > r; for (const auto& kv : E.rev) if (kv.second.dir == d) r.insert(std::make_pair(kv.first, kv.second.tr)); return r; };
            auto n = [](const bko::Engine& E, int d) { int c = 0; for (const auto& kv : E.rev) if (kv.second.dir == d) ++c; return c; };
            std::printf("  %s POC: none %d / %d, at the high %d / %d, at the low %d / %d, middle %d / %d (bull / bear Revs)\n", m.name, n(EN, 1), n(EN, -1), n(EH, 1), n(EH, -1), n(EL, 1), n(EL, -1), n(EM, 1), n(EM, -1));
            CHECK(sideSet(E0, 1) == sideSet(EN, 1) && sideSet(E0, -1) == sideSet(EN, -1), std::string("[7] volume at price not loaded = the POC check skipped, ") + m.name);
            CHECK(sideSet(EH, 1) == sideSet(EN, 1) && sideSet(EH, -1) == sideSet(EN, -1) && sideSet(EL, 1) == sideSet(EN, 1) && sideSet(EL, -1) == sideSet(EN, -1), std::string("[7] (1.4.0) POC at the high / low: the same Revs (no POC check), ") + m.name);
            bool past = true; for (const auto& kv : EM.rev) { const int j = idx(B, kv.second.tr); if (j < 0) continue; long long lo = 0, hi = 0, ct = 0; wpc::toTicks(B[(size_t)j].l, m.tk, lo); wpc::toTicks(B[(size_t)j].h, m.tk, hi); wpc::toTicks(B[(size_t)j].c, m.tk, ct);
                const long long pk = (lo + hi) / 2; if (!(kv.second.dir > 0 ? ct > pk : ct < pk)) past = false; }
            (void)past; CHECK(sideSet(EM, 1) == sideSet(EN, 1) && sideSet(EM, -1) == sideSet(EN, -1), std::string("[7] (1.4.0) POC in the middle: the same Revs, ") + m.name);
        }
    }
    std::printf("test_bo1300_trig: %d passed, %d failed\n", passes, fails);
    return fails ? 1 : 0;
}
