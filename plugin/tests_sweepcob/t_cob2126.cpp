#include <set>
// t_cob2126.cpp - Price Wave 2.12.6 (Rassul 2026-12-19 09:25-09:36 CT): THE COB FILTER - a Cob is drawn only once the 30-minute or the 60-minute
// candle holding its confirming candle closed with it ("Candle it prints in"), and THE 30-MINUTE CANDLES behind the 3-minute candles (body,
// wick, faint white POC line; setting "30-min candles"). GC Dec 14 5 PM - Dec 18 4 PM 3-minute candles (his chart's); his Cob ONL 12-18 7:48 AM
// (Fail) is hidden, the Cob LonLO 12-17 9:21 AM is drawn at the 9:30 close. Mock-SDK host test (run from tests_sweepcob).
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <fstream>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
struct R { long long t; double o, h, l, c, v; };
static std::vector<R> load() { std::vector<R> X; std::ifstream in("gc3m_1218_1600.txt"); R r; while (in >> r.t >> r.o >> r.h >> r.l >> r.c >> r.v) X.push_back(r); return X; }
static swc::Bar bar(const R& r) { swc::Bar b; b.t = r.t; b.o = r.o; b.h = r.h; b.l = r.l; b.c = r.c; b.v = r.v; return b; }
static int waveAt(const swc::Engine& D, long long te) { for (size_t k = 0; k < D.W.size(); ++k) { const swc::Wave& w = D.W[k]; if (w.e >= 0 && w.e < (int)D.B.size() && D.B[(size_t)w.e].t == te) return (int)k; } return -1; }
// a view of the first `upto` candles closed + the next one forming
static swc::Engine viewAt(const std::vector<R>& X, long long lastClosedT) {
    swc::Engine E; E.dayGate = false; E.sesAvg = false; /* (2.22.0) 4 days of candles: the 20-wave average */ E.cobHH = false; /* (2.13.1) the 60-min checks on the 2.13.0 Cob set */ E.setMarket("GC", 0.1, 180); size_t i = 0; for (; i < X.size() && X[i].t <= lastClosedT; ++i) E.addBar(bar(X[i]));
    if (i < X.size()) { const swc::Bar f = bar(X[i]); return swc::liveView(E, &f); } return swc::liveView(E, nullptr); }
static void rows(mock::Bar& b, const R& r) {   // volume at price over the candle's range + the candle's volume again at its close (a clear POC)
    const int n = std::max(1, (int)std::lround((r.h - r.l) / 0.1) + 1); const long each = std::max(1L, (long)std::lround(r.v / n));
    for (int i = 0; i < n; ++i) { const float px = (float)(r.l + i * 0.1); const long add = std::llround((r.l + i * 0.1) / 0.1) == std::llround(r.c / 0.1) ? (long)r.v : 0; b.rows.push_back(mock::Price(px, (each + add) / 2, each + add - (each + add) / 2, each + add)); } }
