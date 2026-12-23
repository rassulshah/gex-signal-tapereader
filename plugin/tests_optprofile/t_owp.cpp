// t_opf_mq.cpp -- lsOptionsProfile 2.9.0 as it ships (OPF_RITHMIC 0) on the mock SDK: the ES dealer file with the SPX chain (2026-12-22 2:52 PM, times moved
// to now), the read at the top from those rows, a second chart (GC, the future's own chain) on the same DLL, a file that goes away.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-unknown-pragmas -Wno-delete-non-virtual-dtor -Imock -I.. t_opf_mq.cpp
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../OptionsProfile.cpp"
#include <cstdio>
#include <map>
#include <set>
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
static long long g_off = 0;   // the mock's getLocaltime reads a candle's time as Greenwich: the candles carry the moved clock
static void chart(mock::Host& h, const char* sym, const char* root, double lo, double hi, double last, long long tHigh, long long nk)
{
    h.symbol = sym; h.root = root; h.chart = std::string(root) + "3"; h.seconds = 180; h.tick = 0.25f; h.priceBase = (float)(lo - 40); h.ppp = 7; h.paneBottom = 900;
    const unsigned long now = (unsigned long)((long long)std::time(nullptr) + g_off);
    for (int i = 0; i < 80; ++i) { mock::Bar b; b.time = now - 180UL * (unsigned long)(79 - i); b.open = (float)last; b.high = (float)last + 1.5f; b.low = (float)last - 1.5f; b.close = (float)last; h.bars.push_back(b); }
    int hiBar = 79 - (int)((nk - tHigh) / 180); hiBar = std::max(6, std::min(70, hiBar)); h.bars[(size_t)hiBar].high = (float)hi; h.bars[(size_t)hiBar - 5].low = (float)lo;
    mock::current = &h; bb::bbSet(bb::key("LRA_PBX_", h.symbol, h.seconds, h.chart), std::to_string(opfNowMs()) + "|1," + std::to_string(lo) + "," + std::to_string(hi) + "," + std::to_string(h.bars[(size_t)hiBar].time) + ",x");
}

// t_owp.cpp - (3.2.0, Rassul 2026-12-23 14:41 CT "The column for the es should use prism and use spx", 14:49 "You need to use prism so nothinoutside those hours instead of falling back") the ES
// chart's writing column from MenthorQ's Prism: SPX contracts since the extreme, what is left after sold and bought cancel out; nothing before 8:30 AM / after 3:00 PM or without fresh rows,
// even when the live ES options run. The computer's clock is moved by the time zone: 11 AM, then 3:10 PM, then 8 AM
static void clockAt(int h, int m) { const long long u = (long long)std::time(nullptr) % 86400; long long off = (long long)h * 3600 + m * 60 - u; if (off > 43200) off -= 86400; if (off < -43200) off += 86400; g_off = off; char b[40]; const long long a = -off, c = std::llabs(a);
    std::snprintf(b, sizeof b, "FAK%s%lld:%02lld:%02lld", a < 0 ? "-" : "+", c / 3600, c / 60 % 60, c % 60); setenv("TZ", b, 1); tzset(); }
