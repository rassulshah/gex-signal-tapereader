// t_sig3210.cpp -- lsOptionsProfile 3.21.0 THE SIGNAL COLUMN (Rassul 2026-12-29 09:15, 09:49 CT): every market's newest Buy / Sell; one PS / CR band, not two. Harness of t_opf_mq.cpp: as it ships (OPF_RITHMIC 0) on the mock SDK: the ES dealer file with the SPX chain (2026-12-22 2:52 PM, times moved
// to now), the read at the top from those rows, a second chart (GC, the future's own chain) on the same DLL, a file that goes away.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-unknown-pragmas -Wno-delete-non-virtual-dtor -Imock -I.. t_opf_mq.cpp
// (3.26.0) the column is off as shipped: this test turns it on; -DOPF_SIGCOL=0 = the same chart as it ships (no column at all)
#ifndef OPF_SIGCOL
#define OPF_SIGCOL 1
#endif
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
static long long g_off = 0;   // the mock reads a candle's time as Greenwich: the candles carry the moved clock
static void clockAt(int h, int m) { const long long u = (long long)std::time(nullptr) % 86400; long long off = (long long)h * 3600 + m * 60 - u; if (off > 43200) off -= 86400; if (off < -43200) off += 86400; g_off = off; char b[40]; const long long a = -off, c = std::llabs(a);
    std::snprintf(b, sizeof b, "FAK%s%lld:%02lld:%02lld", a < 0 ? "-" : "+", c / 3600, c / 60 % 60, c % 60); setenv("TZ", b, 1); tzset(); }

static void chart(mock::Host& h, const char* sym, const char* root, double lo, double hi, double last, long long tHigh, long long nk)
{
    h.symbol = sym; h.root = root; h.chart = std::string(root) + "3"; h.seconds = 180; h.tick = 0.25f; h.priceBase = (float)(lo - 40); h.ppp = 7; h.paneBottom = 900;
    const unsigned long now = (unsigned long)((long long)std::time(nullptr) + g_off);
    for (int i = 0; i < 80; ++i) { mock::Bar b; b.time = now - 180UL * (unsigned long)(79 - i); b.open = (float)last; b.high = (float)last + 1.5f; b.low = (float)last - 1.5f; b.close = (float)last; h.bars.push_back(b); }
    int hiBar = 79 - (int)((nk - tHigh) / 180); hiBar = std::max(6, std::min(70, hiBar)); h.bars[(size_t)hiBar].high = (float)hi; h.bars[(size_t)hiBar - 5].low = (float)lo;
    mock::current = &h; bb::bbSet(bb::key("LRA_PBX_", h.symbol, h.seconds, h.chart), std::to_string(opfNowMs()) + "|1," + std::to_string(lo) + "," + std::to_string(hi) + "," + std::to_string(h.bars[(size_t)hiBar].time) + ",x");
}
static std::string sig(long long now, int d, const char* nm, long long t, long long left) { return std::to_string(now - 10) + "|" + std::to_string(d) + "|" + nm + "|100.5|" + std::to_string(t) + "|" + std::to_string(now + left); }
int main(int argc, char** argv)
{
    clockAt(11, 0); const std::string root = "opfsig_tmp"; mkdir(root.c_str(), 0755); for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1); const std::string flex = root + "/InvestorRT/rtx/lsFlexLevels/"; int ny = 0; const long long nk = opfNowKey(ny); long long tH = 0;
    put(flex + "LRA-Dealer-ES.csv", moved("fx/spx_es_1222.csv", "ES", true, tH)); mock::Host es, hg; chart(es, "ESH7", "ES", 7343.5, 7386.75, 7370.5, tH, nk); chart(hg, "HGH7", "HG", 7343.5, 7386.75, 7370.5, tH, nk);
    cppExtension* x = CreateExtension(); mock::current = &es; x->setup(); x->init(); cyc(x, es); cyc(x, es); OPState* S = static_cast<OptionsProfile*>(x)->slot_.get(x, false); if (!S) return 1;
    const auto rectOf = [&](const char* k, const mock::Host& h, bb::Rect& r) { std::string v; return bb::bbGet(bb::key(k, h.symbol, h.seconds, h.chart), v) && !v.empty() && bb::decBanner(v, -1, r); }; bb::Rect r, op;
    // 1. no Price Wave: no column
    CHECK(!hasT(es, "Signal") && !rectOf("LRA_OWC_", es, r)); const size_t glass0 = [&]() { size_t n = 0; for (const auto& d : es.draws) n += d.type == "box" && ((unsigned long)d.color & 0xFFFFFF) == olp::C_ZONE_PUT; return n; }();
    // 2. Price Wave is on the chart, nothing on: the column with its title only
    const std::string kb = bb::key("LRA_BSG_", es.symbol, es.seconds, es.chart); long long now = opfNowMs(); bb::bbSet(kb, std::to_string(now - 5) + "|0"); cyc(x, es);
    if (OPF_SIGCOL) CHECK(hasT(es, "Signal") && !hasT(es, "Buy") && !hasT(es, "Sell") && rectOf("LRA_OWC_", es, r) && r.r - r.l == owl::SIG_W && rectOf("LRA_OPC_", es, op) && r.l == op.r + 1);
    // 3. signals in four markets, one of them over
    now = opfNowMs(); bb::bbSet("LRA_BSA_CL", sig(now, 1, "PS", 5000, 600000)); bb::bbSet("LRA_BSA_ES", sig(now, -1, "Vpoc", 4000, 500000)); bb::bbSet("LRA_BSA_EU", sig(now, 1, "LPoc", 6000, 700000)); bb::bbSet("LRA_BSA_GC", sig(now, -1, "CR", 7000, -1)); cyc(x, es);
