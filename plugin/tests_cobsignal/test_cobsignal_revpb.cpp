// test_cobsignal_revpb.cpp - CobSignalLogic 1.15.0 (Rassul 2026-12-02 13:05-13:08 CT "update the rev tag so it requires a pb or a lvp"):
// a Rev is drawn only when its pullback (after the CoB's running extreme, up to the Rev bar) holds a Price Wave Pb / Lvp pivot of the
// opposite side. Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. test_cobsignal_revpb.cpp -o t && ./t
#include "../CobSignalLogic.h"
#include <cstdio>
static int fails = 0; static void C(bool c, const char* w) { std::printf("%s: %s\n", c ? "PASS" : "FAIL", w); if (!c) ++fails; }
int main() {
    std::vector<cobs::Bar> B(20); for (int i = 0; i < 20; ++i) B[(size_t)i].t = 1000 + i * 180;
    cobs::RevMark m; m.side = 1; m.topIdx = 5; m.idx = 12;
    std::vector<std::pair<long long, int> > pbl;
    C(!cobs::revHasPb(B, m, pbl), "no Pb / Lvp: no Rev");
    pbl.push_back(std::make_pair(B[9].t, -1)); C(cobs::revHasPb(B, m, pbl), "a down Pb inside the pullback: Rev (bull)");
    pbl.clear(); pbl.push_back(std::make_pair(B[9].t, 1)); C(!cobs::revHasPb(B, m, pbl), "an up Pb does not count for a bull Rev");
    pbl.clear(); pbl.push_back(std::make_pair(B[5].t, -1)); C(!cobs::revHasPb(B, m, pbl), "at the running extreme itself: not the pullback");
    pbl.clear(); pbl.push_back(std::make_pair(B[13].t, -1)); C(!cobs::revHasPb(B, m, pbl), "after the Rev bar: no");
    pbl.clear(); pbl.push_back(std::make_pair(B[12].t, -1)); C(cobs::revHasPb(B, m, pbl), "the Rev bar itself as the pivot: yes");
    cobs::RevMark n; n.side = -1; n.topIdx = 2; n.idx = 8; pbl.clear(); pbl.push_back(std::make_pair(B[6].t, 1)); C(cobs::revHasPb(B, n, pbl), "bear Rev: an up Pb / Lvp in its pullback");
    // the layout drops a gated Rev
    cobs::Engine E; for (int i = 0; i < 20; ++i) { cobs::Bar b = B[(size_t)i]; b.o = 100; b.h = 101; b.l = 99; b.c = 100.5; E.B.push_back(b); }
    E.revs.push_back(m);
    cobs::View v; v.first = 0; v.last = 19; v.X = [](int j) { return 50.0 + j * 10; }; v.Y = [](double p) { return 300 - (p - 99) * 50; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; };
    auto revs = [&]() { int k = 0; for (const cobs::Prim& p : cobs::layout(E, v)) if (p.flag == 7) ++k; return k; };
    C(revs() == 1, "gate off (no Price Wave info asked for): drawn as before");
    v.pbGate = true; C(revs() == 0, "gate on, no Pb / Lvp: not drawn");
    v.pbl.push_back(std::make_pair(B[9].t, -1)); C(revs() == 1, "gate on, a Pb in the pullback: drawn");
    // (1.16.0) the Rev candle = a blue-dot candle
    { std::vector<cobs::Bar> R(30); for (int i = 0; i < 30; ++i) { R[(size_t)i].t = i; R[(size_t)i].o = 100; R[(size_t)i].c = i % 2 ? 101.0 : 100.0; R[(size_t)i].h = 101; R[(size_t)i].l = 99.5; }
      double th = 0, pic = 0; C(cobs::revThPic(R, 20, th, pic) && std::fabs(th - 1.0) < 1e-9, "a candle like the 14 before: Thrust 1.0");
      C(!cobs::revBlue(R, 20, 19, 1), "an ordinary candle is not a Rev candle");
      R[20].h = 102.5; R[20].l = 99.0; R[20].c = 102.2; C(cobs::revBlue(R, 20, 19, 1), "range 3.5 vs 1.5 (Thrust 2.3), low under the pivot candle's high: Rev candle");
      C(cobs::revBlue(R, 20, 19, -1), "bear mirror: its high above the pivot candle's low");
      R[20].l = 101.5; C(!cobs::revBlue(R, 20, 19, 1), "low not back under the pivot candle's high: no");
      R[20].l = 100.0; R[20].h = 101.2; R[20].c = 101.1; C(cobs::revThPic(R, 20, th, pic) && th < 1.2 && pic < 1.2, "small range, small close change");
      C(!cobs::revBlue(R, 20, 19, 1), "a small green candle closing above the prior high is no longer a Rev candle"); }
    std::printf("test_cobsignal_revpb: %s\n", fails ? "FAILED" : "all passed"); return fails ? 1 : 0;
}
