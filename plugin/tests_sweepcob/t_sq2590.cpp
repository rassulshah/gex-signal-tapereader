// t_sq2590.cpp - Price Wave 2.59.0 / CobBoxLogic 1.31.0 (Rassul 2026-12-29 18:39 CT "add a square chip under the arrows that indicate if the the candlefor each chip is
// currently green on red"): under each arrow of the Trend row a square = the daily / 4-hour / hourly candle now. Real 3-minute candles, his plugin on the mock SDK.
//   g++ -std=c++17 -w -DPERF_FAKE -DHB_FAKE -I../tests_liqprofile/mock -I.. t_sq2590.cpp -o x && ./x   (from tests_sweepcob)
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <fstream>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
struct Raw { long long t; double o, h, l, c, v; };
static std::vector<Raw> load(const char* f) { std::vector<Raw> R; std::ifstream in(f); Raw r; while (in >> r.t >> r.o >> r.h >> r.l >> r.c >> r.v) R.push_back(r); return R; }
// the reference, written apart from the plugin's own: a candle's start from the clock of the bar's first second (t - 180)
static long long startOf(long long tEnd, int k) { const long long t = tEnd - 180, day = t - t % 86400, tod = t % 86400;
    if (k == 0) return tod >= 17 * 3600 ? day + 17 * 3600 : day - 7 * 3600;
    if (k == 2) return t - t % 3600;
    static const int H[6] = { 1, 5, 9, 13, 17, 21 }; long long s = day - 3 * 3600; for (int h : H) if (tod >= h * 3600) s = day + h * 3600; return s; }
static int refC(const std::vector<Raw>& R, int n, int k) { const long long s = startOf(R[(size_t)n].t, k); double op = 0; for (int i = 0; i <= n; ++i) if (startOf(R[(size_t)i].t, k) == s) { op = R[(size_t)i].o; break; }
    const float a = (float)R[(size_t)n].c, b = (float)op; return a > b ? 1 : a < b ? -1 : 0; }
