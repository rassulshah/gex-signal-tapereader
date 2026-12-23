// t_opf_mq.cpp -- lsOptionsProfile 2.9.0 as it ships (OPF_RITHMIC 0) on the mock SDK: the ES dealer file with the SPX chain (2026-12-22 2:52 PM, times moved
// to now), the read at the top from those rows, a second chart (GC, the future's own chain) on the same DLL, a file that goes away.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-unknown-pragmas -Wno-delete-non-virtual-dtor -Imock -I.. t_opf_mq.cpp
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../OptionsProfile.cpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static void put(const std::string& p, const std::string& t) { std::ofstream f(p.c_str(), std::ios::binary | std::ios::trunc); f << t; }
static bool hasT(const mock::Host& h, const std::string& s) { for (const auto& d : h.draws) if (d.text.find(s) != std::string::npos) return true; return false; }
// the fixture with its newest grid 5 minutes before now, every other row moved by the same time
static std::string moved(const char* fx, const char* mkt, bool src, long long& tHigh)
{
    int ny = 0; const long long nk = opfNowKey(ny); std::ifstream f(fx); std::string ln, o; std::vector<std::string> L; long long last = 0;
    auto key = [](const std::string& x, size_t a, size_t& e) { const size_t b = x.find('|', a), c = x.find('|', b + 1); int y, m, d; std::sscanf(x.substr(b + 1, c - b - 1).c_str(), "%d-%d-%d", &y, &m, &d); e = c; return ovl::ctKey(y, m, d, std::atoll(x.c_str() + a)); };
    while (std::getline(f, ln)) { L.push_back(ln); if (ln.compare(0, 4, "OVH|") == 0) { size_t e; last = std::max(last, key(ln, 4, e)); } }
    const long long by = nk - 300 - last; tHigh = ovl::ctKey(2026, 12, 22, 12 * 3600 + 54 * 60) + by;
    for (std::string x : L) {
        if (x.compare(0, 6, "OVSRC|") == 0) { if (src) o += x + "\r\n"; continue; }
        if (x.compare(0, 7, "MARKET|") == 0) x = std::string("MARKET|") + mkt;
        if (x.compare(0, 7, "SYMBOL|") == 0) continue;
        const size_t a = x.compare(0, 4, "OVH|") == 0 || x.compare(0, 4, "OVP|") == 0 || x.compare(0, 4, "OVG|") == 0 ? 4 : x.compare(0, 5, "OVOP|") == 0 || x.compare(0, 5, "OVOC|") == 0 ? 5 : 0;
        if (a) { size_t e; const long long k = key(x, a, e) + by; std::time_t t = (std::time_t)((k / 86400) * 86400 + k % 86400); struct tm g; gmtime_r(&t, &g); char b[48];
            std::snprintf(b, sizeof b, "%lld|%04d-%02d-%02d", k % 86400, g.tm_year + 1900, g.tm_mon + 1, g.tm_mday); x = x.substr(0, a) + b + x.substr(e); }
        o += x + "\r\n"; }
    return o;
}
static void cyc(cppExtension* x, mock::Host& h) { mock::current = &h; h.draws.clear(); x->calc(0); x->draw(); }
static void chart(mock::Host& h, const char* sym, const char* root, double lo, double hi, double last, long long tHigh, long long nk)
{
    h.symbol = sym; h.root = root; h.chart = std::string(root) + "3"; h.seconds = 180; h.tick = 0.25f; h.priceBase = (float)(lo - 40); h.ppp = 7; h.paneBottom = 900;
    const unsigned long now = (unsigned long)std::time(nullptr);
    for (int i = 0; i < 80; ++i) { mock::Bar b; b.time = now - 180UL * (unsigned long)(79 - i); b.open = (float)last; b.high = (float)last + 1.5f; b.low = (float)last - 1.5f; b.close = (float)last; h.bars.push_back(b); }
    int hiBar = 79 - (int)((nk - tHigh) / 180); hiBar = std::max(6, std::min(70, hiBar)); h.bars[(size_t)hiBar].high = (float)hi; h.bars[(size_t)hiBar - 5].low = (float)lo;
    mock::current = &h; bb::bbSet(bb::key("LRA_PBX_", h.symbol, h.seconds, h.chart), std::to_string(opfNowMs()) + "|1," + std::to_string(lo) + "," + std::to_string(hi) + "," + std::to_string(h.bars[(size_t)hiBar].time) + ",x");
}
int main(int argc, char** argv)
{
    // (3.2.0) the lines without the writing column: on NQ now (the ES shows Prism's column or nothing, t_owp)
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "opfmq_tmp"; mkdir(root.c_str(), 0755); for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1); const std::string flex = root + "/InvestorRT/rtx/lsFlexLevels/";
    int ny = 0; const long long nk = opfNowKey(ny); long long tH = 0;
    put(flex + "LRA-Dealer-NQ.csv", moved("fx/spx_es_1222.csv", "NQ", true, tH)); put(flex + "LRA-Dealer-GC.csv", moved("fx/spx_es_1222.csv", "GC", false, tH));
    mock::Host es, gc; chart(es, "NQH7", "NQ", 7343.5, 7386.75, 7370.5, tH, nk); chart(gc, "GCG7", "GC", 7343.5, 7386.75, 7370.5, tH, nk);
    cppExtension* x = CreateExtension(); mock::current = &es; x->setup(); x->init(); cyc(x, es); cyc(x, es);
    OPState* S = static_cast<OptionsProfile*>(x)->slot_.get(x, false); CHECK(S != nullptr); if (!S) return 1;
    std::printf("  ES: [%s] [%s] [%s] [%s] src %s age %lld usable %d why %s\n", S->top.verdict.c_str(), S->top.ps.c_str(), S->top.cr.c_str(), S->top.grow.c_str(), S->src.c_str(), (long long)S->ageMin, S->usable ? 1 : 0, S->drawWhy.c_str());
    CHECK(S->src == "SPX" && hasT(es, "SPX since ") && hasT(es, "Puts building ?") && !hasT(es, "Reinforced") && !hasT(es, "PS 7368 ") && !hasT(es, "x OI") && S->liveOn && S->liveWhy == "no Prism rows" && !S->live.side && !hasT(es, "OptStream") && !hasT(es, "MenthorQ data"));
    if (argc > 1) { std::ofstream f(argv[1]); for (const auto& d : es.draws) f << d.type << "\t" << d.x << "\t" << d.y << "\t" << d.r << "\t" << d.b << "\t" << (unsigned long)d.color << "\t" << d.width << "\t" << d.fsize << "\t" << d.fstyle << "\t" << d.text << "\n"; }
    mock::current = &gc; cyc(x, gc); cyc(x, gc); OPState* G = static_cast<OptionsProfile*>(x)->slot_.get(x, false);
    CHECK(G && G != S && G->src.empty() && !hasT(gc, "Reinforced") && !hasT(gc, "building") && !hasT(gc, "PS 7368 ") && hasT(gc, "PS") && !hasT(gc, "SPX") && !G->liveOn);
    cyc(x, es); CHECK(S->src == "SPX" && hasT(es, "Puts building ?"));
    // (2.7.0) MenthorQ's Prism rows in the same file: a grid at the high, one 2 minutes ago; trades and the market makers' change at the badge's strike and just above price
    const std::string base = moved("fx/spx_es_1222.csv", "NQ", true, tH); const double kb = S->live.k; std::vector<double> ks; { size_t i = base.find("OVK|"); ovl::splitNums(base.substr(i + 4, base.find_first_of("\r\n", i) - i - 4), ks, 200); }
    int kp = -1, kc = -1; for (size_t i = 0; i < ks.size(); ++i) { if (std::fabs(ks[i] - kb) < 1e-6) kp = (int)i; if (kc < 0 && ks[i] > 7371) kc = (int)i; } CHECK(kp >= 0 && kc >= 0);
    auto file = [&](long long t1, int V, int N, int cV, int cN, const char* src, bool cut) {
        std::string z = std::string("PZSRC|") + src + "|1.0092|1|2026-12-22\r\nPZK|"; for (size_t i = 0; i < ks.size(); ++i) { char q[32]; std::snprintf(q, sizeof q, "%s%.2f", i ? "," : "", ks[i]); z += q; } z += "\r\n";
        auto rows = [&](long long t, int pv, int pn, int cv, int cn) { std::time_t tt = (std::time_t)t; struct tm g; gmtime_r(&tt, &g); char h[48]; std::snprintf(h, sizeof h, "|%lld|%04d-%02d-%02d|", t % 86400, g.tm_year + 1900, g.tm_mon + 1, g.tm_mday);
            const char* tg[4] = { "PZPV", "PZPN", "PZCV", "PZCN" }; const int v[4] = { pv, pn, cv, cn }; for (int j = 0; j < 4; ++j) { z += tg[j]; z += h; for (size_t i = 0; i < ks.size(); ++i) { z += i ? "," : ""; z += std::to_string((int)i == (j < 2 ? kp : kc) ? v[j] : 0); } z += "\r\n"; } };
        rows(tH - 60, 4000, -300, 2000, 50); rows(t1, 4000 + V, -300 + N, 2000 + cV, 50 + cN); std::string f = base; size_t e = f.rfind("\r\nOV"); e = f.find("\r\n", e + 2) + 2; if (cut) z.resize(z.size() * 3 / 4);
        put(flex + "LRA-Dealer-NQ.csv", f.substr(0, e) + z + f.substr(e)); };
    auto again = [&](cppExtension* q, mock::Host& h, OPState* o) { o->liveMs = -100000; o->checkMs = -100000; o->stamp = -2; o->statusMs = -100000; cyc(q, h); };
    file(nk - 120, 3000, 1000, 5000, -850, "SPX", false); again(x, es, S);
    std::printf("  Prism: strike %.2f [%s] [%s] why %s range %.2f grids %zu\n", S->live.k, S->live.l1.c_str(), S->live.l2.c_str(), S->liveWhy.c_str(), S->adr, S->P.g.size());
    CHECK(S->liveOn && S->live.written && S->live.k == kb && hasT(es, "Put writing: ") && hasT(es, "2.0x ?") && hasT(es, "Call buying: ") && !hasT(es, "uts building") && hasT(es, "SPX since ") && !hasT(es, "PZ"));
    {   std::ifstream f(flex + "OptionsProfile.status-NQ-180-NQH7.txt"); std::stringstream b; b << f.rdbuf(); CHECK(b.str().find("LIVE,2.1.1,on,ok,Put writing: Moderate 2.0x ? | Call buying: Light 1.4x ?") != std::string::npos && b.str().find("Prism SPX 2 grids") != std::string::npos); }
    {   // (2.9.0) the exchange with the Reinforcement pane: this chart's Prism read goes out; the pane's two lines come in while they are fresh and about this pullback
        const std::string kO = bb::key("LRA_OPL_", es.symbol, es.seconds, es.chart), kR = bb::key("LRA_RFL_", es.symbol, es.seconds, es.chart); std::string v; rfl::Line L;
        std::printf("  handed over: %s\n", bb::bbGet(kO, v) ? v.c_str() : "-");
        CHECK(bb::bbGet(kO, v) && rfl::decIndex(v, opfNowMs(), S->tExt, 1, L) && L.text.find("NDX 73") == 0 && L.text.find("put writing 2.0x ?") != std::string::npos);
        rfl::Row r; r.tExt = S->tExt; r.dir = 1; r.k = 7370; r.x = 3.6; r.side = 1; r.isNew = true; r.few = false; r.ax = 1.05; r.aFew = false;
        bb::bbSet(kR, rfl::encLines(opfNowMs(), r, "NQ")); cyc(x, es); CHECK(S->paneOn && hasT(es, "Put writing: Heavy 3.6x ?") && hasT(es, "Calls even: 1.0x") && !hasT(es, "Call buying") && hasT(es, "SPX since "));
        r.tExt += 180; bb::bbSet(kR, rfl::encLines(opfNowMs(), r, "NQ")); cyc(x, es); CHECK(!S->paneOn && hasT(es, "2.0x ?") && !hasT(es, "3.6x"));                    // another pullback's lines
        r.tExt -= 180; bb::bbSet(kR, rfl::encLines(opfNowMs() - 40000, r, "NQ")); cyc(x, es); CHECK(!S->paneOn && hasT(es, "2.0x ?")); bb::bbSet(kR, std::string());      // the pane was removed 40 s ago
        const std::string kG = bb::key("LRA_RFL_", gc.symbol, gc.seconds, gc.chart); mock::current = &gc; cyc(x, gc); OPState* Q = static_cast<OptionsProfile*>(x)->slot_.get(x, false); r.tExt = Q->tExt; r.side = -1; r.x = .4;
        bb::bbSet(kG, rfl::encLines(opfNowMs(), r, "GC")); cyc(x, gc); CHECK(Q->paneOn && hasT(gc, "Put buying: ") && hasT(gc, "2.5x ?")); bb::bbSet(kG, std::string()); cyc(x, gc); CHECK(!Q->paneOn && !hasT(gc, "Put buying")); mock::current = &es; cyc(x, es); }
    std::string logf; {   std::FILE* pp = popen(("ls " + flex + "LRA-OptReadMQ-NQ-180-*.csv 2>/dev/null").c_str(), "r"); char b[300] = { 0 }; if (pp) { if (std::fgets(b, sizeof b, pp)) logf = b; pclose(pp); } while (!logf.empty() && logf.back() == '\n') logf.pop_back(); }
    auto lines = [&]() { std::ifstream f(logf); std::string l; int c = 0; while (std::getline(f, l)) ++c; return c; };
    CHECK(!logf.empty()); const int l0 = lines(); CHECK(l0 >= 1 && l0 <= 2); again(x, es, S); again(x, es, S); CHECK(lines() == l0 || lines() == l0 + 1);   // the same state is written once (the first one can wait 20 s for the file)
    file(nk - 90, 3000, 200, 5000, -100, "SPX", false); again(x, es, S); CHECK(S->live.written && hasT(es, "1.1x ?") && hasT(es, "Calls even"));   // it stays down to 1.1x; the calls went under it
    file(nk - 80, 3000, -500, 5000, 900, "SPX", false); again(x, es, S); CHECK(!S->live.written && hasT(es, "Puts building") && !hasT(es, "Puts building ?") && hasT(es, "Call writing: "));
    file(nk - 70, 3000, 1000, 5000, -850, "SPX", true); again(x, es, S); CHECK(S->P.bad && hasT(es, "Puts building ?") && !hasT(es, "Put writing") && hasT(es, "SPX since ") && S->out.ok);   // a broken row: the levels stay, no side
    file(nk - 1500, 3000, 1000, 5000, -850, "SPX", false); again(x, es, S);
    {   const bool closed = nk % 86400 >= 54000 && (nk - 1500) % 86400 >= 53100; CHECK(closed || (hasT(es, "Puts building ?") && !hasT(es, "Put writing") && !hasT(es, "Call "))); }   // Prism 25 minutes old: MenthorQ's normal rows alone
    file(nk - 60, 3000, 1000, 5000, -850, "NDX", false); again(x, es, S); std::printf("  NDX: %s [%s] %s n %.0f\n", S->liveWhy.c_str(), S->live.l1.c_str(), S->live.l2.c_str(), S->live.n); CHECK(S->live.written);
    {   // (2.8.0) the dealers line: the same file with a gamma row, an up wave shows none, a down wave does in market hours (the clock is the computer's: both cases)
        auto gam = [&](const char* v) { std::string f = base; size_t e = f.rfind("\r\nOV"); e = f.find("\r\n", e + 2) + 2; std::time_t tt = (std::time_t)(nk - 60); struct tm g; gmtime_r(&tt, &g); char h[64]; std::snprintf(h, sizeof h, "PZG|%lld|%04d-%02d-%02d|%s\r\n", (nk - 60) % 86400, g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, v); put(flex + "LRA-Dealer-NQ.csv", f.substr(0, e) + h + f.substr(e)); };
        gam("-0.4500"); again(x, es, S); CHECK(S->P.gam == -0.45 && !hasT(es, "Dealers") && hasT(es, "Puts building ?") && S->live.l3.empty());
        mock::current = &es; const int hb = std::max(6, std::min(70, 79 - (int)((nk - tH) / 180))); es.bars[(size_t)hb].high = 7372.f; es.bars[(size_t)hb].low = 7350.f; es.bars[(size_t)hb - 5].high = 7386.75f;
        bb::bbSet(bb::key("LRA_PBX_", es.symbol, es.seconds, es.chart), std::to_string(opfNowMs()) + "|-1,7386.75,7350," + std::to_string(es.bars[(size_t)hb].time) + ",x"); again(x, es, S);
        const long long sod = nk % 86400; const bool rth = sod >= 30600 + 60 && sod <= 54000 - 60, out = sod < 30600 - 60 || sod > 54000 + 60; std::printf("  down wave: [%s] [%s] [%s] rth %d\n", S->live.l1.c_str(), S->live.l2.c_str(), S->live.l3.c_str(), rth ? 1 : 0);
        CHECK(S->ctx.dir < 0 && S->live.dir < 0); if (rth) CHECK(hasT(es, "Dealers sell drops ?")); if (out) CHECK(!hasT(es, "Dealers"));
        gam("0.1200"); again(x, es, S); if (rth) CHECK(hasT(es, "Dealers: no help") && !hasT(es, "sell drops")); if (out) CHECK(!hasT(es, "Dealers")); }
    std::remove(logf.c_str());
    {   // (2.8.1, review) the file cannot be opened for a moment: the last data stays, and a good file is read again at the next check
        const std::string src0 = S->src; const size_t n0 = S->H.t.size(); const long long l0k = S->loads; std::remove((flex + "LRA-Dealer-NQ.csv").c_str()); S->checkMs = S->liveMs = -100000; cyc(x, es);
        CHECK(!src0.empty() && S->src == src0 && S->H.t.size() == n0 && S->loads == l0k && hasT(es, "PS") && !hasT(es, "no MenthorQ options data"));
        put(flex + "LRA-Dealer-NQ.csv", ""); S->checkMs = S->liveMs = -100000; cyc(x, es); CHECK(S->src == src0 && S->loads == l0k);
        put(flex + "LRA-Dealer-NQ.csv", base); S->checkMs = S->liveMs = -100000; cyc(x, es); CHECK(S->src == "SPX" && S->loads == l0k + 1 && hasT(es, "PS")); }
    {   // (2.8.1, review) another label: the key under the old one goes; another symbol: nothing of the old market stays; back again: all of it
        std::string v; const std::string k0 = bb::key("LRA_OPC_", es.symbol, es.seconds, es.chart); CHECK(bb::bbGet(k0, v) && !v.empty()); const std::string lab = es.chart; es.chart = "ES9"; cyc(x, es); cyc(x, es);
        v.clear(); bb::bbGet(k0, v); CHECK(v.empty()); const std::string k1 = bb::key("LRA_OPC_", es.symbol, es.seconds, es.chart); CHECK(bb::bbGet(k1, v) && !v.empty());
        const std::string sy = es.symbol, ro = es.root; es.symbol = "AAPL"; es.root = "AAPL"; cyc(x, es); cyc(x, es); v.clear(); bb::bbGet(k1, v); CHECK(v.empty() && es.draws.empty() && S->mkt.empty() && S->src.empty());
        es.root = ""; cyc(x, es); CHECK(es.draws.empty()); es.symbol = sy; es.root = ro; es.chart = lab; cyc(x, es); cyc(x, es); CHECK(S->src == "SPX" && hasT(es, "PS"));
        es.root = ""; cyc(x, es); CHECK(S->src == "SPX"); es.root = ro; }   // a root IRT cannot name for a moment changes nothing
    for (mock::Host* h : { &gc, &es }) { mock::current = h; x->destroy(); }
    delete static_cast<OptionsProfile*>(x); std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
