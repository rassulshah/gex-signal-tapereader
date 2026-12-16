// t_gateh2000.cpp - Price Wave HTF 2.0.0 (host): each closed 3-hour candle's colour kept (stH = closedMa at each candle = the slow live-view colour),
// the daily colour (its own days; lsPriceWaveDaily's post when fresh), the gate: a signal shows when the daily and its candle's colour agree and it
// points their way (Rassul 2026-12-15 20:13 CT, form "3-hour chart vs daily"); his ES 3-hour candles Dec 1-15.
#define SWC_ZIG 1
#define SWC_HTF 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <set>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static void load(mock::Host& h, const char* f) { std::ifstream in(f); long long t; double o, hi, l, c, v;
    while (in >> t >> o >> hi >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)hi; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; h.bars.push_back(b); } }
int main() {
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "gateh_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    const std::string kD = bb::key("LRA_PWR_", "ES", 86400, std::string());
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "es3h"; es.seconds = 10800; es.tick = 0.25f; es.barW = 12; es.priceBase = 6900.0f; mock::current = &es;
    load(es, "htf_es3h_1215.txt"); es.visFrom = 0; es.visTo = (int)es.bars.size() - 1; swcTestClock = (long long)es.bars.back().time + 1200;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false);
    {   bool same = S && S->stH.size() == S->E.B.size(); swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, 10800);
        for (size_t i = 0; same && i < S->E.B.size(); ++i) { E.addBar(S->E.B[i]); if (S->stH[i].first != S->E.B[i].t || S->stH[i].second != swc::lastMaState(swc::liveView(E, nullptr))) same = false; }
        chk(same, "each closed 3-hour candle's colour kept (= the live-view colour at its close)"); }
    chk(S->tlOk && !S->alC.tlD.empty(), "its own days walked (" + std::to_string(S->alC.tlD.size()) + " after the warm-up)");
    { size_t j = 0; bool ok = true; for (const aln::Ov& o : swc::alOverrides(S->E.B, S->alC.cD, true)) { const int b = o.key >= aln::sess(S->formBar.t) ? S->hD : aln::before(S->hisDv, o.key); if (b != o.col) { if (j >= S->ovDv.size() || !(S->ovDv[j] == o)) ok = false; ++j; } } chk(ok && j == S->ovDv.size(), "(2.0.5) the days' overrides from its own 3-hour closes (" + std::to_string(S->ovDv.size()) + ")"); }
    {   // the daily chart posts green: today's signals only where the candle closed green and point up
        bb::bbSet(kD, std::to_string(swcSteady()) + "|1|425"); S->alMs = -100000; x->calc(0); chk(S->hD == 1, "lsPriceWaveDaily's colour used for today");
        bb::bbSet(kD, std::to_string(swcSteady()) + "|0|425"); S->alMs = -100000; x->calc(0); chk(S->hD == 0, "a grey daily");
        // today's Rly / Cob badges: none with a grey daily; with a green daily the ones on candles that closed green and point up (their own colour)
        const std::set<std::string> names = { "Cob", "Rly" };
        auto drawn = [&]() { es.draws.clear(); x->draw(); int c = 0; for (const auto& d : es.draws) if (d.type == "text" && names.count(d.text)) ++c; return c; };
        const long long sNow = aln::sess(S->formBar.t); const swc::Engine& T = S->vOk ? S->V : S->E;
        auto colourAt = [&](long long t) { for (const auto& p : S->stH) if (p.first == t) return p.second; return S->stH.empty() ? 0 : (t > S->stH.back().first ? S->stH.back().second : 0); };
        // (2.0.9 review M2) today's badges for a daily colour dc: a Rly when the daily and its 3-hour candle are both its way; a Cob when its 3-hour candle is
        // its way and the daily not against it (grey is fine)
        // (the daily of today = the posted colour after a 3-hour close through the day before - the chart's own overrides, worked out at each calc)
        auto expect = [&](int dc0) { int n = 0; const swc::Engine& U = S->vOk ? S->V : S->E; for (const swc::Wave& w : U.W) if ((w.rly || w.cob) && w.e >= 0 && aln::sess(U.B[(size_t)w.e].t) >= sNow) { const long long tw = U.B[(size_t)w.e].t; const int h = colourAt(tw);
                const int dc = aln::ovAt(S->ovDv, aln::sess(tw), tw, dc0);
                if (w.cob ? (h == w.dir && dc != -w.dir) : (dc != 0 && h == dc && w.dir == dc)) ++n; } return n; };
        const int nGrey = expect(0);
        const int grey = drawn();
        bb::bbSet(kD, std::to_string(swcSteady()) + "|1|425"); S->alMs = -100000; x->calc(0); const int green = drawn(); const int nUp = expect(1);
        bb::bbSet(kD, std::to_string(swcSteady()) + "|-1|425"); S->alMs = -100000; x->calc(0); const int red = drawn(); const int nDn = expect(-1);
        std::printf("INFO today: grey %d green %d red %d, nUp %d nDn %d\n", grey, green, red, nUp, nDn);
        chk(green - grey == nUp - nGrey && red - grey == nDn - nGrey, "(2.0.9) today: grey " + std::to_string(grey) + " / " + std::to_string(nGrey) + ", green " + std::to_string(green) + " / " + std::to_string(nUp) + ", red " + std::to_string(red) + " / " + std::to_string(nDn) + " (the Rlys need both colours, the Cobs the 3-hour with them and the daily not against)");
        bb::bbSet(kD, std::string());
        // (review H1) the day's colour used is frozen at the key before the session; an earlier day is judged by the colours kept, not by the walk
        const long long cs = aln::sess(S->formBar.t);
        chk(S->hisD.v.count(cs - 1) && S->hisD.v[cs - 1] == -1 && S->hisD.lock.count(cs - 1) && !S->hisDv.empty() && S->hisDv.back().first == cs - 1, "the daily colour in force (the last post, red) kept at the key before today, locked");
        S->alMs = -100000; x->calc(0); chk(S->hisD.v[cs - 1] == -1 && S->hisD.post.count(cs - 1), "the post gone: the post's colour used today stays (the own walk's " + std::to_string(S->hD) + " never replaces it)");
        long long kOld = 0; int vOld = 0; for (const auto& p : S->hisDv) if (p.first < cs - 3) { kOld = p.first; vOld = p.second; }
        S->hisD.v[kOld] = -vOld == 0 ? 1 : -vOld; S->hisD.lock.insert(kOld); S->alMs = -100000; x->calc(0);
        chk(kOld != 0 && aln::before(S->hisDv, kOld + 1) == (-vOld == 0 ? 1 : -vOld), "a used (locked) colour wins over the walk at every later read"); }
    mock::current = &es; x->destroy(); delete x;
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
