// t_lqlayers.cpp -- lsLiquidityColumn 1.6.1 / LiqColumnNodes 1.3.0 (1.6.1: 14:21 "Yes" - regular rows green bids / red offers) (Rassul 2026-12-15 08:19 CT "i want to see other liquidity levels , perhaps
// in a lighter shade", "build out the htf liquidity on the ltf which should be blue", 08:59 "Yes build"; liquidity-layers-mockup v1.0): the
// REGULAR rows (every other big-order cluster: the level strip's box, biggest first, not over another row, rested, in reach) and the 3-HOUR rows
// (LRA_HTR_: h3Of / encH3 / decH3 strict, labels, arrows); on the mock SDK the 3-minute column draws them: the 3-hour rows in blue behind its own
// rows (lots inside, "3H LPoc 2.0x" left), an arrow row for a 3-hour row off the pane, the regular rows faint with "lots \xB7 since"; a stale or
// another contract's post = nothing; the status line.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -Wno-unknown-pragmas
//     -Wno-delete-non-virtual-dtor -Imock -I.. t_lqlayers.cpp ; run from tests_liqprofile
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
static int boxes(const mock::Host& H, COLOR c) { int n = 0; for (const mock::Draw& d : H.draws) if (d.type == "box" && d.color == c) ++n; return n; }
static void wait(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
static lqp::Open op(int side, double px, long long size, long long since) { lqp::Open o; o.side = side; o.px = px; o.size = size; o.since = since; o.t0 = since; return o; }

int main() {
    // ---- the REGULAR rows (logic) ----------------------------------------------------------------------------------------------------------
    {   lqp::Tracker T; T.minRest = 30; const long long now = 100000;
        T.live[1] = op(1, 98.25, 50, now - 600); T.live[2] = op(1, 98.75, 30, now - 300);   // one box 98-99: 80 lots, since the older
        T.live[3] = op(0, 120.5, 40, now - 200);                                             // offers 120-121
        T.live[4] = op(1, 97.5, 60, now - 10);                                               // too fresh (10 s < 30 s): not yet
        { lqp::Open o = op(1, 96.25, 90, now - 900); o.remnant = true; T.live[5] = o; }      // a remainder under big: followed only, not counted
        T.live[6] = op(1, 103.5, 70, now - 900);                                             // inside a pullback row (103-104): that row counts it
        T.live[7] = op(1, 40.0, 500, now - 900);                                             // 67 boxes away: out of reach (span 60)
        std::vector<lqn::Row> taken(1); taken[0].kind = lqn::PB; taken[0].lo = 103; taken[0].hi = 104;
        const std::vector<lqn::Row> R = lqn::regularRows(T, 1.0, 107.0, now, 60, taken);
        CHECK(R.size() == 2);
        CHECK(R.size() == 2 && R[0].kind == lqn::RG && R[0].side == 1 && R[0].lo == 98 && R[0].hi == 99 && R[0].rest.lots == 80 && R[0].rest.oldest == now - 600);
        CHECK(R.size() == 2 && R[1].side == 0 && R[1].lo == 120 && R[1].rest.lots == 40);
        CHECK(R.size() == 2 && lqn::inside(R[0]) == "80 \xB7 " + lqc::hm12(now - 600));   // "lots \xB7 since"
        CHECK(lqn::regularRows(T, 0, 107.0, now, 60, taken).empty() && lqn::regularRows(T, 1.0, NAN, now, 60, taken).empty());
        for (int i = 0; i < 60; ++i) T.live[100 + i] = op(1, 50.0 + i, 25 + i, now - 900);   // 60 clusters in reach: the biggest 40 kept
        const std::vector<lqn::Row> M = lqn::regularRows(T, 1.0, 80.0, now, 60, taken);
        CHECK(M.size() == lqn::RG_KEEP && M[0].rest.lots >= M[1].rest.lots && M.back().rest.lots >= 25); }
    // ---- the 3-HOUR rows (logic) -----------------------------------------------------------------------------------------------------------
    {   std::vector<lqn::Row> rows(4);
        rows[0].kind = lqn::PB; rows[0].side = 0; rows[0].lo = 3771.75; rows[0].hi = 3790; rows[0].ratio = 2.04; rows[0].rest.lots = 547;
        rows[1].kind = lqn::PB; rows[1].side = 0; rows[1].lo = 3735.27; rows[1].hi = 3753.5; rows[1].ratio = 1.7; rows[1].rest.lots = 451; rows[1].st = 'A';
        rows[2].kind = lqn::TG; rows[2].side = 1; rows[2].lo = 3625.82; rows[2].hi = 3644.06; rows[2].ratio = 2.9; rows[2].rest.lots = 40; rows[2].during = true;
        rows[3].kind = lqn::LV; rows[3].side = 1; rows[3].lo = 3600; rows[3].hi = 3601; rows[3].ratio = 3;   // a level row: not posted
        const std::vector<lqn::H3Row> R = lqn::h3Of(rows, 3775.1);
        CHECK(R.size() == 3 && R[0].lpoc && !R[1].lpoc && !R[2].lpoc && R[1].st == 'A' && R[2].during && R[2].kind == lqn::TG);
        CHECK(R.size() == 3 && lqn::h3Label(R[0]) == "3H LPoc 2.0x" && lqn::h3Label(R[1]) == "3H A 1.7x" && lqn::h3Label(R[2]) == "3H T 2.9x");
        CHECK(R.size() == 3 && lqn::h3Arrow(R[0], true, 1) == "^ 3H LPoc 2.0x \xB7 547 \xB7 3771.8" && lqn::h3Arrow(R[2], false, 2) == "v 3H T 2.9x \xB7 40 \xB7 3644.06");   // (review S1) the near edge only
        {   std::vector<lqn::Row> two(2, rows[0]); two[0].lo = 100; two[0].hi = 101; two[0].box = 3; two[1].lo = 101; two[1].hi = 102; two[1].box = 4;   // (review L2) the LPoc on a shared edge
            const std::vector<lqn::H3Row> E = lqn::h3Of(two, 101, 4); CHECK(E.size() == 2 && !E[0].lpoc && E[1].lpoc);
            const std::vector<lqn::H3Row> F = lqn::h3Of(two, 101); CHECK(F.size() == 2); }
        {   std::vector<lqn::Row> big(1, rows[0]); big[0].rest.lots = 200000000LL; lqn::H3 hb; std::string wb;   // (review L4) one huge row no longer voids the post
            CHECK(lqn::decH3(lqn::encH3(5000, -1, 3881.2, 3662.3, lqn::h3Of(big, NAN)), 6000, 900000, hb, wb) && hb.r.size() == 1 && hb.r[0].lots == 100000000LL); }
        const std::string rec = lqn::encH3(5000, -1, 3881.2, 3662.3, R);
        lqn::H3 h; std::string why;
        CHECK(lqn::decH3(rec, 6000, 900000, h, why) && h.ok && h.dir == -1 && h.org == 3881.2 && h.r.size() == 3 && h.r[0].lots == 547 && h.r[0].lpoc && h.r[1].st == 'A' && h.r[2].during && h.r[2].side == 1);
        CHECK(!lqn::decH3(rec, 5000 + 900001, 900000, h, why) && why.rfind("stale", 0) == 0);
        CHECK(!lqn::decH3(rec, 4000, 900000, h, why));                                              // from the future
        CHECK(!lqn::decH3("", 6000, 900000, h, why) && why == "no 3-hour wave posted");
        CHECK(!lqn::decH3("5000|-1|3881.2|3662.3|1|0,0,3771.75,3790,2,5,4294967361,1,0", 6000, 900000, h, why) && why == "row values");   // (review L3) 'A' + 2^32 is no letter
        CHECK(!lqn::decH3("5000|-1|3881.2|3662.3|2|0,0,3771.75,3790,2,547,0,1,0", 6000, 900000, h, why) && why == "rows");   // 2 rows announced, 1 sent
        CHECK(!lqn::decH3("5000|-1|3881.2|3662.3|1|0,0,3790,3771.75,2,547,0,1,0", 6000, 900000, h, why) && why == "row prices");   // hi under lo
        CHECK(!lqn::decH3("5000|-1|3881.2|3662.3|1|0,0,3771.75,3790,nan,547,0,1,0", 6000, 900000, h, why));
        CHECK(!lqn::decH3("5000|-1|3881.2|3662.3|1|0,0,3771.75,3790,2,-5,0,1,0", 6000, 900000, h, why) && why == "row values");
        CHECK(!lqn::decH3("5000|-1|3881.2|3662.3|1|0,0,3771.75,3790,2,5,90,1,0", 6000, 900000, h, why) && why == "row values");   // 'Z' is no letter
        CHECK(!lqn::decH3("5000|-1|3881.2|3662.3|1|2,0,3771.75,3790,2,5,0,1,0", 6000, 900000, h, why) && why == "row kind");     // a level row
        CHECK(!lqn::decH3("5000|1|3881.2|3662.3|0|", 6000, 900000, h, why) && why == "prices");
        CHECK(lqn::decH3("5000|-1|3881.2|3662.3|0|", 6000, 900000, h, why) && h.ok && h.r.empty());   // a wave with no rows yet
        { std::vector<lqn::Row> many(40, rows[0]); CHECK(lqn::h3Of(many, NAN).size() == lqn::H3_MAX && lqn::encH3(1, -1, 2, 1, lqn::h3Of(many, NAN)).size() < lqn::H3_LEN); } }
    // ---- the 3-minute column on the mock SDK ---------------------------------------------------------------------------------------------
    const std::string root = "lqlayers_tmp"; std::filesystem::remove_all(root); mkdir(root.c_str(), 0755);
    for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels", "/InvestorRT/rtx/lsFlexLevels/LiqProfile", "/InvestorRT/rtx/lsFlexLevels/LiquidityColumn" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host es; es.symbol = "ESZ26"; es.root = "ES"; es.chart = "es3"; es.seconds = 180; es.tick = 0.25f;   // the pane shows 80 .. 130 (y = 1000 - (px - 80) x 20)
    const unsigned long now = (unsigned long)lqNowLocal(); const unsigned long t0 = (now / 180) * 180 - 180 * 55;
    for (int i = 0; i < 54; ++i) { mock::Bar b; b.time = t0 + (unsigned long)(i + 1) * 180; b.open = 107; b.high = 108; b.low = 106.5; b.close = 107; es.bars.push_back(b); }
    es.bars[40].low = 100; es.bars[50].high = 112;
    const unsigned long t2 = es.bars[50].time;
    for (const char* p : { "LRA_LCW_", "LRA_LCR_", "LRA_LVW_", "LRA_PFP_", "LRA_PFQ_", "LRA_LPC_", "LRA_PBA_", "LRA_PFL_" }) bb::bbSet(K(p, es), std::string());
    bb::bbSet(K("LRA_PBA_", es), std::to_string(lqMs()) + "|1,100,112," + std::to_string(t2) + ",x");
    mock::feed.ev.clear(); mock::feed.at = 0;
    mock::feed.push(0, 1, 103.5f, 30, t2 + 60, 1);                  // a pullback bid (the column's own row 103-104)
    mock::feed.push(0, 1, 98.25f, 50, t2 + 60, 2);                  // REGULAR: bids 50 at 98-99 (under the origin: no row there)
    mock::feed.push(0, 0, 124.5f, 35, t2 + 120, 3);                 // REGULAR: offers 35 at 124-125 (past the targets)
    for (unsigned long t = t2 + 150, id = 100; t < now; t += 30, ++id) { mock::feed.push(0, 0, 110.0f, 1, t, (int)id); mock::feed.push(2, 0, 110.0f, 1, t, (int)id); }   // the feed alive
    std::stable_sort(mock::feed.ev.begin(), mock::feed.ev.end(), [](const DEPTH_ORDER& a, const DEPTH_ORDER& b) { return a.timestamp < b.timestamp; });
    // the 3-hour column's post: a pullback row on the pane (102-106, the LPoc box), a target row under the pane (60-66) and one over it (135-140)
    std::vector<lqn::H3Row> H(3);
    H[0].kind = lqn::PB; H[0].side = 1; H[0].lo = 102; H[0].hi = 106; H[0].ratio = 2.0; H[0].lots = 547; H[0].lpoc = true;
    H[1].kind = lqn::TG; H[1].side = 0; H[1].lo = 135; H[1].hi = 140; H[1].ratio = 2.9; H[1].lots = 40;
    H[2].kind = lqn::TG; H[2].side = 0; H[2].lo = 60; H[2].hi = 66; H[2].ratio = 1.8; H[2].lots = 25;
    const std::string hkey = bb::key("LRA_HTR_", "ESZ26", 0, std::string());
    bb::bbSet(hkey, lqn::encH3(lqMs(), 1, 50, 140, H));
    mock::current = &es; cppExtension* x = CreateExtension(); x->setup(); x->init();
    bb::Rect R; R.l = 1400; R.r = 1610; R.t = es.paneTop; R.b = es.paneBottom; bb::bbSet(K("LRA_LCR_", es), bb::encBanner(1, R));
    cyc(x, es); wait(1100); cyc(x, es);
    LQState* S = static_cast<LQState*>(es.data);
    CHECK(S && S->colOk && S->h3.ok && S->h3.r.size() == 3 && S->h3Why == "live");
    // regular rows: 98-99 and 124-125, not the 103-104 pullback row
    CHECK(S && S->reg.size() == 2);
    bool r98 = false, r124 = false, r103 = false;
    if (S) for (const lqn::Row& r : S->reg) { if (r.lo == 98 && r.rest.lots == 50 && r.side == 1) r98 = true; if (r.lo == 124 && r.rest.lots == 35 && r.side == 0) r124 = true; if (r.lo == 103) r103 = true; }
    CHECK(r98 && r124 && !r103);
    CHECK(hasText(es, "50 \xB7 " + lqc::hm12((long long)t2 + 60)) && hasText(es, "35 \xB7 " + lqc::hm12((long long)t2 + 120)));
    CHECK(boxes(es, LC_REG_G) + boxes(es, LC_REG_R) == 2 && S && S->regDrawn == 2 && S->regHidden == 0);
    // (1.6.1, Rassul 14:21 "Yes") the bid row (98-99, side 1) faint green, the offer row (124-125, side 0) faint red
    {   const mock::Draw* g = nullptr; const mock::Draw* rd = nullptr;
        for (const mock::Draw& d : es.draws) { if (d.type == "box" && d.color == LC_REG_G) g = &d; if (d.type == "box" && d.color == LC_REG_R) rd = &d; }
        CHECK(g && rd && g->y > rd->y && boxes(es, 0x002F2A45) == 0); }
    // the 3-hour rows: the pullback row in blue with its lots and label, the two off the pane as arrow rows
    CHECK(boxes(es, LC_H3) >= 3 && S && S->h3Drawn == 1 && S->h3Arrows == 2);
    CHECK(hasText(es, "547") && hasText(es, "3H LPoc 2.0x"));
    if (getenv("DUMP")) for (const mock::Draw& d : es.draws) std::printf("%s x%d y%d r%d b%d col%06x pen%06x %s\n", d.type.c_str(), d.x, d.y, d.r, d.b, (unsigned)d.color, (unsigned)d.pen, d.text.c_str());
    CHECK(hasText(es, "^ 3H T 2.9x \xB7 40 \xB7 135.00") && hasText(es, "v 3H T 1.8x \xB7 25 \xB7 66.00"));
    {   // the 3-hour bar is drawn BEFORE (behind) the column's own pullback row at 103-104
        int iH = -1, iP = -1; for (size_t i = 0; i < es.draws.size(); ++i) { const mock::Draw& d = es.draws[i]; if (d.type == "box" && d.color == LC_H3 && iH < 0 && d.y > 100) iH = (int)i; if (d.type == "box" && d.color == LC_VIOLET && iP < 0) iP = (int)i; }
        CHECK(iH >= 0 && iP >= 0 && iH < iP); }
    {   // no regular row and no label box overlaps another regular row; every regular row inside the pane
        std::vector<mock::Draw> rg; for (const mock::Draw& d : es.draws) if (d.type == "box" && (d.color == LC_REG_G || d.color == LC_REG_R)) rg.push_back(d);
        bool ok = rg.size() == 2; for (const mock::Draw& d : rg) if (d.y < es.paneTop || d.b > es.paneBottom || d.x < 1400 || d.r > 1610) ok = false;
        if (rg.size() == 2 && rg[0].y < rg[1].b && rg[1].y < rg[0].b) ok = false;
        CHECK(ok); }
    // the status line
    S->statusMs = -100000; mock::current = &es; x->calc(0);
    {   const std::string st = get(root + "/InvestorRT/rtx/lsFlexLevels/LiquidityColumn.status-ES-ESZ26-180.txt");
        CHECK(st.find("COLUMN_LAYERS,3-hour rows 3 (live; drawn 1, arrows 2, skipped 0),regular 2 kept (drawn 2, no room 0)") != std::string::npos); }
    // a stale post (15 min old) and another contract's post: no 3-hour rows
    bb::bbSet(hkey, lqn::encH3(lqMs() - 900001, 1, 50, 140, H)); wait(1100); cyc(x, es);
    CHECK(S && !S->h3.ok && S->h3Why.rfind("stale", 0) == 0 && boxes(es, LC_H3) == 0 && !hasText(es, "3H LPoc 2.0x"));
    bb::bbSet(hkey, std::string()); bb::bbSet(bb::key("LRA_HTR_", "ESH7", 0, std::string()), lqn::encH3(lqMs(), 1, 50, 140, H)); wait(1100); cyc(x, es);
    CHECK(S && !S->h3.ok && S->h3Why == "no 3-hour wave posted" && boxes(es, LC_H3) == 0);
    // (review B1) a regular row inside a 3-hour row: its box / text never covers the 3-hour row's lots text
    {   std::vector<lqn::H3Row> G(1); G[0].kind = lqn::PB; G[0].side = 1; G[0].lo = 97; G[0].hi = 99.5; G[0].ratio = 2.0; G[0].lots = 547; G[0].lpoc = true;
        bb::bbSet(hkey, lqn::encH3(lqMs(), 1, 50, 140, G)); wait(1100); cyc(x, es);
        const mock::Draw* t547 = nullptr; for (const mock::Draw& d : es.draws) if (d.type == "text" && d.text == "547") t547 = &d;
        bool ok = t547 != nullptr;
        if (t547) for (const mock::Draw& d : es.draws) { if (&d == t547) continue;
            if ((d.type == "box" && (d.color == LC_REG_G || d.color == LC_REG_R)) || (d.type == "text" && d.text.find(" \xB7 ") != std::string::npos && d.text.find("3H") == std::string::npos))
                if (d.y < t547->b && t547->y < (d.type == "box" ? d.b : d.y + 10) && d.x <= t547->x && t547->x - 60 <= (d.type == "box" ? d.r : d.x)) ok = false; }
        CHECK(ok && S && S->regDrawn + S->regHidden == 2); }
    // (review B2) three 3-hour rows over the pane: the column's own rows still drawn (the arrows take free slots only)
    {   std::vector<lqn::H3Row> G(3); for (int k = 0; k < 3; ++k) { G[k].kind = lqn::TG; G[k].side = 0; G[k].lo = 140 + 5 * k; G[k].hi = 144 + 5 * k; G[k].ratio = 2.0 + k; G[k].lots = 10 + k; }
        bb::bbSet(hkey, lqn::encH3(lqMs(), 1, 50, 140, G)); wait(1100); cyc(x, es);
        CHECK(S && S->colBoxes >= 1 && S->h3Arrows >= 1 && boxes(es, LC_VIOLET) >= 1);
        std::vector<mock::Draw> ar; for (const mock::Draw& d : es.draws) if (d.type == "box" && d.color == LC_H3) ar.push_back(d);
        bool clear = true; for (const mock::Draw& a : ar) for (const mock::Draw& d : es.draws) if (d.type == "box" && d.color == LC_VIOLET && a.y < d.b && d.y < a.b) clear = false;
        CHECK(clear); }
    // (review S4) identify fails (no tick): nothing of the old symbol drawn
    {   const float tk = es.tick; es.tick = 0; cyc(x, es);
        CHECK(S && S->rows.empty() && S->reg.empty() && !S->h3.ok); es.tick = tk; cyc(x, es); }
    bb::bbSet(hkey, lqn::encH3(lqMs(), 1, 50, 140, H));
    // no 3-minute Rly / Cob: the regular and 3-hour rows still show
    bb::bbSet(hkey, lqn::encH3(lqMs(), 1, 50, 140, H)); bb::bbSet(K("LRA_PBA_", es), std::string()); S->toolMs = -100000; wait(1100); cyc(x, es); cyc(x, es);
    CHECK(S && !S->colOk && hasText(es, "3H LPoc 2.0x") && boxes(es, LC_REG_G) + boxes(es, LC_REG_R) >= 1);
    mock::current = &es; x->destroy(); delete static_cast<LiqProfile*>(x);
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
