// t_bsr198.cpp - BarStopRun.h 1.2.0 (Price Wave 1.98.0): the SR candle needs BV 50+ or BVMax 99+ (Rassul 2026-12-14 17:46 CT "change it to BV 50+ or BV Max 99+").
// (from t_bsr197.cpp, 1.1.0: BVMax 50+, 16:05 "just look for the the BVmax")
// (from t_bsr196.cpp, 1.0.0: SR / SRc / c rules on candles, for charts without lsStopSpike)
#include "../BarStopRun.h"
#include "VolRangeLogic.h"
#include <cstdio>
#include <fstream>
#include <sstream>
static int fails = 0, passes = 0;
// (BarStopRun 1.3.0) this suite tests the 1.2.0 volume rule (BV 50+ or BVMax 99+): the VolTH way in off (t_bsr240.cpp tests it)
static std::vector<spm::Mark> calls0(const std::vector<bsr::Bar>& B, const std::vector<bsr::Lv>& L, int spb, int om, double tick, std::vector<bsr::Why>* why = nullptr, int bvMin = bsr::BV_MIN, bool deeper = bsr::DEEPER_RUNS) { return bsr::calls(B, L, spb, om, tick, why, bvMin, deeper, false, false); }
#define CHECK(c, msg) do { if (c) ++passes; else { ++fails; std::printf("FAIL %s (line %d)\n", msg, __LINE__); } } while (0)
static const long long D0 = 20000LL * 86400;              // a day number (local seconds); the session opens D0 - 7 h (5:00 PM the day before)
static long long T(int hh, int mm) { return D0 + hh * 3600 + mm * 60; }   // a candle END on the session date
static bsr::Bar bar(long long t, double o, double h, double l, double c, double v) { bsr::Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; return b; }
// (review: the whole session must be on the chart) quiet candles from the 5:03 PM open to `until`
static const int OFF = 240;   // 5:03 PM .. 5:00 AM
static void prefix(std::vector<bsr::Bar>& B, long long until, double lo, double hi) {
    for (long long t = D0 - 7 * 3600 + 180; t <= until; t += 180) B.push_back(bar(t, (lo + hi) / 2, hi, lo, (lo + hi) / 2 + 0.25, 100)); }
// the session's quiet candles to 5:00 AM, 70 more from 5:03 AM to 8:30 AM-ish around 100, then the test candles
static std::vector<bsr::Bar> base(int nq = 70, bool whole = true) {
    std::vector<bsr::Bar> B; if (whole) prefix(B, T(5, 0), 99.0, 101.0); long long t = T(5, 0);
    for (int i = 0; i < nq; ++i) { t += 180; const double m = 100 + (i % 2 ? 0.5 : 0.0); B.push_back(bar(t, m, m + 1, m - 1, m + 0.25, 100 + (i % 3))); }
    return B;
}
static std::string str(const std::vector<spm::Mark>& M) {
    std::string o; for (const spm::Mark& m : M) { char b[96]; const long long s = m.t - D0; std::snprintf(b, sizeof b, "%s%02lld:%02lld%s%s ", m.c ? "c" : (m.self ? "SRc" : "SR"),
        s / 3600, (s % 3600) / 60, m.side < 0 ? "v" : "^", m.c ? "" : ("[" + m.lvl + "]").c_str()); o += b; } return o;
}
static std::vector<bsr::Bar> load(const char* f) { std::vector<bsr::Bar> B; std::ifstream in(f); long long t; double o, h, l, c, v;
    while (in >> t >> o >> h >> l >> c >> v) B.push_back(bar(t, o, h, l, c, v)); return B; }
static std::vector<bsr::Lv> keys(const char* f) { std::vector<bsr::Lv> L; std::ifstream in(f); std::string n; double p; while (in >> n >> p) { bsr::Lv v; v.name = n; v.px = p; L.push_back(v); } return L; }
static std::string hhmm(long long t) { const long long s = ((t % 86400) + 86400) % 86400; char b[16]; std::snprintf(b, sizeof b, "%02lld:%02lld", s / 3600, (s % 3600) / 60); return b; }
static std::string str2(const std::vector<spm::Mark>& M) { std::string o; for (const spm::Mark& m : M) o += std::string(m.c ? "c" : (m.self ? "SRc" : "SR")) + hhmm(m.t) + (m.c ? "" : "[" + m.lvl + "]") + " "; return o; }

