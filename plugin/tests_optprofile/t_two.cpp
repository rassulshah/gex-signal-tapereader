// t_two.cpp - lsOptionsProfile 3.4.0, THE BASELINE + the last 30 minutes (Rassul 21:02 "go with 30 min"); 3.3.0: (Rassul 2026-12-23 19:54 CT "this will be our base line . it is simple and effective"): one column, two lines, no amounts, no second column.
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

// the live file: strikes every step, open interest 200 (900 at big), trades at chosen minutes: mins = how long before now
struct Tr { double k; bool put; int sold, bought, mins; };
static std::string live(const char* mkt, const char* und, long long nk, double lo, double hi, double step, double px, const std::vector<Tr>& T, const char* state = "live", double big = 0)
{
    std::vector<double> K; for (double k = lo; k <= hi + 1e-9; k += step) K.push_back(k); std::ostringstream o; const long long d = (nk + 25200) / 86400;
    o << "VERSION|t\nMKT|" << mkt << "\nSESS|" << rfl::dayText(d) << "\nSTATE|" << state << "\nSEEN|" << nk - 5 << "\nUND|" << und << "\nPX|" << px << "\nLEGS|0\nLK|"; int rows = 9;
    for (size_t i = 0; i < K.size(); ++i) o << (i ? "," : "") << K[i];
    for (const char* t : { "LOP", "LOC" }) { o << "\n" << t << "|" << nk - 300 << "|"; ++rows; for (size_t i = 0; i < K.size(); ++i) o << (i ? "," : "") << (std::fabs(K[i] - big) < 1e-6 ? 900 : 200); } o << "\n";
    std::set<int> M; for (const Tr& t : T) M.insert(-t.mins);
    for (int mm : M) { const long long m = nk / 60 * 60 + mm * 60; std::string c;
        for (size_t i = 0; i < K.size(); ++i) { long long v[12] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; bool any = false; for (const Tr& t : T) if (std::fabs(t.k - K[i]) < 1e-6 && -t.mins == mm) { any = true; const int s = t.put ? 0 : 1; v[s] += t.sold + t.bought; v[2 + 2 * s] += t.sold * 4; v[3 + 2 * s] += t.bought * 4; v[6 + s] += t.sold + t.bought; v[8 + 2 * s] += t.sold; v[9 + 2 * s] += t.bought; }
            if (!any) continue; c += (c.empty() ? "" : ";") + std::to_string(i); for (long long q : v) c += ":" + std::to_string(q); }
        o << "LM|" << m << "|" << c << "\n"; ++rows; }
    o << "END|" << rows << "\n"; return o.str();
}
struct Cellp { double k; int pv, pn, cv, cn; };
static const mock::Draw* at(const mock::Host& h, const std::string& s) { for (const auto& d : h.draws) if (d.text == s) return &d; return nullptr; }
static unsigned colOf(const mock::Host& h, const std::string& s) { for (const auto& d : h.draws) if (d.text.find(s) != std::string::npos) return (unsigned)d.color & 0xFFFFFF; return 0; }
static bool isCode(const std::string& t) { return t.size() > 5 && (t.compare(0, 3, "PW ") == 0 || t.compare(0, 3, "CW ") == 0) && (t.back() == 'x' || t.find("10x+") != std::string::npos); }   // writing only
// what may stand in the two columns: no amount, nothing of the old ones, nothing right of them, no two texts of the column on each other
static bool clean(const mock::Host& h, const OPState& S)
{
    std::set<std::string> ks; for (const olp::Row& r : S.out.rows) ks.insert(olp::strikeText(r.k)); const int R1 = (int)h.paneLeft + 1 + olp::colW(S.out), R2 = R1 + 1 + owl::W; std::string v; const bool col = bb::bbGet(bb::key("LRA_OWC_", h.symbol, h.seconds, h.chart), v) && !v.empty(); std::vector<int> ys;
    if (col != (S.wDraw == "ok")) { std::printf("  the column's box and the column disagree\n"); return false; }
    for (const auto& d : h.draws) { if (d.type != "text") continue; const std::string& t = d.text; if (d.x > (col ? R2 : R1)) { std::printf("  right of the columns: %s\n", t.c_str()); return false; }
        if (d.x > R1 && t != "Last 30 min") { if (!isCode(t)) { std::printf("  in the column: %s\n", t.c_str()); return false; } for (int y : ys) if (std::abs(y - d.y) < 14) { std::printf("  two texts on each other\n"); return false; } ys.push_back(d.y); }
        bool num = !t.empty(); for (char c : t) if (!std::isdigit((unsigned char)c) && c != ',' && c != '.' && c != 'k' && c != 'M') num = false; if (num && !ks.count(t)) { std::printf("  amount: %s\n", t.c_str()); return false; }
        for (const char* b : { "Dealers", "einforced", "since high", "since low" }) if (t.find(b) != std::string::npos) { std::printf("  old text: %s\n", t.c_str()); return false; } }
    return true;
}
static int lines(const mock::Host& h) { int n = 0; for (const auto& d : h.draws) if (d.type == "text" && (d.text.find("uts ") != std::string::npos || d.text.find("alls ") != std::string::npos || d.text.find("ew puts") != std::string::npos || d.text.find("ew calls") != std::string::npos || d.text.find("writing") != std::string::npos || d.text.find("buying") != std::string::npos)) ++n; return n; }
static bool column(const mock::Host& h) { return at(h, "Last 30 min") != nullptr; }
int main(int argc, char** argv)
{
    const std::string root = "opftwo_tmp"; mkdir(root.c_str(), 0755); for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1); const std::string flex = root + "/InvestorRT/rtx/lsFlexLevels/"; int run = 0; const bool esLive = owl::known("ES");
    auto clear = [&]() { for (const char* m : { "ES", "NQ", "GC", "CL", "HG" }) std::remove((flex + "LRA-OptLive-" + m + ".csv").c_str()); }; clear();
    for (const auto& hm : { std::make_pair(11, 0), std::make_pair(15, 10), std::make_pair(8, 0) }) { ++run; clockAt(hm.first, hm.second); const bool open = run == 1;
        int ny = 0; const long long nk = opfNowKey(ny); long long tH = 0; const std::string base = moved("fx/spx_es_1222.csv", "ES", true, tH);
        std::vector<double> ks; { size_t i = base.find("OVK|"); ovl::splitNums(base.substr(i + 4, base.find_first_of("\r\n", i) - i - 4), ks, 200); } auto idx = [&](double k) { for (size_t i = 0; i < ks.size(); ++i) if (std::fabs(ks[i] - k) < 1e-6) return (int)i; return -1; };
        auto again = [&](cppExtension* x, mock::Host& h, OPState* o) { o->liveMs = o->wMs = o->checkMs = o->statusMs = -100000; o->stamp = -2; if (owl::known(o->mkt)) { owFeed(o->mkt, 0).ms = -100000; owFeed(o->mkt, 0).mt = -1; owFeed(o->mkt, 0).ms = -100000; } cyc(x, h); };
        // ---- ES on the SPX chain
        auto file = [&](const std::vector<std::pair<long long, std::vector<Cellp> > >& G, const char* src = "SPX", const std::string& more = std::string()) { std::string z = std::string("PZSRC|") + src + "|1.0092|1|2026-12-22\r\nPZK|"; for (size_t i = 0; i < ks.size(); ++i) { char q[32]; std::snprintf(q, sizeof q, "%s%.2f", i ? "," : "", ks[i]); z += q; } z += "\r\n";
            for (const auto& g : G) { std::time_t tt = (std::time_t)g.first; struct tm c; gmtime_r(&tt, &c); char h[48]; std::snprintf(h, sizeof h, "|%lld|%04d-%02d-%02d|", g.first % 86400, c.tm_year + 1900, c.tm_mon + 1, c.tm_mday); const char* tg[4] = { "PZPV", "PZPN", "PZCV", "PZCN" };
                for (int j = 0; j < 4; ++j) { std::vector<int> v(ks.size(), 0); for (const Cellp& q : g.second) { const int i = idx(q.k); CHECK(i >= 0); if (i >= 0) v[(size_t)i] = j == 0 ? q.pv : j == 1 ? q.pn : j == 2 ? q.cv : q.cn; } z += tg[j]; z += h; for (size_t i = 0; i < v.size(); ++i) z += (i ? "," : "") + std::to_string(v[i]); z += "\r\n"; } }
            size_t e = base.rfind("\r\nOV"); e = base.find("\r\n", e + 2) + 2; put(flex + "LRA-Dealer-ES.csv", base.substr(0, e) + more + z + base.substr(e)); };
        put(flex + "LRA-Dealer-ES.csv", base); mock::Host es; chart(es, "ESH7", "ES", 7343.5, 7386.75, 7370.5, tH, nk); es.paneRight = 1200; cppExtension* x = CreateExtension(); mock::current = &es; x->setup(); x->init(); cyc(x, es); cyc(x, es);
        OPState* S = static_cast<OptionsProfile*>(x)->slot_.get(x, false); CHECK(S != nullptr); if (!S) return 1;
        const double kp = S->out.ps >= 0 ? S->out.rows[(size_t)S->out.ps].k : 0; CHECK(kp > 0 && S->out.ok && lines(es) == 0 && !column(es) && clean(es, *S) && hasT(es, "SPX since ") && hasT(es, "PS"));   // nothing to count yet: no lines, no column
        // Prism alone: 9,000 puts at the PS in 30 minutes, the market makers 2,000 longer = 5,500 sold, 3,500 bought; 4,500 calls at +15, 1,200 more to them = 2,850 sold, 1,650 bought
        const std::vector<Cellp> a = { { kp, 40000, -300, 8000, 0 }, { kp + 15, 5000, 0, 25000, 0 }, { kp - 10, 100, 0, 0, 0 } }, b = { { kp, 49000, 1700, 12000, -600 }, { kp + 15, 8000, -900, 29500, 1200 }, { kp - 10, 700, 100, 0, 0 } };
        {   file({ { tH, a }, { nk - 1860, a }, { nk - 900, a }, { nk - 60, b } }); put(flex + "LRA-Dealer-ES.csv", [&]() { std::ifstream i((flex + "LRA-Dealer-ES.csv").c_str(), std::ios::binary); std::stringstream ss; ss << i.rdbuf(); return ss.str(); }()); again(x, es, S);
            olp::Out O = S->out; const owl::Read R = owl::fromPrism(S->P, O, nk); std::printf("  Prism %d:%02d %s %s\n", hm.first, hm.second, R.why.c_str(), R.ok ? owl::statusText(R, O, S->px, owl::linesOf(R, O, S->px, S->adr, true)).c_str() : "-"); CHECK(R.ok == open);
            if (open) { const owl::Flow& f = R.s[(size_t)O.ps].p; CHECK(std::fabs(f.sold - 5500) < 1 && std::fabs(f.bought - 3500) < 1 && f.side && !f.few && R.t1 - R.t0 >= 1700 && R.t1 - R.t0 <= 1900); const owl::Lines T = owl::linesOf(R, O, S->px, S->adr, true); CHECK(T.l1.size() == 3 && T.l1[0] == "Put writing: Moderate 1.6x ?" && T.t1 == 1 && T.l2[0].find("Call writing: ") == 0 && T.t2 == -1);
                olp::Out q = O; q.src = ""; CHECK(!owl::fromPrism(S->P, q, nk).ok); oll::Feed c = S->P; c.src = "NDX"; CHECK(!owl::fromPrism(c, O, nk).ok); c = S->P; c.g.erase(c.g.begin(), c.g.begin() + 3); CHECK(!owl::fromPrism(c, O, nk).ok); c = S->P; c.g.erase(c.g.begin() + 1, c.g.begin() + 3); CHECK(!owl::fromPrism(c, O, nk).ok && owl::fromPrism(c, O, nk).why == "a gap in Prism");
                c = S->P; c.g.erase(c.g.begin(), c.g.begin() + 2); CHECK(owl::fromPrism(c, O, nk).ok); CHECK(!owl::fromPrism(S->P, O, nk + 800).ok); }   // 15 minutes since the open: what there is; 13 minutes old: nothing
            if (!esLive && open) { std::vector<Cellp> b2 = b; b2[0].pn = -2300; file({ { tH, a }, { nk - 1860, a }, { nk - 900, a }, { nk - 60, b2 } }); again(x, es, S); CHECK(!hasT(es, "PB") && !hasT(es, "PW") && column(es) && at(es, "Puts building") && clean(es, *S)); file({ { tH, a }, { nk - 1860, a }, { nk - 900, a }, { nk - 60, b } }); again(x, es, S); }
            if (!esLive) CHECK(open ? S->wOn && column(es) && lines(es) == 2 && at(es, "PW 1.6x") && hasT(es, "SPX, last 30 min") && clean(es, *S) : !column(es) && lines(es) == 0 && clean(es, *S)); else CHECK(!S->wOn && !column(es)); }
        if (!esLive && open) {   // the wave turned, the file broke, the SPX chain gone: nothing old stays
            { const std::string f0 = flex + "LRA-Dealer-ES.csv"; std::ifstream i(f0.c_str(), std::ios::binary); std::stringstream ss; ss << i.rdbuf(); std::string t2 = ss.str(), t3 = t2; const size_t u = t2.find("OVSRC|"), e2 = t2.find("\r\n", u); t2.erase(u, e2 + 2 - u); put(f0, t2); again(x, es, S); CHECK(S->src.empty() && !column(es) && lines(es) == 0 && S->out.ok); t3.replace(t3.find("PZPN|") + 5, 3, "x|y"); put(f0, t3); again(x, es, S); CHECK(S->P.bad && !column(es) && lines(es) == 0 && S->out.ok); } }
        // ---- the live trades: NQ, gold, crude (ES too when it counts them); copper none
        for (const char* m : { "NQ", "GC", "CL", "HG" }) put(flex + "LRA-Dealer-" + m + ".csv", moved("fx/spx_es_1222.csv", m, false, tH));
        mock::Host nq, gc, cl, hg; chart(nq, "NQH7", "NQ", 7343.5, 7386.75, 7370.5, tH, nk); chart(gc, "GCG7", "GC", 7343.5, 7386.75, 7370.5, tH, nk); chart(cl, "CLG7", "CL", 7343.5, 7386.75, 7370.5, tH, nk); chart(hg, "HGH7", "HG", 7343.5, 7386.75, 7370.5, tH, nk); for (mock::Host* h : { &nq, &gc, &cl, &hg }) h->paneRight = 1200;
        auto state = [&](mock::Host& h) { mock::current = &h; cyc(x, h); cyc(x, h); return static_cast<OptionsProfile*>(x)->slot_.get(x, false); };
        OPState* N = state(nq); CHECK(N && N != S && N->out.ps >= 0); const double kn = N->out.rows[(size_t)N->out.ps].px, kl = std::round(kn / 5) * 5;
        // in the window: puts written at the PS, calls bought at 7380; 50 minutes ago: the other way round (must not count); old contracts at 7350 (900 open)
        const std::vector<Tr> W = { { kl, true, 900, 200, 10 }, { kl, true, 40, 400, 50 }, { 7380, false, 300, 700, 5 }, { 7380, false, 900, 0, 45 }, { 7375, false, 230, 200, 12 }, { 7350, true, 300, 100, 8 }, { 7385, false, 260, 250, 7 } };
        auto write = [&](const char* m, const char* und, const std::vector<Tr>& T, const char* st = "live") { put(flex + "LRA-OptLive-" + m + ".csv", live(m, und, nk, 7330, 7420, 5, 7370.5, T, st, 7350)); };
        CHECK(!N->wOn && lines(nq) == 0 && !column(nq) && clean(nq, *N) && hasT(nq, "since ") && hasT(nq, "PS"));   // no file yet
        write("NQ", "NQH7", W); again(x, nq, N); std::printf("  NQ %d:%02d PS %.2f: %s %s\n", hm.first, hm.second, kn, N->wWhy.c_str(), N->wOn ? owl::statusText(N->wr, N->out, N->px, N->wl).c_str() : "-");
        if (hm.first == 15) { CHECK(!N->wOn && !column(nq) && lines(nq) == 0 && N->wWhy == "Today's options expired at 3:00 PM"); }
        else {
            CHECK(N->wOn && column(nq) && lines(nq) == 2 && clean(nq, *N) && hasT(nq, "NQ, last 30 min") && hasT(nq, "Put writing: ") && colOf(nq, "Put writing") == olp::C_PUT && hasT(nq, "Call buying: ") && colOf(nq, "Call buying") == olp::C_PUT);
            const mock::Draw* pw = at(nq, "PW 4.5x"); CHECK(pw && (pw->color & 0xFFFFFF) == olp::C_PUT && !hasT(nq, "CB") && !hasT(nq, "CW"));   // 7380: calls bought = nothing in the column
            if (argc > 1) { std::ofstream f(argv[1]); for (const auto& d : nq.draws) f << d.type << "\t" << d.x << "\t" << d.y << "\t" << d.r << "\t" << d.b << "\t" << (unsigned long)d.color << "\t" << d.width << "\t" << d.fsize << "\t" << d.fstyle << "\t" << d.text << "\n"; }
            {   // the marks: 7350 sold 2.9x but old contracts = a dim bar, no text; 7375 1.1x = dim; 7385 even = nothing
                auto mk = [&](double k) { for (size_t i = 0; i < N->out.rows.size(); ++i) if (std::fabs(N->out.rows[i].px - k) <= 2.6) { const owl::Mark m = owl::markOf(N->wr, N->out, i, N->px); if (m.lead) return m; } return owl::Mark(); }; CHECK(mk(7350).lead == 1 && !mk(7350).strong && mk(7375).lead == 1 && !mk(7375).strong && mk(7385).lead == 0 && mk(kl).strong && mk(kl).put && mk(7380).lead == 0);
                int dim = 0, bright = 0; for (const auto& d : nq.draws) if (d.type == "box" && d.x == N->wL + owl::BAR_L) { const unsigned c = (unsigned)d.color & 0xFFFFFF; dim += c == olp::C_PUT_OI || c == olp::C_CALL_OI; bright += c == olp::C_PUT || c == olp::C_CALL; CHECK(d.r <= N->wL + owl::BAR_L + owl::BAR_MAX && d.b - d.y == 2 * owl::HALF); } CHECK(dim == 2 && bright == 1); }
            CHECK(owl::W == 88);   // 25% narrower: no bar under its text, a full one either (the widest text, "CW 10x+", is 54 px)
            for (const auto& d : nq.draws) if (d.type == "box" && d.x == N->wL + owl::BAR_L) CHECK(d.r <= N->wL + owl::W - 3 - 54 - 1);
            {   // every bar sits on a row of the Options column
                std::set<int> ly; for (const auto& d : nq.draws) if (d.type == "text" && d.x < N->wL && d.x > N->wL - 10 && d.text.size() == 4 && d.text[0] == '7') ly.insert(d.y); CHECK(at(nq, "PW 4.5x") && ly.count(at(nq, "PW 4.5x")->y)); }
            // the RS box above: the column starts under it; a narrow chart: no column, the lines stay
            { bb::Rect rs; rs.l = N->wL; rs.t = 0; rs.r = N->wL + 490; rs.b = 68; bb::bbSet(bb::key("LRA_RSB_", "NQH7", 180, "NQ3"), bb::encBanner(opfNowMs(), rs)); again(x, nq, N); CHECK(N->wT == 69 && column(nq)); for (const auto& d : nq.draws) if (d.type == "box" && d.x >= N->wL && d.r <= N->wL + owl::W + 1 && d.y < 69) CHECK(false); bb::bbSet(bb::key("LRA_RSB_", "NQH7", 180, "NQ3"), std::string()); }
            nq.paneRight = 560; again(x, nq, N); CHECK(N->wDraw == "pane too narrow" && !column(nq) && lines(nq) == 2 && clean(nq, *N)); nq.paneRight = 1200; again(x, nq, N); CHECK(column(nq));
            { std::vector<Tr> B = W; B[0].sold = 200; B[0].bought = 900; write("NQ", "NQH7", B); again(x, nq, N); CHECK(at(nq, "Puts building") && !hasT(nq, "PB") && !hasT(nq, "PW")); B[0].sold = 3; B[0].bought = 1; write("NQ", "NQH7", B); again(x, nq, N); CHECK(at(nq, "No new puts") && !hasT(nq, "PW"));
              B = W; B[2].sold = 700; B[2].bought = 300; write("NQ", "NQH7", B); again(x, nq, N); CHECK(hasT(nq, "Call writing: ") && colOf(nq, "Call writing") == olp::C_CALL && at(nq, "CW 2.3x") && colOf(nq, "CW 2.3x") == olp::C_CALL); B[2].sold = B[2].bought = 500; B[4].bought = 230; write("NQ", "NQH7", B); again(x, nq, N); CHECK(at(nq, "Calls even 1.0x"));
              B = { { kl, true, 900, 0, 10 }, { 7380, false, 2, 3, 5 } }; write("NQ", "NQH7", B); again(x, nq, N); CHECK(at(nq, "Few calls") && at(nq, "PW 10x+")); }
            write("NQ", "NQH7", W, "down"); again(x, nq, N); CHECK(!N->wOn && lines(nq) == 0 && !column(nq) && hasT(nq, "PS") && hasT(nq, "since ") && clean(nq, *N)); write("NQ", "NQM7", W); again(x, nq, N); CHECK(!column(nq) && N->wWhy == "the live options are on NQM7"); write("NQ", "NQH7", W); again(x, nq, N); CHECK(column(nq));
            { const std::string t = live("NQ", "NQH7", nk, 7330, 7420, 5, 7370.5, W); put(flex + "LRA-OptLive-NQ.csv", t.substr(0, t.size() / 2)); again(x, nq, N); CHECK(N->wOn && column(nq)); write("NQ", "NQH7", W); }   // half written: the last good one
            // no wave at all: every strike and the column, no badge, no lines
            {   const std::string pk = bb::key("LRA_PBX_", nq.symbol, nq.seconds, nq.chart); std::string old; bb::bbGet(pk, old); bb::bbSet(pk, std::string()); again(x, nq, N); std::printf("  no wave: dir %d out %d rows %zu column %d lines %d %s\n", N->ctx.dir, N->out.ok, N->out.rows.size(), column(nq), lines(nq), N->wWhy.c_str());
                CHECK(N->ctx.dir == 0 && N->out.ok && column(nq) && lines(nq) == 0 && at(nq, "PW 4.5x") && !at(nq, "PS") && !at(nq, "CR") && at(nq, "7363") && clean(nq, *N) && N->zoneDrawn == 0); bb::bbSet(pk, old); again(x, nq, N); CHECK(at(nq, "PS") && lines(nq) == 2); }
            // a down wave: the calls at the CR, the puts below
            {   const std::string pk = bb::key("LRA_PBX_", nq.symbol, nq.seconds, nq.chart); std::string old; bb::bbGet(pk, old); const auto bars = nq.bars; int hb = 0; for (int i = 0; i < 80; ++i) if (nq.bars[(size_t)i].high > 7386) hb = i;
                nq.bars[(size_t)hb].high = 7372; nq.bars[(size_t)hb].low = 7350; nq.bars[(size_t)hb - 5].high = 7392; bb::bbSet(pk, std::to_string(opfNowMs()) + "|-1,7392,7350," + std::to_string(nq.bars[(size_t)hb].time) + ",x"); again(x, nq, N); CHECK(N->out.cr >= 0 && !at(nq, "Put writing: Very Heavy 4.5x ?")); const double kc = std::round(N->out.rows[(size_t)N->out.cr].px / 5) * 5;
                write("NQ", "NQH7", { { kc, false, 900, 200, 10 }, { 7360, true, 300, 700, 5 } }); again(x, nq, N); CHECK(N->wOn && hasT(nq, "Call writing: ") && colOf(nq, "Call writing") == olp::C_CALL && hasT(nq, "Put buying: ") && colOf(nq, "Put buying") == olp::C_CALL && at(nq, "CW 4.5x") && colOf(nq, "CW 4.5x") == olp::C_CALL && !hasT(nq, "PB")); nq.bars = bars; bb::bbSet(pk, old); write("NQ", "NQH7", W); again(x, nq, N); }
            {   std::stringstream ss; ss << std::ifstream((flex + "OptionsProfile.status-NQ-180-NQH7.txt").c_str()).rdbuf(); CHECK(ss.str().find("WRITE,3.0.0,on,ok,Put writing: Very Heavy 4.5x ? | Call buying: ") != std::string::npos && ss.str().find("PW 4.5x") != std::string::npos && ss.str().find(",column ok ") != std::string::npos); }
        }
        write("GC", "GCG7", W); write("CL", "CLG7", W); OPState* G = state(gc); again(x, gc, G); CHECK(G->wOn && column(gc) && hasT(gc, "Put writing: ") && colOf(gc, "Put writing") == olp::C_TXT && lines(gc) == 2 && clean(gc, *G) && hasT(gc, "GC, last 30 min"));
        { std::vector<Tr> B = W; B[0].sold = 200; B[0].bought = 900; write("GC", "GCG7", B); again(x, gc, G); CHECK(!hasT(gc, "PB") && !hasT(gc, "PW") && at(gc, "Puts building")); write("GC", "GCG7", W); again(x, gc, G); CHECK(at(gc, "PW 4.5x") && colOf(gc, "PW 4.5x") == olp::C_PUT); }   // bought: not in the column
        OPState* C = state(cl); again(x, cl, C); CHECK(C->wOn && column(cl) && colOf(cl, "Put writing") == olp::C_TXT && clean(cl, *C));
        put(flex + "LRA-OptLive-HG.csv", live("NQ", "HGH7", nk, 7330, 7420, 5, 7370.5, W)); OPState* H = state(hg); again(x, hg, H); CHECK(!H->wOn && lines(hg) == 0 && !column(hg) && H->wWhy == "too few option trades in this market" && hasT(hg, "PS") && clean(hg, *H));
        write("ES", "ESH7", W); mock::current = &es; put(flex + "LRA-Dealer-ES.csv", base); again(x, es, S);
        if (esLive) { std::printf("  ES live: %s %s\n", S->wWhy.c_str(), S->wOn ? owl::statusText(S->wr, S->out, S->px, S->wl).c_str() : "-"); CHECK(hm.first == 15 ? !S->wOn && !column(es) : S->wOn && column(es) && lines(es) == 2 && at(es, "PW 4.5x") && hasT(es, "ES, last 30 min") && colOf(es, "Put writing") == olp::C_PUT && S->src == "SPX" && clean(es, *S)); }
        else CHECK(!S->wOn && !S->W && !column(es) && lines(es) == 0);   // Prism only: never the live trades
        cyc(x, nq); CHECK(column(nq) == (hm.first != 15));   // two charts on one DLL keep their own
        // the logic alone: one live strike a row (gold's 5s among GLD's strikes), crude's quarters on a shifted month, the two sides of a strike
        {   const rfl::Feed F = rfl::parse(live("GC", "GCG7", nk, 3600, 3660, 5, 3632, { { 3630, true, 500, 100, 5 }, { 3635, false, 100, 500, 5 } })); CHECK(F.ok); olp::Out O; O.ok = true; O.src = ""; O.dir = 0; for (double k : { 3617.1, 3625.0, 3628.2, 3630.0, 3633.4, 3635.0, 3638.0, 3640.0 }) { olp::Row r; r.k = r.px = k; O.rows.push_back(r); }
            const owl::Read r = owl::fromTrades(F, O, nk / 60 * 60 + 60, 3632); CHECK(r.ok && r.s[3].p.sold == 500 && r.s[2].p.n == 0 && r.s[4].p.n == 0 && r.s[5].c.bought == 500 && r.s[6].c.n == 0); CHECK(owl::markOf(r, O, 3, 3632).text == "PW 5.0x" && owl::markOf(r, O, 5, 3632).lead == 0 && owl::markOf(r, O, 5, 3632).text.empty() && owl::markOf(r, O, 3, 3625).lead == 0);
            CHECK(!owl::fromTrades(rfl::Feed(), O, nk, 3632).ok && !owl::fromTrades(F, olp::Out(), nk, 3632).ok && !owl::fromTrades(F, O, F.start + 300, 3632).ok && !owl::fromTrades(F, O, nk, std::nan("")).ok); const owl::Lines T = owl::linesOf(r, O, 3632, 50, true); CHECK(T.l1.empty() && T.l2.empty());
            olp::Out Q; Q.ok = true; for (int i = 0; i < 40; ++i) { olp::Row q; q.k = 78 + 0.25 * i; q.px = q.k + 0.12; Q.rows.push_back(q); } const rfl::Feed Z = rfl::parse(live("CL", "CLG7", nk, 78, 87.75, 0.25, 81, { { 80, true, 50, 10, 5 } })); const owl::Read z = owl::fromTrades(Z, Q, nk / 60 * 60 + 60, 81); int hit = 0; for (const owl::Strike& s : z.s) hit += s.p.sold > 0; CHECK(z.ok && hit == 1 && z.s[8].p.sold == 50); }
        if (hm.first != 15) {   // (review 1) rows that sit between the live strikes (an index chain on the future's chart): the lines read the live strikes themselves, whatever row got them
            const rfl::Feed F = rfl::parse(live("NQ", "NQH7", nk, 27600, 27640, 5, 27622, { { 27610, true, 240, 100, 5 }, { 27615, true, 60, 60, 5 }, { 27620, true, 900, 100, 5 }, { 27625, false, 100, 300, 5 }, { 27630, false, 300, 100, 5 } })); CHECK(F.ok);
            olp::Out O; O.ok = true; O.dir = 1; O.src = "NDX"; for (double k : { 27608.0, 27611.4, 27618.6, 27623.0, 27628.2, 27633.0 }) { olp::Row r; r.k = r.px = k; O.rows.push_back(r); }
            const long long te = nk / 60 * 60 + 60; owl::Read r = owl::fromTrades(F, O, te, 27622); CHECK(r.ok && r.lk.size() == F.k.size()); O.ps = 0; owl::Lines T = owl::linesOf(r, O, 27622, 200, true); CHECK(r.s[0].p.n == 0 && T.l1.size() == 3 && T.l1[0].find("Put writing: Moderate 2.4x") == 0);   // 27608: its nearest live strike 27610 went to the row 27611.4
            CHECK(T.l2.size() && T.l2[0].find("Calls even 1.0x") == 0);   // 27625 + 27630, both counted
            O.dir = -1; O.ps = -1; O.cr = 5; T = owl::linesOf(r, O, 27622, 200, true); std::printf("  rows between: %s | %s\n", T.l1.empty() ? "-" : T.l1[0].c_str(), T.l2.empty() ? "-" : T.l2[0].c_str()); CHECK(!T.l1.empty() && !T.l2.empty()); if (T.l1.empty()) T.l1.push_back("-"); if (T.l2.empty()) T.l2.push_back("-"); CHECK(T.t2 == 1 && T.l2[0].find("Put writing: ") == 0); }
        if (open) {   // (review 2, 3) Prism: not known = no line; the other side is added up first, then split
            oll::Feed P; P.src = "SPX"; const double nan = std::nan(""); olp::Out O; O.ok = O.oiOk = true; O.src = "SPX"; O.dir = 1; O.ps = 0; for (double k : { 7365.0, 7375.0, 7380.0 }) { P.k.push_back(k); olp::Row r; r.k = r.px = k; r.putVol = 9000; r.callVol = 9000; r.putOI = r.callOI = 100; O.rows.push_back(r); }
            for (int g = 0; g < 2; ++g) { oll::Grid q; q.t = nk - (g ? 60 : 1860); q.pv = { g ? 5000.0 : 1000.0, 0, 0 }; q.pn = { g ? 1000.0 : 0.0, 0, 0 }; q.cv = { 0, g ? 5000.0 : 0.0, g ? 1500.0 : 0.0 }; q.cn = { 0, g ? 4700.0 : 0.0, g ? 0.0 : 0.0 }; P.g.push_back(q); }
            owl::Read r = owl::fromPrism(P, O, nk); CHECK(r.ok); owl::Lines T = owl::linesOf(r, O, 7370, 60, true); CHECK(T.l1.size() && T.l1[0].find("Put writing: Moderate 1.7x") == 0 && T.l2.size() && T.l2[0].find("Call writing: Very Heavy") == 0 && !r.s[1].c.side);
            O.oiOk = false; r = owl::fromPrism(P, O, nk); T = owl::linesOf(r, O, 7370, 60, true); CHECK(T.l1.empty() && T.l2.size()); O.oiOk = true; for (oll::Grid& q : P.g) { q.cv = { 0, nan, nan }; q.cn = { 0, nan, nan }; q.pv[0] = nan; } r = owl::fromPrism(P, O, nk); T = owl::linesOf(r, O, 7370, 60, true); CHECK(T.l1.empty() && T.l2.empty()); }
        auto rss = []() { long a1 = 0, b1 = 0; std::FILE* f = std::fopen("/proc/self/statm", "r"); if (f) { if (std::fscanf(f, "%ld %ld", &a1, &b1) != 2) b1 = 0; std::fclose(f); } return b1 * 4; }; long m0 = 0; const int NN = std::getenv("SOAK") && open ? 12000 : 100;
        for (int i = 0; i < NN; ++i) { if (i == NN / 4) m0 = rss(); mock::current = &nq; again(x, nq, N); mock::current = &es; again(x, es, S); } if (std::getenv("SOAK")) std::printf("  memory %ld -> %ld kB\n", m0, rss());
        for (mock::Host* h : { &es, &nq, &gc, &cl, &hg }) { mock::current = h; x->destroy(); } delete static_cast<OptionsProfile*>(x); clear(); }
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
