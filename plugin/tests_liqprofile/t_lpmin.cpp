// (LiqColumnNodes.h 1.8.0) LPOC_MIN: the fewest lots at one price an LPoc needs
#include "../LiqColumnNodes.h"
#include <cstdio>
static int P = 0, F = 0;
static void ok(bool c, const char* t) { if (c) ++P; else { ++F; std::printf("FAIL %s\n", t); } }
int main() {
    lqp::Tracker T; T.big = 5; T.minRest = 30; std::vector<lqp::Seg> segs; std::unordered_map<long long, lqp::Open> live;
    auto add = [&](long long id, int side, double px, long long z) { lqp::Open o; o.side = side; o.px = px; o.size = z; o.since = o.t0 = 1000; o.conf = true; o.remnant = false; live[id] = o; };
    add(1, 1, 94, 8); add(2, 1, 94, 6); add(3, 1, 92, 12); add(4, 0, 112, 6); add(5, 0, 130, 7);
    lqn::Lp3 r = lqn::linesAt(segs, &live, T, 1, 90, 110, 1, 2000); ok(r.v[0].px == 94 && r.v[0].lots == 14 && r.v[1].px == 112, "no minimum: the most lots at a price");
    T.lpMin = 14; r = lqn::linesAt(segs, &live, T, 1, 90, 110, 1, 2000); ok(r.v[0].px == 94, "just enough"); ok(lqn::lpocAt(segs, &live, T, 1, 90, 110, 1, 2000).px == 94, "the same rule in lpocAt");
    T.lpMin = 15; r = lqn::linesAt(segs, &live, T, 1, 90, 110, 1, 2000); ok(r.v[0].px == 0 && r.v[1].px == 112 && r.v[1].lots == 6, "too few: no LPoc; the targets are not touched"); ok(lqn::lpocAt(segs, &live, T, 1, 90, 110, 1, 2000).px == 0, "none in lpocAt");
    double t = 0; std::string w; lqn::Norms N; ok(lqn::parseParams("VERSION|1\nMARKET|HG\nTLPOC_ATR|0.15\nLPOC_MIN|15\nSTATUS|x\n", "HG", t, w, &N) && N.lpMin == 15, "read from the nightly file");
    ok(lqn::parseParams("VERSION|1\nMARKET|HG\nLPOC_MIN|1\n", "HG", t, w, &N) && N.lpMin == 0, "too small a value is left out"); ok(lqn::parseParams("VERSION|1\nMARKET|HG\nLPOC_MIN|abc\n", "HG", t, w, &N) && N.lpMin == 0, "garbled is left out"); ok(lqn::parseParams("VERSION|1\nMARKET|HG\n", "HG", t, w, &N) && N.lpMin == 0, "none");
    std::printf("t_lpmin: %d pass, %d fail\n", P, F); return F ? 1 : 0;
}
