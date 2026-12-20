// t_big2132.cpp - Price Wave 2.13.2 (Rassul 2026-12-19 18:11-18:18 CT, the CL 9:54 AM BD hidden by the green hourly: "what if showing the BD only
// when it is part of a big wave ? like in this case it is 1.8", "do it and build"): a BO / BD against the hourly shows once its wave is 1.8x+.
// HG Dec 11-18 3-minute candles (hg3m_1211_1218.txt).
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <sys/stat.h>
#include <map>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static std::vector<swc::Bar> bars(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
int main() {
    setvbuf(stdout, NULL, _IONBF, 0);
    chk(std::string(swc::VERSION) == "2.13.3", std::string("Price Wave ") + swc::VERSION);
    chk(swc::BRK_BIG && std::fabs(swc::BRK_BIG_DR - 1.8) < 1e-12 && swc::BRK_BIG_VWAP && swc::BRK_FLIP && !swc::CBO_ON, "the switches: BRK_BIG 1.8x + the VWAP close, BRK_FLIP, no CBO");
    const std::vector<swc::Bar> X = bars("hg3m_1211_1218.txt"); chk(X.size() == 2529, "fixture " + std::to_string(X.size()));
    swc::Engine E; E.setMarket("HG", 0.0005, 180); for (const auto& b : X) E.addBar(b);
    const swc::Engine D = swc::liveView(E, nullptr); const std::vector<swc::BrkSig> BS = swc::brkSignals(E);
    // a BO / BD in a 1.8x+ wave and one in a smaller wave, both well inside the fixture (40 candles of room either side)
    int bigBar = -1, bigDir = 0, smallBar = -1, smallDir = 0, novwBar = -1, novwDir = 0; double bigDr = 0, smallDr = 0, novwDr = 0;
    for (const swc::BrkSig& g : BS) { if (g.bar < 200 || g.bar > (int)D.B.size() - 60) continue;
        for (const swc::Wave& w : D.W) if (w.dir == g.dir && w.s < g.bar && g.bar <= w.e) {
            if (w.rly || w.cob) break;   // a drawn Rly / Cob shows instead of the BO
            if (w.dr >= 1.8 && swc::vwapClose(D, w) && bigBar < 0) { bigBar = g.bar; bigDir = g.dir; bigDr = w.dr; }
            else if (w.dr >= 1.8 && !swc::vwapClose(D, w) && novwBar < 0) { novwBar = g.bar; novwDir = g.dir; novwDr = w.dr; }
            else if (w.dr > 0 && w.dr < 1.3 && smallBar < 0) { smallBar = g.bar; smallDir = g.dir; smallDr = w.dr; }
            break; } }
    chk(bigBar >= 0 && smallBar >= 0, "a BO / BD in a " + std::to_string(bigDr).substr(0, 4) + "x wave and one in a " + std::to_string(smallDr).substr(0, 4) + "x wave");
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "big2132_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host hg; hg.symbol = "HGH7"; hg.root = "HG"; hg.chart = "hg3m"; hg.seconds = 180; hg.tick = 0.0005f; hg.barW = 8; mock::current = &hg;
    for (const auto& b : X) { mock::Bar m; m.time = (unsigned long)b.t; m.open = (float)b.o; m.high = (float)b.h; m.low = (float)b.l; m.close = (float)b.c; m.volume = (unsigned long)b.v; hg.bars.push_back(m); }
    swcTestClock = (long long)hg.bars.back().time + 60;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false);
    if (!S) { chk(false, "state"); return 1; }
    auto view = [&](int j) { hg.visFrom = std::max(0, j - 40); hg.visTo = std::min((int)hg.bars.size() - 1, j + 25);
        float lo = 1e9f, hi = -1e9f; for (int i = hg.visFrom; i <= hg.visTo; ++i) { lo = std::min(lo, hg.bars[(size_t)i].low); hi = std::max(hi, hg.bars[(size_t)i].high); }
        const float rg = std::max(1e-4f, hi - lo); hg.priceBase = lo - 0.3f * rg; hg.ppp = (float)(hg.paneBottom - hg.paneTop) / (1.6f * rg); hg.xFrom = hg.visFrom; };
    auto badgeAt = [&](int j, int dir) { const std::string want = dir > 0 ? "BO" : "BD"; const int xc = 50 + (j - hg.xFrom) * hg.barW; int y = -1;
        for (const auto& d : hg.draws) if (d.type == "text" && d.text == want && std::abs(d.x - xc) < 30) y = d.y; return y; };
    auto drawAgainst = [&](int j, int dir, int hourly) { view(j); aln::Tl G; G.curK = 0; G.hNow = hourly; S->tl1 = G; S->alMs = swcSteady() + 100000; hg.draws.clear(); x->draw(); return badgeAt(j + S->off, dir); };
    {   const int j = bigBar; const int y1 = drawAgainst(j, bigDir, -bigDir), y2 = drawAgainst(j, bigDir, bigDir);
        chk(y1 >= 0, "the hourly against it: the BO / BD of the " + std::to_string(bigDr).substr(0, 4) + "x wave shows (y " + std::to_string(y1) + ")");
        chk(y2 >= 0, "the hourly with it: shows too");
        const mock::Bar& cb = hg.bars[(size_t)(j + S->off)]; const float yL = (float)hg.paneBottom - (cb.low - hg.priceBase) * hg.ppp, yH = (float)hg.paneBottom - (cb.high - hg.priceBase) * hg.ppp;
        chk(bigDir > 0 ? y1 > (int)yL : (y1 >= 0 && y1 < (int)yH), "(2.13.1) BO under / BD over its candle"); }
    if (novwBar >= 0) { const int y1 = drawAgainst(novwBar, novwDir, -novwDir); chk(y1 < 0, "(18:34) the hourly against it: a " + std::to_string(novwDr).substr(0, 4) + "x wave with no close beyond the Session VWAP stays hidden"); }
    else chk(true, "(no 1.8x wave without a VWAP close in the fixture)");
    {   // (18:34) the badge's 3 lines: BO / BD, the level (brkLevel), the Thrust
        const int j = bigBar; drawAgainst(j, bigDir, bigDir); const int xc = 50 + (j + S->off - hg.xFrom) * hg.barW;
        swc::BrkSig gb; for (const swc::BrkSig& g : BS) if (g.bar == j) gb = g; const std::string lv = swc::brkLabel(E, D, gb);   /* (2.13.3) the swept level first */
        char tb[16]; std::snprintf(tb, sizeof tb, "%.1fx", gb.th > 0 ? std::min(gb.th, 99.9) : 0.0);
        int y1 = -1, y2 = -1, y3 = -1; for (const auto& d : hg.draws) if (d.type == "text" && std::abs(d.x - xc) < 30) { if (d.text == (bigDir > 0 ? "BO" : "BD")) y1 = d.y; else if (d.text == lv) y2 = d.y; else if (d.text == tb) y3 = d.y; }
        chk(!lv.empty() && y1 >= 0 && y2 > y1 && y3 > y2, "the badge reads " + std::string(bigDir > 0 ? "BO" : "BD") + " / " + lv + " / " + tb + " top to bottom (" + std::to_string(y1) + ", " + std::to_string(y2) + ", " + std::to_string(y3) + ")"); }
    {   // brkLevel: a key level between the swing and the close, else Swing
        swc::Engine F = E; swc::BrkSig g; g.bar = (int)F.B.size() - 1; g.dir = 1; g.piv = F.B.back().c - 10 * F.tick; F.L.clear(); F.hs.clear();
        const std::string a = swc::brkLevel(F, g); chk(a == "Swing" || a == "PhrH", "no session level between: Swing or the prior hour (" + a + ")");
        if ((int)F.cls.size() == (int)F.B.size()) { std::map<std::string, double> m; m["PDH"] = F.B.back().c - 5 * F.tick; m["ONL"] = F.B.back().c - 5 * F.tick; F.L[F.cls.back().sess] = m;
            chk(swc::brkLevel(F, g) == "PDH", "a PDH between the swing and the close: PDH (a low level never names a BO)"); g.dir = -1; g.piv = F.B.back().c + 10 * F.tick; m.clear(); m["PDL"] = F.B.back().c + 5 * F.tick; F.L[F.cls.back().sess] = m;
            chk(swc::brkLevel(F, g) == "PDL", "a BD: the PDL between the close and the swing"); } }
    {   const int j = smallBar; const int y1 = drawAgainst(j, smallDir, -smallDir), y2 = drawAgainst(j, smallDir, smallDir);
        chk(y1 < 0, "the hourly against it: the BO / BD of the " + std::to_string(smallDr).substr(0, 4) + "x wave stays hidden");
        chk(y2 >= 0, "the hourly with it: shows (" + std::to_string(y2) + ")"); }
    {   const std::string h = [] { std::ifstream i("../SweepCobLogic.h", std::ios::binary); std::stringstream s; s << i.rdbuf(); return s.str(); }();
        chk(h.find("if (BRK_BIG) for (const BrkSig& g : brk) { if (bdBars.count(g.bar)") != std::string::npos && h.find("if (w.dr >= BRK_BIG_DR - 1e-9 && (!BRK_BIG_VWAP || vwapClose(E, w))) bdBars.insert(g.bar); break;") != std::string::npos, "the source: the 1.8x + VWAP-close exception adds to the drawn BO / BD candles"); }
    S->alMs = -100000; x->destroy(); delete x;
    std::printf("t_big2132: %d pass, %d fail\n", np, nf);
    return nf ? 1 : 0;
}
