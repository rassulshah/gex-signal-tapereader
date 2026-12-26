// t_lqc_rows.cpp -- lsLiquidityColumn 1.2.0 on the mock SDK: the ROWS (1.11.0: only rows still in play are drawn). An ES Rly 100 -> 112 with big bids in the pullback zone (103.50, 105.25),
// big offers past the high (114.50 = 1.21 ext with ONH inside, 117.25) and big bids at PDH (94.25); price dips into the 105-106 box (a fill of
// 10 lots) and stays there (DURING: white outline, "10F 0P � 60 left" with a new 30-lot bid), then closes back above it (AFTER: "A 4.0x",
// "10F 0P � 30 new"); the target rows ("ONH 4.6x", "1.21 � 40 � <time>"), the level row ("PDH" green), the Levels Read feed LRA_PFQ_ (no
// strip slot LRA_LVW_), the LPoc history LRA_LPC_ (103.50 at every closed candle since the high), the event file (TR / LP lines, not written
// twice after a restart), the status lines.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -Wno-unknown-pragmas
//     -Wno-delete-non-virtual-dtor -Imock -I.. t_lqc_rows.cpp ; run from tests_liqprofile (about 15 s: the 2 s / 5 s throttles are waited out)
#include <filesystem>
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
static bool hasText(const mock::Host& H, const std::string& t) { for (const mock::Draw& d : H.draws) if (d.type == "text" && d.text == t) return true; return false; }
static const lqn::Row* row(const LQState* S, int kind, double lo) { if (!S) return nullptr; for (const lqn::Row& r : S->rows) if (r.kind == kind && std::fabs(r.lo - lo) < 1e-6) return &r; return nullptr; }
static void wait(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

int main() {
    const std::string root = "lqrows_tmp"; std::filesystem::remove_all(root); mkdir(root.c_str(), 0755);   // a clean start (a leftover event file failed the re-run)
    for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels", "/InvestorRT/rtx/lsFlexLevels/LiqProfile", "/InvestorRT/rtx/lsFlexLevels/LiquidityColumn" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host es; es.symbol = "ESZ26"; es.root = "ES"; es.chart = "es3"; es.seconds = 120; es.tick = 0.25f;
    const unsigned long now = (unsigned long)lqNowLocal(); const unsigned long t0 = (now / 180) * 180 - 180 * 55;   // bar 53 = the newest (forming) candle, ending 3 min before the last 3-min mark
    for (int i = 0; i < 54; ++i) { mock::Bar b; b.time = t0 + (unsigned long)(i + 1) * 180; b.open = 107; b.high = 108; b.low = 106.5; b.close = 107; es.bars.push_back(b); }
    es.bars[40].low = 100; es.bars[50].high = 112;
    es.bars[52].low = 105.1f; es.bars[52].close = 105.5f; es.bars[53].low = 105.3f; es.bars[53].high = 105.9f; es.bars[53].close = 105.6f;   // in the 105-106 box
    const unsigned long t2 = es.bars[50].time;
    for (const char* p : { "LRA_LCW_", "LRA_LCR_", "LRA_LVW_", "LRA_PFP_", "LRA_PFQ_", "LRA_LPC_", "LRA_PBA_", "LRA_PFL_" }) bb::bbSet(K(p, es), std::string());
    bb::bbSet(K("LRA_PBA_", es), std::to_string(lqMs()) + "|1,100,112," + std::to_string(t2) + ",x");
    { std::vector<pfb::Level> L(3); L[0].name = "PDH"; L[0].px = 95.0; L[1].name = "ONH"; L[1].px = 114.4; L[2].name = "PDL"; L[2].px = 101.5;
      bb::bbSet(K("LRA_PFL_", es), pfb::encLevels(lqMs(), L)); }   // the Limit Profile's key-level badges
    mock::feed.ev.clear(); mock::feed.at = 0;
    mock::feed.push(0, 1, 103.5f, 30, t2 + 60, 1); mock::feed.push(0, 1, 105.25f, 40, t2 + 60, 2);   // pullback bids (ES big = 25; 40 lots at 105.25 so 30 still count after the fill)
    mock::feed.push(0, 0, 114.5f, 40, t2 + 60, 3); mock::feed.push(0, 0, 117.25f, 30, t2 + 60, 4);   // offers past the high
    mock::feed.push(0, 1, 94.25f, 120, t2 + 60, 5);                                                    // bids at PDH 95
    mock::feed.push(3, 1, 105.25f, 10, es.bars[52].time - 60, 2);                                      // 10 lots filled in the dip (30 still rest)
    mock::feed.push(0, 1, 105.5f, 30, es.bars[52].time + 30, 6);                                       // a new 30-lot bid in the box after the touch
    for (unsigned long t = t2 + 90, id = 100; t < now; t += 30, ++id) { mock::feed.push(0, 0, 110.0f, 1, t, (int)id); mock::feed.push(2, 0, 110.0f, 1, t, (int)id); }   // the feed alive
    std::stable_sort(mock::feed.ev.begin(), mock::feed.ev.end(), [](const DEPTH_ORDER& a, const DEPTH_ORDER& b) { return a.timestamp < b.timestamp; });   // the exchange's order (a jump back = a dark gap)
    mock::current = &es; cppExtension* x = CreateExtension(); x->setup(); x->init();
    bb::Rect R; R.l = 1400; R.r = 1610; R.t = es.paneTop; R.b = es.paneBottom; bb::bbSet(K("LRA_LCR_", es), bb::encBanner(1, R));   // a 210 px slot
    cyc(x, es);
    LQState* S = static_cast<LQState*>(es.data);
    CHECK(S && S->colOk && S->view.shown[3] && S->view.shown[5] && S->view.lpoc == 105.5);   // (1.15.0) 30 lots each at 103.50, 105.25 and 105.50: the one nearest the 50% (106)
    // ---- DURING: price in the 105-106 box (touched at 4.0x, no close beyond it yet)
    const lqn::Row* p5 = row(S, lqn::PB, 105);
    CHECK(p5 && p5->during && !p5->st && p5->ratio >= 1.5 && p5->filled == 10 && p5->pulled == 0 && p5->rest.lots == 60);
    const double r5 = p5 ? p5->ratio : 0;   // the ratio when price got there (frozen from then on)
    CHECK(p5 && lqn::inside(*p5) == "10F 0P \xB7 60 left" && hasText(es, "10F 0P \xB7 60 left") && hasText(es, lqp::ratioText(r5)));
    {   bool white = false; for (const mock::Draw& d : es.draws) if (d.type == "box" && d.pen == LC_HEAD && d.penW == 2) white = true; CHECK(white); }
    const lqn::Row* p3 = row(S, lqn::PB, 103);
    CHECK(p3 && !p3->during && !p3->st && p3->rest.lots == 30 && lqn::inside(*p3) == "30 \xB7 " + lqc::hm12((long long)t2 + 60));
    // ---- TARGETS: the 114-115 box (1.21 ext, ONH inside) and 117-118
    const lqn::Row* g2 = row(S, lqn::TG, 114); const lqn::Row* g5 = row(S, lqn::TG, 117);
    CHECK(g2 && g2->side == 0 && g2->tag == "ONH" && g2->ratio == 4.6 && lqn::label(*g2) == "ONH 4.6x" && lqn::inside(*g2) == "1.21 \xB7 40 \xB7 " + lqc::hm12((long long)t2 + 60));
    CHECK(g5 && g5->ratio == 3.4 && hasText(es, "ONH 4.6x"));
    // ---- the LEVEL row: the bids at PDH, green
    const lqn::Row* l94 = row(S, lqn::LV, 94);
    CHECK(l94 && l94->side == 1 && l94->tag == "PDH" && l94->ratio >= 1.5 && l94->rest.lots == 120 && !l94->st && !l94->during);
    CHECK(l94 && hasText(es, lqn::label(*l94)));
    {   bool green = false; for (const mock::Draw& d : es.draws) if (d.type == "box" && d.color == C_TR_G) green = true; CHECK(green); }
    CHECK(S && S->rowsP == 2 && S->rowsT == 2 && S->rowsL == 1 && S->rowsDuring == 1);
    // ---- the Levels Read feed (no strip slot), the LPoc history for Price Wave
    { std::string v; CHECK(bb::bbGet(K("LRA_PFQ_", es), v) && !v.empty()); CHECK(!bb::bbGet(K("LRA_LVW_", es), v)); }
    {   std::string v; CHECK(bb::bbGet(K("LRA_LPC_", es), v));
        const std::vector<std::string> f = lqc::split(v, '|', 8);
        CHECK(f.size() == 6 && f[1] == "1" && f[2] == "100" && f[3] == "112" && f[4] == lqc::num(lqn::TLPOC_ATR_DEF));
        CHECK(f.size() == 6 && f[5].rfind(std::to_string(es.bars[51].time) + ":", 0) == 0 && f[5].size() > 6 && f[5].substr(f[5].size() - 7) == ":105.25");   // from candle 51 (its value depends on the clock: 105.25 or none), 103.50 by candle 52
        CHECK(S && S->lph.upto == (long long)es.bars[52].time); }   // the closed candles: not the newest (forming) one
    // ---- AFTER: the next close back above the box, a new 30-lot bid in it -> A, the frozen ratio, "new"
    es.bars[53].high = 107.5f; es.bars[53].close = 107;   // candle 53 closed back above the box, candle 54 forming
    { mock::Bar b = es.bars[53]; b.time += 180; b.low = 106.6f; b.high = 107.8f; b.close = 107.2f; es.bars.push_back(b); }
    wait(2100); cyc(x, es);
    p5 = row(S, lqn::PB, 105);
    CHECK(p5 && p5->st == 'A' && !p5->during && p5->ratio == r5 && p5->filled == 10 && p5->rest.fresh == 30 && p5->rest.lots == 60);
    CHECK(p5 && lqn::label(*p5) == "A " + lqp::ratioText(r5) && lqn::inside(*p5) == "10F 0P \xB7 30 new" && hasText(es, "A " + lqp::ratioText(r5)) && hasText(es, "10F 0P \xB7 30 new"));
    {   bool green = false; for (const mock::Draw& d : es.draws) if (d.type == "box" && d.color == C_TR_G && d.pat == PAT_HOLLOW) green = true; CHECK(green); }
    {   // (LiquidityColumn 1.11.0, Rassul 2026-12-18 08:17 / 08:24 CT "liquidity that is no longer in play is what is also creating noise") the
        // column draws a row only while big orders still rest in it: a B row ("B 3.3x" / "141F 40P \xB7 0 left"), a P row and a level row whose
        // bids were all pulled ("120 pulled ...") are hidden; the A row with 60 lots still resting stays
        mock::current = &es; es.draws.clear(); x->draw(); const int base = S->colGone;
        const std::vector<lqn::Row> keep = S->rows; const lqn::Row a = *row(S, lqn::PB, 105);
        lqn::Row b = a; b.lo = 108.0; b.hi = 109.0; b.st = 'B'; b.ratio = 3.3; b.filled = 141; b.pulled = 40; b.rest = lqn::Rest();
        lqn::Row q = a; q.lo = 109.0; q.hi = 110.0; q.st = 'P'; q.ratio = 2.2; q.filled = 7; q.pulled = 33; q.rest = lqn::Rest();
        lqn::Row g = a; g.kind = lqn::LV; g.tag = "AHI"; g.st = 0; g.during = false; g.lo = 110.0; g.hi = 111.0; g.ratio = 1.8; g.rest = lqn::Rest(); g.rest.leftAt = (long long)now - 600; g.rest.leftLots = 120; g.rest.leftP = 120;
        lqn::Row live = a; live.lo = 111.0; live.hi = 112.0; live.st = 0; live.during = false; live.ratio = 2.6; live.rest = lqn::Rest(); live.rest.lots = 44; live.rest.oldest = (long long)now - 900; live.tag = "LLO"; live.kind = lqn::LV;
        CHECK(!lqn::inPlay(b) && !lqn::inPlay(q) && !lqn::inPlay(g) && lqn::inPlay(live) && lqn::inPlay(a));
        S->rows.push_back(b); S->rows.push_back(q); S->rows.push_back(g); S->rows.push_back(live);
        mock::current = &es; es.draws.clear(); x->draw();
        CHECK(S->colGone == base + 3);
        CHECK(!hasText(es, "B 3.3x") && !hasText(es, lqn::inside(b)) && !hasText(es, lqn::label(q)) && !hasText(es, lqn::inside(g)) && !hasText(es, lqn::label(g)));
        CHECK(hasText(es, lqn::label(live)) && hasText(es, lcNoAmPm(lqn::inside(live))) && lcNoAmPm(lqn::inside(live)).find(" AM") == std::string::npos && lcNoAmPm(lqn::inside(live)).find(" PM") == std::string::npos && hasText(es, lqn::label(a)));
        S->rows = keep; mock::current = &es; es.draws.clear(); x->draw(); CHECK(S->colGone == base); }
    // ---- the event file: TR for the A, LP for the history; the status lines
    wait(5100); cyc(x, es);
    const std::string ev = root + "/InvestorRT/rtx/lsFlexLevels/LiquidityColumn/ES-ESZ26-120-" + lqYmd((long long)now) + "-events.csv";
    {   const std::string f = get(ev);
        CHECK(f.find("TR,P,1,105,106," + lqc::num(r5) + ",A,10,0," + std::to_string(es.bars[52].time) + "," + std::to_string(es.bars[53].time) + ",,1,100,112\n") != std::string::npos);
        CHECK(f.find(",105.25,1,100,112\n") != std::string::npos && f.find("LP," + std::to_string(es.bars[51].time) + ",") != std::string::npos);
        CHECK(S && S->evWriter && S->evLines >= 2); }
    S->statusMs = -100000; mock::current = &es; x->calc(0);
    {   const std::string st = get(root + "/InvestorRT/rtx/lsFlexLevels/LiquidityColumn.status-ES-ESZ26-120.txt");
        CHECK(st.find("COLUMN_ROWS,pullback 2,target 2,level 1,being tested 0") != std::string::npos);
        CHECK(st.find("COLUMN_LPOC_HISTORY,") != std::string::npos && st.find(" 105.50,TLpoc allowance 0.14999999999999999 ATR (no params file (default))") != std::string::npos && st.find("COLUMN_EVENTS,") != std::string::npos && st.find("(writer)") != std::string::npos); }
    // ---- a restart: the same events are not written again
    auto trs = [](const std::string& f) { size_t n = 0, p = 0; while ((p = f.find("TR,", p)) != std::string::npos) { ++n; p += 3; } return n; };
    const size_t before = trs(get(ev));
    mock::current = &es; x->destroy(); CHECK(es.data == nullptr);
    bb::bbSet(K("LRA_LCR_", es), bb::encBanner(1, R));   // the feed goes on from where it was (no replay, as in IRT)
    {   const unsigned long tn = (unsigned long)lqNowLocal();   // the new subscription's snapshot: the orders still resting, re-announced
        mock::feed.push(0, 1, 103.5f, 30, tn, 1); mock::feed.push(0, 1, 105.25f, 30, tn, 2); mock::feed.push(0, 0, 114.5f, 40, tn, 3); mock::feed.push(0, 0, 117.25f, 30, tn, 4);
        mock::feed.push(0, 1, 94.25f, 120, tn, 5); mock::feed.push(0, 1, 105.5f, 30, tn, 6); }
    cyc(x, es); wait(2100); cyc(x, es); wait(5100); cyc(x, es);
    S = static_cast<LQState*>(es.data);
    CHECK(S && row(S, lqn::PB, 105) && row(S, lqn::PB, 105)->st == 'A');
    CHECK(before == 1 && trs(get(ev)) == before);   // the A is not written again
    CHECK(S && row(S, lqn::PB, 105) && row(S, lqn::PB, 105)->rest.lots == 60);   // the re-announced orders count again (same arrival times)
    // removal: the column's entries go (the slot request, the Levels Read feeds, the LPoc history)
    mock::current = &es; x->destroy();
    { std::string v; for (const char* p : { "LRA_LCW_", "LRA_PFP_", "LRA_PFQ_", "LRA_LPC_" }) CHECK(!bb::bbGet(K(p, es), v)); }
    delete static_cast<LiqProfile*>(x);
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
