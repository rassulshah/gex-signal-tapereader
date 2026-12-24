// t_sort2190: the strip's order by trend (CobBoxLogic 1.22.0, Rassul 2026-12-24 17:06 CT "3 green chips on the left and 3 red chips on the right"). g++ -std=c++17 -I.. t_sort2190.cpp
#include "../CobBoxLogic.h"
#include <cstdio>
#include <random>
using namespace cbx; static int bad = 0, n = 0; static void chk(bool b, const std::string& w) { ++n; if (!b) { ++bad; std::printf("FAIL %s\n", w.c_str()); } }
struct M { const char* m; int d, h, q; double rs; bool al, has; };
static std::vector<RsChip> line(const std::vector<M>& v, long long now) { std::vector<Line> L; for (const M& m : v) { if (!m.has) continue; Line l; l.mkt = m.m; l.now = now; l.sess = sessionStart(m.m, now); l.rs = m.rs; l.hasRs = true; l.al.ok = m.al; l.al.d = m.d; l.al.h3 = m.h; l.al.m3 = m.q; L.push_back(l); } return rsLine(L, now); }
static std::string order(const std::vector<RsChip>& r) { std::string s; for (const RsChip& c : r) s += (s.empty() ? "" : " ") + c.pre; return s; }
int main() {
    const long long now = 20811LL * 86400 + 9 * 3600 + 45 * 60; const std::vector<const char*> K(std::begin(ORDER), std::end(ORDER));
    // today's chips at 9:45 AM, RS the other way round
    { const std::vector<RsChip> r = line({ { "ES", 1, 1, 1, -.3, true, true }, { "NQ", 1, 1, 1, -.5, true, true }, { "EU", 1, 1, 0, .1, true, true }, { "HG", 1, 1, -1, .2, true, true }, { "GC", 1, 0, -1, .3, true, true }, { "NG", 0, 0, 0, .9, true, true }, { "CL", -1, -1, -1, 1.2, true, true } }, now); std::printf("  %s\n", order(r).c_str());
      chk(order(r) == "ES NQ 6E HG GC NG CL" || order(r) == "ES NQ EU HG GC NG CL", "today: " + order(r)); chk(r.front().post == "#6" && r.back().post == "#1" && r.back().dir == 1 && r.back().top, "the RS row keeps its own rank and leader"); }
    // confluence first, then the daily chip, the 4-hour, the 30-minute, then RS
    { const std::vector<RsChip> r = line({ { "ES", -1, 1, 1, 0, true, true }, { "NQ", 1, 0, 0, 0, true, true }, { "CL", 0, 1, 0, 0, true, true }, { "GC", 1, 1, -1, 0, true, true }, { "HG", 0, 0, 1, 0, true, true }, { "NG", -1, -1, 1, 0, true, true }, { "EU", -1, -1, -1, 0, true, true } }, now); const std::string o = order(r); chk(o.find(label("GC") + " " + label("NQ") + " " + label("CL") + " " + label("HG") + " " + label("ES") + " " + label("NG") + " " + label("EU")) == 0, "ties: " + o); }
    // no chips at all, or a market that is not there: between the green and the red, never an edge
    { const std::vector<RsChip> r = line({ { "ES", 1, 1, 1, 0, true, true }, { "NQ", 1, 1, 1, 5, false, true }, { "CL", -1, -1, -1, 2, true, true } }, now); const std::string o = order(r); chk(r.size() == K.size() && r.front().pre == label("ES") && r.back().pre == label("CL"), "missing: " + o); }
    std::mt19937 g(5); for (int rep = 0; rep < 3000; ++rep) { std::vector<M> v; for (const char* m : K) v.push_back(M{ m, (int)(g() % 3) - 1, (int)(g() % 3) - 1, (int)(g() % 3) - 1, ((int)(g() % 200) - 100) / 100.0, g() % 8 != 0, g() % 8 != 0 }); const std::vector<RsChip> r = line(v, now);
        chk(r.size() == K.size(), "all there"); for (size_t i = 1; i < r.size(); ++i) { const auto s = [](const RsChip& c) { return c.al.ok ? c.al.d + c.al.h3 + c.al.m3 : 0; }; chk(s(r[i - 1]) >= s(r[i]), "count"); chk(trendKey(r[i - 1]) > trendKey(r[i]) || r[i - 1].score >= r[i].score, "ties by RS"); }
        std::vector<int> rk; for (const RsChip& c : r) if (!c.none) rk.push_back(std::atoi(c.post.c_str() + 1)); std::sort(rk.begin(), rk.end()); for (size_t i = 0; i < rk.size(); ++i) chk(rk[i] == (int)i + 1, "ranks 1..n once each"); }
    std::printf("PASS %d pass, %d fail\n", n - bad, bad); return bad ? 1 : 0; }
