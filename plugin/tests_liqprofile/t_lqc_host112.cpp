// t_lqc_host.cpp -- lsLiquidityColumn 1.1.0 (1.4.0: peak lots, the normal box; 1.3.0: + the TgPoc - header, line, LRA_TGC_, status) ON ITS OWN (LiquidityColumn.cpp = LiqProfile.cpp + LQP_COLUMN) on the mock SDK, fed big resting
// bids through the mock order feed: its own feed and profile, the column in the Limit Profile's slot (boxes, ratios, LPoc line from the Rly
// high candle), nothing on the candles and no level strip, the slot request LRA_LCW_ (not the strip's LRA_LVW_), the Levels Read record
// LRA_PFP_, the day-file writer lock shared with lsLiqProfile (a foreign fresh lock = not the writer, and never taken over mid-session; a chart
// that STARTS after the foreign writer stopped takes it), the saved orders written, removal (its entries and lock cleared), the version literal.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -Wno-unknown-pragmas
//     -Wno-delete-non-virtual-dtor -Imock -I.. t_lqc_host.cpp ; run from tests_liqprofile (about 6 s: the 5 s flush throttle is waited out)
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../LiquidityColumn.cpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <thread>
#include <sys/stat.h>
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static std::string K(const char* p, const mock::Host& H) { return bb::key(p, H.symbol, H.seconds, H.chart); }
static void cyc(cppExtension* x, mock::Host& H) { mock::current = &H; H.draws.clear(); x->calc(0); x->draw(); }
static std::string get(const std::string& p) { std::ifstream f(p.c_str(), std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static int count(const mock::Host& H, const char* type, COLOR c) { int k = 0; for (const mock::Draw& d : H.draws) if (d.type == type && d.color == c) ++k; return k; }
static bool hasText(const mock::Host& H, const std::string& t) { for (const mock::Draw& d : H.draws) if (d.type == "text" && d.text == t) return true; return false; }

int main() {
    const std::string root = "lqcol_tmp"; mkdir(root.c_str(), 0755);
    for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels", "/InvestorRT/rtx/lsFlexLevels/LiqProfile" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host es; es.symbol = "ESZ26"; es.root = "ES"; es.chart = "es3"; es.seconds = 180; es.tick = 0.25f;
    const unsigned long now = (unsigned long)lqNowLocal(); const unsigned long t0 = (now / 180) * 180 - 180 * 55;   // bar 50 ends ~15 min ago
    for (int i = 0; i < 60; ++i) { mock::Bar b; b.time = t0 + (unsigned long)(i + 1) * 180; b.open = 107; b.high = 108; b.low = 106; b.close = 107; es.bars.push_back(b); }
    es.bars[40].low = 100; es.bars[50].high = 112;   // the Rly: 100 (bar 40) -> 112 (bar 50); the pullback above 106 (no box 0..5 reached)
    const unsigned long t2 = es.bars[50].time;
    for (const char* p : { "LRA_LCW_", "LRA_LCR_", "LRA_LVW_", "LRA_PFP_", "LRA_PFQ_", "LRA_LCD_", "LRA_PBA_" }) bb::bbSet(K(p, es), std::string());
    bb::bbSet(K("LRA_PBA_", es), std::to_string(lqMs()) + "|1,100,112," + std::to_string(t2) + ",x");   // Price Wave's latest Rly
    // big bids (ES big = 25) after the Rly high: 30 lots at 100.25 (box 0) and 40 at 103.50 (box 3), small 5-lot bids ignored, offers ignored
    mock::feed.ev.clear(); mock::feed.at = 0;
    mock::feed.push(0, 1, 100.25f, 30, t2 + 60, 1); mock::feed.push(0, 1, 103.5f, 40, t2 + 60, 2); mock::feed.push(0, 1, 101.0f, 5, t2 + 60, 3);
    mock::feed.push(0, 0, 101.5f, 80, t2 + 60, 4);
    mock::feed.push(0, 0, 114.0f, 50, t2 + 60, 5); mock::feed.push(0, 0, 113.25f, 30, t2 + 60, 6);   // (1.3.0) big OFFERS in the target boxes (bs 1.0): 50 at 114.00 (box 2), 30 at 113.25 (box 1)
    for (unsigned long t = t2 + 90, id = 100; t < now; t += 30, ++id) { mock::feed.push(0, 0, 110.0f, 1, t, (int)id); mock::feed.push(2, 0, 110.0f, 1, t, (int)id); }   // small offers every 30 s: the feed is alive (no dark gap)
    const long long nEv = (long long)mock::feed.ev.size();
    // a foreign writer lock on today's file (another chart's Liq Profile): this column must not append
    const std::string day = root + "/InvestorRT/rtx/lsFlexLevels/LiqProfile/ES-ESZ26-180-" + lqYmd((long long)now) + ".csv";
    bb::bbSet(lqLockKey(day), "LiqProfile:0x1|" + std::to_string(lqMs()));
    mock::current = &es; cppExtension* x = CreateExtension(); x->setup(); x->init();
    bb::Rect R; R.l = 1500; R.r = 1612; R.t = es.paneTop; R.b = es.paneBottom; bb::bbSet(K("LRA_LCR_", es), bb::encBanner(1, R));   // the Limit Profile's slot
    cyc(x, es);
    LQState* S = static_cast<LQState*>(es.data);
    CHECK(S && S->keyed && S->dbo != nullptr && S->dboEvents == nEv && S->gaps == 0);
    CHECK(S && !S->writer);   // the foreign lock is fresh
    { std::string v; CHECK(bb::bbGet(K("LRA_LCW_", es), v) && v.substr(v.find('|')) == "|112"); CHECK(!bb::bbGet(K("LRA_LVW_", es), v)); CHECK(!bb::bbGet(K("LRA_LCD_", es), v)); }
    { std::string v; CHECK(bb::bbGet(K("LRA_PFP_", es), v) && !v.empty()); }   // the Levels Read still gets the wave
    // the profile: boxes 0 and 3 shown, the LPoc = 100.25 (the first highlighted box from the origin, its busiest price)
    CHECK(S && S->colOk && S->col.dir == 1 && S->view.shown[0] && S->view.shown[3] && S->view.nShown == 2 && S->view.lpoc == 103.5 && S->view.lbox == 3 && !std::isfinite(S->view.lpoc0));
    // what is drawn: the column in the slot, two violet bars, the ratios, the header, the LPoc line from bar 50 to the slot; nothing on the candles
    CHECK(hasText(es, "< Liquidity") && hasText(es, "Up " + lqc::hm12((long long)t2)) && hasText(es, "LPoc 103.50") && !hasText(es, "TgPoc 114.00"));   // (1.17.0) no TgPoc in the 3-minute header   // (1.3.0) the TgPoc under the LPoc (one line does not fit this 130 px slot)
    CHECK(S && S->tgNow.px == 114.0 && S->tgNow.box == 2 && S->tgNow.alt == 113.25 && S->tgNow.altBox == 1 && count(es, "line", LC_LPOC) == 0);   // (1.3.0) the highest-ratio target box's busiest price; alt = the first shown box
    CHECK(S && hasText(es, lqp::ratioText(S->view.ratio[0])) && hasText(es, lqp::ratioText(S->view.ratio[3])));
    CHECK(count(es, "box", LC_VIOLET) == 4);   // (1.3.0 test) 2 pullback + 2 target boxes
    {   bool inside = true, line = false;
        for (size_t i = 0; i < es.draws.size(); ++i) { const mock::Draw& d = es.draws[i];
            if (d.type == "box" && (d.x < 1500 || d.r > 1612)) inside = false;
            if (d.type == "text") { const int tx = d.width == 1 ? (d.x + d.r) / 2 : d.x; if (tx < 1500 || tx > 1612) inside = false; }
            if (d.type == "line" && d.pen == LC_LPOC) line = i > 0 && es.draws[i - 1].x == 50 + 50 * es.barW && d.x == 1499; }
        CHECK(inside && !line); }   // (1.17.0) no line of its own any more
    {   int nl = 0; for (size_t i = 1; i < es.draws.size(); ++i) { const mock::Draw& d = es.draws[i]; if (d.type == "line" && d.pen == LC_LPOC && es.draws[i - 1].x == 50 + 50 * es.barW && d.x == 1499) ++nl; }
        CHECK(nl == 0); }   // (1.17.0) Price Wave draws the LPoc lines and the targets T1 / T2 (1.15.0: the TgPoc line only)
    {   std::string v; CHECK(bb::bbGet(K("LRA_TGC_", es), v) && v.find("|1|100|112|") != std::string::npos && v.find(":114") != std::string::npos);   // (1.3.0) the TgPoc history for Price Wave
        swc::LpFeed F; std::string why; CHECK(swc::decLp(v, -1, 0, F, why) && F.dir == 1 && F.org == 100 && F.ext == 112 && !F.h.empty() && F.h.back().second == 114.0); }
    // the status file (written by calc every 30 s: forced now)
    S->statusMs = -100000; mock::current = &es; x->calc(0);
    {   const std::string st = get(root + "/InvestorRT/rtx/lsFlexLevels/LiquidityColumn.status-ES-ESZ26-180.txt");
        CHECK(st.find("LiquidityColumn 1.17.0 (engine LiqProfile 1.15.0)") == 0 && st.find("COLUMN,Limit Profile slot 1500-1612") != std::string::npos);
        CHECK(st.find("box size = peak lots,normal box none yet (zone average)") != std::string::npos && st.find("s at a price,in a box (peak lots) after 30 s,") != std::string::npos);   // (1.4.0)
        CHECK(st.find(",peak lots 30 0 0 40 0 0 0 0,divisor 8.75 (zone average)") != std::string::npos);   // (1.4.0) 30 + 40 of 8 boxes
        CHECK(st.find("COLUMN_LPOC,103.50 box 3 (the most big orders resting 50% to the origin:") != std::string::npos && st.find("(another chart writes it)") != std::string::npos);
        CHECK(st.find("\nCOLUMN_TGPOC,114.00 box 2,alt (first shown box) 113.25 box 1,line drawn by Price Wave (every wave's T1 / T2),history ") != std::string::npos); }   // (1.3.0)
    // the foreign writer stopped (its lock 21 s old): a running reader does NOT take over (its file lines would double or lose the writer's open
    // orders - review); the column started afresh (IRT restart / re-added) takes it and writes
    bb::bbSet(lqLockKey(day), "LiqProfile:0x1|" + std::to_string(lqMs() - 21000));
    std::this_thread::sleep_for(std::chrono::milliseconds(5100));
    cyc(x, es); CHECK(S && !S->writer);
    mock::current = &es; x->destroy(); CHECK(es.data == nullptr);
    bb::bbSet(K("LRA_LCR_", es), bb::encBanner(1, R));
    mock::feed.push(2, 1, 101.0f, 5, now, 3); mock::feed.push(2, 1, 100.25f, 30, now, 1); cyc(x, es);   // a new state: identify, the stale lock taken
    S = static_cast<LQState*>(es.data);
    CHECK(S && S->writer);
    { std::string v; CHECK(bb::bbGet(lqLockKey(day), v) && v.rfind("LiquidityColumn:", 0) == 0); }
    {   const std::string f = get(day); CHECK(f.find(std::string("V|") + LQP_VERSION + "|") != std::string::npos); }   // (1.12.0) the version that wrote it (was a fixed "1.10.0", stale since 1.11.0)
    // (1.4.0) the nightly's normal box: LRA-LiqColumn-ES.csv NORM_PB -> the divisor and the status; a bad value is left out, the file still loads
    {   std::ofstream pf((root + "/InvestorRT/rtx/lsFlexLevels/LRA-LiqColumn-ES.csv").c_str()); pf << "VERSION|1\nMARKET|ES\nTLPOC_ATR|0.20\nNORM_PB|50\nNORM_PB_ASIA|50\nNORM_PB_LON|50\nNORM_TG|x\n"; }   // every session: the test runs at any hour
    S = static_cast<LQState*>(es.data); S->colParamMs = -100000; S->colParamStamp = -2; cyc(x, es);
    CHECK(S->tolAtr == 0.20 && S->trk.normPb == 50 && S->trk.normPbAsia == 50 && S->trk.normTg == 0 && S->normN == 3);
    S->statusMs = -100000; S->profMs = -100000; cyc(x, es);
    {   // (review H2) a re-key (another contract) rebuilds the Tracker: the column file is read again, the normals kept
        S->sym = "ESH27"; es.symbol = "ESH27"; S->profMs = -100000; cyc(x, es); S = static_cast<LQState*>(es.data);
        CHECK(S && S->trk.normPb == 50 && S->trk.normPbAsia == 50 && S->tolAtr == 0.20);
        es.symbol = "ESZ26"; cyc(x, es); S = static_cast<LQState*>(es.data); CHECK(S && S->trk.normPb == 50); }
    {   const std::string st = get(root + "/InvestorRT/rtx/lsFlexLevels/LiquidityColumn.status-ES-ESZ26-180.txt");
        CHECK(st.find(",divisor 50 (normal 50)") != std::string::npos && st.find("normal box 50 lots (nightly),normals in file 3") != std::string::npos); }   // (the restarted column has no pieces of its own here)
    remove((root + "/InvestorRT/rtx/lsFlexLevels/LRA-LiqColumn-ES.csv").c_str()); S->colParamMs = -100000; cyc(x, es); CHECK(S->trk.normPb == 0 && S->tolAtr == lqn::TLPOC_ATR_DEF);
    // no slot (no Limit Profile): nothing drawn at all
    bb::bbSet(K("LRA_LCR_", es), std::string()); cyc(x, es); CHECK(es.draws.empty());
    // removal: the slot request, the wave record and the writer lock go
    mock::current = &es; x->destroy();
    { std::string v; CHECK(!bb::bbGet(K("LRA_LCW_", es), v)); CHECK(!bb::bbGet(K("LRA_PFP_", es), v)); CHECK(!bb::bbGet(lqLockKey(day), v)); CHECK(es.data == nullptr); }
    delete static_cast<LiqProfile*>(x);
    // the version: LiquidityColumn.cpp's build literal (gex-build reads line 2) = LQC_HOST_VERSION (what IRT shows)
    {   const std::string src = get("../LiquidityColumn.cpp"); const std::string want = std::string("p->setVersion(\"") + LQC_HOST_VERSION + "\")";
        CHECK(src.find(want) != std::string::npos && src.find(want) < src.find("#define LQP_COLUMN")); }
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
