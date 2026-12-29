// t_bpoc2570.cpp - Price Wave HTF 2.57.0: each candle's POC on the 4-hour chart (Rassul 2026-12-29 15:44 CT). bp2570_ES4h.txt = real ES 4-hour candles 12-17 .. 12-24 with the volume traded at every price
// g++ -std=c++17 -w -DLSPERF_FAKE -DHB_FAKE -I../tests_liqprofile/mock -I.. t_bpoc2570.cpp -o t && ./t [dump file]
#define SWC_ZIG 1
#define SWC_HTF 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static void burn(double s) { const std::clock_t a = std::clock(); volatile double x = 0; while ((double)(std::clock() - a) / CLOCKS_PER_SEC < s) x += 1; }
int main(int ac, char** av) {
    setenv("TZ", "UTC", 1); tzset(); const std::string root = "bpoc_tmp"; for (const char* d : { "", "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels", "/InvestorRT/rtx/lsFlexLevels/SweepCob" }) mkdir((root + d).c_str(), 0755); setenv("USERPROFILE", root.c_str(), 1);
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "es4h"; es.seconds = 14400; es.tick = 0.25f; es.barW = 5; es.ppb = 22; mock::current = &es;
    std::vector<mock::Bar> R; { std::ifstream in("bp2570_ES4h.txt"); std::string l; while (std::getline(in, l)) { std::istringstream s(l); mock::Bar b; long long t; int n; double o, h, w, c; long v; s >> t >> o >> h >> w >> c >> v >> n; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)w; b.close = (float)c; b.volume = v;
        for (int i = 0; i < n; ++i) { double p; long q; s >> p >> q; b.rows.push_back(mock::Price((float)p, q / 2, q - q / 2, q)); } R.push_back(b); } } chk(R.size() >= 34, "real candles: " + std::to_string(R.size()));
    // 40 older candles without volume at price (not loaded)
    for (int i = 40; i > 0; --i) { mock::Bar b = R[0]; b.time = R[0].time - (unsigned long)i * 14400; b.rows.clear(); b.failStats = 1; const float m = 7078 + 12 * std::sin(i * .7f); b.open = m; b.close = m + 3; b.high = m + 9; b.low = m - 8; b.volume = 200000; es.bars.push_back(b); }
    for (const auto& b : R) es.bars.push_back(b);
    const int n = (int)es.bars.size(); es.visFrom = n - 19; es.visTo = n - 1; es.xFrom = es.visFrom; float lo = 1e9f, hi = 0; for (int i = es.visFrom; i < n; ++i) { lo = std::min(lo, es.bars[(size_t)i].low); hi = std::max(hi, es.bars[(size_t)i].high); }
    es.paneTop = 0; es.paneBottom = 460; es.paneRight = 620; es.scaleLeft = 600; es.ppp = 380.f / (hi - lo); es.priceBase = lo - 40 / es.ppp;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false); chk(S != nullptr, "state"); for (int i = 0; i < 4; ++i) { x->calc(0); x->draw(); } es.draws.clear(); x->draw();
    chk((int)S->E.B.size() + (S->haveForm ? 1 : 0) + S->off == n, "every candle is known");
    int have = 0, bad = 0; for (size_t j = 0; j < S->bp.size(); ++j) { const mock::Bar& b = es.bars[j + (size_t)S->off]; double want = 0; long best = -1; for (const auto& p : b.rows) if (p.total > best) { best = p.total; want = p.price; } if (b.failStats) want = 0; if (S->bp[j] > 0) ++have; if (std::fabs((double)S->bp[j] - want) > 1e-6) ++bad; }
    chk(have >= (int)R.size() - 1 && bad == 0, "each closed candle's POC = its biggest price: " + std::to_string(have) + ", wrong " + std::to_string(bad)); chk(!S->haveForm || S->bpForm > 0, "the running candle's too");
    // the dashes on the screen: read from the layout itself, and that the drawing has them
    int lines = 0; { std::vector<std::pair<int,int> > mv; int a = 0, b = 0; for (const auto& d : es.draws) { if (d.type == "move") { a = d.x; b = d.y; } if (d.type == "line" && d.y == b && std::abs(std::abs(d.x - a) - 22) <= 1 && d.pen == 0x00FFFFFF && d.penW <= 1) ++lines; } }
    chk(lines == 19, "19 candles on the screen = 19 white dashes, one candle wide: " + std::to_string(lines));
    if (ac > 1) { std::ofstream o(av[1]); for (const auto& d : es.draws) { char q[64]; std::snprintf(q, sizeof q, "%s\t%d\t%d\t%d\t%d\t%06X\t%d\t", d.type.c_str(), d.x, d.y, d.r, d.b, (unsigned)d.color, d.fsize); o << q << d.text; std::snprintf(q, sizeof q, "\t%06X\t%d\n", (unsigned)d.pen, d.penW); o << q; }
        std::ofstream k((std::string(av[1]) + ".bars").c_str()); for (int i = es.visFrom; i < n; ++i) { cppExtension::PNT a, b, c, e; a.set(i, es.bars[(size_t)i].open, cppExtension::kBarCenter); b.set(i, es.bars[(size_t)i].high, cppExtension::kBarCenter); c.set(i, es.bars[(size_t)i].low, cppExtension::kBarCenter); e.set(i, es.bars[(size_t)i].close, cppExtension::kBarCenter); k << a.h << " " << a.v << " " << b.v << " " << c.v << " " << e.v << " " << es.bars[(size_t)i].time << "\n"; } }
    // a 60-minute chart of the same build: none
    { mock::Host h1 = es; h1.seconds = 3600; h1.chart = "es1h"; h1.data = NULL; h1.draws.clear(); mock::current = &h1; SWC_CLASS* y = static_cast<SWC_CLASS*>(CreateExtension()); y->calc(0); y->draw(); SWState* T = y->slot_.get(y, false); chk(T && T->bp.empty(), "under 3 hours: none"); y->destroy(); delete y; mock::current = &es; }
    x->destroy(); delete x; std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
