// t_stops2100.cpp - Price Wave 2.1.0 / CobSignalLogic 1.20.0: a Cob counts a swept level only while it still had its STOPS (Rassul 2026-12-16
// 18:43 CT "it seems like when the stops are taken , we need to check for a change of behavior wave", 18:58 "update the cob code also to only use
// levels that have stops", "that includes the indicators and and badges", 19:23 "also the signals at the top..", 19:26 "yes" (+ CWH / CWL)).
// cobs::keyFormT (when each key level is set), cobs::stopsLeft (no candle a tick through it from then up to the push start), the 3-hour pivot times
// (HSnap s1t / r1t ...), Price Wave on ES Dec 1 - 16 (fixture es3m_1216day.txt, bar END times) and lsCobSignal's engine on its ES fixture.
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <set>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static std::vector<swc::Bar> load(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
static long long T(int d, int hh, int mm) { return (20438LL + d) * 86400 + hh * 3600 + mm * 60; }   // 20438 = 2025-12-16? (only relative use below)
static std::vector<std::string> split(const std::string& s) { std::vector<std::string> o; size_t a = 0; while (a <= s.size()) { size_t b = s.find('/', a); if (b == std::string::npos) b = s.size(); if (b > a) o.push_back(s.substr(a, b - a)); a = b + 1; } return o; }
int main() {
    std::printf("Price Wave %s, CobSignalLogic %s\n", swc::VERSION, cobs::VERSION);
    chk(std::string(swc::VERSION) == "2.13.5" && std::string(cobs::VERSION) == "1.23.0", "versions");
    {   // keyFormT: ES session of Wednesday 2026-12-16 (days 20803), RTH 8:30 - 3:00
        const long sess = 20803; const long long d0 = (long long)sess * 86400;
        chk(svl::weekdayOf(sess) == 3, "12/16 is a Wednesday");
        std::vector<swc::Bar> B; std::vector<svl::Cls> C;
        for (long long t = d0 - 86400 + 8 * 3600 + 33 * 60; t <= d0 + 9 * 3600; t += 180) { swc::Bar b; b.t = t; b.h = 101; b.l = 99; b.c = 100; b.o = 100; b.v = 1; B.push_back(b);
            const long days = (long)(t / 86400); C.push_back(svl::classify(days, (int)(t - (long long)days * 86400), 180, 510, 900)); }
        const int p0 = (int)B.size() - 1;
        chk(cobs::keyFormT("ONL", sess, 510, B, C, p0) == d0 + 510 * 60 && cobs::keyFormT("PHH", sess, 510, B, C, p0) == d0 + 510 * 60, "ON / pre-open hour: at the 8:30 open");
        chk(cobs::keyFormT("LonLO", sess, 510, B, C, p0) == d0 + 7 * 3600 + 1800, "London: 7:30");
        chk(cobs::keyFormT("AsiaHI", sess, 510, B, C, p0) == d0 + 2 * 3600, "Asia: 2:00");
        chk(cobs::keyFormT("PFL", sess, 510, B, C, p0) == d0 - 7 * 3600 && cobs::keyFormT("CWH", sess, 510, B, C, p0) == d0 - 7 * 3600, "PF / CW: the 5:00 PM session start");
        chk(cobs::keyFormT("PWL", sess, 510, B, C, p0) == d0 - 2 * 86400 - 7 * 3600, "PW: Sunday 5:00 PM (Monday's session start)");
        chk(cobs::keyFormT("PDL", sess, 510, B, C, p0) == d0 - 86400 + 15 * 3600, "PD: the prior session's last RTH candle (Tuesday 3:00 PM END)");
        chk(cobs::keyFormT("VAH", sess, 510, B, C, p0) == -1 && cobs::keyFormT("S1", sess, 510, B, C, p0) == -1, "not a key level: -1");
        chk(cobs::keyFormT("PWL", sess - 2, 510, B, C, p0) == (long long)(sess - 2) * 86400 - 7 * 3600, "Monday's PW: its own start");
    }
    {   // stopsLeft
        std::vector<swc::Bar> B(10); for (int i = 0; i < 10; ++i) { B[i].t = 1000 + i * 180; B[i].h = 105; B[i].l = 101; }
        chk(cobs::stopsLeft(B, 100.0, 1, 1000, 9, 0.25), "never traded under 100: stops left");
        B[4].l = 99.75; chk(!cobs::stopsLeft(B, 100.0, 1, 1000, 9, 0.25), "a candle a tick under it before the push: taken");
        chk(cobs::stopsLeft(B, 100.0, 1, 1000, 3, 0.25), "the tick through comes after the push start: still had its stops");
        chk(cobs::stopsLeft(B, 100.0, 1, B[4].t, 9, 0.25), "set after that candle: it has its stops");
        chk(!cobs::stopsLeft(B, 100.0, 1, B[3].t, 9, 0.25), "set just before it: taken");
        { std::vector<swc::Bar> D = B; D[4].l = 101; D[6].h = 0; D[6].l = 0; chk(cobs::stopsLeft(D, 100.0, 1, 1000, 9, 0.25), "a dead (all-zero) candle takes no stops");
          D[6].h = 105; D[6].l = std::nan(""); chk(cobs::stopsLeft(D, 100.0, 1, 1000, 9, 0.25) && cobs::stopsLeft(D, 110.0, -1, 1000, 9, 0.25), "a NaN candle takes no stops"); }
        B[4].l = 99.9; chk(cobs::stopsLeft(B, 100.0, 1, 1000, 9, 0.25), "under by less than half a tick: not through");
        B[4].l = 100.0; chk(cobs::stopsLeft(B, 100.0, 1, 1000, 9, 0.25), "a touch at the level: not through");
        B[6].h = 110.25; chk(!cobs::stopsLeft(B, 110.0, -1, 1000, 9, 0.25) && cobs::stopsLeft(B, 110.25, -1, 1000, 9, 0.25), "a high: the mirror");
        chk(cobs::stopsLeft(B, 100.0, 1, -1, 9, 0.25) && cobs::stopsLeft(B, 100.0, 1, 1000, -1, 0.25), "unknown level time / push: kept (as before)");
        B[4].l = 99.0; chk(cobs::stopsLeft(B, 100.0, 1, 1000, 9, 0.25) == false && cobs::stopsLeft(B, NAN, 1, 1000, 9, 0.25), "NaN level: kept");
    }
    const auto A = load("es3m_1216day.txt"); chk(A.size() > 3000, "fixture (" + std::to_string(A.size()) + " candles)");
    swc::Engine E; E.cobTest = false; /* (2.13.4) the stops rule of the regular Cob: a Cob? names the levels of the sweep it tests */ E.srRule = false; /* (2.6.0) the Cob mechanics without the stop-run rule (that rule: t_cobsr260) */ E.setMarket("ES", 0.25, 180); for (const auto& b : A) E.addBar(b);
    {   // the 3-hour pivot times: the END of a 3-hour bar (17:00 + k x 3 h), the 3-minute low of that bar = S1
        int n = 0, ok = 0; for (size_t i = 0; i < E.B.size(); i += 7) { const cobs::HSnap& h = E.hs[i]; if (!std::isfinite(h.s1) || h.s1t < 0) continue; ++n;
            double lo = 1e18; for (size_t q = 0; q < E.B.size(); ++q) if (E.B[q].t > h.s1t - 10800 && E.B[q].t <= h.s1t) lo = std::min(lo, E.B[q].l);
            if (((h.s1t - 7200) % 10800 + 10800) % 10800 == 0 && h.s1t <= E.B[i].t && std::fabs(lo - h.s1) < 1e-9) ++ok; }
        chk(n > 50 && ok == n, "S1's time = the END of the 3-hour bar holding that low (" + std::to_string(ok) + " of " + std::to_string(n) + ")"); }
    // Price Wave's Cobs: every key level named still had its stops (an independent check of the push: 2.4.0 the whole move since the last candle past the origin), Dec 16 as expected
    const long long d16 = 20803LL * 86400; bool c921 = false, c1106 = false, stale = false; int cobs = 0; std::string lv921;
    for (size_t k = 0; k < E.W.size(); ++k) { const swc::Wave& w = E.W[k]; if (!w.cob) continue; ++cobs;
        const long long te = E.B[(size_t)w.e].t; if (te == d16 + 9 * 3600 + 21 * 60 && w.dir > 0) { c921 = true; lv921 = w.lv; } if (te == d16 + 11 * 3600 + 6 * 60 && w.dir > 0) c1106 = true;
        // (Price Wave 2.4.0) the push = from the highest high (a Cob from a low) since the last candle that went past the origin's extreme (as the SR badge)
        int ps = -1; { const double e0 = w.dir > 0 ? E.B[(size_t)w.s].l : E.B[(size_t)w.s].h; int a = w.s - 1; while (a >= 0 && !(w.dir > 0 ? E.B[(size_t)a].l < e0 - 0.0625 : E.B[(size_t)a].h > e0 + 0.0625)) --a;
            ps = std::max(0, a + 1); double hb = w.dir > 0 ? E.B[(size_t)ps].h : E.B[(size_t)ps].l;
            for (int q = ps; q < w.s; ++q) { const double x = w.dir > 0 ? E.B[(size_t)q].h : E.B[(size_t)q].l; if (w.dir > 0 ? x > hb : x < hb) { hb = x; ps = q; } } }
        const svl::Cls& c = E.cls[(size_t)w.conf]; auto it = E.L.find(c.sess); if (it == E.L.end()) continue;
        for (const std::string& nm : split(w.lv)) { if (nm[0] == 'S' || nm[0] == 'R') continue; auto v = it->second.find(nm); if (v == it->second.end()) continue;
            const long long f = cobs::keyFormT(nm, c.sess, E.openMin, E.B, E.cls, w.s);
            for (int i = ps; i >= 0 && ps >= 0; --i) { if (E.B[i].t <= f) break; if (w.dir > 0 ? E.B[i].l < v->second - 0.125 : E.B[i].h > v->second + 0.125) { stale = true; std::printf("  stale %s in the Cob at %lld\n", nm.c_str(), te); break; } } } }
    chk(cobs > 0 && !stale, "no Cob names a level whose stops were taken before its push (" + std::to_string(cobs) + " Cobs)");
    chk(c921, "Dec 16 9:21 AM: the Cob up from 6955.00 stays (its push started 6:33 AM - LonLO / PhrL still had their stops)");
    chk(lv921.find("LonLO") != std::string::npos && lv921.find("PHL") != std::string::npos && lv921.find("PDL") == std::string::npos && lv921.find("PFL") == std::string::npos && lv921.find("PWL") == std::string::npos,
        "  its levels: LonLO and PHL, not PDL / PFL / PWL (taken in Asia) [" + lv921 + "]");
    chk(!c1106, "Dec 16 11:06 AM: no Cob - LonLO's stops went at 8:33 and price had reclaimed it before the 9:21 - 10:33 push");
    {   // the old rule (stopsRule off) on the same bars: the new Cobs are a subset, each naming a subset of the old levels; 11:06 was one
        swc::Engine F; F.cobTest = false; F.stopsRule = false; F.srRule = false; F.setMarket("ES", 0.25, 180); for (const auto& b : A) F.addBar(b);
        std::map<long long, std::string> old; for (const auto& w : F.W) if (w.cob) old[E.B[(size_t)w.e].t * 10 + (w.dir > 0 ? 1 : 2)] = w.lv;
        bool sub = true, lvsub = true; int nn = 0; for (const auto& w : E.W) if (w.cob) { ++nn; auto it = old.find(E.B[(size_t)w.e].t * 10 + (w.dir > 0 ? 1 : 2)); if (it == old.end()) { sub = false; continue; }
            for (const std::string& nm : split(w.lv)) if (nm != "CWL" && nm != "CWH" && ("/" + it->second + "/").find("/" + nm + "/") == std::string::npos) lvsub = false; }
        chk(sub && nn < (int)old.size(), "Price Wave: the new Cobs are a subset of the old (" + std::to_string(nn) + " of " + std::to_string(old.size()) + ")");
        chk(lvsub, "  each names only levels the old rule named (or CWH / CWL)");
        chk(old.count((d16 + 11 * 3600 + 6 * 60) * 10 + 1) == 1, "  the old rule had the 11:06 Cob"); }
    {   // lsCobSignal's own engine (its ES fixture): the same subset property against its old rule
        std::vector<cobs::Bar> CB; { std::ifstream f("../tests_cobsignal/cobsignal_es.csv"); std::string l; std::getline(f, l);
            while (std::getline(f, l)) { cobs::Bar b; if (std::sscanf(l.c_str(), "%lld,%lf,%lf,%lf,%lf,%lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) CB.push_back(b); } }
        chk(CB.size() > 5000, "lsCobSignal fixture (" + std::to_string(CB.size()) + ")");
        cobs::Engine O; O.setMarket("ES", 0.25, 180); for (const auto& b : CB) O.addBar(b);
        cobs::Engine P; P.stopsRule = false; P.setMarket("ES", 0.25, 180); for (const auto& b : CB) P.addBar(b);
        std::map<long long, std::string> old; for (const auto& m : P.marks) old[m.t * 10 + (m.side > 0 ? 1 : 2)] = m.levels;
        bool sub = true, lvsub = true; for (const auto& m : O.marks) { auto it = old.find(m.t * 10 + (m.side > 0 ? 1 : 2)); if (it == old.end()) { sub = false; continue; }
            for (const std::string& nm : split(m.levels)) if (nm != "CWL" && nm != "CWH" && ("/" + it->second + "/").find("/" + nm + "/") == std::string::npos) lvsub = false; }
        chk(sub && O.marks.size() < P.marks.size(), "lsCobSignal: the new CoBs are a subset of the old (" + std::to_string(O.marks.size()) + " of " + std::to_string(P.marks.size()) + ")");
        chk(lvsub, "  each names only levels the old rule named (or CWH / CWL)"); }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf);
    return nf ? 1 : 0;
}
