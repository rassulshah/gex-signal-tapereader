// tests_sr/t_onrun.cpp (SRLogic 1.2.0): stop runs outside regular hours.  Build twice: -DOLD with the 1.1.3 header for the differential run.
//   g++ -std=c++17 -I.. t_onrun.cpp -o t_new ; ./t_new          (checks)
//   ./t_new dump > new.txt ; ./t_old dump > old.txt             (the RTH decisions must be identical: see run.sh)
#include SRH
#include <cstdio>
#include <cstring>
#include <random>
#include <map>
static int fails = 0;
#define CHECK(c, m) do { if (!(c)) { ++fails; std::printf("FAIL %s\n", m); } else std::printf("ok   %s\n", m); } while (0)
static sr::Engine mk() { sr::Engine e; e.spb = 180; e.rthOpenSec = 8 * 3600 + 20 * 60; e.rthCloseSec = 12 * 3600 + 30 * 60; return e; }   // GC RTH 8:20 - 12:30 CT
static const long long DAY = 20000LL * 86400;
// quiet two-sided trade around px for n seconds from sec0 (each second: 3 small buys, 3 small sells), ids unique
static void quiet(sr::Engine& e, long long sec0, int n, long long px, unsigned long long& id) {
    for (int s = 0; s < n; ++s) for (int k = 0; k < 3; ++k) { e.onFill((sec0 + s) * 1000 + k * 100, px + (k % 2), 1, +1, id++); e.onFill((sec0 + s) * 1000 + k * 100 + 50, px, 1, -1, id++); }
}
static void burstUp(sr::Engine& e, long long tMs, long long from, int ticks, int perTick, unsigned long long& id) {
    long long t = tMs; for (int k = 0; k <= ticks; ++k) for (int j = 0; j < perTick; ++j) e.onFill(t++, from + k, 1, +1, id++);
}
static int countR(const sr::Engine& e, const char* lvl, int* gold = nullptr, int* visit = nullptr) { int n = 0; for (const std::string& j : e.journal) if (j.compare(0, 2, "R|") == 0 && j.find(std::string("|") + lvl + "|") != std::string::npos) { ++n; if (gold) *gold = j.back() - '0'; if (visit) { int id, v, sd; long long a, b, px; char nm[32]; if (std::sscanf(j.c_str(), "R|%d|%lld|%lld|%31[^|]|%lld|%d|%d", &id, &a, &b, nm, &px, &sd, &v) == 7) *visit = v; } } return n; }
static void dump() {
    std::mt19937 g(7); sr::Engine e = mk(); std::vector<sr::Level> L; const char* nm[] = { "PFH", "PDH", "ONH", "PDL", "PFL", "ONL" }; const long long px[] = { 1060, 1030, 1015, 970, 940, 985 };
    for (int i = 0; i < 6; ++i) { sr::Level l; l.name = nm[i]; l.px = px[i]; l.side = sr::Engine::sideOfName(l.name); L.push_back(l); } e.setLevels(L);
    long long p = 1000; unsigned long long id = 1; const long long s0 = DAY + 17 * 3600, s1 = DAY + 86400 + 16 * 3600;
    for (long long s = s0; s < s1; ++s) { int n = 1 + (int)(g() % 4); if (g() % 40 == 0) n += 30; const int drift = (int)(g() % 3) - 1; const bool run = g() % 300 == 0; const int dir = g() % 2 ? 1 : -1;
        for (int k = 0; k < n; ++k) { if (run) p += dir; else if (g() % 6 == 0) p += drift; if (p < 900) p = 900; if (p > 1100) p = 1100; e.onFill(s * 1000 + (long long)(g() % 1000) * 0 + k * (900 / n), p, 1 + (long long)(g() % 3), g() % 2 ? 1 : -1, g() % 5 == 0 ? id : id++); } }
    e.onFill(s1 * 1000 + 400000, p, 1, 1, id++);
    // print every decision that belongs to a run made in regular hours, with ids replaced by (time, level)
    std::map<int, std::string> key; std::map<int, bool> rth;
    for (const std::string& j : e.journal) { if (j[0] == 'B') continue; int rid = 0; std::sscanf(j.c_str() + 2, "%d", &rid);
        if (j[0] == 'R') { long long t = 0, be = 0; char n2[32]; std::sscanf(j.c_str(), "R|%d|%lld|%lld|%31[^|]", &rid, &t, &be, n2); const long long d = (t / 1000) % 86400; rth[rid] = d >= e.rthOpenSec && d < e.rthCloseSec; key[rid] = std::to_string(t) + n2; }
        if (!rth.count(rid) || !rth[rid]) continue;
        const size_t a = j.find('|', 2); std::printf("%c|%s%s\n", j[0], key[rid].c_str(), j.c_str() + a); }
}
int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "dump")) { dump(); return 0; }
    {   // 1. the GC 11-30 case in small: session opens 5:00 PM, a buy burst through PFH at 5:24 PM
        sr::Engine e = mk(); sr::Level l; l.name = "PFH"; l.px = 37128; l.side = sr::Engine::sideOfName("PFH"); e.setLevels(std::vector<sr::Level>(1, l)); unsigned long long id = 1;
        const long long s0 = DAY + 17 * 3600; quiet(e, s0, 24 * 60 + 5, 37100, id);
        burstUp(e, (s0 + 24 * 60 + 6) * 1000, 37120, 30, 6, id);            // through 37128 to 37150 inside a quarter second
        quiet(e, s0 + 24 * 60 + 8, 400, 37110, id);                          // back under the level, later candles close
        int gold = -1, visit = -1; const int n = countR(e, "PFH", &gold, &visit);
#ifdef OLD
        CHECK(n == 0, "1.1.3: the overnight crossing leaves no R line (the fault)");
#else
        CHECK(n == 1, "an overnight crossing of PFH is decided: one R line"); CHECK(gold == 1, "the burst through it is a real stop run (gold)"); CHECK(visit == 1, "it is overnight visit 1");
        bool x4 = false; for (const std::string& j : e.journal) if (j.compare(0, 2, "X|") == 0 && j.find("|4|") != std::string::npos) x4 = true; CHECK(!x4, "never thrown out as 'too early in RTH'");
#endif
    }
