// t_pwr1997.cpp - Price Wave HTF 1.99.7: the 3-hour chart posts its 3-MA colour at the last CLOSED candle (LRA_PWR_ES_10800) for the 3-minute charts'
// Align row (Rassul 2026-12-15 17:28 CT "both will have to be red or both will have to be green", 17:30 "it is based on the last close"); his ES
// 3-hour candles (htf_es3h_1215.txt); a 1-hour chart does not post; the post is re-stamped every 5 s and follows each closed candle.
#define SWC_ZIG 1
#define SWC_HTF 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static void load(mock::Host& h, const char* f) { std::ifstream in(f); long long t; double o, hi, l, c, v;
    while (in >> t >> o >> hi >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)hi; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; h.bars.push_back(b); } }
int main() {
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "pwr_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    const std::string key = bb::key("LRA_PWR_", "ES", 10800, std::string());
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "es3h"; es.seconds = 10800; es.tick = 0.25f; es.barW = 12; es.priceBase = 6900.0f; mock::current = &es;
    load(es, "htf_es3h_1215.txt"); es.visFrom = 0; es.visTo = (int)es.bars.size() - 1; swcTestClock = (long long)es.bars.back().time + 1200;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension());
    chk(es.flags & VAP_REQUIRED, "Price Wave HTF keeps its flags");
    x->calc(0); SWState* S = x->slot_.get(x, false);
    int states[3] = { 0, 0, 0 };
    {   std::string v; int d = 9; const bool got = bb::bbGet(key, v) && swc::decPwr(v, swcSteady(), 600000, d);
        chk(got && d == swc::lastMaState(swc::liveView(S->E, nullptr)), "posts LRA_PWR_ES_10800 = the MA colour at the last closed 3-hour candle (" + v + ")"); }
    // candle by candle (the chart replayed from 20 candles): the post = the colour of the candle that just closed, every time
    {   std::vector<mock::Bar> all = es.bars; int bad = 0, n = 0;
        for (size_t k = 20; k <= all.size(); ++k) { es.bars.assign(all.begin(), all.begin() + (long)k); S->pwrMs = -100000; x->calc(0);
            std::string v; int d = 9; if (!(bb::bbGet(key, v) && swc::decPwr(v, swcSteady(), 600000, d))) { ++bad; continue; }
            ++n; ++states[d + 1]; if (d != swc::lastMaState(swc::liveView(S->E, nullptr))) ++bad; }
        chk(bad == 0 && n > 60 && states[0] > 3 && states[2] > 3 && states[1] > 1, "every closed candle (" + std::to_string(n) + "): red " + std::to_string(states[0]) + ", grey " + std::to_string(states[1]) + ", green " + std::to_string(states[2]) + ", " + std::to_string(bad) + " wrong"); }
    {   std::string a; bb::bbGet(key, a); x->calc(0); std::string b; bb::bbGet(key, b); chk(a == b, "not re-posted within 5 s");
        const long long p0 = S->pwrMs; S->pwrMs -= 5001; x->calc(0); std::string c; bb::bbGet(key, c);
        chk(S->pwrMs >= p0 && c.substr(c.find('|')) == a.substr(a.find('|')) && c.substr(0, c.find('|')) == std::to_string(S->pwrMs), "re-stamped after 5 s, same colour"); }
    {   es.seconds = 3600; x->calc(0); std::string v; chk(!bb::bbGet(key, v) && !bb::bbGet(bb::key("LRA_PWR_", "ES", 3600, std::string()), v), "switched to a 1-hour chart: the 3-hour post removed, none for 1 hour"); }
    mock::current = &es; x->destroy(); delete x;
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
