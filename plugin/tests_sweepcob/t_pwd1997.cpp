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
    chk(std::string(SWC_NAME) == "PriceWaveDaily" && std::string(swc::VERSION) == "2.12.1", "lsPriceWaveDaily 2.0.3");
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "esD"; es.seconds = 86400; es.tick = 0.25f; es.barW = 3; es.priceBase = 7050.0f; mock::current = &es;
    load(es, "d_es_1215.txt"); chk(es.bars.size() > 400, "the ES daily candles: " + std::to_string(es.bars.size()));
    es.visFrom = (int)es.bars.size() - 10; es.visTo = (int)es.bars.size() - 1; swcTestClock = (long long)es.bars.back().time;
    const std::set<std::string> before = envKeys();
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension());
    chk(!(es.flags & VAP_REQUIRED) && (es.flags & OVERLAY) && (es.flags & POST_DRAWING), "flags: on the price chart, NO volume at price");
    const auto t0 = std::chrono::steady_clock::now(); x->calc(0); const double ms0 = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    x->calc(0); es.draws.clear(); x->draw();
    SWState* S = x->slot_.get(x, false); chk(S && S->spb == 86400 && S->E.htf() && S->E.B.size() == es.bars.size() - 1, "a daily chart: the 3-hour+ rules, every closed candle fed");
    {   int lines = 0, other = 0, texts = 0; std::vector<std::string> gotT; std::vector<unsigned> got; for (const auto& d : es.draws) { if (d.type == "line") { ++lines; got.push_back(d.pen & 0xFFFFFF); } else if (d.type == "text") { ++texts; gotT.push_back(d.text); } else if (d.type != "move") ++other; }
        // what the chart should draw: the MA, then the ZigZag lines, those crossing the pane (the mock: x = 50 + bar * 3, y = 1000 - (price - 7050) * 20)
        swc::View v; v.l = 0; v.t = 0; v.r = 2000; v.b = 1000; v.first = es.visFrom - S->off; v.last = es.visTo - S->off; v.bw = 3; v.htf = true;
        v.X = [S](int j) { return 50.0 + (j + S->off) * 3; }; v.Y = [](double p) { return 1000.0 - (p - 7050.0) * 20; }; v.textW = [](const std::string& t) { return (int)t.size() * 7; };
        const swc::Engine& T = S->vOk ? S->V : S->E; std::vector<swc::Prim> P; const std::vector<swc::Prim> Z = swc::zigLines(T, v); P.insert(P.end(), Z.begin(), Z.end());   // (2.0.9, Rassul 16:31 "remove the moving average lines") the ZigZag only
        std::vector<unsigned> want; int nMa = 0, nZ = 0; for (size_t i = 0; i < P.size(); ++i) { const auto& p = P[i]; if (std::max(p.x0, p.x1) < 0 || std::min(p.x0, p.x1) > 2000 || std::max(p.y0, p.y1) < 0 || std::min(p.y0, p.y1) > 1000) continue;
            want.push_back(p.col); (i < P.size() - Z.size() ? nMa : nZ)++; }
        chk(other == 0 && lines == (int)want.size() && got == want && nMa == 0 && nZ > 0, "(2.0.9) no MA line: the ZigZag lines only, the ones crossing the pane, in their colours (" + std::to_string(lines) + " = " + std::to_string(nZ) + " ZigZag)");
        // (2.0.2, 05:01-05:02 "the zig zags should have prices ... i dont see it on the dly price wave", "Same as 3-hour") + the ratio at each pivot inside the pane
        { std::vector<std::string> wantT; for (const auto& p : swc::zigRatios(T, v)) if (p.y0 >= 0 && p.y1 <= 1000 && p.x0 >= 0 && p.x1 <= 2000) wantT.push_back(p.s);
          chk(texts == (int)wantT.size() && gotT == wantT, "+ the ZigZag ratios inside the pane, nothing else written (" + std::to_string(texts) + ")"); std::printf("INFO daily pane: %d lines, %d ratio labels\n", lines, texts); }
        std::set<unsigned> cols; for (const auto& p : P) cols.insert(p.col);
        bool ok = true; for (unsigned c : cols) if (c != swc::C_UP && c != swc::C_DN && c != swc::C_MA_GREY) ok = false;
        chk(ok && cols.count(swc::C_UP) && cols.count(swc::C_DN) && !cols.count(swc::C_MA_GREY), "(2.0.9) green / red ZigZag only - no grey MA");
        chk(es.penW == 2, "2 px, as on the 3-hour chart"); }
    {   swc::View v; v.first = 0; v.last = 1 << 30; v.X = [](int j) { return (double)j; }; v.Y = [](double p) { return p; }; v.htf = true;
        const swc::Engine& T = S->vOk ? S->V : S->E; const size_t nz = swc::zigLines(T, v).size(), nm = swc::ma3Layout(T, v).size();
        chk(nz > 20 && nm > 300 && swc::zigLines(T, v).back().dash, "the ZigZag over the whole chart, the live leg dashed (" + std::to_string(nz) + " waves, " + std::to_string(nm) + " MA segments)"); }
    {   // (2.12.0, Rassul 2026-12-18 17:08 "the zig zags should have price not the ratio": the label is the pivot PRICE now) (2.0.2) a tall pane over the last 30 candles: the host WRITES the ratio at each pivot - its value, green over a high / red under a low,
        // inside the pane, left of the last candle, never two on top of each other
        const int keepF = es.visFrom, keepB = es.paneBottom; const float keepP = es.priceBase;
        es.visFrom = (int)es.bars.size() - 30; double lo = 1e18, hi = -1e18; for (int j = es.visFrom; j <= es.visTo; ++j) { lo = std::min(lo, (double)es.bars[(size_t)j].low); hi = std::max(hi, (double)es.bars[(size_t)j].high); }
        es.priceBase = (float)(lo - 10.0); es.paneBottom = (int)std::lround((hi - lo + 20.0) * 20.0);
        es.draws.clear(); x->draw();
        const swc::Engine& T = S->vOk ? S->V : S->E; const int lastX = std::min(es.paneRight, 50 + ((int)es.bars.size() - 1) * es.barW + std::max(1, (int)es.ppb) / 2 + 1);   // as the host: the last candle's centre + half the pixels per bar
        int nT = 0, okT = 0, inside = 0, clash = 0; std::vector<const mock::Draw*> L;
        for (const auto& d : es.draws) if (d.type == "text") { ++nT; L.push_back(&d);
            const int top = 2 * d.y - d.b; const bool in = d.x >= 0 && d.r <= lastX + 2 && top >= 0 && d.b <= es.paneBottom; if (in) ++inside;
            for (const auto& w : T.W) { if (!(w.dr > 0) || w.e < es.visFrom - S->off || w.e > es.visTo - S->off) continue;
                const int bx = 50 + (w.e + S->off) * es.barW; if (std::abs((d.x + d.r) / 2 - bx) > 2 && !(d.r >= lastX - 1 && d.x <= bx && bx <= d.r)) continue;   // centred on its pivot, or the newest one moved left to end at the last candle
                const bool up = w.dir > 0; const double py = es.paneBottom - ((up ? T.B[(size_t)w.e].h : T.B[(size_t)w.e].l) - es.priceBase) * 20.0;
                if (d.text == swc::pivotPx(up ? T.B[(size_t)w.e].h : T.B[(size_t)w.e].l, T.tick) && (d.color & 0xFFFFFF) == (up ? swc::C_UP : swc::C_DN) && (up ? d.b <= py - 3 : top >= py + 3)) { ++okT; break; } } }
        for (size_t i = 0; i < L.size(); ++i) for (size_t j = i + 1; j < L.size(); ++j) if (L[i]->x < L[j]->r && L[j]->x < L[i]->r && std::abs(L[i]->y - L[j]->y) < 12) ++clash;
        int vis = 0; for (const auto& w : T.W) if (w.dr > 0 && w.e >= es.visFrom - S->off && w.e <= es.visTo - S->off) ++vis;
        std::printf("INFO tall pane, 30 candles: %d waves end in view, %d ratios written, %d right, %d inside, %d overlaps\n", vis, nT, okT, inside, clash);
        chk(vis >= 3 && nT == vis && okT == nT && inside == nT && clash == 0, "the host writes the ratio at the pivots in view (" + std::to_string(nT) + " of " + std::to_string(vis) + "), value / colour / side right (" + std::to_string(okT) + "), inside and left of the last candle, no overlap");
        es.visFrom = keepF; es.paneBottom = keepB; es.priceBase = keepP; }
    {   // (2.0.2) the ratios over the whole chart: one per wave (its size vs the last 20 of its direction), over a high / under a low, the right colour
        swc::View v; v.l = 0; v.t = 0; v.r = 1 << 20; v.b = 1 << 24; v.first = 0; v.last = 1 << 30; v.lastX = 1 << 30; v.textH = 14; v.X = [](int j) { return 100.0 + j * 40.0; }; v.Y = [](double p) { return 8000000.0 - p * 1000.0; }; v.textW = [](const std::string& t) { return (int)t.size() * 7; };
        const swc::Engine& T = S->vOk ? S->V : S->E; const auto R = swc::zigRatios(T, v); int nW = 0, okN = 0; for (const auto& w : T.W) if (w.dr > 0) ++nW;
        for (const auto& p : R) { const swc::Wave* w = nullptr; for (const auto& q : T.W) if (q.e == p.bar && q.dr > 0) w = &q; if (!w) continue;
            const bool up = w->dir > 0; const int y = (int)std::lround(v.Y(up ? T.B[(size_t)w->e].h : T.B[(size_t)w->e].l));
            if (p.s == swc::pivotPx(up ? T.B[(size_t)w->e].h : T.B[(size_t)w->e].l, T.tick) && p.col == (up ? swc::C_UP : swc::C_DN) && (up ? p.y1 <= y - 4 : p.y0 >= y + 4)) ++okN; }
        std::printf("INFO whole chart: %d waves, %d ratio labels, %d right\n", nW, (int)R.size(), okN);
        chk(nW > 20 && (int)R.size() == nW && okN == nW, "a ratio at every pivot (" + std::to_string(R.size()) + " of " + std::to_string(nW) + " waves), its value, colour and side right (" + std::to_string(okN) + ")"); }
    chk(es.statsCalls == 0 && es.rowCalls == 0, "never asks IRT for the volume at price (" + std::to_string(es.statsCalls) + " / " + std::to_string(es.rowCalls) + ")");
    {   std::string v; int d = 9; const bool got = bb::bbGet(key, v) && swc::decPwr(v, swcSteady(), 600000, d);
        const int want = swc::lastMaState(swc::liveView(S->E, nullptr));
        chk(got && d == want && v.find("|" + std::to_string(S->E.B.size())) != std::string::npos, "posts LRA_PWR_ES_86400 = the MA colour at the last closed candle (" + v + ", want " + std::to_string(want) + ")");
        const std::set<std::string> after = envKeys(); std::string extra; for (const auto& k : after) if (!before.count(k) && k != key && k.rfind("LRA_PWF_ES_86400", 0) != 0) extra += k + " ";   // (2.0.7) + the finished-candle post while the market is closed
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
