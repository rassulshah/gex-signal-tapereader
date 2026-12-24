// t_two.cpp - lsOptionsProfile 3.3.0, THE BASELINE (Rassul 2026-12-23 19:54 CT "this will be our base line . it is simple and effective"): one column, two lines, no amounts, no second column.
// ES from MenthorQ's SPX rows only while Prism answers; NQ, gold and crude from the live trades of their own options; copper none. The clock is moved: 11 AM, 3:10 PM, 8 AM.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Wno-unknown-pragmas -Wno-delete-non-virtual-dtor -Imock -I.. t_two.cpp ; run from tests_optprofile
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

static void clockAt(int h, int m) { const long long u = (long long)std::time(nullptr) % 86400; long long off = (long long)h * 3600 + m * 60 - u; if (off > 43200) off -= 86400; if (off < -43200) off += 86400; g_off = off; char b[40]; const long long a = -off, c = std::llabs(a);
    std::snprintf(b, sizeof b, "FAK%s%lld:%02lld:%02lld", a < 0 ? "-" : "+", c / 3600, c / 60 % 60, c % 60); setenv("TZ", b, 1); tzset(); }

// the live file: strikes every step, open interest, before / since the high; put / call contracts sold and bought at chosen strikes
struct Tr { double k; bool put; int sold, bought; bool before; };
static std::string live(const char* mkt, const char* und, long long nk, long long tH, double lo, double hi, double step, double px, const std::vector<Tr>& T, bool allExp, const char* state = "live")
{
    std::vector<double> K; for (double k = lo; k <= hi + 1e-9; k += step) K.push_back(k); std::ostringstream o; const long long d = (nk + 25200) / 86400;
    o << "VERSION|t\nMKT|" << mkt << "\nSESS|" << rfl::dayText(d) << "\nSTATE|" << state << "\nSEEN|" << nk - 5 << "\nUND|" << und << "\nPX|" << px << "\nLEGS|0\nLK|"; int rows = 9;
    for (size_t i = 0; i < K.size(); ++i) o << (i ? "," : "") << K[i];
    for (const char* t : { "LOP", "LOC" }) { o << "\n" << t << "|" << nk - 300 << "|"; ++rows; for (size_t i = 0; i < K.size(); ++i) o << (i ? "," : "") << 200 + (std::fabs(K[i] - 7360) < 1e-6 && t[2] == 'P' ? 700 : std::fabs(K[i] - 7380) < 1e-6 && t[2] == 'C' ? 700 : 0); } o << "\n";
    for (int part = 0; part < 2; ++part) { const long long m = (part == 0 ? tH - 600 : tH + 60) / 60 * 60; std::string c;
        for (size_t i = 0; i < K.size(); ++i) { long long v[12] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; bool any = false; for (const Tr& t : T) if (std::fabs(t.k - K[i]) < 1e-6 && t.before == (part == 0)) { any = true; const int s = t.put ? 0 : 1; v[s] += t.sold + t.bought; v[2 + 2 * s] += t.sold * 4; v[3 + 2 * s] += t.bought * 4; v[6 + s] += t.sold + t.bought; v[8 + 2 * s] += t.sold; v[9 + 2 * s] += t.bought; }
            if (!any) continue; c += (c.empty() ? "" : ";") + std::to_string(i); for (long long q : v) c += ":" + std::to_string(q); }
        if (!c.empty()) { o << "LM|" << m << "|" << c << "\n"; ++rows; } }
    (void)allExp; o << "END|" << rows << "\n"; return o.str();
}