int main() {
    const std::vector<bsr::Lv> L = { { "PDL", 98.0 }, { "PDH", 103.0 }, { "VAL", 97.0 }, { "ONL", 99.0 } };
    {   // 1. a clean run of PDL: new session low past it, a volume spike with BV 50+, the candle closes green -> SRc
        std::vector<bsr::Bar> B = base(); long long t = B.back().t;
        B.push_back(bar(t += 180, 99.5, 99.6, 97.5, 99.0, 900));   // sweep 98 -> 97.5, closes green (o 99.5 > c 99.0? no: red) - make it green below
        B.back().o = 98.0; B.back().c = 98.75;
        B.push_back(bar(t += 180, 98.75, 99.5, 98.5, 99.25, 150)); B.push_back(bar(t += 180, 99.25, 99.75, 99.0, 99.5, 120)); B.push_back(bar(t += 180, 99.5, 100, 99.2, 99.8, 110));
        const std::vector<spm::Mark> M = calls0(B, L, 180, 8 * 60 + 30, 0.25);
        CHECK(M.size() == 1 && M[0].self && M[0].side == -1 && M[0].lvl == "PDL", ("clean run = SRc [PDL]: " + str(M)).c_str());
    }
    {   // 2. the run candle closes red, the next one green -> SR + c on the next candle
        std::vector<bsr::Bar> B = base(); long long t = B.back().t;
        B.push_back(bar(t += 180, 99.0, 99.2, 97.5, 97.75, 900));
        B.push_back(bar(t += 180, 97.75, 98.75, 97.6, 98.5, 300)); B.push_back(bar(t += 180, 98.5, 99, 98.2, 98.8, 120)); B.push_back(bar(t += 180, 98.8, 99.2, 98.6, 99, 110));
        const std::vector<spm::Mark> M = calls0(B, L, 180, 8 * 60 + 30, 0.25);
        CHECK(M.size() == 2 && !M[0].c && !M[0].self && M[1].c && M[1].t == M[0].t + 180, ("SR + c: " + str(M)).c_str());
    }
    {   // 3. BV under 50 (a bigger candle 30 candles before) -> no badge; with bvMin 20 -> a badge
        std::vector<bsr::Bar> B = base(); B[OFF + 40].v = 5000; long long t = B.back().t;
        B.push_back(bar(t += 180, 98.0, 99.2, 97.5, 98.75, 900));
        B.push_back(bar(t += 180, 98.75, 99.5, 98.5, 99.25, 150)); B.push_back(bar(t += 180, 99.25, 99.75, 99.0, 99.5, 120)); B.push_back(bar(t += 180, 99.5, 99.8, 99.2, 99.6, 110));
        std::vector<bsr::Why> W;
        CHECK(calls0(B, L, 180, 8 * 60 + 30, 0.25, &W).empty(), "BV 29 < 50 and BVMax 29 < 99: no badge");
        CHECK(!W.empty() && W[0].why == "BV 29 < 50, BVMax 29 < 99", ("the reason is the BV: " + (W.empty() ? std::string("none") : W[0].why)).c_str());
        CHECK(calls0(B, L, 180, 8 * 60 + 30, 0.25, nullptr, 20).size() == 1, "BV 29 >= 20: a badge");
    }
    {   // 4. a second push that does not go deeper than the first run -> one badge only; a deeper one with a spike -> a second badge
        std::vector<bsr::Bar> B = base(); long long t = B.back().t;
        B.push_back(bar(t += 180, 98.0, 99.2, 97.5, 98.75, 900));
        for (int k = 0; k < 6; ++k) B.push_back(bar(t += 180, 99, 100, 98.6, 99.5, 100));
        B.push_back(bar(t += 180, 98.5, 99, 97.5, 98.75, 2000));   // back to 97.50, not deeper: already run
        for (int k = 0; k < 3; ++k) B.push_back(bar(t += 180, 99, 99.5, 98.6, 99.25, 100));
        std::vector<spm::Mark> M = calls0(B, L, 180, 8 * 60 + 30, 0.25);
        CHECK(M.size() == 1, ("an equal low is not a new run: " + str(M)).c_str());
        B.push_back(bar(t += 180, 98.5, 99, 97.25, 98.9, 3000));   // 1 tick deeper, the biggest candle: a new run
        for (int k = 0; k < 3; ++k) B.push_back(bar(t += 180, 99, 99.5, 98.6, 99.25, 100));
        M = calls0(B, L, 180, 8 * 60 + 30, 0.25);
        CHECK(M.size() == 1 && M[0].lvl == "PDL", ("(10:33) a deeper push is not a new run - only the first run of the key level: " + str(M)).c_str());
        M = calls0(B, L, 180, 8 * 60 + 30, 0.25, nullptr, bsr::BV_MIN, true);
        CHECK(M.size() == 2 && M[1].self && M[1].lvl == "LOD" && M[0].lvl == "PDL", ("(switched-off option) deeper = a run of the earlier low, labelled LOD: " + str(M)).c_str());
        // the earlier low's pool rules: held 10+ candles, a 1-ATR bounce, less than 1 ATR past it
        std::vector<bsr::Bar> C = base(); long long u = C.back().t;
        C.push_back(bar(u += 180, 98.0, 99.2, 97.5, 98.75, 900));
        for (int k = 0; k < 4; ++k) C.push_back(bar(u += 180, 99, 100, 98.6, 99.5, 100));
        C.push_back(bar(u += 180, 98.5, 99, 97.25, 98.9, 3000)); for (int k = 0; k < 3; ++k) C.push_back(bar(u += 180, 99, 99.5, 98.6, 99.25, 100));
        std::vector<bsr::Why> W; M = calls0(C, L, 180, 8 * 60 + 30, 0.25, &W, bsr::BV_MIN, true);
        bool held = false; for (const bsr::Why& y : W) if (y.why.find("held 5 candles (< 10)") != std::string::npos) held = true;
        CHECK(M.size() == 1 && held, ("held 5 candles: no second run: " + str(M)).c_str());
        std::vector<bsr::Bar> F = base(); u = F.back().t;
        F.push_back(bar(u += 180, 98.0, 99.2, 97.5, 98.75, 900));
        for (int k = 0; k < 12; ++k) F.push_back(bar(u += 180, 97.9, 98.1, 97.75, 98.0, 100));   // no bounce: hugging the low
        F.push_back(bar(u += 180, 98.0, 98.2, 97.25, 98.1, 3000)); for (int k = 0; k < 3; ++k) F.push_back(bar(u += 180, 98.1, 98.3, 97.9, 98.2, 100));
        W.clear(); M = calls0(F, L, 180, 8 * 60 + 30, 0.25, &W, bsr::BV_MIN, true);
        bool nb = false; for (const bsr::Why& y : W) if (y.why.find("no 1-ATR bounce") != std::string::npos) nb = true;
        CHECK(M.size() == 1 && nb, ("no bounce from the earlier low: no second run: " + str(M)).c_str());
        std::vector<bsr::Bar> G = base(); u = G.back().t;
        G.push_back(bar(u += 180, 98.0, 99.2, 97.5, 98.75, 900));
        for (int k = 0; k < 12; ++k) G.push_back(bar(u += 180, 99, 100, 98.6, 99.5, 100));
        G.push_back(bar(u += 180, 98.5, 99, 93.0, 97.9, 3000)); for (int k = 0; k < 3; ++k) G.push_back(bar(u += 180, 97.9, 98.5, 93.5, 98.2, 100));   // 4.5 points past it
        W.clear(); M = calls0(G, L, 180, 8 * 60 + 30, 0.25, &W, bsr::BV_MIN, true);
        bool brk = false; for (const bsr::Why& y : W) if (y.why.find("a break") != std::string::npos) brk = true;
        CHECK(M.size() == 1 && brk, ("1+ ATR past the earlier low = a break: " + str(M)).c_str());
    }
    {   // 5. ONL only exists from the RTH open: a 6:00 AM push under it (and only it) is not a run; VAL never counts
        std::vector<bsr::Bar> B; prefix(B, T(3, 0), 99.5, 101.0); long long t = T(3, 0);
        for (int i = 0; i < 50; ++i) { t += 180; B.push_back(bar(t, 100, 101, 99.5, 100.25, 100 + (i % 3))); }
        const std::vector<bsr::Lv> L2 = { { "ONL", 99.0 }, { "VAL", 99.25 } };
        B.push_back(bar(t += 180, 99.6, 99.7, 98.5, 99.5, 900));
        for (int k = 0; k < 3; ++k) B.push_back(bar(t += 180, 99.5, 100, 99.2, 99.8, 100));
        CHECK(calls0(B, L2, 180, 8 * 60 + 30, 0.25).empty(), "a level that does not exist yet / VAL: no run");
    }
    {   // 6. a high mirrored: buy stops over PDH, the candle closes red -> SRc [PDH], side +1
        std::vector<bsr::Bar> B = base(); long long t = B.back().t;
        B.push_back(bar(t += 180, 103.5, 103.75, 101.0, 101.25, 900));
        B.back().o = 102.0; B.back().c = 101.5;
        for (int k = 0; k < 3; ++k) B.push_back(bar(t += 180, 101.5, 102.0, 101.0, 101.25, 100));
        const std::vector<spm::Mark> M = calls0(B, L, 180, 8 * 60 + 30, 0.25);
        CHECK(M.size() == 1 && M[0].self && M[0].side == 1 && M[0].lvl == "PDH", ("high mirror: " + str(M)).c_str());
    }
    {   // 7. undecided: only 1 closed candle after the low -> nothing yet; the low taken out right after -> not that candle
        std::vector<bsr::Bar> B = base(); long long t = B.back().t;
        B.push_back(bar(t += 180, 98.0, 99.2, 97.5, 98.75, 900)); B.push_back(bar(t += 180, 98.75, 99.5, 98.5, 99.25, 150));
        CHECK(calls0(B, L, 180, 8 * 60 + 30, 0.25).empty(), "1 candle after: not decided yet");
        { std::vector<bsr::Bar> B2 = B; B2.push_back(bar(t + 180, 99.25, 99.6, 99.0, 99.5, 120));
          CHECK(calls0(B2, L, 180, 8 * 60 + 30, 0.25).empty(), "(review) 2 candles after: still not decided (all 3 must close - no repaint)");
          B2.push_back(bar(t + 360, 99.5, 99.6, 97.25, 97.5, 130));   // the 3rd trades 1 tick past E's low: E never gets a badge
          bool onE = false; for (const spm::Mark& m : calls0(B2, L, 180, 8 * 60 + 30, 0.25)) if (m.t == B[OFF + 70].t) onE = true;
          CHECK(!onE, "(review) the 3rd candle 1 tick past E: no badge on E, and none was shown before"); }
        B.push_back(bar(t += 180, 99.0, 99.1, 97.0, 97.25, 120)); B.push_back(bar(t += 180, 97.25, 97.5, 96.9, 97.4, 100));
        const std::vector<spm::Mark> M = calls0(B, L, 180, 8 * 60 + 30, 0.25);
        bool none = true; for (const spm::Mark& m : M) if (m.t == B[OFF + 70].t) none = false;
        CHECK(none, ("the low did not hold: no badge on it: " + str(M)).c_str());
    }
    {   // 10. (review, Stop Spike 1.3.2 covered()) the whole session on the chart, else no badge
        std::vector<bsr::Bar> B = base(70, false); long long t = B.back().t;   // the chart starts at 5:03 AM: part of the session is missing
        B.push_back(bar(t += 180, 98.0, 99.2, 97.5, 98.75, 900)); for (int k = 0; k < 3; ++k) B.push_back(bar(t += 180, 99, 99.5, 98.6, 99.25, 100));
        std::vector<bsr::Why> W; CHECK(calls0(B, L, 180, 8 * 60 + 30, 0.25, &W).empty() && !W.empty() && W[0].why == "part of the session is missing (first candle 05:03)",
              ("the session's first candle 05:03: no badge (" + (W.empty() ? std::string("no reason") : W[0].why) + ")").c_str());
        std::vector<bsr::Bar> H = base(); t = H.back().t;
        H.push_back(bar(t += 180, 98.0, 99.2, 97.5, 98.75, 900)); for (int k = 0; k < 3; ++k) H.push_back(bar(t += 180, 99, 99.5, 98.6, 99.25, 100));
        CHECK(calls0(H, L, 180, 8 * 60 + 30, 0.25).size() == 1, "the whole session: the badge");
        H.erase(H.begin() + 100, H.begin() + 115); W.clear();   // 15 candles missing at 10:03 PM: a 48-min hole
        CHECK(calls0(H, L, 180, 8 * 60 + 30, 0.25, &W).empty() && !W.empty() && W[0].why.find("48-min hole") != std::string::npos,
              ("a 48-min hole in the session: no badge (" + (W.empty() ? std::string("no reason") : W[0].why) + ")").c_str());
    }
    {   // 11. (review) random sessions replayed candle by candle: a badge, once shown, is never removed
        int removed = 0, shown = 0;
        for (int seed = 1; seed <= 300; ++seed) {
            unsigned r = (unsigned)seed * 2654435761u; auto rnd = [&](int m) { r = r * 1103515245u + 12345u; return (int)((r >> 16) % (unsigned)m); };
            std::vector<bsr::Bar> B; long long t = D0 - 7 * 3600 - 300LL * 180; double p = 100;
            for (int i = 0; i < 700; ++i) { t += 180; const double o = p; p += (rnd(9) - 4) * 0.25;
                B.push_back(bar(t, o, std::max(o, p) + rnd(4) * 0.25, std::min(o, p) - rnd(4) * 0.25, p, rnd(20) == 0 ? 3000 + rnd(3000) : 50 + rnd(200))); }
            std::vector<bsr::Lv> LV; const char* nm[] = { "PDL", "PDH", "PWL", "PWH", "AsiaLO", "AsiaHI", "LonLO", "LonHI", "ONL", "ONH", "PHL", "PHH" };
            for (int i = 0; i < 12; ++i) { bsr::Lv v; v.name = nm[i]; v.px = 100 + ((i % 2) ? 1 : -1) * (0.5 + rnd(40) * 0.25); LV.push_back(v); }
            std::vector<bsr::Bar> R(B.begin(), B.begin() + 300); std::string last;
            for (size_t n = 300; n < B.size(); ++n) { R.push_back(B[n]);
                const std::string s = str2(calls0(R, LV, 180, 510, 0.25)); if (s.compare(0, last.size(), last) != 0) ++removed; last = s; }
            for (char ch : last) if (ch == '[') ++shown;
        }
        CHECK(removed == 0 && shown >= 5, ("300 random sessions: " + std::to_string(shown) + " badges, " + std::to_string(removed) + " removed").c_str());
    }
    {   // (1.1.0) BVMax: same-colour count wins when it is larger; cap 99; NaN / 0 / negative volume = 0
        std::vector<bsr::Bar> B; long long t = 0;
        for (int i = 0; i < 10; ++i) B.push_back(bar(t += 180, 100, 101, 99, 99.5, 50));   // red, 50
        B.push_back(bar(t += 180, 100, 101, 99, 100.5, 200));                            // green, 200 (bigger than the reds, the only green)
        for (int i = 0; i < 5; ++i) B.push_back(bar(t += 180, 100, 101, 99, 99.5, 300)); // red, 300
        B.push_back(bar(t += 180, 100, 101, 99, 100.5, 250));                            // green 250: all = 0 (a 300 just before), same = 1 (the 200 green)
        std::vector<int> m = bsr::bvMax(B);
        CHECK(m[10] == 10 && m.back() == 1 && m[11] == 11, ("BVMax all vs same colour: " + std::to_string(m[10]) + " " + std::to_string(m[11]) + " " + std::to_string(m.back())).c_str());
        std::vector<bsr::Bar> C; for (int i = 0; i < 150; ++i) C.push_back(bar(t += 180, 100, 101, 99, 100.5, 10));
        C.push_back(bar(t += 180, 100, 101, 99, 100.5, 1000)); C.push_back(bar(t += 180, 100, 101, 99, 100.5, std::nan(""))); C.push_back(bar(t += 180, 100, 101, 99, 100.5, -5)); C.push_back(bar(t += 180, 100, 101, 99, 100.5, 0));
        m = bsr::bvMax(C);
        CHECK(m[150] == 99 && m[151] == 0 && m[152] == 0 && m[153] == 0 && m[0] == 0, "BVMax cap 99; NaN / negative / 0 volume = 0; the first candle = 0");
        CHECK(bsr::bvMax(std::vector<bsr::Bar>()).empty(), "BVMax of nothing");
    }
    {   // (review 1.1.0) several candles qualify: the biggest BVMax wins (an earlier 99 beats a later 60); a 99 / 99 tie goes to the later one
        std::vector<bsr::Bar> B = base(130); long long t = B.back().t;          // 130 quiet candles of ~100 lots: BVMax caps at 99 for a 1000+ candle
        B.push_back(bar(t += 180, 99.0, 99.2, 97.75, 97.9, 2000));               // red, past PDL 98, BVR 99 (all 99)
        B.push_back(bar(t += 180, 98.2, 98.3, 97.5, 97.6, 150));                 // red (body 0.6, not a doji), a new low 97.50, BVMax small (the 2000 just before)
        B.push_back(bar(t += 180, 97.6, 98.9, 97.55, 98.8, 120)); B.push_back(bar(t += 180, 98.8, 99.2, 98.6, 99.0, 110)); B.push_back(bar(t += 180, 99, 99.3, 98.8, 99.1, 105));
        std::vector<int> bm = bsr::bvMax(B); const size_t k0 = B.size() - 5;
        std::vector<spm::Mark> M = calls0(B, L, 180, 8 * 60 + 30, 0.25);
        CHECK(bm[k0] == 99 && bm[k0 + 1] < 50 && M.size() == 2 && M[0].t == B[k0].t && !M[0].self && M[1].c && M[1].t == B[k0 + 2].t,
              ("the 99 candle (not the later low) is the SR candle, c 2 candles later: " + str(M) + " bvmax " + std::to_string(bm[k0]) + "/" + std::to_string(bm[k0 + 1])).c_str());
        std::vector<bsr::Bar> C = base(130); t = C.back().t;
        C.push_back(bar(t += 180, 99.0, 99.2, 97.75, 97.9, 2000));               // red 2000: BVMax 99
        C.push_back(bar(t += 180, 97.9, 98.6, 97.5, 98.5, 1500));                // green 1500, a new low: BVG 99 (no green as big before) - a tie
        C.push_back(bar(t += 180, 98.5, 99.0, 98.4, 98.9, 120)); C.push_back(bar(t += 180, 98.9, 99.2, 98.7, 99.0, 110)); C.push_back(bar(t += 180, 99, 99.3, 98.8, 99.1, 105));
        bm = bsr::bvMax(C); const size_t c0 = C.size() - 5; M = calls0(C, L, 180, 8 * 60 + 30, 0.25);
        CHECK(bm[c0] == 99 && bm[c0 + 1] == 99 && M.size() == 1 && M[0].self && M[0].t == C[c0 + 1].t, ("a 99 / 99 tie: the later candle, SRc: " + str(M)).c_str());
    }
    {   // (review 1.1.0) the reason names the best BV and BVMax of the 3 candles; Why.bv carries the BVMax
        std::vector<bsr::Bar> B = base(); B[OFF + 40].v = 5000; long long t = B.back().t;
        B.push_back(bar(t += 180, 99.0, 99.2, 97.75, 97.9, 900));     // red, past PDL: BVMax 29 (BVR has the same 5000 cut-off) - the best
        B.push_back(bar(t += 180, 97.9, 98.0, 97.5, 97.95, 150));     // the low, BVMax small
        B.push_back(bar(t += 180, 97.95, 98.9, 97.6, 98.8, 120)); B.push_back(bar(t += 180, 98.8, 99.2, 98.6, 99.0, 110)); B.push_back(bar(t += 180, 99, 99.3, 98.8, 99.1, 105));
        std::vector<bsr::Why> W; calls0(B, L, 180, 8 * 60 + 30, 0.25, &W);
        const bsr::BvStats st = bsr::bvStats(B); const std::vector<int>& bm = st.mx; const int best = std::max(bm[B.size() - 5], std::max(bm[B.size() - 4], bm[B.size() - 6]));
        const int besta = std::max(st.all[B.size() - 5], std::max(st.all[B.size() - 4], st.all[B.size() - 6]));
        CHECK(W.size() == 1 && W[0].why == "BV " + std::to_string(besta) + " < 50, BVMax " + std::to_string(best) + " < 99" && W[0].bv == best && W[0].t == B[B.size() - 4].t,
              ("turned away at the low with the best BVMax: " + (W.empty() ? std::string("none") : W[0].why + " bv " + std::to_string(W[0].bv))).c_str());
    }
    {   // (review 1.1.0) bvMax = the Volume pane (vrr::Engine) on 40 seeded random sessions of up to 4000 candles: colour mixes from 2% to 98%
        // green, ties, 0 / NaN / negative volume - the same-colour cap and the 1500 look-back are reached
        unsigned long long sd = 99991; auto rnd = [&](int n) { sd = sd * 6364136223846793005ULL + 1442695040888963407ULL; return (int)((sd >> 33) % (unsigned long long)n); };
        int bad = 0, n99s = 0, n99a = 0; size_t tot = 0;
        for (int run = 0; run < 40; ++run) {
            const int len = 500 + rnd(3500), pg = 2 + rnd(97); std::vector<bsr::Bar> B; long long t = 0; vrr::Engine VE; VE.mode = vrr::VOL;
            for (int i = 0; i < len; ++i) { const bool g = rnd(100) < pg; const int z = rnd(200);
                const double v = z == 0 ? 0.0 : z == 1 ? std::nan("") : z == 2 ? -3.0 : (double)(rnd(10) == 0 ? 50 + rnd(5000) : 50 + rnd(60));
                B.push_back(bar(t += 180, 100, 101, 99, g ? 100.5 : 99.5, v)); }
            const bsr::BvStats bs2 = bsr::bvStats(B); const std::vector<int>& bm = bs2.mx;
            for (size_t i = 0; i < B.size(); ++i) { vrr::Bar b; b.t = B[i].t; b.o = B[i].o; b.h = B[i].h; b.l = B[i].l; b.c = B[i].c; b.v = B[i].v; VE.addBar(b);
                const vrr::Stat& st = VE.S.back(); if (st.mx() != bm[i] || st.all != bs2.all[i]) ++bad; /* (1.2.0) BV too */ if (st.same >= 99 && st.all < 99) ++n99s; if (st.all >= 99) ++n99a; }
            tot += B.size(); }
        CHECK(bad == 0 && n99s > 0 && n99a > 0, ("bvMax = the Volume pane on " + std::to_string(tot) + " random candles: " + std::to_string(bad) + " differ (same-colour cap hit " + std::to_string(n99s) + ", all cap " + std::to_string(n99a) + ")").c_str());
    }
    {   // (1.2.0) BV 50+ OR BVMax 99+: a same-colour 99+ with a small BV qualifies; a same-colour 60 with a small BV does not; BV 50 does
        // base candles are green; 30 candles before the run a big GREEN candle (5000) caps BV / BVG for green candles at ~29
        auto mk = [&](bool redRun, double runV, int bigAt, double bigV) {
            std::vector<bsr::Bar> B = base(); if (bigAt >= 0) B[(size_t)bigAt].v = bigV; long long t = B.back().t;
            if (redRun) B.push_back(bar(t += 180, 99.0, 99.2, 97.5, 97.75, runV));         // red run candle
            else        B.push_back(bar(t += 180, 98.0, 99.2, 97.5, 98.75, runV));         // green run candle
            B.push_back(bar(t += 180, redRun ? 97.75 : 98.75, 99.5, 97.9, 99.25, 150)); B.push_back(bar(t += 180, 99.25, 99.75, 99.0, 99.5, 120)); B.push_back(bar(t += 180, 99.5, 99.8, 99.2, 99.6, 110));
            return B; };
        // a red 900 with the big green 30 back: BV 29 (all); the base has no red candles, so BVR 0 -> BVMax 29: no badge
        std::vector<bsr::Bar> A = mk(true, 900, OFF + 40, 5000); bsr::BvStats sa = bsr::bvStats(A); const size_t ka = A.size() - 4;
        // 130 small red candles two days before: BVR reaches 99+ while BV stays 29
        std::vector<bsr::Bar> Rr; { long long t = D0 - 86400 * 2; for (int i = 0; i < 130; ++i) Rr.push_back(bar(t += 180, 100.5, 101, 99.5, 100.0, 80)); }   // red, 80 lots, the day before
        std::vector<bsr::Bar> X = A; X.insert(X.begin(), Rr.begin(), Rr.end()); bsr::BvStats sx = bsr::bvStats(X); const size_t kx = X.size() - 4;
        std::vector<bsr::Why> W;
        CHECK(sa.all[ka] == 29 && sa.mx[ka] == 29 && calls0(A, L, 180, 8 * 60 + 30, 0.25, &W).empty() && !W.empty() && W[0].why == "BV 29 < 50, BVMax 29 < 99",
              ("red run, BV 29, BVR 0: no badge (" + std::to_string(sa.all[ka]) + "/" + std::to_string(sa.mx[ka]) + ")").c_str());
        CHECK(sx.all[kx] == 29 && sx.mx[kx] == 99 && calls0(X, L, 180, 8 * 60 + 30, 0.25).size() == 2,
              ("red run, BV 29 but BVR 99+ (the biggest red in 99+ reds): SR + c (" + std::to_string(sx.all[kx]) + "/" + std::to_string(sx.mx[kx]) + ")").c_str());
        std::vector<bsr::Bar> Y = A; Y.insert(Y.begin(), Rr.begin(), Rr.begin() + 60); bsr::BvStats sy = bsr::bvStats(Y); const size_t ky = Y.size() - 4;
        W.clear();
        CHECK(sy.all[ky] == 29 && sy.mx[ky] == 60 && calls0(Y, L, 180, 8 * 60 + 30, 0.25, &W).empty() && !W.empty() && W[0].why == "BV 29 < 50, BVMax 60 < 99",
              ("red run, BV 29, BVR 60 (BVMax 60 < 99): no badge in 1.2.0 (1.1.0 would show it) (" + std::to_string(sy.mx[ky]) + ")").c_str());
        std::vector<bsr::Bar> Z = mk(false, 900, OFF + 19, 5000); bsr::BvStats sz = bsr::bvStats(Z); const size_t kz = Z.size() - 4;
        CHECK(sz.all[kz] == 50 && sz.mx[kz] < 99 && calls0(Z, L, 180, 8 * 60 + 30, 0.25).size() == 1,
              ("green run, BV " + std::to_string(sz.all[kz]) + " (50+), BVMax under 99: SRc").c_str());
    }
    {   // 8. empty / bad input
        CHECK(calls0(std::vector<bsr::Bar>(), L, 180, 510, 0.25).empty(), "no bars");
        CHECK(calls0(base(), L, 180, 510, 0.0).empty(), "no tick");
        CHECK(bsr::knownAt("AsiaLO", 0, 510) == 9 * 3600 && bsr::knownAt("LonHI", 0, 510) == 14 * 3600 + 1800 && bsr::knownAt("PHL", 0, 430) == 7 * 3600 + 430 * 60, "known times");
        CHECK(bsr::sideOf("VAL") == 0 && bsr::sideOf("DPoc") == 0 && bsr::sideOf("Open") == 0 && bsr::sideOf("PWH") == 1 && bsr::sideOf("AsiaLO") == -1 && bsr::sideOf("CWH") == 1 && bsr::sideOf("CWL") == -1 && bsr::knownAt("CWL", 5, 510) == 5, "price levels only (+ CWH / CWL from the session start)");
        CHECK(bsr::sessStartOf(T(17, 0)) == T(17, 0) - 86400 && bsr::sessStartOf(T(17, 3)) == T(17, 0), "the 5:00 PM session start");
    }
    {   // 9. real candles, Mon Dec 14 (IRT bar END times), the levels of LRA-KeyLevels at 10:12 AM - the mockup sr-badge-mockup.html v0.1
        std::vector<bsr::Bar> H = load("hg_1214_bars.txt"); const std::vector<bsr::Lv> HL = keys("hg_1214_keys.txt");
        std::vector<bsr::Why> W; const std::vector<spm::Mark> M = calls0(H, HL, 180, 7 * 60 + 10, 0.0005, &W);
        CHECK(str2(M) == "SR22:42[PFL] c22:48 SR04:00[AsiaLO] c04:03 SRc07:21[ONL] ", ("copper (1.1.0: 7:21 = SRc, the ONL run, BVMax 50+): " + str2(M)).c_str());
        std::string w; for (const bsr::Why& y : W) w += hhmm(y.t) + " " + y.why + "; ";
        CHECK(w.find("09:57") == std::string::npos && w.find("no spike") == std::string::npos, ("copper 9:57 = not a run (ONL already run); no 'no spike' reason any more: " + w).c_str());
        std::vector<bsr::Why> W2; calls0(H, HL, 180, 7 * 60 + 10, 0.0005, &W2, bsr::BV_MIN, true);
        bool lod = false; for (const bsr::Why& y : W2) if (hhmm(y.t) == "09:57" && y.lvl == "LOD" && y.why.compare(0, 3, "BV ") == 0) lod = true;
        { std::string w2; for (const bsr::Why& y : W2) w2 += hhmm(y.t) + " " + y.lvl + " " + y.why + "; ";
          CHECK(lod, ("(switched-off option) 9:57 = a run of the earlier low (LOD), BV under 50 and BVMax under 99: " + w2).c_str()); }
        const std::string m20 = str2(calls0(H, HL, 180, 7 * 60 + 10, 0.0005, nullptr, 20));
        CHECK(m20 == "SR22:42[PFL] c22:48 SR04:00[AsiaLO] c04:03 SRc07:21[ONL] ", ("copper with BVMax 20: the same: " + m20).c_str());
        const std::string m20d = str2(calls0(H, HL, 180, 7 * 60 + 10, 0.0005, nullptr, 20, true));
        CHECK(m20d == "SR22:42[PFL] c22:48 SR04:00[AsiaLO] c04:03 SRc07:21[ONL] SRc09:57[LOD] ", ("BVMax 20 + the deeper option: + SRc 9:57 [LOD]: " + m20d).c_str());
        {   // (1.1.0) bvMax = the Volume pane's BVMax (VolRangeLogic statFor: all + same colour, the larger, cap 99, look 1500) candle by candle
            vrr::Engine VE; VE.mode = vrr::VOL; int bad = 0; const std::vector<int> bm = bsr::bvMax(H);
            for (size_t i = 0; i < H.size(); ++i) { vrr::Bar b; b.t = H[i].t; b.o = H[i].o; b.h = H[i].h; b.l = H[i].l; b.c = H[i].c; b.v = H[i].v;
                VE.addBar(b); if (VE.S.back().mx() != bm[i]) ++bad; }
            CHECK(bad == 0, ("bvMax matches the Volume pane on every copper candle: " + std::to_string(bad) + " differ").c_str());
            int i721 = -1, i718 = -1; for (size_t i = 0; i < H.size(); ++i) { if (hhmm(H[i].t) == "07:21") i721 = (int)i; if (hhmm(H[i].t) == "07:18") i718 = (int)i; }
            CHECK(i721 >= 0 && bm[(size_t)i721] >= 50, ("copper 7:21 BVMax >= 50: " + std::to_string(i721 >= 0 ? bm[(size_t)i721] : -1)).c_str());
            CHECK(i718 >= 0 && bm[(size_t)i718] < 50, ("copper 7:18 BVMax < 50: " + std::to_string(i718 >= 0 ? bm[(size_t)i718] : -1)).c_str());
        }
        std::vector<bsr::Bar> E = load("es_1214_bars.txt"); const std::vector<bsr::Lv> EL = keys("es_1214_keys.txt");
        const std::vector<spm::Mark> M2 = calls0(E, EL, 180, 8 * 60 + 30, 0.25);
        CHECK(str2(M2) == "SR02:06[PFH] c02:12 SRc08:45[PHH] ", ("ES: + (BarStopRun 1.3.0) SRc 8:45 PhrH, a new RTH high past the pre-open hour's high: " + str2(M2)).c_str());
        // replay: candle by candle the badges only ever appear (never repainted once decided), and the end state is the straight pass
        std::vector<bsr::Bar> R; std::string last; bool grow = true;
        for (size_t i = 0; i < H.size(); ++i) { R.push_back(H[i]); if (bsr::sessStartOf(R.back().t) != bsr::sessStartOf(H.back().t)) continue;
            const std::string s = str2(calls0(R, HL, 180, 7 * 60 + 10, 0.0005)); if (s.compare(0, last.size(), last) != 0) grow = false; last = s; }
        CHECK(grow && last == str2(M), ("replay never removes a badge: " + last).c_str());
    }
    std::printf("%s: %d passed, %d failed\n", fails ? "FAILED" : "ALL OK", passes, fails);
    return fails ? 1 : 0;
}
