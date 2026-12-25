// test_cobsignal_mdb126.cpp - lsCobSignal 1.26.0 / CobSignalLogic 1.21.0 (Rassul 2026-12-18 10:01 CT "we will use this as a universal trigger ...
// anywhere we use a trgger", 10:5x "Use the trigger" for the Mub / Mdb): the Mub / Mdb after an Lvp = THE UNIVERSAL TRIGGER on the Lvp pivot.
//   (in plugin\tests_cobsignal) g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. test_cobsignal_mdb126.cpp -o tm && ./tm
// Real 3-minute bars: ES (cobsignal_es.csv, ~20k candles), GC 11-03 (lvp_gc_1103.csv), 6E 11-05 (fib_eu_1105.csv).
//  [1] every Mub / Mdb re-checked by an independent rule (own ATR 3 / ATR 8, own whole-tick ranges): expansion after contraction, colour,
//      the Lvp pivot candle or one of the 3 after it, low under the pivot's high and within 1 x ATR 8 of its low (bear mirror), strong close
//  [2] it is the FIRST candle from the Lvp pivot that passes, and nothing before it took out the CoB wave's origin
//  [3] an Lvp with no passing candle in its 4 candles has no Mub / Mdb       [4] the strength line's thrust is kept (= mdbThPic)
//  [5] decided once: a run on any prefix gives a subset of the full run's marks, each unchanged (no repaint)
//  [6] mdbTrig false = the 1.14.0 blue-dot rule (Thrust and PIC 1.20+)      [7] version 1.22.0
//  [8] (1.22.0) the close past the candle's own volume POC (cpocAt): not loaded = skipped; at the high = no Mub; at the low = no Mdb
//  [9] (1.23.0, Rassul 14:30 CT "rev - yes") the CoB pullback Rev = the universal trigger on the pullback pivot, with the candle POC; the volume rule stays
#include "CobSignalLogic.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <set>

static int passed = 0, failed = 0;
#define CHECK(c, t) do { if (c) ++passed; else { ++failed; std::cerr << "FAIL: " << t << " (line " << __LINE__ << ")\n"; } } while (0)

static std::vector<cobs::Bar> load(const char* path) {
    std::vector<cobs::Bar> B; std::ifstream f(path); std::string l;
    while (std::getline(f, l)) {
        if (l.empty() || l[0] == '#' || l[0] == 't') continue;
        std::stringstream ss(l); std::string tok; std::vector<std::string> x; while (std::getline(ss, tok, ',')) x.push_back(tok);
        if (x.size() < 6) continue;
        cobs::Bar b; b.t = std::atoll(x[0].c_str()); b.o = std::atof(x[1].c_str()); b.h = std::atof(x[2].c_str()); b.l = std::atof(x[3].c_str()); b.c = std::atof(x[4].c_str()); b.v = std::atof(x[5].c_str());
        B.push_back(b);
    }
    return B;
}
struct Ind { std::vector<double> a3, a8, v; };
static Ind ind(const std::vector<cobs::Bar>& B, double tk) {
    Ind X; double pc = NAN;
    for (const cobs::Bar& b : B) {
        const double r = b.h - b.l; double tr = r; if (std::isfinite(pc)) tr = std::max(r, std::max(std::fabs(b.h - pc), std::fabs(b.l - pc))); pc = b.c;
        const double t = tr / tk;
        if (X.a3.empty()) { X.a3.push_back(t); X.a8.push_back(t); } else { X.a3.push_back(X.a3.back() + 0.5 * (t - X.a3.back())); X.a8.push_back(X.a8.back() + 2.0 / 9.0 * (t - X.a8.back())); }
        X.v.push_back(r > 0 ? (double)std::llround(r / tk) : 0.0);
    }
    return X;
}
static bool rule(const std::vector<cobs::Bar>& B, const Ind& X, double tk, int p, int k, int d, std::string* why) {
    auto no = [&](const char* w) { if (why) *why = w; return false; };
    if (k < 1 || k < p || k - p > 3) return no("not the pivot candle or one of the 3 after it");
    const cobs::Bar& c = B[(size_t)k]; const cobs::Bar& q = B[(size_t)k - 1]; const cobs::Bar& pv = B[(size_t)p];
    if (!(d > 0 ? c.c > c.o : c.c < c.o)) return no("colour");
    if (rgr::EXPANSION_ON && !(X.v[(size_t)k] > X.v[(size_t)k - 1] && X.v[(size_t)k] > X.a3[(size_t)k] + 1e-9 && X.a3[(size_t)k] > X.a8[(size_t)k] + 1e-12)) return no("expansion");   // (RangeRLogic 1.4.0, Rassul 2026-12-21 04:42 CT "update universal trigger to green bar , close above high and vice versa": no expansion, no POC)
    // (RangeRLogic 1.3.0, Rassul 2026-12-18 18:42 CT "contraction is not required") no contraction test
    if (!(d > 0 ? c.l < pv.h : c.h > pv.l)) return no("not under the pivot's high");
    const double a8 = X.a8[(size_t)k] * tk + 1e-9;
    if (d > 0 ? c.l - pv.l > a8 : pv.h - c.h > a8) return no("more than 1 x ATR 8 from the pivot");
    if (!(d > 0 ? c.c > q.h : c.c < q.l)) return no("no strong close");
    return true;
}
// (inj) synthetic CoBs to exercise many more Lvps: a CoB decided on candle j whose leg ended on j - 1 = a new 30-candle high (bull) / low (bear)
// that j did not exceed, at most one per 40 candles - injected into the Lvp look before the candle, as Engine::addBar does with its own CoBs
static void feed(cobs::Engine& E, const std::vector<cobs::Bar>& B, size_t n, bool inj) {
    int last = -1000;
    for (size_t j = 0; j < n && j < B.size(); ++j) {
        if (inj && j >= 31 && (int)j - last >= 40) {
            double hh = -1e300, ll = 1e300; for (size_t k = j - 31; k < j - 1; ++k) { hh = std::max(hh, B[k].h); ll = std::min(ll, B[k].l); }
            int side = 0; if (B[j - 1].h > hh && B[j].h <= B[j - 1].h) side = 1; else if (B[j - 1].l < ll && B[j].l >= B[j - 1].l) side = -1;
            if (side) { E.lvp.cob(B[j].t, (int)j, (int)j - 1, side, true); last = (int)j; }
        }
        E.addBar(B[j]);
    }
}
static std::string key(const cobs::MdbMark& m) { char b[96]; std::snprintf(b, sizeof b, "%lld|%d|%lld|%lld|%.6f", m.t, m.side, m.cobT, m.lvpT, m.th); return b; }