int main() {
    setvbuf(stdout, nullptr, _IONBF, 0); setenv("TZ", "UTC", 1); tzset();
    chk(std::string(swc::VERSION) == "2.66.2", std::string("Price Wave ") + swc::VERSION);
    const std::vector<R> X = load(); chk(X.size() == 1840, "fixture " + std::to_string(X.size()) + " candles");
    const long long t1218 = 1797580080, t1217 = 1797499260;   // the Cob candles (END): 12-18 7:48 AM, 12-17 9:21 AM
    {   swc::Engine H; H.dayGate = false; H.sesAvg = false; /* (2.22.0) 4 days of candles: the 20-wave average */ H.setMarket("GC", 0.1, 180); for (const R& r : X) H.addBar(bar(r)); const int kh = waveAt(H, t1218);
        chk(swc::COB_HH_ON && H.cobHH && kh >= 0 && !H.W[(size_t)kh].cob, "(2.13.1, 17:17 \"update so that cob is required to make a higher high\") the 12-18 7:48 AM wave is no Cob with the higher high on"); }
    // ---- 1. the whole fixture: his 12-18 Cob hidden (30-min 7:30-8:00 and 60-min 7:00-8:00 both red), 12-17 9:21 drawn
    {   swc::Engine E; E.dayGate = false; E.sesAvg = false; /* (2.22.0) 4 days of candles: the 20-wave average */ E.cobHH = false; /* (2.13.1) the 60-min checks on the 2.13.0 Cob set */ E.setMarket("GC", 0.1, 180); for (const R& r : X) E.addBar(bar(r));
        const int ke = waveAt(E, t1218), k2 = waveAt(E, t1217); chk(ke >= 0 && E.W[(size_t)ke].cob && k2 >= 0 && E.W[(size_t)k2].cob, "the engine finds both Cobs (12-18 7:48 ONL, 12-17 9:21)");
        const swc::Engine V = swc::liveView(E, nullptr); const int kv = waveAt(V, t1218), k2v = waveAt(V, t1217);
        chk(kv >= 0 && !V.W[(size_t)kv].cob && V.W[(size_t)kv].cobHid, "12-18 7:48 AM Cob ONL: hidden (the 60-min 7:00-8:00 closed red)");
        chk(k2v >= 0 && V.W[(size_t)k2v].cob && !V.W[(size_t)k2v].cobHid, "12-17 9:21 AM Cob LonLO: drawn (2.12.8: the 60-min 9:00-10:00 closed green)");
        // its Fail (the pullback through 3651.8) goes with it; the engine still has it (records)
        int fE = -1; for (size_t j = (size_t)ke + 1; j < E.W.size() && j < (size_t)ke + 9; ++j) if (E.W[j].fail) { fE = (int)j; break; }
        chk(fE >= 0 && !V.W[(size_t)fE].fail, "its Fail wave is not a Fail in the view (" + std::to_string(fE) + ")");
        chk(fE >= 0 && V.W[(size_t)fE].pbOf != ke, "and is no longer its pullback");
        int nC = 0, nH = 0; for (const swc::Wave& w : V.W) { nC += w.cob; nH += w.cobHid; } int nE = 0; for (const swc::Wave& w : E.W) nE += w.cob;
        chk(nC + nH == nE && nH >= 1, "every engine Cob is drawn or hidden (" + std::to_string(nC) + " drawn, " + std::to_string(nH) + " hidden, " + std::to_string(nE) + " Cobs)");
        {   int agree = 0, tot = 0, vwOnly = 0; for (size_t k = 0; k < E.W.size(); ++k) { const swc::Wave& w = E.W[k]; if (!w.cob) continue; ++tot;
                const bool want = swc::cobHtf(E, w, (int)E.B.size() - 1) == 1 && swc::vwapClose(E, w); if (swc::cobHtf(E, w, (int)E.B.size() - 1) == 1 && !swc::vwapClose(E, w)) ++vwOnly;
                if (k < V.W.size() && V.W[k].cob == want) ++agree; }
            chk(tot > 0 && agree == tot, "(10:2x, 2.12.8) drawn = the 60-min close AND a wave candle closing beyond the Session VWAP, for every Cob (" + std::to_string(agree) + " of " + std::to_string(tot) + "; " + std::to_string(vwOnly) + " hidden by the VWAP rule alone)"); }
        { swc::Engine F; chk(!F.srRule, "(10:1x \"30/60 close only\") no stop run needed by default (srRule false)"); }
        swc::Engine E2 = E; E2.cobHtfOn = false; const swc::Engine V2 = swc::liveView(E2, nullptr); int n2 = 0; for (const swc::Wave& w : V2.W) n2 += w.cob;
        chk(n2 == nE, "cobHtfOn = false: every Cob drawn as before (" + std::to_string(n2) + ")"); }
    // ---- 2. timing, no repaint: not drawn while the 30-min candle forms, drawn at its green close, then stays
    {   const swc::Engine a = viewAt(X, 1797499620);   // closed to 9:27, the 9:30 candle forming
        const int ka = waveAt(a, t1217); chk(ka >= 0 && !a.W[(size_t)ka].cob && a.W[(size_t)ka].cobHid, "12-17 9:21 Cob at 9:28 AM (the 9:00-10:00 hour forming): not drawn yet");
        const swc::Engine b = viewAt(X, 1797499800);   // closed to 9:30
        const int kb = waveAt(b, t1217); chk(kb >= 0 && !b.W[(size_t)kb].cob && b.W[(size_t)kb].cobHid, "(2.12.8) at 9:30 AM (the 30-min closed green, the hour still forming): not drawn - only the 60-min counts");
        const swc::Engine b2 = viewAt(X, 1797501420);   // closed to 9:57, the 10:00 candle forming
        const int kb2 = waveAt(b2, t1217); chk(kb2 >= 0 && !b2.W[(size_t)kb2].cob, "(2.12.8) at 9:58 AM (the 10:00 candle forming): not drawn");
        const swc::Engine b3 = viewAt(X, 1797501600);   // closed to 10:00: the 9:00-10:00 hour closed green
        const int kb3 = waveAt(b3, t1217); chk(kb3 >= 0 && b3.W[(size_t)kb3].cob && b3.W[(size_t)kb3].e >= 0 && b3.B[(size_t)b3.W[(size_t)kb3].e].t == t1217, "(2.12.8) at 10:00 AM (the 9:00-10:00 hour closed green): drawn, on the 9:21 wave top");
        bool stay = true; for (long long t = 1797503400; t <= 1797510000; t += 1800) { const swc::Engine c = viewAt(X, t); const int kc = waveAt(c, t1217); if (kc < 0 || !c.W[(size_t)kc].cob) stay = false; }
        chk(stay, "and still drawn at every later half hour from 10:30 AM to 12:20 PM (no repaint)");
        const swc::Engine d = viewAt(X, 1797580620);   // 12-18 closed to 7:57, the 8:00 candle forming
        const int kd = waveAt(d, t1218); chk(kd >= 0 && !d.W[(size_t)kd].cob, "12-18 7:48 Cob at 7:58 AM (forming): not drawn");
        const swc::Engine e = viewAt(X, 1797580800);   // closed to 8:00: 30 and 60-min red
        const int ke2 = waveAt(e, t1218); chk(ke2 >= 0 && !e.W[(size_t)ke2].cob && e.W[(size_t)ke2].cobHid, "at 8:00 AM (the hour closed red): hidden for good"); }
    // ---- 3. cobHtf by hand: 30 red / 60 green, flat, bearish, slow charts
    {   swc::Engine T; T.dayGate = false; T.sesAvg = false; /* (2.22.0) 4 days of candles: the 20-wave average */ T.cobHH = false; /* (2.13.1) the 60-min checks on the 2.13.0 Cob set */ T.setMarket("GC", 0.1, 180); const long long t700 = 1797577200;   // 12-18 7:00 AM
        auto mk = [&](double o30a, double c30a, double o30b, double c30b) { T.B.clear();   // 7:00-7:30 then 7:30-8:00, each 10 candles, then 8:03
            for (int i = 1; i <= 21; ++i) { swc::Bar b; b.t = t700 + 180 * i; const bool first = i <= 10; const int j = first ? i : i - 10;
                const double o = first ? o30a : o30b, c = first ? c30a : c30b; b.o = j == 1 ? o : 100; b.c = j == 10 ? c : 100; b.h = 110; b.l = 90; b.v = 10; T.B.push_back(b); } };
        swc::Wave w; w.dir = 1; w.conf = 17;   // the 7:51 candle (index 16 = 7:51? 7:00 + 17*3 = 7:51 -> index 16)
        w.conf = 16;
        mk(95, 105, 104, 96);   // 30-min 7:30-8:00 red, 60-min 7:00-8:00: 95 -> 96 green
        chk(swc::cobHtf(T, w, 18) == -1, "30-min not closed (7:57 last closed): not yet");
        chk(swc::cobHtf(T, w, 20) == 1, "30-min red, 60-min green: drawn at the 60-min close");
        mk(97, 105, 104, 96); chk(swc::cobHtf(T, w, 20) == 0, "30 and 60-min red: hidden");
        mk(96, 105, 104, 96); chk(swc::cobHtf(T, w, 20) == 0, "60-min flat (96 -> 96) and 30-min red: hidden");
        mk(97, 105, 104, 96); swc::Wave b = w; b.dir = -1; chk(swc::cobHtf(T, b, 20) == 1, "a bearish Cob with the 60-min red: drawn");
        mk(96, 105, 104, 96); chk(swc::cobHtf(T, b, 20) == 0, "(2.12.8) a bearish Cob with the 30-min red but the 60-min flat: hidden");
        mk(105, 95, 96, 104); chk(swc::cobHtf(T, w, 20) == 0, "(2.12.8) 30-min green (96 -> 104) but the 60-min red (105 -> 104): hidden - only the hour counts");
        chk(swc::cobHtf(T, w, 18) == -1, "(2.12.8) the same, the hour still forming at 7:57: not yet (the green 30-min does not draw it early)");
        T.B.pop_back(); chk(swc::cobHtf(T, w, 19) == 0, "the 8:00 candle closed and last on the chart (it ends the bucket): closed");
        chk(swc::cobHtf(T, w, 18) == -1, "the 8:00 candle forming: not yet");
        T.perSec = 1800; chk(swc::cobHtf(T, w, 19) == 1, "a 30-minute chart: no filter");
        T.perSec = 10800; T.htfMode = true; chk(swc::cobHtf(T, w, 19) == 1, "the 3-hour chart: no filter"); }
    // ---- 4. h30Layout
    {   swc::Engine D; D.dayGate = false; D.sesAvg = false; /* (2.22.0) 4 days of candles: the 20-wave average */ D.cobHH = false; /* (2.13.1) the 60-min checks on the 2.13.0 Cob set */ D.setMarket("GC", 0.1, 180); for (size_t i = 0; i < 400; ++i) D.addBar(bar(X[i]));
        swc::View v; v.first = 100; v.last = 140; v.bw = 8; v.l = 0; v.r = 5000; v.t = 0; v.b = 2000;
        v.X = [](int j) { return 10.0 * j + 5; }; v.Y = [](double px) { return (3800.0 - px) * 10.0; };
        std::map<long long, double> poc; const long long k0 = swc::h30Key(D.B[100].t, 180); poc[k0] = D.B[100].c; poc[k0 + 1] = 99999;   // the 2nd out of its range
        const std::vector<swc::Prim> P = swc::h30Layout(D, v, poc);
        int buckets = 0; for (int i = 100; i <= 140; ++i) if (i == 100 || swc::h30Key(D.B[(size_t)i].t, 180) != swc::h30Key(D.B[(size_t)i - 1].t, 180)) ++buckets;
        int body = 0, wick = 0, pl = 0; bool tr = true; std::set<int> xs; for (const swc::Prim& p : P) { if (p.bar >= 0) continue; /* (2.66.2) the second pass over the candles */ tr = tr && p.k == 0 && (p.col == swc::C_H30_POC ? !p.tr : p.tr); if ((p.col == swc::C_H30_EUP || p.col == swc::C_H30_EDN) && p.x1 - p.x0 > 10) xs.insert(p.x0); if (p.col == swc::C_H30_WICK) ++wick; if (p.col == swc::C_H30_POC) ++pl; } body = (int)xs.size();   /* (2.66.2) a body = its edge, top and bottom */
        chk(body == buckets && wick >= buckets && wick <= 2 * buckets && pl >= 1 && tr, "(2.65.0: the POC line is back) every 30-min bucket on screen: a body and its wicks, translucent (" + std::to_string(buckets) + " buckets, " + std::to_string(wick) + " wicks); one POC line (the other's POC outside its range)");
        // (09:51) the wicks never cross the body: each wick is above its body's top or below its bottom, at the body's middle
        bool clean = true; const swc::Prim* lastB = nullptr; int hiW = 0, loW = 0;
        swc::Prim bdy; for (const swc::Prim& p : P) { if (p.bar >= 0) continue; if (p.col == swc::C_H30_EUP || p.col == swc::C_H30_EDN) { if (!lastB || p.x0 > bdy.x1) bdy = p; else bdy.y1 = std::max(bdy.y1, p.y1); lastB = &bdy; continue; }   /* (2.66.2) a body = its edge */
            if (p.col != swc::C_H30_WICK || !lastB) continue;
            if (p.y1 < lastB->y0) ++hiW; else if (p.y0 > lastB->y1) ++loW; else clean = false;
            if (p.x0 != (lastB->x0 + lastB->x1) / 2 - 1 || p.x1 != p.x0 + 2) clean = false; }
        chk(clean && hiW > 0 && loW > 0, "the wicks stop at the body: " + std::to_string(hiW) + " upper (high to the body's top), " + std::to_string(loW) + " lower (the body's bottom to the low), none through it");
        int a = 100; while (a > 0 && swc::h30Key(D.B[(size_t)a - 1].t, 180) == k0) --a; int z = 100; while (swc::h30Key(D.B[(size_t)z + 1].t, 180) == k0) ++z;
        const bool up = D.B[(size_t)z].c >= D.B[(size_t)a].o; bool okb = false;
        for (const swc::Prim& p : P) if (p.bar < 0 && (p.col == swc::C_H30_EUP || p.col == swc::C_H30_EDN) && p.x0 == (int)std::lround(v.X(a)) - 4 + 1) okb = (p.col == (up ? swc::C_H30_EUP : swc::C_H30_EDN));
        chk(okb, "the first bucket starts at its first candle (before the screen) in its colour");
        for (const swc::Prim& p : P) if (p.col == swc::C_H30_POC) chk(p.y0 == p.y1 && p.y0 == (int)std::lround(v.Y(D.B[100].c)), "the POC line is 1 px at the POC");
        swc::Engine H = D; H.perSec = 1800; chk(swc::h30Layout(H, v, poc).empty(), "30-minute chart: none");
        H.perSec = 420; chk(swc::h30Layout(H, v, poc).empty(), "7-minute chart (does not divide 30): none");
        H.perSec = 60; chk(!swc::h30Layout(H, v, poc).empty(), "1-minute chart: drawn");
        H.perSec = 10800; H.htfMode = true; chk(swc::h30Layout(H, v, poc).empty(), "3-hour chart: none"); }
    // ---- 5. the host: the setting, the POC from IRT's volume at price, the drawing, his Cob not drawn
    const std::string root = "cob2126_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    for (int on = 2; on >= 0; --on) {   // 2 = on with the 60-minute period (2.12.7), 1 = on (30-minute), 0 = off
        mock::Host gc; gc.symbol = "QGCG7"; gc.root = "GC"; gc.chart = on ? "gc3m" : "gc3m_off"; gc.seconds = 180; gc.tick = 0.1f; gc.barW = 8; gc.priceBase = 3600.0f; gc.ppp = 10.0f; mock::current = &gc;
        gc.bgOn = on ? 1 : 0; gc.bgPer = on == 2 ? 1 : 0;   // (2.65.1) 0 = 30-min: the default is hourly
        for (const R& r : X) { mock::Bar b; b.time = (unsigned long)r.t; b.open = (float)r.o; b.high = (float)r.h; b.low = (float)r.l; b.close = (float)r.c; b.volume = (unsigned long)r.v; rows(b, r); gc.bars.push_back(b); }
        int i0 = -1; for (size_t i = 0; i < gc.bars.size(); ++i) if ((long long)gc.bars[i].time == 1797573780) i0 = (int)i;   // 12-18 6:03 AM
        gc.visFrom = i0; gc.visTo = i0 + 79; gc.xFrom = i0;   // 6:03 - 10:00 AM
        swcTestClock = 1797622500;
        SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false); if (S) { S->E.dayGate = false; S->E.sesAvg = false; if (!S->raw.empty()) S->raw.front() = 0; /* fed again with it */ /* (2.22.0) 4 days of candles: the 20-wave average */ S->vForce = true; x->calc(0); }   // (2.17.8)
       
        if (!S) { chk(false, "state"); x->destroy(); delete x; break; }
        if (!on) { gc.draws.clear(); x->draw(); int h = 0; for (const mock::Draw& d : gc.draws) if (d.type == "box" && d.r - d.x > 3 * gc.barW && (swc::h30Is((unsigned)d.color) || d.color == (COLOR)swc::C_H30_POC)) ++h;   /* (2.12.9) the wide boxes only: other marks share the dim colours */
            chk(h == 0 && S->h30poc.empty(), "setting off: no 30-min candles drawn, no volume at price read for them"); x->destroy(); delete x; break; }
        
        for (int pass = 0; pass < 40; ++pass) { S->h30Ms = -100000; x->h30Fill(*S); }   // (h30Fill itself still checked, for the day the line comes back)
        if (on == 2) {   // (2.12.7, Rassul 11:11 CT "having an hourly option for the 3 min chart backgrond instead of 30 min") the 60-minute candles
            chk(S->h30Per == 3600 && (int)S->h30poc.size() == 48, "Candle period 60-min: 48 hourly buckets (2 days) with a POC (" + std::to_string(S->h30poc.size()) + ")");
            std::map<long long, double> acc; double hi = -1e9, lo = 1e9; for (const mock::Bar& b : gc.bars) { const long long t = (long long)b.time; if (t <= 1797577200 || t > 1797580800) continue;
                hi = std::max(hi, (double)b.high); lo = std::min(lo, (double)b.low); for (const mock::Price& p : b.rows) acc[std::llround(p.price / 0.1)] += p.total; }
            double best = -1, bp = 0; const double mid = (hi + lo) / 2; for (const auto& q : acc) { const double px = q.first * 0.1; if (q.second > best || (q.second == best && std::fabs(px - mid) < std::fabs(bp - mid))) { best = q.second; bp = px; } }
            const auto it = S->h30poc.find(swc::h30Key(1797580800, 180, 3600)); chk(it != S->h30poc.end() && std::fabs(it->second - bp) < 1e-3, "7:00-8:00 AM POC " + (it != S->h30poc.end() ? std::to_string(it->second) : std::string("none")) + " = by hand " + std::to_string(bp));
            gc.draws.clear(); x->draw(); int b60 = 0, p60 = 0; for (const mock::Draw& d : gc.draws) if (d.type == "box" && d.r - d.x > 3 * gc.barW) { if (swc::h30Is((unsigned)d.color)) ++b60; if (d.color == (COLOR)swc::C_H30_POC) ++p60; }
            chk(b60 >= 4 && p60 >= 4, "6:00-10:00 AM: 4 hourly bodies (in pieces around the block profile's boxes), their POC lines (2.65.0) (" + std::to_string(b60) + ", " + std::to_string(p60) + ")");
            x->destroy(); delete x; continue; }
        chk((int)S->h30poc.size() == 96, "96 buckets (2 days) have a POC (" + std::to_string(S->h30poc.size()) + ")");
        // the 7:30-8:00 bucket's POC by hand
        { std::map<long long, double> acc; double hi = -1e9, lo = 1e9; for (const mock::Bar& b : gc.bars) { const long long t = (long long)b.time; if (t <= 1797579000 || t > 1797580800) continue;
              hi = std::max(hi, (double)b.high); lo = std::min(lo, (double)b.low); for (const mock::Price& p : b.rows) acc[std::llround(p.price / 0.1)] += p.total; }
          double best = -1, bp = 0; const double mid = (hi + lo) / 2; for (const auto& q : acc) { const double px = q.first * 0.1; if (q.second > best || (q.second == best && std::fabs(px - mid) < std::fabs(bp - mid))) { best = q.second; bp = px; } }
          const auto it = S->h30poc.find(swc::h30Key(1797580800, 180)); chk(it != S->h30poc.end() && std::fabs(it->second - bp) < 1e-3, "7:30-8:00 POC " + (it != S->h30poc.end() ? std::to_string(it->second) : std::string("none")) + " = by hand " + std::to_string(bp)); }
        gc.draws.clear(); x->draw();
        int up = 0, dn = 0, pl = 0; for (const mock::Draw& d : gc.draws) if (d.type == "box" && d.r - d.x > 3 * gc.barW) { if (swc::h30Is((unsigned)d.color)) { if ((((unsigned)d.color >> 8) & 255) > (((unsigned)d.color >> 16) & 255)) ++up; else ++dn; } if (d.color == (COLOR)swc::C_H30_POC) ++pl; }
        chk(up + dn >= 8 && pl >= 4, "6:00-10:00 AM on screen: 8 bodies (in pieces around the block profile's boxes: " + std::to_string(up) + " green, " + std::to_string(dn) + " red), their POC lines (2.65.0) (" + std::to_string(pl) + ")");
        size_t firstBox = gc.draws.size(); for (size_t q = 0; q < gc.draws.size(); ++q) if (gc.draws[q].type == "box" && gc.draws[q].r - gc.draws[q].x > 3 * gc.barW && (gc.draws[q].color == (COLOR)swc::C_H30_UP || gc.draws[q].color == (COLOR)swc::C_H30_DN)) { firstBox = q; break; }
        size_t firstText = gc.draws.size(); for (size_t q = 0; q < gc.draws.size(); ++q) if (gc.draws[q].type == "text") { firstText = q; break; }
        chk(firstBox < firstText, "drawn under the badges (before any text)");
        bool cob = false; for (const mock::Draw& d : gc.draws) if (d.type == "text" && d.text == "Cob") cob = true;
        chk(!cob, "his 12-18 7:48 AM Cob ONL is not drawn");
        int k2 = -1; for (size_t i = 0; i < gc.bars.size(); ++i) if ((long long)gc.bars[i].time == 1797496380) k2 = (int)i;   // 12-17 8:33 AM
        gc.visFrom = k2; gc.visTo = k2 + 40; gc.xFrom = k2; gc.priceBase = 3640.0f; gc.draws.clear();   /* 12-17 prices 3676-3716: mid-pane */ x->draw(); cob = false; for (const mock::Draw& d : gc.draws) if (d.type == "text" && d.text == "Cob") cob = true;
        { const int kq = waveAt(S->V, 1797499260); std::printf("  V wave %d cob %d hid %d; texts:", kq, kq >= 0 ? (int)S->V.W[(size_t)kq].cob : -1, kq >= 0 ? (int)S->V.W[(size_t)kq].cobHid : -1);
          for (const mock::Draw& d : gc.draws) if (d.type == "text") std::printf(" [%s]", d.text.c_str()); std::printf("\n"); }
        chk(cob, "the 12-17 9:21 AM Cob LonLO is drawn");
        x->destroy(); delete x; }
    std::printf("t_cob2126: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
