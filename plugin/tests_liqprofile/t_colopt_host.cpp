// t_colopt_host.cpp -- lsLiquidityColumn 1.13.0 on the mock SDK: NO put support / call resistance in the column any more (Rassul 2026-12-20
// 22:28 CT "now PS and CR should only be in the options profile"): with a fresh dealer file the column draws no PS / CR, reads no dealer file and
// its status says COLUMN_OPTIONS off. (Was 1.12.0: the labels drawn - ColOptLogic 1.0.0 is still tested by t_colopt.cpp.)
// The 1.12.0 notes:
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
    // (1.13.0, Rassul 2026-12-20 22:28 CT "now PS and CR should only be in the options profile") a fresh dealer file with a clear PS 105 / CR 110:
    // [1] the column draws NO PS / CR label, no level text, no badge box, and does not even read the dealer file
    CHECK(S && S->colOk);
    CHECK(!textAt(es, "PS") && !textAt(es, "CR") && !textAt(es, "105.00") && !textAt(es, "110.00") && !textAt(es, "+175") && !textAt(es, "+30"));
    {   bool badge = false; for (const mock::Draw& d : es.draws) if (d.type == "box" && (d.color == C_TX_G || d.color == C_TX_R) && d.x == 1502) badge = true;
        CHECK(!badge); }
    CHECK(S && S->optDrawn == 0 && S->optMoved == 0 && S->optHidden == 0);
    CHECK(S && !S->optH.ok() && S->optPath.empty() && !S->opt.ok);
    // [2] everything still inside the slot
    {   bool inside = true; for (const mock::Draw& d : es.draws) { if (d.type == "text") { const int tx = d.width == 1 ? (d.x + d.r) / 2 : d.x; if (tx < 1500 || tx > 1630) inside = false; } if (d.type == "box" && (d.x < 1500 || d.r > 1630)) inside = false; }
        CHECK(inside); }
    // [3] the status line says the options are off here
    S->statusMs = -100000; mock::current = &es; x->calc(0);
    {   const std::string st = get(root + "/InvestorRT/rtx/lsFlexLevels/LiquidityColumn.status-ES-ESZ26-180.txt");
        CHECK(st.find("LiquidityColumn 1.13.0 (engine LiqProfile 1.15.0)") == 0);
        CHECK(st.find("COLUMN_OPTIONS,off (1.13.0: put support / call resistance show only in the Options Profile)") != std::string::npos);
        CHECK(st.find("COLUMN_OPTIONS,ColOptLogic") == std::string::npos); }
    // [4] a newer dealer file changes nothing (never read)
    dealer(dpath, "ESH27", false, (long long)t2, (long long)now - 120); touchAhead(dpath, 20); S->optCheckMs = -100000;
    cyc(x, es); cyc(x, es);
    CHECK(S && !S->optH.ok() && S->optPath.empty() && !textAt(es, "PS") && S->optDrawn == 0);
    mock::current = &es; x->destroy(); delete static_cast<LiqProfile*>(x);
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails);
    return fails ? 1 : 0;
}
