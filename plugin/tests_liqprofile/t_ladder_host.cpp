// lsLiquidityColumn 1.21.0 on the mock chart: the ladder check, a market without lsIRTReader, the status lines, the order-feed clock (built with -DLQP_CLOCK=1)
// g++ -std=c++17 -DLSPERF_FAKE -DHB_FAKE -fsanitize=address,undefined -Imock -I.. t_ladder_host.cpp
#ifndef LQP_LAD_MIN
#define LQP_LAD_MIN 20
#endif
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../LiquidityColumn.cpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
static int checks = 0, fails = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static std::string get(const std::string& p) { std::ifstream f(p.c_str(), std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static const std::string ROOT = "lqladder_tmp", FX = ROOT + "/InvestorRT/rtx/lsFlexLevels";
struct Chart { mock::Host h; cppExtension* x = nullptr; unsigned long now = 0;
    LQState* S() { return static_cast<LQState*>(h.data); }
    void open(const char* sym, const char* root, const char* chart) { h.symbol = sym; h.root = root; h.chart = chart; h.seconds = 180; h.tick = 0.25f; now = (unsigned long)lqNowLocal(); const unsigned long t0 = (now / 180) * 180 - 180 * 55;
        for (int i = 0; i < 57; ++i) { mock::Bar b; b.time = t0 + (unsigned long)(i + 1) * 180; b.open = 107; b.high = 107.5f; b.low = 106.75f; b.close = 107; h.bars.push_back(b); }
        for (int i = 0; i < 40; ++i) { DEPTH_LEVEL L; L.bid = 106.75f - 0.25f * i; L.bidsize = 10; L.ask = 107.25f + 0.25f * i; L.asksize = 10; h.depth.push_back(L); }
        h.now = now; mock::current = &h; x = CreateExtension(); x->setup(); x->init(); }
    void pass() { mock::current = &h; if (S()) { S()->statusMs = -100000; S()->profMs = -100000; } x->calc(0); }
    void back(long long ms) { S()->ladMs -= ms; S()->ladAllMs -= ms; S()->ladTryMs -= ms; S()->bookMs -= ms; S()->mdMs -= ms; if (S()->noLadMs >= 0) S()->noLadMs -= ms; }   // the steady clock goes on
    void tickOn(unsigned long s) { h.now += s; }
    void close() { mock::current = &h; x->destroy(); delete x; x = nullptr; } };
static std::string line(const std::string& f, const char* k) { const std::string t = get(FX + "/" + f); const size_t a = t.find(std::string("\n") + k); return a == std::string::npos ? "" : t.substr(a + 1, t.find('\n', a + 1) - a - 1); }
static std::string post(unsigned long t, const char* sym, double px, int lots) { std::string a = "1|" + std::to_string(t) + "|0.25|" + sym + "|", b; char x[64];
    for (int i = 0; i < 40; ++i) { const double p = 106.75 - 0.25 * i, q = 107.25 + 0.25 * i; std::snprintf(x, sizeof x, "%s%.10g:%d", i ? "," : "", p, p == px ? lots : 10); a += x; std::snprintf(x, sizeof x, "%s%.10g:%d", i ? "," : "", q, q == px ? lots : 10); b += x; } return a + "|" + b; }
int main() {
    mkdir(ROOT.c_str(), 0755); for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels", "/InvestorRT/rtx/lsFlexLevels/LiqProfile" }) mkdir((ROOT + d).c_str(), 0755);
    setenv("USERPROFILE", ROOT.c_str(), 1); if (std::system("rm -rf lqladder_tmp/InvestorRT/rtx/lsFlexLevels/LiqProfile/* lqladder_tmp/InvestorRT/rtx/lsFlexLevels/LiquidityColumn*")) {}
    {   // 1. a reader posts the ladder: a 60-lot offer whose cancel never came ends after two looks
        for (const char* k : { "LRA_BK1_ES", "LRA_BK2_ES", "LRA_BKO_ES" }) bb::bbSet(k, std::string());
        Chart c; c.open("ESZ26", "ES", "l1"); mock::feed.ev.clear(); mock::feed.at = 0; const unsigned long n = c.now;
        mock::feed.push(0, 0, 109.0f, 60, n - 200, 1); mock::feed.push(0, 0, 110.0f, 70, n - 190, 2); for (int i = 0; i < 10; ++i) mock::feed.push(0, 1, 105.0f, 1, n - 20 + i, 100 + i);
        const auto put = [&](unsigned long t, int lots110) { bb::bbSet("LRA_BK2_ES", std::to_string(t) + "|"); std::string v = post(t, "ESZ26", 109.0, 65); const size_t a = v.find(",110:10"); v.replace(a, 7, ",110:" + std::to_string(lots110)); bb::bbSet("LRA_BK1_ES", v); };
        put(n - 8, 75); for (int i = 0; i < 3; ++i) c.pass(); CHECK(c.S() && c.S()->trk.live.size() == 2 && c.S()->trk.bookT > 0);
        c.back(61000); put(n - 6, 75); c.pass(); CHECK(c.S()->trk.lad.looks >= 1 && c.S()->trk.lad.there == 2); CHECK(line("LiquidityColumn.status-ES-ESZ26-180.txt", "LADDER,").find("really there 2 of 2 now,100%") != std::string::npos);
        c.back(61000); put(n - 5, 10); c.pass(); CHECK(c.S()->trk.live.size() == 2); c.back(61000); c.tickOn(0); put(n - 4, 10); c.pass(); CHECK(c.S()->trk.live.size() == 2);   // one second later: not a second look
        c.S()->trk.ladLow.begin()->second.last -= 30; c.back(61000); put(n - 3, 10); c.pass(); CHECK(c.S()->trk.live.size() == 1 && c.S()->trk.live.count(1)); const std::string s = line("LiquidityColumn.status-ES-ESZ26-180.txt", "LADDER,"); std::printf("%s\n", s.c_str()); CHECK(s.find("ended 1 orders (70 lots)") != std::string::npos && s.find("own book: not needed") != std::string::npos); CHECK(c.h.depthObjects == 0);
        c.back(61000); put(n - 60, 10); c.pass(); CHECK(c.S()->ladWhy.find("an old one") == 0); c.back(61000); bb::bbSet("LRA_BK1_ES", post(n - 2, "ESH27", 0, 0)); c.pass(); CHECK(c.S()->ladWhy == "of another contract (ESH27)"); bb::bbSet("LRA_BK1_ES", "1|x|"); c.back(61000); c.pass(); CHECK(c.S()->ladWhy == "unreadable" && c.S()->trk.live.size() == 1);
        std::string f = get(c.S()->dayPath); c.close(); f = get(FX + "/LiqProfile/ES-ESZ26-180-" + lqYmd((long long)n) + ".csv"); CHECK(f.find("\nL|") != std::string::npos && f.find("|0|110|70|") != std::string::npos);
        Chart d; d.open("ESZ26", "ES", "l1b"); mock::feed.ev.clear(); mock::feed.at = 0; for (int i = 0; i < 3; ++i) d.pass(); CHECK(d.S()->loadedBad == 0 && !d.S()->trk.segs.empty()); d.close(); }   // the new lines are read back
    {   // 2. no reader for this market (Nasdaq): after 2 minutes the column opens the book itself, once, and posts it; the opening book is read from it
        for (const char* k : { "LRA_BK1_NQ", "LRA_BK2_NQ", "LRA_BKO_NQ" }) bb::bbSet(k, std::string());
        Chart c; c.open("NQH7", "NQ", "l2"); mock::feed.ev.clear(); mock::feed.at = 0; const unsigned long n = c.now; for (int i = 0; i < 10; ++i) mock::feed.push(0, 1, 105.0f, 1, n - 20 + i, 100 + i); c.h.depth[8].bidsize = 200;   // 104.75
        for (int i = 0; i < 3; ++i) c.pass(); CHECK(c.h.depthObjects == 0 && c.S()->noLadMs >= 0); c.back(60000); c.pass(); CHECK(c.h.depthObjects == 0); c.back(70000); c.pass(); CHECK(c.h.depthObjects == 1 && c.S()->mdNote == "opened"); CHECK(get(FX + "/LiqProfile/_opening-ladder-NQ.txt").empty());
        c.back(6000); c.pass(); std::string v; CHECK(bb::bbGet("LRA_BK1_NQ", v) && v.find("|NQH7|") != std::string::npos && v.find("104.75:200") != std::string::npos); CHECK(bb::bbGet("LRA_BK2_NQ", v) && v == std::to_string(n) + "|");
        c.back(2000); c.pass(); c.pass(); CHECK(c.S()->trk.bookT > 0 && c.S()->trk.bookStacks == 1); std::printf("%s\n%s\n", line("LiquidityColumn.status-NQ-NQH7-180.txt", "OPEN_BOOK,").c_str(), line("LiquidityColumn.status-NQ-NQH7-180.txt", "LADDER,").c_str());
        // a second chart of the market leaves it to the first
        Chart d; d.open("NQH7", "NQ", "l3"); d.h.seconds = 60; mock::feed.at = 0; for (int i = 0; i < 3; ++i) d.pass(); bb::bbSet("LRA_BK1_NQ", std::string()); d.back(6000); d.pass(); d.back(200000); d.pass(); CHECK(d.h.depthObjects == 0 && d.S()->mdNote == "another chart reads it"); d.close();
        // the reader comes: ours rests
        c.tickOn(3); bb::bbSet("LRA_BK1_NQ", post(n + 1, "NQH7", 0, 0)); c.back(6000); const long long p = c.S()->mdPosts; c.pass(); CHECK(c.S()->mdPosts == p && c.S()->mdNote == "a reader posts it");
        // a disordered ladder is put in order; the price given twice is named
        bb::bbSet("LRA_BK1_NQ", std::string()); c.h.depth[3].ask = 107.25f; c.h.depth[3].asksize = 77; c.back(6000); c.pass(); CHECK(bb::bbGet("LRA_BK2_NQ", v) && v.find("|a107.25") != std::string::npos);
        // a fault inside IRT's book: stopped for the run, no crash
        c.h.depthOn = false; c.tickOn(3); c.back(6000); c.pass(); CHECK(c.S()->mdNote == "IRT gives none yet");
        c.close(); CHECK(c.h.depthObjects == 1); CHECK(!bb::bbGet("LRA_BKO_NQ", v) || v.empty()); }   // the MARKET_DEPTH is never deleted (IRT stops on it), the market is free again
    {   // 3. a guard file left by a stop of IRT: not opened again
        { std::ofstream g((FX + "/LiqProfile/_opening-ladder-NQ.txt").c_str()); g << "x"; } bb::bbSet("LRA_BK1_NQ", std::string()); Chart c; c.open("NQH7", "NQ", "l4"); mock::feed.at = 0; for (int i = 0; i < 3; ++i) c.pass(); c.back(200000); c.pass(); CHECK(c.h.depthObjects == 0 && c.S()->mdDead && c.S()->mdNote.find("not opened") == 0); c.close(); std::remove((FX + "/LiqProfile/_opening-ladder-NQ.txt").c_str()); }
    {   // 4. the walking order: no LPoc after three re-prices; the clock (LQP_CLOCK 1) hands the same events over in the same order
        Chart c; c.open("ESZ26", "ES", "l5"); bb::bbSet("LRA_BK1_ES", std::string()); mock::feed.ev.clear(); mock::feed.at = 0; const unsigned long n = c.now; mock::feed.push(0, 0, 108.0f, 1, n - 300, 5); c.pass(); c.pass();
        for (int i = 0; i < 4; ++i) mock::feed.push(i ? 1 : 0, 0, 109.0f + 0.25f * i, 40, n - 280 + 45 * i, 9);
#if LQP_CLOCK
        CHECK(c.S()->clockId > 0); { RTX_EVENT e; std::memset(&e, 0, sizeof e); e.v.timer.id = c.S()->clockId; c.x->timer(&e); } CHECK(c.S()->cq.size() == 4 && c.S()->clockEv == 4); mock::feed.push(1, 0, 110.0f, 40, n - 100, 9);
#endif
        c.pass(); CHECK(c.S()->trk.live.count(9) && c.S()->trk.live[9].walk() > (long long)n); CHECK(line("LiquidityColumn.status-ES-ESZ26-180.txt", "WALKING,").find("1 orders") != std::string::npos); std::printf("%s\n", line("LiquidityColumn.status-ES-ESZ26-180.txt", "FEED_READS,").c_str());
#if LQP_CLOCK
        CHECK(c.S()->trk.live[9].px == 110.0 && c.S()->cq.empty()); const int id = c.S()->clockId; c.close(); CHECK(!mock::timers().count(id) && lqClocks().empty());
#else
        CHECK(mock::timers().empty()); c.close();
#endif
    }
    {   // 5. soak: 4,000 passes, 400,000 orders, a ladder every pass: nothing grows
        for (const char* k : { "LRA_BK1_ES", "LRA_BK2_ES", "LRA_BKO_ES" }) bb::bbSet(k, std::string()); Chart c; c.open("ESZ26", "ES", "l6"); mock::feed.ev.clear(); mock::feed.at = 0; const unsigned long n = c.now; unsigned r = 1; size_t most = 0, buf = 0;
        for (int i = 0; i < 4000; ++i) { mock::feed.ev.clear(); mock::feed.at = 0; for (int k = 0; k < 100; ++k) { r = r * 1103515245u + 12345u; const int side = (r >> 9) & 1; mock::feed.push((unsigned char)((r >> 4) % 4), (unsigned char)side, side ? 106.75f - 0.25f * ((r >> 12) % 40) : 107.25f + 0.25f * ((r >> 12) % 40), (r >> 6) % 60, n - 4000 + i, (int)((r >> 8) % 3000)); }
            { const unsigned long t = (unsigned long)lqNowLocal() - 1; bb::bbSet("LRA_BK2_ES", std::to_string(t) + "|"); bb::bbSet("LRA_BK1_ES", post(t, "ESZ26", 116.0, 5 + i % 7)); } mock::current = &c.h; c.h.now = (unsigned long)lqNowLocal(); if (c.S()) { c.back(61000); c.S()->mdMs += 61000; c.S()->noLadMs = -1; c.S()->flushMs -= 6000; c.S()->ladRaw = 0; c.S()->trk.lad.lastT = 0; c.S()->trk.lad.off = false; for (auto& q : c.S()->trk.ladLow) q.second.last -= 60; } c.x->calc(0); most = std::max(most, c.S()->trk.live.size()); buf = std::max(buf, c.S()->buf.size()); }
        std::printf("soak: live at most %zu, lines waiting %zu, low %zu, remembered %zu, looks %lld ended %lld %s\n", most, buf, c.S()->trk.ladLow.size(), c.S()->trk.ladEnded.size(), c.S()->trk.lad.looks, (long long)c.S()->trk.lad.ended, c.S()->ladWhy.c_str()); CHECK(c.S()->trk.lad.looks > 300 && c.S()->trk.lad.ended > 100); CHECK(most < 3001 && c.S()->trk.ladLow.size() < 200 && buf < 20000 && c.S()->trk.ladEnded.size() <= lqp::LAD_KEEP && c.h.depthObjects == 0); c.close(); }
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0; }
