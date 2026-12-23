// t_feed.cpp - lsOptionsProfile 3.1.4 owFeed: the live trades file is read again only when it changed, and a rewrite in the second it was read in is not missed.
// g++ -std=c++17 -DLSPERF_FAKE -w -Imock -I.. t_feed.cpp ; run from tests_optprofile
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../OptionsProfile.cpp"
#include <cstdio>
#include <sys/stat.h>
#include <utime.h>
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %d %s\n", __LINE__, #c); } } while (0)
static std::string p;
static void put(int sold, std::time_t mt) { std::ofstream f(p.c_str(), std::ios::binary | std::ios::trunc); f << "MKT|ES\nSESS|2026-12-23\nSTATE|live\nSEEN|1798022810\nUND|ESH7\nPX|7397\nLEGS|1\nLK|7380,7385\nLOP|1798022590|10,20\nLOC|1798022590|10,20\nLM|1798022760|0:5:0:" << sold << ":0:0:0:5:0:0:0:0:0\nEND|11\n"; f.close(); utimbuf u; u.actime = u.modtime = mt; utime(p.c_str(), &u); }
int main()
{
    char d[] = "/tmp/opffeedXXXXXX"; if (!mkdtemp(d)) return 2; setenv("USERPROFILE", d, 1); std::string x = d; for (const char* q : { "/InvestorRT", "/rtx", "/lsFlexLevels" }) { x += q; mkdir(x.c_str(), 0700); } p = opfFlexDir() + "LRA-OptLive-ES.csv";
    CHECK(!owFeed("ES", 1000).F);
    std::time_t n = std::time(nullptr); while (std::time(nullptr) == n) {} n = std::time(nullptr);          // the start of a second
    put(40, n); { const OWFeed& q = owFeed("ES", 4000); CHECK(q.F && q.F->m[0].c[0].v[2] == 40 && q.loads == 1 && !q.sure); }
    put(70, n); { const OWFeed& q = owFeed("ES", 5000); CHECK(q.loads == 1); }                              // looked at every 2 s
    { const OWFeed& q = owFeed("ES", 6500); CHECK(q.loads == 2 && q.F->m[0].c[0].v[2] == 70); }             // same size, same second: read again (3.1.3 kept the 40)
    put(70, n - 5); { const OWFeed& q = owFeed("ES", 9000); CHECK(q.loads == 3 && q.sure); }
    for (int i = 0; i < 50; ++i) owFeed("ES", 12000 + i * 2500); CHECK(owFeed("ES", 200000).loads == 3);    // unchanged: never again
    put(9, n - 3); { std::ofstream f(p.c_str(), std::ios::app); f << "x"; } { const OWFeed& q = owFeed("ES", 210000); CHECK(q.F && q.F->m[0].c[0].v[2] == 70 && q.loads == 3); }   // broken: the last good copy
    std::remove(p.c_str()); { const OWFeed& q = owFeed("ES", 220000); CHECK(q.F && q.loads == 3); }
    {   // (ReinforceLogic 1.0.2) damaged files, a bad price
        const std::string h = "MKT|ES\nSESS|2026-12-23\nSTATE|live\nSEEN|1798022810\nPX|7397\n", k = "LK|7380,7385\n", m = "LM|1798022760|1:5:0:9:0:0:0:5:0:0:0:0:0\n"; auto F = [](const std::string& t) { long long n = 0; for (char c : t) n += c == '\n'; return rfl::parse(t + "END|" + std::to_string(n)); };
        CHECK(F(h + k + "LOP|1798022590|10,20\nLOC|1798022590|10,20\n" + m).ok); CHECK(F(h + k + "LOP|1798022590|10,20\nLOC|1798022500|10,20\n" + m).why == "open interest of two times");
        CHECK(F(h + k + m + "LK|7380\n").why == "two strike rows"); CHECK(F(h + k + m).ok && !F(h + k + m).oiOk);
        const rfl::Feed G = F(h + k + "LOP|1798022590|10,20\nLOC|1798022590|10,20\n" + m); rfl::Wave w; w.dir = 1; w.org = 7370; w.ext = 7400; w.tExt = 1798022700; CHECK(rfl::at(G, w, 1798022880, 7386, 100).ok && !rfl::at(G, w, 1798022880, INFINITY, 100).ok && !rfl::at(G, w, 1798022880, NAN, 100).ok); }
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails;
}
