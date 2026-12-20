// t_done2007.cpp - Price Wave 2.0.7 (Rassul 2026-12-16 14:10 CT "ok.. build" - the 2.0.6 review M1 / L2): once the market is closed (4 - 5 PM,
// Friday 4 PM - Sunday 5 PM) the last daily / 3-hour candle counts as finished on the line and the Trend row; while a period is open, a 3-minute
// override in force colours the daily / 3-hour line's forming segment. Fixture: es3m_1216.txt (ES 3-minute, bar END times).
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <sstream>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static std::string rd(const char* p) { std::ifstream i(p, std::ios::binary); std::stringstream s; s << i.rdbuf(); return s.str(); }
int main() {
    // the clock: CT local seconds
    chk(!swc::mktClosed(1797430200LL), "Wed 2:10 PM: open");
    chk(swc::mktClosed(1797436800LL) && swc::mktClosed(1797438600LL), "Wed 4:00 / 4:30 PM: closed");
    chk(!swc::mktClosed(1797440400LL), "Wed 5:00 PM: open (the next session)");
    chk(!swc::mktClosed(1797523140LL), "Thu 3:59 PM: open");
    chk(swc::mktClosed(1797609600LL) && swc::mktClosed(1797681600LL) && swc::mktClosed(1797785940LL), "Fri 4 PM, Sat noon, Sun 4:59 PM: closed");
    chk(!swc::mktClosed(1797786000LL) && !swc::mktClosed(1797822000LL), "Sun 5 PM, Mon 3 AM: open");
    chk(!swc::mktClosed(0) && !swc::mktClosed(-5), "no clock: open (nothing changes)");
    // (review M3) Christmas / New Year: 2026-12-24 Thu 5 PM .. 12-25 Fri (closed), 2026-12-31 Thu 5 PM .. 2027-01-01 Fri
    chk(swc::mktClosed(1798131600LL) && swc::mktClosed(1798131600LL + 6 * 3600) && swc::mktClosed(1798736400LL) && swc::mktClosed(1798736400LL + 10 * 3600), "Dec 24 / 31 5 PM and the holiday's morning: closed");
    chk(!swc::mktClosed(1798131600LL - 2 * 3600) && !swc::mktClosed(1798736400LL - 26 * 3600), "Dec 24 3 PM, Dec 30 3 PM: open");
    // (review M2) finished = closed and its period over
    chk(swc::formDone(1797436800LL, 180, 1797438600LL) && !swc::formDone(1797440580LL, 180, 1797438600LL), "the 4 PM 3-minute candle at 4:30 PM: finished; one stamped after now: not");
    chk(swc::periodEnd(1797436800LL, 86400) == 1797436800LL && swc::periodEnd(1797436800LL - 16 * 3600, 86400) == 1797436800LL && swc::periodEnd(1797436800LL + 3660, 86400) == 1797436800LL + 86400,
        "a day's end: 4 PM of its session (stamped 4 PM or midnight); stamped after 5 PM = the next session");
    chk(!swc::formDone(1797436800LL + 86400, 86400, 1797438600LL), "a day of the next session (a holiday's trading counted in it) is not finished at 4:30 PM");
    // the Trend row after the close = what it shows when the next session's first bar prints
    std::vector<swc::Bar> A; { std::ifstream in("es3m_1216.txt"); long long t; double o, h, l, c, v;
        while (in >> t >> o >> h >> l >> c >> v) { swc::Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; A.push_back(b); } }
    const long long close15 = 1797350400LL;   // Tue Dec 15 4:00 PM
    int i16 = -1; for (int i = 0; i < (int)A.size(); ++i) if (A[(size_t)i].t == close15) { i16 = i; break; }
    chk(i16 > 100 && i16 + 1 < (int)A.size() && A[(size_t)i16 + 1].t > close15 + 3600, "the fixture: the 4 PM bar, then the 5 PM session");
    if (i16 > 0 && i16 + 1 < (int)A.size()) {
        std::vector<swc::Bar> B(A.begin(), A.begin() + i16); const swc::Bar form = A[(size_t)i16];
        int d = 9, h = 9; swc::alignClosedNow(B, &form, 180, "ES", 0.25, d, h);
        std::vector<swc::Bar> B2(A.begin(), A.begin() + i16 + 1); swc::AlignCache C; const swc::AlignOut o = swc::alignOf(B2, &A[(size_t)i16 + 1], 180, "ES", 0.25, C);
        chk(d == o.d && h == o.h3, "after 4 PM = at 5 PM: daily " + std::to_string(d) + " / " + std::to_string(o.d) + ", 3-hour " + std::to_string(h) + " / " + std::to_string(o.h3));
        swc::AlignCache C0; const swc::AlignOut o0 = swc::alignOf(B, &form, 180, "ES", 0.25, C0);
        std::printf("  Tue 12/15: before the close (yesterday's) daily %d 3-hour %d; after 4 PM daily %d 3-hour %d\n", o0.d, o0.h3, d, h);
        // closedWith = the engine with the candle added
        std::vector<swc::Bar> HD, H3; swc::alBars(B, &form, 180, HD, H3); swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, 10800);
        for (size_t i = 0; i + 1 < H3.size(); ++i) E.addBar(H3[i]);
        swc::Engine E2 = E; E2.addBar(H3.back()); chk(swc::closedWith(E, H3.back()) == swc::closedMa(E2) && E.B.size() + 1 == E2.B.size(), "closedWith = the engine with it closed (the engine untouched)"); }
    {   int d = 9, h = 9; std::vector<swc::Bar> few(A.begin(), A.begin() + 200); swc::alignClosedNow(few, nullptr, 180, "ES", 0.25, d, h); chk(d == 0, "under 9 days: no daily colour"); }
    // the override in force for the current day / 3-hour candle
    {   aln::Tl T; T.curS = 20000; T.curK = 160005; T.OD.push_back(aln::Ov{ 19999, 1, 1 }); T.OD.push_back(aln::Ov{ 20000, 5, -1 }); T.OH.push_back(aln::Ov{ 160004, 1, 1 });
        chk(swc::ovInForce(T, true) == -1 && swc::ovInForce(T, false) == 0, "the day's override: red; no 3-hour one for this candle");
        T.OH.push_back(aln::Ov{ 160005, 9, 1 }); chk(swc::ovInForce(T, false) == 1, "the 3-hour candle's override: green"); }
    // ma3PinAt: only the segment ending on that candle
    {   swc::View v; v.X = [](int j) { return 10.0 + j * 10; }; std::vector<swc::Prim> P(3); for (int k = 0; k < 3; ++k) { P[(size_t)k].k = 2; P[(size_t)k].x1 = 20 + k * 10; P[(size_t)k].col = swc::C_MA_GREY; }
        swc::ma3PinAt(P, v, 3, -1); chk(P[2].col == swc::C_DN && P[1].col == swc::C_MA_GREY && P[0].col == swc::C_MA_GREY, "ma3PinAt pins one segment");
        swc::ma3PinAt(P, v, -1, 1); chk(P[2].col == swc::C_DN, "no candle: nothing"); }
    // (14:22 "to make it more compact , just show the ratio") the Rly / Cob boxes: the ratio only, on the 3-minute chart too
    {   swc::WaveBox a; a.kind = 1; a.x = 3.54; a.vol = 29600; swc::WaveBox j; j.kind = 2; j.jx = 10.0; j.vol = 16500; swc::WaveBox p; p.kind = 0; p.vol = 4600;
        chk(swc::wbText(a, true) == "3.5x" && swc::wbText(j, true) == "10.0x" && swc::wbText(p, true).empty(), "box text: 3.5x / 10.0x / nothing (was 3.5x 29.6k / 10.0x 16.5k / 4.6k)");
        const std::string lg = rd("../SweepCobLogic.h");
        chk(lg.find("t.s = wbText(b, true);") != std::string::npos && lg.find("t.s = wbText(b, v.htf);") == std::string::npos && lg.find("v.textW(wbText(b, true)) : (int)wbText(b, true).size() * 7);") != std::string::npos,
            "wavePocLayout: the compact text on every chart (the column sized to it)"); }
    // (2.0.8, 16:23 "make thinner , smaller font by 25% and slightly more transparent so i can see the candles")
    {   chk(swc::wbColW(28) == 29 && swc::wbColW(10) == 22 && swc::wbTextW8(40) == 32, "the box column: the 8 pt ratio + 6 px, at least 22 px (a 3.5x box ~29 px, was 36)");
        const std::string lg = rd("../SweepCobLogic.h"), hc = rd("../SweepCob.cpp");
        chk(lg.find("f.col = b.kind == 1 ? up : C_WB_JUMP; f.tr = true;") != std::string::npos && lg.find("t.sm = true; t.s = wbText(b, true);") != std::string::npos
            && lg.find("c.x1 = std::min(sx[i] + wbColW(tw), capR[i]);") != std::string::npos, "the fills translucent, the ratio small, the 3-hour columns the same width");
        chk(hc.find("p.tr ? DRAW_TRANSLUCENT : DRAW_OPAQUE") != std::string::npos && hc.find("FONT fbs = fb; fbs.size = 8;") != std::string::npos && hc.find("setFont(p.sm ? (p.plain ? fsm : fbs) :") != std::string::npos,
            "the host: translucent fill, 8 pt bold ratio"); }
    // the host
    {   const std::string h = rd("../SweepCob.cpp");
        chk(h.find("swcFormPin(*S, MA0, v); }   // (2.0.9, Rassul 16:31 \"remove the moving average lines\") no MA line;") != std::string::npos && h.find("if (S->vOk) { std::vector<swc::Prim> MA0; swcFormPin(*S, MA0, v); }") != std::string::npos && h.find("swc::ma3Layout(") == std::string::npos, "(2.0.9) no MA line drawn; the daily and the 3-hour still post the finished candle (swcFormPin)");
        chk(h.find("if (swc::formDone(Z.formBar.t, kSpb, swcClockLocal())) {") != std::string::npos && h.find("Z.fdCol = swc::closedWith(Z.E, f)") != std::string::npos && h.find("bb::key(\"LRA_PWF_\", Z.E.mkt, kSpb, std::string())") != std::string::npos,
            "the line: a finished candle's own close, posted as LRA_PWF_");
        chk(h.find("aln::decode(s, ms, 600000, T) && (kSpb == 86400 ? T.curS == aln::sess(Z.formBar.t) : T.curK == aln::bkey(Z.formBar.t))) Z.fpCol = swc::ovInForce(T, kSpb == 86400);") != std::string::npos, "the line: the override in force, the same 3-hour candle, under 10 minutes old");
        chk(h.find("if (S.haveForm && swc::formDone(S.formBar.t, 180, swcClockLocal())) {") != std::string::npos && h.find("swc::alignClosedNow(S.E.B, &f, S.spb, S.E.mkt, S.tick, S.tcD, S.tcH)") != std::string::npos
            && h.find("aln::sess(te) == aln::sess(f.t)) eD = x;") != std::string::npos && h.find("swc::hrKey(te) == swc::hrKey(f.t)) eH = x;") != std::string::npos && h.find("S.tcH1 = swc::hrClosedNow(S.E.B, &f, S.spb, S.E.mkt, S.tick)") != std::string::npos, "the Trend row: the finished candles (the daily / hourly chart's post first; 2.12.9 the hourly arrow)");
        chk(h.find("p->setVersion(\"2.13.3\")") != std::string::npos, "setVersion 2.12.0"); }
    chk(std::string(swc::VERSION) == "2.13.3", "version 2.0.8");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
