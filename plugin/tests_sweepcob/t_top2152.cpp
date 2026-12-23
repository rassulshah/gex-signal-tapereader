// t_top2152.cpp - Price Wave 2.15.2 (host, mock SDK): the RS box sits right next to the Options Profile's column and posts the calendar's room right of it
// (Rassul 2026-12-23 08:36 CT "align the rs box to be right next to the options profile giving the calendar more space on the right").
//   g++ -std=c++17 -w -DLSPERF_FAKE -DHB_FAKE -I../tests_liqprofile/mock -I.. t_top2152.cpp -o x && ./x   (from tests_sweepcob)
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <fstream>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static void load(mock::Host& h, const char* f) { std::ifstream in(f); long long t; double o, hi, l, c, v;
    while (in >> t >> o >> hi >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)hi; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; h.bars.push_back(b); } }
int main() {
    setenv("TZ", "UTC", 1); tzset(); const std::string root = "gate_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755); setenv("USERPROFILE", root.c_str(), 1);
    mock::Host es; es.symbol = "ESZ6"; es.root = "ES"; es.chart = "es3m"; es.seconds = 180; es.tick = 0.25f; es.barW = 6; es.priceBase = 6780.0f; mock::current = &es; es.paneLeft = 0; es.paneTop = 0; es.paneRight = 1262; es.paneBottom = 420; es.scaleLeft = 1215;
    load(es, "es3m_align_1211.txt"); es.visFrom = (int)es.bars.size() - 150; es.visTo = (int)es.bars.size() - 1; swcTestClock = (long long)es.bars.back().time + 60;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false); S->cbxMs = -100000; x->cobBoxPublish(*S);
    std::string cv; chk(bb::bbGet("LRA_CBX_ES", cv), "the ES line"); cbx::Line L; cbx::decode("ES", cv, cbxSteadyMs(), L); L.hasRs = true; const char* const M[] = { "ES", "NQ", "CL", "GC", "HG", "NG", "EU" };
    const std::string kO = bb::key("LRA_OPC_", "ESZ6", 180, "es3m"), kR = bb::key("LRA_RSB_", "ESZ6", 180, "es3m"), kF = bb::key("LRA_ECF_", "ESZ6", 180, "es3m"), kC = bb::key("LRA_ECR_", "ESZ6", 180, "es3m");
    std::time_t now = std::time(nullptr); struct tm lt; localtime_r(&now, &lt); const long long clk = (long long)timegm(&lt);
    auto lines = [&]() { const long long ms = cbxSteadyMs(); for (int i = 0; i < 7; ++i) { cbx::Line q = L; q.mkt = M[i]; q.rs = 0.1 * (i - 3); q.now = clk; q.sess = clk; bb::bbSet(std::string("LRA_CBX_") + M[i], cbx::encode(ms, q)); } };
    auto rect = [&](const std::string& k, bb::Rect& r) { std::string v; r = bb::Rect(); return bb::bbGet(k, v) && !v.empty() && bb::decBanner(v, -1, r); };
    auto post = [&](const std::string& k, int l, int t, int r, int b, long long age) { bb::Rect q; q.l = l; q.t = t; q.r = r; q.b = b; bb::bbSet(k, bb::encBanner(cbxSteadyMs() - age, q)); };
    cppExtension::RCT pane; pane.getPaneRect(false); bb::Rect a, f; const int lastX = 790; auto draw = [&]() { lines(); es.draws.clear(); x->cobBoxDraw(*S, pane, lastX); };
    bb::bbSet(kO, std::string()); bb::bbSet(kC, std::string()); draw(); chk(rect(kR, a) && a.l == 0 && a.t == 0, "no Options Profile: the pane's corner (" + std::to_string(a.l) + ".." + std::to_string(a.r) + ")");
    chk(rect(kF, f) && f.l == a.r + 1 && f.t == a.t && f.b == a.b && f.r > lastX && f.r <= es.scaleLeft, "the calendar's room: right of the box to the price area's edge (" + std::to_string(f.l) + ".." + std::to_string(f.r) + ")");
    const int w0 = a.r - a.l; post(kO, 0, 0, 194, 400, 0); post(kC, 0, 0, 228, 72, 0); draw(); chk(rect(kR, a) && a.l == 195 && a.t == 0, "right next to the Options Profile (" + std::to_string(a.l) + "), an old calendar box in the corner no longer pushes it");
    chk(rect(kF, f) && f.l == a.r + 1, "the room follows it"); chk(a.r - a.l <= w0 || a.b > 0, "same box");
    post(kO, 0, 0, 194, 400, 10LL * 60000); draw(); chk(rect(kR, a) && a.l == 195, "after a quiet 10 minutes it stays where it was");
    post(kO, 700, 0, 890, 400, 0); draw(); chk(rect(kR, a) && a.l == 0, "a column that is not at the left edge does not count");
    post(kO, 0, 0, 720, 400, 0); draw(); chk(!rect(kR, a) && !rect(kF, a), "no room right of the column: no box, never one on the column"); bb::bbSet(kO, std::string());
    int over = 0; post(kO, 0, 0, 194, 400, 0); draw(); for (const auto& d : es.draws) if (d.type == "text" && d.x < 195) ++over; chk(over == 0, "nothing of the RS box on the Options column");
    x->destroy(); delete x; chk(!rect(kR, a) && !rect(kF, f), "removed: its entries leave the banner board");
    std::printf("t_top2152: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
