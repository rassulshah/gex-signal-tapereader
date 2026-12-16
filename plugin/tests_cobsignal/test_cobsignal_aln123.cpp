// test_cobsignal_aln122.cpp - (1.22.0, Rassul 2026-12-16 08:31 CT "cobs require the daily to be favorable": the CoB entry line and the Mub / Mdb follow the DAILY colour alone - Reader::showD; [4] below) lsCobSignal 1.20.0 / CobSignalLogic 1.18.0 / AlignRead 1.1.0 (Rassul 2026-12-15 20:13 CT "signals need to consistent
// with the rotations ... show only when consistent"): the entry line of a CoB out of sync is not drawn (fibLayoutIf), the other CoBs' lines still end
// at it; the post reader (aln::Reader) lsCobSignal judges its Mdb badges and entry lines by: no post yet = drawn as before, a post once read stays in
// force (stale, removed or garbled later), candles newer than the post's 3-hour candle hidden, in sync / out of sync / grey. SDK-free.
//   (in plugin\tests_cobsignal) g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. test_cobsignal_aln120.cpp -o ta && ./ta fib_eu_1105.csv
#include "CobSignalLogic.h"
#include "AlignRead.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>

static int passed = 0, failed = 0;
#define CHECK(c, t) do { if (c) ++passed; else { ++failed; std::cerr << "FAIL: " << t << " (line " << __LINE__ << ")\n"; } } while (0)

static std::vector<cobs::Bar> load(const char* path) {
    std::vector<cobs::Bar> B; std::ifstream f(path); std::string l;
    while (std::getline(f, l)) { if (l.empty() || l[0] == '#') continue;
        std::stringstream ss(l); std::string tok; std::vector<std::string> x; while (std::getline(ss, tok, ',')) x.push_back(tok);
        if (x.size() < 6) continue;
        cobs::Bar b; b.t = std::atoll(x[0].c_str()); b.o = std::atof(x[1].c_str()); b.h = std::atof(x[2].c_str()); b.l = std::atof(x[3].c_str()); b.c = std::atof(x[4].c_str()); b.v = std::atof(x[5].c_str());
        B.push_back(b); }
    return B;
}
static int at(const std::vector<cobs::Bar>& B, const char* hhmm) { const int h = std::atoi(hhmm), m = std::atoi(hhmm + 3);
    for (size_t i = 0; i < B.size(); ++i) { const long long s = (B[i].t % 86400 + 86400) % 86400; if (B[i].t / 86400 == B.back().t / 86400 && s == h * 3600 + m * 60) return (int)i; }
    return -1; }
static cobs::Engine eng(const std::vector<cobs::Bar>& B) { cobs::Engine E; E.setMarket("EU", 0.00005, 180);
    for (size_t i = 0; i < B.size(); ++i) { E.B.push_back(B[i]); const long days = (long)cobs::floorDiv(B[i].t, 86400); const int es = (int)(B[i].t - (long long)days * 86400);
        E.cls.push_back(svl::classify(days, es, E.perSec, E.openMin, E.closeMin)); }
    return E; }
static cobs::Mark cob(const std::vector<cobs::Bar>& B, int s, int e, int idx, int side) {
    cobs::Mark m; m.legStart = s; m.legEnd = e; m.idx = idx; m.side = side; m.t = B[(size_t)idx].t; m.show = true; m.zOk = m.zDone = true; return m; }
static bool same(const cobs::Prim& a, const cobs::Prim& b) { return a.line == b.line && a.x0 == b.x0 && a.x1 == b.x1 && a.y0 == b.y0 && a.y1 == b.y1 && a.col == b.col && a.text == b.text; }

