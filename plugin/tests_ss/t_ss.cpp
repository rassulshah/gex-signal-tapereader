// t_ss.cpp -- lsStopSpike 1.1.0 on the mock host, fed REAL order-feed slices (../tests_sr2/fx/: HG 2026-10-07 06:00-11:30 CT, GC 2026-10-26 06:00-10:00 CT,
// the lsSR fixtures) with the candles built from the same fills.
//   1 PARITY   the plugin path (DEPTH_ORDER -> onRaw -> evOf -> FlowEngine; chart bars -> Decider -> journal) writes exactly the F lines and
//              R / X decisions the logic writes on the same events and candles directly
//   2 NO REPAINT  a restart half way: the journal before it is byte-identical afterwards, the same marks / box are drawn
//   3 DRAW     one bar per confirmed stop run, inside the pane, letters inside the bar; the box inside the pane; no white outlines
//   4 HOVER    over a stop-run candle the box is its read; over another candle the four data points
//   5 TWO CHARTS one writer per journal; the second chart draws the same marks
//   6 MARKS    the overlay draws SR / SRc over the right candles and c on the confirming candle
//   7 VERSIONS
//   8 BOARD    (1.1.0) the latest confirmed stop run reaches the SR column: LRA_SSP_<MKT> reads back through StopRunHL (the column's own decoder) as SR / SRc
// Build (tests_ss/): g++ -std=c++17 -O1 -g -fsanitize=address,undefined -Wall -Wextra -Wno-misleading-indentation -DOFF_TEST_CLOCK -DPC_TEST_CURSOR -I.. -I<inc> -I<mock> t_ss.cpp -o t && ./t
#include "StopSpike.cpp"
#include "StopRunHL.h"
#include <set>
typedef StopSpikePane Ind;
namespace off { long long off_test_now_ms = 1000000; void* off_test_cursor_wnd = nullptr; }
namespace mock { Host* current = nullptr; Feed feed; }
namespace pc { int test_cx = 0, test_cy = 0; bool test_ok = false; }
#include <unistd.h>
static long long& NOW = off::off_test_now_ms;
static int fails = 0, passes = 0;
#define CHECK(c, m) do { if (c) ++passes; else { ++fails; std::printf("FAIL %d %s\n", __LINE__, std::string(m).c_str()); } } while (0)
#pragma pack(push, 1)
struct FR { int t; signed char a, s; int px; unsigned sz; int oid, aggr; };
#pragma pack(pop)
static std::vector<FR> load(const std::string& p) { std::vector<FR> v; FILE* f = std::fopen(p.c_str(), "rb"); if (!f) return v; FR r; while (std::fread(&r, sizeof r, 1, f) == 1) v.push_back(r); std::fclose(f); return v; }
static std::string readAll(const std::string& p) { std::ifstream f(p.c_str(), std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static std::vector<std::string> linesOf(const std::string& s) { std::vector<std::string> v; std::stringstream ss_(s); std::string l; while (std::getline(ss_, l)) if (!l.empty()) v.push_back(l); return v; }
static void dispose(Ind* p) { p->destroy(); p->~Ind(); ::operator delete(p); }
static Ind* make() { Ind* p = static_cast<Ind*>(CreateExtension()); p->setup(); return p; }
struct K { long long end, o, h, l, c, v = 0; };   // (1.7.0) + v: the lots traded in the candle (the BV rule)
static std::vector<K> candles(const std::vector<FR>& v) {      // the candles of the slice from its fills (ticks)
    std::vector<K> out;
    for (size_t i = 0; i < v.size(); ++i) { if (v[i].a != 3) continue; const long long end = ((long long)v[i].t / 180 + 1) * 180;
        if (out.empty() || out.back().end != end) out.push_back(K{ end, v[i].px, v[i].px, v[i].px, v[i].px, 0 });
        K& k = out.back(); k.h = std::max<long long>(k.h, v[i].px); k.l = std::min<long long>(k.l, v[i].px); k.c = v[i].px; k.v += v[i].sz; }
    return out;
}
static mock::Bar mbar(const K& k, double tick) { mock::Bar b; b.time = (unsigned long)k.end; b.open = (float)(k.o * tick); b.high = (float)(k.h * tick); b.low = (float)(k.l * tick); b.close = (float)(k.c * tick); b.volume = (unsigned long)std::max<long long>(1, k.v); b.rows.push_back(mock::Price(b.close, 50, 50, 100)); return b; }
// the candles before the slice (flat, at the first price): the 3-hour walk and the session start, no order data
static void prelude(mock::Host& h, const std::vector<K>& C, double tick) { K k = C[0]; for (int j = 40; j >= 1; --j) { K q{ k.end - 180LL * j, k.o, k.o, k.o, k.o, 1 }; h.bars.push_back(mbar(q, tick)); } }
// feed the slice candle by candle: the events of a candle, then its bar closes (the next bar opens)
static void feedRange(mock::Host& h, Ind* p, const std::vector<FR>& v, const std::vector<K>& C, size_t& ci, size_t from, size_t to, double tick) {
    size_t i = from;
    while (i < to) {
        const unsigned long end = (unsigned long)((v[i].t / 180 + 1) * 180);
        for (; i < to && (unsigned long)v[i].t < end; ++i) { DEPTH_ORDER o; std::memset(&o, 0, sizeof o); o.timestamp = (RTDATE)v[i].t; o.price = (float)(v[i].px * tick); o.size = v[i].sz; o.orderID = v[i].oid; o.action = (unsigned char)v[i].a; o.buySell = v[i].a == 3 ? (v[i].s == 0 ? 0 : 1) : (v[i].s == 0 ? 1 : 0);   /* (1.7.0 test) IRT: a FILL's buySell = the AGGRESSOR's side (1.6.5), a book event's = the resting side; s 0 = the bid side / a seller */ o.aggressorOrderID = v[i].aggr; mock::feed.ev.push_back(o); }
        while (ci < C.size() && (unsigned long)C[ci].end <= end) h.bars.push_back(mbar(C[ci++], tick));   // this candle (forming until the next one exists)
        h.visFrom = std::max(0, (int)h.bars.size() - 60); h.visTo = (int)h.bars.size() - 1;
        for (int k = 0; k < 400 && mock::feed.at < mock::feed.ev.size(); ++k) p->calc(0);
        p->calc(0); NOW += 1000;
    }
}
static std::vector<sspk::Level> levelsOf(const std::string& p) { std::vector<sspk::Level> L; std::ifstream f(p.c_str()); std::string ln; while (std::getline(f, ln)) { const size_t b = ln.find('|'); if (b == std::string::npos) continue; sspk::Level l; l.name = ln.substr(0, b); l.px = std::atoll(ln.c_str() + b + 1); l.side = sspk::levelSide(l.name); if (l.side) L.push_back(l); } return L; }
// the reference: the logic straight on the events and the chart's candles (what the plugin must write)
static void reference(const std::string& mkt, const std::vector<FR>& v, size_t upto, const mock::Host& h, const std::vector<sspk::Level>& L, std::set<std::string>& F, std::vector<std::string>& R,
                      std::vector<std::string>* D = nullptr, const std::map<long long, int>* ov = nullptr, const std::vector<std::string>* seedL = nullptr) {   // (1.7.0) D = the L lines, ov = a BV per candle end (the BV rule test)
    sspk::FlowEngine fe; fe.spb = 180;
    for (size_t i = 0; i < upto; ++i) if (v[i].a == 3 && v[i].sz > 0) fe.onFill((long long)v[i].t * 1000, v[i].px, v[i].sz, v[i].s == 0 ? -1 : 1, (unsigned long long)(v[i].aggr ? v[i].aggr : v[i].oid)); else fe.advance((long long)v[i].t * 1000);
    std::map<long long, sspk::Flow> fl; for (auto& r : fe.ready) { fl[r.first] = r.second; F.insert(sspk::flowLine(r.first, r.second)); }
    sspk::Decider d; d.setMarket(mkt); d.spb = 180; d.levels = L; hsr::Walk w; const long long sid = ssh::sessionId((long long)v[0].t);
    if (seedL) { sspk::Journal Js; for (auto& l : *seedL) Js.add(l); for (auto& kv : Js.drops) d.markDropped(kv.first.first, kv.first.second); }   // (review) a restart: the journal's L lines
    for (size_t i = 0; i + 1 < h.bars.size(); ++i) { const mock::Bar& b = h.bars[i]; const long long end = (long long)b.time; const double tk = h.tick;
        hsr::Bar hb; hb.t = end; hb.h = b.high; hb.l = b.low; hb.c = b.close; const hsr::Snap s = w.add(hb, 180);
        if (ssh::sessionId(end - 180) != sid) continue;
        sspk::Candle c; c.end = end; c.o = std::llround(b.open / tk); c.h = std::llround(b.high / tk); c.l = std::llround(b.low / tk); c.c = std::llround(b.close / tk); c.rth = d.rthOf(end); c.vol = (long long)b.volume; if (c.vol > 0) { int nb = 0; long long j = (long long)i - 1; for (; j >= 0 && nb < 99; --j) { if ((long long)h.bars[(size_t)j].volume >= c.vol) break; ++nb; } c.bv = (j < 0 && nb < sspk::SR_BV_MIN) ? -1 : nb; } if (ov && ov->count(end)) c.bv = ov->at(end); c.r1 = s.r1 / tk; c.r2 = s.r2 / tk; c.s1 = s.s1 / tk; c.s2 = s.s2 / tk;
        auto it = fl.find(end); if (it != fl.end()) { c.f = it->second; c.hasFlow = it->second.ok; } else if (fe.covered(end)) c.hasFlow = true; else if (fe.firstMs() < 0 || (end - 180) * 1000 < fe.firstMs()) c.hasFlow = false; else break;
        d.add(c); for (auto& k : d.calls) R.push_back(sspk::callLine(k)); d.calls.clear(); if (D) for (auto& x : d.bvDrops) D->push_back(sspk::dropLine(x)); d.bvDrops.clear(); }
}
static void session(const std::string& mkt, const std::string& fx, double tick) {
    const std::vector<FR> v = load(fx); std::vector<sspk::Level> L = levelsOf(fx + ".levels");
    CHECK(v.size() > 100000 && L.size() >= 6, mkt + " fixture loaded (" + std::to_string(v.size()) + " events, " + std::to_string(L.size()) + " levels)");
    if (v.empty()) return;
    const std::vector<K> C = candles(v);
    char tmpl[] = "/tmp/ssXXXXXX"; const char* tmp = mkdtemp(tmpl); setenv("USERPROFILE", tmp, 1);
    const std::string flex = std::string(tmp) + "\\InvestorRT\\rtx\\lsFlexLevels"; ssh::makeDir(std::string(tmp) + "\\InvestorRT"); ssh::makeDir(std::string(tmp) + "\\InvestorRT\\rtx"); ssh::makeDir(flex);
    { std::ofstream f((flex + "\\LRA-KeyLevels-" + mkt + ".csv").c_str(), std::ios::binary); f << "KEYLV,1," << (long long)std::time(nullptr) << "\n"; for (size_t i = 0; i < L.size(); ++i) { char b[96]; std::snprintf(b, sizeof b, "L|%s|%.6f|0\n", L[i].name.c_str(), L[i].px * tick); f << b; } }
    mock::Host h; mock::current = &h; h.tick = (float)tick; h.seconds = 180; h.root = mkt; h.symbol = mkt + "Z6"; h.paneTop = 0; h.paneBottom = 140; h.paneLeft = 0; h.paneRight = 2600; h.scaleLeft = 2580; h.barW = 12;
    mock::feed = mock::Feed(); prelude(h, C, tick);
    Ind* p = make(); NOW += 1000; p->calc(0); p->calc(0);
    struct tm m0; time_t tt = v[0].t; gmtime_r(&tt, &m0); const std::string path = ssh::journalPath(flex, mkt, 180, ssh::sessionOf(m0));
    size_t ci = 0; const size_t half = v.size() / 2;
    feedRange(h, p, v, C, ci, 0, half, tick);
    for (int k = 0; k < 4; ++k) { NOW += 3000; p->calc(0); }
    const std::string before = readAll(path);
    // ---- PARITY on the first half ----
    {   std::set<std::string> F; std::vector<std::string> R; reference(mkt, v, half, h, L, F, R);
        std::vector<std::string> got = linesOf(before); int fOk = 0, fBad = 0; std::vector<std::string> gr;
        for (size_t i = 1; i < got.size(); ++i) { if (got[i][0] == 'F') { if (F.count(got[i])) ++fOk; else ++fBad; } else if (got[i][0] == 'R' || got[i][0] == 'X') gr.push_back(got[i]); }   /* (1.7.0 test) the decisions only (P pivot lines since 1.4.0 are not in the reference) */
        size_t same = 0; while (same < gr.size() && same < R.size() && gr[same] == R[same]) ++same;
        CHECK(fBad == 0 && fOk + 3 >= (int)F.size() && fOk > 30, mkt + " PARITY F: " + std::to_string(fOk) + " of " + std::to_string(F.size()) + " flow lines identical, " + std::to_string(fBad) + " differ");
        CHECK(same == gr.size() && gr.size() + 1 >= R.size(), mkt + " PARITY R/X: plugin " + std::to_string(gr.size()) + " decisions, logic " + std::to_string(R.size()) + ", identical prefix " + std::to_string(same)
              + (same < gr.size() && same < R.size() ? "\n  plugin: " + gr[same] + "\n  logic:  " + R[same] : std::string()));
        int nR = 0; for (auto& r : R) if (r[0] == 'R') ++nR;
        std::printf("  %s first half: %zu candles of flow, %d confirmed stop runs, %zu decisions\n", mkt.c_str(), F.size(), nR, R.size());
        // (1.7.0) THE BV RULE on the same data: every call's candle had BV >= 20; the first call's candle forced to BV 19 is never called and is
        // logged once as an L line (unless a candle of its window with BV >= 20 takes over); forced to exactly 20 it is called as before
        bool allBv = true; std::string first; for (auto& r : R) { sspk::Journal Jr; Jr.add(r); if (Jr.calls.empty() || Jr.calls.begin()->second.bv < sspk::SR_BV_MIN) allBv = false; if (first.empty()) first = r; }
        CHECK(!R.empty() && allBv, mkt + " BV: every decided stop-run candle has BV >= SR_BV_MIN");
        if (!first.empty()) { sspk::Journal J0; J0.add(first); const sspk::Call k0 = J0.calls.begin()->second;
            std::map<long long, int> o19{ { k0.srEnd, sspk::SR_BV_MIN - 1 } }, o20{ { k0.srEnd, sspk::SR_BV_MIN } };   /* just under / exactly at the rule */ std::set<std::string> F2, F3; std::vector<std::string> R19, R20, D19, D20;
            reference(mkt, v, half, h, L, F2, R19, &D19, &o19); reference(mkt, v, half, h, L, F3, R20, &D20, &o20);
            bool gone = true; for (auto& r : R19) { sspk::Journal Jr; Jr.add(r); if (Jr.calls.count(std::make_pair(k0.side, k0.srEnd))) gone = false; }
            bool logged = false; int nL = 0; for (auto& l : D19) { sspk::Journal Jl; Jl.add(l); if (Jl.bad == 0 && Jl.drops.count(std::make_pair(k0.side, k0.srEnd))) { logged = true; ++nL; } }
            bool taken = false; for (auto& r : R19) { sspk::Journal Jr; Jr.add(r); for (auto& kv : Jr.calls) if (kv.second.side == k0.side && std::llabs(kv.second.srEnd - k0.srEnd) <= 3 * 180) taken = true; }
            CHECK(gone && (logged || taken) && nL <= 1, mkt + " BV: the first stop run's candle just under the rule is not called (logged " + std::to_string(nL) + ", another candle of its window " + (taken ? "took over" : "none") + ")");
            auto noBv = [](std::vector<std::string> X) { for (auto& x : X) x = x.substr(0, x.rfind('|')); return X; };   // the last field is the BV itself
            CHECK(noBv(R20) == noBv(R), mkt + " BV: exactly at the rule the decisions are the same");
            if (logged) { std::set<std::string> F4; std::vector<std::string> R4, D4; reference(mkt, v, half, h, L, F4, R4, &D4, &o20, &D19);   // the restart: BV now at the rule, the L line read back
                bool called = false; for (auto& r : R4) { sspk::Journal Jr; Jr.add(r); if (Jr.calls.count(std::make_pair(k0.side, k0.srEnd))) called = true; }
                CHECK(!called && D4.empty(), mkt + " BV: (review) a candle turned away stays turned away after a restart (no repaint, no second L line)"); } } }
    h.visFrom = 0; h.visTo = (int)h.bars.size() - 1;
    h.draws.clear(); p->draw(); std::multiset<std::string> d1; for (auto& d : h.draws) if (d.type == "text") d1.insert(d.text + "@" + std::to_string(d.x) + "," + std::to_string(d.y));
    dispose(p);                                                          // ---- restart half way ----
    mock::feed = mock::Feed(); p = make(); NOW += 1000; p->calc(0);
    h.draws.clear(); p->draw(); std::multiset<std::string> d2; for (auto& d : h.draws) if (d.type == "text") d2.insert(d.text + "@" + std::to_string(d.x) + "," + std::to_string(d.y));
    CHECK(d1 == d2, mkt + " NO REPAINT: the same text before and after the restart (" + std::to_string(d1.size()) + " / " + std::to_string(d2.size()) + ")");
    if (getenv("DBGREP") && d1 != d2) { for (auto& x : d1) if (!d2.count(x)) std::printf("  before only: %s\n", x.c_str()); for (auto& x : d2) if (!d1.count(x)) std::printf("  after only: %s\n", x.c_str()); }
    feedRange(h, p, v, C, ci, half, v.size(), tick);
    for (int k = 0; k < 4; ++k) { NOW += 3000; p->calc(0); }
    const std::string after = readAll(path);
    CHECK(after.compare(0, before.size(), before) == 0 && after.size() > before.size(), mkt + " NO REPAINT: the journal before the restart is unchanged (" + std::to_string(before.size()) + " -> " + std::to_string(after.size()) + " bytes)");
    ssh::JFile jf; jf.path = path; jf.poll();
    int conf = 0; for (auto& kv : jf.J.calls) if (kv.second.tb >= 0) ++conf;
    { std::set<long long> seen; int dupF = 0; for (auto& l : linesOf(after)) if (l[0] == 'F') { const long long e = std::atoll(l.c_str() + 2); if (!seen.insert(e).second) ++dupF; }
      std::set<std::pair<int, long long>> sc; int dupC = 0; for (auto& l : linesOf(after)) if (l[0] == 'R' || l[0] == 'X') { auto f = sspk::split(l); if (!sc.insert(std::make_pair(std::atoi(f[1].c_str()), std::atoll(f[2].c_str()))).second) ++dupC; }
      CHECK(jf.J.bad == 0 && dupF == 0 && dupC == 0, mkt + ": every journal line parses (" + std::to_string(jf.J.bad) + " bad), no candle written twice (" + std::to_string(dupF) + " / " + std::to_string(dupC) + ")"); }
    CHECK(conf >= 1, mkt + ": confirmed stop runs in the journal (" + std::to_string(conf) + " of " + std::to_string(jf.J.calls.size()) + " decisions)");
    {   // ---- BOARD (1.1.0) ----
        NOW += 1000; p->calc(0);
        std::string bv; const bool got = bb::bbGet("LRA_SSP_" + mkt, bv); srh::Line Lb; const bool dec = got && srh::decode(mkt, bv, off::steadyMs(), Lb);
        const sspk::Call* k = sspk::latestConfirmed(jf.J);
        CHECK(dec && k && Lb.src == (k->tb == 0 ? 2 : 1) && Lb.dir == (k->side > 0 ? -1 : 1) && Lb.t == k->srEnd && Lb.mbo >= 1 && std::fabs(Lb.mboX - k->nstR) < 0.01,
              mkt + " BOARD: the SR column reads the latest confirmed stop run (" + bv + ")");
        const std::vector<srh::Row> R = srh::rows({ Lb }, 0); std::string l3; for (const srh::Row& r : R) if (!r.none) l3 = r.l3;
        CHECK(k && ((k->vol >= 0 && Lb.bv == std::min(99, k->vnb) && l3.size() >= 6 && l3.find(k->vnb >= 99 ? std::string("BVM 99+") : "BVM " + std::to_string(k->vnb)) != std::string::npos   // (StopRunHL 1.7.1) "Light 0.8x \xB7 BVM 35"
                     && l3.find("VolTH") == std::string::npos)
                    || (k->vol < 0 && l3.compare(0, 2, "SR") == 0)), mkt + " BOARD: (1.3.0) tile line 3 = the SR candle's BVMax '" + l3 + "'");
        CHECK(k && sspk::boardSession(k->srEnd) == srh::sessionOf(k->srEnd) && sspk::boardSession(k->srEnd - 3600 * 9) == srh::sessionOf(k->srEnd - 3600 * 9) && sspk::boardSession(17 * 3600) == srh::sessionOf(17 * 3600), mkt + " BOARD: the session number = the column's");
        { sspk::Journal none; const std::string nv = sspk::boardLine(5000, k ? k->srEnd : 0, none); srh::Line Ln; CHECK(srh::decode(mkt, nv, 5000, Ln) && Ln.dir == 0 && [&]{ for (const srh::Row& r : srh::rows({ Ln }, 0)) if (r.l1 == "no SR yet") return true; return false; }(), mkt + " BOARD: no confirmed run yet = 'no SR yet'"); }
        { const std::string bad = bv + "|9"; srh::Line Lx; std::vector<std::string> fs; size_t a0 = 0; for (size_t q = bv.find('|'); ; q = bv.find('|', a0)) { fs.push_back(bv.substr(a0, q == std::string::npos ? std::string::npos : q - a0)); if (q == std::string::npos) break; a0 = q + 1; }
          std::string s3; for (size_t q = 0; q < fs.size(); ++q) s3 += (q ? "|" : "") + (q == 14 ? std::string("3") : fs[q]);
          std::string b100; for (size_t q = 0; q < fs.size(); ++q) b100 += (q ? "|" : "") + (q == 15 ? std::string("100") : fs[q]);
          CHECK(fs.size() == 17 && !srh::decode(mkt, bad, off::steadyMs(), Lx) && !srh::decode(mkt, s3, off::steadyMs(), Lx) && !srh::decode(mkt, b100, off::steadyMs(), Lx), mkt + " BOARD: 17 fields; 18 fields / src 3 / BVMax 100 refused"); }
        int n = 0; CHECK(!Lb.name.empty() && Lb.name == sspk::boardName(k ? k->lvl : std::string(), n), mkt + " BOARD: tile level '" + Lb.name + "' from '" + (k ? k->lvl : std::string()) + "'");
        std::printf("  %s board: %s | %s %s | %s\n", mkt.c_str(), bv.c_str(), Lb.name.c_str(), srh::clock12(Lb.t).c_str(), l3.c_str()); }
    // ---- DRAW ----
    h.visTo = (int)h.bars.size() - 1; h.visFrom = std::max(0, h.visTo - 120); h.draws.clear(); p->draw();
    int visConf = 0; (void)0; for (auto& kv : jf.J.calls) if (sspk::shown(jf.J, kv.second) && kv.second.srEnd >= (long long)h.bars[h.visFrom].time) ++visConf;   /* (1.7.0 test) what the pane shows: confirmed + its pivot, one per pivot (1.4.0) */
    // (1.7.0) the pane: the why bars stand on the base line, each stop run = a dot under it (a "ring" in the mock) with its letters
    const int TOP = h.paneTop + 4, BASE = h.paneBottom - 2 - 26;
    int bars = 0, letters = 0, outside = 0, white = 0, boxText = 0, whyBoxes = 0, whyDim = 0, labels = 0, overBase = 0;
    for (auto& d : h.draws) {
        const bool rg = d.color == ssh::C_RED || d.color == ssh::C_GREEN, dim = d.color == StopSpikePane::C_GREEN_DIM || d.color == StopSpikePane::C_RED_DIM;
        if (d.type == "ring" && d.y > BASE && d.y < h.paneBottom - 2) ++bars;   // the mock does not record a ring's pen
        if (d.type == "box" && (rg || dim) && d.b <= BASE && d.y >= TOP) { ++whyBoxes; if (dim) ++whyDim; }
        if (d.type == "box" && (rg || dim) && d.b > BASE) ++overBase;                                     // a why bar below the base line
        if (d.type == "text" && d.y > BASE && !d.text.empty() && d.text.find_first_not_of("SBTYVLWACKF") == std::string::npos) ++letters;
        if (d.type == "text" && d.y < BASE && (d.text == "10x+" || (d.text.size() >= 4 && d.text.back() == 'x' && d.text.find_first_not_of("0123456789.x") == std::string::npos))) ++labels;   // the ratio labels (not the box's text)
        if (d.type == "text" && d.text.size() > 1) ++boxText;
        if (d.y < h.paneTop - 1 || d.y > h.paneBottom + 1 || (d.type == "box" && (d.b > h.paneBottom + 1 || d.r > h.paneRight + 1))) { ++outside; std::printf("  outside: %s '%s' x %d y %d r %d b %d\n", d.type.c_str(), d.text.c_str(), d.x, d.y, d.r, d.b); }
        if (d.type != "text" && d.pen == 0x00FFFFFF && d.penW > 0 && d.border == 0x00FFFFFF) ++white; }
    Ind::S_* S1 = p->testState(); StopSpikePane::Ext* e1 = S1 ? static_cast<StopSpikePane::Ext*>(S1->ext.get()) : nullptr;
    int recs = 0; if (S1) for (int i = h.visFrom; i <= h.visTo; ++i) { auto it = S1->ser.bars.find((long long)h.bars[i].time); if (it != S1->ser.bars.end() && it->second.ok && !it->second.r.partial) ++recs; }
    CHECK(bars == visConf && letters >= visConf && outside == 0 && white == 0 && boxText >= 5, mkt + " DRAW: stop-run dots " + std::to_string(bars) + " (confirmed in view " + std::to_string(visConf) + "), strip lines " + std::to_string(letters) + ", box text " + std::to_string(boxText) + ", outside " + std::to_string(outside) + ", white outlines " + std::to_string(white));
    CHECK(e1 && recs >= 20 && e1->whyBars >= recs && e1->whyBars <= recs + 1 && whyBoxes >= recs && whyDim > 0 && overBase == 0 && labels >= 1 && labels == e1->whyLabels,
          mkt + " DRAW: (1.7.0) a why bar on every decided candle in view (" + std::to_string(e1 ? e1->whyBars : -1) + " bars, " + std::to_string(recs) + " records, " + std::to_string(whyBoxes) + " boxes, " + std::to_string(whyDim) + " limit parts, ratio labels " + std::to_string(labels) + ", below the base " + std::to_string(overBase) + ")");
    {   // (1.7.0) the why bar of one decided candle = its record: the green / red heights follow whyOf (market + limit) at the pane's scale
        int checked = 0, bad = 0;
        if (S1) for (int i = h.visFrom; i <= h.visTo && checked < 40; ++i) { auto it = S1->ser.bars.find((long long)h.bars[i].time); if (it == S1->ser.bars.end() || !it->second.ok || it->second.r.partial) continue;
            const sspk::Why w = StopSpikePane::whyOfRec(it->second.r);
            const long long dm = it->second.r.hitC[off::ASK] - it->second.r.hitC[off::BID], dl = (it->second.r.addC[off::BID] - it->second.r.pullC[off::BID]) - (it->second.r.addC[off::ASK] - it->second.r.pullC[off::ASK]);
            if (w.net() != dm + dl || w.green() - w.red() != dm + dl || (w.mBuy && w.mSell) || (w.lUp && w.lDn)) ++bad; ++checked; }
        CHECK(checked >= 20 && bad == 0, mkt + " WHY: green - red = market net + limit net on " + std::to_string(checked) + " candles (" + std::to_string(bad) + " wrong)"); }
    CHECK(visConf >= 1, mkt + " DRAW: a confirmed stop run in view");
    // ---- HOVER ----
    {   int srBar = -1, plain = -1; for (int i = 1; i + 1 < (int)h.bars.size(); ++i) { const long long k = (long long)h.bars[i].time; bool isSr = false; for (int sd = -1; sd <= 1; sd += 2) { auto ci = jf.J.calls.find(std::make_pair(sd, k)); if (ci != jf.J.calls.end() && sspk::shown(jf.J, ci->second)) isSr = true; }   /* (1.7.0) a SHOWN stop run (its line is in the read) */ if (isSr && srBar < 0) srBar = i; if (!isSr && jf.J.flows.count(k) && i > (int)h.bars.size() / 2) plain = i; }
        auto texts = [&](int hov) { p->testState()->hov.hover.set(hov); h.draws.clear(); p->draw(); std::string all; for (auto& d : h.draws) if (d.type == "text") all += d.text + "\n"; return all; };
        const std::string a = srBar >= 0 ? texts(srBar) : std::string(), b = plain >= 0 ? texts(plain) : std::string();
        // (1.7.0) THE READ: what, why, the book (its net first), how; a stop run adds its line and, under it, its pace (the four data points)
        CHECK(srBar >= 0 && a.find("Why: ") != std::string::npos && a.find("Book: ") != std::string::npos && a.find("net ") != std::string::npos && a.find("How: ") != std::string::npos
              && (a.find("SR \xB7") != std::string::npos || a.find("SRc \xB7") != std::string::npos) && a.find("stops ") != std::string::npos && a.find("Pace: ") != std::string::npos && a.find("Speed ") != std::string::npos && a.find("Tiny ") != std::string::npos
              && a.find("Pace: ") > a.find("stops "), mkt + " HOVER: over the stop-run candle the read + its stop run, pace under it"); if (getenv("DBGHOV")) std::printf("HOVER[%s]\n%s\n", mkt.c_str(), a.c_str());
        CHECK(plain >= 0 && b.find("Why: ") != std::string::npos && b.find("Book: ") != std::string::npos && b.find("How: ") != std::string::npos && b.find("Pace: ") == std::string::npos
              && b.find("SR \xB7") == std::string::npos && b.find("SRc \xB7") == std::string::npos, mkt + " HOVER: over another candle the read (no stop run, no pace)");
        texts(-1); }
    // ---- TWO CHARTS ----
    {   mock::Host h2 = h; h2.data = NULL; mock::current = &h2; Ind* q = make(); NOW += 1000; q->calc(0); h2.draws.clear(); q->draw();
        int b2 = 0; for (auto& d : h2.draws) if (d.type == "ring" && d.y > h2.paneBottom - 2 - 26) ++b2;
        Ind::S_* S2 = q->testState(); StopSpikePane::Ext* e2 = S2 ? static_cast<StopSpikePane::Ext*>(S2->ext.get()) : nullptr;
        CHECK(b2 == visConf && (!e2 || !e2->writer), mkt + " TWO CHARTS: the second chart draws the same " + std::to_string(b2) + " dots and does not write");
        { std::string v0, v1; bb::bbGet("LRA_SSP_" + mkt, v0); NOW += 1000; q->calc(0); bb::bbGet("LRA_SSP_" + mkt, v1);
          CHECK(!v0.empty() && v0 == v1, mkt + " TWO CHARTS: the second chart does not post over the first (one poster per market)"); }
        dispose(q); mock::current = &h; }
    char title[64] = { 0 }; p->parmsTitle(title, sizeof title); CHECK(std::string(title) == std::string("Stop Spike v") + STOPSPIKE_VERSION, std::string("title '") + title + "'");
    dispose(p);
}
int main() {
    CHECK(std::string(STOPSPIKE_VERSION) == sspk::VERSION && std::string(STOPSPIKE_VERSION) == "1.7.2", "versions");
    {   // (1.2.0) V and the overnight parts: the journal keeps reading 1.1.0 lines, a 1.2.0 line carries the volume + BVMax; BVMax counts
        sspk::Call k; k.side = -1; k.srEnd = 1000; k.confEnd = 1000; k.tb = 0; k.lvl = "AsiaLO"; k.vol = 602; k.vnb = 99; k.bv = 37;
        const std::string l17 = sspk::callLine(k); const std::string l12 = l17.substr(0, l17.rfind('|')); std::string l11 = l12.substr(0, l12.rfind('|')); l11 = l11.substr(0, l11.rfind('|'));
        sspk::Journal J; J.add(l12); sspk::Journal J1; J1.add(l11); sspk::Journal J7; J7.add(l17);
        CHECK(J.calls.size() == 1 && J.calls.begin()->second.vnb == 99 && J.calls.begin()->second.vol == 602 && J.calls.begin()->second.bv == -1 && J1.calls.size() == 1 && J1.calls.begin()->second.vnb == 0, "V: a 1.2.0 R line carries vol / BVMax; a 1.1.0 line still reads (BVMax 0)");
        CHECK(J7.calls.size() == 1 && J7.calls.begin()->second.bv == 37 && J7.bad == 0, "(1.7.0) a 1.7.0 R line carries the BV too");
        const std::vector<sspk::Line> rl = sspk::readLines(J.calls.begin()->second); bool vl = false; for (const sspk::Line& L : rl) if (!L.empty() && L[0].t == "Volume: ") vl = true;
        CHECK(vl && sspk::barScore(J.calls.begin()->second) >= 50, "V: the read box adds 'Volume: Big spike 99+', the pane bar is full height");
        sspk::Decider d; d.setMarket("CL"); d.spb = 180;
        for (int i = 0; i < 120; ++i) { sspk::Candle c; c.end = 1796601600LL + 180 * (i + 1); c.o = 100; c.c = i == 119 ? 99 : 101; c.h = 102; c.l = 98; c.vol = i == 119 ? 500 : 100 + (i % 7); d.C.push_back(c); }
        CHECK(d.bvmax(119) == 99 && d.bvmax(118) < 99 && d.segOf(1796601600LL + 1 * 3600) == 1 && d.segOf(1796601600LL + 5 * 3600) == 2 && d.segOf(1796601600LL + 10 * 3600) == 3 && d.segOf(1796601600LL + 15 * 3600) == 0 && d.segOf(1796601600LL + 18 * 3600) == 1, "BVMax 99+ / the parts of the session (Asia, London, RTH, after the close)");
        CHECK(sspk::Decider::forming("ONH/LonHI", 2) && !sspk::Decider::forming("AsiaHI", 2) && sspk::Decider::forming("AsiaHI", 1) && !sspk::Decider::forming("PDH/ONH", 1) && !sspk::Decider::forming("ONH", 3), "levels still forming are skipped overnight (ON / London; Asia in Asia), kept in RTH");
        { int n2 = 0; CHECK(sspk::boardName("4HL / 1HL / PDL", n2) == "PDL" && sspk::boardName("PDL / 2HL", n2) == "PDL" && sspk::boardName("4HL / 1HL", n2) == "4HL" && sspk::boardName("LOD", n2) == "LOD" && sspk::boardName("ONL / 3HL", n2) == "ONL"
            && sspk::levelRank("1HH") == 6 && sspk::levelRank("4HL") == 6 && sspk::levelRank("LOD") == 7 && sspk::levelRank("PhrL") < sspk::levelRank("PDL") && sspk::levelRank("AsiaLO") < sspk::levelRank("PhrL") && sspk::levelRank("PDL") < sspk::levelRank("PWL"), "(1.3.3) the rolling prior-hour levels rank after the key levels; LOD / HOD named as such; (1.7.2) our order: ON, London, Asia, PhrH / PhrL, daily, weekly"); }
        int n = 0; CHECK(sspk::boardName("ONL/PHL/LonLO", n) == "ONL" && sspk::boardName("PDH-reach / ONH", n) == "ONH" && sspk::boardName("PFL/PDL/PWL / PhrL", n) == "PhrL" /* (1.7.2) the prior hour before daily */ && sspk::boardName("PDL / AsiaLO / S1", n) == "AsiaLO" && sspk::boardName("AsiaLO / LonLO", n) == "LonLO" && sspk::boardName("PWL / PDL", n) == "PDL" && sspk::boardName("S1 / PWH", n) == "PWH" && sspk::boardName("LonHI / R1", n) == "LonHI" && sspk::boardName("R2", n) == "R2", "(1.3.3) tile level = ONE level: ON > London > Asia > day > week > prior hour > the rest"); }
    { CHECK(sspk::levelSide("PWH") == 1 && sspk::levelSide("PWL") == -1 && sspk::levelSide("PWL/LonLO") == -1, "(1.3.4) PWH / PWL are stop-run levels");
      CHECK(!sspk::Decider::forming("PWL/LonLO", 2) && sspk::Decider::forming("LonLO", 2) && !sspk::Decider::forming("PWH", 1), "(1.3.4) the prior week counts overnight (a level with PWL is not forming)"); }
    {   // (1.7.0) the why ratio counts only the candles of its own session (17:00 CT): the same ratio before and after a restart
        Ind::S_ S; const long long day = 20000LL * 86400;   // local seconds, offS 0
        auto put = [&](long long end, long long buyHit) { off::PaneBar b; b.ok = true; b.r.events = 10; b.r.hitC[off::ASK] = buyHit; S.ser.bars[end] = b; };
        for (int i = 0; i < 10; ++i) put(day + 17 * 3600 - 180 * (9 - i), 100);           // ... 16:57, 17:00 = the old session (its candle ends at 17:00)
        for (int i = 1; i <= 6; ++i) put(day + 17 * 3600 + 180 * i, 10);                    // 17:03 .. 17:18 = the new session
        put(day + 17 * 3600 + 180 * 7, 50);                                                 // 17:21: 50 vs a median of 10 = 5.0x
        auto at = [&](long long end) { return StopSpikePane::whyRatioAt(S, S.ser.bars.find(end), 0, 180, sspk::market("ES")); };
        CHECK(std::fabs(at(day + 17 * 3600 + 180 * 7) - 5.0) < 1e-9, "WHY: the ratio uses only this session's candles (5.0x, not vs the 100s before 17:00)");
        CHECK(at(day + 17 * 3600 + 180) < 0 && at(day + 17 * 3600 + 180 * 4) < 0 && at(day + 17 * 3600 + 180 * 6) > 0, "WHY: the session's first 5 candles have no ratio");
        CHECK(std::fabs(at(day + 17 * 3600) - 1.0) < 1e-9, "WHY: the 17:00 candle belongs to the old session (100 vs 100 = 1.0x)");
        off::PaneBar part; part.ok = true; part.r.partial = true; part.r.events = 5; part.r.hitC[off::BID] = 9999; S.ser.bars[day + 17 * 3600 + 180 * 8] = part;
        put(day + 17 * 3600 + 180 * 9, 20);
        CHECK(std::fabs(at(day + 17 * 3600 + 180 * 9) - 2.0) < 1e-9, "WHY: a partial candle is skipped (20 vs median 10 of the 7 decided = 2.0x)");
        // the day open: the first day-session candles are not measured against London (ES 8:30 CT)
        Ind::S_ T; const long long o = day + 86400 + 8 * 3600 + 30 * 60;
        auto put2 = [&](long long end, long long buyHit) { off::PaneBar b; b.ok = true; b.r.events = 10; b.r.hitC[off::ASK] = buyHit; T.ser.bars[end] = b; };
        for (int i = 0; i < 12; ++i) put2(o - 180 * (11 - i), 10);                          // London ... 8:30 (its candle ends at 8:30)
        for (int i = 1; i <= 7; ++i) put2(o + 180 * i, i == 7 ? 300 : 100);                  // the day session 8:33 ...
        auto at2 = [&](long long end) { return StopSpikePane::whyRatioAt(T, T.ser.bars.find(end), 0, 180, sspk::market("ES")); };
        CHECK(at2(o + 180) < 0 && at2(o + 180 * 5) < 0 && std::fabs(at2(o + 180 * 6) - 1.0) < 1e-9 && std::fabs(at2(o + 180 * 7) - 3.0) < 1e-9 && std::fabs(at2(o) - 1.0) < 1e-9,
              "WHY: a day-open candle is not measured against London (no ratio for the first 5; 300 vs 100 = 3.0x, not 30x)"); }
    session("HG", "../tests_sr2/fx/HG_20261007.bin", 0.0005);
    session("GC", "../tests_sr2/fx/GC_20261026.bin", 0.1);
    std::printf("%d passed, %d failed\n", passes, fails); return fails ? 1 : 0;
}