int main() {
    CHECK(std::string(cobs::VERSION) == "1.24.0" && std::string(rgr::VERSION) == "1.5.0" && rgr::POC_ON, "[7] version 1.24.0, RangeRLogic 1.5.0");   // (RangeRLogic 1.5.0, Rassul 2026-12-24 19:32 CT "update R on the range to also include the condition of a close above the bars poc for bullish and vice versa.") was 1.4.0, off
    struct M { const char* f; const char* mkt; double tk; } MK[] = { { "cobsignal_es.csv", "ES", 0.25 }, { "lvp_gc_1103.csv", "GC", 0.1 }, { "fib_eu_1105.csv", "EU", 0.00005 } };
    int allT = 0, allL = 0, allLvp = 0;
    for (int inj = 0; inj < 2; ++inj) for (const M& mk0 : MK) {
        M mk = mk0; const std::string nm = std::string(mk.mkt) + (inj ? " (+ injected CoBs)" : ""); mk.mkt = mk0.mkt;
        const std::vector<cobs::Bar> B = load(mk.f); CHECK(B.size() > 200, std::string("[0] fixture ") + mk.f); if (B.size() < 200) continue;
        cobs::Engine E; E.setMarket(mk.mkt, mk.tk, 180); E.stopsRule = false; feed(E, B, B.size(), inj);
        cobs::Engine L; L.setMarket(mk.mkt, mk.tk, 180); L.stopsRule = false; L.mdbTrig = false; feed(L, B, B.size(), inj);
        CHECK(E.trimmed == 0 && E.B.size() == B.size() && E.RS.A8.size() == B.size(), std::string("[0] one ATR entry per candle, ") + nm);
        const Ind X = ind(B, mk.tk);
        int bad = 0, notFirst = 0, missed = 0, thBad = 0;
        std::map<long long, const cobs::MdbMark*> byLvp; for (const cobs::MdbMark& m : E.mdbs) byLvp[m.lvpT] = &m;
        for (const cobs::MdbMark& m : E.mdbs) {
            int p = -1; for (const cobs::LvpMark& v : E.lvp.marks) if (v.t == m.lvpT) { p = v.idx; break; }
            std::string why;
            if (p < 0 || !rule(B, X, mk.tk, p, m.idx, m.side, &why)) { ++bad; std::cerr << "  " << nm << " Mub/Mdb bar " << m.idx << " (pivot " << p << "): " << why << "\n"; continue; }
            for (int k = p; k < m.idx; ++k) if (rule(B, X, mk.tk, p, k, m.side, nullptr)) { ++notFirst; break; }
            double th = 0, pic = 0; if (!cobs::mdbThPic(B, m.idx, th, pic)) th = 0; if (std::fabs(th - m.th) > 1e-9) ++thBad;
        }
        // [3] every Lvp whose 4 candles hold a passing candle (and whose CoB origin held until then) has its Mub / Mdb; none without one
        int withRule = 0;
        for (const cobs::LvpMark& v : E.lvp.marks) {
            int first = -1; for (int k = v.idx; k <= v.idx + 3 && k < (int)B.size(); ++k) { if (v.side > 0 ? B[(size_t)k].l < (double)v.cobLo * mk.tk - 1e-9 : B[(size_t)k].h > (double)v.cobHi * mk.tk + 1e-9) break;
                if (rule(B, X, mk.tk, v.idx, k, v.side, nullptr)) { first = k; break; } }
            const auto it = byLvp.find(v.t);
            if (first >= 0) { ++withRule; if (it == byLvp.end() || it->second->idx != first) ++missed; }
            else if (it != byLvp.end()) ++missed;
        }
        std::printf("  %s: Lvps %zu | trigger Mub/Mdb %zu (Lvps with a passing candle %d) | old blue-dot rule %zu\n", nm.c_str(), E.lvp.marks.size(), E.mdbs.size(), withRule, L.mdbs.size());
        CHECK(bad == 0, std::string("[1] every Mub / Mdb passes the independent rule, ") + nm + " (" + std::to_string(bad) + ")");
        CHECK(notFirst == 0, std::string("[2] the first candle from the Lvp pivot, ") + nm);
        CHECK(missed == 0, std::string("[3] Mub / Mdb exactly on the Lvps with a passing candle, ") + nm + " (" + std::to_string(missed) + ")");
        CHECK(thBad == 0, std::string("[4] the strength line's thrust = mdbThPic, ") + nm);
        for (const cobs::MdbMark& m : L.mdbs) CHECK(m.th >= cobs::MDB_X && m.pic >= cobs::MDB_X, std::string("[6] the old rule's marks are blue-dot candles, ") + nm);
        allT += (int)E.mdbs.size(); allL += (int)L.mdbs.size(); allLvp += (int)E.lvp.marks.size();
        // [5] prefix runs: every mark decided on a prefix is in the full run, unchanged
        std::set<std::string> full; for (const cobs::MdbMark& m : E.mdbs) full.insert(key(m));
        int extra = 0; const size_t step = std::max<size_t>(1, B.size() / 40);
        for (size_t n = step; n < B.size(); n += step) {
            cobs::Engine P; P.setMarket(mk.mkt, mk.tk, 180); P.stopsRule = false; feed(P, B, n, inj);
            for (const cobs::MdbMark& m : P.mdbs) if (!full.count(key(m))) ++extra;
        }
        CHECK(extra == 0, std::string("[5] prefix runs decide only marks the full run keeps, unchanged, ") + nm + " (" + std::to_string(extra) + ")");
    }
    std::printf("  all: Lvps %d, trigger Mub/Mdb %d, old rule %d\n", allLvp, allT, allL);
    {   // [8] (1.22.0, Rassul 11:39 CT) the 6th condition: the close past the candle's own volume POC (cpocAt; not loaded = skipped)
        const std::vector<cobs::Bar> B = load("cobsignal_es.csv");
        auto run = [&](int kind) { cobs::Engine E; E.setMarket("ES", 0.25, 180); E.stopsRule = false; const std::vector<cobs::Bar>* pb = &B;
            if (kind) E.cpocAt = [pb, kind](int k) -> double { if (k < 0 || k >= (int)pb->size()) return NAN; const cobs::Bar& b = (*pb)[(size_t)k];
                return kind == 1 ? NAN : kind == 2 ? b.h : kind == 3 ? b.l : std::round((b.h + b.l) / 2 / 0.25) * 0.25; };
            feed(E, B, B.size(), true); return E; };
        const cobs::Engine E0 = run(0), EN = run(1), EH = run(2), EL = run(3), EM = run(4);
        auto side = [](const cobs::Engine& E, int d) { std::set<std::string> r; for (const cobs::MdbMark& m : E.mdbs) if (m.side == d) r.insert(key(m)); return r; };
        std::printf("  ES (+ injected CoBs) POC: none %zu / %zu, at the high %zu / %zu, at the low %zu / %zu, middle %zu / %zu (Mub / Mdb)\n", side(E0, 1).size(), side(E0, -1).size(),
            side(EH, 1).size(), side(EH, -1).size(), side(EL, 1).size(), side(EL, -1).size(), side(EM, 1).size(), side(EM, -1).size());
        CHECK(side(EN, 1) == side(E0, 1) && side(EN, -1) == side(E0, -1) && !E0.mdbs.empty(), "[8] POC not loaded = skipped: the same Mub / Mdb");
        CHECK(side(EH, 1).empty() && side(EH, -1) == side(E0, -1), "[8] (1.5.0) POC at the high: no Mub, the same Mdb");
        CHECK(side(EL, -1).empty() && side(EL, 1) == side(E0, 1), "[8] (1.5.0) POC at the low: no Mdb, the same Mub");
        bool past = true; for (const cobs::MdbMark& m : EM.mdbs) { const cobs::Bar& b = B[(size_t)m.idx]; const long long ct = std::llround(b.c / 0.25), pt = std::llround(std::round((b.h + b.l) / 2 / 0.25));
            if (!(m.side > 0 ? ct > pt : ct < pt)) past = false; }
        CHECK(past, "[8] (1.5.0) POC in the middle: every Mub / Mdb closes past it");
    }
    CHECK(allT > 0, "[1] trigger Mub / Mdb exist");
    {   // [9] (1.23.0, Rassul 14:30 CT "rev - yes") the CoB pullback Rev = the universal trigger on the pullback pivot (+ the candle POC)
        const std::vector<cobs::Bar> B = load("cobsignal_es.csv"); const Ind X = ind(B, 0.25);
        auto run = [&](int kind, bool trig) { cobs::Engine E; E.setMarket("ES", 0.25, 180); E.stopsRule = false; E.revTrig = trig; const std::vector<cobs::Bar>* pb = &B;
            if (kind) E.cpocAt = [pb, kind](int k) -> double { if (k < 0 || k >= (int)pb->size()) return NAN; const cobs::Bar& b = (*pb)[(size_t)k];
                return kind == 1 ? NAN : kind == 2 ? b.h : kind == 3 ? b.l : std::round((b.h + b.l) / 2 / 0.25) * 0.25; };
            for (const cobs::Bar& b : B) E.addBar(b);
            return E; };
        const cobs::Engine T = run(0, true), O = run(0, false), TN = run(1, true), TH = run(2, true), TL = run(3, true);
        int bad = 0; for (const cobs::RevMark& r : T.revs) { std::string why; if (!rule(B, X, 0.25, r.pvIdx, r.idx, r.side, &why)) { ++bad; std::cerr << "  Rev bar " << r.idx << " (pivot " << r.pvIdx << "): " << why << "\n"; } }
        auto side = [](const cobs::Engine& E, int d) { std::set<std::pair<long long, long long> > r; for (const cobs::RevMark& m : E.revs) if (m.side == d) r.insert(std::make_pair(m.t, m.cobT)); return r; };
        std::printf("  ES Rev: trigger %zu (bull %zu / bear %zu), old blue-dot rule %zu; POC at the high %zu / %zu, at the low %zu / %zu\n", T.revs.size(), side(T, 1).size(), side(T, -1).size(), O.revs.size(),
            side(TH, 1).size(), side(TH, -1).size(), side(TL, 1).size(), side(TL, -1).size());
        CHECK(!T.revs.empty() && bad == 0, "[9] every Rev passes the independent trigger rule on its pullback pivot (" + std::to_string(bad) + " of " + std::to_string(T.revs.size()) + " fail)");
        bool vol = true; for (const cobs::RevMark& r : T.revs) if (!(r.ratio <= cobs::REV_VOL_X + 1e-9) || r.nth < 1 || r.nth > cobs::REV_MAX) vol = false;
        CHECK(vol, "[9] the pullback volume rule (<= 0.5x of the wave) and up to 3 Revs per CoB stay");
        CHECK(!O.revs.empty(), "[9] revTrig false = the 1.16.0 blue-dot Rev still works");
        CHECK(side(TN, 1) == side(T, 1) && side(TN, -1) == side(T, -1), "[9] POC not loaded = skipped: the same Revs");
        CHECK(side(TH, 1).empty() && side(TH, -1) == side(T, -1) && side(TL, -1).empty() && side(TL, 1) == side(T, 1), "[9] (1.5.0) POC at the high: no bullish Rev; at the low: no bearish Rev; the other side unchanged");
    }
    std::printf("test_cobsignal_mdb126: %d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