int main(int argc, char** argv) {
    const std::vector<cobs::Bar> B = load(argc > 1 ? argv[1] : "fib_eu_1105.csv");
    CHECK(B.size() == 300, "EU fixture (" << B.size() << " bars)");
    const int i0 = at(B, "08:39"), i1 = at(B, "08:57"), ic = at(B, "09:00"), last = (int)B.size() - 1;
    const int j0 = ic + 3, j1 = ic + 8, jc = ic + 9;   // a second (test) CoB 27 minutes later: it ends the first CoB's entry line
    CHECK(i0 > 0 && i1 > i0 && ic == i1 + 1 && jc < last, "CoB bars found");
    cobs::View v; v.l = 0; v.t = 0; v.r = 3200; v.b = 800; v.first = 0; v.last = last;
    v.X = [](int j) { return 10.0 + j * 10.0; }; v.Y = [](double px) { return 400.0 - (px - 1.124) * 100000.0; }; v.textW = [](const std::string& s) { return (int)s.size() * 6; };
    // [1] fibLayoutIf: keep all = fibLayout; keep none = nothing; keep the first only = exactly the first's prims of the full layout (its line still ends at the second)
    {   cobs::Engine E = eng(B); E.marks.push_back(cob(B, i0, i1, ic, 1)); E.marks.push_back(cob(B, j0, j1, jc, 1));
        const std::vector<cobs::Prim> all = cobs::fibLayout(E, v), keepAll = cobs::fibLayoutIf(E, v, [](const cobs::Mark&) { return true; });
        bool eq = all.size() == keepAll.size(); for (size_t k = 0; eq && k < all.size(); ++k) eq = same(all[k], keepAll[k]);
        CHECK(!all.empty() && eq, "keep all = fibLayout (" << all.size() << " prims)");
        CHECK(cobs::fibLayoutIf(E, v, [](const cobs::Mark&) { return false; }).empty(), "keep none: no entry line");
        const std::vector<cobs::Prim> first = cobs::fibLayoutIf(E, v, [&](const cobs::Mark& m) { return m.idx == ic; }), second = cobs::fibLayoutIf(E, v, [&](const cobs::Mark& m) { return m.idx == jc; });
        CHECK(!first.empty() && !second.empty() && first.size() + second.size() == all.size(), "each CoB's own prims (" << first.size() << " + " << second.size() << ")");
        bool pre = first.size() <= all.size(); for (size_t k = 0; pre && k < first.size(); ++k) pre = same(first[k], all[k]);
        CHECK(pre, "the first CoB's entry line drawn exactly as with both shown (the hidden second still ends it)");
        cobs::Engine E1 = eng(B); E1.marks.push_back(cob(B, i0, i1, ic, 1)); const std::vector<cobs::Prim> alone = cobs::fibLayout(E1, v);
        int xa = -1, xf = -1; for (const cobs::Prim& p : alone) if (p.line) xa = p.x1; for (const cobs::Prim& p : first) if (p.line) xf = p.x1;
        CHECK(xf > 0 && xa >= xf, "the second CoB ends it (" << xf << ") - without it the line runs to " << xa);
    }
    // [2] the reader
    {   aln::Reader R; const long long tA = B[(size_t)ic].t;
        CHECK(R.show(tA, 1) && R.show(tA, -1), "no post yet: drawn as before (both ways)");
        aln::Tl T; T.ms = 5000; T.curS = aln::sess(tA); T.curK = aln::bkey(tA); T.dNow = 1; T.hNow = 1;
        const std::string post = aln::encode(T); R.read(&post, 6000);
        CHECK(R.ever && R.show(tA, 1) && !R.show(tA, -1), "D and 3H green: the bullish one only");
        CHECK(!R.show(tA + 3 * 3600, 1), "a candle newer than the post's 3-hour candle: hidden (unknown)");
        std::string bad = "garbled"; R.read(&bad, 7000); CHECK(R.show(tA, 1) && !R.show(tA, -1), "a garbled post later: the last one stays in force");
        R.read(nullptr, 8000); CHECK(R.show(tA, 1), "the post removed: the last one stays in force");
        R.read(&post, 5000LL + 300LL * 86400000LL); CHECK(R.ever && R.show(tA, 1), "a 300-day-old post still read (closed periods never change)");
        aln::Tl M = T; M.hNow = -1; const std::string pm = aln::encode(M); R.read(&pm, 9000); CHECK(!R.show(tA, 1) && !R.show(tA, -1), "mixed: none");
        aln::Tl G = T; G.dNow = 0; const std::string pg = aln::encode(G); R.read(&pg, 9000); CHECK(!R.show(tA, 1) && !R.show(tA, -1), "grey daily: none");
        aln::Tl Q = T; Q.curS = aln::sess(tA) + 1; Q.curK = Q.curS * 8 + 2; Q.dNow = -1; Q.hNow = -1; Q.D = { { aln::sess(tA) - 1, 1 } }; Q.H = { { aln::bkey(tA) - 1, 1 } };
        const std::string pq = aln::encode(Q); R.read(&pq, 9000);
        CHECK(R.show(tA, 1) && !R.show(tA, -1), "the next day red: this earlier candle still judged by the colours of its own time (green)");
        aln::Reader R2; R2.read(&pq, 1000); CHECK(!R2.ever && R2.show(tA, -1), "a post from a later clock (another process): not read");
    }
    // [3] the Mdb flag flip is restored (the host's pattern)
    {   std::vector<cobs::MdbMark> md(3); md[0].side = 1; md[1].side = -1; md[2].side = 1; md[2].show = false; for (auto& m : md) m.t = B[(size_t)ic].t;
        aln::Reader R; aln::Tl T; T.ms = 1; T.curS = aln::sess(md[0].t); T.curK = aln::bkey(md[0].t); T.dNow = -1; T.hNow = -1; const std::string p = aln::encode(T); R.read(&p, 2);
        std::vector<char> was; for (auto& m : md) { was.push_back(m.show ? 1 : 0); if (m.show && !R.show(m.t, m.side)) m.show = false; }
        CHECK(!md[0].show && md[1].show && !md[2].show, "red: the bearish Mdb only");
        for (size_t k = 0; k < md.size(); ++k) md[k].show = was[k] != 0;
        CHECK(md[0].show && md[1].show && !md[2].show, "the flags restored after the layout (the record is untouched)");
    }
    // [4] (1.22.0) the daily alone: D green / 3H red - the (bullish) CoBs' entry lines and the bullish Mub drawn (the 3-hour not asked); D red - the
    // bearish Mdb only; grey daily - none
    {   cobs::Engine E = eng(B); E.marks.push_back(cob(B, i0, i1, ic, 1)); E.marks.push_back(cob(B, j0, j1, jc, 1));
        aln::Reader R; aln::Tl T; T.ms = 1; T.curS = aln::sess(B[(size_t)jc].t); T.curK = aln::bkey(B[(size_t)jc].t); T.dNow = 1; T.hNow = -1; const std::string p = aln::encode(T); R.read(&p, 2);
        const std::vector<cobs::Prim> dOnly = cobs::fibLayoutIf(E, v, [&](const cobs::Mark& m) { return R.showD(m.t, m.side); }),
                                      all = cobs::fibLayout(E, v),
                                      both = cobs::fibLayoutIf(E, v, [&](const cobs::Mark& m) { return R.show(m.t, m.side); });
        bool eq = dOnly.size() == all.size(); for (size_t k = 0; eq && k < all.size(); ++k) eq = same(dOnly[k], all[k]);
        CHECK(!all.empty() && eq, "D green, 3H red: the bullish CoBs' lines drawn by the daily alone (" << dOnly.size() << " prims)");
        CHECK(both.empty(), "the daily + 3-hour rule would draw none");
        T.dNow = -1; T.hNow = 1; const std::string pr = aln::encode(T); R.read(&pr, 3);
        std::vector<cobs::MdbMark> md(2); md[0].side = -1; md[1].side = 1; for (auto& m : md) m.t = B[(size_t)jc].t;
        for (auto& m : md) if (m.show && !R.showD(m.t, m.side)) m.show = false;
        CHECK(md[0].show && !md[1].show, "the bearish Mdb shown, the bullish Mub not");
        aln::Tl G = T; G.dNow = 0; const std::string pg = aln::encode(G); R.read(&pg, 4);
        CHECK(cobs::fibLayoutIf(E, v, [&](const cobs::Mark& m) { return R.showD(m.t, m.side); }).empty(), "a grey daily: no CoB line");
    }
    // [5] (1.23.0, AlignRead 1.3.0) the override in the post: daily grey, a 3-minute close through yesterday's low at the 2nd CoB's candle - from there red:
    // the bearish Mdb at / after the flip shown, before it not
    {   aln::Tl T; T.ms = 1; T.curS = aln::sess(B[(size_t)jc].t); T.curK = aln::bkey(B[(size_t)jc].t); T.dNow = 0; T.hNow = 1;
        aln::Ov o; o.key = T.curS; o.t = B[(size_t)jc].t; o.col = -1; T.OD.push_back(o); const std::string p = aln::encode(T); aln::Reader R; R.read(&p, 2);
        CHECK(R.ever && R.showD(B[(size_t)jc].t, -1) && !R.showD(B[(size_t)ic].t, -1) && !R.showD(B[(size_t)jc].t, 1), "the override read from the post: bearish from the flip candle on, not before");
    }
    std::cout << "RESULT " << passed << " passed, " << failed << " failed\n";
    return failed ? 1 : 0;
}
