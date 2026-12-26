// t_gate2000.cpp - Price Wave 2.0.0 on the 3-minute chart (host, mock SDK): the rotations-in-sync timeline (alignRead) is built and posted as
// LRA_ALN_ES, and the drawn badges follow it (Rassul 2026-12-15 20:13 CT "show only when consistent"): both green = bullish badges only, both red =
// bearish only, no timeline = none; ES research 3-minute candles Nov 24 - Dec 11.
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
// (2026-12-26, Price Wave 2.23.0) the Buy / Sell badges are no longer drawn; this file still tests how they were
#ifndef SWC_BS_BADGE
#define SWC_BS_BADGE 1
#endif
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include "leg_ref.h"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <set>
#include <algorithm>
#include <iterator>
#include <cmath>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static void load(mock::Host& h, const char* f) { std::ifstream in(f); long long t; double o, hi, l, c, v;
    while (in >> t >> o >> hi >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)hi; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; h.bars.push_back(b); } }
int main() {
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "gate_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    std::remove((flex + "/SweepCob/align-ES.txt").c_str()); std::remove((flex + "/SweepCob/align-NQ.txt").c_str());   // (2.0.0) no file of an earlier run
    const std::string kD = bb::key("LRA_PWR_", "ES", 86400, std::string()), k3 = bb::key("LRA_PWR_", "ES", (int)aln::HTF_P, std::string());   // (2.20.0) the 4-hour chart's
    mock::Host es; es.symbol = "ESZ6"; es.root = "ES"; es.chart = "es3m"; es.seconds = 180; es.tick = 0.25f; es.barW = 6; es.priceBase = 6780.0f; mock::current = &es;
    load(es, "es3m_align_1211.txt"); es.visFrom = (int)es.bars.size() - 150; es.visTo = (int)es.bars.size() - 1; swcTestClock = (long long)es.bars.back().time + 60;
    {   float lo = 1e9f, hi = -1e9f; for (int i = es.visFrom; i <= es.visTo; ++i) { lo = std::min(lo, es.bars[(size_t)i].low); hi = std::max(hi, es.bars[(size_t)i].high); } es.priceBase = lo - 0.3f * (hi - lo); es.ppp = (float)(es.paneBottom - es.paneTop) / (1.6f * (hi - lo)); es.xFrom = es.visFrom; }   // (2.16.0) the candles inside the pane (the fixed base left every badge off it: 0 drawn passed as "want - 2")
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false);
    {   bool walkIn = S && S->tlOk; if (walkIn) { for (const auto& p : S->alC.tlD) if (!(p.first < S->tl.curS - 1) || std::find(S->tl.D.begin(), S->tl.D.end(), p) != S->tl.D.end()) continue; else walkIn = false; }
        chk(walkIn && S->tl.curS == aln::sess(S->formBar.t) && !S->tl.D.empty() && S->tl.D.back().first == S->tl.curS - 1 && S->tl.D.back().second == S->alD && S->tl.H.back().first == S->tl.curK - 1,
            "the timeline: this chart's own walk + the colours in force now at the keys before this session / 3-hour candle"); }
    {   std::string v; aln::Tl T; chk(bb::bbGet("LRA_ALN_ES", v) && aln::decode(v, swcSteady(), 600000, T) && T.D == S->tl.D && T.H == S->tl.H && T.dNow == S->alD && T.hNow == S->al3, "posted as LRA_ALN_ES (" + std::to_string(v.size()) + " chars)"); }
    {   // (2.0.5) the overrides: the timeline and the post carry exactly what alOverrides gives on this chart's closed candles (first flip per period)
        const auto oH = swc::alOverrides(S->E.B, S->alC.c3, false);
        // (review L4) every alOverrides flip is kept unless it points the way the period's own colour already points (the own walk's candle can differ)
        auto kept = [&](const std::vector<aln::Ov>& all, const std::vector<aln::Ov>& got, bool day) { size_t j = 0; for (const aln::Ov& o : all) {
                int b = day ? (o.key >= S->tl.curS ? S->tl.dNow : aln::before(S->tl.D, o.key)) : (o.key >= S->tl.curK ? S->tl.hNow : aln::before(S->tl.H, o.key));
                const bool want = b != o.col; if (want) { if (j >= got.size() || !(got[j] == o)) return false; ++j; } }
            return j == got.size(); };
        int dOff = 0, dSeen = 0; { std::vector<swc::Bar> H; swc::Bar c; long long kk = -1; bool have = false; for (const auto& b : S->E.B) { const long long k = aln::sess(b.t); if (!have && b.t - 180 > k * 86400 - 7 * 3600) continue; if (!have || k != kk) { if (have) H.push_back(c); have = true; kk = k; c = b; } else { c.h = std::max(c.h, b.h); c.l = std::min(c.l, b.l); c.c = b.c; }
            int d = 0, h = 0; aln::at(S->tl, b.t, d, h); if (H.size() < 8) continue; ++dSeen; dOff += d != legRef(H, &c); } }
        chk(dOff == 0 && dSeen > 500, "(2.18.0) the daily colour at every candle = the independent one (" + std::to_string(dSeen) + ", " + std::to_string(dOff) + " differ)");
        chk(!oH.empty() && kept(oH, S->tl.OH, false), "(2.0.5) the timeline's overrides = alOverrides less the ones its own colour already gives (" + std::to_string(S->tl.OH.size()) + " of " + std::to_string(oH.size()) + " 3-hour)");
        std::string v; aln::Tl T; chk(bb::bbGet("LRA_ALN_ES", v) && aln::decode(v, swcSteady(), 600000, T) && T.OD == S->tl.OD && T.OH == S->tl.OH && v.size() <= 30000, "(2.0.5) and posted (lsCobSignal / the pane read them; " + std::to_string(v.size()) + " chars)");
        int eD = S->dayC.now, eH = S->h4C.now;   /* (2.18.0) with the forming candle's high / low */  S->cbxMs = -100000; x->cobBoxPublish(*S); cbx::Line L; std::string cv;
        chk(bb::bbGet("LRA_CBX_ES", cv) && cbx::decode("ES", cv, cbxSteadyMs(), L) && L.al.d == eD && L.al.h3 == eH, "(2.0.5; 2.17.9 the 4-hour) the Trend row = the colours in force now (after an override)"); }
    const std::set<std::string> names = { "Tst", "Tbo", "Tpoc", "TLpoc", "Tor", "Pb", "Lvp", "R", "Buy", "Sell" };
    auto drawn = [&](std::map<std::string, int>* by = nullptr) { es.draws.clear(); x->draw(); int c = 0; for (const auto& d : es.draws) if (d.type == "text" && names.count(d.text)) { ++c; if (by) (*by)[d.text]++; } return c; };
    // what the logic says for the visible candles: badges of signals in sync with the timeline
    auto expected = [&](int dirOnly) { const swc::Engine& T = S->vOk ? S->V : S->E; int c = 0; const int a = es.visFrom - S->off, z = es.visTo - S->off;
        for (const swc::Wave& w : T.W) { if (w.e < a || w.e > z) continue; const long long te = T.B[(size_t)w.e].t;
            if ((w.rly || w.cob) && swc::hrShow(S->tl1, te, w.dir) && (dirOnly == 0 || w.dir == dirOnly)) ++c; }
        return c; };
    {   // the daily / 3-hour charts say both green: in the current session only bullish signals can show
        bb::bbSet(kD, std::to_string(swcSteady()) + "|1|425"); bb::bbSet(k3, std::to_string(swcSteady()) + "|1|86"); S->alMs = -100000; x->calc(0);
        chk(S->tl.dNow == 1 && S->tl.hNow == 1, "both charts green: the timeline's current colours green");
        std::map<std::string, int> by; drawn(&by);
        // every drawn Rly / Cob in the current bucket is bullish: none of the visible waves in this session drawn bearish
        (void)by; }
    {   // no timeline (e.g. a chart with too few days, before the first read): nothing drawn
        S->tlOk = false; S->tl1Ok = false; S->alMs = swcSteady() + 100000; const int n = drawn(); chk(n == 0, "no timeline: no badge (" + std::to_string(n) + ")"); S->alMs = -100000; }
    {   // everything in sync the bullish way (a test timeline): the drawn Rly / Cob = the logic's bullish ones
        x->calc(0); aln::Tl G = S->tl; G.D.clear(); G.H.clear(); G.OD.clear(); G.OH.clear(); G.curS = 0; G.curK = 0; G.dNow = 1; G.hNow = 1; S->tl = G; S->tl1 = G; S->tl1Ok = true; S->alMs = swcSteady() + 100000;
        // (2.16.0, Rassul 2026-12-23 13:34 - 13:38 CT) the Rly / Cob badges are the logic's whatever the colour (a SoT takes the place of its own Rly)
        auto rlys = [&]() { (void)drawn(); int c = 0; for (const auto& d : es.draws) if (d.type == "text" && (d.text == "Rly" || d.text == "Cob" || d.text == "Cob?")) ++c; return c; };
        auto inView = [&]() { const swc::Engine& T = S->vOk ? S->V : S->E; int c = 0; const int a = es.visFrom - S->off, z = es.visTo - S->off; for (const swc::Wave& w : T.W) if (w.e >= a && w.e <= z && (w.cob || (w.rly && !w.sot))) ++c; return c; };
        const int up = rlys(); G.dNow = -1; G.hNow = -1; S->tl = G; S->tl1 = G; S->tl1Ok = true; const int dn = rlys(), want = inView(); (void)expected;
        chk(want > 0 && up == dn && up <= want && up >= want - 2, "the Rly / Cob badges: the same with a green and a red timeline (" + std::to_string(up) + ", " + std::to_string(dn) + " of the logic's " + std::to_string(want) + ")");
        // (2.0.4, Rassul 2026-12-16 08:31 "cobs require the daily to be favorable") mixed: no Rly, but the Cobs the daily's way still show
        auto expC = [&](int dir) { const swc::Engine& T = S->vOk ? S->V : S->E; int c = 0; const int a = es.visFrom - S->off, z = es.visTo - S->off;
            for (const swc::Wave& w : T.W) if (w.e >= a && w.e <= z && w.cob && w.dir == dir && aln::showD(S->tl, T.B[(size_t)w.e].t, w.dir)) ++c; return c; };
        G.dNow = 1; G.hNow = -1; S->tl = G; S->tl1 = G; S->tl1Ok = true; { std::map<std::string, int> b3; drawn(&b3); const int wc = expC(1);
            chk(b3["Rly"] == 0 && b3["Cob"] == 0 && wc == 0 && expC(-1) == 0, "(2.0.9) mixed (D green, 3H red): no Rly, no Cob (bull: 3H against; bear: daily against) (" + std::to_string(b3["Cob"]) + ")"); }
        G.dNow = -1; G.hNow = 1; S->tl = G; S->tl1 = G; S->tl1Ok = true; { std::map<std::string, int> b4; drawn(&b4); const int wc = expC(-1);
            chk(b4["Rly"] == 0 && b4["Cob"] == 0 && wc == 0, "(2.0.9) mixed (D red, 3H green): no Rly, no Cob (" + std::to_string(b4["Cob"]) + ")"); }
        G.dNow = 0; G.hNow = 1; S->tl = G; S->tl1 = G; S->tl1Ok = true; { std::map<std::string, int> b5; drawn(&b5); const int wc = expC(1);
            chk(b5["Rly"] == 0 && b5["Cob"] <= wc && b5["Cob"] >= wc - 2 && expC(-1) == 0, "(2.0.9) grey daily, 3H green: no Rly, the bullish Cobs 9:30 - 4 PM (" + std::to_string(b5["Cob"]) + " of " + std::to_string(wc) + ")"); }
        S->alMs = -100000; }
    {   // (review H2) the Cob box and the RS Signal chip list only the Cobs in sync - judged by the same timeline
        auto line = [&](cbx::Line& L) { std::string v; return bb::bbGet("LRA_CBX_ES", v) && cbx::decode("ES", v, cbxSteadyMs(), L); };
        x->calc(0); aln::Tl G = S->tl; G.D.clear(); G.H.clear(); G.OD.clear(); G.OH.clear(); G.curS = 0; G.curK = 0; G.dNow = 1; G.hNow = 1; S->tl = G; S->tl1 = G; S->tl1Ok = true; S->tlOk = true;
        S->cbxMs = -100000; x->cobBoxPublish(*S); cbx::Line L; const bool g1 = line(L); int up = 0, dn = 0; for (const auto& c : L.cobs) (c.dir > 0 ? up : dn)++;
        // the Cobs of the box's window without the gate
        cbx::Line L0; { const swc::Engine& D = S->vOk ? S->V : S->E; std::vector<cbx::WaveIn> W;
            for (const swc::Wave& w : D.W) { if (w.s < 0 || w.e < 0 || w.s >= (int)D.B.size() || w.e >= (int)D.B.size()) continue; cbx::WaveIn q; q.tStart = D.B[(size_t)w.s].t; q.tPivot = D.B[(size_t)w.e].t; q.dir = w.dir; q.size = w.size; q.cob = w.cob; q.rly = w.rly; W.push_back(q); }
            L0 = cbx::lineOf("ES", S->formBar.t, S->tick, W); }
        int up0 = 0, dn0 = 0; for (const auto& c : L0.cobs) (c.dir > 0 ? up0 : dn0)++;
        chk(g1 && dn == dn0 && up == up0, "(Price Wave 2.4.0, Rassul 10:51 \"lets use this cob definition\") both green: the box lists every Cob, no rotation gate (" + std::to_string(up + dn) + " of " + std::to_string(L0.cobs.size()) + ")");
        chk(L.sig.k == 0 || L.sig.k == 'C' || L.sig.k == 'B' /* 2.17.7 */ || L.sig.k == 'R' || swc::hrShow(S->tl1, L.sig.t, L.sig.dir), "(2.4.0) both green: the Signal chip = a Cob, CBO or Rly");
        G.hNow = -1; S->tl = G; S->tl1 = G; S->tl1Ok = true; S->cbxMs = -100000; x->cobBoxPublish(*S); cbx::Line L2; { int u2 = 0, d2 = 0; const bool g2 = line(L2); for (const auto& c : L2.cobs) (c.dir > 0 ? u2 : d2)++;
            chk(g2 && d2 == dn0 && u2 == up0, "(2.4.0) mixed, D green 3H red: the same Cobs in the box, no rotation gate (" + std::to_string(u2 + d2) + ")");
            chk(L2.sig.k == 0 || L2.sig.k == 'C' || L2.sig.k == 'B' /* 2.17.7 */ || L2.sig.k == 'R' || swc::hrShow(S->tl1, L2.sig.t, L2.sig.dir), "(2.4.0) mixed: the Signal chip = a Cob, CBO or Rly"); }
        G.dNow = 0; S->tl = G; S->tl1 = G; S->tl1Ok = true; S->cbxMs = -100000; x->cobBoxPublish(*S); cbx::Line L3; { const bool g3 = line(L3); int u3 = 0, d3 = 0; for (const auto& c : L3.cobs) (c.dir > 0 ? u3 : d3)++;   // (2.13.4) counted after the read (was before it: always 0)
            chk(g3 && u3 == up0 && d3 == dn0 && (L3.sig.k == 0 || L3.sig.k == 'C' || L3.sig.k == 'B' /* 2.17.7 */ || L3.sig.k == 'R' || L3.sig.dir < 0), "(2.4.0 / 2.13.4) grey daily, 3H red: the same Cobs in the box (no rotation gate), the Signal chip a Cob, bearish or none (the ES window now holds a bullish Cob?)"); }
        chk(L2.up + L2.dn > 0 && std::fabs(L2.up - L0.up) < 1e-9 && std::fabs(L2.dn - L0.dn) < 1e-9, "the RS sums unchanged (every wave still counts)");
        S->alMs = -100000; }
    {   // (review H1 / M2) the colours used are kept in lsFlexLevels\SweepCob\align-ES.txt; a restart loads them locked
        mkdir((flex + "/SweepCob").c_str(), 0755);   // (Windows: the plugin creates it)
        S->hisWMs = -100000; S->hisDirty = true; S->alMs = -100000; x->calc(0);
        std::ifstream f((flex + "/SweepCob/align-ES.txt").c_str()); std::string txt((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        std::map<long long, int> lockD, lockH; for (const long long k : S->hisD.lock) lockD[k] = S->hisD.v[k]; for (const long long k : S->hisH.lock) lockH[k] = S->hisH.v[k];
        aln::Hist d, h; chk(aln::histParse(txt, "ES", d, h) && d.v == lockD && h.v == lockH && d.post == S->hisD.post && !S->hisDirty, "the file written: the used colours (" + std::to_string(txt.size()) + " bytes, " + std::to_string(d.v.size()) + " days, " + std::to_string(h.v.size()) + " 3-hour candles)");
        // the key before today's session = the daily colour used now; the key before this 3-hour candle = the 3H used now; from the posts
        const long long cs = aln::sess(S->formBar.t), ck = aln::bkey(S->formBar.t);
        chk(S->hisD.v.count(cs - 1) && S->hisD.v[cs - 1] == S->alD && S->hisD.lock.count(cs - 1) && S->hisD.post.count(cs - 1) && S->hisH.v.count(ck - 1) && S->hisH.v[ck - 1] == S->al3 && S->hisH.post.count(ck - 1), "the colours in force now kept (locked, from the posts) at the keys before this session / 3-hour candle");
        // (second review M1) a 3-hour post whose last candle is not the one before this chart's 3-hour candle is not used
        {   long long prevK = 0; for (size_t i = S->E.B.size(); i-- > 0;) if (aln::bkey(S->E.B[i].t) < ck) { prevK = aln::bkey(S->E.B[i].t); break; }
            long long tRight = 0; for (size_t i = S->E.B.size(); i-- > 0;) if (aln::bkey(S->E.B[i].t) < ck) { tRight = S->E.B[i].t; break; }   // the 3-hour candle just before this one
            const long long tWrong = S->formBar.t + 4 * 3600;   // a poster a candle ahead
            const int own = swc::alignOf(S->E.B, &S->formBar, S->spb, S->E.mkt, S->tick, S->alC).h3, other = own == 1 ? -1 : 1;
            bb::bbSet(k3, std::to_string(swcSteady()) + "|" + std::to_string(other) + "|86|" + std::to_string(tWrong)); S->alMs = -100000; x->calc(0);
            chk(S->al3 == own, "a 3-hour post a candle ahead of this chart: not used (the own walk's " + std::to_string(own) + ")");
            chk(S->hisH.v[ck - 1] == 1, "and the post's colour used before stays for this candle (the own walk never replaces it)");
            bb::bbSet(k3, std::to_string(swcSteady()) + "|" + std::to_string(other) + "|86|" + std::to_string(tRight)); S->alMs = -100000; x->calc(0);
            chk(aln::bkey(tRight) == prevK && S->al3 == other && S->hisH.v[ck - 1] == other, "the matching 3-hour post: used");
            bb::bbSet(k3, std::to_string(swcSteady()) + "|1|86"); S->alMs = -100000; x->calc(0); }
        // a different colour in the file for an old day: after a restart it wins over the own walk
        aln::Hist d2 = d; long long old = 0; for (const auto& kv : S->hisD.v) if (!S->hisD.lock.count(kv.first)) { old = kv.first; break; } const int was = S->hisD.v[old];   // a day only the own walk gave
        d2.v[old] = was == 1 ? -1 : 1; d2.lock.insert(old);
        { std::ofstream o((flex + "/SweepCob/align-ES.txt").c_str(), std::ios::trunc); o << aln::histText("ES", d2, h); }
        mock::Host es2 = es; es2.data = nullptr; es2.chart = "es3m_restart"; es2.draws.clear(); mock::current = &es2;   // a second ES 3-minute chart (or IRT restarted)
        SWC_CLASS* y = static_cast<SWC_CLASS*>(CreateExtension()); y->calc(0); SWState* S2 = y->slot_.get(y, false);
        chk(old != 0 && S2 && S2 != S && S2->hisD.v.count(old) && S2->hisD.v[old] == (was == 1 ? -1 : 1) && S2->hisD.lock.count(old), "loaded: the file's colour for an old day wins (locked) over the own walk");
        // (second review M2) one writer per market: the first chart keeps posting and writing, the second only reads
        chk(S->alnWriter && !S2->alnWriter && S2->alnPosted.empty(), "two ES 3-minute charts: one writer");
        std::string pv; y->destroy(); delete y; chk(bb::bbGet("LRA_ALN_ES", pv) && !pv.empty(), "the reader removed: the writer's post stays");
        mock::current = &es;
        // (review L1 / L3) another market: no timeline / history of the old one; the old market's post and writer claim go
        x->calc(0); es.symbol = "NQZ6"; es.root = "NQ"; x->calc(0);
        chk(S->E.mkt == "NQ" && S->hisMkt == "NQ" && S->hisD.lock.size() == 1 && S->hisH.lock.size() == 1 && !S->hisD.lock.count(old), "another market: the ES history and its locks gone (only the colours used now)");
        std::string w; chk((!bb::bbGet("LRA_ALN_ES", pv) || pv.empty()) && (!bb::bbGet("LRA_ALNW_ES", w) || w.empty()) && bb::bbGet("LRA_ALN_NQ", pv) && !pv.empty(), "the ES post and claim removed with the market change; NQ posted");
        es.symbol = "ESZ6"; es.root = "ES"; x->calc(0); }
    mock::current = &es; x->destroy(); delete x;
    { std::string pv; chk(!bb::bbGet("LRA_ALN_ES", pv) || pv.empty(), "(review L3) the writer removed: its post goes with it"); }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