int main() {
    setenv("TZ", "UTC", 1); tzset(); const std::string root = "sq2590_tmp"; for (const char* d : { "", "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755); setenv("USERPROFILE", root.c_str(), 1);
    chk(std::string(cbx::VERSION) == "1.33.0", std::string("CobBoxLogic ") + cbx::VERSION);
    {   // the shared value: round trip, the old 10-field value still read, bad candles refused
        cbx::Line L; L.mkt = "ES"; L.now = 1000000; L.sess = 990000; L.up = 10; L.dn = 5; L.al.ok = true; L.al.d = 1; L.al.h3 = -1; L.al.m3 = 0; int ok = 0, n = 0;
        for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) for (int c = -1; c <= 1; ++c) { cbx::Line q = L, D; q.al.cOk = true; q.al.c[0] = a; q.al.c[1] = b; q.al.c[2] = c; ++n;
            ok += cbx::decode("ES", cbx::encode(5, q), 5, D) && D.al.ok && D.al.d == 1 && D.al.h3 == -1 && D.al.m3 == 0 && D.al.cOk && D.al.c[0] == a && D.al.c[1] == b && D.al.c[2] == c; }
        chk(ok == n, "27 colour triples survive the board");
        cbx::Line D; const std::string e = cbx::encode(5, L); chk(e.substr(e.size() - 2) == "|-" && cbx::decode("ES", e, 5, D) && D.al.ok && !D.al.cOk, "no candles posted: read, no squares");
        const std::string old = e.substr(0, e.size() - 2); chk(cbx::decode("ES", old, 5, D) && D.al.ok && !D.al.cOk, "an older chart's value (10 fields): read, no squares");
        chk(!cbx::decode("ES", old + "|1,2,0", 5, D) && !cbx::decode("ES", old + "|1,1", 5, D) && !cbx::decode("ES", old + "|1,1,1|0", 5, D), "a garbled candle field: the line refused"); }
    int tot = 0, bad = 0, zero = 0, pos = 0, neg = 0, diff = 0, drawn = 0, wrongDraw = 0, overlap = 0, tall = 0;
    struct M { const char* f; const char* sym; const char* rt; const char* mk; float tick; const char* lab; };
    for (const M& m : { M{ "sq2590_CL.txt", "CLG7", "CL", "CL", 0.01f, "CL" }, M{ "sq2590_EU.txt", "6EH7", "6E", "EU", 0.00005f, "6E" }, M{ "es3m_1222.txt", "ESH7", "ES", "ES", 0.25f, "ES" } }) {
        const std::vector<Raw> R = load(m.f); if (R.size() < 1500) { chk(false, std::string(m.f) + ": too few candles"); continue; }
        mock::Host h; h.symbol = m.sym; h.root = m.rt; h.chart = std::string("sq") + m.mk; h.seconds = 180; h.tick = m.tick; h.barW = 6; mock::current = &h; h.paneLeft = 0; h.paneTop = 0; h.paneBottom = 700; h.paneRight = 1500;
        SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->setup(); x->init(); int mb = 0, mt = 0;
        for (int n = 1200, step = 0; n < (int)R.size(); n += (step % 7 == 0 ? 1 : 17), ++step) {
            h.bars.clear(); for (int i = 0; i <= n; ++i) { mock::Bar b; b.time = (unsigned long)R[(size_t)i].t; b.open = (float)R[(size_t)i].o; b.high = (float)R[(size_t)i].h; b.low = (float)R[(size_t)i].l; b.close = (float)R[(size_t)i].c; b.volume = (unsigned long)R[(size_t)i].v; h.bars.push_back(b); }
            h.visFrom = n - 150; h.visTo = n; h.xFrom = h.visFrom; double lo = 1e9, hi = 0; for (int i = h.visFrom; i <= n; ++i) { lo = std::min(lo, (double)h.bars[(size_t)i].low); hi = std::max(hi, (double)h.bars[(size_t)i].high); }
            h.priceBase = (float)(lo - 0.1 * (hi - lo)); h.ppp = (float)(700 / (1.4 * (hi - lo))); swcTestClock = R[(size_t)n].t - 30;
            SWState* S = x->slot_.get(x, true); if (S) S->cbxMs = -100000;
            x->calc(0); h.draws.clear(); x->draw();
            std::string v; cbx::Line L; if (!bb::bbGet(std::string("LRA_CBX_") + m.mk, v) || !cbx::decode(m.mk, v, swcSteady(), L) || !L.al.cOk) { ++bad; ++tot; ++mt; continue; }
            bool okv = true; for (int k = 0; k < 3; ++k) { const int r = refC(R, n, k); okv = okv && r == L.al.c[k]; (r > 0 ? pos : r < 0 ? neg : zero)++; } if (!okv) { ++bad; ++mb; } ++tot; ++mt; if (L.al.c[0] != L.al.d || L.al.c[2] != L.al.m3) ++diff;
            // the strip as drawn: 8 x 8 boxes, three in a row, in the colours of the board
            std::vector<mock::Draw> Q; for (const auto& d : h.draws) if (d.type == "box" && d.r - d.x == cbx::SQ_W && d.b - d.y == cbx::SQ_W) Q.push_back(d);
            std::sort(Q.begin(), Q.end(), [](const mock::Draw& a, const mock::Draw& b) { return a.x < b.x; });
            if (Q.size() >= 3) { ++drawn; bool any = false; for (size_t i = 0; i + 2 < Q.size(); i += 3) { bool w = true; for (int k = 0; k < 3; ++k) { const unsigned c = (unsigned)Q[i + (size_t)k].color & 0xFFFFFF; w = w && c == (L.al.c[k] > 0 ? cbx::UP3[2] : L.al.c[k] < 0 ? cbx::DN3[2] : cbx::C_DIM); } any = any || w; } if (!any) ++wrongDraw;
                for (size_t i = 0; i < Q.size(); ++i) for (size_t j = i + 1; j < Q.size(); ++j) if (Q[i].x < Q[j].r && Q[j].x < Q[i].r && Q[i].y < Q[j].b && Q[j].y < Q[i].b) ++overlap; }
        }
        std::printf("  %s: %d moments, %d wrong\n", m.mk, mt, mb); x->destroy(); delete x; }
    std::printf("  candles: %d green, %d red, %d even; the square differs from its arrow (daily / hourly) at %d of %d moments\n", pos, neg, zero, diff, tot);
    chk(tot > 300 && bad == 0, "every square = the real candle (" + std::to_string(tot) + " moments, " + std::to_string(bad) + " wrong)");
    chk(pos > 100 && neg > 100, "both colours seen"); chk(diff > tot / 10, "the square is not the arrow again");
    chk(drawn == tot, "drawn at every moment (" + std::to_string(drawn) + " of " + std::to_string(tot) + ")"); chk(wrongDraw == 0, "drawn in the board's colours (" + std::to_string(wrongDraw) + " not)"); chk(overlap == 0, "no two squares overlap");
    {   // (review) one chart switched from crude to the euro with as many candles: the euro's own opens at once; and a market whose chart stopped: no squares
        const std::vector<Raw> A = load("sq2590_CL.txt"), E = load("sq2590_EU.txt"); int wrong = 0, seen = 0, rsBad = 0; for (int n : { 1400, 1555, 1702, 1901, 2100, 2333 }) {
            mock::Host h; h.chart = "sw"; h.seconds = 180; h.barW = 6; mock::current = &h; h.paneBottom = 700; h.paneRight = 1500; SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->setup(); x->init();
            for (int leg = 0; leg < 2; ++leg) { const std::vector<Raw>& R = leg ? E : A; h.symbol = leg ? "6EH7" : "CLG7"; h.root = leg ? "6E" : "CL"; h.tick = leg ? 0.00005f : 0.01f; h.bars.clear();
                for (int i = 0; i <= n; ++i) { mock::Bar b; b.time = (unsigned long)R[(size_t)i].t; b.open = (float)R[(size_t)i].o; b.high = (float)R[(size_t)i].h; b.low = (float)R[(size_t)i].l; b.close = (float)R[(size_t)i].c; b.volume = (unsigned long)R[(size_t)i].v; h.bars.push_back(b); }
                h.visFrom = n - 100; h.visTo = n; h.xFrom = h.visFrom; h.priceBase = (float)(R[(size_t)n].c * .99); h.ppp = (float)(700 / (R[(size_t)n].c * .02)); swcTestClock = R[(size_t)n].t - 30; SWState* S = x->slot_.get(x, true); if (S) S->cbxMs = -100000;
                x->calc(0); h.draws.clear(); x->draw(); if (!leg) continue; std::string v; cbx::Line L; ++seen;
                if (!bb::bbGet("LRA_CBX_EU", v) || !cbx::decode("EU", v, swcSteady(), L) || !L.al.cOk) { ++wrong; continue; } for (int k = 0; k < 3; ++k) wrong += refC(E, n, k) != L.al.c[k]; rsBad += L.hasRs && std::fabs(L.rs) > 5; }
            auto squares = [&] { h.draws.clear(); x->draw(); int q = 0; for (const auto& d : h.draws) q += d.type == "box" && d.r - d.x == cbx::SQ_W && d.b - d.y == cbx::SQ_W; return q; };
            for (const char* mk : cbx::ORDER) if (std::string(mk) != "EU") bb::bbSet(std::string("LRA_CBX_") + mk, std::string());
            const int q0 = squares(); swcTestClock = E[(size_t)n].t + 16 * 60; const int q1 = squares(); if (!swc::mktClosed(swcTestClock) && !swc::mktClosed(E[(size_t)n].t)) { if (q0 != 3 || q1 != 0) { ++wrong; std::printf("  n %d: %d squares, 16 minutes later %d\n", n, q0, q1); } }
            x->destroy(); delete x; }
        chk(seen == 6 && wrong == 0 && rsBad == 0, "a chart switched to another market with as many candles: its own candles at once; a stopped chart: no squares (" + std::to_string(wrong) + " wrong)"); }
    {   // the layout: seven markets, the squares centred under their arrows, inside the chip's frame, off the name and the RS chip
        const cbx::TextW tw = [](const std::string& s, bool b) { return (int)s.size() * (b ? 8 : 7) + 1; }; std::vector<cbx::Line> Ls; int i = 0;
        for (const char* mk : cbx::ORDER) { cbx::Line L; L.mkt = mk; L.now = 1000000; L.sess = 990000; L.up = 10 + i; L.dn = 5; L.al.ok = true; L.al.d = i % 3 - 1; L.al.h3 = (i + 1) % 3 - 1; L.al.m3 = (i + 2) % 3 - 1; L.al.cOk = i != 3; L.al.c[0] = 1; L.al.c[1] = -1; L.al.c[2] = 0; Ls.push_back(L); ++i; }
        const std::vector<cbx::RsChip> rs = cbx::rsLine(Ls, 1000000); int badG = 0, sq = 0;
        for (int w : { 260, 420, 600, 900, 1500 }) { const cbx::Layout Lo = cbx::rsLayout(rs, 40, 10, w, 15, tw, "RS Asia", w); if (!(Lo.w > 0)) { ++badG; continue; }
            std::vector<cbx::Item> A, Q, T; for (const cbx::Item& q : Lo.items) { if (q.k == 0 && q.x1 - q.x0 == 8 && q.y1 - q.y0 == 8) Q.push_back(q); if (q.k == 4 || (q.k == 1 && q.s == "-")) A.push_back(q); if (q.k == 1 || q.k == 2) T.push_back(q); }
            sq += (int)Q.size(); if (Q.size() != 3 * (rs.size() - 1)) ++badG;
            for (const cbx::Item& q : Q) { int near = 0; for (const cbx::Item& a : A) if (std::abs((a.x0 + a.x1) - (q.x0 + q.x1)) <= 3 && a.y0 > q.y0 && a.y0 - q.y0 < 20) ++near; if (near < 1) ++badG;
                if (q.x0 < Lo.l || q.x1 > Lo.l + Lo.w || q.y1 > Lo.t + Lo.h) ++badG;
                for (const cbx::Item& a : Lo.items) if (a.k == 4 && a.x0 < q.x1 && q.x0 < a.x1 && a.y0 < q.y1 && q.y0 < a.y1) ++badG;   // an arrow under it
                for (const cbx::Item& a : Lo.items) if (a.k == 0 && &a != &q && a.x1 - a.x0 > 20 && a.y1 - a.y0 >= 15 && a.x0 < q.x1 && q.x0 < a.x1 && a.y0 < q.y1 && q.y0 < a.y1) ++badG; } }   // the RS / Setup chip
        chk(badG == 0 && sq == 5 * 18, "(1.33.0) the squares stand over their arrows, inside the box, off the chips under them (" + std::to_string(badG) + " wrong of " + std::to_string(sq) + ")"); }
    std::printf("t_sq2590: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
