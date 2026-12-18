// t_htf180.cpp - Price Wave 1.80.0 the 3-hour rules on ES 3-hour bars Oct 26 - Dec 8 (the mockup v15 data): Rlys, pullbacks, compact boxes, key-level lines
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <ctime>
static int np = 0, nf = 0; static void chk(bool c, const char* m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m); } }
static long long civ(int y,int m,int d,int H,int Mi){ struct tm t={}; t.tm_year=y-1900;t.tm_mon=m-1;t.tm_mday=d;t.tm_hour=H;t.tm_min=Mi; return (long long)timegm(&t); }
int main() {
    swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, 10800);
    for (const char* fn : { "htf_es3h_a.txt", "htf_es3h_b.txt" }) { std::ifstream in(fn); std::string ln; while (std::getline(in, ln)) { int md, k; double o, h, l, c, v, pv;
        if (std::sscanf(ln.c_str(), "%d|%d|%lf|%lf|%lf|%lf|%lf|%lf", &md, &k, &o, &h, &l, &c, &v, &pv) != 8) continue;
        const long long s0 = civ(2026, md / 100, md % 100, 0, 0) - 7 * 3600; swc::Bar b; b.t = k == 7 ? s0 + 23 * 3600LL : s0 + k * 10800LL + 10800; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; E.addBar(b); } }
    E.poc[1793077200LL]=7721.25; E.poc[1793203200LL]=7754.25; E.poc[1793746800LL]=7530.0; E.poc[1793865600LL]=7593.25; E.poc[1794168000LL]=7420.0; E.poc[1794319200LL]=7544.0; E.poc[1794556800LL]=7608.0; E.poc[1794902400LL]=7425.0; E.poc[1795075200LL]=7324.0; E.poc[1795604400LL]=7021.75; E.poc[1795777200LL]=7246.75; E.poc[1796036400LL]=7340.0; E.poc[1796198400LL]=7426.75; E.poc[1796306400LL]=7339.5;   // the Rlys' Wave POC (MBO, the mockup)
    chk(E.htf(), "3-hour chart = htf");
    const swc::Engine T = swc::liveView(E, nullptr); int rly = 0, pulls = 0, keyed = 0;
    for (size_t k = 0; k < T.W.size(); ++k) { const swc::Wave& w = T.W[k]; if (w.e < 0) continue; struct tm a; time_t xa = (time_t)(T.B[(size_t)w.e].t - 10800); gmtime_r(&xa, &a);
        if (w.rly) { ++rly; std::printf("Rly %+d pivot %02d/%02d %02d:00 %.2f\n", w.dir, a.tm_mon + 1, a.tm_mday, a.tm_hour, w.dir > 0 ? T.B[(size_t)w.e].h : T.B[(size_t)w.e].l); }
        if (w.tst || w.bkt || w.tpoc || w.toi) { ++pulls; const std::string sw = T.pullSwept(w); if (!sw.empty()) ++keyed;
            std::printf("  %s %02d/%02d %02d:00 ret %.0f%% rev %d swept [%s]\n", w.tpoc ? "Tpoc" : w.tst ? "Tst" : w.bkt ? "Tbo" : "Toi", a.tm_mon + 1, a.tm_mday, a.tm_hour, w.ret * 100, w.rev, sw.c_str()); } }
    std::printf("Rly %d, pullbacks %d (keyed %d)\n", rly, pulls, keyed);
    chk(rly >= 10, "3-hour Rlys found (mockup 14 with exact VWAP)");
    chk(pulls >= 5, "3-hour pullbacks found");
    // key-level lines draw
    swc::View v; v.l = 0; v.t = 0; v.r = 3000; v.b = 600; v.first = 0; v.last = (int)T.B.size() - 1; v.bw = 10; v.htf = true; v.lastX = 2600;
    v.X = [](int j) { return 10.0 + j * 10; }; v.Y = [](double p) { return 600 - (p - 6800) * 0.5; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; };
    const std::vector<swc::Prim> K = swc::keyLevelLayout(T, v, 0.25); int lines = 0, labs = 0; std::printf("K %zu L %zu\n", K.size(), T.L.size()); for (const auto& p : K) { if (p.k == 2) ++lines; if (p.k == 1) { ++labs; std::printf("label %s\n", p.s.c_str()); } }
    chk(lines > 20 && labs <= 4, "key-level lines; Dec 8 before its RTH open has no levels yet - no labels");
    {   // the chart up to Dec 7 2 PM (today = Dec 7, its RTH levels known): the unswept levels nearest price labelled
        // (1.99.5) labels only for levels in play (within 1 ATR of the last candle): Dec 7 2 PM has none in play, so Nov 24 2 PM (ONH/AHI 7298.25, LHI, ONL)
        swc::Engine E7; E7.htfMode = true; E7.setMarket("ES", 0.25, 10800); for (const swc::Bar& b : E.B) { if (b.t > civ(2026, 11, 24, 14, 0)) break; E7.addBar(b); }
        const swc::Engine T7 = swc::liveView(E7, nullptr); v.last = (int)T7.B.size() - 1; v.lastX = (int)v.X(v.last) + 5;
        int l7 = 0; for (const auto& p : swc::keyLevelLayout(T7, v, 0.25)) if (p.k == 1) { ++l7; std::printf("Nov 24 label %s\n", p.s.c_str()); }
        chk(l7 >= 1 && l7 <= 4, "Nov 24 2 PM (was Dec 7): 1-4 labels"); { bool sh = false; for (const auto& p : swc::keyLevelLayout(T7, v, 0.25)) if (p.k == 1 && (p.s.find("LLO") != std::string::npos || p.s.find("AHI") != std::string::npos) && p.s.find("LonLO") == std::string::npos && p.s.find("AsiaHI") == std::string::npos) sh = true; chk(sh, "(1.81.0) labels: short names (LLO not LonLO; 2.7.4 Nov 24 2 PM labels only LonLO, being swept)"); } }
    v.htf = false; chk(swc::keyLevelLayout(T, v, 0.25).empty(), "3-min chart: no key-level lines");
    swc::WaveBox b; b.kind = 2; b.jx = 2.13; b.vol = 123456; chk(swc::wbText(b, true) == "2.1x" && swc::wbText(b, false) == "2.1x 123.5k", "compact box text = the ratio only");
    swc::WaveBox b0; b0.vol = 5000; chk(swc::wbText(b0, true).empty(), "plain box: no text when compact");
    swc::Engine M; M.htfMode = true; M.setMarket("ES", 0.25, 180); chk(!M.htf(), "3-min not htf");
    { swc::Engine N; N.setMarket("ES", 0.25, 10800); chk(!N.htf(), "(1.82.0) the normal Price Wave on a 3-hour chart: not htf (only lsPriceWaveHTF)"); }
    { int wl = 0; for (const auto& p : K) if (p.k == 2 && p.col == 0x00FFFFFF) ++wl; std::printf("white level lines %d\n", wl); chk(wl >= 15, "(1.81.0) a white line per Rly / keyed test (14 Rlys + 8 tests)"); }
    {   // (1.83.0) the HTF panes
        swc::View pv; pv.l = 0; pv.t = 0; pv.r = 3000; pv.b = 92; pv.first = 0; pv.last = (int)T.B.size() - 1; pv.bw = 10; pv.lastX = 2600; pv.X = v.X; pv.textW = v.textW;
        const std::vector<swc::Prim> A = swc::htfPaneLayout(T, pv, 0, "Price Wave HTF"), Bv = swc::htfPaneLayout(T, pv, 1, "Wave Volume HTF");
        int ba = 0, bb = 0; bool inA = true, inB = true, titleA = false; for (const auto& p : A) { if (p.k == 0) { ++ba; if (p.y0 < pv.t || p.y1 > pv.b) inA = false; } if (p.k == 1 && p.s == "Price Wave HTF" && p.x0 <= 6 && p.y0 <= 2) titleA = true; }
        for (const auto& p : Bv) if (p.k == 0) { ++bb; if (p.y0 < pv.t || p.y1 > pv.b) inB = false; }
        std::printf("pane blocks %d / %d\n", ba, bb);
        chk(ba >= 30 && bb >= 30 && inA && inB, "(1.83.0) a block per wave in both panes, inside the pane");
        chk(titleA, "(1.83.0) the name at the top left");
        const std::vector<double> vr = swc::htfVolRatios(T); double mx = 0; for (double x : vr) mx = std::max(mx, x); std::printf("max vol ratio %.2f\n", mx); chk(mx > 1.5 && mx < 10, "volume ratios sane"); }
    chk(std::string(swc::VERSION) >= "1.80.0", "version 1.80.0+");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
