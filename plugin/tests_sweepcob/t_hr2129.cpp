// t_hr2129.cpp - Price Wave 2.12.9 (Rassul 2026-12-19 13:45 CT "update the 3hr rotatin to instead be the hourly instead."; 13:50 "get rid of the
// poc line"): the 3-minute chart's rotation gate uses the HOURLY colour (hrKey .. hrReader), the Trend chip's second arrow too, the pane reads
// LRA_ALN1_<MKT>; the background candles draw no POC line. Logic on GC 3-minute (Dec 15-18) vs IRT's own 60-minute candles; host on ES 3-minute.
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <set>
#include <algorithm>
#include <cmath>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static std::vector<swc::Bar> bars(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
static void load(mock::Host& h, const char* f) { std::ifstream in(f); long long t; double o, hi, l, c, v;
    while (in >> t >> o >> hi >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)hi; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; h.bars.push_back(b); } }
int main() {
    setvbuf(stdout, NULL, _IONBF, 0);
    chk(std::string(swc::VERSION) == "2.13.4", std::string("Price Wave ") + swc::VERSION);
    // ---- 1. the hour of a candle (END time)
    {   const long long h9 = 1797580800LL - 3600;   // 12-18 7:00 AM as local seconds
        chk(swc::hrKey(h9 + 3600) == h9 / 3600 && swc::hrKey(h9 + 180) == h9 / 3600 && swc::hrKey(h9 + 3780) == h9 / 3600 + 1, "a candle ending 8:00 AM is in the 7-8 AM hour, one ending 8:03 in the next");
        for (int per : { 60, 180, 300, 900, 1800 }) { bool same = true; for (long long t = h9 + per; t <= h9 + 7200; t += per) if (swc::hrKey(t) != swc::h30Key(t, per, 3600)) same = false;
            chk(same, "hrKey = the background candles' hour (" + std::to_string(per / 60) + "-min chart)"); } }
    // ---- 2. hourly candles from the GC 3-minute candles = IRT's own 60-minute candles; the colours = walking IRT's 60-minute chart
    const std::vector<swc::Bar> G3 = bars("gc3m_1218_1600.txt"), G60 = bars("gc60_1218.txt");
    chk(G3.size() == 1840 && G60.size() == 565, "fixtures: GC 3-min " + std::to_string(G3.size()) + ", GC 60-min " + std::to_string(G60.size()));
    {   std::vector<swc::Bar> H; swc::hrBars(G3, nullptr, 180, H); int both = 0, same = 0;
        for (size_t i = 0; i + 1 < H.size(); ++i) for (const swc::Bar& b : G60) if (b.t == H[i].t) { ++both; if (std::fabs(b.h - H[i].h) < 0.051 && std::fabs(b.l - H[i].l) < 0.051 && std::fabs(b.c - H[i].c) < 0.051 && std::fabs(b.o - H[i].o) < 0.051) ++same; }
        chk(both >= 60 && same >= both - 2, "the hours built from 3-min candles = IRT's 60-min candles (" + std::to_string(same) + " of " + std::to_string(both) + " the same OHLC)");
        chk(!H.empty() && (H.front().t - 3600) >= G3.front().t - 180, "a leading hour the chart does not hold from its start is left out");
        swc::HrCache C; swc::hrWalk(G3, nullptr, 180, "GC", 0.1, C);
        swc::Engine E; E.htfMode = true; E.setMarket("GC", 0.1, 3600); std::map<long long, int> col60;
        for (const swc::Bar& b : G60) { E.addBar(b); col60[swc::hrKey(b.t)] = swc::closedMa(E); }
        int n = 0, eq = 0; for (size_t i = C.tl.size() > 24 ? C.tl.size() - 24 : 0; i < C.tl.size(); ++i) { const auto it = col60.find(C.tl[i].first); if (it == col60.end()) continue; ++n; if (it->second == C.tl[i].second) ++eq; }
        chk(n >= 20 && eq == n, "the last 24 closed hours: each colour = IRT's 60-min chart walked (" + std::to_string(eq) + " of " + std::to_string(n) + ")");
        int g = 0, r = 0, z = 0; for (const auto& p : C.tl) (p.second > 0 ? g : p.second < 0 ? r : z)++;
        chk(g > 0 && r > 0, "green, red and grey hours all occur (" + std::to_string(g) + " / " + std::to_string(r) + " / " + std::to_string(z) + ")");
        swc::HrCache C2 = C; swc::hrWalk(G3, nullptr, 180, "GC", 0.1, C2); chk(C2.tl == C.tl && C2.key == C.key, "walked again only when a closed hour changes (same key, same colours)");
        // no repaint: the colours of the hours closed by the half-way candle never change when the rest of the candles come in
        std::vector<swc::Bar> half(G3.begin(), G3.begin() + 920); swc::HrCache Ch; swc::hrWalk(half, nullptr, 180, "GC", 0.1, Ch); bool keep = !Ch.tl.empty();
        for (const auto& p : Ch.tl) { const auto it = std::lower_bound(C.tl.begin(), C.tl.end(), p); if (it == C.tl.end() || *it != p) keep = false; }
        chk(keep, "no repaint: every hour closed by Dec 16 keeps its colour on Dec 18 (" + std::to_string(Ch.tl.size()) + " hours)"); }
    // ---- 3. the gate: a candle judged by the last hour CLOSED before its hour; the flips inside the hour
    {   aln::Tl T; T.H = { { 100, 1 }, { 101, -1 }, { 102, 0 } }; T.curK = 104; T.hNow = 1;
        chk(swc::hrAt(T, 102 * 3600 + 180) == -1 && swc::hrShow(T, 102 * 3600 + 180, -1) && !swc::hrShow(T, 102 * 3600 + 180, 1), "a candle in hour 102: the 101 colour (red) - bearish shows, bullish not");
        chk(swc::hrAt(T, 103 * 3600 + 180) == 0 && !swc::hrShow(T, 103 * 3600 + 180, 1) && !swc::hrShow(T, 103 * 3600 + 180, -1), "hour 103 (after a grey hour): nothing shows");
        chk(swc::hrShow(T, 104 * 3600 + 600, 1) && swc::hrAt(T, 105 * 3600) == 1, "the forming hour: the last closed hour's colour (hNow)");
        chk(swc::hrAt(T, 100 * 3600 + 180) == 0, "before the history: unknown (hidden)");
        T.OH = { aln::Ov{ 102, 102 * 3600 + 900, 1 } };
        chk(swc::hrAt(T, 102 * 3600 + 720) == -1 && swc::hrAt(T, 102 * 3600 + 900) == 1 && swc::hrAt(T, 102 * 3600 + 1800) == 1, "a flip at 102:15: red before it, green from that candle on"); }
    {   // hrOverrides: the 3-minute close below the low of a green hour before it
        std::vector<swc::HtfC> C(1); C[0].key = 200; C[0].side = 1; C[0].lo = 100; C[0].hi = 110;
        std::vector<swc::Bar> B; for (int i = 1; i <= 20; ++i) { swc::Bar b; b.t = 201 * 3600 + 180 * i; b.o = b.h = b.l = b.c = i == 7 ? 99.5 : (i == 12 ? 98 : 104); B.push_back(b); }
        const std::vector<aln::Ov> O = swc::hrOverrides(B, C);
        chk(O.size() == 1 && O[0].key == 201 && O[0].t == 201 * 3600 + 7 * 180 && O[0].col == -1, "a green hour, then a 3-min close under its low (7th candle): one red flip from that candle");
        C[0].side = -1; chk(swc::hrOverrides(B, C).empty(), "a red hour: a close under its low is no flip");
        C[0].side = 2; B[3].c = 111; const std::vector<aln::Ov> O2 = swc::hrOverrides(B, C); chk(O2.size() == 1 && O2[0].col == 1 && O2[0].t == B[3].t, "a grey hour: the first close through either side (above its high first)");
        swc::HrCache HC; HC.tl = { { 200, -1 } }; HC.hc = C; HC.hc[0].side = 1; HC.last = -1; const aln::Tl T = swc::hrTimeline(HC, B, B.back().t);
        chk(T.OH.empty(), "a flip to the colour the hour already has is not kept (as the 3-hour's)"); }
    {   // the pane's read of the post
        aln::Tl T; T.ms = 1000; T.curK = 104; T.hNow = -1; T.H = { { 102, 1 }, { 103, -1 } }; T.OH = { aln::Ov{ 103, 103 * 3600 + 600, 1 } };
        const std::string v = aln::encode(T); swc::HrReader R;
        chk(R.show(103 * 3600 + 180, -1) && R.show(103 * 3600 + 180, 1), "the pane before any post: no gate");
        R.read(&v, 2000); chk(R.ever && R.T.H == T.H && R.T.OH == T.OH && R.T.curK == 104, "the post decoded (" + std::to_string(v.size()) + " chars)");
        chk(R.show(103 * 3600 + 180, 1) && !R.show(103 * 3600 + 180, -1) && R.show(103 * 3600 + 900, 1), "a candle in hour 103: the 102 colour (green), the flip at 103:10 green too");
        chk(R.show(104 * 3600 + 180, -1) && !R.show(105 * 3600 + 180, -1) && !R.show(105 * 3600 + 180, 1), "the forming hour: hNow; a candle newer than the post: hidden");
        chk(swc::hrPostKey("ES") == "LRA_ALN1_ES" && swc::hrPostKey("6E") == "LRA_ALN1_6E", "the board key LRA_ALN1_<MKT>"); }
    // ---- 4. no POC line on the background candles
    {   swc::Engine D; D.setMarket("GC", 0.1, 180); for (const swc::Bar& b : G3) D.B.push_back(b);
        swc::View v; v.first = 100; v.last = 300; v.bw = 4; v.X = [](int i) { return 10.0 + 5.0 * (i - 100); }; v.Y = [](double p) { return 2000.0 - 0.5 * p; };
        std::map<long long, double> poc; for (int i = 100; i <= 300; ++i) poc[swc::h30Key(D.B[(size_t)i].t, 180, 3600)] = D.B[(size_t)i].c;
        const std::vector<swc::Prim> P = swc::h30Layout(D, v, poc, 3600); int pl = 0, body = 0; for (const swc::Prim& p : P) { if (p.col == swc::C_H30_POC) ++pl; if (p.col == swc::C_H30_UP || p.col == swc::C_H30_DN) ++body; }
        chk(!swc::H30_POC_ON && pl == 0 && body >= 10, "(13:50 \"get rid of the poc line\") the hourly candles drawn (" + std::to_string(body) + " bodies), no POC line"); }
    // ---- 5. the host: an ES 3-minute chart
    {   setenv("TZ", "UTC", 1); tzset();
        const std::string root = "hr2129_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
        mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
        setenv("USERPROFILE", root.c_str(), 1); std::remove((flex + "/SweepCob/align-ES.txt").c_str());
        mock::Host es; es.symbol = "ESZ6"; es.root = "ES"; es.chart = "es3m"; es.seconds = 180; es.tick = 0.25f; es.barW = 6; es.priceBase = 6780.0f; mock::current = &es;
        load(es, "es3m_align_1211.txt"); es.visFrom = (int)es.bars.size() - 150; es.visTo = (int)es.bars.size() - 1; swcTestClock = (long long)es.bars.back().time + 60;
        SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false);
        if (!S) { chk(false, "state"); return 1; }
        chk(S->tl1Ok && S->tl1.curK == swc::hrKey(S->formBar.t) && !S->tl1.H.empty() && S->tl1.H.back().first == S->tl1.curK - 1 && S->tl1.hNow == S->tl1.H.back().second,
            "the hourly timeline: the forming hour, the last closed hour's colour now (" + std::to_string(S->tl1.H.size()) + " hours)");
        {   swc::HrCache C; swc::hrWalk(S->E.B, &S->formBar, 180, "ES", 0.25, C); chk(C.tl == S->tl1.H, "= hrWalk over the chart's candles"); }
        {   std::string v; aln::Tl T; const bool got = bb::bbGet("LRA_ALN1_ES", v); chk(got && aln::decode(v, swcSteady(), 600000, T) && T.H == S->tl1.H && T.OH == S->tl1.OH && T.curK == S->tl1.curK && v.size() <= 30000,
                "posted as LRA_ALN1_ES for the pane (" + std::to_string(v.size()) + " chars, " + std::to_string(S->tl1.OH.size()) + " flips)");
            std::string v3; chk(bb::bbGet("LRA_ALN_ES", v3) && !v3.empty(), "the 3-hour timeline still posted (LRA_ALN_ES: lsBreakout / lsCobSignal)"); }
        const std::set<std::string> names = { "Rly", "BO", "BD", "Tst", "Tbo", "Tpoc", "TLpoc", "Tor", "Pb", "Buy", "Sell" };
        auto fit = [&]() { float lo = 1e9f, hi = -1e9f; for (int i = std::max(0, es.visFrom); i <= es.visTo && i < (int)es.bars.size(); ++i) { lo = std::min(lo, es.bars[(size_t)i].low); hi = std::max(hi, es.bars[(size_t)i].high); }
            const float rg = std::max(1.0f, hi - lo); es.priceBase = lo - 0.25f * rg; es.ppp = (float)(es.paneBottom - es.paneTop) / (1.5f * rg); es.xFrom = es.visFrom; };
        auto drawn = [&](std::map<std::string, int>* by = nullptr) { fit(); es.draws.clear(); x->draw(); int c = 0; for (const auto& d : es.draws) if (d.type == "text" && names.count(d.text)) { ++c; if (by) (*by)[d.text]++; } return c; };
        auto cobsIn = [&]() { int c = 0; for (const auto& d : es.draws) if (d.type == "text" && (d.text == "Cob" || d.text == "Cob?")) ++c; return c; };   // (2.13.4) a drawn Cob's own break badge (BO / BD) has no hourly gate (gateC), as its Cob
        auto bigIn = [&]() { const swc::Engine& V = S->vOk ? S->V : S->E; int c = 0; const int a = es.visFrom - S->off, z = es.visTo - S->off;   // (2.13.2) BO / BD candles in view in a 1.8x+ wave: shown whatever the hour
            for (const swc::BrkSig& g : swc::brkSignals(S->E)) { if (g.bar < a || g.bar > z) continue; for (const swc::Wave& w : V.W) if (w.dir == g.dir && w.s < g.bar && g.bar <= w.e) { if (w.dr >= swc::BRK_BIG_DR - 1e-9 && swc::vwapClose(V, w)) ++c; break; } } return c; };
        auto expRly = [&](const aln::Tl& T, bool hourly) { const swc::Engine& V = S->vOk ? S->V : S->E; int c = 0; const int a = es.visFrom - S->off, z = es.visTo - S->off;
            for (const swc::Wave& w : V.W) { if (w.e < a || w.e > z || !w.rly || w.cob) continue; const long long te = V.B[(size_t)w.e].t; if (hourly ? swc::hrShow(T, te, w.dir) : aln::show(T, te, w.dir)) ++c; } return c; };
        {   std::map<std::string, int> by; drawn(&by); const int want = expRly(S->tl1, true);
            chk(by["Rly"] <= want, "the drawn Rly badges: never more than the Rlys the hourly colour lets through (" + std::to_string(by["Rly"]) + ", " + std::to_string(want) + ")"); }
        {   // a view with drawn Rly badges (scanned): the hourly colour decides them, the 3-hour no longer does
            aln::Tl G; G.curK = 0; G.hNow = 1; aln::Tl G3 = S->tl; G3.curK = 0; G3.curS = 0; G3.H.clear(); G3.D.clear(); G3.OH.clear(); G3.OD.clear(); G3.hNow = 1; G3.dNow = 1;
            S->alMs = swcSteady() + 100000; S->tl = G3; int dirUsed = 0, nUp = 0;
            for (int f = (int)es.bars.size() - 150; f >= 0 && !dirUsed; f -= 100) { es.visFrom = f; es.visTo = f + 149;
                for (int d : { 1, -1 }) { G.hNow = d; S->tl1 = G; std::map<std::string, int> b; drawn(&b); if (b["Rly"] + b["BO"] + b["BD"] > 0) { dirUsed = d; nUp = b["Rly"] + b["BO"] + b["BD"]; break; } } }
            chk(dirUsed != 0, "a view with Rly / BO / BD badges found (" + std::to_string(nUp) + " drawn, candles " + std::to_string(es.visFrom) + "-" + std::to_string(es.visTo) + ")");
            G.hNow = 0; S->tl1 = G; std::map<std::string, int> b0; drawn(&b0);
            { const int nc0 = cobsIn(); chk(b0["Rly"] == 0 && b0["BO"] + b0["BD"] <= bigIn() + nc0, "the same view, the hour grey and the 3-hour with them: no Rly, BO / BD only in 1.8x+ waves or a drawn Cob's break (2.13.2 / 2.13.4: " + std::to_string(b0["BO"] + b0["BD"]) + " of " + std::to_string(bigIn()) + " + " + std::to_string(nc0) + ") - the 3-hour no longer decides"); }
            G.hNow = -dirUsed; S->tl1 = G; std::map<std::string, int> b1; drawn(&b1); const int other = expRly(G, true);
            chk(b1["Rly"] <= other, "the hour the other way: only Rlys of that way (" + std::to_string(b1["Rly"]) + ", the logic's " + std::to_string(other) + ")");
            G.hNow = dirUsed; S->tl1 = G; G3.hNow = 0; G3.dNow = 0; S->tl = G3; std::map<std::string, int> b2; drawn(&b2);
            chk(b2["Rly"] + b2["BO"] + b2["BD"] == nUp, "the hour with them, the 3-hour grey: the same " + std::to_string(nUp) + " Rly / BO / BD drawn (the hourly decides)");
            S->tl1Ok = false; std::map<std::string, int> b5; drawn(&b5); { const int nc5 = cobsIn(); chk(b5["Rly"] == 0 && b5["BO"] + b5["BD"] <= bigIn() + nc5, "no hourly timeline: no Rly; BO / BD only in 1.8x+ waves or a drawn Cob's break (2.13.2 / 2.13.4: " + std::to_string(b5["BO"] + b5["BD"]) + ")"); }
            es.visFrom = (int)es.bars.size() - 150; es.visTo = (int)es.bars.size() - 1; S->alMs = -100000; x->calc(0); chk(S->tl1Ok, "the next read rebuilds it"); }
        {   S->cbxMs = -100000; x->cobBoxPublish(*S); cbx::Line L; std::string cv;
            chk(bb::bbGet("LRA_CBX_ES", cv) && cbx::decode("ES", cv, cbxSteadyMs(), L) && L.al.h3 == swc::hrAt(S->tl1, S->formBar.t), "the Trend chip's second arrow = the hourly colour now (" + std::to_string(L.al.h3) + ")");
            chk(L.sig.k == 0 || L.sig.k == 'C' || swc::hrShow(S->tl1, L.sig.t, L.sig.dir), "the Signal chip: a Cob or a Rly with the hourly colour"); }
        {   // the market closed (the weekend): the last hour counts as closed
            swcTestClock = (long long)es.bars.back().time + 2 * 86400; S->cbxMs = -100000; S->tcK = LLONG_MIN; x->cobBoxPublish(*S); cbx::Line L; std::string cv;
            const int want = swc::hrClosedNow(S->E.B, &S->formBar, 180, "ES", 0.25);
            chk(bb::bbGet("LRA_CBX_ES", cv) && cbx::decode("ES", cv, cbxSteadyMs(), L) && L.al.h3 == want && S->tcH1 == want, "market closed: the Trend chip's hourly arrow with the last hour closed (" + std::to_string(want) + ")"); }
        x->destroy(); delete x;
        { std::string v; chk(!bb::bbGet("LRA_ALN1_ES", v) || v.empty(), "the chart removed: its hourly post goes with it"); } }
    std::printf("t_hr2129: %d pass, %d fail\n", np, nf);
    return nf ? 1 : 0;
}
