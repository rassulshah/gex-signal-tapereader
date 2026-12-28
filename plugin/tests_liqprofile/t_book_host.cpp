// lsLiquidityColumn 1.19.0 on the mock chart: IRT opened 3 minutes ago; the big bid under the Rly was placed before that - only the opening ladder knows it
// g++ -std=c++17 -DLSPERF_FAKE -DHB_FAKE -fsanitize=address,undefined -Imock -I.. t_book_host.cpp
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../LiquidityColumn.cpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
static int checks = 0, fails = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static std::string K(const char* p, const mock::Host& H) { return bb::key(p, H.symbol, H.seconds, H.chart); }
static std::string get(const std::string& p) { std::ifstream f(p.c_str(), std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static std::string ladder(unsigned long t, const char* sym, double big) { std::string a = "1|" + std::to_string(t) + "|0.25|" + sym + "|", b; char x[64];
    for (int i = 0; i < 30; ++i) { const double p = 106.75 - 0.25 * i; std::snprintf(x, sizeof x, "%s%.10g:%d", i ? "," : "", p, p == 103.5 ? (int)big : 10); a += x; std::snprintf(x, sizeof x, "%s%.10g:%d", i ? "," : "", 107.25 + 0.25 * i, 10); b += x; } return a + "|" + b; }
static std::string run(const char* sym, bool post, double big, long dt, const char* chart, double& lpoc, long long& stacks) {
    const std::string root = "lqbook_tmp"; mkdir(root.c_str(), 0755);
    for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels", "/InvestorRT/rtx/lsFlexLevels/LiqProfile" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1); if (std::system("rm -f lqbook_tmp/InvestorRT/rtx/lsFlexLevels/LiqProfile/* lqbook_tmp/InvestorRT/rtx/lsFlexLevels/LiquidityColumn.status*")) {}
    mock::Host es; es.symbol = "ESZ26"; es.root = "ES"; es.chart = chart; es.seconds = 120; es.tick = 0.25f;
    const unsigned long now = (unsigned long)lqNowLocal(), t0 = (now / 180) * 180 - 180 * 55;
    for (int i = 0; i < 60; ++i) { mock::Bar b; b.time = t0 + (unsigned long)(i + 1) * 180; b.open = 107; b.high = 108; b.low = 106; b.close = 107; es.bars.push_back(b); }
    es.bars[40].low = 100; es.bars[50].high = 112; const unsigned long t2 = es.bars[50].time;
    for (const char* p : { "LRA_LCW_", "LRA_LCR_", "LRA_PFP_", "LRA_PBA_" }) bb::bbSet(K(p, es), std::string());
    bb::bbSet(K("LRA_PBA_", es), std::to_string(lqMs()) + "|1,100,112," + std::to_string(t2) + ",x");
    bb::bbSet("LRA_BK1_ES", post ? ladder(now - 61 + (unsigned long)dt, sym, big) : std::string());
    mock::feed.ev.clear(); mock::feed.at = 0;
    for (unsigned long t = now - 240, id = 100; t < now - 45; t += 15, ++id) { mock::feed.push(0, 0, 110.0f, 1, t, (int)id); mock::feed.push(2, 0, 110.0f, 1, t, (int)id); }
    mock::current = &es; cppExtension* x = CreateExtension(); x->setup(); x->init();
    bb::Rect R; R.l = 1500; R.r = 1630; R.t = es.paneTop; R.b = es.paneBottom; bb::bbSet(K("LRA_LCR_", es), bb::encBanner(1, R));
    for (int i = 0; i < 4; ++i) { es.draws.clear(); if (es.data) static_cast<LQState*>(es.data)->profMs = -100000; x->calc(0); x->draw(); }
    LQState* S = static_cast<LQState*>(es.data); lpoc = S && S->colOk ? S->view.lpoc : 0; stacks = S ? S->trk.bookStacks : -1; if (S) S->statusMs = -100000; x->calc(0);
    std::string st = get(root + "/InvestorRT/rtx/lsFlexLevels/LiquidityColumn.status-ES-ESZ26-120.txt"); const size_t a = st.find("OPEN_BOOK,"); st = a == std::string::npos ? "" : st.substr(a, st.find('\n', a) - a);
    x->destroy(); delete x; return st; }
int main() { double lp = 0; long long n = 0; std::string s;
    s = run("ESZ26", false, 0, 0, "c1", lp, n); std::printf("%s | LPoc %.2f\n", s.c_str(), lp); CHECK(n == 0 && !(lp > 0) && s == "OPEN_BOOK,waiting");
    s = run("ESZ26", true, 120, 0, "c2", lp, n); std::printf("%s | LPoc %.2f\n", s.c_str(), lp); CHECK(n == 1 && lp == 103.5 && s.find("OPEN_BOOK,read ") == 0 && s.find("60 prices,typical bid 10 / offer 10 lots,stacks kept 1") != std::string::npos);
    s = run("ESH27", true, 120, 0, "c3", lp, n); std::printf("%s\n", s.c_str()); CHECK(n == 0 && s.find("of another contract (ESH27)") != std::string::npos);
    s = run("ESZ26", true, 120, -600, "c4", lp, n); std::printf("%s\n", s.c_str()); CHECK(n == 0 && s.find("an older one") != std::string::npos);
    s = run("ESZ26", true, 20, 0, "c5", lp, n); std::printf("%s | LPoc %.2f\n", s.c_str(), lp); CHECK(n == 0 && !(lp > 0));   // 2x typical: no stack
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0; }
