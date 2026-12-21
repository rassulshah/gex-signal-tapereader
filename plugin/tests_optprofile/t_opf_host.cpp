// t_opf_host.cpp -- lsOptionsProfile 2.1.0 on the mock SDK (tests_liqprofile's mock): the host side of the review fixes - every stream file
// listed by its write time and only the fresh ones opened (C1: 8 stale files of other expiries + the live board), the reader's flow file
// read as it grows / re-read when replaced, the read refreshed from draw with no calc, the column under the Event Calendar box, texts that
// fit (trimmed by width), the status file.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-unknown-pragmas -Wno-delete-non-virtual-dtor
//     -Imock -I.. -I<plugin> t_opf_host.cpp ; run from tests_optprofile
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../OptionsProfile.cpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <utime.h>
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static std::string get(const std::string& p) { std::ifstream f(p.c_str(), std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static void put(const std::string& p, const std::string& t) { std::ofstream f(p.c_str(), std::ios::binary | std::ios::trunc); f << t; }
static void age(const std::string& p, long secs) { struct utimbuf u; u.actime = u.modtime = std::time(nullptr) - secs; utime(p.c_str(), &u); }
static std::string stamp(std::time_t t) { struct tm lt; localtime_r(&t, &lt); char b[32]; std::strftime(b, sizeof b, "%Y-%m-%d %H:%M:%S", &lt); return b; }
static const mock::Draw* textAt(const mock::Host& H, const std::string& t) { for (const mock::Draw& d : H.draws) if (d.type == "text" && d.text == t) return &d; return nullptr; }
static void cyc(cppExtension* x, mock::Host& H) { mock::current = &H; H.draws.clear(); x->calc(0); x->draw(); }
// the GC fixture with its W / U lines moved to `t` (fresh)
static std::string freshStream(const std::string& fx, std::time_t t)
{
    std::string s = get(fx), o; std::istringstream in(s); std::string ln;
    while (std::getline(in, ln)) { if (!ln.empty() && ln.back() == '\r') ln.pop_back();
        if (ln.compare(0, 2, "W,") == 0) ln = "W," + stamp(t) + ",GC-options-test.xlsx|Options_Board-Full";
        else if (ln.compare(0, 2, "U,") == 0) { std::vector<std::string> f = ofl::split(ln, ','); f[10] = stamp(t - 1); f[12] = "Open"; ln.clear(); for (size_t i = 0; i < f.size(); ++i) ln += (i ? "," : "") + f[i]; }
        o += ln + "\r\n"; }
    return o;
}
int main()
{
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "opfhost_tmp"; mkdir(root.c_str(), 0755);
    for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    const std::string flex = root + "/InvestorRT/rtx/lsFlexLevels/";
    const std::time_t now = std::time(nullptr);
    // the live board (fresh) + 8 stale stream files of other GC expiries, alphabetically BEFORE it (C1: a week of daily expiries)
    const char* old[] = { "G1MZ6", "G1RZ6", "G1TZ6", "G1WZ6", "G2MZ6", "G2RZ6", "G2TZ6", "G2WZ6" };
    for (const char* o : old) { const std::string p = flex + "LRA-OptStream-GC-" + o + ".csv"; put(p, get("fx/LRA-OptStream-GC-G3MZ6.csv")); age(p, 3 * 86400); }
    const std::string live = "LRA-OptStream-GC-G3MZ6.csv";
    put(flex + live, freshStream("fx/LRA-OptStream-GC-G3MZ6.csv", now));
    int ny = 0; const long long nk = opfNowKey(ny);
    const std::string flowN = ofl::flowName(live, nk), flowP = flex + flowN;
    const std::string fx = get("fx/LRA-OptFlow-GC-G3MZ6-20261221.csv");
    put(flowP, fx);
    // the chart: 60 three-minute bars to now, an up wave 3660 -> 3690 (extreme 10 bars ago)
    mock::Host gc; gc.symbol = "GCG7"; gc.root = "GC"; gc.chart = "gc3"; gc.seconds = 180; gc.tick = 0.1f; gc.priceBase = 3600; gc.ppp = 5; gc.paneBottom = 900;
    const unsigned long t0 = (unsigned long)now - 180 * 59;
    for (int i = 0; i < 60; ++i) { mock::Bar b; b.time = t0 + (unsigned long)i * 180; b.open = 3680; b.high = 3682; b.low = 3678; b.close = 3681; gc.bars.push_back(b); }
    gc.bars[40].low = 3660; gc.bars[50].high = 3690;
    mock::current = &gc;
    bb::bbSet(bb::key("LRA_PBX_", gc.symbol, gc.seconds, gc.chart), std::to_string(opfNowMs()) + "|1,3660,3690," + std::to_string(gc.bars[50].time) + ",x");
    cppExtension* x = CreateExtension(); x->setup(); x->init();
    cyc(x, gc); cyc(x, gc);
    OPState* S = static_cast<OptionsProfile*>(x)->slot_.get(x, false);
    CHECK(S != nullptr);
    if (!S) return 1;
    std::printf("  files %d opened %d stream %s | read [%s] [%s] [%s] [%s] | flow %s T %zu used %lld\n", S->streamFiles, S->streamOpened, S->streamName.c_str(),
        S->read.status.c_str(), S->read.iv.text.c_str(), S->read.key.text.c_str(), S->read.near.text.c_str(), S->flow.why.c_str(), S->flow.tLines, S->flow.used);
    // [C1] 9 files listed, only the fresh one opened, and it is followed
    CHECK(S->streamFiles == 9 && S->streamOpened == 1 && S->streamName == live);
    CHECK(S->snap.ok && S->read.ready && S->read.status == "Ready \xB7 live 1s");
    // the reader's flow file read whole: 3 trades (7 sold, 4 bought)
    CHECK(S->flow.name == flowN && S->flow.used == (long long)fx.size() && S->flow.tLines == 3 && S->flow.sold == 7 && S->flow.bought == 4);
    // [growing] the reader appends 2 lines (one torn): only the whole one is read; the rest when it is finished
    { std::ofstream f(flowP.c_str(), std::ios::binary | std::ios::app); f << "T," << stamp(now) << ",3685,P,20,S,14.2,14.2,15.1\r\nT," << stamp(now) << ",3685,P,"; }
    S->streamMs = -100000; cyc(x, gc);
    CHECK(S->flow.tLines == 4 && S->flow.sold == 27);
    { std::ofstream f(flowP.c_str(), std::ios::binary | std::ios::app); f << "5,B,15.1,14.2,15.1\r\n"; }
    S->streamMs = -100000; cyc(x, gc);
    CHECK(S->flow.tLines == 5 && S->flow.bought == 9 && S->flow.bad == 0);
    // [replaced] a shorter file (the reader restarted the session file): read again from the start
    put(flowP, fx); S->streamMs = -100000; cyc(x, gc); S->streamMs = -100000; cyc(x, gc);
    CHECK(S->flowReadFail >= 1 && S->flow.tLines == 3 && S->flow.sold == 7);
    // [draw without calc] no ticks: draw refreshes the stream (2 s+ old) - a stream file gone stale shows "OptStream off" without any calc
    put(flex + live, freshStream("fx/LRA-OptStream-GC-G3MZ6.csv", now - 60)); age(flex + live, 60);
    S->streamMs = opfNowMs() - 5000; mock::current = &gc; gc.draws.clear(); x->draw();
    std::printf("  draw only: [%s] opened %d\n", S->read.status.c_str(), S->streamOpened);
    CHECK(S->read.status == "OptStream off - start it" && textAt(gc, "OptStream off - start it"));
    put(flex + live, freshStream("fx/LRA-OptStream-GC-G3MZ6.csv", std::time(nullptr)));
    S->streamMs = -100000; cyc(x, gc);
    CHECK(S->read.ready);
    // [fit] every text of the read within its width (mock: 6 px a character): the lines at most COL_W - 8, the status COL_W - 23
    {   bool ok = true; for (const mock::Draw& d : gc.draws) if (d.type == "text" && (d.text.compare(0, 4, "Puts") == 0 || d.text.compare(0, 5, "Calls") == 0 || d.text.compare(0, 2, "IV") == 0))
            if ((int)d.text.size() * 6 > olp::COL_W - 8) ok = false;
        CHECK(ok); }
    {   OptionsProfile* P = static_cast<OptionsProfile*>(x); mock::current = &gc;
        CHECK(P->fit("Calls bought 2.1x", 10, false, 182) == "Calls bought 2.1x");
        CHECK(P->fit("Calls bought 9.9x+ \xB7 Building ?", 10, false, 182) == "Calls bought 9.9x+ Building ?");   // 31 chars x 6 = 186 > 182; 29 without the dot fits
        { const std::string t2 = P->fit("Puts bought 1.2k v 0 \xB7 Building ?", 10, false, 182); CHECK((int)t2.size() * 6 <= 182 && t2.substr(t2.size() - 2) == ".."); }   // still too wide: cut
        const std::string t = P->fit("Event contracts - pick an option tab and more", 10, true, 167); CHECK((int)t.size() * 6 <= 167 && t.size() > 4 && t.substr(t.size() - 2) == ".."); }
    // [calendar] the Event Calendar's box at the top-left (0,0)-(260,84): the header starts under it
    {   gc.draws.clear(); bb::Rect r; r.l = 0; r.t = 0; r.r = 260; r.b = 84; bb::bbSet(bb::key("LRA_ECR_", gc.symbol, gc.seconds, gc.chart), bb::encBanner(opfNowMs(), r));
        mock::current = &gc; x->draw(); const mock::Draw* o = textAt(gc, "Options");
        CHECK(S->ecBottom == 86 && o && o->y > 86);
        bb::bbSet(bb::key("LRA_ECR_", gc.symbol, gc.seconds, gc.chart), std::string()); gc.draws.clear(); x->draw(); o = textAt(gc, "Options");
        CHECK(S->ecBottom == 0 && o && o->y < 60); }
    // [status] STREAM / FLOW / READ lines
    S->statusMs = -100000; mock::current = &gc; x->calc(0);
    {   std::string sy = gc.symbol; const std::string st = get(flex + "OptionsProfile.status-GC-180-" + sy + ".txt");
        CHECK(st.find("VERSION,lsOptionsProfile 2.1.0,OptLeftLogic 1.2.0") == 0);
        CHECK(st.find("STREAM,2.1.0 OptFlowLogic 1.1.0,files 9 (opened 1)," + live) != std::string::npos);
        CHECK(st.find("FLOW," + flowP + ",ok,read ") != std::string::npos && st.find(",T 3 (sold 7, bought 4") != std::string::npos);
        CHECK(st.find("READ,Ready \xB7 live 1s | ") != std::string::npos); }
    // [series flip] the Tuesday board appears fresh too: the followed Monday board stays (no flip, no re-read)
    {   const std::string tue = flex + "LRA-OptStream-GC-G4TZ6.csv"; std::string t = freshStream("fx/LRA-OptStream-GC-G3MZ6.csv", std::time(nullptr));
        size_t p = 0; while ((p = t.find("G3MZ6", p)) != std::string::npos) { t.replace(p, 5, "G4TZ6"); p += 5; }
        put(tue, t); const long long used = S->flow.used; S->streamMs = -100000; cyc(x, gc);
        CHECK(S->streamFiles == 10 && S->streamOpened == 2 && S->streamName == live && S->flow.used == used); }
    mock::current = &gc; x->destroy(); delete static_cast<OptionsProfile*>(x);
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails);
    return fails ? 1 : 0;
}
