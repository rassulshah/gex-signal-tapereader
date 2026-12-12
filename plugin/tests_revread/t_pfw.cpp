#include "../PofWords.h"
#include <cstdio>
static int f = 0, p = 0; static void C(bool ok, const char* w) { if (ok) ++p; else { ++f; std::printf("FAIL %s\n", w); } }
int main() {
    std::vector<pfw::Item> it;
    C(pfw::parse("100000|Pb:1796391720:-1::S;Rly:1796382000:-1::SID;", 100500, it) && it.size() == 2, "parse");
    C(it[0].type == "Pb" && it[0].side == -1 && it[0].turn == "S" && it[1].turn == "SID", "fields");
    auto L = pfw::lines(it, [](long long) { return std::string("1:42 PM"); });
    C(L.size() == 2 && L[0].lab == "Pb 1:42 PM" && L[0].text == "turn: stop run over the high" && L[0].col == -1, "pullback line");
    C(L[1].text == "stop run over the high, iceberg offer, delta flipped to sellers", "rly line");
    C(pfw::parse("100000|Tbo:1:1:E:ID;", 100000, it) && pfw::lines(it, nullptr)[0].text == "before: sellers exhausted | turn: iceberg bid, delta flipped to buyers", "before and turn");
    C(!pfw::parse("100000|Pb:1:1::S;", 300000, it), "stale refused");
    C(!pfw::parse("100000|Pb:1:2::S;", 100000, it), "bad side");
    C(pfw::parse("100000|Xx:1:1::S;", 100000, it) && it.empty(), "an unknown type is skipped (1.1.0; was: the whole banner refused)");
    C(pfw::parse("100000|Tpoc:7:1::A;TLpoc:6:1::;Rly:5:1::S;", 100000, it) && it.size() == 3 && it[0].pull() && it[1].pull() && !it[2].pull(), "Tpoc / TLpoc are pullbacks (1.1.0)");
    { auto M = pfw::lines(it, nullptr); C(M.size() == 2 && M[0].lab == "Tpoc" && M[0].text == "turn: sellers absorbed" && M[1].lab == "Rly", "the newest pullback (Tpoc) and the Rly"); }
    C(!pfw::parse("100000|Pb:1:1::Q;", 100000, it), "bad letter");
    C(!pfw::parse("100000|Pb:1:1:S;", 100000, it), "short item");
    C(!pfw::parse(std::string(3000, 'x'), 100000, it), "oversized");
    C(pfw::parse("100000|Toi:5:1::;", 100000, it) && pfw::lines(it, nullptr)[0].text == "no order-flow letters", "no letters");
    std::printf("t_pfw: %d passed, %d failed\n", p, f); return f ? 1 : 0; }
