// t_olp112.cpp - OptLeftLogic 1.12.0 (lsOptionsProfile 3.18.0): a PS / CR needs 1.5x the typical strike. Rassul 2026-12-28 08:51 CT, his NQ picture: PS 27970 with 151 puts.
// g++ -std=c++17 -Wall -Wextra -fsanitize=address,undefined -I.. t_olp112.cpp ; run from tests_optprofile (fx/nq_1228.csv = MenthorQ's NQ grids of 8:39 and 8:43 AM that day)
#include "../OptLeftLogic.h"
#include <cstdio>
#include <fstream>
static int ok = 0, bad = 0; static void C(bool c, const std::string& s) { c ? ++ok : ++bad; if (!c) std::printf("FAIL %s\n", s.c_str()); }
int main() {
    C(olp::KEY_MIN_X == 1.5, "the minimum is 1.5x");
    ovl::Hist H; olp::Snap N; std::ifstream f("fx/nq_1228.csv"); std::string l; std::vector<std::string> sn; while (std::getline(f, l)) { ovl::parseLine(H, l); if (l.compare(0, 3, "OVO") == 0 || l.compare(0, 4, "OVG|") == 0) sn.push_back(l); } for (const auto& x : sn) olp::parseSnapLine(N, H, x);
    const long long t = ovl::ctKey(2026, 12, 28, 31380); auto k = [](const olp::Out& q, int i) { return i >= 0 ? q.rows[(size_t)i].k : -1.0; };
    // the chart's own state at 8:51 AM: the drop 28102 -> 27918.25, price 27980.5, the bounce to 28003
    const olp::Out a = olp::build(H, N, t, 0.0, -1, 28102, 27918.25, 33.5456, 27980.5, NAN, 28003, 572);
    C(H.ok() && a.ok && k(a, a.cr) == 28000 && olp::keyRatioText(a, a.cr) != "", "CR 28000 stays: " + olp::statusText(a, 0)); C(a.ps < 0, "27970 (151 puts, 1.2x) is no PS any more: " + olp::statusText(a, 0));
    // the move before it, from lower: 27900 (930 puts, 7.2x) is found there
    const olp::Out b = olp::build(H, N, t, 0.0, -1, 28102, 27918.25, 33.5456, 27980.5, NAN, 28003, 572, { { 28200, 27880, 28003 } }); C(k(b, b.ps) == 27900, "a bigger move that reaches 27900: PS 27900: " + olp::statusText(b, 0));
    // the edge, as printed: 1.45 reads 1.5x and passes, 1.44 does not
    for (int q : { 1450, 1440 }) { ovl::Hist Z; ovl::parseLine(Z, "OVK|100.00,101.00,102.00,103.00,104.00"); const int r = (5000 - q) / 4; const std::string v = std::to_string(q) + "," + std::to_string(r) + "," + std::to_string(r) + "," + std::to_string(r) + "," + std::to_string(5000 - q - 3 * r);
        ovl::parseLine(Z, "OVH|50000|2026-12-23|" + v); ovl::parseLine(Z, "OVP|50000|2026-12-23|" + v); const olp::Out e = olp::build(Z, olp::Snap(), ovl::ctKey(2026, 12, 23, 50000), 0.0, +1, 99.5, 102.5, 0.5, 100.4, NAN, 100.2, 5);
        C(e.ok && (q == 1450 ? e.ps >= 0 && olp::keyRatioText(e, e.ps) == "1.5x" : e.ps < 0), std::to_string(q / 1000.0) + "x: " + olp::statusText(e, 0)); }
    std::printf("t_olp112: %d pass, %d fail\n", ok, bad); return bad ? 1 : 0; }
