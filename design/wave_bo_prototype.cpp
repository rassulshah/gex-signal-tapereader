#include "SweepCobLogic.h"
#include <cstdio>
#include <iostream>
using namespace swc;
int main(int argc, char** argv) {
    const std::string mkt = argv[1]; const double tick = atof(argv[2]); const long long from = atoll(argv[3]);
    Engine E; E.setMarket(mkt, tick, 180);
    long long t; double o, h, l, c, v; std::vector<Bar> all;
    while (std::cin >> t >> o >> h >> l >> c >> v) { Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; all.push_back(b); }
    for (const Bar& b : all) E.addBar(b);
    const Engine D = liveView(E, nullptr);
    const int n = (int)D.B.size(); int first = 0; while (first < n && D.B[(size_t)first].t < from) ++first;
    std::printf("{\"bars\":[");
    for (int i = first; i < n; ++i) { const Bar& b = D.B[(size_t)i]; std::printf("%s[%lld,%.6g,%.6g,%.6g,%.6g,%.0f,%.6g]", i > first ? "," : "", b.t, b.o, b.h, b.l, b.c, b.v, i < (int)D.VW.size() ? D.VW[(size_t)i] : 0.0); }
    std::printf("],\"first\":%d,\"waves\":[", first);
    bool fw = true;
    for (size_t k = 0; k < D.W.size(); ++k) { const Wave& w = D.W[k]; if (w.e < first) continue;
        // BO / BD: the first candle close in the wave that meets every rule
        int bo = -1; std::string why;
        const double avg = D.avgPrev(w.dir, k);
        const Wave* p = k >= 1 && D.W[k - 1].dir == -w.dir ? &D.W[k - 1] : nullptr;   // the prior opposite wave
        const Wave* q = k >= 2 && D.W[k - 2].dir == w.dir ? &D.W[k - 2] : nullptr;   // the prior same-way wave
        const int end = (w.live && k + 1 == D.W.size()) ? n - 1 : w.e;
        if (avg > 0 && p && q) {
            const double pv = waveVol(D, *p), qx = w.dir > 0 ? D.B[(size_t)q->e].h : D.B[(size_t)q->e].l;
            double ext = w.dir > 0 ? -1e300 : 1e300, vol = 0;
            for (int j = w.s + 1; j <= end && j < n; ++j) { const Bar& b = D.B[(size_t)j]; vol += b.v; ext = w.dir > 0 ? std::max(ext, b.h) : std::min(ext, b.l);
                const double dist = w.dir > 0 ? ext - D.B[(size_t)w.s].l : D.B[(size_t)w.s].h - ext;
                bool hi20 = j >= 19; for (int i = j - 19; hi20 && i < j; ++i) if (w.dir > 0 ? D.B[(size_t)i].h > b.h : D.B[(size_t)i].l < b.l) hi20 = false;
                const double vw = j < (int)D.VW.size() ? D.VW[(size_t)j] : 0;
                const bool r1 = j - w.s + 1 >= 4, r2 = dist / avg > 1.0, r3 = vw > 0 && (w.dir > 0 ? b.c > vw : b.c < vw), r4 = dist > p->size && vol > pv, r5 = hi20, r6 = w.dir > 0 ? b.c > qx : b.c < qx;
                if (r1 && r2 && r3 && r4 && r5 && r6) { bo = j; char z[200]; std::snprintf(z, sizeof z, "bars %d, %.2fx avg, vwap %.2f, dist %.2f vs %.2f, vol %.0f vs %.0f, prior %s %.2f", j - w.s + 1, dist / avg, vw, dist, p->size, vol, pv, w.dir > 0 ? "high" : "low", qx); why = z; break; } } }
        std::printf("%s{\"k\":%zu,\"s\":%d,\"e\":%d,\"dir\":%d,\"dr\":%.3f,\"size\":%.4g,\"vol\":%.0f,\"rly\":%d,\"cob\":%d,\"live\":%d,\"bo\":%d,\"why\":\"%s\"}", fw ? "" : ",", k, w.s, w.e, w.dir, w.dr, w.size, waveVol(D, w), w.rly ? 1 : 0, w.cob ? 1 : 0, w.live ? 1 : 0, bo, why.c_str());
        fw = false; }
    std::printf("]}\n");
}
