// t_lqload.cpp -- LiqProfile 1.9.1 loadDay: only the LAST unload's open orders are taken back (a second restart within 30 min must not bring back
// orders that ended in the session between), the rest are marked unseen at their save; G lines load as Gones.
// built like the other host tests (lqrun.sh)
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../LiqProfile.cpp"
#include <cstdio>
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %d  %s\n", __LINE__, #c); } } while (0)
int main() {
    const long long U1 = 1797195579, L1 = U1 + 300, U2 = L1 + 600, now = U2 + 300;   // all within 30 min: 77 would be taken back without the rule   // unload 1, load 1 (its V line), unload 2, this load
    const std::string p = "lqload_tmp.csv";
    { FILE* f = std::fopen(p.c_str(), "wb");
      std::fprintf(f, "V|1.8.0|%lld\r\n", U1 - 3000);
      std::fprintf(f, "S|%lld|%lld|1|100|40|%lld\r\nO|77|%lld|%lld|%lld|1|100|40\r\n", U1 - 1200, U1, U1 - 1200, U1, U1 - 1200, U1);   // 77 open at unload 1
      std::fprintf(f, "S|%lld|%lld|1|101|30|%lld\r\nO|78|%lld|%lld|%lld|1|101|30\r\n", U1 - 900, U1, U1 - 900, U1, U1 - 900, U1);       // 78 open at unload 1
      std::fprintf(f, "V|1.9.1|%lld\r\nQ|%lld|1|100|40|-\r\nG|%lld|1|100|40|0\r\n", L1, L1 + 60, L1 + 60);                            // load 1: 77 pulled
      std::fprintf(f, "S|%lld|%lld|1|101|30|%lld\r\nO|78|%lld|%lld|%lld|1|101|30\r\n", L1 + 100, U2, U1 - 900, U2, U1 - 900, L1 + 100);   // 78 rested again, open at unload 2
      std::fclose(f); }
    LiqProfile* x = new LiqProfile(); LQState S; S.trk.big = 10;
    x->loadDay(S, p, now);
    CHECK(S.reopened == 1 && S.trk.live.size() == 1 && S.trk.live.count(78) && !S.trk.live[78].conf && S.trk.live[78].seenT == U2);   // 77 is NOT taken back
    bool g77 = false, u77 = false; for (const lqp::Gone& g : S.trk.gones) { if (g.px == 100 && !g.unseen && g.t == L1 + 60) g77 = true; if (g.px == 100 && g.unseen && g.t == U1) u77 = true; }
    CHECK(g77 && u77 && S.trk.gones.size() == 2);   // the recorded G, and 77's old save marked unseen (older: the G wins in the row)
    { lqn::Rest r = lqn::restIn(S.trk, 1, 99.9, 100.1, 0, now, 0, now - 7200); CHECK(r.leftAt == L1 + 60 && !r.unseen && r.leftP == 40 && lqn::leftText(r).find("40 pulled") == 0); }
    { FILE* f = std::fopen(p.c_str(), "wb");   // a session that wrote nothing until its unload: V and O in one flush, V a second later - still taken back
      std::fprintf(f, "V|1.9.1|%lld\r\nS|%lld|%lld|1|100|40|%lld\r\nO|79|%lld|%lld|%lld|1|100|40\r\n", U2 + 1, U2 - 600, U2, U2 - 600, U2, U2 - 600, U2); std::fclose(f);
      LQState S2; S2.trk.big = 10; x->loadDay(S2, p, now); CHECK(S2.reopened == 1 && S2.trk.live.count(79)); }
    {   // (review LOW) two files: yesterday's O lines, the first reload's V line in today's file - read both, then take back (77 not again)
        const std::string p1 = "lqload_tmp1.csv", p2 = "lqload_tmp2.csv";
        FILE* f = std::fopen(p1.c_str(), "wb"); std::fprintf(f, "S|%lld|%lld|1|100|40|%lld\r\nO|77|%lld|%lld|%lld|1|100|40\r\n", U1 - 1200, U1, U1 - 1200, U1, U1 - 1200, U1); std::fclose(f);
        f = std::fopen(p2.c_str(), "wb"); std::fprintf(f, "V|1.9.1|%lld\r\nQ|%lld|1|100|40|-\r\nG|%lld|1|100|40|0\r\n", L1, L1 + 60, L1 + 60); std::fclose(f);
        LQState S3; S3.trk.big = 10; LQOpens ops; x->readDay(S3, p1, ops); x->readDay(S3, p2, ops); x->reopenAll(S3, ops, now);
        CHECK(S3.reopened == 0 && S3.trk.live.empty()); std::remove(p1.c_str()); std::remove(p2.c_str()); }
    std::remove(p.c_str()); delete x;
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
