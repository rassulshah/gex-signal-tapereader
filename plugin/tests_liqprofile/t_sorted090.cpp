// lsIRTReader 0.9.0: a ladder whose slots are out of price order (gold 2026-12-27) is put in order for the opening book; and the tracker refuses a ladder that does not hold the big orders known by name
// g++ -std=c++17 -fsanitize=address,undefined -I.. t_sorted090.cpp
#include "../IRTReaderLogic.h"
#include "../LiqProfileLogic.h"
#include <cstdio>
#include <random>
static int ok = 0, bad = 0;
static void ck(bool c, const char* w) { if (c) ++ok; else { ++bad; std::printf("FAIL %s\n", w); } }
int main() {
    const double tk = 0.1; std::vector<double> v; for (int i = 0; i < 192; ++i) { v.push_back((float)(3636.9 - tk * i)); v.push_back(3 + i % 7); v.push_back((float)(3637.3 + tk * i)); v.push_back(4 + i % 5); }
    std::string why, y; std::vector<double> w; ck(irl::domValid(v, tk, why), "in order: valid as it is");
    ck(irl::domSorted(v, tk, 3636.9, 3637.3, w, y) && w.size() == v.size(), "in order: the same ladder"); { bool same = true; for (size_t i = 0; i < v.size(); ++i) same = same && std::fabs(v[i] - w[i]) < 1e-3; ck(same, "every price and lot the same"); }
    std::vector<double> j = v; std::mt19937 R(3); for (int s = 0; s < 2; ++s) for (int i = 191; i > 0; --i) { const int k = (int)(R() % (unsigned)(i + 1)); for (int q = 0; q < 2; ++q) std::swap(j[(size_t)i * 4 + s * 2 + q], j[(size_t)k * 4 + s * 2 + q]); }
    ck(!irl::domValid(j, tk, why), "jumbled: refused as a snapshot"); ck(irl::domSorted(j, tk, 3636.9, 3637.3, w, y) && irl::domValid(w, tk, why), "jumbled: put in order"); { bool same = w.size() == v.size(); for (size_t i = 0; same && i < v.size(); ++i) same = std::fabs(v[i] - w[i]) < 1e-3; ck(same, "the same book again"); }
    std::vector<double> d = j; d[4] = d[8]; d[5] = d[9] + 5; ck(irl::domSorted(d, tk, 3636.9, 3637.3, w, y), "a price given twice"); { bool there = false; for (size_t i = 0; i < w.size(); i += 4) there = there || std::fabs(w[i] - d[4]) < 0.01; ck(!there, "is left out"); }
    d = j; for (int i = 0; i < 5; ++i) { d[(size_t)i * 4] = (float)(3638.0 + i * tk); } ck(irl::domSorted(d, tk, 3636.9, 3637.3, w, y) && w[0] < 3637.0, "old bids over the price are left out"); ck(!irl::domSorted(d, tk, 0, 0, w, y) && y == "crossed", "without the best prices: refused");
    d = j; for (int i = 0; i < 40; ++i) d[(size_t)i * 4] = (float)(3640.0 + i * tk); ck(!irl::domSorted(d, tk, 3636.9, 3637.3, w, y), "too much of it wrong: refused");
    ck(!irl::domSorted(std::vector<double>(192 * 4, 0.0), tk, 1, 2, w, y) && !irl::domSorted(std::vector<double>(7, 1.0), tk, 1, 2, w, y) && !irl::domSorted(std::vector<double>(), tk, 1, 2, w, y), "empty / odd"); d = v; d[0] = std::nan(""); ck(!irl::domSorted(d, tk, 1, 2, w, y), "nan");
    // the hand-over reads back the same
    { irl::domSorted(j, tk, 3636.9, 3637.3, w, y); long long raw; double t2; std::string sy; std::vector<lqp::BookLv> L; ck(lqp::parseBook(irl::bookPost(1798394400, tk, "GCG7", w), raw, t2, sy, L) && L.size() == 384 && sy == "GCG7", "posted and read"); }
    // the tracker: big orders known by name must be in the ladder
    using namespace lqp; const long long t = 1798070400 + 40000; std::vector<BookLv> L; for (int i = 1; i <= 40; ++i) { L.push_back({ 1, 1000.0 - i, i == 5 ? 200LL : 5LL }); L.push_back({ 0, 1000.0 + i, 5 }); }
    for (int in = 0; in < 2; ++in) { Tracker T; T.bigDay = T.bigAsia = T.bigLon = 10; T.openMin = 440; std::vector<BookLv> Q = L; for (int i = 0; i < 6; ++i) { Ev e; e.action = NEW; e.side = 1; e.px = 990 - i; e.size = 12; e.id = 10 + i; e.t = t - 20; T.onEvent(e); if (in) for (auto& b : Q) if (b.side == 1 && b.px == e.px) b.lots = 15; }
        T.openingBook(t, Q, 1.0, bookRule("GC")); ck(in ? T.bookT == t && T.bookStacks == 1 && T.bookRef == 0 : T.bookT == 0 && T.bookRef == 1 && T.stackAt.empty(), in ? "they are in it: used" : "they are not: refused, the next one is tried");
        if (!in) { for (int i = 0; i < 6; ++i) for (auto& b : Q) if (b.side == 1 && b.px == 990 - i) b.lots = 15; T.openingBook(t + 2, Q, 1.0, bookRule("GC")); ck(T.bookT == t + 2 && T.bookStacks == 1, "then the next one"); } }
    std::printf("%s: %d pass, %d fail\n", bad ? "FAILED" : "ALL PASS", ok, bad); return bad ? 1 : 0;
}
