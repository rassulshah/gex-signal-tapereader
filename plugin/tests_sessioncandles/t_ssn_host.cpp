// t_ssn_host.cpp - lsSessionCandles 1.0.0 on the mock SDK: ES 3-minute Dec 1-16 (bar END times), its own pane 2000 x 400:
// the last 5 trading days drawn (15 sessions), the labels of his mockup (Wed 12/16: Asia "AL<PDL", London "LH>AH", Day "DL<LL" and "DH>LH"),
// Stops, the dates under the Day candles, no text over another text, everything inside the pane, the status file, scale() = the drawn range.
// g++ -std=c++17 -DLSPERF_FAKE -DHB_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-unknown-pragmas -Wno-delete-non-virtual-dtor
//     -I../tests_liqprofile/mock -I.. t_ssn_host.cpp   (the mock SDK of the Liquidity column tests); run from tests_sessioncandles
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SessionCandles.cpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <filesystem>
#include <climits>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static bool has(const mock::Host& h, const std::string& t) { for (const auto& d : h.draws) if (d.type == "text" && d.text == t) return true; return false; }
static std::string get(const std::string& p) { std::ifstream f(p); std::stringstream s; s << f.rdbuf(); return s.str(); }
int main() {
    chk(std::string(ssn::VERSION) == "1.1.0", "SessionCandlesLogic 1.1.0");
    const std::string root = "ssnhost_tmp"; std::filesystem::remove_all(root);
    for (const char* d : { "", "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "es3"; es.seconds = 180; es.tick = 0.25f; es.paneTop = 600; es.paneBottom = 1000; es.paneLeft = 0; es.paneRight = 2000;
    { std::ifstream in("es3m_tail.txt"); long long t; double o, h, l, c, v;
      while (in >> t >> o >> h >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; es.bars.push_back(b); } }
    es.visFrom = (int)es.bars.size() - 200; es.visTo = (int)es.bars.size() - 1;
    mock::current = &es; cppExtension* x = CreateExtension(); x->setup(); x->init();
    x->calc(0); es.draws.clear(); x->draw(); x->calc(0); es.draws.clear(); x->draw();
    SSNState* S = static_cast<SSNState*>(es.data);
    if (getenv("DRAWS")) { std::FILE* f = std::fopen(getenv("DRAWS"), "w"); for (const auto& d : es.draws) std::fprintf(f, "%s\t%d\t%d\t%d\t%d\t%06x\t%d\t%s\n", d.type.c_str(), d.x, d.y, d.r, d.b, (unsigned)d.color, d.fstyle, d.text.c_str()); std::fclose(f); }
    chk(S && S->keyed && S->intraday && !S->S.empty(), "keyed, intraday, sessions found: " + std::to_string(S ? S->S.size() : 0));
    chk(S && S->shown == 15, "the last 5 trading days = 15 sessions shown (" + std::to_string(S ? S->shown : -1) + ")");
    int candles = 0; for (const auto& d : es.draws) if (d.type == "box" && (d.color == (COLOR)ssn::C_UP || d.color == (COLOR)ssn::C_DN)) ++candles;
    chk(candles == 30, "15 wicks + 15 bodies (" + std::to_string(candles) + ")");
    chk(has(es, "AL<PDL") && has(es, "LH>AH") && has(es, "DL<LL") && has(es, "DH>LH"), "Wed 12/16: AL<PDL, LH>AH, DL<LL, DH>LH");
    chk(has(es, "Wed 12/16") && has(es, "Mon 12/14") && has(es, "Asia") && has(es, "London") && has(es, "Day"), "names and the dates under the Day candles");
    chk(has(es, "Stops") && has(es, "A") && has(es, "L") && has(es, "D"), "letters and Stops");
    chk(!has(es, "ONH") && !has(es, "ONL") && !has(es, "AL<PAL"), "no ONH / ONL, no prior-day London / Asia");
    // (20:52 "i had asked for a read to be on the session chart right ?") the Cob levels read at the top centre of the pane, over the candles
    {   const mock::Draw* box = nullptr; for (const auto& d : es.draws) if (d.type == "box" && d.border == (COLOR)ssn::C_EDGE) box = &d;
        const mock::Draw* hd = nullptr; for (const auto& d : es.draws) if (d.type == "text" && d.text == "Cob levels \xB7 ES \xB7 4:00 PM") hd = &d;
        chk(box && hd && has(es, "Above") && has(es, "Below") && has(es, "DH 7,058.50") && has(es, "DL 6,948.75"), "the read: Cob levels · ES · 4:00 PM / Above DH 7,058.50 / Below DL 6,948.75");
        int cl = INT_MAX, cr = INT_MIN, ctop = INT_MAX; for (const auto& d : es.draws) if (d.type == "box" && (d.color == (COLOR)ssn::C_UP || d.color == (COLOR)ssn::C_DN)) { cl = std::min(cl, d.x); cr = std::max(cr, d.r); ctop = std::min(ctop, d.y); }
        if (box) { chk(std::abs((box->x + box->r) / 2 - (cl + cr) / 2) <= 45 && box->y <= es.paneTop + 4, "top centre over the candles (" + std::to_string((box->x + box->r) / 2) + " vs " + std::to_string((cl + cr) / 2) + ")");
            bool under = true; for (const auto& d : es.draws) { if (&d == box) continue; const bool inBox = d.x >= box->x && d.r <= box->r + 2 && d.y >= box->y && d.b <= box->b; if (inBox) continue;
                if (d.x < box->r && box->x < d.r && d.y < box->b && box->y < d.b) { under = false; std::printf("  under the box: %s '%s' %d,%d-%d,%d\n", d.type.c_str(), d.text.c_str(), d.x, d.y, d.r, d.b); } }
            chk(under && ctop > box->b, "nothing of the candles or their labels under the read box"); } }
    // no text over another text; every text inside the pane
    std::vector<const mock::Draw*> T; for (const auto& d : es.draws) if (d.type == "text") T.push_back(&d);
    bool in = true, clear = true; for (const auto* a : T) { if (a->y < es.paneTop || a->b > es.paneBottom || a->x < es.paneLeft || a->r > es.paneRight + 2) in = false; }
    for (size_t i = 0; i < T.size(); ++i) for (size_t j = i + 1; j < T.size(); ++j) { const auto* a = T[i]; const auto* b = T[j];
        const int aw = a->r - 2, bw = b->r - 2; // drawText rect right = x1 + 2
        const int ax0 = a->x, ax1 = aw, bx0 = b->x, bx1 = bw;         if (ax0 < bx1 && bx0 < ax1 && a->b - 12 < b->b && b->b - 12 < a->b) { clear = false; std::printf("  overlap '%s' (%d-%d, b %d) / '%s' (%d-%d, b %d)\n", a->text.c_str(), ax0, ax1, a->b, b->text.c_str(), bx0, bx1, b->b); } }
    chk(in, "every text inside the pane");
    chk(clear, "no text over another text (" + std::to_string(T.size()) + " texts)");
    // scale() = the drawn range: the highest high sits under the pane top by the label room
    double lo = 0, hi = 0; x->scale(0, 0, &lo, &hi); chk(hi > lo && lo > 6000 && hi < 8000, "scale " + std::to_string(lo) + " - " + std::to_string(hi));
    // the status file
    S->statusCk = -100000; x->calc(0);
    const std::string st = get(root + "/InvestorRT/rtx/lsFlexLevels/SessionCandles.status-ES-180.txt");
    chk(st.rfind("lsSessionCandles 1.1.0", 0) == 0 && st.find("S,Wed 12/16,Asia,") != std::string::npos && st.find("lo<PDL") != std::string::npos, "status file");
    chk(st.find("READ,4:00 PM,last 7041.00,above DH 7058.50,below DL 6948.75") != std::string::npos, "the read in the status: above DH 7058.50, below DL 6948.75");
    if (getenv("DUMP")) std::printf("%s", st.c_str());
    // (1.1.0) the liquidity at Above / Below from the Liquidity column's post (LRA_LQB_): offers 40 at 7055, 20 at 7060, 10 at 7080; bids 30 at 7000
    {   const std::string key = bb::key("LRA_LQB_", "ESH7", 180, "es3");
        chk(S->book.why == "no Liquidity column 1.8.0+ on this chart" && !has(es, "beyond the book"), "no column: the level only (" + S->book.why + ")");
        bb::bbSet(key, std::to_string(ssnMs()) + "|1|6981|7102|4|0,7055,40;0,7060,20;0,7080,10;1,7000,30");
        S->bookMs = -100000; x->calc(0); es.draws.clear(); x->draw();
        // expected, worked out by hand on the 1-point grid: offers rest above the last 7041 -> their boxes 7041 .. 7101 (61); the zone 7058.5 +- 0.2 ADR
        // cut at 7041 and at the book's top 7102, in whole boxes; the ratio = the zone's lots / (the side's lots / 61 x the zone's boxes), to 0.1
        const double adr = S->adr, w = 0.2 * adr; const double zl = std::max(7058.5 - w, 7041.0), zh = std::min(7058.5 + w, 7102.0);
        const int zb0 = (int)std::floor(zl), zb1 = (int)std::ceil(zh) - 1; long long z = 0;
        for (int p : { 7055, 7060, 7080 }) if (p >= zb0 && p <= zb1) z += p == 7055 ? 40 : p == 7060 ? 20 : 10;
        const double avg = 70.0 * (zb1 - zb0 + 1) / 61.0, r = std::round(z / avg * 10.0) / 10.0;
        char e[64]; std::snprintf(e, sizeof e, "%lld offers (%.1fx)?", z, r);
        chk(adr > 30 && adr < 200, "ADR of the last 10 days " + std::to_string(adr));
        chk(S->book.ok && has(es, e) && has(es, std::string(ssn::sizeWord(r)) + " "), std::string("Above: ") + ssn::sizeWord(r) + " " + e);
        const bool beyond = 6948.75 + w < 6981.0; const std::string bel = beyond ? "beyond the book" : "no big bids";   // bids only at 7000, above the zone
        chk(has(es, bel), "Below DL 6,948.75 (zone to " + std::to_string(6948.75 + w) + "): " + bel);
        const mock::Draw* off = nullptr; for (const auto& d : es.draws) if (d.type == "text" && d.text == e) off = &d;
        chk(off && off->color == (COLOR)ssn::C_DN, "offers in red");
        // the box still clear of the candles; nothing over another text
        S->statusCk = -100000; x->calc(0); const std::string st2 = get(root + "/InvestorRT/rtx/lsFlexLevels/SessionCandles.status-ES-180.txt");
        chk(st2.find("BOOK,live,4 boxes,ADR ") != std::string::npos && st2.find(beyond ? "(beyond the book)" : "(none in reach)") != std::string::npos && st2.find(" lots ") != std::string::npos, "status: BOOK line, the liquidity in the READ line");
        // a stale post (over 15 s): nothing shown
        bb::bbSet(key, std::to_string(ssnMs() - 20000) + "|1|6981|7102|4|0,7055,40;0,7060,20;0,7080,10;1,7000,30"); S->bookMs = -100000; x->calc(0); es.draws.clear(); x->draw();
        chk(!has(es, e) && !has(es, bel) && S->book.why == "stale", "a stale post: the levels only");
        // garbled posts are refused
        ssn::Book K; chk(!ssn::decBook(std::to_string(ssnMs()) + "|1|6981|7102|2|0,7055,40", ssnMs(), K) && K.why == "garbled", "a count that does not match: refused");
        chk(!ssn::decBook(std::to_string(ssnMs()) + "|1|6981|7102|1|2,7055,40", ssnMs(), K) && !ssn::decBook(std::to_string(ssnMs()) + "|0|6981|7102|0|", ssnMs(), K), "a bad side / box: refused");
        chk(ssn::decBook(std::to_string(ssnMs()) + "|1|6981|7102|0|", ssnMs(), K) && K.b.empty(), "an empty book is read");
        chk(!ssn::decBook("-9223372036854775807|1|6981|7102|0|", ssnMs(), K) && K.why == "stale", "(review 5) a negative stamp: refused");
        {   // (review 1 / 2) an even book (10 lots a box both sides): about 1.0x, never Moderate; a zone at the book's edge is not inflated
            ssn::Book E; E.ok = true; E.bs = 1; E.lo = 6981; E.hi = 7102; for (int p = 6981; p < 7102; ++p) { ssn::BookBox q; q.side = p >= 7041 ? 0 : 1; q.lo = p; q.lots = 10; E.b.push_back(q); }
            const ssn::Liq a1 = ssn::liqAt(E, 7071.0, true, 50.0, 7041.0), a2 = ssn::liqAt(E, 7045.0, true, 50.0, 7041.0), a3 = ssn::liqAt(E, 7110.75, true, 50.0, 7041.0), b1 = ssn::liqAt(E, 7010.0, false, 50.0, 7041.0);
            chk(a1.st == 1 && a1.ratio == 1.0 && a2.st == 1 && a2.ratio == 1.0 && b1.st == 1 && b1.ratio == 1.0, "an even book: 1.0x above, near price and below");
            chk(a3.st == 1 && a3.ratio == 1.0 && std::string(ssn::sizeWord(a1.ratio)) == "Light", "a zone at the book's top edge: 1.0x (whole boxes)");
            chk(ssn::liqAt(E, 7200.0, true, 50.0, 7041.0).st == 3 && ssn::liqAt(E, 6900.0, false, 50.0, 7041.0).st == 3, "a level wholly past the book: beyond the book");
            chk(std::string(ssn::sizeWord(1.5)) == "Moderate" && std::string(ssn::sizeWord(3.0)) == "Heavy" && std::string(ssn::sizeWord(4.0)) == "Very Heavy", "the size words"); }
        bb::bbSet(key, std::string()); }
    // a 3-hour chart: nothing but the note
    { mock::Host h3 = es; h3.chart = "es3h"; h3.seconds = 10800; h3.data = nullptr; mock::current = &h3; cppExtension* y = CreateExtension(); y->calc(0); h3.draws.clear(); y->draw();
      chk(has(h3, "Session Candles: add it to a 3-minute chart"), "a 3-hour chart: the note only"); y->destroy(); delete static_cast<SSN_CLASS*>(y); }
    // repeat calcs: no growth, the same drawing
    mock::current = &es; const size_t nd = es.draws.size(); for (int i = 0; i < 5; ++i) x->calc(0); es.draws.clear(); x->draw(); chk(es.draws.size() == nd, "the same drawing after more calcs");
    x->destroy(); delete static_cast<SSN_CLASS*>(x);
    std::printf("t_ssn_host: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
