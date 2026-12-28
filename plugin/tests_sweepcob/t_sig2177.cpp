// 2.17.7 (Rassul 2026-12-24 09:43 CT "include CBO in the Signal ,  it says for upto 1hr", 09:44 "lets limit to SR CBO and Cob"): the Signal row = the
// newest of a market's SR, CBO / CBD, Cob and (09:46 "to include Rly also") Rly, for 1 hour; and a Rly prints only when the daily and the 3-hour chip both
// point its way (09:46 "the rly occurs when the daily and 3 hr are aligned so both have the up chips"). The rules alone, the post there and back, the real indicator.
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
int main() {
    using namespace cbx; const long long T = 20811LL * 86400 + 9 * 3600 + 45 * 60;   // 9:45 AM
    auto line = [&](int cobAgo, int cobDir, int cboAgo, int cboDir, int rlyAgo = -1, int rlyDir = 1, int daily = 1) { std::vector<WaveIn> W; if (cobAgo >= 0) { WaveIn w; w.tStart = T - cobAgo * 60 - 900; w.tPivot = T - cobAgo * 60; w.dir = cobDir; w.size = 5; w.cob = true; w.lv = "ONL"; W.push_back(w); }
        if (rlyAgo >= 0) { WaveIn w; w.tStart = T - rlyAgo * 60 - 900; w.tPivot = T - rlyAgo * 60; w.dir = rlyDir; w.size = 5; w.rly = true; W.push_back(w); std::stable_sort(W.begin(), W.end(), [](const WaveIn& a, const WaveIn& b) { return a.tPivot < b.tPivot; }); }
        Line L = lineOf("ES", T, 0.25, W); L.al.ok = true; L.al.d = daily; if (cboAgo >= 0) addCbo(L, T - cboAgo * 60, cboDir, "PHL/PDL"); return L; };
    auto chip = [&](const Line& L, int srAgo, int srDir) { Line R; const bool ok = decode("ES", encode(1000, L), 2000, R); std::vector<RsChip> v = { rsChip("ES", ok ? &R : nullptr, T) }; std::vector<SrIn> in; if (srAgo >= 0) { SrIn s; s.mkt = "ES"; s.dir = srDir; s.t = T - srAgo * 60; s.lv = "ONH"; in.push_back(s); } attachSR(v, in, T);
        const RsChip& c = v[0]; const int k = c.sigKind(); return k == 2 ? c.sigTop() + (c.sig.dir > 0 ? " up" : " dn") : k == 1 ? c.srTop() + (c.sr.dir > 0 ? " up" : " dn") : std::string("-"); };
    {   // (1.23.0, Rassul 2026-12-24 18:49 CT "remove stop runs from the signals, we will only have cob CBO and Rly there")
        int n = 0, sr = 0, dif = 0, on = 0; for (int co : { -1, 6, 61 }) for (int bo : { -1, 12, 61 }) for (int ry : { -1, 9 }) for (int s : { -1, 1, 8, 30 }) for (int sd : { 1, -1 }) for (int dy : { 1, 0, -1 }) { const std::string a = chip(line(co, 1, bo, 1, ry, 1, dy), s, sd), b = chip(line(co, 1, bo, 1, ry, 1, dy), -1, 1); ++n; sr += a.compare(0, 2, "SR") == 0; dif += a != b; on += a != "-"; }
        chk(!SIG_SR && sr == 0 && dif == 0 && on > 0, "no stop run on the Signal row, whatever else there is: " + std::to_string(n) + " mixes, " + std::to_string(on) + " with a Cob, CBO or Rly"); }
    SIG_SR = true;   // the rule of 1.11.0 - 1.22.0, kept behind the switch
    struct C { int co, cd, bo, bd, sr, sd; const char* want; };
    const C cs[] = { { -1, 1, 12, 1, 30, 1, "CBO PHL up" }, { -1, 1, 12, -1, 30, 1, "CBD PHL dn" }, { 6, 1, 12, 1, 30, 1, "Cob ONL up" }, { 20, -1, 12, 1, 30, 1, "CBO PHL up" }, { 20, 1, 12, 1, 3, -1, "SR ONH dn" }, { 12, 1, 12, 1, 12, 1, "Cob ONL up" }, { -1, 1, 12, 1, 12, 1, "CBO PHL up" },
        { -1, 1, 60, 1, -1, 1, "CBO PHL up" }, { -1, 1, 61, 1, -1, 1, "-" }, { 61, 1, -1, 1, 60, 1, "SR ONH up" }, { 61, 1, -1, 1, 61, 1, "-" }, { 60, 1, -1, 1, -1, 1, "Cob ONL up" }, { -1, 1, -1, 1, -1, 1, "-" }, { 90, 1, 75, 1, 89, 1, "-" } };
    for (const C& c : cs) { const std::string w0 = c.want; const std::string g = chip(line(c.co, c.cd, c.bo, c.bd, -1, 1, w0.size() > 2 && w0.substr(w0.size() - 2) == "dn" ? -1 : 1), c.sr, c.sd); chk(g == c.want, "Cob " + std::to_string(c.co) + ", CBO " + std::to_string(c.bo) + ", SR " + std::to_string(c.sr) + " minutes ago (-1 none): " + g + (g == c.want ? "" : std::string("; wanted ") + c.want)); }
    struct Q { int ry, rd, co, bo, sr; const char* want; }; const Q qs[] = { { 5, 1, -1, -1, -1, "Rly up" }, { 5, -1, 20, 10, 8, "Rly dn" }, { 10, 1, -1, 5, 30, "CBO PHL up" }, { 10, 1, 4, -1, 30, "Cob ONL up" }, { 10, 1, -1, -1, 3, "SR ONH dn" }, { 10, 1, -1, 10, -1, "CBO PHL up" }, { 60, 1, -1, -1, -1, "Rly up" }, { 61, 1, -1, -1, -1, "-" }, { 61, 1, -1, -1, 50, "SR ONH up" } };
    for (const Q& c : qs) { const std::string w0 = c.want; const int dd = w0.size() > 2 && w0.substr(w0.size() - 2) == "dn" ? -1 : 1; const std::string g = chip(line(c.co, 1, c.bo, 1, c.ry, c.rd, dd), c.sr, dd); chk(g == c.want, "Rly " + std::to_string(c.ry) + ", Cob " + std::to_string(c.co) + ", CBO " + std::to_string(c.bo) + ", SR " + std::to_string(c.sr) + " minutes ago: " + g + (g == c.want ? "" : std::string("; wanted ") + c.want)); }
    struct G { int co, cd, bo, bd, ry, rd, sr, sd, day; const char* want; }; const G gs[] = {   // (2.17.8, 10:18 "the starting point will be the dly rotaion chip") nothing against it, nothing with a "-"
        { 5, 1, -1, 1, -1, 1, 30, 1, 1, "Cob ONL up" }, { 5, 1, -1, 1, -1, 1, 30, 1, -1, "-" }, { 5, 1, -1, 1, -1, 1, 30, 1, 0, "-" }, /* (2.39.0) a CBO / CBD only with the daily */ { -1, 1, 5, -1, -1, 1, 30, 1, 1, "SR ONH up" }, { -1, 1, 5, 1, -1, 1, 30, 1, 0, "-" }, { -1, 1, 5, 1, -1, 1, 30, 1, -1, "-" }, { -1, 1, 5, 1, -1, 1, -1, 1, 1, "CBO PHL up" }, { -1, 1, 5, -1, -1, 1, 30, 1, -1, "CBD PHL dn" },
        { -1, 1, -1, 1, 5, -1, 2, -1, -1, "SR ONH dn" }, { -1, 1, -1, 1, 5, -1, 2, 1, -1, "Rly dn" }, { -1, 1, -1, 1, -1, 1, 2, -1, 1, "-" }, { -1, 1, -1, 1, -1, 1, 2, 1, 1, "SR ONH up" }, { -1, 1, -1, 1, -1, 1, 2, 1, 0, "-" } };
    for (const G& c : gs) { const std::string g = chip(line(c.co, c.cd, c.bo, c.bd, c.ry, c.rd, c.day), c.sr, c.sd); chk(g == c.want, std::string("daily ") + (c.day > 0 ? "up" : c.day < 0 ? "down" : "-") + ": " + g + (g == c.want ? "" : std::string("; wanted ") + c.want)); }
    SIG_SR = false;
    {   Line L = line(-1, 1, -1, 1); addCbo(L, T + 180, 1, "PHL"); addCbo(L, T - 60, 0, "PHL"); addCbo(L, 0, 1, "PHL"); chk(L.sig.k == 0, "a candle still ahead, no direction, no time: nothing"); }
    // ---- the real indicator: what it posts = the newest closed CBO / Cob of the view it draws, on every candle; and what is left after an hour
    setenv("TZ", "UTC", 1); tzset(); const std::string root = "sig2177_tmp"; for (const char* d : { "", "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755); setenv("USERPROFILE", root.c_str(), 1);
    int nB = 0, nC = 0, nR = 0, bad = 0, seen = 0, rl = 0, rlBad = 0, dhBad = 0, dhN = 0, cb = 0, cbBad = 0, bk = 0, bkBad = 0, boN = 0, boAg = 0, srU = 0, srD = 0, sr0 = 0; struct F { const char* f; const char* sym; const char* rt; float tick; };
    for (const F& q : { F{ "es3m_align_1211.txt", "ESZ6", "ES", 0.25f }, F{ "gc3m_1218_1600.txt", "GCG7", "GC", 0.1f }, F{ "hg3m_1211_1218.txt", "HGH7", "HG", 0.0005f }, F{ "cl3m_1211_1218.txt", "CLG7", "CL", 0.01f } }) {
        mock::Host h; h.symbol = q.sym; h.root = q.rt; h.chart = std::string("sig") + q.rt; h.seconds = 180; h.tick = q.tick; h.barW = 6; mock::current = &h; std::vector<mock::Bar> A;
        { std::ifstream in(q.f); long long t; double o, hi, l, c, v; while (in >> t >> o >> hi >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)hi; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; A.push_back(b); } }
        if (A.size() < 1500) { chk(false, std::string("no candles in ") + q.f); continue; } const size_t n0 = A.size() - 1100; h.priceBase = A[n0].close - 40 * q.tick; h.bars.assign(A.begin(), A.begin() + (long)n0); h.visTo = (int)n0 - 1; h.visFrom = h.visTo - 149; swcTestClock = (long long)h.bars.back().time - 60;
        SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false); if (!S) { chk(false, "state"); continue; }
        for (size_t n = n0; n <= A.size(); ++n) { if (n > n0) h.bars.push_back(A[n - 1]); h.visTo = (int)n - 1; h.visFrom = h.visTo - 149; swcTestClock = (long long)h.bars.back().time - 60; S->alMs = -100000; x->calc(0); S->cbxMs = -100000; x->cobBoxPublish(*S);
            Line L; std::string v; if (!bb::bbGet(std::string("LRA_CBX_") + S->E.mkt, v) || !decode(S->E.mkt, v, cbxSteadyMs(), L)) { ++bad; continue; }
            const swc::Engine& D = S->vOk ? S->V : S->E; char k = 0; long long t = 0; int dir = 0; std::string lv;
            for (const swc::Wave& w : D.W) if (w.cob && w.e >= 0 && w.e < (int)D.B.size() && D.B[(size_t)w.e].t >= t && D.B[(size_t)w.e].t <= S->formBar.t) { k = 'C'; t = D.B[(size_t)w.e].t; dir = w.dir; lv = swc::cobKey(w); }
            for (const swc::Wave& w : D.W) if (w.rly && !w.cob && w.e >= 0 && w.e < (int)D.B.size() && D.B[(size_t)w.e].t > t && D.B[(size_t)w.e].t <= S->formBar.t) { k = 'R'; t = D.B[(size_t)w.e].t; dir = w.dir; lv.clear(); }
            for (const swc::BrkSig& g : swc::brkSignals(S->E, &D)) if (g.cbo && (S->E.B[(size_t)g.bar].t > t || (S->E.B[(size_t)g.bar].t == t && k == 'R'))) { k = 'B'; t = S->E.B[(size_t)g.bar].t; dir = g.dir; lv = g.swept; }
            ++seen; if (L.sig.k != k || (k && (L.sig.t != t || L.sig.dir != dir || L.sig.lv != clean(lv.substr(0, lv.find('/')))))) { if (++bad < 4) std::printf("  %s candle %zu: posted %c %lld %s, should be %c %lld %s\n", q.rt, n, L.sig.k ? L.sig.k : '-', L.sig.t, L.sig.lv.c_str(), k ? k : '-', t, lv.c_str()); }
            const RsChip c = rsChip(S->E.mkt, &L, S->formBar.t); const bool on = k && S->formBar.t - t <= 3600 && (k == 'B' || L.al.d == dir);   /* (2.22.0) a CBO / CBD needs no daily */ if ((c.sigKind() == 2) != on) ++bad; if (on) (k == 'B' ? nB : k == 'R' ? nR : nC)++;
            for (const swc::Wave& w : D.W) if (w.rly && w.conf >= 0 && w.conf < (int)D.B.size()) { int d = 0, h3 = 0; aln::at(S->tl, D.B[(size_t)w.conf].t, d, h3); const int h4 = swc::hrAt(S->tl4, D.B[(size_t)w.conf].t, swc::H4_P); ++rl; if (d != w.dir || h4 != w.dir) ++rlBad;   /* (2.17.9) the 4-hour */ }
            for (const swc::Wave& w : D.W) if (w.cob && w.conf >= 0 && w.conf < (int)D.B.size()) { int d = 0, h3 = 0; aln::at(S->tl, D.B[(size_t)w.conf].t, d, h3); ++cb; if (d != w.dir) ++cbBad; }
            for (const swc::BrkSig& g : D.brk) { int d = 0, h3 = 0; aln::at(S->tl, D.B[(size_t)g.bar].t, d, h3); if (!g.cbo) { ++boN; boAg += d != g.dir; continue; } ++bk; if (d != g.dir) ++bkBad; }   /* (2.19.1) a BO / BD on either side */
            if (n % 60 == 0) { swc::Engine O = S->E; O.dhT.reset(); O.h4T.reset(); O.dhc.reset(); O.B.push_back(S->formBar); for (size_t i = O.B.size() - 400; i + 1 < O.B.size(); ++i) {   /* closed candles */ int a = 0, b = 0, c1 = 0, c2 = 0; swc::dhAt(O, (int)i, a, b); aln::at(S->tl, O.B[i].t, c1, c2); c2 = swc::hrAt(S->tl4, O.B[i].t, swc::H4_P); ++dhN; if (a != c1 || b != c2) { if (++dhBad < 9) std::printf("   %s n %zu candle %lld (bucket %lld, sess %lld): own %d %d, chart %d %d\n", q.rt, n, O.B[i].t, aln::bkey(O.B[i].t) % 8, aln::sess(O.B[i].t), a, b, c1, c2); } } } }
        {   // (2.17.8) the SR badges on the chart: with the daily up only the runs under a low, with it down only those over a high, with a "-" none
            h.visTo = (int)h.bars.size() - 1; h.visFrom = h.visTo - 1400; h.barW = 2; h.xFrom = h.visFrom; float lo = 1e9f, hi = -1e9f; for (int i = h.visFrom; i <= h.visTo; ++i) { lo = std::min(lo, h.bars[(size_t)i].low); hi = std::max(hi, h.bars[(size_t)i].high); } h.priceBase = lo - 0.3f * (hi - lo); h.ppp = (float)(h.paneBottom - h.paneTop) / (1.6f * (hi - lo));
            const aln::Tl keep = S->tl; int c[3] = { 0, 0, 0 }; for (int d = -1; d <= 1; ++d) { aln::Tl G; G.dNow = d; G.hNow = 1; S->tl = G; S->tlOk = true; S->alMs = swcSteady() + 1000000; h.draws.clear(); x->draw(); for (const auto& q : h.draws) if (q.type == "text" && (q.text.rfind("SR ", 0) == 0 || q.text == "SR" || q.text.rfind("SRc", 0) == 0)) ++c[d + 1]; }
            S->tl = keep; S->alMs = -100000; srD += c[0]; sr0 += c[1]; srU += c[2]; }
        x->destroy(); delete x; }
    chk(sr0 == 0 && srU > 0 && srD > 0, "the SR badges on the chart: " + std::to_string(srU) + " with the daily up, " + std::to_string(srD) + " with it down, " + std::to_string(sr0) + " with a dash");
    chk(rl > 100 && rlBad == 0, "every Rly it draws had the daily and the 4-hour chip its way when it was confirmed (" + std::to_string(rl) + " looks, " + std::to_string(rlBad) + " wrong)");
    chk(cb > 100 && cbBad == 0 && bk > 100 && bkBad == 0 && boN > 1000 && boAg > 0, "every Cob it draws had the daily chip its way, every CBO / CBD too (2.39.0); of " + std::to_string(boN) + " BO / BD looks " + std::to_string(boAg) + " had not (" + std::to_string(cb) + " and " + std::to_string(bk) + " looks, " + std::to_string(cbBad) + " Cobs wrong, " + std::to_string(bkBad) + " CBO looks not with the daily)");
    chk(dhN > 5000 && dhBad == 0, "the chips worked out on the candles alone (the other panes) = the price chart's (" + std::to_string(dhN) + ", " + std::to_string(dhBad) + " different)");
    chk(bad == 0 && nB > 20 && nC > 5 && nR > 20, "the real indicator, ES / GC / HG / CL, " + std::to_string(seen) + " candles: the posted signal is the newest CBO, Cob or Rly it draws (" + std::to_string(nB) + " candles with a CBO, " + std::to_string(nC) + " with a Cob, " + std::to_string(nR) + " with a Rly in the last hour, " + std::to_string(bad) + " wrong)");
    std::printf("t_sig2177: %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
