// ssrun: the StopSpike rules as a CLI (parity with the study). ssrun <MKT> <stem> [gapMs]
//   <stem>.ev   tMs,pxTicks,sz,ag(+1/-1),orderId     (aggressive fills, time order)
//   <stem>.bars end,o,h,l,c,r1,r2,s1,s2              (the session's candles, ticks; r/s = 3-hour levels or nan)
//   <stem>.lv   name,pxTicks                         (key levels)
// prints F lines (every candle's flow) and R / X lines (decisions) like the plugin journal
#include "../StopSpikeLogic.h"
#include <fstream>
#include <iostream>
#include <sstream>
int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const std::string mkt = argv[1], stem = argv[2];
    sspk::FlowEngine F; F.spb = 180; if (argc > 3) F.gapMs = std::atoi(argv[3]);
    std::map<long long, sspk::Flow> flows;
    { std::ifstream in((stem + ".ev").c_str()); std::string ln; long long t, px, sz; int ag; unsigned long long id;
      while (std::getline(in, ln)) if (std::sscanf(ln.c_str(), "%lld,%lld,%lld,%d,%llu", &t, &px, &sz, &ag, &id) == 5) F.onFill(t, px, sz, ag, id);
      F.advance(F.nowMs() + 3600000LL);
      for (size_t i = 0; i < F.ready.size(); ++i) flows[F.ready[i].first] = F.ready[i].second; }
    sspk::Decider D; D.setMarket(mkt); D.spb = 180;
    { std::ifstream in((stem + ".lv").c_str()); std::string ln;
      while (std::getline(in, ln)) { const size_t c = ln.find(','); if (c == std::string::npos) continue; sspk::Level l; l.name = ln.substr(0, c); l.px = std::atoll(ln.c_str() + c + 1); l.side = sspk::levelSide(l.name); if (l.side) D.levels.push_back(l); } }
    std::ifstream in((stem + ".bars").c_str()); std::string ln;
    while (std::getline(in, ln)) {
        sspk::Candle c; double r1, r2, s1, s2; long long e, o, h, l, cl;
        if (std::sscanf(ln.c_str(), "%lld,%lld,%lld,%lld,%lld,%lf,%lf,%lf,%lf", &e, &o, &h, &l, &cl, &r1, &r2, &s1, &s2) != 9) continue;
        c.end = e; c.o = o; c.h = h; c.l = l; c.c = cl; c.r1 = r1; c.r2 = r2; c.s1 = s1; c.s2 = s2; c.rth = D.rthOf(e);
        std::map<long long, sspk::Flow>::const_iterator it = flows.find(e);
        if (it != flows.end()) { c.f = it->second; c.hasFlow = true; } else if (c.rth) { c.hasFlow = true; }   // RTH candle with no aggressive order = a quiet candle
        if (c.hasFlow) std::cout << sspk::flowLine(e, c.f) << "\n";
        D.add(c);
        for (size_t k = 0; k < D.calls.size(); ++k) std::cout << sspk::callLine(D.calls[k]) << "\n";
        D.calls.clear();
    }
    return 0;
}
