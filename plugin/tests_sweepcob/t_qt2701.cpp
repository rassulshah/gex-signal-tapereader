// t_qt2701.cpp - Price Wave 2.70.1 (Rassul 2026-12-31 17:46 CT "poc and lpoc are always part of the bpoc and thbpoc should be displayed for the rly"): a restart in a SHUT market. Real ES 3-minute candles (ez2700_ES.txt, to Dec 31 2:27 PM; the volume at each
// price made up from the candle), not loaded when the chart opens; then no update any more, only draws: every wave's profile is there, the easier Rly's too, with its POC line and its italic badge
// g++ -std=c++17 -w -DLSPERF_FAKE -DHB_FAKE -I../tests_liqprofile/mock -I.. t_qt2701.cpp -o t && ./t
#define SWC_ZIG 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <thread>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) { ++np; std::printf("PASS %s\n", m.c_str()); } else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
int main() {
    setenv("TZ", "UTC", 1); tzset(); const std::string root = "qt_tmp"; for (const char* d : { "", "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels", "/InvestorRT/rtx/lsFlexLevels/SweepCob" }) mkdir((root + d).c_str(), 0755); setenv("USERPROFILE", root.c_str(), 1);
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "esq"; es.seconds = 180; es.tick = 0.25f; es.barW = 5; es.ppb = 10; mock::current = &es;
    { std::ifstream in("ez2700_ES.txt"); std::string l; while (std::getline(in, l)) { std::istringstream s(l); mock::Bar b; long long t; double o, h, w, c, v; s >> t >> o >> h >> w >> c >> v; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)w; b.close = (float)c; b.volume = (long)v; b.failStats = 1; es.bars.push_back(b); } }
    const int n = (int)es.bars.size(); chk(n > 5000, "candles " + std::to_string(n)); es.visFrom = n - 60; es.visTo = n - 1; es.xFrom = es.visFrom; float lo = 1e9f, hi = 0; for (int i = es.visFrom; i < n; ++i) { lo = std::min(lo, es.bars[(size_t)i].low); hi = std::max(hi, es.bars[(size_t)i].high); }
    es.paneTop = 0; es.paneBottom = 700; es.paneRight = 700; es.scaleLeft = 680; es.ppp = 420.f / (hi - lo); es.priceBase = lo - 140 / es.ppp;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false); chk(S != nullptr, "state"); if (!S) return 1; x->draw();
    int ok = 0; for (const auto& q : S->wpAll) ok += q.second.ok; chk(S->wpAll.size() > 100 && ok == 0, "the chart opens, no volume yet: " + std::to_string(S->wpAll.size()) + " waves, " + std::to_string(ok) + " profiles");
    for (mock::Bar& b : es.bars) { b.failStats = 0; b.rows.clear(); const int k = (int)std::lround((b.high - b.low) / 0.25f) + 1; for (int i = 0; i < k; ++i) { const double p = b.low + i * 0.25; const long q = 10 + (std::fabs(p - (b.open + b.close) / 2) < 0.5 ? 60 : 0); b.rows.push_back(mock::Price((float)p, q / 2, q - q / 2, q)); } }   // the history is loaded now; the market is shut: no calc any more
    x->draw(); std::this_thread::sleep_for(std::chrono::milliseconds(5200)); x->draw(); es.draws.clear(); x->draw(); ok = 0; int bad = 0; for (const auto& q : S->wpAll) { ok += q.second.ok; bad += !(q.second.pocPx > 0); }
    const std::vector<int> K = swc::blockWaves(S->vOk ? S->V : S->E); chk(ok == (int)K.size() && ok > 100 && !bad, "only drawn, 5 s later: " + std::to_string(ok) + " of " + std::to_string(K.size()) + " profiles, each with its POC");
    const swc::Engine& V = S->vOk ? S->V : S->E; bool ez = false; for (const swc::Wave& w : V.W) if (w.rlyE && V.B[(size_t)w.s].t == 1798675200LL + 13 * 3600) { const auto it = S->wpAll.find(V.B[(size_t)w.s].t); ez = it != S->wpAll.end() && it->second.ok && it->second.pocPx > 0; } chk(ez, "the 1:00 - 1:09 PM easier Rly has its block profile and POC");
    int it = 0, lv = 0; for (const auto& d : es.draws) { if (d.type == "text" && d.text == "Rly") ++it; if (d.type == "text" && d.text == "PhrH") ++lv; } chk(it >= 1 && lv >= 1, "drawn: " + std::to_string(it) + " Rly, " + std::to_string(lv) + " PhrH");
    const long long c0 = S->wpDrawN; for (int i = 0; i < 50; ++i) x->draw(); chk(S->wpDrawN == c0, "nothing missing: not read again");
    x->destroy(); delete x; std::printf("%d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
