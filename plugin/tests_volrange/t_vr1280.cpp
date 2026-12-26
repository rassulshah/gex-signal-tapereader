// t_vr1280.cpp - VolRangeLogic 1.28.0 / lsVolRead 1.29.0 (Rassul 2026-12-17 21:52-22:00 CT "i want the volume bars to only be colored when ther is a pivot or within
// 2 bars and meets the volume thresholds and only then have the BV max number", "i am trying to color the stop run bar", "only color 99+ bars", "build";
// stop-run-volume-bars-mockup.html): the Volume pane colours only the stop-run bar of each ZigZag pivot - the pivot candle or one of the 2 before it, BVMax 99+,
// the biggest volume; (22:02 "color the stop run bars too") and Price Wave's SR / SRc candles (LRA_SRT_); (22:06 "the color should match the bar color") in the candle's colour;
// the BVMax on it; every other bar grey with no number or letter. The Range pane is unchanged.
#include "../VolRangeLogic.h"
#include <cstdio>
#include <fstream>
#include <string>
static int passes = 0, fails = 0;
static void C(bool c, const std::string& m) { if (c) ++passes; else { ++fails; std::printf("FAIL %s\n", m.c_str()); } }
static std::vector<vrr::Bar> load(const char* f) { std::vector<vrr::Bar> B; std::ifstream in(f); vrr::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
static std::string hm(long long t) { const long long s = ((t % 86400) + 86400) % 86400; int h = (int)(s / 3600) % 12; if (!h) h = 12; char b[16]; std::snprintf(b, sizeof b, "%d:%02d", h, (int)(s % 3600 / 60)); return b; }
static long long T(int d, int h, int m) { return 1797465600LL + (long long)(d - 17) * 86400 + h * 3600 + m * 60; }
static vrr::Engine build(const std::vector<vrr::Bar>& B, int mode, double tick, const char* mkt) { vrr::Engine E; E.mode = mode; E.tick = tick; E.spb = 180; E.mkt = mkt; E.hlOn = true; for (const vrr::Bar& b : B) E.addBar(b, b.t); return E; }
static std::string srvList(const vrr::Engine& E, long long from, long long to) { std::string g; for (int i = 0; i < (int)E.T.size(); ++i) if (E.T[(size_t)i] >= from && E.T[(size_t)i] <= to && E.svAt(i)) g += hm(E.T[(size_t)i]) + (E.svAt(i) < 0 ? "L " : "H "); return g; }
int main() {
    C(std::string(vrr::VERSION) == "1.32.0" && vrr::SRV_BACK == 2 && vrr::SRV_MIN == 99, "VolRangeLogic 1.28.0: the pivot or the 2 before it, BVMax 99+");
    {   // NQ Tue Dec 15 5:00 - 9:30 AM: 7:12 (1,196 lots, BV 99) = the stop run into the 7:15 high; 7:33 (2,621) into the 7:39 low; 8:42 (11,225) the low; 6:03 (BVMax 68) and 8:03 (9) not
        const std::vector<vrr::Bar> B = load("nq_1215.txt"); const vrr::Engine E = build(B, vrr::VOL, 0.25, "NQ");
        const std::string g = srvList(E, T(15, 5, 0), T(15, 9, 30)); std::printf("  NQ 12/15: %s\n", g.c_str());
        C(g.find("7:12H ") != std::string::npos, "NQ 7:12 AM: the stop-run bar over the 7:15 high (red)");
        C(g.find("7:15H") == std::string::npos, "not the 7:15 pivot candle itself (617 lots - the 7:12 candle has the bigger volume)");
        C(g.find("7:33L ") != std::string::npos && g.find("8:42L ") != std::string::npos, "7:33 and 8:42 AM: stop runs under lows (green)");
        C(g.find("6:03") == std::string::npos && g.find("8:03") == std::string::npos && g.find("8:33") == std::string::npos, "6:03 (BVMax 68), 8:03 (9) and the 8:33 open bar (3 before the low) stay grey");
        // the layout: only those bars coloured; a "99+" on each; no other number or letter
        vrr::View v; v.l = 0; v.t = 0; v.r = 4000; v.b = 300; v.bw = 8; v.textH = 12; int a = 0; while (a < (int)E.T.size() && E.T[(size_t)a] < T(15, 5, 0)) ++a; v.first = a; v.last = (int)E.T.size() - 1;
        v.X = [a](int i) { return 10.0 + (i - a) * 9.0; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; };
        const std::vector<vrr::Prim> P = vrr::layout(E, v, nullptr, -1);
        int col = 0, grey = 0, sr = 0, nums = 0, other = 0, match = 0; for (int i = a; i <= v.last; ++i) if (E.svAt(i)) ++sr;
        for (const vrr::Prim& p : P) { if (p.fs) continue;   /* (1.32.0) the strip on top: t_vr1320 */
            if (p.fill && !p.oval && p.y1 == v.b) { if (p.col == vrr::C_GREY) ++grey; else { ++col;
                    const int i = a + (int)std::lround(((p.x0 + p.x1) / 2.0 - 10.0) / 9.0); if (i >= 0 && i < (int)E.G.size() && p.col == (E.G[(size_t)i] ? vrr::C_UP : vrr::C_DN)) ++match; } }
            if (!p.fill && !p.line && !p.text.empty() && p.x1 < v.r - vrr::BOX_W - 6) { if (p.text == "99+") ++nums; else if (p.text.size() <= 4) { ++other; std::printf("  other text [%s] x %d y %d\n", p.text.c_str(), p.x0, p.y0); } } }
        std::printf("  layout: coloured %d, grey %d, stop-run bars %d, 99+ %d, other short texts %d\n", col, grey, sr, nums, other);
        C(sr >= 3 && col == sr && grey > 50, "only the stop-run bars are coloured");
        C(nums == sr, "a 99+ on each of them");
        C(other == 0, "no other number or letter in the Volume pane");
        C(match == col && col > 0, "(22:06 \"the color should match the bar color\") each in its candle's colour (the 7:12 green candle: a green bar)"); }
    {   // HG tonight: the 7:48 PM high (510 lots, BV 99) - the SR PFH candle; 7:03 PM (BVMax 92) grey under 99+
        const std::vector<vrr::Bar> B = load("hg_1217eve.txt"); const vrr::Engine E = build(B, vrr::VOL, 0.0005, "HG");
        const std::string g = srvList(E, T(17, 17, 0), T(18, 0, 0)); std::printf("  HG tonight: %s\n", g.c_str());
        C(g.find("7:48H ") != std::string::npos, "HG 7:48 PM: the stop-run bar over the high");
        C(g.find("7:03") == std::string::npos && g.find("8:12") == std::string::npos, "7:03 PM (BVMax 92) and 8:12 PM (no pivot) stay grey");
        // no repaint across a replay: one straight pass = the same bars as a replay that stops and restarts half way
        vrr::Engine F; F.mode = vrr::VOL; F.tick = 0.0005; F.spb = 180; F.mkt = "HG"; F.hlOn = true; for (size_t i = 0; i < B.size() / 2; ++i) F.addBar(B[i], B[i].t);
        vrr::Engine G2 = F; for (size_t i = B.size() / 2; i < B.size(); ++i) G2.addBar(B[i], B[i].t);
        bool same = G2.sv.size() == E.sv.size(); for (size_t i = 0; same && i < E.sv.size(); ++i) if (G2.sv[i] != E.sv[i]) same = false;
        C(same, "the same stop-run bars after a restart half way");
        vrr::Engine R = build(B, vrr::RANGE, 0.0005, "HG"); bool none = true; for (size_t i = 0; i < R.sv.size(); ++i) if (R.sv[i]) none = false;
        C(none, "the Range pane keeps no stop-run bars");
        {   // (22:02 "color the stop run bars too") Price Wave's SR candles: the 7:03 PM SRc PDH (BVMax 92) is coloured too, with "92" on it
            vrr::Engine E2 = E; int k = -1; for (int i = 0; i < (int)E2.T.size(); ++i) if (E2.LT[(size_t)i] == T(17, 19, 3)) k = i;
            C(k >= 0 && !E2.svAt(k) && E2.S[(size_t)k].mx() == 92, "7:03 PM: BVMax 92, not a 99+ pivot bar");
            E2.srB[T(17, 19, 3)] = 1;
            vrr::View v; v.l = 0; v.t = 0; v.r = 3000; v.b = 300; v.bw = 8; v.textH = 12; v.first = k - 20; v.last = k + 20; const int a = k - 20;
            v.X = [a](int i) { return 10.0 + (i - a) * 9.0; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; };
            const std::vector<vrr::Prim> P = vrr::layout(E2, v, nullptr, -1); const int xk = (int)std::lround(v.X(k)); bool colored = false, num = false;
            for (const vrr::Prim& p : P) { if (p.fill && !p.oval && p.y1 == v.b && p.x0 <= xk && xk <= p.x1 && p.col == (E2.G[(size_t)k] ? vrr::C_UP : vrr::C_DN)) colored = true; if (!p.fill && p.text == "92" && p.x0 <= xk && xk <= p.x1) num = true; }
            C(colored && num, "the SR candle's bar coloured (its candle's colour) with 92 on it");
            const std::vector<vrr::Prim> P0 = vrr::layout(E, v, nullptr, -1); bool grey = false; for (const vrr::Prim& p : P0) if (p.fill && !p.oval && p.y1 == v.b && p.x0 <= xk && xk <= p.x1 && p.col == vrr::C_GREY) grey = true;
            C(grey, "without Price Wave's list: grey"); }
        const std::string st = vrr::statusText(E, "HG", "HGH7", 180); C(st.find("\nSTOPRUN_BARS,1.28.0 ") != std::string::npos && st.find("\nSRVB,") != std::string::npos, "status: STOPRUN_BARS and the last bars"); }
    std::printf("%s %d pass, %d fail\n", fails ? "FAILED" : "ALL PASS", passes, fails);
    return fails ? 1 : 0;
}
