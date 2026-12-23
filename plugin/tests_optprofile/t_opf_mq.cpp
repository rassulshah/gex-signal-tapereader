// t_opf_mq.cpp -- lsOptionsProfile 2.6.0 as it ships (OPF_RITHMIC 0) on the mock SDK: the ES dealer file with the SPX chain (2026-12-22 2:52 PM, times moved
// to now), the read at the top from those rows, a second chart (GC, the future's own chain) on the same DLL, a file that goes away.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-unknown-pragmas -Wno-delete-non-virtual-dtor -Imock -I.. t_opf_mq.cpp
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../OptionsProfile.cpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static void put(const std::string& p, const std::string& t) { std::ofstream f(p.c_str(), std::ios::binary | std::ios::trunc); f << t; }
static bool hasT(const mock::Host& h, const std::string& s) { for (const auto& d : h.draws) if (d.text.find(s) != std::string::npos) return true; return false; }
// the fixture with its newest grid 5 minutes before now, every other row moved by the same time
static std::string moved(const char* fx, const char* mkt, bool src, long long& tHigh)
{
    int ny = 0; const long long nk = opfNowKey(ny); std::ifstream f(fx); std::string ln, o; std::vector<std::string> L; long long last = 0;
    auto key = [](const std::string& x, size_t a, size_t& e) { const size_t b = x.find('|', a), c = x.find('|', b + 1); int y, m, d; std::sscanf(x.substr(b + 1, c - b - 1).c_str(), "%d-%d-%d", &y, &m, &d); e = c; return ovl::ctKey(y, m, d, std::atoll(x.c_str() + a)); };
    while (std::getline(f, ln)) { L.push_back(ln); if (ln.compare(0, 4, "OVH|") == 0) { size_t e; last = std::max(last, key(ln, 4, e)); } }
    const long long by = nk - 300 - last; tHigh = ovl::ctKey(2026, 12, 22, 12 * 3600 + 54 * 60) + by;
    for (std::string x : L) {
        if (x.compare(0, 6, "OVSRC|") == 0) { if (src) o += x + "\r\n"; continue; }
        if (x.compare(0, 7, "MARKET|") == 0) x = std::string("MARKET|") + mkt;
        if (x.compare(0, 7, "SYMBOL|") == 0) continue;
        const size_t a = x.compare(0, 4, "OVH|") == 0 || x.compare(0, 4, "OVP|") == 0 || x.compare(0, 4, "OVG|") == 0 ? 4 : x.compare(0, 5, "OVOP|") == 0 || x.compare(0, 5, "OVOC|") == 0 ? 5 : 0;
        if (a) { size_t e; const long long k = key(x, a, e) + by; std::time_t t = (std::time_t)((k / 86400) * 86400 + k % 86400); struct tm g; gmtime_r(&t, &g); char b[48];
            std::snprintf(b, sizeof b, "%lld|%04d-%02d-%02d", k % 86400, g.tm_year + 1900, g.tm_mon + 1, g.tm_mday); x = x.substr(0, a) + b + x.substr(e); }
        o += x + "\r\n"; }
    return o;
}
static void cyc(cppExtension* x, mock::Host& h) { mock::current = &h; h.draws.clear(); x->calc(0); x->draw(); }
static void chart(mock::Host& h, const char* sym, const char* root, double lo, double hi, double last, long long tHigh, long long nk)
{
    h.symbol = sym; h.root = root; h.chart = std::string(root) + "3"; h.seconds = 180; h.tick = 0.25f; h.priceBase = (float)(lo - 40); h.ppp = 7; h.paneBottom = 900;
    const unsigned long now = (unsigned long)std::time(nullptr);
    for (int i = 0; i < 80; ++i) { mock::Bar b; b.time = now - 180UL * (unsigned long)(79 - i); b.open = (float)last; b.high = (float)last + 1.5f; b.low = (float)last - 1.5f; b.close = (float)last; h.bars.push_back(b); }
    int hiBar = 79 - (int)((nk - tHigh) / 180); hiBar = std::max(6, std::min(70, hiBar)); h.bars[(size_t)hiBar].high = (float)hi; h.bars[(size_t)hiBar - 5].low = (float)lo;
    mock::current = &h; bb::bbSet(bb::key("LRA_PBX_", h.symbol, h.seconds, h.chart), std::to_string(opfNowMs()) + "|1," + std::to_string(lo) + "," + std::to_string(hi) + "," + std::to_string(h.bars[(size_t)hiBar].time) + ",x");
}
int main(int argc, char** argv)
{
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "opfmq_tmp"; mkdir(root.c_str(), 0755); for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1); const std::string flex = root + "/InvestorRT/rtx/lsFlexLevels/";
    int ny = 0; const long long nk = opfNowKey(ny); long long tH = 0;
    put(flex + "LRA-Dealer-ES.csv", moved("fx/spx_es_1222.csv", "ES", true, tH)); put(flex + "LRA-Dealer-GC.csv", moved("fx/spx_es_1222.csv", "GC", false, tH));
    mock::Host es, gc; chart(es, "ESH7", "ES", 7343.5, 7386.75, 7370.5, tH, nk); chart(gc, "GCG7", "GC", 7343.5, 7386.75, 7370.5, tH, nk);
    cppExtension* x = CreateExtension(); mock::current = &es; x->setup(); x->init(); cyc(x, es); cyc(x, es);
    OPState* S = static_cast<OptionsProfile*>(x)->slot_.get(x, false); CHECK(S != nullptr); if (!S) return 1;
    std::printf("  ES: [%s] [%s] [%s] [%s] src %s age %lld usable %d why %s\n", S->top.verdict.c_str(), S->top.ps.c_str(), S->top.cr.c_str(), S->top.grow.c_str(), S->src.c_str(), (long long)S->ageMin, S->usable ? 1 : 0, S->drawWhy.c_str());
    CHECK(S->src == "SPX" && hasT(es, "SPX since ") && hasT(es, "Puts building ?") && !hasT(es, "Reinforced") && !hasT(es, "PS 7368 ") && !hasT(es, "x OI") && !S->liveOn && S->liveWhy == "no live file" && !hasT(es, "OptStream") && !hasT(es, "MenthorQ data"));
    if (argc > 1) { std::ofstream f(argv[1]); for (const auto& d : es.draws) f << d.type << "\t" << d.x << "\t" << d.y << "\t" << d.r << "\t" << d.b << "\t" << (unsigned long)d.color << "\t" << d.width << "\t" << d.fsize << "\t" << d.fstyle << "\t" << d.text << "\n"; }
    mock::current = &gc; cyc(x, gc); cyc(x, gc); OPState* G = static_cast<OptionsProfile*>(x)->slot_.get(x, false);
    CHECK(G && G != S && G->src.empty() && !hasT(gc, "Reinforced") && !hasT(gc, "building") && !hasT(gc, "PS 7368 ") && hasT(gc, "PS") && !hasT(gc, "SPX") && !G->liveOn);
    cyc(x, es); CHECK(S->src == "SPX" && hasT(es, "Puts building ?"));
    // (2.6.0) the live file: the future's own strikes 7340 .. 7400
    auto live = [&](const char* mkt, const char* und, const char* state, long long seen, const char* cells) {
        std::string t = std::string("VERSION|options_live 1.0.0\nMKT|") + mkt + "\nSESS|2026-12-22\nSTATE|" + state + "\nSEEN|" + std::to_string(seen) + "\nUND|" + und + "\nPX|7370\nLEGS|1\nLK|7340,7350,7360,7370,7380,7390,7400\nLOP|5|100,900,200,500,50,10,10\nLOC|5|5,5,5,5,300,100,900\nLM|";
        t += std::to_string(tH / 60 * 60 - 3600) + "|1:900:0:0:0:0:0:0:0\nLM|" + std::to_string(nk / 60 * 60 - 120) + "|" + cells + "\n"; long c = 0; for (char q : t) c += q == '\n'; put(flex + "LRA-OptLive-" + mkt + ".csv", t + "END|" + std::to_string(c) + "\n"); };
    auto again = [&](cppExtension* e, mock::Host& h, OPState* q) { q->liveMs = -100000; { LiveFile& L = opfLive("ES", opfNowMs()); L.stamp = -2; L.checkMs = -100000; } q->statusMs = -100000; cyc(e, h); };
    const char* wr = "1:300:0:900:400:0:0:200:0;4:0:900:0:0:900:2000:0:700";
    live("ES", "ESH7", "live", nk, wr); again(x, es, S);
    std::printf("  live: on %d [%s] [%s] why %s range %.2f\n", S->liveOn ? 1 : 0, S->live.l1.c_str(), S->live.l2.c_str(), S->liveWhy.c_str(), S->adr);
    CHECK(S->liveOn && S->live.written && S->live.k == 7350 && hasT(es, "Put writing 7350") && hasT(es, "2.2x ?") && hasT(es, "Call buying") && !hasT(es, "Puts building ?") && !S->liveDown);
    {   std::ifstream f(flex + "OptionsProfile.status-ES-180-ESH7.txt"); std::stringstream b; b << f.rdbuf(); CHECK(b.str().find("LIVE,1.0.0,on,ok,Put writing 7350: Moderate 2.2x ?") != std::string::npos); }
    std::string logf; {   std::FILE* pp = popen(("ls " + flex + "LRA-OptRead-ES-180-*.csv 2>/dev/null").c_str(), "r"); char b[300] = { 0 }; if (pp) { if (std::fgets(b, sizeof b, pp)) logf = b; pclose(pp); } while (!logf.empty() && logf.back() == '\n') logf.pop_back(); }
    auto lines = [&]() { std::ifstream f(logf); std::string l; int c = 0; while (std::getline(f, l)) ++c; return c; };
    CHECK(!logf.empty() && lines() == 1); again(x, es, S); again(x, es, S); CHECK(lines() == 1);   // the same state is written once
    live("ES", "ESH7", "live", nk, "1:300:0:560:490:0:0:200:0;4:0:900:0:0:900:950:0:700"); again(x, es, S); CHECK(S->live.written && hasT(es, "1.1x ?") && hasT(es, "Calls even"));   // it stays down to 1.1x
    S->liveLogMs = -100000; live("ES", "ESH7", "live", nk, "1:300:0:500:490:0:0:200:0;4:0:900:0:0:2000:900:0:700"); again(x, es, S); CHECK(!S->live.written && hasT(es, "Puts building 7350") && hasT(es, "Call selling") && lines() == 2);
    {   std::ofstream f((flex + "LRA-OptLive-ES.csv").c_str(), std::ios::binary | std::ios::trunc); f << "VERSION|options_live 1.0.0\nMKT|ES\nLK|73"; } again(x, es, S); CHECK(S->liveOn && hasT(es, "Puts building 7350"));   // half written: the last good one stays
    live("ES", "ESM7", "live", nk, wr); again(x, es, S); CHECK(!S->liveOn && S->liveWhy.find("ESM7") != std::string::npos && hasT(es, "Puts building ?"));   // another contract
    live("ES", "ESH7", "live", nk - 400, wr); again(x, es, S); CHECK(!S->liveOn && S->liveDown && hasT(es, "Puts building ?") && !hasT(es, "Put writing"));   // the feed stopped: back to MenthorQ's rows, amber dot
    live("ES", "ESH7", "live", nk, wr); again(x, es, S); CHECK(S->liveOn);
    {   const std::string keep = S->path; S->checkMs = -100000; S->stamp = -2; S->path = flex + "none.csv"; again(x, es, S); CHECK(hasT(es, "no MenthorQ options data") && hasT(es, "Put writing 7350")); S->path = keep; S->checkMs = -100000; S->stamp = -2; again(x, es, S); CHECK(hasT(es, "SPX since ")); }   // MenthorQ gone: the live lines stay
    std::remove((flex + "LRA-OptLive-ES.csv").c_str()); again(x, es, S); CHECK(!S->liveOn && !S->liveDown && hasT(es, "Puts building ?"));
    std::remove(logf.c_str());
    std::remove((flex + "LRA-Dealer-ES.csv").c_str()); S->checkMs = -100000; cyc(x, es);
    CHECK(S->src.empty() && S->top.ps.empty() && !hasT(es, "building") && hasT(es, "no MenthorQ options data"));
    for (mock::Host* h : { &gc, &es }) { mock::current = h; x->destroy(); }
    delete static_cast<OptionsProfile*>(x); std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
