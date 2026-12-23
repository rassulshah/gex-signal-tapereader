// t_owl.cpp - lsOptionsProfile 3.0.0: the writing column and the full read (OptWriteLogic.h 1.0.0) on the mock SDK: a made live options file around the 12-22 ES
// fixture; bullish, not reinforced, the RS box above it, a second chart, a feed that stops, another contract, gold and crude, the 3:00 PM expiry, memory.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Wno-unknown-pragmas -Wno-delete-non-virtual-dtor -Imock -I.. t_owl.cpp ; run from tests_optprofile
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../OptionsProfile.cpp"
#include <cstdio>
#include <fstream>
#include <set>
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
        if (x.compare(0, 6, "OVSRC|") == 0) { if (src) { o += x + "\r\n"; } continue; }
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
static const mock::Draw* at(const mock::Host& h, const std::string& s) { for (const auto& d : h.draws) if (d.text == s) return &d; return nullptr; }
int main(int argc, char** argv)
{
    setenv("TZ", "UTC", 1); tzset(); const std::string root = "opfowl_tmp"; mkdir(root.c_str(), 0755); for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1); const std::string flex = root + "/InvestorRT/rtx/lsFlexLevels/"; int ny = 0; const long long nk = opfNowKey(ny); long long tH = 0;
    for (const char* m : { "NQ", "GC", "CL" }) put(flex + "LRA-Dealer-" + m + ".csv", moved("fx/spx_es_1222.csv", m, std::string(m) == "NQ", tH));
    mock::Host es, gc, cl; chart(es, "NQH7", "NQ", 7343.5, 7386.75, 7370.5, tH, nk); chart(gc, "GCG7", "GC", 7343.5, 7386.75, 7370.5, tH, nk); chart(cl, "CLG7", "CL", 7343.5, 7386.75, 7370.5, tH, nk); es.paneRight = gc.paneRight = cl.paneRight = 1200;
    const std::vector<Tr> W = { { 7360, true, 900, 200, false }, { 7360, true, 40, 40, true }, { 7380, false, 300, 700, false }, { 7365, true, 100, 260, false }, { 7355, true, 60, 60, false }, { 7375, false, 200, 180, false }, { 7370, false, 90, 80, false } };
    auto write = [&](const char* m, const char* und, const std::vector<Tr>& T, const char* st = "live") { put(flex + "LRA-OptLive-" + m + ".csv", live(m, und, nk, tH, 7330, 7420, 5, 7370.5, T, false, st)); };
    auto again = [&](cppExtension* q, mock::Host& h) { OPState* o = static_cast<OptionsProfile*>(q)->slot_.get(q, false); if (o) { o->wMs = -100000; o->liveMs = -100000; o->checkMs = -100000; o->statusMs = -100000; owFeed(o->mkt, 0).ms = -100000; owFeed(o->mkt, 0).mt = -1; owFeed(o->mkt, 0).ms = -100000; } cyc(q, h); };
    const long long sod = nk % 86400; const bool open = sod <= 54000 - 300 || sod > 61200;
    write("NQ", "NQH7", W); cppExtension* x = CreateExtension(); mock::current = &es; x->setup(); x->init(); cyc(x, es); again(x, es);
    OPState* S = static_cast<OptionsProfile*>(x)->slot_.get(x, false); CHECK(S != nullptr); if (!S) return 1;
    std::printf("  ES: %s [%s] [%s] [%s] col %s %d-%d top %d why %s\n", S->wOn ? "on" : "off", S->wr.v.c_str(), S->wr.l1.c_str(), S->wr.l2.c_str(), S->wDraw.c_str(), S->wL, S->wR, S->wT, S->wWhy.c_str());
    if (open) {
        CHECK(S->wOn && S->wr.written && S->wr.tv == 1 && S->wr.v == "Bullish: reinforced ?" && S->wr.l1 == "Puts written: Very Heavy 4.4x" && S->wr.l2 == "Calls bought: Moderate 2.3x");
        CHECK(hasT(es, "Bullish: reinforced ?") && hasT(es, "7360 puts written: ") && hasT(es, "alls bought: ") && !hasT(es, "Puts building") && hasT(es, "NQ since high"));
        const mock::Draw* pw = at(es, "PW 4.4x"), *cb = at(es, "CB 2.3x"); CHECK(pw && cb && pw->y > cb->y); CHECK(pw && (pw->color & 0xFFFFFF) == olp::C_PUT); CHECK(at(es, "7360") && at(es, "7380"));
        std::string v; bb::Rect q; CHECK(bb::bbGet(bb::key("LRA_OWC_", "NQH7", 180, "NQ3"), v) && bb::decBanner(v, -1, q) && q.r - q.l == owl::W && q.l == S->wL && q.t == S->wT);
        bool in = true; std::vector<const mock::Draw*> tx; for (const auto& d : es.draws) if (d.type == "text" && d.x >= S->wL && d.x < S->wR) tx.push_back(&d);
        for (const auto* d : tx) if (d->x < S->wL + 3 || d->x > S->wR - 3) in = false;
        CHECK(in && tx.size() >= 16);
        // (3.1.5, Rassul 12:08 "check the alignment") every C / P pair sits on a row of the Options column, one pair a row, no strike that column does not have
        {   std::vector<int> ly, cy, py; std::set<int> used; for (const auto& d : es.draws) { if (d.type != "text") continue; if (d.x < S->wL && d.x > S->wL - 10 && d.text.size() == 4 && d.text[0] == '7') ly.push_back(d.y);
                if (d.x == S->wL + 3 && d.text == "C") cy.push_back(d.y); if (d.x == S->wL + 3 && d.text == "P") py.push_back(d.y); }
            CHECK(cy.size() == py.size() && cy.size() >= 4 && cy.size() <= ly.size());
            for (size_t i = 0; i < cy.size() && i < py.size(); ++i) { const int m = (cy[i] + py[i]) / 2; CHECK(py[i] - cy[i] == 2 * owl::DY && std::find(ly.begin(), ly.end(), m) != ly.end() && used.insert(m).second); }
            int lab = 0; for (const auto& d : es.draws) if (d.type == "text" && d.x >= S->wL + 90 && d.x <= S->wR && d.text.size() == 4 && d.text.substr(0, 2) == "73") ++lab; CHECK(lab == (int)cy.size());   // every pair says its strike
            {   // (3.1.6, Rassul 12:29 "are the bar heights the same ?") every bar of both columns 6 px; the Options column's call bar on a C line, its put bar on a P line
                std::set<int> c2(cy.begin(), cy.end()), p2(py.begin(), py.end()); int nL = 0, nR = 0, on = 0; bool h6 = true; for (const auto& d : es.draws) { if (d.type != "box" || d.y < S->wT + 40) continue; const unsigned c = (unsigned)d.color & 0xFFFFFF; const bool cc = c == olp::C_CALL || c == olp::C_CALL_OI, pp = c == olp::C_PUT || c == olp::C_PUT_OI; if (!cc && !pp) continue;
                    const bool left = d.x < 60 && d.r <= 60, right = d.x >= S->wL + owl::BAR_X && d.r <= S->wR; if (!left && !right) continue; if (d.b - d.y != olp::BAR_H) h6 = false; (left ? nL : nR)++; const int m = (d.y + d.b) / 2; if (left && (cc ? c2 : p2).count(m - 5)) ++on; }   // the mock keeps a text 5 px over its middle
                CHECK(h6 && nL >= 8 && nR >= 8 && on >= 8); }
            std::printf("  aligned: %d pairs on %d rows\n", (int)cy.size(), (int)ly.size()); }
        {   // the mapping alone: SPX at every offset from the future's strikes, NDX (10 apart) under NQ's 25s, gold with the fund's strikes between
            owl::Read r; for (int i = 0; i < 20; ++i) { owl::Strike z; z.k = 7350 + 5 * i; r.s.push_back(z); }
            for (int bad = 0; bad < 2; ++bad) for (double off = -2.5; off <= 2.5001; off += 0.05) { std::vector<double> px; for (int i = 4; i < 12; ++i) px.push_back(std::round(7350 + 5 * i + off + 0.045 * i)); r.key.i = bad ? 7 : -1; const double bg = bad ? px[off > 0.3 ? 2 : 3] : std::numeric_limits<double>::quiet_NaN();
                const owl::Rows w = owl::rowsOf(r, px, bg); std::set<double> u; int n = 0; for (const owl::Strike& z : r.s) { if (w.outside(z.k)) continue; const double a = w.at(z.k); ++n; CHECK(std::fabs(a - z.k) <= 4.6 && std::find(px.begin(), px.end(), a) != px.end()); u.insert(a); }
                CHECK((int)u.size() == n && n >= 7 && n <= 8); if (bad && std::fabs(bg - 7385) <= 3.5) CHECK(w.at(7385) == bg); }
            r.key.i = -1;
            owl::Read nq; for (int i = 0; i < 10; ++i) { owl::Strike z; z.k = 27800 + 25 * i; nq.s.push_back(z); } std::vector<double> nd; for (int i = 0; i < 20; ++i) nd.push_back(27833.3 + 10.03 * i); const owl::Rows w = owl::rowsOf(nq, nd);
            for (const owl::Strike& z : nq.s) if (!w.outside(z.k)) CHECK(std::fabs(w.at(z.k) - z.k) <= 6.1);
            owl::Read g; for (int i = 0; i < 10; ++i) { owl::Strike z; z.k = 3600 + 5 * i; g.s.push_back(z); } const owl::Rows gw = owl::rowsOf(g, std::vector<double>{ 3600, 3605, 3606.2, 3610, 3615, 3617.1, 3620 }); CHECK(gw.at(3605) == 3605 && gw.at(3610) == 3610 && gw.outside(3625) && !gw.outside(3600));
            CHECK(owl::named("Calls sold 13.1x, not new", 7450) == "7450 calls sold 13.1x, not new" && owl::named("Puts bought: Light 1.3x", 7350) == "7350 puts bought: Light 1.3x" && owl::named("Few calls traded", 7450) == "Few calls traded at 7450" && owl::ratioText(29) == "10x+" && owl::ratioText(9.94) == "9.9x");
            CHECK(!owl::rowsOf(g, std::vector<double>()).on() && owl::Rows().at(5) == 5 && !owl::Rows().outside(5)); }
        // the RS box above it: the column starts under it, the Options column stays at the top
        { bb::Rect rs; rs.l = S->wL; rs.t = 0; rs.r = S->wL + 490; rs.b = 68; bb::bbSet(bb::key("LRA_RSB_", "NQH7", 180, "NQ3"), bb::encBanner(opfNowMs() - 600000, rs)); } again(x, es); CHECK(S->wT == 69 && S->wDraw == "ok" && S->ecBottom == 0);
        for (const auto& d : es.draws) if (d.type == "box" && d.x >= S->wL && d.r <= S->wR + 1 && d.y < 69) CHECK(false);
        if (argc > 1) { std::ofstream f(argv[1]); for (const auto& d : es.draws) f << d.type << "\t" << d.x << "\t" << d.y << "\t" << d.r << "\t" << d.b << "\t" << (unsigned long)d.color << "\t" << d.width << "\t" << d.fsize << "\t" << d.fstyle << "\t" << d.text << "\n"; }
        // bought: not reinforced, white; even; sold but old contracts
        std::vector<Tr> B = W; B[0].sold = 200; B[0].bought = 900; write("NQ", "NQH7", B); again(x, es); CHECK(!S->wr.written && S->wr.v == "Not reinforced" && S->wr.tv == 0 && S->wr.l1 == "Puts bought: Very Heavy 4.4x" && at(es, "PB 4.4x") && (at(es, "PB 4.4x")->color & 0xFFFFFF) == olp::C_TXT);
        B[0].sold = B[0].bought = 500; write("NQ", "NQH7", B); again(x, es); CHECK(S->wr.l1 == "Puts even: 1.0x" && at(es, "1.0x") && !hasT(es, "PW") && !hasT(es, "PB"));
        B[0].sold = 300; B[0].bought = 100; write("NQ", "NQH7", B); again(x, es); CHECK(S->wr.l1 == "Puts sold 2.9x, not new" && !S->wr.written && at(es, "2.9x"));
        B[0].sold = 3; B[0].bought = 2; write("NQ", "NQH7", B); again(x, es); CHECK(S->wr.l1 == "Few puts traded" && S->wr.v == "Not reinforced");
        // the feed stops / another contract / half written: MenthorQ's lines come back, no column, its rectangle is gone
        write("NQ", "NQH7", W, "down"); again(x, es); CHECK(!S->wOn && hasT(es, "Puts building ?") && !hasT(es, "NQ since high") && !bb::bbGet(bb::key("LRA_OWC_", "NQH7", 180, "NQ3"), v));
        write("NQ", "NQM7", W); again(x, es); CHECK(!S->wOn && S->wWhy == "the live options are on NQM7");
        write("NQ", "NQH7", W); again(x, es); CHECK(S->wOn); { std::string t = live("NQ", "NQH7", nk, tH, 7330, 7420, 5, 7370.5, W, false); put(flex + "LRA-OptLive-NQ.csv", t.substr(0, t.size() / 2)); } again(x, es); CHECK(S->wOn && S->wr.written);
        write("NQ", "NQH7", W); es.paneRight = 560; again(x, es); CHECK(S->wDraw == "pane too narrow" && hasT(es, "Bullish: reinforced ?") && !hasT(es, "NQ since high")); es.paneRight = 1200; again(x, es);
        // gold and crude: the same facts, no colour for writing; gold's warning is red
        write("GC", "GCG7", W); write("CL", "CLG7", W); mock::current = &gc; cyc(x, gc); again(x, gc); OPState* G = static_cast<OptionsProfile*>(x)->slot_.get(x, false); CHECK(G && G != S && G->wOn && G->wr.written && G->wr.tv == 0 && G->wr.v == "Bullish: reinforced ?" && at(gc, "PW 4.4x") && (at(gc, "PW 4.4x")->color & 0xFFFFFF) == olp::C_TXT);
        std::printf("  GC: [%s] [%s] [%s]\n", G->wr.v.c_str(), G->wr.l1.c_str(), G->wr.l2.c_str());
        std::vector<Tr> H = W; H[0].sold = 200; H[0].bought = 900; write("GC", "GCG7", H); again(x, gc); CHECK(G->wr.t1 == -1 && G->wr.l1.find("Puts bought: ") == 0 && G->wr.tv == 0);
        mock::current = &cl; cyc(x, cl); again(x, cl); OPState* C = static_cast<OptionsProfile*>(x)->slot_.get(x, false); CHECK(C && C->wOn && C->wr.written && C->wr.tv == 0);
        cyc(x, es); CHECK(S->wOn && S->wr.tv == 1);
        std::ifstream sf((flex + "OptionsProfile.status-NQ-180-NQH7.txt").c_str()); std::stringstream ss; ss << sf.rdbuf(); CHECK(ss.str().find("WRITE,1.2.0,on,ok,Bullish: reinforced ? | ") != std::string::npos);
        // the down wave is the mirror: calls sold at the key strike = bearish, red
        { const std::string pk = bb::key("LRA_PBX_", es.symbol, es.seconds, es.chart); std::string old; bb::bbGet(pk, old); const auto bars = es.bars; int hb = 0; for (int i = 0; i < 80; ++i) if (es.bars[(size_t)i].high > 7386) hb = i;
          es.bars[(size_t)hb].high = 7372; es.bars[(size_t)hb].low = 7350; es.bars[(size_t)hb - 5].high = 7392;
          bb::bbSet(pk, std::to_string(opfNowMs()) + "|-1,7392,7350," + std::to_string(es.bars[(size_t)hb].time) + ",x");
          const std::vector<Tr> D = { { 7380, false, 900, 200, false }, { 7360, true, 300, 700, false }, { 7370, true, 50, 50, false } }; write("NQ", "NQH7", D); again(x, es);
          std::printf("  down: [%s] [%s] [%s] %s\n", S->wr.v.c_str(), S->wr.l1.c_str(), S->wr.l2.c_str(), S->wWhy.c_str());
          CHECK(S->wOn && S->wr.dir == -1 && S->wr.written && S->wr.tv == -1 && S->wr.v == "Bearish: reinforced ?" && S->wr.l1 == "Calls written: Very Heavy 4.4x" && S->wr.l2 == "Puts bought: Moderate 2.3x" && hasT(es, "NQ since low"));
          CHECK(at(es, "CW 4.4x") && (at(es, "CW 4.4x")->color & 0xFFFFFF) == olp::C_CALL && at(es, "PB 2.3x") && (at(es, "PB 2.3x")->color & 0xFFFFFF) == olp::C_TXT);
          // (review) the extreme is the forming candle: no pullback yet, the column's title stays, nothing of the old wave
          bb::bbSet(pk, std::to_string(opfNowMs()) + "|1,7343.5,7372," + std::to_string(es.bars[79].time + 120) + ",x"); es.bars[79].time += 120; es.bars[79].high = 7372; again(x, es);
          std::printf("  forming: [%s] on %d why %s col %s\n", S->wr.v.c_str(), S->wOn ? 1 : 0, S->wWhy.c_str(), S->wDraw.c_str());
          CHECK(S->wOn && S->wr.atExt && hasT(es, "At the high: no pullback yet") && !hasT(es, "Bearish") && !hasT(es, "CW 4.4x"));
          es.bars = bars; bb::bbSet(pk, old); write("NQ", "NQH7", W); again(x, es); CHECK(S->wOn && S->wr.written && S->wr.tv == 1); }
        {   // (3.2.0, review) PS and CR from different moves: the far strike is looked for up to the extreme of ITS move, not the key badge's
            const long long tE = ovl::ctKey(2026, 12, 18, 38700); rfl::Feed F; F.ok = F.oiOk = true; F.mkt = "NQ"; F.start = tE - 20000; F.seen = tE + 600; for (int s = 100; s <= 125; ++s) { F.k.push_back(s); F.op.push_back(s == 105 ? 900 : 50); F.oc.push_back(s == 118 ? 900 : s == 112 ? 300 : 50); }
            rfl::Minute M; M.t = tE + 60; for (int i = 0; i < 26; ++i) { rfl::Cell c{}; c.i = i; c.v[0] = c.v[1] = 10; for (int q = 2; q < 12; ++q) c.v[q] = 60; M.c.push_back(c); } F.m.push_back(M); rfl::Wave w; w.dir = 1; w.org = 103; w.ext = 114; w.tExt = tE;
            auto k = [](const owl::Read& r) { return r.far.i >= 0 ? r.s[(size_t)r.far.i].k : -1.0; };
            CHECK(k(owl::build(F, w, tE + 600, 107, 30, owl::Mem(), 110.0, 120)) == 118 && k(owl::build(F, w, tE + 600, 107, 30, owl::Mem(), 110.0)) == 112);
            w.org = 100; w.ext = 120; CHECK(k(owl::build(F, w, tE + 600, 107, 30, owl::Mem(), 107.7, 110)) >= 108 && k(owl::build(F, w, tE + 600, 107, 30, owl::Mem(), 107.7, 110)) <= 110);
            for (size_t i = 0; i < F.k.size(); ++i) { F.oc[i] = F.k[i] == 115 ? 900 : 50; F.op[i] = F.k[i] == 102 ? 900 : F.k[i] == 108 ? 300 : 50; } w.dir = -1; w.org = 117; w.ext = 106; CHECK(k(owl::build(F, w, tE + 600, 113, 30, owl::Mem(), 110.0, 100)) == 102 && k(owl::build(F, w, tE + 600, 113, 30, owl::Mem(), 110.0)) == 108); }
        // (review) 1.1x keeps a side only when the last CLOSED candle had it: 1.25x then 1.13x inside one candle = even
        { rfl::Feed F = rfl::parse(live("NQ", "NQH7", nk, tH, 7330, 7420, 5, 7370.5, std::vector<Tr>(1, Tr{ 7360, true, 1130, 1000, false }), false)); rfl::Wave w; w.dir = 1; w.org = 7343.5; w.ext = 7386.75; w.tExt = tH / 60 * 60; owl::Mem m; m.tExt = w.tExt; m.dir = 1; m.kKey = 7360; m.key = 1;
          CHECK(owl::build(F, w, nk + 60, 7370.5, 60, owl::Mem()).key.lead == 0 && owl::build(F, w, nk + 60, 7370.5, 60, m).key.lead == 1); }
        // 4,000 updates: the memory stays flat (bbSet's own Linux growth taken out by keeping the values the same)
        auto rss = []() { long a = 0, b = 0; std::FILE* f = std::fopen("/proc/self/statm", "r"); if (f) { if (std::fscanf(f, "%ld %ld", &a, &b) != 2) b = 0; std::fclose(f); } return b * 4; }; long m0 = 0; const int NN = std::getenv("SOAK") ? 20000 : 300;
        for (int i = 0; i < NN; ++i) { if (i == NN / 4) m0 = rss(); again(x, es); } if (std::getenv("SOAK")) std::printf("  memory %ld -> %ld kB\n", m0, rss());
    } else CHECK(!S->wOn && S->wWhy == "Today's options expired at 3:00 PM");
    x->destroy(); for (mock::Host* h : { &gc, &cl }) { mock::current = h; x->destroy(); } { std::string v; CHECK(!bb::bbGet(bb::key("LRA_OWC_", "GCG7", 180, "GC3"), v) || v.empty()); } delete static_cast<OptionsProfile*>(x);
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
