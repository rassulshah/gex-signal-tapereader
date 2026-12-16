// t_cbxal1997.cpp - Price Wave (3-minute chart) 1.99.7 / CobBoxLogic 1.12.0: the market line LRA_CBX_ES carries the Align read - the daily / 3-hour
// MA colour at the last closed candle: the daily / 3-hour chart's own post when fresh (10 minutes), else walked on this chart's own candles (ES
// research 3-minute bars Nov 24 - Dec 11); the RS box draws the Align row (Rassul 2026-12-15 17:10-17:30 CT).
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <chrono>
#include <fstream>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static void load(mock::Host& h, const char* f) { std::ifstream in(f); long long t; double o, hi, l, c, v;
    while (in >> t >> o >> hi >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)hi; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; h.bars.push_back(b); } }
int main() {
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "cbxal_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    const std::string kD = bb::key("LRA_PWR_", "ES", 86400, std::string()), k3 = bb::key("LRA_PWR_", "ES", 10800, std::string());
    bb::bbSet(kD, std::string()); bb::bbSet(k3, std::string());
    mock::Host es; es.symbol = "ESZ6"; es.root = "ES"; es.chart = "es3m"; es.seconds = 180; es.tick = 0.25f; es.barW = 2; es.priceBase = 7100.0f; mock::current = &es;
    load(es, "es3m_align_1211.txt"); chk(es.bars.size() > 5000, "ES 3-minute bars: " + std::to_string(es.bars.size()));
    es.visFrom = (int)es.bars.size() - 300; es.visTo = (int)es.bars.size() - 1; swcTestClock = (long long)es.bars.back().time + 60;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false);
    auto line = [&](cbx::Line& L) { std::string v; return bb::bbGet("LRA_CBX_ES", v) && cbx::decode("ES", v, cbxSteadyMs(), L); };
    swc::AlignCache C; const swc::AlignOut own = swc::alignOf(S->E.B, &S->formBar, 180, "ES", 0.25, C);
    // (2.0.5) the Trend row shows the colours in force now: a period's own colour, then its override (a 3-minute close through the candle before it)
    auto effD = [&](int base) { return aln::ovAt(S->tl.OD, S->tl.curS, S->formBar.t, base); }; auto effH = [&](int base) { return aln::ovAt(S->tl.OH, S->tl.curK, S->formBar.t, base); };
    {   cbx::Line L; chk(line(L) && L.al.m3 == swc::lastMaState(swc::liveView(S->E, nullptr)), "the 3m arrow = this chart's 3-MA colour at its last closed candle (" + std::to_string(L.al.m3) + ")");
        chk(line(L) && L.al.ok && L.al.d == effD(own.d) && L.al.h3 == effH(own.h3) && own.nD >= 8 && own.n3 >= 60,
            "no daily / 3-hour chart: walked on this chart's candles (D " + std::to_string(L.al.d) + ", 3H " + std::to_string(L.al.h3) + "; " + std::to_string(own.nD) + " days, " + std::to_string(own.n3) + " 3-hour candles)"); }
    {   // the daily chart posts red, the 3-hour green: the line carries theirs
        bb::bbSet(kD, std::to_string(swcSteady()) + "|-1|425"); bb::bbSet(k3, std::to_string(swcSteady()) + "|1|86"); S->cbxMs = -100000; S->alMs = -100000; x->calc(0);
        cbx::Line L; chk(line(L) && L.al.d == effD(-1) && L.al.h3 == effH(1), "the daily / 3-hour charts' posts win (red / green; then their override)");
        bb::bbSet(kD, std::to_string(swcSteady()) + "|0|425"); S->cbxMs = -100000; S->alMs = -100000; x->calc(0); chk(line(L) && L.al.d == effD(0) && L.al.h3 == effH(1), "a grey post is used (the daily chart is grey; then its override)");
        // stale (11 minutes): back to this chart's own walk
        bb::bbSet(kD, std::to_string(swcSteady() - 660000) + "|-1|425"); bb::bbSet(k3, "garbled"); S->cbxMs = -100000; S->alMs = -100000; x->calc(0);
        chk(line(L) && L.al.d == effD(own.d) && L.al.h3 == effH(own.h3), "a post older than 10 minutes / garbled: this chart's own walk"); }
    {   // the forming candle moves: no change (17:30 "it is based on the last close")
        bb::bbSet(kD, std::string()); bb::bbSet(k3, std::string()); cbx::Line L0; S->cbxMs = -100000; S->alMs = -100000; x->calc(0); line(L0);
        mock::Bar& f = es.bars.back(); const float c0 = f.close; f.close = c0 + 300; f.high = std::max(f.high, f.close); S->cbxMs = -100000; S->alMs = -100000; x->calc(0); cbx::Line L1; line(L1);
        f.close = c0 - 300; f.low = std::min(f.low, f.close); S->cbxMs = -100000; S->alMs = -100000; x->calc(0); cbx::Line L2; line(L2);
        chk(L1.al.d == L0.al.d && L1.al.h3 == L0.al.h3 && L2.al.d == L0.al.d && L2.al.h3 == L0.al.h3 && L1.al.m3 == L0.al.m3 && L2.al.m3 == L0.al.m3, "the last price +300 / -300: the same colours (D, 3H, 3m)"); f.close = c0; }
    {   // the RS box: the Align header and this market's chip
        bb::bbSet(kD, std::to_string(swcSteady()) + "|1|425"); bb::bbSet(k3, std::to_string(swcSteady()) + "|1|86"); S->cbxMs = -100000; S->alMs = -100000; x->calc(0);
        es.draws.clear(); x->draw(); bool hdr = false; int green = 0; for (const auto& d : es.draws) { if (d.type == "text" && d.text == "Trend") hdr = true; if (d.type == "box" && (d.color & 0xFFFFFF) == cbx::UP3[2]) ++green; }
        chk(hdr, "the RS box draws the Align row"); { const int eD = effD(1), eH = effH(1), want = eD > 0 && eH > 0 ? 8 + 2 * 9 : 0;   // bright green only in sync (1.14.0: not in sync = dimmed arrows)
          chk(green == want, "both posts green: the green D / 3H arrow heads (9 rows each; 1.15.0 no 3m) and the 2 px outline where both green after the overrides (" + std::to_string(green) + " of " + std::to_string(want) + " fills; D " + std::to_string(eD) + " 3H " + std::to_string(eH) + ")"); } }
    {   // timing: the publish (once a second) with the walk cached
        const auto a = std::chrono::steady_clock::now(); for (int k = 0; k < 30; ++k) { S->cbxMs = -100000; S->alMs = -100000; es.bars.back().close += 0.25f; x->calc(0); }
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count() / 30;
        std::printf("INFO calc with the Cob box publish: %.1f ms (ASan)\n", ms); chk(ms < 100, "a calc with the publish: " + std::to_string(ms) + " ms (ASan)"); }
    mock::current = &es; x->destroy(); delete x;
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
