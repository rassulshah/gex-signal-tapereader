// t_seq.cpp - SeqStrip.h: the 6E 2026-11-29 8:03 PM sequence, once-per-run, the mirror, no look-ahead, layout, the record.
#include "../SeqStrip.h"
#include <cstdio>
#include <functional>
static int fails = 0, checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { ++fails; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
struct Fake {
    std::vector<double> C, L, H; std::map<int, double> runUp, runDn; bool keyRun = true;   // runUp[k] = a run of SELL stops (bullish) on k at that level
    std::map<int, int> HLm, HBm, Em; std::map<int, double> BX;
    double burst(int k, int) const { const auto it = BX.find(k); return it == BX.end() ? -1.0 : it->second; } std::function<bool(int, int, int)> fu = [](int, int, int) { return false; };
    bool ok(int k) const { return k >= 0 && k < (int)C.size() && C[(size_t)k] > 0; }
    double c(int k) const { return C[(size_t)k]; } double l(int k) const { return L[(size_t)k]; } double h(int k) const { return H[(size_t)k]; }
    seq::Run run(int k, int dir) const { seq::Run r; const auto& m = dir > 0 ? runUp : runDn; const auto it = m.find(k); if (it != m.end()) { r.ok = true; r.px = it->second; r.key = keyRun; } return r; }
    bool hl(int k, int dir) const { const auto it = HLm.find(k); return it != HLm.end() && it->second == dir; }
    bool hb(int k, int dir) const { const auto it = HBm.find(k); return it != HBm.end() && it->second == dir; }
    bool fuel(int k0, int k, int dir) const { return fu(k0, k, dir); }
    bool e(int k, int dir) const { const auto it = Em.find(k); return it != Em.end() && it->second == dir; }
};
static std::string str(const std::vector<seq::Mark>& v) { std::string s; for (const seq::Mark& m : v) { s += seq::name(m.code); s += m.dir > 0 ? "+ " : "- "; } return s; }
int main() {
    // 6E 11-29, candles ending 7:57 PM .. 8:18 PM (ticks): the 3HrL / 7:51 PM low = 21827
    Fake S; S.C = { 21831, 21828, 21825, 21822, 21826, 21828, 21830, 21835 }; S.L = { 21828, 21827, 21822, 21821, 21821, 21825, 21826, 21829 }; S.H = { 21832, 21833, 21829, 21828, 21829, 21829, 21830, 21835 };
    S.runUp[2] = 21827; S.BX[2] = 1.67; S.BX[3] = 0.67; S.BX[4] = 1.67; S.BX[5] = 0.2; S.HLm[4] = 1; S.HLm[7] = 1; S.fu = [](int k0, int k, int dir) { return k0 == 2 && dir > 0 && k >= 4; };
    CHECK(str(seq::marks(S, 1, 0)).empty());
    CHECK(str(seq::marks(S, 2, 0)) == "SR+ ");            // 8:03 PM: the run
    CHECK(str(seq::marks(S, 3, 0)) == "U+ ");             // 8:06 PM: one more tick down on a 0.7x burst = the stops are used up
    CHECK(str(seq::marks(S, 4, 0)) == "HL+ F+ ");         // 8:09 PM: bids built at the level + big fuel
    CHECK(str(seq::marks(S, 5, 0)) == "I+ ");             // 8:12 PM: the first close back over 21827
    CHECK(str(seq::marks(S, 6, 0)).empty());              // each step once per run
    CHECK(str(seq::marks(S, 7, 0)).empty());              // bids built again, away from the level and not the first: no second HL
    // no look-ahead: what comes after candle i never changes candle i
    { Fake T = S; T.C.resize(5); T.L.resize(5); T.H.resize(5); for (int i = 0; i < 5; ++i) CHECK(str(seq::marks(T, i, 0)) == str(seq::marks(S, i, 0))); }
    // the run candle closing back over its level = SR and I together; an H; an E passes through on its own
    { Fake T; T.C = { 100, 100, 101, 102 }; T.L = { 99, 99, 97, 101 }; T.H = { 101, 101, 102, 103 }; T.runUp[2] = 98; T.HBm[3] = 1; T.Em[1] = -1;
      CHECK(str(seq::marks(T, 2, 0)) == "SR+ I+ "); CHECK(str(seq::marks(T, 3, 0)) == "H+ "); CHECK(str(seq::marks(T, 1, 0)) == "E- "); }
    // the mirror: buy stops above a high; an HL of the wrong side or below the level does not count
    { Fake T; T.C = { 100, 100, 103, 104, 101 }; T.L = { 99, 99, 100, 102, 100 }; T.H = { 101, 101, 104, 104.5, 103 }; T.runDn[2] = 102; T.HLm[3] = -1; T.HLm[2] = 1;
      CHECK(str(seq::marks(T, 2, 0)) == "SR- "); CHECK(str(seq::marks(T, 3, 0)) == "HL- "); CHECK(str(seq::marks(T, 4, 0)) == "I- "); }
    // the window: nothing belongs to a run more than WINDOW candles back; a newer run takes over
    { Fake T; T.C.assign(14, 100); T.L.assign(14, 99); T.H.assign(14, 101); T.runUp[1] = 105; T.C[10] = 106; T.H[10] = 107; CHECK(str(seq::marks(T, 10, 0)).empty());
      T.C[5] = 106; CHECK(str(seq::marks(T, 5, 0)) == "I+ "); T.runUp[4] = 110; CHECK(str(seq::marks(T, 5, 0)).empty()); }
    // U: never on the run candle, never without a push beyond the level, never on an unknown or a 0.75x+ burst, once per run
    { Fake T; T.C = { 100, 100, 97.5, 97.8, 97.8, 97.8 }; T.L = { 99, 99, 97, 98.5, 97.5, 97 }; T.H = { 101, 101, 100, 100, 100, 100 }; T.runUp[2] = 98; T.BX[2] = 0.1; T.BX[3] = 0.1; T.BX[4] = 0.75;
      CHECK(str(seq::marks(T, 2, 0)) == "SR+ "); CHECK(str(seq::marks(T, 3, 0)).empty()); CHECK(str(seq::marks(T, 4, 0)).empty()); CHECK(str(seq::marks(T, 5, 0)).empty());
      T.BX[5] = 0.5; CHECK(str(seq::marks(T, 5, 0)) == "U+ "); T.BX[4] = 0.3; CHECK(str(seq::marks(T, 4, 0)) == "U+ " && str(seq::marks(T, 5, 0)).empty()); }
    // unknown candles and the first index
    { Fake T = S; CHECK(seq::marks(T, 2, 3).empty()); T.C[2] = 0; CHECK(seq::marks(T, 2, 0).empty()); }
    // fuel
    CHECK(seq::bigFuel(300, 300 * 10.0, 200, 10.5, 1)); CHECK(!seq::bigFuel(300, 300 * 10.0, 200, 9.5, 1)); CHECK(!seq::bigFuel(299, 299 * 10.0, 200, 10.5, 1));
    CHECK(seq::bigFuel(300, 300 * 10.0, 200, 9.5, -1)); CHECK(!seq::bigFuel(0, 0, 200, 9.5, -1)); CHECK(!seq::bigFuel(300, 3000, 0, 10.5, 1));
    // layout: candles 10 px apart; SR (18) / HL (18) + F (8) / I (4) as in the mockup
    { auto it = [](long long key, int x, int w, int code) { seq::Item q; q.key = key; q.x = x; q.w = w; q.m.code = code; q.m.dir = 1; return q; };
      std::vector<seq::Item> v = { it(1, 100, 18, seq::SR), it(3, 120, 18, seq::HL), it(3, 120, 8, seq::F), it(4, 130, 4, seq::I) };
      const std::vector<seq::Placed> P = seq::layout(v);
      CHECK(P.size() == 4 && P[0].row == 0 && P[1].row == 0 && P[2].row == 1 && P[3].row == 1);
      for (size_t a = 0; a < P.size(); ++a) for (size_t b = a + 1; b < P.size(); ++b) if (P[a].row == P[b].row) CHECK(P[a].l + v[a].w + 2 <= P[b].l || P[b].l + v[b].w + 2 <= P[a].l);
      v.push_back(it(4, 130, 18, seq::HL)); v.push_back(it(4, 130, 8, seq::F)); const std::vector<seq::Placed> Q = seq::layout(v); CHECK(Q.size() == 4);   // no room / over 2 a candle: not drawn
      std::vector<seq::Item> w3 = { it(1, 100, 18, seq::SR), it(1, 100, 4, seq::I), it(1, 100, 8, seq::F) }; CHECK(seq::layout(w3).size() == 2); }
    // the record: round trip, watermark, strict parsing, decided once
    { seq::Store R; CHECK(seq::decide(R, 100, seq::marks(S, 2, 0))); CHECK(seq::decide(R, 200, {})); CHECK(!seq::decide(R, 150, seq::marks(S, 4, 0))); CHECK(seq::decide(R, 300, seq::marks(S, 4, 0)));
      const std::string t = seq::dump(R); CHECK(t == "SEQ|1\nW|300\n100|SR|1\n300|HL|1\n300|F|1\n"); CHECK(seq::codeOf("U") == seq::U && seq::load("SEQ|1\n5|U|-1\n").m.at(5)[0].code == seq::U);
      long long bad = -1; const seq::Store B = seq::load(t, &bad); CHECK(bad == 0 && B.water == 300 && B.m.size() == 2 && B.m.at(300).size() == 2 && seq::dump(B) == t);
      const seq::Store G = seq::load("SEQ|1\r\nW|50\r\n10|SR|1\r\n10|SR|1\n11|ZZ|1\n12|I|2\nx|I|1\n13|I\ngarbage\nW|abc\n14|E|-1\n", &bad);
      CHECK(bad == 6 && G.water == 50 && G.m.size() == 2 && G.m.at(10).size() == 1 && G.m.at(14)[0].code == seq::E && G.m.at(14)[0].dir == -1);
      CHECK(seq::load("nope\n10|SR|1\n", &bad).m.empty() && bad == 1); CHECK(seq::load("", &bad).m.empty() && bad == 0); }
    // 1.3.0: a local run is LSR, a key-level run SR; the steps after it are the same; both names load
    { Fake T = S; T.keyRun = false; CHECK(str(seq::marks(T, 2, 0)) == "LSR+ "); CHECK(str(seq::marks(T, 3, 0)) == "U+ "); CHECK(str(seq::marks(T, 5, 0)) == "I+ ");
      CHECK(seq::codeOf("LSR") == seq::LSR && seq::codeOf("SR") == seq::SR && seq::load("SEQ|1\n7|LSR|1|8330\n").m.at(7)[0].code == seq::LSR); }
    // 1.2.0: a mark's value in the record (old 3-field lines still load); the Stop Run line's detail
    { seq::Store R; std::vector<seq::Mark> v = seq::marks(S, 4, 0); for (seq::Mark& m : v) if (m.code == seq::F) m.v = 412; seq::decide(R, 300, v);
      const std::string t2 = seq::dump(R); CHECK(t2 == "SEQ|1\nW|300\n300|HL|1\n300|F|1|412\n");
      long long bad = -1; const seq::Store B = seq::load(t2 + "301|SR|-1|21827\n302|F|1|x\n303|F|1|-5\n304|I|1|\n", &bad);
      CHECK(bad == 3 && B.m.at(300)[1].v == 412 && B.m.at(300)[0].v == 0 && B.m.at(301)[0].v == 21827 && B.m.count(302) == 0); }
    { auto st = [](int code, int dir, const char* at) { seq::Step q; q.code = code; q.dir = dir; q.at = at; return q; };
      const std::vector<seq::Step> v = { st(seq::SR, 1, "8:03 PM"), st(seq::U, 1, "8:06 PM"), st(seq::E, -1, "8:06 PM"), st(seq::HL, 1, "8:09 PM"), st(seq::F, 1, "8:09 PM"), st(seq::I, 1, "8:12 PM") };
      const std::vector<std::string> d = seq::detail(v, 1);
      CHECK(d.size() == 4 && d[0] == "stops used up 8:06 PM" && d[1] == "bids built 8:09 PM" && d[2] == "big fuel 8:09 PM" && d[3] == "reclaimed 8:12 PM");
      CHECK(seq::detail(v, -1).size() == 1 && seq::detail(v, -1)[0] == "exhaustion 8:06 PM");
      CHECK(seq::detail({ st(seq::HL, -1, "9:00 AM"), st(seq::H, -1, "9:03 AM") }, -1)[0] == "offers built 9:00 AM"); }
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ok", checks, fails); return fails ? 1 : 0;
}
