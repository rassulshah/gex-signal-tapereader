// t_ssn150.cpp - lsSessionCandles 1.5.0 on the mock SDK (ES 3-minute Dec 1-16, as t_ssn140): (Rassul 2026-12-21 18:38 CT "didnt we agree to have
// tha actual liquidity like the liquidity in the liqudidyt column instead of saying stops") the liquidity from the Liquidity column of ANOTHER
// chart of the symbol when this chart has none; "beyond book" (grey) beyond the book; no book = no label, never "Stops"; (18:40 "when i move
// the mouse on 3m ltf , it shows on the session chart , but not vice versa") the mouse price posted for Price Wave (LRA_XHS_ES).
// g++ -std=c++17 -DLSPERF_FAKE -DHB_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-unknown-pragmas -Wno-delete-non-virtual-dtor
//     -I../tests_liqprofile/mock -I.. t_ssn150.cpp ; run from tests_sessioncandles
#define SSN_TEST_CURSOR 1
#include "irtsdk.h"
void* ssnTestWnd = nullptr; int ssnTestX = 0, ssnTestY = 0;   // (1.5.1) the fake screen cursor
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SessionCandles.cpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <filesystem>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static const mock::Draw* find(const mock::Host& h, const std::string& t) { for (const auto& d : h.draws) if (d.type == "text" && d.text == t) return &d; return nullptr; }
static bool has(const mock::Host& h, const std::string& t) { return find(h, t) != nullptr; }
static int count(const mock::Host& h, const std::string& t) { int c = 0; for (const auto& d : h.draws) if (d.type == "text" && d.text == t) ++c; return c; }
static std::string get(const std::string& p) { std::ifstream f(p); std::stringstream s; s << f.rdbuf(); return s.str(); }
static std::string hourly(int h, long long ms) { aln::Tl T; T.ms = ms; T.curS = 20803; T.curK = 20803LL * 8 + 3; T.dNow = h; T.hNow = h; T.H.push_back(std::make_pair(T.curK - 1, h)); return aln::encode(T); }
int main() {
    chk(std::string(ssn::VERSION) == "1.5.1", "SessionCandlesLogic 1.5.1");
    {   const std::string src = get("../SessionCandles.cpp"); chk(src.find("p->setVersion(\"1.5.1\")") != std::string::npos, "setVersion 1.5.1"); }
    // ---- pure helpers
    chk(ssn::bookPrefix("6EH7") == "LRA_LQB_6EH7_" && ssn::bookPrefix("ES H7!") == "LRA_LQB_ESH7_", "bookPrefix = bb::key without the bar size / chart");
    chk(bb::key("LRA_LQB_", "6EH7", 180, "x").rfind(ssn::bookPrefix("6EH7"), 0) == 0, "the prefix matches bb::key");
    {   std::vector<std::pair<std::string, std::string> > E = { { "LRA_LQB_6EH7_180_1", "100|a" }, { "LRA_LQB_6EH7_60_2", "250|b" }, { "LRA_LQB_6EH70_180_3", "999|c" },
            { "LRA_LQB_6EH7_180_4", "" }, { "LRA_LQB_6EH7_180_5", "x|d" }, { "LRA_LQBX", "500|e" } };
        std::string k, v; chk(ssn::pickBook(E, "LRA_LQB_6EH7_", k, v) && k == "LRA_LQB_6EH7_60_2" && v == "250|b", "pickBook: the freshest of this symbol (not 6EH70, not empty, not garbled): " + k);
        chk(!ssn::pickBook({}, "LRA_LQB_6EH7_", k, v) && k.empty() && v.empty(), "pickBook: none");
        chk(!ssn::pickBook(E, "LRA_LQB__", k, v), "pickBook: no symbol = none");
        chk(ssn::spbOfKey("LRA_LQB_6EH7_180_123", "LRA_LQB_6EH7_") == 180 && ssn::spbOfKey("LRA_LQB_6EH7_x", "LRA_LQB_6EH7_") == 0, "spbOfKey"); }
    {   ssn::Liq a; a.st = 3; chk(ssn::beyondLabel(&a, false).size() == 1 && ssn::beyondLabel(&a, false)[0].s == "beyond book" && ssn::beyondLabel(&a, false)[0].col == ssn::C_MUT, "st 3: beyond book, grey");
        chk(ssn::beyondLabel(nullptr, true).empty(), "no book: no label");
        ssn::Liq z; z.st = 0; chk(ssn::beyondLabel(&z, true).empty(), "st 0: no label");
        ssn::Liq n; n.st = 4; chk(ssn::beyondLabel(&n, true)[0].s == "no big offers", "st 4: no big offers");
        ssn::Liq r; r.st = 1; r.lots = 74; r.ratio = 2.6; const auto L = ssn::beyondLabel(&r, false);
        chk(L.size() == 2 && L[0].s == "Moderate 2.6x" && L[1].s == "74 bids" && L[0].col == ssn::C_UP && L[0].bold && !L[1].bold, "st 1 under a low: Moderate 2.6x / 74 bids (green)"); }
    // ---- the host: this chart = "es3"; the Liquidity column is on another chart of ESH7 ("es3main")
    const std::string root = "ssn150_tmp"; std::filesystem::remove_all(root);
    for (const char* d : { "", "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "es5session"; es.seconds = 180; es.tick = 0.25f; es.paneTop = 600; es.paneBottom = 1000; es.paneLeft = 0; es.paneRight = 2000; es.scaleLeft = 1940;
    { std::ifstream in("es3m_tail.txt"); long long t; double o, h, l, c, v;
      while (in >> t >> o >> h >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; es.bars.push_back(b); } }
    es.visFrom = -1; es.visTo = (int)es.bars.size() - 1;
    mock::current = &es; cppExtension* x = CreateExtension(); x->setup(); x->init();
    auto axis = [&]() { double lo = 0, hi = 0; x->scale(std::max(0, es.visFrom), es.visTo, &lo, &hi); es.priceBase = (float)lo; es.ppp = (float)((es.paneBottom - es.paneTop) / (hi - lo)); };
    x->calc(0); axis(); x->calc(0); es.draws.clear(); x->draw();
    SSNState* S = static_cast<SSNState*>(es.data); if (!S) { chk(false, "state"); return 1; }
    auto redraw = [&]() { S->bookMs = -100000; S->lqbScanMs = -100000; x->calc(0); es.draws.clear(); x->draw(); };
    bb::bbSet("LRA_ALN1_ES", hourly(1, ssnMs())); redraw();
    chk(count(es, "Stops") == 0 && !has(es, "beyond book") && !has(es, "no big bids"), "no Liquidity column anywhere: no labels, never Stops");
    {   S->statusCk = -100000; x->calc(0); const std::string st = get(root + "/InvestorRT/rtx/lsFlexLevels/SessionCandles.status-ES-180.txt");
        chk(st.find("BOOK,no Liquidity column 1.9.0+ on any chart of this symbol") != std::string::npos && st.find("lsSessionCandles 1.5.1") == 0, "status: no column on any chart"); }
    const std::string other = bb::key("LRA_LQB_", "ESH7", 180, "es3main");
    const std::string items = "0,7055,40,5.00,0,0;0,7058,40,3.40,0,60;0,7060,20,1.20,0,0;0,7080,10,4.50,0,0;1,7000,30,2.00,0,0;1,6940,0,2.50,80,0";
    bb::bbSet(bb::key("LRA_LQB_", "NQH7", 180, "nq3"), std::to_string(ssnMs()) + "|1|20000|21000|0|");   // another symbol: never read
    bb::bbSet(other, std::to_string(ssnMs()) + "|1|6900|7110|6|" + items); redraw();
    const double w = 0.2 * S->adr; const int z1 = (int)std::floor(7058.5 + w);
    long long lots = 40; double big = 3.4; if (7060 <= z1) lots += 20; if (7080 <= z1) { lots += 10; big = 4.5; }
    char l1[48], l2[48]; std::snprintf(l1, sizeof l1, "%s %.1fx", ssn::sizeWord(big), big); std::snprintf(l2, sizeof l2, "%lld offers", lots);
    chk(S->book.ok && S->lqbKey == other && has(es, l1) && has(es, l2) && has(es, "no big bids"), std::string("the 3-min chart's column read from the session chart: ") + l1 + " / " + l2 + ", no big bids");
    {   int st3 = 0; for (const auto& kv : S->R.sesL) if (kv.second.st == 3) ++st3;
        const mock::Draw* b = find(es, "beyond book");
        chk(st3 > 0 && b && b->color == (COLOR)ssn::C_MUT && count(es, "Stops") == 0, "levels beyond the book: \"beyond book\" in grey (" + std::to_string(count(es, "beyond book")) + " drawn of " + std::to_string(st3) + "), no Stops"); }
    {   S->statusCk = -100000; x->calc(0); const std::string st = get(root + "/InvestorRT/rtx/lsFlexLevels/SessionCandles.status-ES-180.txt");
        chk(st.find("BOOK,live,6 boxes,from the Liquidity column of another ESH7 chart (180 s)") != std::string::npos, "status: BOOK from another ESH7 chart (180 s)"); }
    {   std::vector<const mock::Draw*> T; for (const auto& d : es.draws) if (d.type == "text") T.push_back(&d);
        bool in = true, clear = true; for (const auto* q : T) if (q->y < es.paneTop || q->b > es.paneBottom || q->x < es.paneLeft || q->r > es.paneRight + 2) in = false;
        for (size_t i = 0; i < T.size(); ++i) for (size_t j = i + 1; j < T.size(); ++j) { const auto* p = T[i]; const auto* q = T[j];
            if (p->x < q->r - 2 && q->x < p->r - 2 && p->b - 12 < q->b && q->b - 12 < p->b) { clear = false; std::printf("  overlap '%s' / '%s'\n", p->text.c_str(), q->text.c_str()); } }
        chk(in && clear, "texts inside the pane, none over another (" + std::to_string(T.size()) + ")"); }
    // the post found is kept between look-ups (no environment scan every second)
    {   const long long scan0 = S->lqbScanMs; S->bookMs = -100000; x->calc(0); chk(S->lqbScanMs == scan0 && S->book.ok, "a fresh post found before: read again without a new look-up"); }
    // this chart's own column wins
    {   const std::string own = bb::key("LRA_LQB_", "ESH7", 180, "es5session"); bb::bbSet(own, std::to_string(ssnMs()) + "|1|6900|7110|1|1,7000,30,2.00,0,0"); redraw();
        chk(S->bookSrc == "this chart" && S->lqbKey.empty() && !has(es, l1), "this chart's own Liquidity column first"); bb::bbSet(own, std::string()); }
    // stale: no labels (never Stops)
    bb::bbSet(other, std::to_string(ssnMs() - 20000) + "|1|6900|7110|6|" + items); redraw();
    chk(!S->book.ok && !has(es, l1) && !has(es, "beyond book") && count(es, "Stops") == 0, "a stale post: no labels, no Stops");
    bb::bbSet(other, std::string());
    // ---- the mouse price for Price Wave (LRA_XHS_ES)
    {   bb::bbSet("LRA_XHS_ES", std::string());
        RTX_EVENT ev; std::memset(&ev, 0, sizeof ev); ev.type = E_MOUSE_MOVE; ev.v.mouse.h = 300; ev.v.mouse.v = 800; ev.v.mouse.price = 7001.5f;
        static_cast<SSN_CLASS*>(x)->mouse(&ev); std::string v; chk(bb::bbGet("LRA_XHS_ES", v) && v.size() > 7 && v.substr(v.find('|') + 1) == "7001.5" && bb::stampOf(v) >= 0, "a mouse move posts LRA_XHS_ES = <ms>|7001.5: " + v);
        const std::string v0 = v; ev.v.mouse.h = 303; static_cast<SSN_CLASS*>(x)->mouse(&ev); bb::bbGet("LRA_XHS_ES", v); chk(v == v0, "the same price within 500 ms: not posted again");
        S->xsMs -= 60; ev.v.mouse.price = 7003.0f; ev.v.mouse.h = 310; static_cast<SSN_CLASS*>(x)->mouse(&ev); bb::bbGet("LRA_XHS_ES", v); chk(v.substr(v.find('|') + 1) == "7003", "a 6-tick move after 50 ms: posted (7003)");
        ev.type = E_MOUSE_SCROLL; ev.v.mouse.price = 7100.0f; static_cast<SSN_CLASS*>(x)->mouse(&ev); bb::bbGet("LRA_XHS_ES", v); chk(v.substr(v.find('|') + 1) == "7003", "a wheel event posts nothing");
        bb::bbSet("LRA_XHS_ES", std::string()); }
    // ---- (1.5.1, Rassul 2026-12-22 09:28 CT) the mouse resting on a prior session's high keeps its price on the price chart: a 500 ms clock
    {   SSN_CLASS* z = static_cast<SSN_CLASS*>(x); chk(S->xtOn && mock::timers().count(S->xtId) == 1 && mock::timers()[S->xtId] == 500, "its own 500 ms clock");
        int fake = 0; ssnTestWnd = &fake; ssnTestX = 1300; ssnTestY = 1800; es.draws.clear(); x->draw();
        RTX_EVENT ev; std::memset(&ev, 0, sizeof ev); ev.type = E_MOUSE_MOVE; ev.v.mouse.h = 300; ev.v.mouse.v = 800; ev.v.mouse.price = 7010.25f; S->xsMs -= 1000; z->mouse(&ev);
        RTX_EVENT t; std::memset(&t, 0, sizeof t); t.v.timer.id = S->xtId; std::string v; const int i0 = es.invalidates;
        S->msMs -= 600; bb::bbSet("LRA_XHS_ES", std::string()); chk(z->timer(&t) == RTX_OK && bb::bbGet("LRA_XHS_ES", v) && v.substr(v.find('|') + 1) == "7010.25" && ssnMs() - bb::stampOf(v) < 200, "the mouse rests: its price is posted again with a new time (" + v + ")");
        chk(es.invalidates == i0, "no redraw of this chart for it");
        z->timer(&t); S->msMs -= 600; ssnTestX = 1300 - 400; bb::bbSet("LRA_XHS_ES", std::string()); z->timer(&t); v.clear(); bb::bbGet("LRA_XHS_ES", v); chk(v.empty(), "the cursor left the pane: nothing posted");
        ssnTestX = 1300; S->msMs -= 600; z->timer(&t); v.clear(); bb::bbGet("LRA_XHS_ES", v); chk(v.empty(), "it came back without a mouse event: nothing until IRT says so");
        z->mouse(&ev); int other = 0; ssnTestWnd = &other; S->msMs -= 600; bb::bbSet("LRA_XHS_ES", std::string()); z->timer(&t); v.clear(); bb::bbGet("LRA_XHS_ES", v); chk(v.empty(), "another window over the pane: nothing posted");
        t.v.timer.id = 1; chk(z->timer(&t) == RTX_FAIL, "another indicator's timer is not used up"); ssnTestWnd = nullptr;
        // (review) another contract on the chart: the old clock stops, one new one runs; none after the indicator goes
        for (int k = 0; k < 3; ++k) { es.symbol = k % 2 ? "ESH7" : "ESM7"; x->calc(0); es.draws.clear(); x->draw(); }
        S = static_cast<SSNState*>(es.data); chk(SSN_CLASS::xsTimers().size() == 1 && mock::timers().size() == 1 && S->xtOn && SSN_CLASS::xsTimers().count(S->xtId) == 1, "3 contract changes: still one clock (" + std::to_string(mock::timers().size()) + ")"); es.symbol = "ESH7"; }
    x->destroy(); chk(mock::timers().empty() && SSN_CLASS::xsTimers().empty(), "removed: no clock left"); delete static_cast<SSN_CLASS*>(x); mock::current = nullptr;
    std::filesystem::remove_all(root);
    std::printf("t_ssn150: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
