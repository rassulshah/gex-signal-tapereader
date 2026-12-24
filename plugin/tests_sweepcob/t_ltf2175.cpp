// 2.17.6 (Rassul 2026-12-24 08:57 CT "lets use the 30 min 3 bar rotation", 08:58 "basically the 3 min will instead refer to 30 min instead"): the Trend
// row's third arrow = the 30-minute candles' colour. The real indicator (mock host) on ES 3-minute candles, stopped at many moments, against 30-minute
// candles built here on their own; it changes only when a 30-minute candle closes; the market closed; another market; what is posted.
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
// the 30-minute colour of B[0 .. n) (n - 1 = the forming 3-minute candle), built from scratch; all = every 30-minute candle counts as closed
static int ref(const std::vector<mock::Bar>& B, size_t n, bool all) {
    std::map<long long, swc::Bar> H; const long long p0 = ((long long)B[0].time - 1) / 1800; const bool cut = (long long)B[0].time - 180 > p0 * 1800;
    for (size_t i = 0; i < n; ++i) { const long long p = ((long long)B[i].time - 1) / 1800; if (cut && p == p0) continue; auto it = H.find(p);
        if (it == H.end()) { swc::Bar b; b.t = (p + 1) * 1800; b.o = B[i].open; b.h = B[i].high; b.l = B[i].low; b.c = B[i].close; b.v = (double)B[i].volume; H[p] = b; }
        else { it->second.h = std::max(it->second.h, (double)B[i].high); it->second.l = std::min(it->second.l, (double)B[i].low); it->second.c = B[i].close; it->second.v += (double)B[i].volume; } }
    const long long now = ((long long)B[n - 1].time - 1) / 1800; swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, 1800); int k = 0;
    for (const auto& h : H) if (all || h.first < now) { E.addBar(h.second); ++k; }
    return k >= 8 || (all && k >= 4) ? swc::closedMa(E) : 0; }
int main() {
    setenv("TZ", "UTC", 1); tzset(); const std::string root = "ltf2175_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755); setenv("USERPROFILE", root.c_str(), 1);
    mock::Host es; es.symbol = "ESZ6"; es.root = "ES"; es.chart = "es3m"; es.seconds = 180; es.tick = 0.25f; es.barW = 6; es.priceBase = 6780.0f; mock::current = &es;
    std::vector<mock::Bar> A; { std::ifstream in("es3m_align_1211.txt"); long long t; double o, h, l, c, v; while (in >> t >> o >> h >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; A.push_back(b); } }
    const size_t n0 = A.size() - 400; es.bars.assign(A.begin(), A.begin() + (long)n0); es.visFrom = (int)n0 - 150; es.visTo = (int)n0 - 1; swcTestClock = (long long)es.bars.back().time - 60;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false); if (!S) { chk(false, "state"); return 1; }
    int bad = 0, cnt[3] = { 0, 0, 0 }, turns = 0, inside = 0, prev = 9; long long pk = 0;
    auto now = [&](int& m3) { S->alMs = -100000; x->calc(0); S->cbxMs = -100000; x->cobBoxPublish(*S); cbx::Line L; std::string v; if (!bb::bbGet("LRA_CBX_ES", v) || !cbx::decode("ES", v, cbxSteadyMs(), L) || !L.al.ok) return false; m3 = L.al.m3; return true; };
    for (size_t n = n0; n <= A.size(); ++n) { if (n > n0) es.bars.push_back(A[n - 1]); es.visTo = (int)n - 1; es.visFrom = es.visTo - 149; swcTestClock = (long long)es.bars.back().time - 60;
        int m = 9; const bool got = now(m); const int w = ref(A, n, false); if (!got || m != w) { ++bad; if (bad < 4) std::printf("  candle %zu: arrow %d, should be %d\n", n, m, w); }
        const long long k = ((long long)es.bars.back().time - 1) / 1800; if (prev != 9 && w != prev) { ++turns; if (k == pk) ++inside; } prev = w; pk = k; if (m >= -1 && m <= 1) ++cnt[m + 1]; }
    chk(bad == 0, "the posted arrow = the last closed 30-minute candle's colour on 401 candles in a row (" + std::to_string(cnt[0]) + " red, " + std::to_string(cnt[1]) + " dash, " + std::to_string(cnt[2]) + " green)");
    chk(turns >= 5 && inside == 0, "it changes only when a 30-minute candle closes (" + std::to_string(turns) + " changes)"); chk(cnt[0] > 20 && cnt[2] > 20, "both directions seen");
    {   es.bars.back().close += 50; es.bars.back().high += 50; int m = 9; chk(now(m) && m == ref(A, A.size(), false), "a jump in the forming candle does not move it"); es.bars.back() = A.back(); }
    {   swcTestClock = (long long)es.bars.back().time + 2 * 86400; S->tcK = LLONG_MIN; int m = 9; chk(now(m) && m == ref(A, A.size(), true), "the market closed: the last 30-minute candle counts (" + std::to_string(m) + ")"); swcTestClock = (long long)es.bars.back().time - 60; }
    {   const std::vector<swc::Bar> none; swc::HrCache C; chk(swc::ltf30(none, nullptr, 180, "ES", 0.25, C) == 0 && swc::ltf30(none, nullptr, 180, "ES", 0.25, C, true) == 0 && swc::ltf30(S->E.B, nullptr, 3600, "ES", 0.25, C) == 0 && swc::ltf30(S->E.B, nullptr, 3600, "ES", 0.25, C, true) == 0, "no candles / a 60-minute chart: \"-\""); }
    {   swc::HrCache C; std::vector<swc::Bar> B(S->E.B.begin(), S->E.B.begin() + 70); chk(swc::ltf30(B, nullptr, 180, "ES", 0.25, C) == 0, "fewer than 8 closed 30-minute candles: \"-\""); }
    x->destroy(); delete x; std::printf("t_ltf2175: %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
