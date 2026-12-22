// t_ssn_host.cpp - lsSessionCandles 1.2.0 on the mock SDK: ES 3-minute Dec 1-16 (bar END times), its own pane 2000 x 400:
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
    chk(std::string(ssn::VERSION) == "1.5.0", "SessionCandlesLogic 1.5.0");
    const std::string root = "ssnhost_tmp"; std::filesystem::remove_all(root);
    for (const char* d : { "", "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "es3"; es.seconds = 180; es.tick = 0.25f; es.paneTop = 600; es.paneBottom = 1000; es.paneLeft = 0; es.paneRight = 2000; es.scaleLeft = 1940;   // (1.3.0) the mock scale rect 1940-2000
    { std::ifstream in("es3m_tail.txt"); long long t; double o, h, l, c, v;
      while (in >> t >> o >> h >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; es.bars.push_back(b); } }
    es.visFrom = -1; es.visTo = (int)es.bars.size() - 1;   // (1.3.1) first without visible candles from IRT: the 1.3.0 columns (the fallback)
    mock::current = &es; cppExtension* x = CreateExtension(); x->setup(); x->init();
    x->calc(0); es.draws.clear(); x->draw();
    // (1.3.0) IRT's axis: the mock maps prices as IRT would with the range scale() asks for (priceBase at the pane bottom, ppp pixels a point)
    auto axis = [&]() { double lo = 0, hi = 0; x->scale(std::max(0, es.visFrom), es.visTo, &lo, &hi); es.priceBase = (float)lo; es.ppp = (float)((es.paneBottom - es.paneTop) / (hi - lo)); };
    axis(); x->calc(0); es.draws.clear(); x->draw();
    SSNState* S = static_cast<SSNState*>(es.data);
    if (getenv("DRAWS")) { std::FILE* f = std::fopen(getenv("DRAWS"), "w"); for (const auto& d : es.draws) std::fprintf(f, "%s\t%d\t%d\t%d\t%d\t%06x\t%d\t%s\n", d.type.c_str(), d.x, d.y, d.r, d.b, (unsigned)d.color, d.fstyle, d.text.c_str()); std::fclose(f); }
    chk(S && S->keyed && S->intraday && !S->S.empty(), "keyed, intraday, sessions found: " + std::to_string(S ? S->S.size() : 0));
    chk(S && S->shown == 15, "the last 5 trading days = 15 sessions shown (" + std::to_string(S ? S->shown : -1) + ")");
    int candles = 0; for (const auto& d : es.draws) if (d.type == "box" && d.x < es.scaleLeft && (d.color == (COLOR)ssn::C_UP || d.color == (COLOR)ssn::C_DN)) ++candles;   // (1.3.0) not the last-price tag on the axis
    chk(candles == 30, "15 wicks + 15 bodies (" + std::to_string(candles) + ")");
    chk(has(es, "AL<PDL") && has(es, "LH>AH") && has(es, "DL<LL") && has(es, "DH>LH"), "Wed 12/16: AL<PDL, LH>AH, DL<LL, DH>LH");
    chk(has(es, "Wed 12/16") && has(es, "Mon 12/14") && has(es, "Asia") && has(es, "London") && has(es, "Day"), "names and the dates under the Day candles");
    chk(!has(es, "Stops") && has(es, "A") && has(es, "L") && has(es, "D"), "letters; no Stops (1.5.0: no book = no label)");
    chk(!has(es, "ONH") && !has(es, "ONL") && !has(es, "AL<PAL"), "no ONH / ONL, no prior-day London / Asia");
    // (20:52 "i had asked for a read to be on the session chart right ?") the Cob levels read at the top centre of the pane, over the candles
    {   const mock::Draw* box = nullptr; for (const auto& d : es.draws) if (d.type == "box" && d.border == (COLOR)ssn::C_EDGE) box = &d;
        const mock::Draw* hd = nullptr; for (const auto& d : es.draws) if (d.type == "text" && d.text == "Cob levels \xB7 ES \xB7 4:00 PM") hd = &d;
        chk(box && hd && has(es, "Above") && has(es, "Below") && has(es, "DH 7,058.50") && has(es, "DL 6,948.75"), "the read: Cob levels · ES · 4:00 PM / Above DH 7,058.50 / Below DL 6,948.75");
        int cl = INT_MAX, cr = INT_MIN, ctop = INT_MAX; for (const auto& d : es.draws) if (d.type == "box" && d.x < es.scaleLeft && (d.color == (COLOR)ssn::C_UP || d.color == (COLOR)ssn::C_DN)) { cl = std::min(cl, d.x); cr = std::max(cr, d.r); ctop = std::min(ctop, d.y); }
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
    chk(st.rfind("lsSessionCandles 1.5.0", 0) == 0 && st.find("S,Wed 12/16,Asia,") != std::string::npos && st.find("lo<PDL") != std::string::npos, "status file");
    chk(st.find("READ,4:00 PM,last 7041.00,above DH 7058.50,below DL 6948.75") != std::string::npos, "the read in the status: above DH 7058.50, below DL 6948.75");
    if (getenv("DUMP")) std::printf("%s", st.c_str());
    // (1.1.0 / 1.2.0) the liquidity at Above / Below from the Liquidity column's post (LRA_LQB_, 1.9.0: side, box low, lots, ratio, pulled, filled).
    // (1.2.0, Rassul 05:16 "the way you look for it now for levels liquidity") the level's own box and the boxes BEYOND it out to 0.2 ADR:
    // offers 40 at 7055 (5.0x - between price and DH: not counted), 40 at 7058 (DH's box, 3.4x, 60 filled), 20 at 7060 (1.2x), 10 at 7080 (4.5x);
    // bids 30 at 7000 (between price and DL: not counted), none resting at 6940 (80 pulled)
    {   const std::string key = bb::key("LRA_LQB_", "ESH7", 180, "es3");
        chk(S->book.why == "no Liquidity column 1.9.0+ on any chart of this symbol" && !has(es, "beyond the book"), "no column: the level only (" + S->book.why + ")");
        const std::string items = "0,7055,40,5.00,0,0;0,7058,40,3.40,0,60;0,7060,20,1.20,0,0;0,7080,10,4.50,0,0;1,7000,30,2.00,0,0;1,6940,0,2.50,80,0";
        bb::bbSet(key, std::to_string(ssnMs()) + "|1|6900|7110|6|" + items);
        S->bookMs = -100000; x->calc(0); es.draws.clear(); x->draw();
        const double adr = S->adr, w = 0.2 * adr; const int z1 = (int)std::floor(7058.5 + w), y0 = (int)std::floor(6948.75 - w);
        long long lots = 40; double big = 3.4; if (7060 <= z1) lots += 20; if (7080 <= z1) { lots += 10; big = 4.5; }
        char e[64]; std::snprintf(e, sizeof e, "%lld offers (%.1fx)?", lots, big);
        chk(adr > 30 && adr < 200, "ADR of the last 10 days " + std::to_string(adr));
        chk(S->book.ok && S->book.b.size() == 6 && has(es, e) && has(es, std::string(ssn::sizeWord(big)) + " "), std::string("Above: ") + ssn::sizeWord(big) + " " + e + " (the 5.0x box under DH not counted)");
        chk(has(es, "filled 60 (30 min)") && S->R.upL.filled == 60 && S->R.upL.pulled == 0, "Above: filled 60 (offers traded at DH's box)");
        chk(y0 <= 6940 && has(es, "no big bids") && has(es, "pulled 80 (10 min)") && S->R.dnL.st == 2 && S->R.dnL.lots == 0, "Below DL 6,948.75 (zone from " + std::to_string(y0) + "): no big bids, pulled 80 (the 30 bids at 7000 are between price and DL)");
        const mock::Draw* off = nullptr; const mock::Draw* fil = nullptr; for (const auto& d : es.draws) { if (d.type == "text" && d.text == e) off = &d; if (d.type == "text" && d.text == "filled 60 (30 min)") fil = &d; }
        chk(off && off->color == (COLOR)ssn::C_DN && fil && fil->color == (COLOR)ssn::C_TEXT, "offers in red, filled in the text colour");
        S->statusCk = -100000; x->calc(0); const std::string st2 = get(root + "/InvestorRT/rtx/lsFlexLevels/SessionCandles.status-ES-180.txt");
        char sl[128]; std::snprintf(sl, sizeof sl, "(%lld lots %.1fx %s, pulled 10 min 0, filled 30 min 60 filled)", lots, big, ssn::sizeWord(big));
        chk(st2.find("BOOK,live,6 boxes,from this chart,ADR ") != std::string::npos && st2.find(sl) != std::string::npos && st2.find("(0 lots 0.0x none resting, pulled 10 min 80, filled 30 min 0 pulled)") != std::string::npos, std::string("status: BOOK line, the liquidity in the READ line ") + sl);
        if (getenv("DUMP")) std::printf("%s", st2.c_str());
        // a stale post (over 15 s): nothing shown
        bb::bbSet(key, std::to_string(ssnMs() - 20000) + "|1|6900|7110|6|" + items); S->bookMs = -100000; x->calc(0); es.draws.clear(); x->draw();
        chk(!has(es, e) && !has(es, "no big bids") && !has(es, "pulled 80 (10 min)") && S->book.why == "stale", "a stale post: the levels only");
        // garbled posts are refused
        ssn::Book K; chk(!ssn::decBook(std::to_string(ssnMs()) + "|1|6981|7102|2|0,7055,40,1.00,0,0", ssnMs(), K) && K.why == "garbled", "a count that does not match: refused");
        chk(!ssn::decBook(std::to_string(ssnMs()) + "|1|6981|7102|1|2,7055,40,1.00,0,0", ssnMs(), K) && !ssn::decBook(std::to_string(ssnMs()) + "|0|6981|7102|0|", ssnMs(), K), "a bad side / box: refused");
        chk(!ssn::decBook(std::to_string(ssnMs()) + "|1|6981|7102|1|0,7055,40", ssnMs(), K) && K.why == "old Liquidity column (needs 1.9.0+)", "(1.2.0, review L8) a 1.8.0 post (3 fields a box): refused, named");
        chk(!ssn::decBook(std::to_string(ssnMs()) + "|1|6981|7102|2|0,7055,40,1,0,0;0,7056,x,1,0,0", ssnMs(), K) && K.b.empty() && K.why == "garbled", "(review L9) a refused post keeps no boxes");
        chk(!ssn::decBook(std::to_string(ssnMs()) + "|1|6981|7102|1|0,7055,40,1,0,0;0,7056,40,1,0,0", ssnMs(), K) && K.b.empty(), "(review L9) more boxes than announced: refused at once");
        chk(!ssn::decBook(std::to_string(ssnMs()) + "|1|6981|7102|1|0,7055,40,-1,0,0", ssnMs(), K) && !ssn::decBook(std::to_string(ssnMs()) + "|1|6981|7102|1|0,7055,40,1,0,0,9", ssnMs(), K)
            && !ssn::decBook(std::to_string(ssnMs()) + "|1|6981|7102|1|0,7055,40,nan,0,0", ssnMs(), K) && !ssn::decBook(std::to_string(ssnMs()) + "|1|6981|7102|1|0,7055,40,1,-5,0", ssnMs(), K), "(1.2.0) a negative / NaN ratio, a 7th field, negative pulled: refused");
        chk(ssn::decBook(std::to_string(ssnMs()) + "|1|6981|7102|0|", ssnMs(), K) && K.b.empty(), "an empty book is read");
        chk(!ssn::decBook("-9223372036854775807|1|6981|7102|0|", ssnMs(), K) && K.why == "stale", "(review 5) a negative stamp: refused");
        {   // an even book (10 lots and 1.0x a box both sides): 1.0x; a zone at the book's edge counts its boxes inside; beyond the book; the far side only
            ssn::Book E; E.ok = true; E.bs = 1; E.lo = 6981; E.hi = 7102; for (int p = 6981; p < 7102; ++p) { ssn::BookBox q; q.side = p >= 7041 ? 0 : 1; q.lo = p; q.lots = 10; q.ratio = 1.0; E.b.push_back(q); }
            const ssn::Liq a1 = ssn::liqAt(E, 7071.0, true, 50.0), a3 = ssn::liqAt(E, 7095.75, true, 50.0), b1 = ssn::liqAt(E, 7010.0, false, 50.0);
            chk(a1.st == 1 && a1.lots == 110 && a1.ratio == 1.0 && b1.st == 1 && b1.lots == 110 && b1.ratio == 1.0, "an even book: 1.0x, the level's box + 10 beyond (11 boxes x 10)");
            chk(a3.st == 1 && a3.lots == 70 && a3.ratio == 1.0 && std::string(ssn::sizeWord(a1.ratio)) == "Light", "a zone at the book's top edge: its 7 boxes inside");
            chk(ssn::liqAt(E, 7200.0, true, 50.0).st == 3 && ssn::liqAt(E, 6900.0, false, 50.0).st == 3, "a level wholly past the book: beyond the book");
            E.b[7071 - 6981].ratio = 3.6; E.b[7075 - 6981].ratio = 6.0; E.b[7075 - 6981].lots = 0; E.b[7065 - 6981].ratio = 9.0;
            const ssn::Liq a4 = ssn::liqAt(E, 7071.0, true, 50.0);
            chk(a4.st == 1 && a4.ratio == 3.6 && a4.lots == 100 && std::string(ssn::sizeWord(a4.ratio)) == "Heavy", "the biggest RESTING box beyond the level gives the word (a 6.0x box with nothing resting and a 9.0x box under the level do not)");
            chk(std::string(ssn::sizeWord(1.5)) == "Moderate" && std::string(ssn::sizeWord(3.0)) == "Heavy" && std::string(ssn::sizeWord(4.0)) == "Very Heavy", "the size words");
            {   ssn::Book T = E; for (auto& q2 : T.b) if (q2.side == 0) { q2.lots = 0; } T.b[7101 - 6981].lots = 0;
                const ssn::Liq e4 = ssn::liqAt(T, 7095.75, true, 50.0), e2 = ssn::liqAt(T, 7071.0, true, 50.0);
                chk(e4.st == 4 && e2.st == 2 && ssn::liqPieces(e4, true)[1].s == "no big offers to the book's edge", "(review L6) none resting and the zone runs past the book's edge: said so"); }
            {   ssn::Book T = E; for (auto& q2 : T.b) q2.ratio = 0.03; const ssn::Liq t1 = ssn::liqAt(T, 7071.0, true, 50.0); chk(t1.ratio == 0.1, "(review L5) a tiny ratio reads 0.1x, never 0.0x"); }
            ssn::Liq q; q.st = 1; q.lots = 50; q.pulled = 60; chk(ssn::liqState(q) == 1, "pulled 60 >= 50 resting: pulled");
            q.pulled = 40; chk(ssn::liqState(q) == 0, "pulled 40 < 50 resting: no state");
            q.filled = 40; chk(ssn::liqState(q) == 2, "filled 40 >= pulled 40: filled");
            q.filled = 10; q.pulled = 30; chk(ssn::liqState(q) == 2, "(review L3) some filled, more pulled but fewer than rest: filled (lvq's third branch)");
            q.ratio = 0; q.filled = 0; q.pulled = 0; const std::vector<ssn::Piece> pq = ssn::liqPieces(q, false);
            chk(pq.size() == 2 && pq[1].s == "50 bids" && pq[1].col == ssn::C_UP, "resting lots with no ratio yet (just reloaded): the lots only, no word"); }
        bb::bbSet(key, std::string()); }
    chk(!S->timeMode && S->place.find("columns") != std::string::npos, "no visible candles from IRT: the columns (" + S->place + ")");
    // ---- (1.3.1) on IRT's time axis: 8 px a candle, the last 200 candles in view (x = 50 + (bar - first in view) x 8), the right margin after them
    const int N = (int)es.bars.size(); es.visFrom = N - 200; es.visTo = N - 1; es.xFrom = es.visFrom; es.barW = 8; es.ppb = 8;
    es.draws.clear(); x->draw(); axis(); es.draws.clear(); x->draw();   // the first draw on the time axis; then IRT asks scale() for the candles in view
    if (getenv("DRAWS2")) { std::FILE* f = std::fopen(getenv("DRAWS2"), "w"); for (const auto& d : es.draws) std::fprintf(f, "%s\t%d\t%d\t%d\t%d\t%06x\t%d\t%s\n", d.type.c_str(), d.x, d.y, d.r, d.b, (unsigned)(d.type == "line" ? d.pen : d.color), d.fstyle, d.text.c_str()); std::fclose(f); }
    chk(S->timeMode && S->place.find("time axis, right margin 354 px") != std::string::npos, "the time axis: " + S->place);
    chk((es.flags & INSTRUMENT_SCALE) != 0 && (es.flags & NO_UI) != 0 && (es.flags & TRACK_MOUSE) != 0, "(1.3.2) INSTRUMENT_SCALE: the pane on the instrument's price scale (IRT's linked price line)");
    chk((es.xflags & DRAW_IN_SCALE) != 0, "(1.3.1) DRAW_IN_SCALE set as an EXTENDED flag (1.3.0 put it in setFlags: no tags in the axis)");
    auto bodyOf = [&](const ssn::Sess& s) { const mock::Draw* b = nullptr; const unsigned col = s.c >= s.o ? ssn::C_UP : ssn::C_DN; const int yo = (int)(es.paneBottom - (s.o - es.priceBase) * es.ppp), yc = (int)(es.paneBottom - (s.c - es.priceBase) * es.ppp);
        for (const auto& d : es.draws) if (d.type == "box" && d.color == (COLOR)col && d.x < es.scaleLeft && std::abs(d.y - std::min(yo, yc)) <= 1 && d.r - d.x > 4) b = &d;
        return b; };
    {   const ssn::Sess& ls = S->S.back(); long long b0 = 0, b1 = 0; ssnBarsOf(*S, ls, b0, b1);
        const int L = 50 + (int)(std::max<long long>(b0, es.visFrom) - es.visFrom) * 8 - 4 - (int)(std::max<long long>(0, es.visFrom - b0)) * 8, Rr = 50 + (int)(b1 - es.visFrom) * 8 + 4;
        const mock::Draw* b = bodyOf(ls); const int mid = (L + Rr) / 2, w = Rr - L, bw = std::max(2, w - std::min(12, (int)(w * 0.15)));
        const int w1 = b ? b->r - b->x : 0;
        chk(b && std::abs((b->x + b->r) / 2 - mid) <= 1 && std::abs((b->r - 1 - b->x) - bw) <= 2, "the newest session (" + std::string(ssn::kindName(ls.kind)) + ") spans its own candles to the last: body " + (b ? std::to_string(b->x) + "-" + std::to_string(b->r) : std::string("none")) + " vs span " + std::to_string(L) + "-" + std::to_string(Rr));
        // zoom out (4 px a candle): the same session half as wide, still ending at the last candle
        es.barW = 4; es.ppb = 4; axis(); es.draws.clear(); x->draw(); const mock::Draw* b2 = bodyOf(ls);
        const int R2 = 50 + (int)(b1 - es.visFrom) * 4 + 2; chk(w1 > 0 && b2 && b2->r <= R2 + 1 && b2->r >= R2 - 12 && (b2->r - b2->x) * 2 <= w1 + 14, "zoomed out: half as wide (" + (b2 ? std::to_string(b2->r - b2->x) : std::string("-")) + " px), ends at the last candle");
        es.barW = 8; es.ppb = 8; axis(); es.draws.clear(); x->draw(); }
    {   // scroll back 100 candles: the candles move right by 800 px, the newest one runs past the pane (clipped), no read
        const int k0 = es.visFrom, k1 = es.visTo; es.visFrom = k0 - 100; es.visTo = k1 - 100; es.xFrom = es.visFrom; axis(); es.draws.clear(); x->draw();
        bool clip = false; for (const auto& d : es.draws) if (d.type == "box" && (d.color == (COLOR)ssn::C_UP || d.color == (COLOR)ssn::C_DN) && d.r == es.paneRight + 1 && d.r - d.x > 4) clip = true;
        chk(!S->live && clip && !has(es, "Above"), "scrolled back 100 candles: the running session clipped at the pane's edge, no read");
        es.visFrom = k0; es.visTo = k1; es.xFrom = k0; axis(); es.draws.clear(); x->draw(); chk(S->live && has(es, "Above"), "back: live, the read"); }
    {   // zoomed far out (1 px a candle, 1,800 candles: about 4 days): every session in view drawn, no text over another or over a candle
        const int k0 = es.visFrom; es.visFrom = N - 1800; es.xFrom = es.visFrom; es.barW = 1; es.ppb = 1; axis(); es.draws.clear(); x->draw();
        int bodies = 0; for (const auto& d : es.draws) if (d.type == "box" && d.x < es.scaleLeft && (d.color == (COLOR)ssn::C_UP || d.color == (COLOR)ssn::C_DN) && d.r - d.x > 4) ++bodies;
        const std::vector<ssn::Sess> V = ssnInView(*S, S->S.size(), es.visFrom, es.visTo);
        std::vector<const mock::Draw*> T3; for (const auto& d : es.draws) if (d.type == "text") T3.push_back(&d);
        bool clr = true; for (size_t i = 0; i < T3.size(); ++i) for (size_t j = i + 1; j < T3.size(); ++j) { const auto* a2 = T3[i]; const auto* b2 = T3[j]; if (a2->x < b2->r - 2 && b2->x < a2->r - 2 && a2->b - 12 < b2->b && b2->b - 12 < a2->b) { clr = false; std::printf("  overlap '%s' / '%s'\n", a2->text.c_str(), b2->text.c_str()); } }
        bool over = false; for (const auto* t : T3) { if (t->color == (COLOR)ssn::C_WHITE) continue; for (const auto& d : es.draws) if (d.type == "box" && (d.color == (COLOR)ssn::C_UP || d.color == (COLOR)ssn::C_DN) && d.x < es.scaleLeft && t->x < d.r && d.x < t->r - 2 && t->b - 12 < d.b && d.y < t->b) { over = true; std::printf("  '%s' over a candle %d-%d\n", t->text.c_str(), d.x, d.r); } }
        chk(bodies == (int)V.size() && V.size() >= 10 && clr && !over, "1 px a candle: " + std::to_string(bodies) + " candles (" + std::to_string(V.size()) + " sessions in view), no text over another or over a candle (" + std::to_string(T3.size()) + " texts)");
        es.visFrom = k0; es.xFrom = k0; es.barW = 8; es.ppb = 8; axis(); es.draws.clear(); x->draw(); }
    // ---- (1.3.0) like a chart: IRT's axis, the last price on it, the crosshair, scrolling back, the zones
    {   chk(es.mmHi > es.mmLo && es.mmLo > 6000, "setMinMaxDrawPrice: the axis' autoscale fits the candles (" + std::to_string(es.mmLo) + " - " + std::to_string(es.mmHi) + ")");
        bool noOwn = true; for (const auto& d : es.draws) if (d.type == "text" && d.x < 60 && d.text.find(',') != std::string::npos && d.text.find('.') == std::string::npos) noOwn = false;
        chk(noOwn, "no price labels of its own (IRT's axis carries them)");
        // the candles follow the axis: squeeze it (half the pixels a point) and the newest candle's wick moves to the new place
        const ssn::Sess& ls = S->S.back(); auto wickTop = [&]() { int y = INT_MAX; for (const auto& d : es.draws) if (d.type == "box" && (d.color == (COLOR)ssn::C_UP || d.color == (COLOR)ssn::C_DN) && d.r - d.x <= 4) y = std::min(y, d.y); return y; };
        const int want1 = (int)(es.paneBottom - (ls.h - es.priceBase) * es.ppp); bool at1 = false; for (const auto& d : es.draws) if (d.type == "box" && d.r - d.x <= 4 && std::abs(d.y - want1) <= 1) at1 = true;
        chk(at1, "a wick top sits where IRT's axis puts its high");
        const float keepP = es.ppp; es.ppp = keepP / 2; es.draws.clear(); x->draw(); const int want2 = (int)(es.paneBottom - (ls.h - es.priceBase) * es.ppp); bool at2 = false;
        for (const auto& d : es.draws) if (d.type == "box" && d.r - d.x <= 4 && std::abs(d.y - want2) <= 1) at2 = true;
        chk(at2 && wickTop() > want1 - 2, "the axis squeezed: the candles follow it"); es.ppp = keepP; es.draws.clear(); x->draw();
        // the last price on the axis, in the newest candle's colour
        const std::string lp = ssn::px(S->all.back().c, 2); const mock::Draw* tg = nullptr; for (const auto& d : es.draws) if (d.type == "text" && d.text == lp && d.x >= es.scaleLeft) tg = &d;
        bool tagBox = false; for (const auto& d : es.draws) if (d.type == "box" && d.x >= es.scaleLeft && (d.color == (COLOR)ssn::C_UP || d.color == (COLOR)ssn::C_DN)) tagBox = true;
        chk(tg && tagBox, "the last price " + lp + " on the axis");
        bool lastLine = false; const int yl = (int)(es.paneBottom - (S->all.back().c - es.priceBase) * es.ppp); for (size_t i = 1; i < es.draws.size(); ++i) if (es.draws[i].type == "line" && es.draws[i - 1].type == "move" && std::abs(es.draws[i].y - yl) <= 1 && es.draws[i].x == es.paneRight) lastLine = true;
        chk(lastLine, "a thin line at the last price to the axis");
        // the crosshair: a mouse move redraws; a line at the mouse with its price on the axis, a line down, the candle under it highlighted
        const int inv0 = es.invalidates; RTX_EVENT ev; std::memset(&ev, 0, sizeof ev); ev.type = E_MOUSE_MOVE; ev.v.mouse.h = 300; ev.v.mouse.v = 800; ev.v.mouse.price = 7000.0f;
        chk(static_cast<SSN_CLASS*>(x)->mouse(&ev) == RTX_FAIL && es.invalidates == inv0 + 1, "a mouse move: a redraw asked, the event not used up (scroll / drag stay IRT's)");
        es.draws.clear(); x->draw(); bool h = false, vline = false, band = false;
        for (size_t i = 1; i < es.draws.size(); ++i) if (es.draws[i].type == "line" && es.draws[i - 1].type == "move") { if (es.draws[i].y == 800 && es.draws[i - 1].y == 800 && es.draws[i - 1].x == es.paneLeft) h = true; if (es.draws[i].x == 300 && es.draws[i - 1].x == 300) vline = true; }
        for (const auto& d : es.draws) if (d.type == "box" && d.color == (COLOR)ssn::mix(ssn::C_MUT, ssn::C_BACK, 0.16) && d.x <= 300 && d.r >= 300 && d.y == es.paneTop) band = true;
        chk(h && vline && band && has(es, "7,000.00"), "crosshair: a line at the mouse, its price 7,000.00 on the axis, a line down, the candle under it highlighted");
        ev.type = E_MOUSE_SCROLL; chk(static_cast<SSN_CLASS*>(x)->mouse(&ev) == RTX_FAIL, "a wheel event is left to IRT");
        S->msMs -= 5000; es.draws.clear(); x->draw(); chk(!has(es, "7,000.00"), "no mouse for 1.5 s: no crosshair");
        {   // (1.3.3, Rassul 2026-12-18 06:40 CT "i dont see the horizontal line showing me the price on the session chart") the price under the mouse
            // on Price Wave's chart (LRA_XHP_ES): a line at it across the pane, its price on the axis; gone when older than 1.5 s
            bb::bbSet("LRA_XHP_ES", std::to_string(ssnMs()) + "|6987.25"); es.draws.clear(); x->draw();
            const int yx = (int)(es.paneBottom - (6987.25 - es.priceBase) * es.ppp); bool hl = false;
            for (size_t i = 1; i < es.draws.size(); ++i) if (es.draws[i].type == "line" && es.draws[i - 1].type == "move" && std::abs(es.draws[i].y - yx) <= 1 && std::abs(es.draws[i - 1].y - yx) <= 1 && es.draws[i - 1].x == es.paneLeft && es.draws[i].x == es.paneRight) hl = true;
            chk(S->xhOk && hl && has(es, "6,987.25"), "(1.3.3) Price Wave's mouse price: a line across the pane at 6,987.25 and the price on the axis");
            bb::bbSet("LRA_XHP_ES", std::to_string(ssnMs() - 2000) + "|6987.25"); es.draws.clear(); x->draw(); chk(!S->xhOk && !has(es, "6,987.25"), "(1.3.3) older than 1.5 s: gone");
            bb::bbSet("LRA_XHP_NQ", std::to_string(ssnMs()) + "|21000"); es.draws.clear(); x->draw(); chk(!S->xhOk, "(1.3.3) another market's mouse price: not drawn");
            {   // (1.3.4) the session chart in its own window: calc (every tick) redraws it when Price Wave posts a new mouse price; once more when the line expires
                S->xhPollMs = -100000; const int i0 = es.invalidates; bb::bbSet("LRA_XHP_ES", std::to_string(ssnMs()) + "|6990"); x->calc(0);
                chk(es.invalidates == i0 + 1, "(1.3.4) a new mouse price: this chart redraws");
                S->xhPollMs = -100000; x->calc(0); chk(es.invalidates == i0 + 1, "(1.3.4) the same post: no second redraw");
                es.draws.clear(); x->draw(); chk(S->xhOk, "(1.3.4) drawn");
                bb::bbSet("LRA_XHP_ES", std::to_string(ssnMs() - 3000) + "|6990"); S->xhSeen = ssnMs() - 3000; S->xhPollMs = -100000; x->calc(0);
                chk(es.invalidates == i0 + 2, "(1.3.4) the line older than 1.5 s: one redraw to clear it");
                es.draws.clear(); x->draw(); S->xhPollMs = -100000; x->calc(0); chk(!S->xhOk && es.invalidates == i0 + 2, "(1.3.4) cleared: no more redraws"); }
            bb::bbSet("LRA_XHP_ES", std::string()); }
        // scrolled back to Tue 12/15 4:00 PM: the sessions that had started by then, no read, no zones
        const int keepTo = es.visTo; int k15 = -1; for (size_t i = 0; i < S->B.size(); ++i) if (S->B[i].t % 86400 == 16 * 3600 && S->B[i].t / 86400 == 1797292800LL / 86400) k15 = S->off + (int)i;   // Tue 12/15 4:00 PM
        if (k15 >= 0) { const int keepFrom = es.visFrom; es.visTo = k15; es.visFrom = k15 - 199; es.xFrom = es.visFrom; axis(); es.draws.clear(); x->draw();
            chk(!S->live && S->shownS < (int)S->S.size() && !has(es, "Above") && !has(es, "Cob levels \xB7 ES \xB7 4:00 PM"), "scrolled back: older sessions (" + std::to_string(S->shownS) + " of " + std::to_string(S->S.size()) + "), no read");
            es.visTo = keepTo; es.visFrom = keepFrom; es.xFrom = keepFrom; axis(); es.draws.clear(); x->draw(); chk(S->live && has(es, "Above"), "back at the newest candle: live, the read again"); }
        else chk(false, "a 4:00 PM candle to scroll to"); }
    // ---- (1.3.0) the read levels' liquidity zones: the post of 1.2.0's test (offers 7058 3.4x 60 filled ... ; bids none at 6940, 80 pulled)
    {   const std::string key = bb::key("LRA_LQB_", "ESH7", 180, "es3");
        bb::bbSet(key, std::to_string(ssnMs()) + "|1|6900|7110|6|0,7055,40,5.00,0,0;0,7058,40,3.40,0,60;0,7060,20,1.20,0,0;0,7080,10,4.50,0,0;1,7000,30,2.00,0,0;1,6940,0,2.50,80,0");
        S->bookMs = -100000; x->calc(0); axis(); es.draws.clear(); x->draw();
        const ssn::Liq& U = S->R.upL; const unsigned fillU = ssn::mix(ssn::C_DN, ssn::C_BACK, ssn::wordShade(U.ratio));
        bool zone = false, wall = false, lvl = false; const int yLvl = (int)(es.paneBottom - (7058.5 - es.priceBase) * es.ppp), yWall = (int)(es.paneBottom - (U.wall - es.priceBase) * es.ppp);
        for (const auto& d : es.draws) { if (d.type == "box" && d.color == (COLOR)fillU) zone = true; if (d.type == "box" && d.color == (COLOR)ssn::C_DN && std::abs(d.y - (yWall - 1)) <= 1 && d.r - d.x > 50) wall = true; }
        for (size_t i = 1; i < es.draws.size(); ++i) if (es.draws[i].type == "line" && es.draws[i].pen == (COLOR)ssn::C_STOPS && std::abs(es.draws[i].y - yLvl) <= 1) lvl = true;
        char l1[96]; std::snprintf(l1, sizeof l1, "%s %lld offers %.1fx?", ssn::sizeWord(U.ratio), U.lots, U.ratio);
        std::printf("  zone %d wall %d level line %d\n", (int)zone, (int)wall, (int)lvl);
        chk(zone && wall && lvl && has(es, l1) && std::fabs(U.wall - 7080.5) < 1e-9, std::string("DH's zone: amber level line, the shaded band, the wall bar at the biggest resting box (7,080: 4.5x) ") + std::to_string(U.wall) + ", label '" + l1 + "'");
        chk(has(es, "no big bids") && has(es, "pulled 80 (10 min)"), "DL's zone: outlined (none resting), 'no big bids' / 'pulled 80 (10 min)'");
        // nothing over another text with the zones drawn
        std::vector<const mock::Draw*> T2; for (const auto& d : es.draws) if (d.type == "text") T2.push_back(&d);
        bool clr = true; for (size_t i = 0; i < T2.size(); ++i) for (size_t j = i + 1; j < T2.size(); ++j) { const auto* a2 = T2[i]; const auto* b2 = T2[j]; if (a2->x < b2->r - 2 && b2->x < a2->r - 2 && a2->b - 12 < b2->b && b2->b - 12 < a2->b) { clr = false; std::printf("  overlap '%s' / '%s'\n", a2->text.c_str(), b2->text.c_str()); } }
        chk(clr, "the zone labels clear of every other text");
        bb::bbSet(key, std::string()); S->bookMs = -100000; x->calc(0); es.draws.clear(); x->draw(); }
    // a 3-hour chart: nothing but the note
    { mock::Host h3 = es; h3.chart = "es3h"; h3.seconds = 10800; h3.data = nullptr; mock::current = &h3; cppExtension* y = CreateExtension(); y->calc(0); h3.draws.clear(); y->draw();
      chk(has(h3, "Session Candles: add it to a 3-minute chart"), "a 3-hour chart: the note only"); y->destroy(); delete static_cast<SSN_CLASS*>(y); }
    // repeat calcs: no growth, the same drawing
    mock::current = &es; const size_t nd = es.draws.size(); for (int i = 0; i < 5; ++i) x->calc(0); es.draws.clear(); x->draw(); chk(es.draws.size() == nd, "the same drawing after more calcs");
    x->destroy(); delete static_cast<SSN_CLASS*>(x);
    std::printf("t_ssn_host: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
