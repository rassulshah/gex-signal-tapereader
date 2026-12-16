// t_pwd1997.cpp - lsPriceWaveDaily 1.99.7 (Rassul 2026-12-15 17:10 CT "i want a basic price wave indicator with zigzag and 3ma for the daily too ..
// similar to the 3 hr", 17:12 "ZigZag + 3-MA only (Recommended)", 17:22 "build"; 17:28 / 17:30 the Align rule): host test on his ES daily candles
// (d_es_1215.txt, Apr 2025 - Dec 15 2026). Draws only lines (the ZigZag + the MA, in green / red / grey), never asks IRT for the volume at price,
// posts only LRA_PWR_ES_86400 = its MA colour at the last CLOSED candle (the forming candle never changes it), runs when IRT gives no seconds per
// bar, 5000 candles in time, no leaks (ASan).
#define SWC_ZIG 1
#define SWC_HTF 1
#define SWC_DAILY 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <set>
#include <sys/stat.h>
extern char** environ;
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static std::set<std::string> envKeys() { std::set<std::string> k; for (char** e = environ; e && *e; ++e) { const std::string s = *e; const size_t q = s.find('='); if (s.compare(0, 4, "LRA_") == 0) k.insert(s.substr(0, q)); } return k; }
static void load(mock::Host& h, const char* f) { std::ifstream in(f); long long t; double o, hi, l, c, v;
    while (in >> t >> o >> hi >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)hi; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; h.bars.push_back(b); } }