#ifndef OLD
    {   // 2. a quiet drift through the level overnight: decided, journalled, not gold
        sr::Engine e = mk(); sr::Level l; l.name = "ONH"; l.px = 1010; l.side = 1; e.setLevels(std::vector<sr::Level>(1, l)); unsigned long long id = 1; const long long s0 = DAY + 19 * 3600;
        quiet(e, s0, 1500, 1000, id); for (int k = 0; k < 14; ++k) quiet(e, s0 + 1500 + k * 20, 20, 1000 + k, id); quiet(e, s0 + 1800, 400, 1013, id);
        int gold = -1; CHECK(countR(e, "ONH", &gold) == 1 && gold == 0, "a slow walk through a level is recorded but is not a stop run");
    }
    {   // 3. overnight visits do not use up the regular-hours visits
        sr::Engine e = mk(); sr::Level l; l.name = "PDH"; l.px = 1010; l.side = 1; e.setLevels(std::vector<sr::Level>(1, l)); unsigned long long id = 1; long long s = DAY + 18 * 3600;
        quiet(e, s, 1200, 1000, id); s += 1200;
        for (int v = 0; v < 6; ++v) { burstUp(e, s * 1000, 1005, 10, 5, id); quiet(e, s + 2, 300, 980, id); s += 302; }      // six overnight crossings
        const int on = countR(e, "PDH"); CHECK(on == 4, "at most 4 overnight visits are decided");
        s = DAY + 86400 + 9 * 3600; quiet(e, s, 1200, 1000, id); s += 1200; burstUp(e, s * 1000, 1005, 10, 5, id); quiet(e, s + 2, 400, 1000, id);
        int visit = -1; CHECK(countR(e, "PDH", nullptr, &visit) == 5 && visit == 1, "the first regular-hours crossing is still visit 1");
    }
#endif
    std::printf(fails ? "FAILED %d\n" : "ALL PASS\n", fails); return fails ? 1 : 0;
}