struct Cellp { double k; int pv, pn, cv, cn; };
static const mock::Draw* at(const mock::Host& h, const std::string& s) { for (const auto& d : h.draws) if (d.text == s) return &d; return nullptr; }
static unsigned colOf(const mock::Host& h, const std::string& s) { for (const auto& d : h.draws) if (d.text.find(s) != std::string::npos) return (unsigned)d.color & 0xFFFFFF; return 0; }
// what may stand in the column: the title, "since", the two lines, tags, badges, ratios, strikes. No amount ("44.0k", "4,594"), nothing of the second column, nothing right of the column
static bool clean(const mock::Host& h, const OPState& S)
{
    std::set<std::string> ks; for (const olp::Row& r : S.out.rows) ks.insert(olp::strikeText(r.k)); const int R = (int)h.paneLeft + 1 + olp::colW(S.out);
    for (const auto& d : h.draws) { if (d.type != "text") continue; const std::string& t = d.text; if (d.x > R) { std::printf("  right of the column: %s\n", t.c_str()); return false; }
        bool num = !t.empty(); for (char c : t) if (!std::isdigit((unsigned char)c) && c != ',' && c != '.' && c != 'k' && c != 'M') num = false; if (num && !ks.count(t)) { std::printf("  amount: %s\n", t.c_str()); return false; }
        for (const char* b : { "Dealers", "einforced", "since high", "since low", "PW", "PB", "CW", "CB" }) if (t.find(b) != std::string::npos) { std::printf("  old text: %s\n", t.c_str()); return false; } }
    std::string v; return !bb::bbGet(bb::key("LRA_OWC_", h.symbol, h.seconds, h.chart), v) || v.empty();
}
static int lines(const mock::Host& h) { int n = 0; for (const auto& d : h.draws) if (d.type == "text" && (d.text.find("uts ") != std::string::npos || d.text.find("alls ") != std::string::npos || d.text.find("ew puts") != std::string::npos || d.text.find("ew calls") != std::string::npos || d.text.find("writing") != std::string::npos || d.text.find("buying") != std::string::npos)) ++n; return n; }
int main(int argc, char** argv)
{
    const std::string root = "opftwo_tmp"; mkdir(root.c_str(), 0755); for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1); const std::string flex = root + "/InvestorRT/rtx/lsFlexLevels/"; int run = 0;
    auto clear = [&]() { for (const char* m : { "ES", "NQ", "GC", "CL", "HG" }) std::remove((flex + "LRA-OptLive-" + m + ".csv").c_str()); }; clear();
    for (const auto& hm : { std::make_pair(11, 0), std::make_pair(15, 10), std::make_pair(8, 0) }) { ++run; clockAt(hm.first, hm.second); const bool open = run == 1;
        int ny = 0; const long long nk = opfNowKey(ny); long long tH = 0; const std::string base = moved("fx/spx_es_1222.csv", "ES", true, tH);
        std::vector<double> ks; { size_t i = base.find("OVK|"); ovl::splitNums(base.substr(i + 4, base.find_first_of("\r\n", i) - i - 4), ks, 200); } auto idx = [&](double k) { for (size_t i = 0; i < ks.size(); ++i) if (std::fabs(ks[i] - k) < 1e-6) return (int)i; return -1; };
        // ---- ES: SPX with Prism
        auto file = [&](const std::vector<std::pair<long long, std::vector<Cellp> > >& G, const char* src = "SPX", const std::string& more = std::string()) { std::string z = std::string("PZSRC|") + src + "|1.0092|1|2026-12-22\r\nPZK|"; for (size_t i = 0; i < ks.size(); ++i) { char q[32]; std::snprintf(q, sizeof q, "%s%.2f", i ? "," : "", ks[i]); z += q; } z += "\r\n";
            for (const auto& g : G) { std::time_t tt = (std::time_t)g.first; struct tm c; gmtime_r(&tt, &c); char h[48]; std::snprintf(h, sizeof h, "|%lld|%04d-%02d-%02d|", g.first % 86400, c.tm_year + 1900, c.tm_mon + 1, c.tm_mday); const char* tg[4] = { "PZPV", "PZPN", "PZCV", "PZCN" };
                for (int j = 0; j < 4; ++j) { std::vector<int> v(ks.size(), 0); for (const Cellp& q : g.second) { const int i = idx(q.k); CHECK(i >= 0); if (i >= 0) v[(size_t)i] = j == 0 ? q.pv : j == 1 ? q.pn : j == 2 ? q.cv : q.cn; } z += tg[j]; z += h; for (size_t i = 0; i < v.size(); ++i) z += (i ? "," : "") + std::to_string(v[i]); z += "\r\n"; } }
            size_t e = base.rfind("\r\nOV"); e = base.find("\r\n", e + 2) + 2; put(flex + "LRA-Dealer-ES.csv", base.substr(0, e) + more + z + base.substr(e)); };
        put(flex + "LRA-Dealer-ES.csv", base); mock::Host es; chart(es, "ESH7", "ES", 7343.5, 7386.75, 7370.5, tH, nk); es.paneRight = 1200; cppExtension* x = CreateExtension(); mock::current = &es; x->setup(); x->init(); cyc(x, es); cyc(x, es);
        OPState* S = static_cast<OptionsProfile*>(x)->slot_.get(x, false); CHECK(S != nullptr); if (!S) return 1;
        auto again = [&](mock::Host& h, OPState* o) { o->liveMs = o->wMs = o->checkMs = o->statusMs = -100000; o->stamp = -2; if (owl::known(o->mkt)) { owFeed(o->mkt, 0).ms = -100000; owFeed(o->mkt, 0).mt = -1; owFeed(o->mkt, 0).ms = -100000; } cyc(x, h); };
        const double kp = S->out.ps >= 0 ? S->out.rows[(size_t)S->out.ps].k : 0; CHECK(kp > 0 && S->out.ok && lines(es) == 0 && clean(es, *S) && hasT(es, "Options") && hasT(es, "SPX since ") && hasT(es, "PS"));   // no Prism: nothing, not even "Puts building ?"
        put(flex + "LRA-OptLive-ES.csv", live("ES", "ESH7", nk, tH, 7330, 7420, 5, 7370.5, { { 7360, true, 900, 200, false } }, false)); again(es, S); CHECK(lines(es) == 0 && !S->wOn && !S->W);   // ES never reads the live trades
        const std::vector<Cellp> a = { { kp, 40000, -300, 8000, 0 }, { kp + 15, 5000, 0, 5000, 0 } }, b = { { kp, 49000, 1700, 12000, -600 }, { kp + 15, 8000, -900, 9000, 1500 } };
        file({ { tH - 60, a }, { nk - 120, b } }); again(es, S); std::printf("  ES %d:%02d %s [%s] [%s]\n", hm.first, hm.second, S->liveWhy.c_str(), S->live.l1.c_str(), S->live.l2.c_str());
        if (!open) { CHECK(lines(es) == 0 && clean(es, *S)); mock::current = &es; x->destroy(); delete static_cast<OptionsProfile*>(x); continue; }
        CHECK(lines(es) == 2 && hasT(es, "Put writing: ") && hasT(es, "1.6x ?") && colOf(es, "Put writing") == olp::C_PUT && clean(es, *S));
        CHECK(S->live.written && std::fabs(S->live.sold - 5500) < 1 && std::fabs(S->live.bought - 3500) < 1);
        if (argc > 1) { std::ofstream f(argv[1]); for (const auto& d : es.draws) f << d.type << "\t" << d.x << "\t" << d.y << "\t" << d.r << "\t" << d.b << "\t" << (unsigned long)d.color << "\t" << d.width << "\t" << d.fsize << "\t" << d.fstyle << "\t" << d.text << "\n"; }
        { std::vector<Cellp> q = b; q[0].pn = -2300; file({ { tH - 60, a }, { nk - 120, q } }); again(es, S); CHECK(at(es, "Puts building") && !hasT(es, "Put writing") && lines(es) == 2 && clean(es, *S)); }
        {   // (review) the ES file without its SPX chain (ES's own strikes back) but with Prism's SPX rows: no lines
            file({ { tH - 60, a }, { nk - 120, b } }); const std::string f0 = flex + "LRA-Dealer-ES.csv"; std::ifstream i(f0.c_str(), std::ios::binary); std::stringstream ss; ss << i.rdbuf(); std::string t2 = ss.str(); const size_t u = t2.find("OVSRC|"), e2 = t2.find("\r\n", u); t2.erase(u, e2 + 2 - u); put(f0, t2); again(es, S); CHECK(S->src.empty() && S->P.src == "SPX" && lines(es) == 0 && S->out.ok); }
        {   // (review) the wave turns on one candle: the up wave's lines are gone at once, before the read runs again
            file({ { tH - 60, a }, { nk - 120, b } }); again(es, S); CHECK(lines(es) == 2); const std::string pk = bb::key("LRA_PBX_", es.symbol, es.seconds, es.chart); std::string old; bb::bbGet(pk, old); const auto bars = es.bars; int hb = 0; for (int i = 0; i < 80; ++i) if (es.bars[(size_t)i].high > 7386) hb = i;
            es.bars[(size_t)hb].low = 7350; es.bars[(size_t)hb - 5].high = 7392; bb::bbSet(pk, std::to_string(opfNowMs()) + "|-1,7392,7350," + std::to_string(es.bars[(size_t)hb].time) + ",x"); S->liveMs = opfNowMs(); S->checkMs = opfNowMs(); cyc(x, es);
            std::printf("  turned on one candle: dir %d, the read's %d, lines %d\n", S->ctx.dir, S->live.dir, lines(es)); CHECK(S->ctx.dir == -1 && !hasT(es, "Put writing")); es.bars = bars; bb::bbSet(pk, old); }
        file({ { tH - 60, a }, { nk - 13 * 60, b } }); again(es, S); CHECK(lines(es) == 0);                                          // Prism 13 minutes old
        file({ { nk - 600, a }, { nk - 120, b } }); again(es, S); CHECK((nk - 600 - tH) / 60 > 25 ? lines(es) == 0 : lines(es) == 2);   // Prism started long after the high
        file({ { tH - 60, a }, { nk - 120, b } }); { const std::string f0 = flex + "LRA-Dealer-ES.csv"; std::ifstream i(f0.c_str(), std::ios::binary); std::stringstream ss; ss << i.rdbuf(); std::string t = ss.str(); t.replace(t.find("PZPN|") + 5, 3, "x|y"); put(f0, t); } again(es, S); CHECK(S->P.bad && lines(es) == 0 && S->out.ok);   // a broken Prism row
        // a down wave: the calls at the CR, the puts below; dealers short gamma in the file: no dealers line any more
        {   const std::string pk = bb::key("LRA_PBX_", es.symbol, es.seconds, es.chart); std::string old; bb::bbGet(pk, old); const auto bars = es.bars; int hb = 0; for (int i = 0; i < 80; ++i) if (es.bars[(size_t)i].high > 7386) hb = i;
            es.bars[(size_t)hb].high = 7372; es.bars[(size_t)hb].low = 7350; es.bars[(size_t)hb - 5].high = 7392; bb::bbSet(pk, std::to_string(opfNowMs()) + "|-1,7392,7350," + std::to_string(es.bars[(size_t)hb].time) + ",x"); again(es, S);
            const double kc = S->out.cr >= 0 ? S->out.rows[(size_t)S->out.cr].k : 0; CHECK(kc > 0); std::time_t tt = (std::time_t)(nk - 60); struct tm c; gmtime_r(&tt, &c); char h[80]; std::snprintf(h, sizeof h, "PZG|%lld|%04d-%02d-%02d|-0.4500\r\n", (nk - 60) % 86400, c.tm_year + 1900, c.tm_mon + 1, c.tm_mday);
            const std::vector<Cellp> d0 = { { kc, 100, 0, 40000, -300 }, { kc - 20, 5000, 0, 100, 0 } }, d1 = { { kc, 200, 0, 49000, 1700 }, { kc - 20, 9000, -1500, 200, 0 } }; file({ { tH - 60, d0 }, { nk - 120, d1 } }, "SPX", h); again(es, S);
            std::printf("  ES down: CR %.0f [%s] [%s] [%s]\n", kc, S->live.l1.c_str(), S->live.l2.c_str(), S->live.l3.c_str()); CHECK(S->live.l3 == "Dealers sell drops ?" && clean(es, *S) && lines(es) >= 1 && hasT(es, "alls") == (S->live.l1.find("alls") != std::string::npos || S->live.l2.find("alls") != std::string::npos));
            es.bars = bars; bb::bbSet(pk, old); }
        file({ { tH - 60, a }, { nk - 120, b } }); again(es, S); CHECK(lines(es) == 2);
        // ---- NQ, gold, crude: the live trades; copper: none
        for (const char* m : { "NQ", "GC", "CL", "HG" }) put(flex + "LRA-Dealer-" + m + ".csv", moved("fx/spx_es_1222.csv", m, false, tH));
        mock::Host nq, gc, cl, hg; chart(nq, "NQH7", "NQ", 7343.5, 7386.75, 7370.5, tH, nk); chart(gc, "GCG7", "GC", 7343.5, 7386.75, 7370.5, tH, nk); chart(cl, "CLG7", "CL", 7343.5, 7386.75, 7370.5, tH, nk); chart(hg, "HGH7", "HG", 7343.5, 7386.75, 7370.5, tH, nk);
        mock::current = &nq; cyc(x, nq); cyc(x, nq); OPState* N = static_cast<OptionsProfile*>(x)->slot_.get(x, false); CHECK(N && N != S && N->out.ps >= 0); const double kn = N->out.rows[(size_t)N->out.ps].px, kl = std::round(kn / 5) * 5;
        std::vector<Tr> W = { { kl, true, 900, 200, false }, { kl, true, 40, 40, true }, { 7380, false, 300, 700, false }, { kl + 5, true, 100, 260, false }, { 7375, false, 200, 180, false } };
        auto write = [&](const char* m, const char* und, const std::vector<Tr>& T, const char* st = "live") { put(flex + "LRA-OptLive-" + m + ".csv", live(m, und, nk, tH, 7330, 7420, 5, 7370.5, T, false, st)); };
        CHECK(!N->wOn && lines(nq) == 0 && clean(nq, *N) && hasT(nq, "since ") && hasT(nq, "PS"));   // no file yet: no lines, no MenthorQ guess
        write("NQ", "NQH7", W); again(nq, N); std::printf("  NQ PS %.2f live strike %.0f: %s [%s] [%s]\n", kn, N->wr.k, N->wWhy.c_str(), N->wr.l1s.empty() ? "" : N->wr.l1s[0].c_str(), N->wr.l2s.empty() ? "" : N->wr.l2s[0].c_str());
        CHECK(N->wOn && N->wr.written && N->wr.k == kl && std::fabs(N->wr.sold - 360) < 1e-6 && std::fabs(N->wr.bought - 80) < 1e-6 && N->wr.l1s[0] == "Put writing: Very Heavy 4.5x ?" && N->wr.l2s[0] == "Call buying: Moderate 1.8x ?" && lines(nq) == 2 && clean(nq, *N));
        CHECK(hasT(nq, "Put writing: ") && colOf(nq, "Put writing") == olp::C_PUT && colOf(nq, "Call buying") == olp::C_PUT);
        { std::vector<Tr> B = W; B[0].sold = 200; B[0].bought = 900; write("NQ", "NQH7", B); again(nq, N); CHECK(!N->wr.written && at(nq, "Puts building")); B[0].sold = 60; B[0].bought = 10; write("NQ", "NQH7", B); again(nq, N); CHECK(at(nq, "No new puts"));   // not over the open interest
          B = W; B[2].sold = 700; B[2].bought = 300; write("NQ", "NQH7", B); again(nq, N); CHECK(hasT(nq, "Call writing: ") && colOf(nq, "Call writing") == olp::C_CALL); B[2].sold = B[2].bought = 500; B[4].sold = B[4].bought = 200; write("NQ", "NQH7", B); again(nq, N); CHECK(at(nq, "Calls even 1.0x"));
          B[2].sold = B[2].bought = 3; B[4].sold = B[4].bought = 3; write("NQ", "NQH7", B); again(nq, N); CHECK(at(nq, "Few calls")); }
        write("NQ", "NQH7", W, "down"); again(nq, N); CHECK(!N->wOn && lines(nq) == 0 && hasT(nq, "PS")); write("NQ", "NQM7", W); again(nq, N); CHECK(lines(nq) == 0 && N->wWhy == "the live options are on NQM7"); write("NQ", "NQH7", W); again(nq, N); CHECK(lines(nq) == 2);
        { const std::string t = live("NQ", "NQH7", nk, tH, 7330, 7420, 5, 7370.5, W, false); put(flex + "LRA-OptLive-NQ.csv", t.substr(0, t.size() / 2)); again(nq, N); CHECK(N->wOn && lines(nq) == 2); write("NQ", "NQH7", W); }   // half written: the last good one
        write("GC", "GCG7", W); write("CL", "CLG7", W); mock::current = &gc; cyc(x, gc); cyc(x, gc); OPState* G = static_cast<OptionsProfile*>(x)->slot_.get(x, false); again(gc, G); CHECK(G->wOn && G->wr.written && hasT(gc, "Put writing: ") && colOf(gc, "Put writing") == olp::C_TXT && lines(gc) == 2 && clean(gc, *G));
        mock::current = &cl; cyc(x, cl); cyc(x, cl); OPState* C = static_cast<OptionsProfile*>(x)->slot_.get(x, false); again(cl, C); CHECK(C->wOn && hasT(cl, "Put writing: ") && colOf(cl, "Put writing") == olp::C_TXT && clean(cl, *C));
        put(flex + "LRA-OptLive-HG.csv", live("NQ", "HGH7", nk, tH, 7330, 7420, 5, 7370.5, W, false)); mock::current = &hg; cyc(x, hg); cyc(x, hg); OPState* H = static_cast<OptionsProfile*>(x)->slot_.get(x, false); again(hg, H); CHECK(!H->wOn && lines(hg) == 0 && H->wWhy == "too few option trades in this market" && hasT(hg, "PS") && clean(hg, *H));
        cyc(x, es); CHECK(lines(es) == 2); cyc(x, nq); CHECK(lines(nq) == 2);   // two charts on one DLL keep their own
        {   std::stringstream ss; ss << std::ifstream((flex + "OptionsProfile.status-NQ-180-NQH7.txt").c_str()).rdbuf(); CHECK(ss.str().find("WRITE,2.0.0,on,ok,Put writing: Very Heavy 4.5x ? | Call buying: Moderate 1.8x ?") != std::string::npos); }
        // the down wave of NQ: calls written at the CR = red, puts bought below = red
        {   const std::string pk = bb::key("LRA_PBX_", nq.symbol, nq.seconds, nq.chart); std::string old; bb::bbGet(pk, old); const auto bars = nq.bars; int hb = 0; for (int i = 0; i < 80; ++i) if (nq.bars[(size_t)i].high > 7386) hb = i;
            nq.bars[(size_t)hb].high = 7372; nq.bars[(size_t)hb].low = 7350; nq.bars[(size_t)hb - 5].high = 7392; bb::bbSet(pk, std::to_string(opfNowMs()) + "|-1,7392,7350," + std::to_string(nq.bars[(size_t)hb].time) + ",x"); again(nq, N); CHECK(N->out.cr >= 0); const double kc = std::round(N->out.rows[(size_t)N->out.cr].px / 5) * 5;
            write("NQ", "NQH7", { { kc, false, 900, 200, false }, { 7360, true, 300, 700, false } }); again(nq, N); std::printf("  NQ down: %.0f [%s] [%s]\n", kc, N->wr.l1s.empty() ? N->wWhy.c_str() : N->wr.l1s[0].c_str(), N->wr.l2s.empty() ? "" : N->wr.l2s[0].c_str());
            CHECK(N->wOn && N->wr.written && N->wr.l1s[0] == "Call writing: Very Heavy 4.5x ?" && N->wr.l2s[0] == "Put buying: Moderate 2.3x ?" && colOf(nq, "Call writing") == olp::C_CALL && colOf(nq, "Put buying") == olp::C_CALL);
            bb::bbSet(pk, std::to_string(opfNowMs()) + "|1,7343.5,7372," + std::to_string(nq.bars[79].time + 120) + ",x"); nq.bars[79].time += 120; nq.bars[79].high = 7372; again(nq, N); CHECK(!N->wOn && lines(nq) == 0);   // the extreme is the forming candle
            nq.bars = bars; bb::bbSet(pk, old); write("NQ", "NQH7", W); again(nq, N); CHECK(lines(nq) == 2); }
        // the logic alone: 1.1x keeps a side only when the last CLOSED candle had it; the badge's strike, never another; no badge = line 2 only; a gold badge from GLD between two strikes
        {   const rfl::Feed F = rfl::parse(live("NQ", "NQH7", nk, tH, 7330, 7420, 5, 7370.5, std::vector<Tr>(1, Tr{ 7360, true, 1130, 1000, false }), false)); CHECK(F.ok); rfl::Wave w; w.dir = 1; w.org = 7343.5; w.ext = 7386.75; w.tExt = tH / 60 * 60; owl::Mem m; m.tExt = w.tExt; m.dir = 1; m.k = 7360; m.side = 1;
            CHECK(owl::build(F, w, nk + 60, 7370.5, 60, 7360, owl::Mem()).side == 0 && owl::build(F, w, nk + 60, 7370.5, 60, 7360, m).side == 1); m.k = 7355; CHECK(owl::build(F, w, nk + 60, 7370.5, 60, 7360, m).side == 0);
            const owl::Read no = owl::build(F, w, nk + 60, 7370.5, 60, std::nan(""), owl::Mem()); CHECK(no.ok && no.l1s.empty() && no.l2s.size() == 1); CHECK(owl::build(F, w, nk + 60, 7370.5, 60, 7355, owl::Mem()).l1s[0] == "No new puts" && owl::build(F, w, nk + 60, 7370.5, 60, 7361.8, owl::Mem()).k == 7360 && !std::isfinite(owl::build(F, w, nk + 60, 7370.5, 60, 7300, owl::Mem()).k)); 
            {   rfl::Feed c = F; c.k.clear(); for (size_t i = 0; i < F.k.size(); ++i) c.k.push_back(80 + 0.25 * (double)i); CHECK(owl::strikeAt(c, 81.0, 81) == 81 && owl::strikeAt(c, 81.12, 81) == 81 && owl::strikeAt(c, 81.13, 81) == 81.25 && !std::isfinite(owl::strikeAt(c, 79.5, 81)) && !std::isfinite(owl::strikeAt(c, std::nan(""), 81)) && !std::isfinite(owl::strikeAt(rfl::Feed(), 81, 81))); }   // (review) crude, strikes a quarter apart
            rfl::Wave z; CHECK(!owl::build(F, z, nk, 7370, 60, 7360, owl::Mem()).ok && !owl::build(rfl::Feed(), w, nk, 7370, 60, 7360, owl::Mem()).ok); }
        auto rss = []() { long a1 = 0, b1 = 0; std::FILE* f = std::fopen("/proc/self/statm", "r"); if (f) { if (std::fscanf(f, "%ld %ld", &a1, &b1) != 2) b1 = 0; std::fclose(f); } return b1 * 4; }; long m0 = 0; const int NN = std::getenv("SOAK") ? 12000 : 200;
        for (int i = 0; i < NN; ++i) { if (i == NN / 4) m0 = rss(); again(nq, N); again(es, S); } if (std::getenv("SOAK")) std::printf("  memory %ld -> %ld kB\n", m0, rss());
        for (mock::Host* h : { &es, &nq, &gc, &cl, &hg }) { mock::current = h; x->destroy(); } delete static_cast<OptionsProfile*>(x); clear(); }
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
