// t_ssn140.cpp - lsSessionCandles 1.4.0 on the mock SDK (ES 3-minute Dec 1-16, as t_ssn_host): (Rassul 2026-12-19 18:38 / 19:32 / 21:19 CT "just use
// target") the read = one Target line in the direction of Price Wave's hourly colour (LRA_ALN1_ES), Above / Below when it is unknown / flat / stale;
// (17:46 / 21:20 "liquidity labels - yes") each ended session's untaken high / low reads the liquidity beyond it instead of "Stops".
// g++ -std=c++17 -DLSPERF_FAKE -DHB_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-unknown-pragmas -Wno-delete-non-virtual-dtor
//     -I../tests_liqprofile/mock -I.. t_ssn140.cpp ; run from tests_sessioncandles
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SessionCandles.cpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <filesystem>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static bool has(const mock::Host& h, const std::string& t) { for (const auto& d : h.draws) if (d.type == "text" && d.text == t) return true; return false; }
static const mock::Draw* find(const mock::Host& h, const std::string& t) { for (const auto& d : h.draws) if (d.type == "text" && d.text == t) return &d; return nullptr; }
static int count(const mock::Host& h, const std::string& t) { int c = 0; for (const auto& d : h.draws) if (d.type == "text" && d.text == t) ++c; return c; }
static std::string get(const std::string& p) { std::ifstream f(p); std::stringstream s; s << f.rdbuf(); return s.str(); }
static std::string hourly(int h, long long ms) { aln::Tl T; T.ms = ms; T.curS = 20803; T.curK = 20803LL * 8 + 3; T.dNow = h; T.hNow = h; T.H.push_back(std::make_pair(T.curK - 1, h)); return aln::encode(T); }
int main() {
    chk(std::string(ssn::VERSION) == "1.4.0", "SessionCandlesLogic 1.4.0");
    const std::string root = "ssn140_tmp"; std::filesystem::remove_all(root);
    for (const char* d : { "", "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "es3"; es.seconds = 180; es.tick = 0.25f; es.paneTop = 600; es.paneBottom = 1000; es.paneLeft = 0; es.paneRight = 2000; es.scaleLeft = 1940;
    { std::ifstream in("es3m_tail.txt"); long long t; double o, h, l, c, v;
      while (in >> t >> o >> h >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; es.bars.push_back(b); } }
    es.visFrom = -1; es.visTo = (int)es.bars.size() - 1;
    mock::current = &es; cppExtension* x = CreateExtension(); x->setup(); x->init();
    auto axis = [&]() { double lo = 0, hi = 0; x->scale(std::max(0, es.visFrom), es.visTo, &lo, &hi); es.priceBase = (float)lo; es.ppp = (float)((es.paneBottom - es.paneTop) / (hi - lo)); };
    x->calc(0); axis(); x->calc(0); es.draws.clear(); x->draw();
    SSNState* S = static_cast<SSNState*>(es.data);
    chk(S && S->R.ok && S->R.up && S->R.dn && S->R.up->nm == "DH" && S->R.dn->nm == "DL", "the read: DH above, DL below");
    if (!S) return 1;
    auto redraw = [&]() { S->bookMs = -100000; x->calc(0); es.draws.clear(); x->draw(); };
    // ---- logic: setTarget
    {   ssn::Read R = S->R; ssn::setTarget(R, 1); chk(R.dir == 1 && R.tgt >= 0 && R.all[(size_t)R.tgt].nm == "DH", "hourly up: Target = Above (DH)");
        ssn::setTarget(R, -1); chk(R.dir == -1 && R.tgt >= 0 && R.all[(size_t)R.tgt].nm == "DL", "hourly down: Target = Below (DL)");
        ssn::setTarget(R, 0); chk(R.dir == 0 && R.tgt < 0 && R.tgtWhy.empty(), "flat / unknown: no Target");
        ssn::Read N; N.ok = true; ssn::Lvl a; a.nm = "PDH"; a.px = 100; a.hi = true; a.taken = 20803LL * 86400 + 9 * 3600 + 21 * 60; ssn::Lvl b = a; b.nm = "AH"; b.taken = 20803LL * 86400 + 3 * 3600;
        N.all.push_back(b); N.all.push_back(a); ssn::setTarget(N, 1);
        chk(N.tgt < 0 && N.tgtWhy == "none left above (PDH taken 9:21 AM)", "none left above: names the last high taken (" + N.tgtWhy + ")");
        ssn::setTarget(N, -1); chk(N.tgtWhy == "none left below", "none left below, no low taken: " + N.tgtWhy); }
    // ---- no hourly post: Above / Below as 1.3.4
    redraw(); chk(S->hrDir == 0 && has(es, "Above") && has(es, "Below") && !has(es, "Target"), "no Price Wave post: Above / Below (1.3.4)");
    const std::string hk = "LRA_ALN1_ES";
    // ---- hourly up: Target DH
    bb::bbSet(hk, hourly(1, ssnMs())); redraw();
    chk(S->hrDir == 1 && has(es, "Target") && has(es, "DH 7,058.50") && has(es, "  +17.50") && !has(es, "Above") && !has(es, "Below") && !has(es, "DL 6,948.75"), "hourly up: Target DH 7,058.50 +17.50, no Above / Below");
    {   const mock::Draw* t = find(es, "DH 7,058.50"); const mock::Draw* g = find(es, "Target"); int green = 0;
        for (const auto& d : es.draws) if (d.type == "line" && d.pen == (COLOR)ssn::C_UP && g && d.x > g->r - 2 && d.x < (t ? t->x : 0) + 2 && d.y >= g->y - 12 && d.y <= g->b + 2) ++green;
        chk(t && t->color == (COLOR)ssn::C_STOPS && green >= 3, "the level in amber, a green arrow before it (" + std::to_string(green) + " strokes)"); }
    {   S->statusCk = -100000; x->calc(0); const std::string st = get(root + "/InvestorRT/rtx/lsFlexLevels/SessionCandles.status-ES-180.txt");
        chk(st.find("TARGET,hourly up,DH 7058.50") != std::string::npos, "status: TARGET,hourly up,DH 7058.50"); }
    // ---- hourly down: Target DL
    bb::bbSet(hk, hourly(-1, ssnMs())); redraw();
    chk(S->hrDir == -1 && has(es, "DL 6,948.75") && has(es, "  -92.25") && !has(es, "DH 7,058.50") && !has(es, "Above"), "hourly down: Target DL 6,948.75 -92.25");
    // ---- flat / stale: Above / Below
    bb::bbSet(hk, hourly(0, ssnMs())); redraw(); chk(S->hrDir == 0 && has(es, "Above") && !has(es, "Target"), "hourly flat: Above / Below");
    bb::bbSet(hk, hourly(1, ssnMs() - 700000)); redraw(); chk(S->hrDir == 0 && has(es, "Above") && !has(es, "Target"), "a post over 10 minutes old: Above / Below");
    // ---- the liquidity labels (the Liquidity column's post of t_ssn_host's 1.2.0 test)
    bb::bbSet(hk, hourly(1, ssnMs())); redraw();
    const int stops0 = count(es, "Stops"); chk(stops0 > 0 && !has(es, "no big bids"), "no Liquidity post: Stops (" + std::to_string(stops0) + ")");
    {   const std::string key = bb::key("LRA_LQB_", "ESH7", 180, "es3");
        const std::string items = "0,7055,40,5.00,0,0;0,7058,40,3.40,0,60;0,7060,20,1.20,0,0;0,7080,10,4.50,0,0;1,7000,30,2.00,0,0;1,6940,0,2.50,80,0";
        bb::bbSet(key, std::to_string(ssnMs()) + "|1|6900|7110|6|" + items); redraw();
        const double w = 0.2 * S->adr; const int z1 = (int)std::floor(7058.5 + w);
        long long lots = 40; double big = 3.4; if (7060 <= z1) lots += 20; if (7080 <= z1) { lots += 10; big = 4.5; }
        char l1[48], l2[48]; std::snprintf(l1, sizeof l1, "%s %.1fx", ssn::sizeWord(big), big); std::snprintf(l2, sizeof l2, "%lld offers", lots);
        const mock::Draw* a = find(es, l1); const mock::Draw* b = find(es, l2);
        chk(a && b && a->color == (COLOR)ssn::C_DN && b->color == (COLOR)ssn::C_DN && a->y < b->y, std::string("DH (Wed's Day high): ") + l1 + " over " + l2 + " in red");
        chk(has(es, "no big bids") && find(es, "no big bids")->color == (COLOR)ssn::C_MUT, "DL (Wed's Day low): no big bids");
        const int stops1 = count(es, "Stops"); chk(stops1 < stops0, "fewer Stops: the levels the book covers read their liquidity (" + std::to_string(stops0) + " -> " + std::to_string(stops1) + ")");
        bool beyond = true; for (const auto& kv : S->R.sesL) if (kv.second.st == 3 && kv.second.lots != 0) beyond = false; chk(beyond && !S->R.sesL.empty(), "levels beyond the book (st 3) keep Stops (" + std::to_string(S->R.sesL.size()) + " levels read)");
        S->statusCk = -100000; x->calc(0); const std::string st = get(root + "/InvestorRT/rtx/lsFlexLevels/SessionCandles.status-ES-180.txt");
        chk(st.find("SESLIQ,") != std::string::npos, "status: SESLIQ lines");
        // no text over another text, every text inside the pane
        std::vector<const mock::Draw*> T; for (const auto& d : es.draws) if (d.type == "text") T.push_back(&d);
        bool in = true, clear = true; for (const auto* q : T) if (q->y < es.paneTop || q->b > es.paneBottom || q->x < es.paneLeft || q->r > es.paneRight + 2) in = false;
        for (size_t i = 0; i < T.size(); ++i) for (size_t j = i + 1; j < T.size(); ++j) { const auto* p = T[i]; const auto* q = T[j];
            if (p->x < q->r - 2 && q->x < p->r - 2 && p->b - 12 < q->b && q->b - 12 < p->b) { clear = false; std::printf("  overlap '%s' / '%s'\n", p->text.c_str(), q->text.c_str()); } }
        chk(in && clear, "texts inside the pane, none over another (" + std::to_string(T.size()) + ")");
        // a stale post: Stops again
        bb::bbSet(key, std::to_string(ssnMs() - 20000) + "|1|6900|7110|6|" + items); redraw(); chk(count(es, "Stops") == stops0 && !has(es, l1), "a stale post: Stops again"); }
    x->destroy(); delete static_cast<SSN_CLASS*>(x); mock::current = nullptr;
    std::printf("t_ssn140: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
