// t_cal2153.cpp - Price Wave 2.15.3 (host, mock SDK): the badges at a pivot keep off the Event Calendar (Rassul 2026-12-23 12:08 CT, his ES chart: the Rly badge sat on it)
//   g++ -std=c++17 -w -DLSPERF_FAKE -DHB_FAKE -I../tests_liqprofile/mock -I.. t_cal2153.cpp -o x && ./x   (from tests_sweepcob)
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <fstream>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static void load(mock::Host& h, const char* f) { std::ifstream in(f); long long t; double o, hi, l, c, v;
    while (in >> t >> o >> hi >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)hi; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; h.bars.push_back(b); } }
struct B { int l, t, r, b; unsigned c; };
static std::vector<B> badges(const mock::Host& h) { std::vector<B> o; for (const auto& d : h.draws) if (d.type == "box" && d.r - d.x > 14 && d.r - d.x < 90 && d.b - d.y >= 12 && d.b - d.y <= 48) { const unsigned c = (unsigned)d.color & 0xFFFFFF; if (c == swc::C_RLY || c == swc::C_UP || c == swc::C_DN || c == swc::C_TLPOC) o.push_back(B{ d.x, d.y, d.r, d.b, c }); } return o; }
int main() {
    setenv("TZ", "UTC", 1); tzset(); const std::string root = "cal2153_tmp"; for (const char* d : { "", "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755); setenv("USERPROFILE", root.c_str(), 1);
    int tried = 0, moved = 0, hit = 0, lost = 0, before = 0;
    for (const char* f : { "es3m_align_1211.txt", "es3m_1216day.txt", "es3m_1222.txt" }) {
        mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = std::string("c") + f; es.seconds = 180; es.tick = 0.25f; es.barW = 6; mock::current = &es; es.paneLeft = 0; es.paneTop = 0; load(es, f); if (es.bars.size() < 100) { chk(false, std::string("bars ") + f); continue; }
        es.visFrom = (int)es.bars.size() - 150; es.visTo = (int)es.bars.size() - 1; double lo = 1e9, hi = 0; for (int i = es.visFrom; i <= es.visTo; ++i) { lo = std::min(lo, (double)es.bars[(size_t)i].low); hi = std::max(hi, (double)es.bars[(size_t)i].high); }
        es.xFrom = es.visFrom; es.paneBottom = 600; es.paneRight = 1200; es.priceBase = (float)(lo - 0.12 * (hi - lo)); es.ppp = (float)(600 / (1.35 * (hi - lo))); swcTestClock = (long long)es.bars.back().time + 60;
        SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->setup(); x->init(); x->calc(0); const std::string kC = bb::key("LRA_ECR_", es.symbol, 180, es.chart); bb::bbSet(kC, std::string()); es.draws.clear(); x->calc(0); x->draw();
        const std::vector<B> A = badges(es); std::printf("  %s: %d badges\n", f, (int)A.size());
        const float pb = es.priceBase; for (const B& a0 : A) {   // the chart moved so this badge sits near the top (his picture), the calendar (228 x 56) at the pane's top over it
            es.priceBase = pb - (float)((a0.t - 40) / es.ppp); bb::bbSet(kC, std::string()); es.draws.clear(); x->draw(); const std::vector<B> A2 = badges(es);
            bb::Rect q; q.t = 2; q.b = 58; bool found = false; B a = a0; for (const B& o : A2) if (o.l == a0.l && o.r == a0.r && std::abs(o.t - 40) <= 2 && o.c == a0.c) { found = true; a = o; } if (!found) continue; ++tried; q.l = std::max(0, (a.l + a.r) / 2 - 114); q.r = q.l + 228;
            bb::bbSet(kC, bb::encBanner(1, q)); es.draws.clear(); x->draw(); const std::vector<B> N = badges(es); auto under = [&](const B& n) { return n.l < q.r && n.r > q.l && n.t < q.b && n.b > q.t; };
            if (N.size() < A2.size()) ++lost; int u0 = 0, u1 = 0; for (const B& o : A2) u0 += under(o); for (const B& n : N) u1 += under(n); before += u0; hit += u1; if (u1 < u0) ++moved; }
        es.priceBase = pb; bb::bbSet(kC, std::string());
        {   bb::Rect q; q.l = 0; q.t = 0; q.r = 1200; q.b = 600; bb::bbSet(kC, bb::encBanner(1, q)); es.draws.clear(); x->draw(); const std::vector<B> N = badges(es); bool same = N.size() == A.size(); for (size_t i = 0; same && i < A.size(); ++i) same = A[i].l == N[i].l && A[i].t == N[i].t; chk(same, std::string(f) + ": a calendar over everything changes nothing (never dropped)"); }
        bb::bbSet(kC, std::string()); es.draws.clear(); x->draw(); chk(badges(es).size() == A.size(), std::string(f) + ": no calendar: as before");
        x->destroy(); delete x; }
    std::printf("  tried %d: %d badges under the calendar before, %d now (%d charts better), lost %d\n", tried, before, hit, moved, lost); chk(tried >= 12, "enough badges"); chk(hit < before && moved * 2 > tried, "they step aside where there is room"); chk(lost == 0, "none is lost");
    std::printf("t_cal2153: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
