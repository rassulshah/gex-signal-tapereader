// t_marks.cpp -- lsStopSpikeMarks 1.1.0 on the mock host: SR / SRc over the right candle (red over a high, green under a low), c on the
// confirming candle, nothing for a failed (X) decision, state created in calc only (draw before calc draws nothing, no leak).
#include "StopSpikeMarks.cpp"
#include <cstdio>
namespace mock { Host* current = nullptr; Feed feed; }
namespace pc { int test_cx = 0, test_cy = 0; bool test_ok = false; }
#include <unistd.h>
static int fails = 0, passes = 0;
#define CHECK(c, m) do { if (c) ++passes; else { ++fails; std::printf("FAIL %d %s\n", __LINE__, std::string(m).c_str()); } } while (0)
int main() {
    char tmpl[] = "/tmp/smXXXXXX"; const char* tmp = mkdtemp(tmpl); setenv("USERPROFILE", tmp, 1);
    const std::string flex = std::string(tmp) + "\\InvestorRT\\rtx\\lsFlexLevels"; ssh::makeDir(std::string(tmp) + "\\InvestorRT"); ssh::makeDir(std::string(tmp) + "\\InvestorRT\\rtx"); ssh::makeDir(flex); ssh::makeDir(ssh::journalDir(flex));
    mock::Host h; mock::current = &h; h.tick = 0.1f; h.seconds = 180; h.root = "GC"; h.symbol = "GCZ6"; h.paneTop = 0; h.paneBottom = 600; h.paneRight = 3000; h.barW = 10; h.priceBase = 3600;
    const long long d0 = 20000LL * 86400; std::vector<long long> ends;
    for (int i = 0; i < 60; ++i) { mock::Bar b; b.time = (unsigned long)(d0 + 7 * 3600 + 180 * (i + 1)); b.open = 3650 + i * 0.1f; b.close = b.open + 0.5f; b.high = b.close + 1; b.low = b.open - 1; h.bars.push_back(b); ends.push_back((long long)b.time); }
    struct tm m0; time_t tt = (time_t)ends.back(); gmtime_r(&tt, &m0);
    const std::string path = ssh::journalPath(flex, "GC", 180, ssh::sessionOf(m0));
    { std::ofstream f(path.c_str(), std::ios::binary); f << "H|0.1|1.0.0\n";
      sspk::Call a; a.side = 1; a.srEnd = ends[20]; a.tb = 1; a.confEnd = ends[21]; a.lvl = "ONH"; f << sspk::callLine(a) << "\n";
      sspk::Call b; b.side = -1; b.srEnd = ends[40]; b.tb = 0; b.confEnd = ends[40]; b.lvl = "ONL"; f << sspk::callLine(b) << "\n";
      sspk::Call x; x.side = 1; x.srEnd = ends[50]; x.tb = -1; x.lvl = "PDH"; f << sspk::callLine(x) << "\n"; }
    StopSpikeMarks* p = static_cast<StopSpikeMarks*>(CreateExtension()); p->setup();
    h.visFrom = 0; h.visTo = 59; h.draws.clear(); p->draw();
    CHECK(h.draws.empty(), "draw before calc: no state, nothing drawn");
    p->calc(0); h.draws.clear(); p->draw();
    int sr = 0, src = 0, c = 0, other = 0; bool srOk = false, srcOk = false, cOk = false;
    for (auto& d : h.draws) { if (d.type != "text") continue;
        cppExtension::PNT q;
        if (d.text == "SR") { ++sr; q.set(20, h.bars[20].high); srOk = d.color == ssh::C_RED && d.y < q.v && d.x <= q.h && d.r >= q.h; }
        else if (d.text == "SRc") { ++src; q.set(40, h.bars[40].low); srcOk = d.color == ssh::C_GREEN && d.y > q.v && d.x <= q.h && d.r >= q.h; }
        else if (d.text == "c") { ++c; q.set(21, h.bars[21].high); cOk = d.color == ssh::C_RED && d.y < q.v && d.x <= q.h && d.r >= q.h; }
        else ++other; }
    CHECK(sr == 1 && srOk, "SR in red over the high of the stop-run candle");
    CHECK(c == 1 && cOk, "c in red over the confirming candle");
    CHECK(src == 1 && srcOk, "SRc in green under the low of a candle that confirmed itself");
    CHECK(other == 0, "nothing for the failed decision, nothing else drawn");
    p->destroy(); p->~StopSpikeMarks(); ::operator delete(p);
    std::printf("%d passed, %d failed\n", passes, fails); return fails ? 1 : 0;
}
