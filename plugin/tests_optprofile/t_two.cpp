// t_two.cpp - lsOptionsProfile 3.4.0, THE BASELINE + the last 30 minutes (Rassul 21:02 "go with 30 min"); 3.3.0: (Rassul 2026-12-23 19:54 CT "this will be our base line . it is simple and effective"): one column, two lines, no amounts, no second column.
// ES from MenthorQ's SPX rows only while Prism answers; NQ, gold and crude from the live trades of their own options; copper none. The clock is moved: 11 AM, 3:10 PM, 8 AM.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Wno-unknown-pragmas -Wno-delete-non-virtual-dtor -Imock -I.. t_two.cpp ; run from tests_optprofile
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../OptionsProfile.cpp"
#include <cstdio>
#include <map>
#include <random>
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
static int tx(const mock::Draw& d) { return d.type == "text" && d.width == 1 ? (d.x + d.r) / 2 : d.x; }   // a centred text: its middle
static bool isCode(const std::string& t) { return t == "10x+" || (t.size() == 4 && std::isdigit((unsigned char)t[0]) && t[1] == '.' && std::isdigit((unsigned char)t[2]) && t[3] == 'x'); }   // a ratio, nothing else
static bool isAmt(const std::string& t) { bool dg = false; for (char c : t) { if (std::isdigit((unsigned char)c)) dg = true; else if (c != ',' && c != '.' && c != 'K' && c != 'M') return false; } return dg && t.size() <= 5; }   // (3.13.0) the contracts over the ratio: 7  840  1,240  12.4K
static const mock::Draw* inCol(const mock::Host& h, const OPState& S, const std::string& s) { const int a = S.wL, b = S.wL + owl::W; for (const auto& d : h.draws) if (d.type == "text" && d.text == s && tx(d) > a && tx(d) < b) return &d; return nullptr; }
static unsigned dayC(const mock::Host& h, const mock::Draw* d)   // (3.6.0) a Day number's side: its own colour, or the filled box right behind it (dark number)
{
    const unsigned c = (unsigned)d->color & 0xFFFFFF; if (c != olp::C_BADGE_TXT_G && c != olp::C_BADGE_TXT_R) return c; for (const auto& b : h.draws) if (b.type == "box" && b.y <= d->y && b.b >= d->y && b.b - b.y == owl::BOX_H && b.x < tx(*d) && b.r > tx(*d)) return (unsigned)b.color & 0xFFFFFF; return 0; }