int main() {
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "pwd_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    const std::string key = bb::key("LRA_PWR_", "ES", 86400, std::string());
    chk(std::string(SWC_NAME) == "PriceWaveDaily" && std::string(swc::VERSION) == "1.99.8", "lsPriceWaveDaily 1.99.8");
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "esD"; es.seconds = 86400; es.tick = 0.25f; es.barW = 3; es.priceBase = 7050.0f; mock::current = &es;
    load(es, "d_es_1215.txt"); chk(es.bars.size() > 400, "the ES daily candles: " + std::to_string(es.bars.size()));
    es.visFrom = (int)es.bars.size() - 10; es.visTo = (int)es.bars.size() - 1; swcTestClock = (long long)es.bars.back().time;
    const std::set<std::string> before = envKeys();
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension());
    chk(!(es.flags & VAP_REQUIRED) && (es.flags & OVERLAY) && (es.flags & POST_DRAWING), "flags: on the price chart, NO volume at price");
    const auto t0 = std::chrono::steady_clock::now(); x->calc(0); const double ms0 = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    x->calc(0); es.draws.clear(); x->draw();
    SWState* S = x->slot_.get(x, false); chk(S && S->spb == 86400 && S->E.htf() && S->E.B.size() == es.bars.size() - 1, "a daily chart: the 3-hour+ rules, every closed candle fed");
    {   int lines = 0, other = 0; std::vector<unsigned> got; for (const auto& d : es.draws) { if (d.type == "line") { ++lines; got.push_back(d.pen & 0xFFFFFF); } else if (d.type != "move") ++other; }
        // what the chart should draw: the MA, then the ZigZag lines, those crossing the pane (the mock: x = 50 + bar * 3, y = 1000 - (price - 7050) * 20)
        swc::View v; v.l = 0; v.t = 0; v.r = 2000; v.b = 1000; v.first = es.visFrom - S->off; v.last = es.visTo - S->off; v.bw = 3; v.htf = true;
        v.X = [S](int j) { return 50.0 + (j + S->off) * 3; }; v.Y = [](double p) { return 1000.0 - (p - 7050.0) * 20; }; v.textW = [](const std::string& t) { return (int)t.size() * 7; };
        const swc::Engine& T = S->vOk ? S->V : S->E; std::vector<swc::Prim> P = swc::ma3Layout(T, v); swc::ma3PinLast(P, v, (int)S->E.B.size() - 1, S->pwrSt); const std::vector<swc::Prim> Z = swc::zigLines(T, v); P.insert(P.end(), Z.begin(), Z.end());
        std::vector<unsigned> want; int nMa = 0, nZ = 0; for (size_t i = 0; i < P.size(); ++i) { const auto& p = P[i]; if (std::max(p.x0, p.x1) < 0 || std::min(p.x0, p.x1) > 2000 || std::max(p.y0, p.y1) < 0 || std::min(p.y0, p.y1) > 1000) continue;
            want.push_back(p.col); (i < P.size() - Z.size() ? nMa : nZ)++; }
        chk(other == 0 && lines == (int)want.size() && got == want && nMa > 0 && nZ > 0, "draws only lines: the MA then the ZigZag, the ones crossing the pane, in their colours (" + std::to_string(lines) + " = " + std::to_string(nMa) + " MA + " + std::to_string(nZ) + " ZigZag)");
        std::set<unsigned> cols; for (const auto& p : P) cols.insert(p.col);
        bool ok = true; for (unsigned c : cols) if (c != swc::C_UP && c != swc::C_DN && c != swc::C_MA_GREY) ok = false;
        chk(ok && cols.count(swc::C_UP) && cols.count(swc::C_DN) && cols.count(swc::C_MA_GREY), "green / red ZigZag and MA, grey MA only");
        chk(es.penW == 2, "2 px, as on the 3-hour chart"); }
    {   swc::View v; v.first = 0; v.last = 1 << 30; v.X = [](int j) { return (double)j; }; v.Y = [](double p) { return p; }; v.htf = true;
        const swc::Engine& T = S->vOk ? S->V : S->E; const size_t nz = swc::zigLines(T, v).size(), nm = swc::ma3Layout(T, v).size();
        chk(nz > 20 && nm > 300 && swc::zigLines(T, v).back().dash, "the ZigZag over the whole chart, the live leg dashed (" + std::to_string(nz) + " waves, " + std::to_string(nm) + " MA segments)"); }
    chk(es.statsCalls == 0 && es.rowCalls == 0, "never asks IRT for the volume at price (" + std::to_string(es.statsCalls) + " / " + std::to_string(es.rowCalls) + ")");
    {   std::string v; int d = 9; const bool got = bb::bbGet(key, v) && swc::decPwr(v, swcSteady(), 600000, d);
        const int want = swc::lastMaState(swc::liveView(S->E, nullptr));
        chk(got && d == want && v.find("|" + std::to_string(S->E.B.size())) != std::string::npos, "posts LRA_PWR_ES_86400 = the MA colour at the last closed candle (" + v + ", want " + std::to_string(want) + ")");
        const std::set<std::string> after = envKeys(); std::string extra; for (const auto& k : after) if (!before.count(k) && k != key) extra += k + " ";
        chk(extra.empty(), "no other posts (no Cob box line, no 3-hour levels, no labels): " + extra); }
    {   // the forming candle: a big move does not change the colour (17:30 "it is based on the last close")
        std::string v0; bb::bbGet(key, v0); int d0 = 0; swc::decPwr(v0, swcSteady(), 600000, d0);
        mock::Bar& f = es.bars.back(); const float c0 = f.close, h0 = f.high, l0 = f.low;
        for (int s : { 1, -1 }) { f.close = c0 + s * 400.0f; f.high = std::max(h0, f.close); f.low = std::min(l0, f.close); S->pwrMs = -100000; x->calc(0);
            std::string v; int d = 9; bb::bbGet(key, v); swc::decPwr(v, swcSteady(), 600000, d); chk(d == d0, std::string("the forming candle ") + (s > 0 ? "+400" : "-400") + ": the colour unchanged (" + std::to_string(d) + ")"); }
        f.close = c0; f.high = h0; f.low = l0;
        // a new candle closes the forming one: worked out again
        mock::Bar nb = es.bars.back(); nb.time += 86400; nb.open = nb.close; es.bars.push_back(nb); S->pwrMs = -100000; x->calc(0);
        std::string v; int d = 9; bb::bbGet(key, v); swc::decPwr(v, swcSteady(), 600000, d);
        chk(d == swc::lastMaState(swc::liveView(S->E, nullptr)) && v.find("|" + std::to_string(es.bars.size() - 1)) != std::string::npos, "a new candle: the colour of the candle that just closed (" + v + ")");
        // re-posted every 5 s, not every call
        std::string a; bb::bbGet(key, a); x->calc(0); std::string b; bb::bbGet(key, b); chk(a == b, "not re-posted within 5 s"); }
    {   // another bar size: the key goes; a 3-hour chart (the daily build on it) posts as 10800
        es.seconds = 3600; x->calc(0); std::string v; chk(!bb::bbGet(key, v), "the chart switched to 1 hour: the daily post removed, none for 1 hour");
        es.seconds = 86400; x->calc(0); chk(bb::bbGet(key, v), "back to daily: posted again"); }
    {   // (review H1) the chart switched to another market with the same dates: the new market's colour at once, the old key removed
        std::vector<mock::Bar> nq = es.bars; for (size_t i = 0; i < nq.size(); ++i) { const float k = (i % 4 < 2) ? 1.0f : -1.0f; nq[i].open = 25000 + k * (float)(i % 9) * 40; nq[i].close = nq[i].open + k * 120; nq[i].high = std::max(nq[i].open, nq[i].close) + 30; nq[i].low = std::min(nq[i].open, nq[i].close) - 30; }
        es.bars = nq; es.root = "NQ"; es.symbol = "NQH7"; S->pwrMs = -100000; x->calc(0);
        const std::string kN = bb::key("LRA_PWR_", "NQ", 86400, std::string()); std::string v, o; int d = 9;
        chk(bb::bbGet(kN, v) && swc::decPwr(v, swcSteady(), 600000, d) && d == swc::lastMaState(swc::liveView(S->E, nullptr)) && !bb::bbGet(key, o) && S->E.mkt == "NQ",
            "switched ES -> NQ (same dates): NQ's own colour posted (" + v + "), the ES post removed"); }
    {   // (review M1) the drawn MA segment of the last closed candle = the posted colour, whatever the forming candle does
        int bad = 0; for (int s2 : { 1, -1 }) { mock::Bar& f = es.bars.back(); f.close += s2 * 2000.0f; f.high = std::max(f.high, f.close); f.low = std::min(f.low, f.close); x->calc(0);
            swc::View v; v.first = 0; v.last = 1 << 30; v.X = [S](int j) { return 50.0 + (j + S->off) * 3; }; v.Y = [](double p) { return p; }; v.htf = true;
            std::vector<swc::Prim> P = swc::ma3Layout(S->V, v); swc::ma3PinLast(P, v, (int)S->E.B.size() - 1, S->pwrSt);
            const int x1 = (int)std::lround(v.X((int)S->E.B.size() - 1)); for (const auto& p : P) if (p.x1 == x1 && p.col != (S->pwrSt > 0 ? swc::C_UP : S->pwrSt < 0 ? swc::C_DN : swc::C_MA_GREY)) ++bad; }
        chk(bad == 0, "the last closed candle's MA segment is drawn in the posted (Align) colour"); }
    mock::current = &es; x->destroy(); delete x;
    {   std::string v; chk(!bb::bbGet(bb::key("LRA_PWR_", "NQ", 86400, std::string()), v), "the indicator removed: its post removed"); }
    {   // IRT gives no seconds per bar on a daily chart: it still runs as a daily chart
        bb::bbSet(key, std::string()); mock::Host z; z.symbol = "ESH7"; z.root = "ES"; z.chart = "esD0"; z.seconds = 0; z.tick = 0.25f; z.barW = 3; z.priceBase = 6940.0f; mock::current = &z;
        load(z, "d_es_1215.txt"); z.visFrom = 0; z.visTo = (int)z.bars.size() - 1;
        SWC_CLASS* y = static_cast<SWC_CLASS*>(CreateExtension()); y->calc(0); z.draws.clear(); y->draw();
        SWState* T = y->slot_.get(y, false); std::string v; int lines = 0; for (const auto& d : z.draws) lines += d.type == "line";
        chk(T && T->spb == 86400 && bb::bbGet(key, v) && lines > 0, "seconds per bar 0: a day (" + std::to_string(lines) + " lines)");
        mock::current = &z; y->destroy(); delete y; }
    {   // 5000 daily candles (20 years): the first pass in time
        mock::Host z; z.symbol = "ESH7"; z.root = "ES"; z.chart = "esD5k"; z.seconds = 86400; z.tick = 0.25f; z.barW = 1; z.priceBase = 0.0f; mock::current = &z;
        for (int i = 0; i < 5000; ++i) { mock::Bar b; b.time = 1200000000UL + (unsigned long)i * 86400; const float p = 3000.0f + 800.0f * (float)std::sin(i / 40.0) + (float)(i % 7) * 3;
            b.open = p; b.high = p + 30; b.low = p - 30; b.close = p + (i % 3 ? 10.0f : -10.0f); b.volume = 1000000; z.bars.push_back(b); }
        z.visFrom = 4800; z.visTo = 4999;
        SWC_CLASS* y = static_cast<SWC_CLASS*>(CreateExtension());
        const auto a = std::chrono::steady_clock::now(); y->calc(0); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
        const auto b = std::chrono::steady_clock::now(); for (int k = 0; k < 20; ++k) { z.bars.back().close += 0.25f; y->calc(0); z.draws.clear(); y->draw(); }
        const double ms2 = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - b).count() / 20;
        std::printf("INFO 5000 daily candles: first pass %.0f ms (ASan build), then %.1f ms a calc+draw; 425 candles: %.0f ms\n", ms, ms2, ms0);
        chk(ms < 20000 && ms2 < 200, "5000 daily candles: first pass " + std::to_string((int)ms) + " ms (ASan), then " + std::to_string(ms2) + " ms a calc + draw");
        chk(z.statsCalls == 0, "no volume at price there either");
        mock::current = &z; y->destroy(); delete y; }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