struct Cellp { double k; int pv, pn, cv, cn; };
int main(int argc, char** argv)
{
    const std::string root = "opfowp_tmp"; mkdir(root.c_str(), 0755); for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1); const std::string flex = root + "/InvestorRT/rtx/lsFlexLevels/"; int run = 0;
    for (const auto& hm : { std::make_pair(11, 0), std::make_pair(15, 10), std::make_pair(8, 0) }) { ++run; clockAt(hm.first, hm.second); const bool open = run == 1;
        int ny = 0; const long long nk = opfNowKey(ny); CHECK(nk % 86400 / 60 == hm.first * 60 + hm.second || nk % 86400 / 60 == hm.first * 60 + hm.second + 1); long long tH = 0; const std::string base = moved("fx/spx_es_1222.csv", "ES", true, tH);
        std::vector<double> ks; { size_t i = base.find("OVK|"); ovl::splitNums(base.substr(i + 4, base.find_first_of("\r\n", i) - i - 4), ks, 200); } auto idx = [&](double k) { for (size_t i = 0; i < ks.size(); ++i) if (std::fabs(ks[i] - k) < 1e-6) return (int)i; return -1; };
        // grids = one row of cells per time: the day's totals and the market makers' net position (0 = nothing at the other strikes)
        auto file = [&](const std::vector<std::pair<long long, std::vector<Cellp> > >& G, const char* src = "SPX") { std::string z = std::string("PZSRC|") + src + "|1.0092|1|2026-12-22\r\nPZK|"; for (size_t i = 0; i < ks.size(); ++i) { char q[32]; std::snprintf(q, sizeof q, "%s%.2f", i ? "," : "", ks[i]); z += q; } z += "\r\n";
            for (const auto& g : G) { std::time_t tt = (std::time_t)g.first; struct tm c; gmtime_r(&tt, &c); char h[48]; std::snprintf(h, sizeof h, "|%lld|%04d-%02d-%02d|", g.first % 86400, c.tm_year + 1900, c.tm_mon + 1, c.tm_mday); const char* tg[4] = { "PZPV", "PZPN", "PZCV", "PZCN" };
                for (int j = 0; j < 4; ++j) { std::vector<int> v(ks.size(), 0); for (const Cellp& q : g.second) { const int i = idx(q.k); CHECK(i >= 0); if (i >= 0) v[(size_t)i] = j == 0 ? q.pv : j == 1 ? q.pn : j == 2 ? q.cv : q.cn; } z += tg[j]; z += h; for (size_t i = 0; i < v.size(); ++i) z += (i ? "," : "") + std::to_string(v[i]); z += "\r\n"; } }
            size_t e = base.rfind("\r\nOV"); e = base.find("\r\n", e + 2) + 2; put(flex + "LRA-Dealer-ES.csv", base.substr(0, e) + z + base.substr(e)); };
        put(flex + "LRA-Dealer-ES.csv", base); mock::Host es; chart(es, "ESH7", "ES", 7343.5, 7386.75, 7370.5, tH, nk); es.paneRight = 1200; cppExtension* x = CreateExtension(); mock::current = &es; x->setup(); x->init(); cyc(x, es); cyc(x, es);
        OPState* S = static_cast<OptionsProfile*>(x)->slot_.get(x, false); CHECK(S != nullptr); if (!S) return 1;
        auto again = [&]() { S->liveMs = S->wMs = S->checkMs = S->statusMs = -100000; S->stamp = -2; cyc(x, es); };
        auto nothing = [&]() { std::string v; return !S->wOn && !hasT(es, "since high") && !hasT(es, "uts ") && !hasT(es, "alls ") && !hasT(es, "einforced") && !bb::bbGet(bb::key("LRA_OWC_", "ESH7", 180, "ES3"), v) && hasT(es, "Options") && hasT(es, "PS") && S->out.ok; };
        const double kp = S->out.ps >= 0 ? S->out.rows[(size_t)S->out.ps].k : 0, kc = S->out.cr >= 0 ? S->out.rows[(size_t)S->out.cr].k : 0; std::printf("  %d:%02d PS %.0f CR %.0f, no Prism rows: %s\n", hm.first, hm.second, kp, kc, S->wWhy.c_str());
        CHECK(kp > 0 && nothing());
        // the live ES options are there and fresh: still nothing
        put(flex + "LRA-OptLive-ES.csv", "junk"); again(); CHECK(nothing() && !S->W);
        // puts sold at the PS since the high: 9,000 traded, the market makers took 2,000 of them net -> 5,500 sold, 3,500 bought: 1.6x, 2,000 left
        const std::vector<Cellp> a = { { kp, 40000, -300, 8000, 0 }, { kp + 5, 5000, 0, 5000, 0 } }, b = { { kp, 49000, 1700, 12000, -600 }, { kp + 5, 8000, -900, 9000, 1500 } };
        file({ { tH - 60, a }, { nk - 120, b } }); again();
        std::printf("  Prism: %s [%s] [%s] [%s] %s\n", S->wOn ? "on" : "off", S->wr.v.c_str(), S->wr.l1.c_str(), S->wr.l2.c_str(), S->wWhy.c_str());
        if (!open) { CHECK(nothing()); CHECK(S->wPrism == "outside 8:30 AM - 3:00 PM"); mock::current = &es; x->destroy(); delete static_cast<OptionsProfile*>(x); continue; }
        CHECK(S->wOn && S->wr.net && S->wr.src == "SPX" && S->wDraw == "ok" && hasT(es, "SPX since high") && S->wr.key.i >= 0 && S->wr.s[(size_t)S->wr.key.i].k == kp && std::fabs(S->wr.s[(size_t)S->wr.key.i].p.sold - 5500) < 1 && std::fabs(S->wr.s[(size_t)S->wr.key.i].p.bought - 3500) < 1);
        CHECK(S->wr.key.lead == 1 && std::fabs(S->wr.key.x - 5501.0 / 3501) < 1e-9 && hasT(es, "PW 1.5x") && hasT(es, "Puts written: Moderate 1.5x") && S->wr.tv == 0);
        if (argc > 1) { std::ofstream f(argv[1]); for (const auto& d : es.draws) f << d.type << "\t" << d.x << "\t" << d.y << "\t" << d.r << "\t" << d.b << "\t" << (unsigned long)d.color << "\t" << d.width << "\t" << d.fsize << "\t" << d.fstyle << "\t" << d.text << "\n"; }
        {   // one colour a bar, its length = what is left: puts sold green, bought red; calls bought green, sold red. The four bars of the two strikes: 2,000 / 600 / 900 / 1,500
            int g = 0, r = 0, two = 0; std::map<int, int> at; for (const auto& d : es.draws) if (d.type == "box" && d.x >= S->wL + owl::BAR_X && d.r <= S->wR && d.b - d.y == olp::BAR_H) { const unsigned c = (unsigned)d.color & 0xFFFFFF; if (at[d.y]++) ++two; if (c == olp::C_PUT) g += d.r - d.x; if (c == olp::C_CALL) r += d.r - d.x; }
            std::printf("  bars %zu green %d red %d px\n", at.size(), g, r); CHECK(two == 0 && at.size() == 4 && std::abs(g - (int)std::lround(owl::BAR_MAX * (2000 + 600) / 2000.0)) <= 2 && std::abs(r - (int)std::lround(owl::BAR_MAX * (900 + 1500) / 2000.0)) <= 2); }
        // Prism's strikes sit on the Options column's own rows, its key strike is never named twice
        {   std::set<int> ly; for (const auto& d : es.draws) if (d.type == "text" && d.x < S->wL && d.x > S->wL - 10 && d.text.size() == 4 && d.text[0] == '7') ly.insert(d.y); int n = 0; for (const auto& d : es.draws) if (d.type == "text" && d.x == S->wL + 3 && d.text == "C") { ++n; CHECK(ly.count(d.y + owl::DY)); } CHECK(n == 3); CHECK(!hasT(es, olp::strikeText(kp) + " p")); }
        // bought; even inside the counting error; few; a broken row; 13 minutes old; NDX rows in the ES file: the last three show nothing
        { std::vector<Cellp> q = b; q[0].pn = -2300; file({ { tH - 60, a }, { nk - 120, q } }); again(); CHECK(S->wOn && S->wr.key.lead == -1 && S->wr.v == "Not reinforced" && hasT(es, "PB 1.5x")); }
        { std::vector<Cellp> q = b; q[0].pn = -290; file({ { tH - 60, a }, { nk - 120, q } }); again(); CHECK(S->wOn && S->wr.key.lead == 0 && S->wr.l1.find("Puts even: 1.0x") == 0); }
        { std::vector<Cellp> q = b; q[0].pv = 40200; q[0].pn = -250; file({ { tH - 60, a }, { nk - 120, q } }); again(); CHECK(S->wOn && S->wr.key.few && S->wr.l1 == "Few puts traded"); }
        // (review) nearly all one way = the two grids do not belong together: no side, no number; more on one side but within the count's error: "about even", no number
        { std::vector<Cellp> q = b; q[0].pn = 8400; file({ { tH - 60, a }, { nk - 120, q } }); again(); CHECK(S->wOn && !S->wr.key.known && S->wr.l1 == "Puts: side not known" && hasT(es, "Puts: side not known") && !hasT(es, "1.0x") && !hasT(es, "PW") && !hasT(es, "PB")); }
        { std::vector<Cellp> a2 = a, q = b; a2[0].pn = -60000; q[0].pn = -58000; file({ { tH - 60, a2 }, { nk - 120, q } }); again(); CHECK(S->wOn && S->wr.key.known && S->wr.key.lead == 0 && S->wr.l1 == "Puts about even" && !hasT(es, "1.5x")); }
        file({ { tH - 60, a }, { nk - 13 * 60, b } }); again(); CHECK(nothing()); file({ { tH - 60, a }, { nk - 120, b } }, "NDX"); again(); CHECK(nothing() && S->wPrism == "no SPX rows");
        file({ { nk - 600, a }, { nk - 120, b } }); again(); std::printf("  first grid %lld min after the high: %s\n", (nk - 600 - tH) / 60, S->wWhy.c_str()); CHECK((nk - 600 - tH) / 60 > 25 ? nothing() && S->wPrism == "Prism started after the extreme" : S->wOn);
        // the memory is the last closed candle's: the same after the chart was opened again
        { std::vector<std::pair<long long, std::vector<Cellp> > > G; for (int i = 0; i <= 20; ++i) { std::vector<Cellp> q = a; const double f = i / 20.0; q[0].pv += (int)(9000 * f); q[0].pn += (int)((i < 17 ? 1200 : 560) * f); G.push_back({ tH - 60 + (long long)((nk - 60 - tH) * f), q }); } file(G); again(); const std::string s1 = owl::statusText(S->wr); const int l1 = S->wr.key.lead; cyc(x, es); again();
          cppExtension* y = CreateExtension(); y->setup(); y->init(); cyc(y, es); cyc(y, es); OPState* T = static_cast<OptionsProfile*>(y)->slot_.get(y, false); std::printf("  memory: %s\n", s1.c_str()); CHECK(T && T->wOn && owl::statusText(T->wr) == s1 && T->wr.key.lead == l1 && owl::statusText(S->wr) == s1); delete static_cast<OptionsProfile*>(y); }
        // a badge from a bigger move (LRA_PBM_): the newest move's strikes are all under 1.0x
        {   file({ { tH - 60, a }, { nk - 120, b } }); again(); const std::string pk = bb::key("LRA_PBX_", es.symbol, es.seconds, es.chart), mk = bb::key("LRA_PBM_", es.symbol, es.seconds, es.chart); std::string old; bb::bbGet(pk, old); const long long ext = S->ctx.extDt; char h[120]; const double o2 = kp + 1.5;
            std::snprintf(h, sizeof h, "%lld|1,%.10g,7386.75,%lld,x", opfNowMs(), o2, ext); bb::bbSet(pk, h); again(); const int ps0 = S->out.ps; const double k0 = ps0 >= 0 ? S->out.rows[(size_t)ps0].k : 0;
            std::snprintf(h, sizeof h, "%lld|1,%.10g,%lld|7343.5,7386.75,7369", opfNowMs(), o2, ext); bb::bbSet(mk, h); again(); std::printf("  start %.2f: PS %.0f alone, %.0f with the bigger move (%d), CR move %d\n", o2, k0, S->out.ps >= 0 ? S->out.rows[(size_t)S->out.ps].k : 0, S->out.psMv, S->out.crMv);
            CHECK(ps0 < 0 && S->ctx.more.size() == 1 && S->out.ps >= 0 && S->out.rows[(size_t)S->out.ps].k == kp && S->out.psMv == 1);
            std::snprintf(h, sizeof h, "%lld|1,%.10g,%lld|7343.5,7386.75,7369", opfNowMs(), o2 + 1, ext); bb::bbSet(mk, h); again(); CHECK(S->ctx.more.empty() && S->out.ps < 0);   // posted with another wave: not used
            for (const char* bad : { "", "|", "x|1|2", "7343.5,7386.75", "7343.5,abc,0;;", "-5,7,0", "7343.5,7386.75,0,9" }) { std::snprintf(h, sizeof h, "%lld|1,%.10g,%lld|%s", opfNowMs(), o2, ext, bad); bb::bbSet(mk, h); again(); CHECK(S->ctx.more.empty() || std::string(bad) == "7343.5,abc,0;;"); }
            bb::bbSet(mk, std::string()); bb::bbSet(pk, old); }
        {   std::ifstream sf((flex + "OptionsProfile.status-ES-180-ESH7.txt").c_str()); std::stringstream ss; again(); ss << std::ifstream((flex + "OptionsProfile.status-ES-180-ESH7.txt").c_str()).rdbuf(); CHECK(ss.str().find("WRITE,1.2.0,on,ok,SPX Prism ") != std::string::npos && ss.str().find(",Prism used,trades not used") != std::string::npos); }
        mock::current = &es; x->destroy(); delete static_cast<OptionsProfile*>(x); }
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