static int nCol(const mock::Host& h, const OPState& S) { int n = 0; const int a = S.wL, b = S.wL + owl::W; for (const auto& d : h.draws) if (d.type == "text" && tx(d) > a && tx(d) < b && isCode(d.text)) ++n; return n; }
// what may stand in the two columns: no amount, nothing of the old ones, nothing right of them, no two texts of the column on each other
static bool clean(const mock::Host& h, const OPState& S)
{
    std::set<std::string> ks; for (const olp::Row& r : S.out.rows) ks.insert(olp::strikeText(r.k)); const int G1 = at(h, "GEX") || at(h, "MM 5 pts") || at(h, "MM 10 pts") ? ogx::W + 1 : 0, R1 = (int)h.paneLeft + 1 + G1 + olp::colW(S.out), R2 = R1 + 1 + owl::W; std::string v; const bool col = bb::bbGet(bb::key("LRA_OWC_", h.symbol, h.seconds, h.chart), v) && !v.empty(); std::vector<int> yd;
    if (col != (S.wDraw == "ok")) { std::printf("  the column's box and the column disagree\n"); return false; }
    for (const auto& d : h.draws) { if (d.type != "text" || (G1 && tx(d) < (int)h.paneLeft + 1 + G1)) continue; const std::string& t = d.text; if (tx(d) > (col ? R2 : R1)) { std::printf("  right of the columns: %s\n", t.c_str()); return false; }
        if (tx(d) > R1 && t != "Day") { if (!isCode(t) && !isAmt(t)) { std::printf("  in the column: %s\n", t.c_str()); return false; } int over = 0; for (const auto& e : h.draws) over += e.type == "text" && tx(e) == tx(d) && e.y == d.y + (isCode(t) ? -1 : 1) * (owl::UP + owl::DN) && (isCode(t) ? isAmt(e.text) : isCode(e.text)) && dayC(h, &e) == dayC(h, &d); if (over != 1) { std::printf("  %s stands alone\n", t.c_str()); return false; }
            std::vector<int>& yy = yd; for (int y : yy) if (std::abs(y - d.y) < 12) { std::printf("  two texts on each other\n"); return false; } yy.push_back(d.y); continue; }
        bool num = !t.empty(); for (char c : t) if (!std::isdigit((unsigned char)c) && c != ',' && c != '.' && c != 'k' && c != 'M') num = false; if (num && !ks.count(t)) { std::printf("  amount: %s\n", t.c_str()); return false; }
        for (const char* b : { "Dealers", "einforced", "since high", "since low" }) if (t.find(b) != std::string::npos) { std::printf("  old text: %s\n", t.c_str()); return false; } }
    return true;
}
static int toneOf(const OPState& S, const std::string& s) { for (const std::string& q : S.wl.l1) if (q.find(s) != std::string::npos) return S.wl.t1; for (const std::string& q : S.wl.l2) if (q.find(s) != std::string::npos) return S.wl.t2; return -9; }   // (3.14.0) the two lines: read, in the status file, not on the chart
static bool said(const OPState& S, const std::string& s) { return toneOf(S, s) != -9; }
static int lines(const mock::Host& h) { int n = 0; for (const auto& d : h.draws) if (d.type == "text" && (d.text.find("uts ") != std::string::npos || d.text.find("alls ") != std::string::npos || d.text.find("ew puts") != std::string::npos || d.text.find("ew calls") != std::string::npos || d.text.find("writing") != std::string::npos || d.text.find("buying") != std::string::npos)) ++n; return n; }
static bool column(const mock::Host& h) { return at(h, "Day") != nullptr && at(h, "30 min") == nullptr; }
int main(int argc, char** argv)
{
    // (3.5.0, second opinion) "new": the window's share of what was there before it; the day's volume may lag the window's, then nothing was there before it but the open interest
    CHECK(owl::isNew(600, 520, 500) && !owl::isNew(15, 520, 500) && owl::isNew(25, 520, 500) && !owl::isNew(600, 500, 500) && !owl::isNew(600, 400, 500) && owl::isNew(5, 5, 0) && !owl::isNew(0, 5, 0)); CHECK(!owl::isNew(19, 501, 500) && owl::isNew(21, 501, 500));

    const std::string root = "opftwo_tmp"; mkdir(root.c_str(), 0755); for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1); const std::string flex = root + "/InvestorRT/rtx/lsFlexLevels/"; int run = 0; const bool esLive = owl::known("ES");
    auto clear = [&]() { for (const char* m : { "ES", "NQ", "GC", "CL", "HG" }) std::remove((flex + "LRA-OptLive-" + m + ".csv").c_str()); }; clear();
    for (const auto& hm : { std::make_pair(11, 0), std::make_pair(15, 10), std::make_pair(8, 0) }) { ++run; clockAt(hm.first, hm.second); const bool open = run == 1; auto fresh = [&]() { owMemAll().clear(); for (const char* m : { "ES", "NQ", "GC", "CL", "HG" }) std::remove(owMemPath(m).c_str()); }; fresh();   // the day's memory starts empty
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
        const double kp = S->out.ps >= 0 ? S->out.rows[(size_t)S->out.ps].k : 0; CHECK(kp > 0 && S->out.ok && lines(es) == 0 && !column(es) && clean(es, *S) && !hasT(es, "since ") && hasT(es, "PS"));   // nothing to count yet: no lines, no column
        // Prism alone: 9,000 puts at the PS in 30 minutes, the market makers 2,000 longer = 5,500 sold, 3,500 bought; 4,500 calls at +15, 1,200 more to them = 2,850 sold, 1,650 bought
        const std::vector<Cellp> a = { { kp, 40000, -300, 8000, 0 }, { kp + 15, 5000, 0, 25000, 0 }, { kp - 10, 100, 0, 0, 0 } }, b = { { kp, 49000, 1700, 12000, -600 }, { kp + 15, 8000, -900, 29500, 1200 }, { kp - 10, 700, 100, 0, 0 } };
        {   file({ { tH, a }, { nk - 1860, a }, { nk - 900, a }, { nk - 60, b } }); put(flex + "LRA-Dealer-ES.csv", [&]() { std::ifstream i((flex + "LRA-Dealer-ES.csv").c_str(), std::ios::binary); std::stringstream ss; ss << i.rdbuf(); return ss.str(); }()); again(x, es, S);
            olp::Out O = S->out; const owl::Read R = owl::fromPrism(S->P, O, nk); std::printf("  Prism %d:%02d %s %s\n", hm.first, hm.second, R.why.c_str(), R.ok ? owl::statusText(R, O, S->px, S->adr, owl::linesOf(R, O, S->px, S->adr, true)).c_str() : "-"); CHECK(R.ok == open);
            if (open) { const owl::Flow& f = R.s[(size_t)O.ps].p; CHECK(std::fabs(f.sold - 5500) < 1 && std::fabs(f.bought - 3500) < 1 && f.side && !f.few && R.t1 - R.t0 >= 1700 && R.t1 - R.t0 <= 1900); const owl::Lines T = owl::linesOf(R, O, S->px, S->adr, true); CHECK(T.l1.size() == 3 && T.l1[0] == "Put writing: Moderate 1.6x ?" && T.t1 == 1 && T.l2[0].find("Call writing: ") == 0 && T.t2 == -1);
                olp::Out q = O; q.src = ""; CHECK(!owl::fromPrism(S->P, q, nk).ok); oll::Feed c = S->P; c.src = "NDX"; CHECK(!owl::fromPrism(c, O, nk).ok); c = S->P; c.g.erase(c.g.begin(), c.g.begin() + 3); CHECK(!owl::fromPrism(c, O, nk).ok); c = S->P; c.g.erase(c.g.begin() + 1, c.g.begin() + 3); CHECK(!owl::fromPrism(c, O, nk).ok && owl::fromPrism(c, O, nk).why == "a gap in Prism");
                c = S->P; c.g.erase(c.g.begin(), c.g.begin() + 2); CHECK(owl::fromPrism(c, O, nk).ok); CHECK(!owl::fromPrism(S->P, O, nk + 800).ok); }   // 15 minutes since the open: what there is; 13 minutes old: nothing
            if (!esLive && open) { std::vector<Cellp> b2 = b; b2[0].pn = -2300; file({ { tH, a }, { nk - 1860, a }, { nk - 900, a }, { nk - 60, b2 } }); again(x, es, S); CHECK(nCol(es, *S) == 2 && inCol(es, *S, "1.6x") && inCol(es, *S, "1.7x")   /* the puts written a moment ago stay in Day */ && column(es) && said(*S, "Puts building") && clean(es, *S)); file({ { tH, a }, { nk - 1860, a }, { nk - 900, a }, { nk - 60, b } }); again(x, es, S); }
            if (!esLive) CHECK(open ? S->wOn && column(es) && lines(es) == 0 && inCol(es, *S, "1.6x") && nCol(es, *S) == 2 && inCol(es, *S, "1.7x") && dayC(es, inCol(es, *S, "1.7x")) == olp::C_CALL && dayC(es, inCol(es, *S, "1.6x")) == olp::C_PUT && !hasT(es, "last 30 min") && clean(es, *S) : !column(es) && lines(es) == 0 && clean(es, *S)); else CHECK(!S->wOn && !column(es)); }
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
        CHECK(!N->wOn && lines(nq) == 0 && !column(nq) && clean(nq, *N) && !hasT(nq, "since ") && hasT(nq, "PS"));   // no file yet
        write("NQ", "NQH7", W); again(x, nq, N); std::printf("  NQ %d:%02d PS %.2f: %s %s\n", hm.first, hm.second, kn, N->wWhy.c_str(), N->wOn ? owl::statusText(N->wr, N->out, N->px, N->adr, N->wl).c_str() : "-");
        if (hm.first == 15) { CHECK(!N->wOn && !column(nq) && lines(nq) == 0 && N->wWhy == "Today's options expired at 3:00 PM"); }
        else {
            CHECK(N->wOn && column(nq) && lines(nq) == 0 && clean(nq, *N) && !hasT(nq, "last 30 min") && said(*N, "Put writing: ") && toneOf(*N, "Put writing") == 1 && said(*N, "Call buying: ") && toneOf(*N, "Call buying") == 1);
            const mock::Draw* pd = inCol(nq, *N, "4.5x"), *cd = inCol(nq, *N, "10x+"); CHECK(pd && cd && nCol(nq, *N) == 2 && dayC(nq, pd) == olp::C_PUT && dayC(nq, cd) == olp::C_CALL && ((unsigned)pd->color & 0xFFFFFF) == olp::C_BADGE_TXT_G && ((unsigned)cd->color & 0xFFFFFF) == olp::C_BADGE_TXT_R /* the only ones of their side: both boxed */ && cd->y < pd->y);   // 7380: calls bought in the last 30 minutes, 900 written 45 minutes ago = only the day has it
            if (argc > 1) { std::ofstream f(argv[1]); for (const auto& d : nq.draws) f << d.type << "\t" << d.x << "\t" << d.y << "\t" << d.r << "\t" << d.b << "\t" << (unsigned long)d.color << "\t" << d.width << "\t" << d.fsize << "\t" << d.fstyle << "\t" << d.text << "\n"; }
            {   // the marks: 7350 sold 2.9x but old contracts = dim; 7375 1.1x = dim; 7385 even = nothing; 7380 bought = nothing now, its day from 45 minutes ago
                auto mk = [&](double k) { for (size_t i = 0; i < N->out.rows.size(); ++i) if (std::fabs(N->out.rows[i].px - k) <= 2.6) { const owl::Mark m = owl::markOf(N->wr, N->out, i, N->px); if (m.lead || m.day > 0) return m; } return owl::Mark(); };
                CHECK(mk(7350).lead == 1 && !mk(7350).strong && mk(7350).day == 0 && mk(7375).lead == 1 && !mk(7375).strong && mk(7375).day == 0 && mk(7385).lead == 0 && mk(kl).strong && mk(kl).put && mk(7380).lead == 0 && mk(7380).day > 100 && std::fabs(mk(kl).day - mk(kl).x) < 1e-9);
                CHECK(nCol(nq, *N) == 2); }   // (3.4.0) the last 30 minutes have no numbers of their own
            CHECK(owl::W == 44);
            {   // every number sits on a row of the Options column
                std::set<int> ly; for (const auto& d : nq.draws) if (d.type == "text" && d.x < N->wL && d.x > N->wL - 10 && d.text.size() == 4 && d.text[0] == '7') ly.insert(d.y); for (const auto& d : nq.draws) if (d.type == "text" && tx(d) > N->wL && tx(d) < N->wL + owl::W && isCode(d.text)) { bool on = false; for (int q : ly) on = on || std::abs(q - (d.y - owl::DN)) <= owl::NUDGE; CHECK(on); } }
            // the RS box above: the column starts under it; a narrow chart: no column, the lines stay
            { bb::Rect rs; rs.l = N->wL; rs.t = 0; rs.r = N->wL + 490; rs.b = 68; bb::bbSet(bb::key("LRA_RSB_", "NQH7", 180, "NQ3"), bb::encBanner(opfNowMs(), rs)); again(x, nq, N); CHECK(N->wT == 69 && column(nq)); for (const auto& d : nq.draws) if (d.type == "box" && d.x >= N->wL && d.r <= N->wL + owl::W + 1 && d.y < 69) CHECK(false); bb::bbSet(bb::key("LRA_RSB_", "NQH7", 180, "NQ3"), std::string()); }
            nq.paneRight = N->wL + owl::W + 319; again(x, nq, N); CHECK(N->wDraw == "pane too narrow" && !column(nq) && lines(nq) == 0 && clean(nq, *N)); nq.paneRight = 1200; again(x, nq, N); CHECK(column(nq));
            { std::vector<Tr> B = W; B[0].sold = 200; B[0].bought = 900; write("NQ", "NQH7", B); again(x, nq, N); CHECK(said(*N, "Puts building") && inCol(nq, *N, "4.5x")); fresh(); write("NQ", "NQH7", B); again(x, nq, N); CHECK(!inCol(nq, *N, "4.5x")); /* once shown it stays; a new memory: gone */ B[0].sold = 3; B[0].bought = 1; write("NQ", "NQH7", B); again(x, nq, N); CHECK(said(*N, "No new puts") && !inCol(nq, *N, "4.5x"));
              B = W; B[2].sold = 700; B[2].bought = 300; write("NQ", "NQH7", B); again(x, nq, N); CHECK(said(*N, "Call writing: ") && toneOf(*N, "Call writing") == -1 && inCol(nq, *N, "10x+") && dayC(nq, inCol(nq, *N, "10x+")) == olp::C_CALL); /* its day stays the stronger one */ B[2].sold = B[2].bought = 500; B[4].bought = 230; write("NQ", "NQH7", B); again(x, nq, N); CHECK(said(*N, "Calls even 1.0x"));
              B = { { kl, true, 900, 0, 10 }, { 7380, false, 2, 3, 5 } }; write("NQ", "NQH7", B); again(x, nq, N); CHECK(said(*N, "Few calls") && inCol(nq, *N, "10x+") && inCol(nq, *N, "10x+")); }
            write("NQ", "NQH7", W, "down"); again(x, nq, N); CHECK(!N->wOn && lines(nq) == 0 && !column(nq) && hasT(nq, "PS") && !hasT(nq, "since ") && clean(nq, *N)); write("NQ", "NQM7", W); again(x, nq, N); CHECK(!column(nq) && N->wWhy == "the live options are on NQM7"); write("NQ", "NQH7", W); again(x, nq, N); CHECK(column(nq));
            { const std::string t = live("NQ", "NQH7", nk, 7330, 7420, 5, 7370.5, W); put(flex + "LRA-OptLive-NQ.csv", t.substr(0, t.size() / 2)); again(x, nq, N); CHECK(N->wOn && column(nq)); write("NQ", "NQH7", W); }   // half written: the last good one
            // no wave at all: every strike and the column, no badge, no lines
            {   const std::string pk = bb::key("LRA_PBX_", nq.symbol, nq.seconds, nq.chart); std::string old; bb::bbGet(pk, old); bb::bbSet(pk, std::string()); again(x, nq, N); std::printf("  no wave: dir %d out %d rows %zu column %d lines %d %s\n", N->ctx.dir, N->out.ok, N->out.rows.size(), column(nq), lines(nq), N->wWhy.c_str());
                CHECK(N->ctx.dir == 0 && N->out.ok && column(nq) && lines(nq) == 0 && nCol(nq, *N) == 2 && !at(nq, "PS") && !at(nq, "CR") && at(nq, "7363") && clean(nq, *N) && N->zoneDrawn == 0); bb::bbSet(pk, old); again(x, nq, N); CHECK(at(nq, "PS") && lines(nq) == 0); }
            // a down wave: the calls at the CR, the puts below
            {   const std::string pk = bb::key("LRA_PBX_", nq.symbol, nq.seconds, nq.chart); std::string old; bb::bbGet(pk, old); const auto bars = nq.bars; int hb = 0; for (int i = 0; i < 80; ++i) if (nq.bars[(size_t)i].high > 7386) hb = i;
                nq.bars[(size_t)hb].high = 7372; nq.bars[(size_t)hb].low = 7350; nq.bars[(size_t)hb - 5].high = 7392; bb::bbSet(pk, std::to_string(opfNowMs()) + "|-1,7392,7350," + std::to_string(nq.bars[(size_t)hb].time) + ",x"); again(x, nq, N); CHECK(N->out.cr >= 0 && !at(nq, "Put writing: Very Heavy 4.5x ?")); const double kc = std::round(N->out.rows[(size_t)N->out.cr].px / 5) * 5;
                fresh(); write("NQ", "NQH7", { { kc, false, 900, 200, 10 }, { 7360, true, 300, 700, 5 } }); again(x, nq, N); CHECK(N->wOn && said(*N, "Call writing: ") && toneOf(*N, "Call writing") == -1 && said(*N, "Put buying: ") && toneOf(*N, "Put buying") == -1 && inCol(nq, *N, "4.5x") && dayC(nq, inCol(nq, *N, "4.5x")) == olp::C_CALL); nq.bars = bars; bb::bbSet(pk, old); fresh(); write("NQ", "NQH7", W); again(x, nq, N); }
            {   std::stringstream ss; ss << std::ifstream((flex + "OptionsProfile.status-NQ-180-NQH7.txt").c_str()).rdbuf(); CHECK(ss.str().find("WRITE,3.5.0,on,ok,Put writing: Very Heavy 4.5x ? | Call buying: ") != std::string::npos && ss.str().find(" 4.5x;") != std::string::npos && ss.str().find(",column ok ") != std::string::npos); }
        }
        write("GC", "GCG7", W); write("CL", "CLG7", W); OPState* G = state(gc); again(x, gc, G); CHECK(at(gc, "GEX") && G->wOn && column(gc) && said(*G, "Put writing: ") && toneOf(*G, "Put writing") == 0 && lines(gc) == 0 && clean(gc, *G) && !hasT(gc, "last 30 min"));
        { std::vector<Tr> B = W; B[0].sold = 200; B[0].bought = 900; write("GC", "GCG7", B); again(x, gc, G); CHECK(said(*G, "Puts building")); write("GC", "GCG7", W); again(x, gc, G); CHECK(inCol(gc, *G, "4.5x") && dayC(gc, inCol(gc, *G, "4.5x")) == olp::C_PUT); }   // bought: not in the column
        OPState* C = state(cl); again(x, cl, C); CHECK(C->wOn && column(cl) && toneOf(*C, "Put writing") == 0 && clean(cl, *C));
        put(flex + "LRA-OptLive-HG.csv", live("NQ", "HGH7", nk, 7330, 7420, 5, 7370.5, W)); OPState* H = state(hg); again(x, hg, H); CHECK(!H->wOn && lines(hg) == 0 && !column(hg) && H->wWhy == "too few option trades in this market" && hasT(hg, "PS") && clean(hg, *H));
        write("ES", "ESH7", W); mock::current = &es; put(flex + "LRA-Dealer-ES.csv", base); again(x, es, S);
        if (esLive) { std::printf("  ES live: %s %s\n", S->wWhy.c_str(), S->wOn ? owl::statusText(S->wr, S->out, S->px, S->adr, S->wl).c_str() : "-"); CHECK(hm.first == 15 ? !S->wOn && !column(es) : S->wOn && column(es) && lines(es) == 0 && inCol(es, *S, "4.5x") && !hasT(es, "last 30 min") && toneOf(*S, "Put writing") == 1 && S->src == "SPX" && clean(es, *S)); }
        else CHECK(!S->wOn && !S->W && !column(es) && lines(es) == 0);   // Prism only: never the live trades
        cyc(x, nq); CHECK(column(nq) == (hm.first != 15));   // two charts on one DLL keep their own
        // the logic alone: one live strike a row (gold's 5s among GLD's strikes), crude's quarters on a shifted month, the two sides of a strike
        {   const rfl::Feed F = rfl::parse(live("GC", "GCG7", nk, 3600, 3660, 5, 3632, { { 3630, true, 500, 100, 5 }, { 3635, false, 100, 500, 5 } })); CHECK(F.ok); olp::Out O; O.ok = true; O.src = ""; O.dir = 0; for (double k : { 3617.1, 3625.0, 3628.2, 3630.0, 3633.4, 3635.0, 3638.0, 3640.0 }) { olp::Row r; r.k = r.px = k; O.rows.push_back(r); }
            const owl::Read r = owl::fromTrades(F, O, nk / 60 * 60 + 60, 3632); CHECK(r.ok && r.s[3].p.sold == 500 && r.s[2].p.n == 0 && r.s[4].p.n == 0 && r.s[5].c.bought == 500 && r.s[6].c.n == 0); CHECK(owl::markOf(r, O, 3, 3632).strong && owl::markOf(r, O, 3, 3632).put && oll::xText(owl::markOf(r, O, 3, 3632).x) == "5.0x" && owl::markOf(r, O, 5, 3632).lead == 0 && owl::markOf(r, O, 3, 3625).lead == 0);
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
        if (open) {   // THE DAY, counted a second way: every minute's window summed from nothing (trades), every pair of grids (Prism). Random files, every strike and side the same
            std::mt19937 g(7 + hm.first); size_t seen = 0;
            for (int f = 0; f < 12; ++f) { const char* mk = f % 3 == 0 ? "NQ" : f % 3 == 1 ? "GC" : "CL"; std::vector<Tr> T; for (int i = 0; i < 260; ++i) { Tr q; q.k = 7330 + 5 * (int)(g() % 19); q.put = g() % 2; const int big = g() % 9 == 0 ? 20 : 1; q.sold = big * (int)(g() % 40); q.bought = big * (int)(g() % 40); q.mins = 1 + (int)(g() % 170); T.push_back(q); }
                const rfl::Feed F = rfl::parse(live(mk, "X", nk, 7330, 7420, 5, 7370.5, T)); CHECK(F.ok); const long long te = nk / 60 * 60 + 60; const owl::Day D = owl::dayTrades(F, te); const rfl::Mode L = owl::modeOf(mk); const double w = L.allExp ? 1 : 0.1; std::vector<double> B[2], A2[2]; B[0].assign(F.k.size(), 0); B[1] = B[0]; A2[0] = A2[1] = B[0];
                for (long long e = F.start + 600; e <= te; e += 60) { if (e < te - 12000) continue; for (size_t i = 0; i < F.k.size(); ++i) for (int c = 0; c < 2; ++c) { double s = 0, b = 0, n = 0, v = 0, d = 0; for (const rfl::Minute& Q : F.m) if (Q.t < e) for (const rfl::Cell& q : Q.c) if ((size_t)q.i == i) { d += q.v[c]; if (Q.t < e - 1800) continue; const int x = (L.allExp ? 8 : 2) + 2 * c; v += q.v[c]; s += q.v[x] * w; b += q.v[x + 1] * w; n += L.allExp ? q.v[x] + q.v[x + 1] : q.v[6 + c]; }
                        const double oi = c ? F.oc[i] : F.op[i], r = (s + 1) / (b + 1); if (n >= L.nKey && r >= 1.2 - 1e-9 && d > oi && v / std::max(1.0, oi + d - v) >= 0.02) { const double a = n * (s - b) / (s + b); if (a > A2[c][i] + 1e-6 || (a > A2[c][i] - 1e-6 && r > B[c][i])) { A2[c][i] = a; B[c][i] = r; } } } }
                bool same = true; for (size_t i = 0; i < F.k.size(); ++i) { same = same && std::fabs(D.p[i] - B[0][i]) < 1e-6 && std::fabs(D.c[i] - B[1][i]) < 1e-6 && std::fabs(D.np[i] - A2[0][i]) < 1e-6 && std::fabs(D.nc[i] - A2[1][i]) < 1e-6; seen += B[0][i] > 0; seen += B[1][i] > 0; } CHECK(same); }
            for (int f = 0; f < 12; ++f) { oll::Feed P; P.src = "SPX"; olp::Out O; O.ok = O.oiOk = true; O.src = "SPX"; const int n = 14; std::vector<double> pv(n, 0), pn(n, 0), cv(n, 0), cn(n, 0); for (int i = 0; i < n; ++i) { P.k.push_back(7340 + 5 * i); olp::Row r; r.k = r.px = 7340 + 5 * i; r.putOI = g() % 3000; r.callOI = g() % 3000; O.rows.push_back(r); }
                long long t0 = nk - 9000; while (t0 < nk) { oll::Grid q; q.t = t0; for (int i = 0; i < n; ++i) { const double a = g() % 900, c = g() % 900; pv[i] += a; cv[i] += c; pn[i] += ((double)(g() % 1000) / 500 - 1) * a * 0.8; cn[i] += ((double)(g() % 1000) / 500 - 1) * c * 0.8; } q.pv = pv; q.pn = pn; q.cv = cv; q.cn = cn; if (g() % 5 == 0) q.pn[g() % n] = std::nan(""); P.g.push_back(q); t0 += nk - t0 > 3600 ? 300 : 60 + g() % 90; }
                ovl::Hist Hh; Hh.k = P.k; for (const oll::Grid& q : P.g) { Hh.t.push_back(q.t); Hh.p.push_back(q.pv); std::vector<double> v = q.pv; for (size_t i = 0; i < v.size(); ++i) { Hh.p.back()[i] *= 1.5; v[i] = 1.5 * (q.pv[i] + q.cv[i]); } Hh.v.push_back(v); }   // every expiry = 1.5 x the same-day one here
                const owl::Day D = owl::dayPrism(P, O, Hh); const double nKey = oll::limitsOf("SPX").nKey; bool same = true; for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) { double best = 0, am = 0; for (size_t z = 1; z < P.g.size(); ++z) { size_t b = 0; for (size_t j = 0; j < z; ++j) if (std::llabs(P.g[j].t - (P.g[z].t - 1800)) < std::llabs(P.g[b].t - (P.g[z].t - 1800))) b = j; const long long dt = P.g[z].t - P.g[b].t; if (dt < 600 || dt > 2700) continue;
                        const oll::Grid &A = P.g[b], &Z = P.g[z]; const double V = c ? Z.cv[i] - A.cv[i] : Z.pv[i] - A.pv[i], N = c ? Z.cn[i] - A.cn[i] : Z.pn[i] - A.pn[i], m = std::max(std::fabs(c ? A.cn[i] : A.pn[i]), std::fabs(c ? Z.cn[i] : Z.pn[i])), oi = c ? O.rows[i].callOI : O.rows[i].putOI, d = 1.5 * (c ? Z.cv[i] : Z.pv[i]); if (!std::isfinite(N) || !(V > 0) || std::fabs(N) > 0.9 * V || V < nKey || std::fabs(N) <= 0.04 * m) continue;
                        const double r = ((V + N) / 2 + 1) / ((V - N) / 2 + 1); if (r >= 1.2 - 1e-9 && d > oi && V / std::max(1.0, oi + d - V) >= 0.02) { if (N > am + 1e-6 || (N > am - 1e-6 && r > best)) { am = N; best = r; } } }
                    const double got = c ? D.c[(size_t)i] : D.p[(size_t)i]; if (std::fabs(got - best) > 1e-6 || std::fabs((c ? D.nc[(size_t)i] : D.np[(size_t)i]) - am) > 1e-6) same = false; seen += best > 0; } CHECK(same); }
            std::printf("  the day a second way: %zu marks the same\n", seen); CHECK(seen > 100); }
        auto rss = []() { long a1 = 0, b1 = 0; std::FILE* f = std::fopen("/proc/self/statm", "r"); if (f) { if (std::fscanf(f, "%ld %ld", &a1, &b1) != 2) b1 = 0; std::fclose(f); } return b1 * 4; }; long m0 = 0; const int NN = std::getenv("SOAK") && open ? 12000 : 100;
        for (int i = 0; i < NN; ++i) { if (i == NN / 4) m0 = rss(); mock::current = &nq; again(x, nq, N); mock::current = &es; again(x, es, S); } if (std::getenv("SOAK")) std::printf("  memory %ld -> %ld kB\n", m0, rss());
        for (mock::Host* h : { &es, &nq, &gc, &cl, &hg }) { mock::current = h; x->destroy(); } delete static_cast<OptionsProfile*>(x); clear(); }
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
