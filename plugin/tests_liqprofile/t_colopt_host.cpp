// t_colopt_host.cpp -- lsLiquidityColumn 1.12.0 on the mock SDK: PUT SUPPORT / CALL RESISTANCE in the column (ColOptLogic 1.0.0).
// Rassul 2026-12-18 18:36-19:05 CT "have the put support and call resistance also in the liqudiity column", "just keep PS and CR with the level on
// top and the ratio and number below", "build". The t_lqc_host scene (Rly 100 -> 112, price 107, the Limit Profile's slot 1500-1630) plus a dealer
// file with options volume since the Rly high:
//  [1] PS 105.00 (puts) and CR 110.00 (calls) drawn flush left in the column (x 1502), badge + level on top, "ratio +lots" below starting under the badge
//  [2] the ratio in the badge's colour when Building (PS here), grey when not (CR here: calls only half of the new volume)
//  [3] the status line COLUMN_OPTIONS
//  [4] the newest grid 30+ min old: nothing drawn, the status says why
//  [5] another contract month with no PRICE to measure the spread: refused, nothing drawn
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -Wno-unknown-pragmas
//     -Wno-delete-non-virtual-dtor -Imock -I.. t_colopt_host.cpp ; run from tests_liqprofile
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../LiquidityColumn.cpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <utime.h>
#include <ctime>
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static std::string K(const char* p, const mock::Host& H) { return bb::key(p, H.symbol, H.seconds, H.chart); }
static void cyc(cppExtension* x, mock::Host& H) { mock::current = &H; H.draws.clear(); x->calc(0); x->draw(); }
static std::string get(const std::string& p) { std::ifstream f(p.c_str(), std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static const mock::Draw* textAt(const mock::Host& H, const std::string& t) { for (const mock::Draw& d : H.draws) if (d.type == "text" && d.text == t) return &d; return nullptr; }
// the dealer file's stamp is mtime (seconds) + size: a rewrite in the same second with the same size needs a new mtime to be re-read
static void touchAhead(const std::string& p, int k) { struct utimbuf u; u.actime = u.modtime = std::time(nullptr) + k; utime(p.c_str(), &u); }
static std::string ymdDash(long long localSec) { const std::string y = lqYmd(localSec); return y.substr(0, 4) + "-" + y.substr(4, 2) + "-" + y.substr(6, 2); }
// the dealer file: strikes 100 / 105 / 110 / 115; the grid at the Rly high (t2 - 60 s) and 3 more every 5 min up to ~now - lag
static void dealer(const std::string& path, const std::string& sym, bool price, long long t2, long long last) {
    std::ofstream f(path.c_str(), std::ios::binary | std::ios::trunc);
    f << "VERSION|2.4\n" << "ASOF|" << (last % 86400) << "|" << ymdDash(last) << "\n" << "SYMBOL|" << sym << "\n";
    if (price) f << "PRICE|107.00|2.0\n";
    f << "OVK|100,105,110,115\n";
    const long long ts[] = { std::min(t2 - 60, last - 900), last - 600, last - 300, last };   // grid times rise (ovl refuses others)
    const char* v[] = { "10,10,10,10", "12,40,30,12", "14,90,50,14", "16,190,70,16" };   // calls + puts
    const char* p[] = { "5,5,5,5", "6,34,15,6", "7,82,25,7", "8,180,35,8" };              // puts: 105 = puts, 110 = half calls / half puts
    for (int i = 0; i < 4; ++i) { f << "OVH|" << (ts[i] % 86400) << "|" << ymdDash(ts[i]) << "|" << v[i] << "\n" << "OVP|" << (ts[i] % 86400) << "|" << ymdDash(ts[i]) << "|" << p[i] << "\n"; }
}
int main() {
    const std::string root = "lqopt_tmp"; mkdir(root.c_str(), 0755);
    for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels", "/InvestorRT/rtx/lsFlexLevels/LiqProfile" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    const std::string dpath = root + "/InvestorRT/rtx/lsFlexLevels/LRA-Dealer-ES.csv";
    mock::Host es; es.symbol = "ESZ26"; es.root = "ES"; es.chart = "es3"; es.seconds = 180; es.tick = 0.25f;
    const unsigned long now = (unsigned long)lqNowLocal(); const unsigned long t0 = (now / 180) * 180 - 180 * 55;
    for (int i = 0; i < 60; ++i) { mock::Bar b; b.time = t0 + (unsigned long)(i + 1) * 180; b.open = 107; b.high = 108; b.low = 106; b.close = 107; es.bars.push_back(b); }
    es.bars[40].low = 100; es.bars[50].high = 112;
    const unsigned long t2 = es.bars[50].time;
    for (const char* p : { "LRA_LCW_", "LRA_LCR_", "LRA_LVW_", "LRA_PFP_", "LRA_PFQ_", "LRA_LCD_", "LRA_PBA_" }) bb::bbSet(K(p, es), std::string());
    bb::bbSet(K("LRA_PBA_", es), std::to_string(lqMs()) + "|1,100,112," + std::to_string(t2) + ",x");
    mock::feed.ev.clear(); mock::feed.at = 0;
    mock::feed.push(0, 1, 100.25f, 30, t2 + 60, 1); mock::feed.push(0, 1, 103.5f, 40, t2 + 60, 2);
    for (unsigned long t = t2 + 90, id = 100; t < now; t += 30, ++id) { mock::feed.push(0, 0, 110.0f, 1, t, (int)id); mock::feed.push(2, 0, 110.0f, 1, t, (int)id); }
    dealer(dpath, "ESZ26", true, (long long)t2, (long long)now - 120);
    mock::current = &es; cppExtension* x = CreateExtension(); x->setup(); x->init();
    bb::Rect R; R.l = 1500; R.r = 1630; R.t = es.paneTop; R.b = es.paneBottom; bb::bbSet(K("LRA_LCR_", es), bb::encBanner(1, R));
    cyc(x, es); cyc(x, es);
    LQState* S = static_cast<LQState*>(es.data);
    CHECK(S && S->colOk && S->optH.ok() && S->optOffOk && S->optOff == 0);
    CHECK(S && S->opt.ok && S->opt.ps.ok && S->opt.ps.px == 105 && S->opt.cr.ok && S->opt.cr.px == 110);
    // [1] the labels at the column's left edge
    const mock::Draw* ps = textAt(es, "PS"); const mock::Draw* cr = textAt(es, "CR"); const mock::Draw* l1 = textAt(es, "105.00"); const mock::Draw* l2 = textAt(es, "110.00");
    CHECK(ps && cr && l1 && l2);
    if (l1 && l2) { CHECK(l1->x == 1500 + 2 + 20 + 4 && l2->x == 1500 + 2 + 20 + 4); }
    if (S) std::printf("  PS %s | CR %s | drawn %d moved %d hidden %d\n", lqo::line2(S->opt.ps).c_str(), lqo::line2(S->opt.cr).c_str(), S->optDrawn, S->optMoved, S->optHidden);
    // [2] PS: 175 puts since the high, pace (98)/(48) ~2.0x, 100% puts -> Building: the ratio in green; CR: 30 calls, half the new volume -> grey
    CHECK(S && S->opt.ps.lots == 175 && S->opt.ps.building && S->opt.cr.lots == 30 && !S->opt.cr.building);
    if (S) { const mock::Draw* r1 = textAt(es, lqo::ratioText(S->opt.ps)); const mock::Draw* r2 = textAt(es, lqo::ratioText(S->opt.cr));
        CHECK(r1 && r1->color == C_TX_G && r2 && r2->color == LC_MUT && textAt(es, "+175") && textAt(es, "+30"));
        // (19:15) the ratio starts under the badge, flush left: same x as the badge's left edge; the PS badge box starts at 1502
        const mock::Draw* b1 = nullptr; for (const mock::Draw& d : es.draws) if (d.type == "box" && d.color == C_TX_G && d.x == 1502) b1 = &d;
        CHECK(b1 && r1 && r1->x == 1502 && r2 && r2->x == 1502); }
    CHECK(S && S->optDrawn == 2);
    {   bool inside = true; for (const mock::Draw& d : es.draws) { if (d.type == "text") { const int tx = d.width == 1 ? (d.x + d.r) / 2 : d.x; if (tx < 1500 || tx > 1630) inside = false; } if (d.type == "box" && (d.x < 1500 || d.r > 1630)) inside = false; }
        CHECK(inside); }
    // [3] the status line
    S->statusMs = -100000; mock::current = &es; x->calc(0);
    {   const std::string st = get(root + "/InvestorRT/rtx/lsFlexLevels/LiquidityColumn.status-ES-ESZ26-180.txt");
        CHECK(st.find("LiquidityColumn 1.12.0 (engine LiqProfile 1.15.0)") == 0);
        CHECK(st.find("COLUMN_OPTIONS,ColOptLogic 1.0.0,CR 110.00 ") != std::string::npos && st.find(",PS 105.00 ") != std::string::npos && st.find(" Building") != std::string::npos && st.find(",drawn 2 (moved 0") != std::string::npos); }
    // [4] stale: the newest grid 40 min old
    dealer(dpath, "ESZ26", true, (long long)t2, (long long)now - 2400); touchAhead(dpath, 10); S->optCheckMs = -100000;
    cyc(x, es); cyc(x, es);
    if (S) std::printf("  stale: ok %d why [%s] age %lld optWhy [%s] grids %d\n", (int)S->opt.ok, S->opt.why.c_str(), S->optAgeS, S->optWhy.c_str(), (int)S->optH.t.size());
    CHECK(S && !S->opt.ok && S->opt.why.find("min old") != std::string::npos && !textAt(es, "PS") && !textAt(es, "CR"));
    // [5] another month (ESH27) and no PRICE: refused, nothing drawn
    dealer(dpath, "ESH27", false, (long long)t2, (long long)now - 120); touchAhead(dpath, 20); S->optCheckMs = -100000;
    cyc(x, es); cyc(x, es);
    CHECK(S && !S->optOffOk && !S->opt.ok && S->opt.why.find("contract offset refused") == 0 && !textAt(es, "PS"));
    mock::current = &es; x->destroy(); delete static_cast<LiqProfile*>(x);
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails);
    return fails ? 1 : 0;
}