#if !OPF_SIGCOL
    {   bb::Rect q; const auto opt = [&]() { int x0 = -1; for (const auto& d : es.draws) if (d.type == "text" && d.text == "Options") x0 = d.x; return x0; }; const int a = opt(); CHECK(a != -1 && !hasT(es, "Signal") && !hasT(es, "CL Buy") && !hasT(es, "ES Sell") && !rectOf("LRA_OWC_", es, q));
        bb::bbSet(kb, std::string()); cyc(x, es); CHECK(opt() == a && !hasT(es, "Signal")); for (mock::Host* h : { &es }) { mock::current = h; x->destroy(); } delete static_cast<OptionsProfile*>(x); std::printf("t_sig3210 as shipped: %d checks, %d failed\n", checks, fails); return fails ? 1 : 0; }
#endif
    std::map<std::string, const mock::Draw*> at; for (const auto& d : es.draws) if (d.type == "text") at[d.text] = &d; CHECK(at.count("CL Buy") && at.count("ES Sell") && at.count("6E Buy") && !at.count("GC Sell") && S->sigs.size() == 3);
    if (at.count("CL Buy") && at.count("ES Sell") && at.count("6E Buy")) CHECK(at["6E Buy"]->y < at["CL Buy"]->y && at["CL Buy"]->y < at["ES Sell"]->y && ((unsigned long)at["CL Buy"]->color & 0xFFFFFF) == 0);
    int in = 0; for (const auto& d : es.draws) if (d.type == "box" && d.r - d.x == owl::SIG_W - 5 && d.b - d.y == owl::SIG_H) { ++in; CHECK(d.x >= r.l && d.r <= r.r && d.y > r.t + owl::HEAD_H && d.b < r.b); } CHECK(in == 3);
    if (argc > 1) { std::ofstream f(argv[1]); for (const auto& d : es.draws) f << d.type << "\t" << d.x << "\t" << d.y << "\t" << d.r << "\t" << d.b << "\t" << (unsigned long)d.color << "\t" << d.width << "\t" << d.fsize << "\t" << d.fstyle << "\t" << d.text << "\n"; }
    {   S->statusMs = -100000; cyc(x, es); std::ifstream f(flex + "OptionsProfile.status-ES-180-ESH7.txt"); std::stringstream b; b << f.rdbuf(); CHECK(b.str().find("SIGNAL_COLUMN,ok,6E Buy LPoc / CL Buy PS / ES Sell Vpoc") != std::string::npos); }
    {   // (3.21.1) a badge over its time asks for one repaint without a draw; a narrow chart leaves nothing on the board
        const int i0 = es.invalidates; now = opfNowMs(); for (owl::Sig& g : S->sigs) if (g.mkt == "CL") g.end = now - 1; mock::current = &es; x->calc(0); x->calc(0); CHECK(es.invalidates == i0 + 1);
        const int pr = es.paneRight; es.paneRight = 300; cyc(x, es); bb::Rect w; CHECK(!rectOf("LRA_OWC_", es, w) && !rectOf("LRA_OPC_", es, w)); es.paneRight = pr; cyc(x, es); CHECK(rectOf("LRA_OWC_", es, w) && rectOf("LRA_OPC_", es, w)); }
    // 4. a chart without MenthorQ data (copper) has it too; 5. under the strip
    mock::current = &hg; bb::bbSet(bb::key("LRA_BSG_", hg.symbol, hg.seconds, hg.chart), std::to_string(opfNowMs() - 5) + "|0"); cyc(x, hg); cyc(x, hg); CHECK(hasT(hg, "Signal") && hasT(hg, "CL Buy") && hasT(hg, "ES Sell"));
    {   bb::Rect q; q.l = r.l; q.t = 0; q.r = r.l + 400; q.b = 130; bb::bbSet(bb::key("LRA_RSB_", es.symbol, es.seconds, es.chart), bb::encBanner(opfNowMs(), q)); cyc(x, es); bb::Rect w; CHECK(rectOf("LRA_OWC_", es, w) && w.t >= 131); for (const auto& d : es.draws) if (d.text == "6E Buy") CHECK(d.y > 131 + owl::HEAD_H); bb::bbSet(bb::key("LRA_RSB_", es.symbol, es.seconds, es.chart), std::string()); }
    // 6. the Limit Profile's band is on the chart: no zone of our own; the badge stays
    bb::bbSet(bb::key("LRA_PCB_", es.symbol, es.seconds, es.chart), std::to_string(opfNowMs()) + "|0|7368|4"); cyc(x, es); size_t glass1 = 0; for (const auto& d : es.draws) glass1 += d.type == "box" && ((unsigned long)d.color & 0xFFFFFF) == olp::C_ZONE_PUT; std::printf("  zone boxes: %zu alone, %zu with the panel's band\n", glass0, glass1); CHECK(glass0 >= 1 && glass1 == 0 && hasT(es, "PS"));
    // 7. rubbish, and Price Wave removed
    for (const char* q : { "", "x", "5", "1|1|PS", "1|1|PS|abc|5|9", "1|2|PS|1|5|99999999999", "1|1||1|5|99999999999" }) { bb::bbSet("LRA_BSA_CL", q); cyc(x, es); CHECK(!hasT(es, "CL Buy")); } bb::bbSet(kb, std::string()); cyc(x, es); CHECK(!hasT(es, "Signal") && !rectOf("LRA_OWC_", es, r));
    for (mock::Host* h : { &es, &hg }) { mock::current = h; x->destroy(); } delete static_cast<OptionsProfile*>(x); std::printf(fails ? "FAILED: %d checks, %d failed\n" : "ALL PASS: %d checks, %d failed\n", checks, fails); return fails ? 1 : 0;
}
