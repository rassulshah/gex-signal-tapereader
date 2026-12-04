// t_ovl.cpp - OptVolLogic 1.0.0 (Limit Profile 2.84.0 options-volume columns); ES 2026-12-04 rows from dealer_irt.ovol_rows
#include "../OptVolLogic.h"
#include <fstream>
#include <cstdio>
static int fails = 0, passes = 0;
#define C(x, m) do { if (x) ++passes; else { ++fails; std::printf("FAIL %s\n", m); } } while (0)
static const ovl::Bar* at(const ovl::Col& c, double px) { for (const auto& b : c.bars) if (std::fabs(b.px - px) < 1e-6) return &b; return nullptr; }
int main(int argc, char** argv) {
    ovl::Hist H; std::ifstream in(argc > 1 ? argv[1] : "es_1204_ovol.txt"); std::string ln; bool ok = true;
    while (std::getline(in, ln)) { if (!ln.empty() && ln.back() == '\r') ln.pop_back(); ok = ovl::parseLine(H, ln) && ok; }
    C(ok && H.k.size() == 37 && H.v.size() == 80, "ES rows parsed");
    const ovl::Col T = ovl::today(H, 0); const ovl::Bar* b = at(T, 7300);
    C(b && b->val == 17811 && b->top && ovl::amountText(b->val) == "17.8k", "today: 7300 17.8k, the biggest");
    // the Rly high candle 1:12 PM CT (bar end) -> the row at / before 13:12 (the mockup's 1:12 PM grid)
    const long long tx = ovl::ctKey(2026, 12, 4, 13 * 3600 + 12 * 60);
    const ovl::Col A = ovl::added(H, tx, 0); const ovl::Bar* a = at(A, 7315); const ovl::Bar* a0 = at(A, 7300);
    C(A.ok && a && a->top && a->val == 1247 && ovl::amountText(a->val) == "1,247", "added: 7315 +1,247 the biggest");
    C(a0 && a0->val == 1111, "added: 7300 +1,111");
    C(ovl::ratioText(a->ratio, true).back() == '?', "the top added strike carries ?");
    C(!ovl::added(H, ovl::ctKey(2026, 12, 4, 6 * 3600), 0).ok, "a Rly high before the history: no column");
    C(!ovl::added(H, 0, 0).ok, "no Rly: no column");
    { const ovl::Col Z = ovl::added(H, ovl::ctKey(2026, 12, 4, 23 * 3600), 0); bool top = false; for (auto& q : Z.bars) top = top || q.top; C(Z.ok && !top && !Z.why.empty(), "Rly high after the last grid: zeros, no outline"); }
    C(at(ovl::today(H, 2.5), 7302.5) != nullptr, "contract offset added");
    // malformed rows
    { ovl::Hist G; C(ovl::parseLine(G, "OVK|10,20,30"), "OVK"); C(!ovl::parseLine(G, "OVH|100|2026-12-04|1,2"), "wrong count rejected");
      C(!ovl::parseLine(G, "OVH|100|2026-12-04|1,nan,3"), "nan rejected"); C(!ovl::parseLine(G, "OVH|99999|2026-12-04|1,2,3"), "sod range");
      C(ovl::parseLine(G, "OVH|100|2026-12-04|1,2,3") && !ovl::parseLine(G, "OVH|100|2026-12-04|1,2,3"), "time must rise");
      C(!ovl::parseLine(G, "OVK|30,20"), "strikes must rise"); C(ovl::parseLine(G, "NODE|1|2"), "other rows ignored");
      ovl::Hist R; ovl::parseLine(R, "OVK|1,2"); ovl::parseLine(R, "OVH|10|2026-12-04|5,9"); ovl::parseLine(R, "OVH|20|2026-12-04|1,2");
      const ovl::Col D = ovl::added(R, ovl::ctKey(2026, 12, 4, 15), 0); C(D.bars[0].val == 0 && D.bars[1].val == 0, "a volume reset never goes negative"); }
    C(ovl::amountText(999) == "999" && ovl::amountText(4486) == "4,486" && ovl::amountText(10000) == "10.0k", "amount text");
    std::printf("t_ovl: %d passed, %d failed\n", passes, fails); return fails ? 1 : 0;
}
