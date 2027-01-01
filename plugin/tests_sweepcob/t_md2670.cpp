// t_md2670.cpp - Price Wave 2.67.0 / CobBoxLogic 1.32.0 (Rassul 2026-12-31 06:20 - 06:42 CT): markdown / markup on the RS chip. Real 3-minute candles; the expected answers
// (md2670_<MKT>_ex.txt: candle, market closed?, -1 / 0 / +1) were worked out by the study's own code, apart from the plugin.
//   g++ -std=c++17 -w -DPERF_FAKE -DHB_FAKE -I../tests_liqprofile/mock -I.. t_md2670.cpp -o x && ./x   (from tests_sweepcob)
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
static std::vector<Raw> load(const std::string& f) { std::vector<Raw> R; std::ifstream in(f.c_str()); Raw r; while (in >> r.t >> r.o >> r.h >> r.l >> r.c >> r.v) R.push_back(r); return R; }
int main() {
    setenv("TZ", "UTC", 1); tzset(); const std::string root = "md2670_tmp"; for (const char* d : { "", "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755); setenv("USERPROFILE", root.c_str(), 1);
    chk(std::string(swc::VERSION) == "2.77.0" && std::string(cbx::VERSION) == "1.32.0", std::string("versions ") + swc::VERSION + " / " + cbx::VERSION);
    {   // the shared value
        cbx::Line L; L.mkt = "ES"; L.now = 1000000; L.sess = 990000; L.up = 10; L.dn = 5; L.al.ok = L.al.cOk = true; const std::string e0 = cbx::encode(5, L); cbx::Line D; int ok = 0;
        for (int p = -1; p <= 1; ++p) { cbx::Line q = L; q.al.ph = p; ok += cbx::decode("ES", cbx::encode(5, q), 5, D) && D.al.ph == p && D.al.cOk; } chk(ok == 3, "-1 / 0 / +1 survive the board");
        L.al.ph = 0; chk(cbx::encode(5, L) == e0 && cbx::split(e0, '|').size() == 11, "neither: the value is as before (11 fields)");
        chk(!cbx::decode("ES", e0 + "|0", 5, D) && !cbx::decode("ES", e0 + "|2", 5, D) && !cbx::decode("ES", e0 + "|", 5, D) && !cbx::decode("ES", e0 + "|1|1", 5, D), "a garbled last field: the line refused"); }
    {   // the rule: all seven, each one alone breaks it
        swc::HourC h; h.col = h.side = -1; chk(swc::phaseOf(-1, -1, -1, -1, -1, h) == -1, "all down = markdown"); int bad = 0;
        for (int k = 0; k < 7; ++k) for (int v : { 0, 1 }) { int a[5] = { -1, -1, -1, -1, -1 }; swc::HourC g = h; if (k < 5) a[k] = v; else (k == 5 ? g.col : g.side) = v; bad += swc::phaseOf(a[0], a[1], a[2], a[3], a[4], g) != 0; } chk(bad == 0, "any one of the seven missing = neither");
        h.col = h.side = 1; chk(swc::phaseOf(1, 1, 1, 1, 1, h) == 1 && swc::phaseOf(0, 0, 0, 0, 0, swc::HourC()) == 0, "the mirror = markup; nothing known = neither"); }
    {   // (review) the last closed hour: a gap, the session's first hour, a size that does not fit, the hour just over when the market is closed
        std::vector<swc::Bar> B; std::vector<double> V; const long long t0 = 20818LL * 86400 + 8 * 3600; for (int i = 1; i <= 40; ++i) { swc::Bar b; b.t = t0 + i * 180; b.o = 100 - i * .25 + .25; b.c = 100 - i * .25; b.h = b.o; b.l = b.c; b.v = 1; B.push_back(b); V.push_back(99); }
        const long long k10 = swc::hrKeyP(t0 + 2 * 3600 + 60, swc::LTF_P); const swc::HourC a = swc::lastHour(B, V, k10, t0 + 2 * 3600 + 180, .25), g = swc::lastHour(B, V, k10 + 2, t0 + 4 * 3600 + 180, .25), z = swc::lastHour(B, V, swc::hrKeyP(t0 + 180, swc::LTF_P), t0 + 180, .25);
        chk(a.col == -1 && a.side == -1 && a.o == 95 && a.c == 90 && a.key == k10 - 1, "just after 10:00: the 9 - 10 candle, red, under the VWAP"); chk(g.col == 0 && g.side == 0, "two hours without candles: none"); chk(z.col == 0, "nothing before this hour: none");
        V.pop_back(); chk(swc::lastHour(B, V, k10, t0 + 2 * 3600 + 180, .25).col == 0, "a VWAP list that does not fit: none"); }
    struct M { const char* mk; const char* sym; const char* rt; float tick; }; int tot = 0, wrong = 0, md = 0, mu = 0, none = 0, closedN = 0, files = 0, drawBad = 0, drawn = 0, whyBad = 0;
    for (const M& m : { M{ "ES", "ESH7", "ES", 0.25f }, M{ "NQ", "NQH7", "NQ", 0.25f }, M{ "CL", "CLG7", "CL", 0.01f }, M{ "GC", "GCG7", "GC", 0.1f }, M{ "HG", "HGH7", "HG", 0.0005f }, M{ "EU", "6EH7", "6E", 0.00005f } }) {
        const std::vector<Raw> R = load(std::string("md2670_") + m.mk + ".txt"); std::ifstream ex((std::string("md2670_") + m.mk + "_ex.txt").c_str()); if (R.size() < 3000 || !ex) continue; ++files; int mb = 0, mt = 0;
        mock::Host h; h.symbol = m.sym; h.root = m.rt; h.chart = std::string("md") + m.mk; h.seconds = 180; h.tick = m.tick; h.barW = 6; mock::current = &h; h.paneLeft = 0; h.paneTop = 0; h.paneBottom = 700; h.paneRight = 1500;
        SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->setup(); x->init(); int n, cl, want;
        while (ex >> n >> cl >> want) {
            h.bars.clear(); for (int i = 0; i <= n; ++i) { mock::Bar b; b.time = (unsigned long)R[(size_t)i].t; b.open = (float)R[(size_t)i].o; b.high = (float)R[(size_t)i].h; b.low = (float)R[(size_t)i].l; b.close = (float)R[(size_t)i].c; b.volume = (unsigned long)R[(size_t)i].v; h.bars.push_back(b); }
            h.visFrom = n - 150; h.visTo = n; h.xFrom = h.visFrom; double lo = 1e9, hi = 0; for (int i = h.visFrom; i <= n; ++i) { lo = std::min(lo, (double)h.bars[(size_t)i].low); hi = std::max(hi, (double)h.bars[(size_t)i].high); }
            h.priceBase = (float)(lo - 0.1 * (hi - lo)); h.ppp = (float)(700 / (1.4 * (hi - lo))); swcTestClock = R[(size_t)n].t + (cl ? 600 : -30);
            SWState* S = x->slot_.get(x, true); if (S) S->cbxMs = S->alMs = -100000; for (const char* o : cbx::ORDER) if (std::string(o) != m.mk) bb::bbSet(std::string("LRA_CBX_") + o, std::string());
            x->calc(0); ++tot; ++mt; closedN += cl; (want < 0 ? md : want > 0 ? mu : none)++;
            std::string v, why; cbx::Line L; const bool ok = bb::bbGet(std::string("LRA_CBX_") + m.mk, v) && cbx::decode(m.mk, v, swcSteady(), L) && L.al.ph == want; bb::bbGet(std::string("LRA_PHC_") + m.mk + "_180", why);
            if (!ok) { ++wrong; if (++mb <= 4) std::printf("  %s candle %d closed %d: want %d got %d  %s\n", m.mk, n, cl, want, L.al.ph, why.c_str()); }
            whyBad += why.compare(0, 2, want < 0 ? "MD" : want > 0 ? "MU" : "- ") != 0;
            int a = 0, b = 0; { const cbx::Layout Lo = cbx::rsLayout(cbx::rsLine(std::vector<cbx::Line>{ L }, L.now), 40, 10, 1200, 15, [](const std::string& t, bool) { return (int)t.size() * 8; }); for (const cbx::Item& q : Lo.items) { a += q.s == "MD"; b += q.s == "MU"; } } ++drawn; drawBad += a != (want < 0) || b != (want > 0); }
        std::printf("  %s: %d moments, %d wrong\n", m.mk, mt, mb); x->destroy(); delete x; }
    std::printf("  %d markdown, %d markup, %d neither, %d with the market closed\n", md, mu, none, closedN);
    chk(files >= 2 && tot >= 480 && wrong == 0, "every moment as the study's own code says (" + std::to_string(tot) + ", " + std::to_string(wrong) + " wrong)"); chk(md > 50 && (mu > 20 || files < 3) && none > 200, "all three seen");
    chk(whyBad == 0, "the status line says the same"); chk(drawBad == 0 && drawn > 400, "drawn once when it is so, never otherwise (" + std::to_string(drawBad) + " wrong of " + std::to_string(drawn) + ")");
    {   // the layout: every width, ranks with and without "*", the leader's outline: the halves side by side inside the column, texts inside their half, the RS half in the RS colours
        const cbx::TextW tw = [](const std::string& s, bool b) { int w = 0; for (char c : s) w += c == 'M' ? 11 : c == 'D' || c == 'U' ? 10 : c == ' ' || c == '-' ? 4 : 7 + (b ? 1 : 0); return w; }; int bad = 0, split = 0, whole = 0, eq = 0, flat = 0;
        for (int late : { 0, 1 }) for (int w : { 260, 420, 600, 900, 1500 }) for (int seed = 0; seed < 27; ++seed) { std::vector<cbx::Line> Ls; int i = 0; const long long clock = 1000000 + (late ? 1000 : 0);
            for (const char* mk : cbx::ORDER) { cbx::Line L; L.mkt = mk; L.now = 1000000; L.sess = cbx::sessionStart(mk, clock); L.hasRs = i != 4; L.up = i == 4 ? 0 : 10; L.dn = i == 4 ? 0 : 5; L.rs = (i - 3) * 0.2; L.al.ok = L.al.cOk = true; L.al.d = i % 3 - 1; L.al.ph = (i + seed / (i % 3 == 0 ? 1 : i % 3 == 1 ? 3 : 9)) % 3 - 1; Ls.push_back(L); ++i; }
            const std::vector<cbx::RsChip> rs = cbx::rsLine(Ls, clock); const cbx::Layout Lo = cbx::rsLayout(rs, 40, 10, w, 15, tw, "RS Asia", w); if (!(Lo.w > 0)) { ++bad; continue; } int want = 0; for (const cbx::RsChip& c : rs) want += !c.none && c.al.ph != 0; int got = 0;
            for (const cbx::Item& q : Lo.items) if (q.k == 1 && (q.s == "MD" || q.s == "MU")) { ++got; const cbx::Item* H = nullptr; for (const cbx::Item& f : Lo.items) if (f.k == 0 && f.y1 - f.y0 == cbx::ROW_H && f.x0 <= q.x0 && f.x1 >= q.x1 && f.y0 <= q.y0 + cbx::TXT_UP && f.y1 > q.y0) H = &f;
                if (!H || H->col != (q.s == "MU" ? cbx::UP3[2] : cbx::DN3[2]) || q.col != cbx::C_BLACK) { ++bad; if (bad < 4) std::printf("  half: w %d seed %d late %d %s at %d-%d H %s %x\n", w, seed, late, q.s.c_str(), q.x0, q.x1, H ? "yes" : "no", H ? H->col : 0); continue; } const cbx::Item* A = nullptr; const cbx::Item* T = nullptr; const cbx::Item* F = nullptr;
                for (const cbx::Item& f : Lo.items) { if (f.y0 < H->y0 - cbx::TXT_UP || f.y1 > H->y1 + 6 || f.x0 < H->x1 || f.x0 > H->x1 + 60) continue; if (f.k == 4 && (!A || f.x0 < A->x0)) A = &f; if (f.k == 1 && f.s[0] == '#' && (!T || f.x0 < T->x0)) T = &f; if (f.k == 0 && f.y0 == H->y0 && f.y1 == H->y1 && f.x1 - f.x0 > 8 && f.x0 == H->x1 + cbx::PH_GAP) F = &f; }   // no RS half painted = the RS at 0.00 (flat)
                flat += !F; if (!T || (!F && A && A->x0 < T->x0) || (F && (F->x0 != H->x1 + cbx::PH_GAP || T->x0 < F->x0 + 2 || T->x1 > F->x1 - 2)) || (A && (A->x0 < H->x1 + cbx::PH_GAP + 2 || A->x1 > T->x0))) { ++bad; if (bad < 4) std::printf("  w %d seed %d late %d %s half %d-%d F %d-%d T %s %d-%d A %d-%d\n", w, seed, late, q.s.c_str(), H->x0, H->x1, F ? F->x0 : -1, F ? F->x1 : -1, T ? T->s.c_str() : "-", T ? T->x0 : -1, T ? T->x1 : -1, A ? A->x0 : -1, A ? A->x1 : -1); } if (F) eq += std::abs((F->x1 - F->x0) - (H->x1 - H->x0)) <= 1; ++split; if (H->x0 < Lo.l || (F && F->x1 > Lo.l + Lo.w)) ++bad; }
            if (got != want) ++bad; whole += (int)rs.size() - got; }
        chk(bad == 0 && split > 500 && whole > 300 && flat < split / 4, "the split chip: MD / MU on its colour, the arrow and rank in the other half, inside the column (" + std::to_string(bad) + " wrong of " + std::to_string(split) + "; halves equal in " + std::to_string(eq) + ")"); }
    std::printf("t_md2670: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
