// tests for SeqMarks.h 1.0.0: synthetic rule checks + a replay mode (t_sqm <dump>) that prints the marks of a recorded session for the
// cross-check against the independent Python replay; no-repaint: marks(i) on the full series == marks(i) on the series cut at i.
#include "SeqMarks.h"
#include <fstream>
#include <iostream>
#include <sstream>
struct Sess { std::vector<long long> key; std::vector<double> c, l, h, xU, xD, o; std::vector<int> hlU, hlD, hbU, hbD, fu, hmU, hmD; std::vector<long long> bu, se; std::vector<double> vp, vn, vw, bkU, bkD; std::vector<prd::KeyRun> runs; int n = 0; double minRel = 1.0; long long hLots = 1000; std::vector<std::vector<long long> > lot; };
struct Src { const Sess* s; int cut;
    bool ok(int k) const { return k >= 0 && k < s->n && k <= cut; }
    double c(int k) const { return s->c[(size_t)k]; } double o(int k) const { return !s->o.empty() ? s->o[(size_t)k] : k > 0 ? s->c[(size_t)k - 1] : s->c[(size_t)k]; }   /* (1.5.0) without opens (the synthetic tests): the open = the candle before's close */ double l(int k) const { return s->l[(size_t)k]; } double h(int k) const { return s->h[(size_t)k]; }
    sqm::Run run(int k, int dir) const { std::vector<prd::KeyRun> r; for (const prd::KeyRun& q : s->runs) if (q.end <= s->key[(size_t)cut]) r.push_back(q); const std::function<bool(double)> fr = [&](double px) { return sqm::fresh(*this, k, dir, px, 0); }; return sqm::keyRun(r, s->key[(size_t)k], dir, s->minRel, &fr); }
    double hlx(int k, int dir) const { return (dir > 0 ? s->hlU : s->hlD)[(size_t)k] != 0 ? 2.5 : 0.0; }
    double hmx(int k, int dir) const { return (dir > 0 ? s->hmU : s->hmD)[(size_t)k] != 0 ? 2.2 : 0.0; }   // (1.3.0) the bright bar met
    // (1.2.0) hbU / hbD = the defender's big lots on the candle; with lot rows (the replay) the six recorded numbers
    bool lots(int k, int dir, long long& d, long long& p, long long& de, long long& pe) const {
        if (!s->lot.empty()) { const std::vector<long long>& v = s->lot[(size_t)k]; if (v.size() != 6) return false; if (dir > 0) { d = v[0]; p = v[1]; de = v[2]; pe = v[3]; } else { d = v[1]; p = v[0]; de = v[5]; pe = v[4]; } return true; }
        d = de = (dir > 0 ? s->hbU : s->hbD)[(size_t)k]; p = pe = (dir > 0 ? s->hbD : s->hbU)[(size_t)k]; return true; }
    void levels(int k, int dir, std::vector<double>& out) const { const int want = dir > 0 ? -1 : 1; for (const prd::KeyRun& q : s->runs) if (q.end == s->key[(size_t)k] && q.end <= s->key[(size_t)cut] && q.side == want && !sqm::sideName(q.lvl, q.side).empty() && sqm::fresh(*this, k, dir, q.px, 0)) out.push_back(q.px); }
    double runx(int k, int dir) const { const int want = dir > 0 ? -1 : 1; double m = 0; for (const prd::KeyRun& q : s->runs) if (q.end == s->key[(size_t)k] && q.end <= s->key[(size_t)cut] && q.side == want && q.x > m && !sqm::sideName(q.lvl, q.side).empty() && sqm::fresh(*this, k, dir, q.px, 0)) m = q.x; return m; }
    double bookx(int k, int dir) const { const std::vector<double>& v = dir > 0 ? s->bkU : s->bkD; return (size_t)k < v.size() ? v[(size_t)k] : 0.0; }   // (1.9.0)
    double hRatio() const { return 2.0; } long long hLots() const { return s->hLots; }
    double burst(int k, int dir) const { return dir > 0 ? s->xD[(size_t)k] : s->xU[(size_t)k]; }
    bool fuel(int k0, int k, int, double) const { return s->fu[(size_t)k] != 0 && k >= k0; }
    long long buy(int k) const { return s->bu[(size_t)k]; } long long sell(int k) const { return s->se[(size_t)k]; }   // (1.7.0)
    double vper(int k) const { return s->vp[(size_t)k]; } double vnear(int k, double, int) const { return s->vn[(size_t)k]; } double vwap(int k) const { return s->vw.empty() ? 0.0 : s->vw[(size_t)k]; } };   // (1.8.0) vw empty = unknown
static void add(Sess& s, long long key, double h, double l, double c, double xU = 1, double xD = 1) { s.bu.push_back(0); s.se.push_back(0); s.vp.push_back(0); s.vn.push_back(0); s.key.push_back(key); s.h.push_back(h); s.l.push_back(l); s.c.push_back(c); s.xU.push_back(xU); s.xD.push_back(xD); s.hlU.push_back(0); s.hlD.push_back(0); s.hbU.push_back(0); s.hbD.push_back(0); s.hmU.push_back(0); s.hmD.push_back(0); s.fu.push_back(0); s.n++; }
static std::string str(const std::vector<sqm::Mark>& v) { std::string o; for (const sqm::Mark& m : v) { if (!o.empty()) o += " "; o += sqm::name(m.code); o += m.dir > 0 ? "+" : "-"; } return o; }
static int fails = 0;
static void eq(const std::string& a, const std::string& b, const char* what) { if (a != b) { ++fails; std::cout << "FAIL " << what << ": got [" << a << "] want [" << b << "]\n"; } }
static prd::KeyRun kr(long long end, const char* lvl, double px, int side, double x) { prd::KeyRun r; r.end = end; r.lvl = lvl; r.px = px; r.side = side; r.x = x; r.vol = 100; return r; }
int main(int argc, char** argv) {
    sqm::focus() = false;   // (1.9.0) the legacy rules below; the focus tests switch it on
    if (argc > 1) {   // replay: lines "C key h l c xU xD hlU hlD" / "R end side x px lvl"
        Sess s; std::ifstream f(argv[1]); std::string ln;
        while (std::getline(f, ln)) { std::istringstream is(ln); char t; is >> t;
            if (t == 'C') { long long k; double h, l, c, xu, xd; int a, b, mu = 0, md = 0; is >> k >> h >> l >> c >> xu >> xd >> a >> b; is >> mu >> md; add(s, k, h, l, c, xu, xd); { double op = 0; is >> op; if (op > 0) s.o.push_back(op); }   /* (1.5.0) an 11th field = the open */ s.hlU.back() = a; s.hlD.back() = b; s.hmU.back() = mu; s.hmD.back() = md; }
            else if (t == 'L') { long long k; std::vector<long long> v(6); is >> k >> v[0] >> v[1] >> v[2] >> v[3] >> v[4] >> v[5]; if (s.lot.size() < s.key.size()) s.lot.resize(s.key.size()); for (int q = 0; q < s.n; ++q) if (s.key[(size_t)q] == k) s.lot[(size_t)q] = v; }
            else if (t == 'P') { is >> s.hLots; }
            else if (t == 'R') { long long e; int sd; double x, px; std::string lv; is >> e >> sd >> x >> px >> lv; s.runs.push_back(kr(e, lv.c_str(), px, sd, x)); } }
        auto estr = [&](const std::vector<sqm::Emit>& E) { std::string o; for (const sqm::Emit& e : E) { o += " " + std::to_string(s.key[(size_t)e.bar]) + ":" + sqm::label(e.m) + (e.m.dir > 0 ? "+" : "-"); } return o; };
        if (!s.lot.empty()) s.lot.resize(s.key.size());
        for (int i = 0; i < s.n; ++i) { Src S{ &s, i }; const std::string v = estr(sqm::decideAt(S, i, 0)); Src F{ &s, s.n - 1 }; const std::string w = estr(sqm::decideAt(F, i, 0));
            if (v != w) { std::cout << "REPAINT " << s.key[(size_t)i] << "\n"; return 2; }
            if (!v.empty() && !std::getenv("STRIP")) { std::cout << s.key[(size_t)i] << v << "\n"; } }
        if (std::getenv("STRIP")) { Src F{ &s, s.n - 1 }; const std::vector<sqm::Piv> PV = sqm::pivots(F, 0, s.n - 1);   // the stops strip + its no-repaint check (the series cut at i gives the same value)
            for (int i = 0; i < s.n; ++i) { const double a = sqm::stopVal(F, PV, i, 1, 0), b = sqm::stopVal(F, PV, i, -1, 0); Src C{ &s, i }; const std::vector<sqm::Piv> PC = sqm::pivots(C, 0, i);
                if (a != sqm::stopVal(C, PC, i, 1, 0) || b != sqm::stopVal(C, PC, i, -1, 0)) { std::cout << "REPAINT " << s.key[(size_t)i] << "\n"; return 2; }
                const bool ua = sqm::stopUsedFirst(F, PV, i, 1, 0), ub = sqm::stopUsedFirst(F, PV, i, -1, 0); if (ua != sqm::stopUsedFirst(C, PC, i, 1, 0) || ub != sqm::stopUsedFirst(C, PC, i, -1, 0)) { std::cout << "REPAINT U " << s.key[(size_t)i] << "\n"; return 2; }
                if (a > 0 || b > 0) std::cout << s.key[(size_t)i] << " " << (a >= b ? "sell " : "buy ") << (a >= b ? a : b) << "\n";
                else if (ua || ub) std::cout << s.key[(size_t)i] << " " << (ua ? "sell " : "buy ") << "U\n"; } }
        return 0;
    }
    // 1. the sequence: SR on the run candle, U on the next quiet push, HL + R on the reclaim candle, nothing twice
    { Sess s; for (int i = 0; i < 6; ++i) add(s, 1000 + i * 180, 105, 101, 103);
      add(s, 2080, 103, 98, 99, 1, 3.0); add(s, 2260, 100, 97.5, 99, 1, 0.4); add(s, 2440, 102, 99, 101.5); add(s, 2620, 103, 101, 102); add(s, 2800, 102, 99, 99.5); add(s, 2980, 102, 99, 101);  add(s, 3160, 102, 99, 99.0); add(s, 3340, 102, 99, 101);
      s.runs.push_back(kr(2080, "PDL", 100.0, -1, 3.0)); s.hlU[8] = 1; s.hlU[9] = 1; s.fu[8] = 1; s.fu[9] = 1; s.hmU[8] = 1;
      const char* want[] = { "", "", "", "", "", "", "SR+", "U+", "R+ H+ HL+ F+", "", "", "R+", "", "" };
      for (int i = 0; i < s.n; ++i) { Src S{ &s, i }; eq(str(sqm::marks(S, i, 0)), want[i], "sequence"); }
      Src S{ &s, 8 }; eq(str(sqm::drawn(sqm::marks(S, 8, 0))), "R+ H+", "two drawn by priority"); }
    // 2. SR and R on one candle; the mirror above a high; a MenthorQ-only / VWAP level is not a run; a weak run is not a run
    { Sess s; for (int i = 0; i < 6; ++i) add(s, 1000 + i * 180, 105, 101, 103); add(s, 2080, 103, 99, 101, 1, 3);
      s.runs.push_back(kr(2080, "CR/GW0+LL", 100.0, -1, 2.5)); Src S{ &s, 6 }; eq(str(sqm::marks(S, 6, 0)), "SR+", "a RED candle that closes back above the level is no reclaim (1.5.0)"); eq(sqm::keyRun(s.runs, 2080, 1, 1.0).lvl, "LonLO", "price name"); }
    { Sess s; for (int i = 0; i < 6; ++i) add(s, 1000 + i * 180, 105, 101, 103); add(s, 2080, 111, 104, 110.5, 3, 1); add(s, 2260, 112, 108, 109);
      s.runs.push_back(kr(2080, "ONH", 110.0, 1, 2.0)); Src A{ &s, 6 }; eq(str(sqm::marks(A, 6, 0)), "SR-", "mirror SR"); Src B{ &s, 7 }; eq(str(sqm::marks(B, 7, 0)), "R-", "mirror R"); }
    { Sess s; for (int i = 0; i < 6; ++i) add(s, 1000 + i * 180, 105, 101, 103); add(s, 2080, 105, 99, 101);
      s.runs.push_back(kr(2080, "CR/GW0", 100.0, -1, 4.0)); s.runs.push_back(kr(2080, "VWAP+1", 100.0, -1, 4.0)); s.runs.push_back(kr(2080, "PDL", 100.0, -1, 1.4)); s.runs.push_back(kr(2080, "PFL", 100.0, -1, 1.6));
      Src S{ &s, 6 }; eq(str(sqm::marks(S, 6, 0)), "", "no price level / weak (1.6 < 1.7 typical)"); s.minRel = 0.9; eq(str(sqm::marks(S, 6, 0)), "SR+", "tuned minimum"); }
    // 3. the window: a step WINDOW + 1 candles after the run does not print
    { Sess s; for (int i = 0; i < 6; ++i) add(s, 1000 + i * 180, 105, 101, 103); add(s, 2080, 103, 98, 99, 1, 3);
      for (int i = 0; i < 9; ++i) { add(s, 2260 + i * 180, 99.5, 98.5, 99); }
      add(s, 2260 + 9 * 180, 102, 99, 101);
      s.runs.push_back(kr(2080, "PDL", 100.0, -1, 3.0)); Src A{ &s, 14 }; eq(str(sqm::marks(A, 14, 0)), "", "inside window, no step"); Src B{ &s, 16 }; eq(str(sqm::marks(B, 16, 0)), "", "reclaim after the window"); }
    // 4. the record: round trip, bad lines, the watermark, a candle decided once
    { sqm::Store S; std::vector<sqm::Mark> v(2); v[0].code = sqm::SR; v[0].dir = 1; v[0].v = 29337; v[1].code = sqm::R; v[1].dir = 1;
      eq(sqm::decide(S, 500, v) ? "y" : "n", "y", "decide"); eq(sqm::decide(S, 500, std::vector<sqm::Mark>()) ? "y" : "n", "n", "decide once"); eq(sqm::decide(S, 680, std::vector<sqm::Mark>()) ? "y" : "n", "y", "empty candle moves the watermark");
      const std::string d = sqm::dump(S); eq(d, "SQM|1\nW|680\n500|SR|1|29337\n500|R|1\n", "dump"); long long bad = 0; const sqm::Store L = sqm::load(d + "junk\n9|ZZ|1\n700|U|2\n", &bad);
      eq(sqm::dump(L), d, "round trip"); eq(std::to_string(bad), "3", "bad lines"); long long b2 = 0; const sqm::Store Fo = sqm::load("SEQ|1\n500|SR|1\n", &b2); eq(std::to_string(Fo.m.size()) + std::to_string(b2), "01", "foreign file refused"); }
    // 5. (1.1.0) the local sequence: a pivot low swept on a 1.2x burst and closed back = sr on the burst candle + r on the reclaim candle, in
    //    lower case; the same sweep that keeps going (no close back in 3 candles) = a breakout, nothing; a quiet sweep = nothing
    { auto mk = [](double b2, double c3, double c4, double c5, double c6) { Sess s; const double H[] = { 110, 111, 112, 113, 112, 108, 105, 107, 109, 111, 113, 114, 113, 110 }, L[] = { 108, 109, 110, 111, 107, 104, 103, 104, 106, 108, 110, 111, 108, 105 };
          for (int i = 0; i < 14; ++i) add(s, 1000 + i * 180, H[i], L[i], (H[i] + L[i]) / 2, 0.5, 0.5);   // up, a pivot low 103 at candle 6 (confirmed at 9), up again, turning down
          add(s, 1000 + 14 * 180, 106, 102, c3, 1, b2); add(s, 1000 + 15 * 180, 104, 101, c4, 0.5, 0.9); add(s, 1000 + 16 * 180, 105, 100.5, c5, 0.5, 0.9); add(s, 1000 + 17 * 180, 106, 100, c6, 0.5, 0.9); return s; };
      auto all = [](const Sess& s) { std::string o; for (int i = 0; i < s.n; ++i) { Src S{ &s, i }; for (const sqm::Emit& e : sqm::decideAt(S, i, 0)) { o += std::to_string(e.bar) + sqm::name(e.m.code, e.m.loc) + (e.m.dir > 0 ? "+ " : "- "); } } return o; };
      eq(all(mk(1.2, 102.5, 104, 104, 104)), "", "(1.7.0) a RED close under the swept low = a breakdown, not a sweep (and the high at 11 had no buy-stop burst: no sr-)");
      eq(all(mk(1.2, 102.5, 102, 101, 100.5)), "", "breakout under the low: no close back in 3 candles, no sr+");
      eq(all(mk(0.8, 103.5, 104, 104, 104)), "", "(1.7.0) quiet sweep: no stops fired on the crossing candle, no sr");
      eq(all(mk(1.2, 103.5, 104, 104, 104)), "14sr+ 15r+ ", "stops fired on the crossing candle; closed back above on a red candle: the reclaim is the next green one (1.5.0)"); }
    // 6. (1.2.0) the hit back on the run itself, with its strength
    { Sess s; for (int i = 0; i < 6; ++i) add(s, 1000 + i * 180, 105, 101, 103);
      add(s, 2080, 103, 98, 99, 1, 3.0); add(s, 2260, 100, 97.5, 99, 1, 0.9); add(s, 2440, 102, 99, 101.5); add(s, 2620, 103, 101, 102);
      s.runs.push_back(kr(2080, "PDL", 100.0, -1, 3.0)); s.hbU[7] = 400; s.hbD[7] = 100; s.hbU[8] = 100;
      auto all = [](const Sess& q) { std::string o; for (int i = 0; i < q.n; ++i) { Src S{ &q, i }; for (const sqm::Emit& e : sqm::decideAt(S, i, 0)) { o += std::to_string(e.bar) + sqm::label(e.m) + (e.m.dir > 0 ? "+ " : "- "); } } return o; };
      eq(all(s), "6SR+ 8R+ ", "a 0.5x hit back: no letter");   // 500 lots vs 100, size 1000 = 0.5
      { Src S{ &s, 8 }; const sqm::Live lv = sqm::liveRun(S, 8, 0); long long d = 0, p = 0; const double x = sqm::hitX(S, lv.a, 8, lv.dir, nullptr, &d, &p); char b[64]; std::snprintf(b, sizeof b, "%d %d %d %.2f %lld %lld", lv.ok ? 1 : 0, lv.a, lv.rec ? 1 : 0, x, d, p); eq(b, "1 6 1 0.50 500 100", "liveRun + strength for the line / read"); }
      s.hbU[7] = 100; s.hbU[8] = 50; eq(all(s), "6SR+ 8R+ ", "under 0.2x: no H");
      s.hbU[9] = 2000; eq(all(s), "6SR+ 8R+ ", "big orders alone make no letter (1.3.0)");
      s.hmU[9] = 1; eq(all(s), "6SR+ 8R+ ", "a bright bar on a candle that does not trade at the level: no H");   // candle 9 low 101 > 100
      s.hmU[9] = 0; s.hmU[8] = 1; s.hmD[7] = 1; eq(all(s), "6SR+ 8R+ 8H+ ", "H = the bright bar on the defender's side at the level");   // 2150 lots vs 100
      s.hmU[7] = 1; eq(all(s), "6SR+ 7H+ 8R+ ", "the first candle that meets it");
      std::vector<sqm::Mark> v(3); v[0].code = sqm::SR; v[1].code = sqm::R; v[2].code = sqm::H; v.push_back(v[2]); v[3].code = sqm::HL; eq(std::to_string(sqm::drawn(v).size()), "3", "SR + R + H on one candle draw all three");
      v.erase(v.begin()); eq(std::to_string(sqm::drawn(v).size()), "2", "otherwise two"); }
    { Sess s; const double H[] = { 110, 111, 112, 113, 112, 108, 105, 107, 109, 111, 113, 114, 113, 110 }, L[] = { 108, 109, 110, 111, 107, 104, 103, 104, 106, 108, 110, 111, 108, 105 };
      for (int i = 0; i < 14; ++i) add(s, 1000 + i * 180, H[i], L[i], (H[i] + L[i]) / 2, 0.5, 0.5);
      add(s, 1000 + 14 * 180, 106, 102, 103.5, 1, 1.2); add(s, 1000 + 15 * 180, 104, 101, 103.2, 0.5, 0.9); add(s, 1000 + 16 * 180, 105, 100.5, 104, 0.5, 2.0); add(s, 1000 + 17 * 180, 106, 103.5, 105, 0.5, 0.9);
      s.hbU[16] = 600; s.hbU[14] = 900;   // the low is on candle 16 (the reclaim candle, also the biggest burst): its 600 lots count, candle 14's do not
      std::string o; for (int i = 0; i < s.n; ++i) { Src S{ &s, i }; for (const sqm::Emit& e : sqm::decideAt(S, i, 0)) { o += std::to_string(e.bar) + sqm::label(e.m) + (e.m.dir > 0 ? "+ " : "- "); } }
      eq(o, "16sr+ 16r+ ", "local: a 0.6x hit back has no letter; sr on the crossing candle with the biggest stops burst (1.7.0)");
      { Src S{ &s, 16 }; const sqm::Live lv = sqm::liveRun(S, 16, 0); char b[64]; std::snprintf(b, sizeof b, "%d %d %d %.2f", lv.loc ? 1 : 0, lv.a, lv.rec ? 1 : 0, sqm::hitX(S, lv.a, 16, lv.dir)); eq(b, "1 14 1 0.60", "local liveRun"); }
      s.hbU[16] = 0; s.hmU[15] = 1; s.hlU[16] = 1; o.clear(); for (int i = 0; i < s.n; ++i) { Src S{ &s, i }; for (const sqm::Emit& e : sqm::decideAt(S, i, 0)) { o += std::to_string(e.bar) + sqm::label(e.m) + (e.m.dir > 0 ? "+ " : "- "); } }
      eq(o, "16sr+ 16r+ 15h+ 16hl+ ", "local: h (bright bar) back on its candle, hl (dark bar) on the reclaim candle"); }
    // 7. (1.4.0) the stops strip: a value only while the candle trades beyond a broken level, on that level's side, 1.0+
    { Sess s; for (int i = 0; i < 6; ++i) add(s, 1000 + i * 180, 105, 101, 103, 2.0, 2.0);   // bursts away from any level: blank
      add(s, 2080, 103, 98, 99, 1, 3.0); add(s, 2260, 100, 97.5, 99, 1, 0.4); add(s, 2440, 102, 99, 101.5, 1, 1.3); add(s, 2620, 103, 99.5, 102, 1, 1.4); add(s, 2800, 102, 99, 99.5, 1, 1.5);
      s.runs.push_back(kr(2080, "PDL", 100.0, -1, 3.0)); s.runs.push_back(kr(2080, "VWAP+1", 104.0, 1, 3.0));
      std::string o; Src S{ &s, s.n - 1 }; const std::vector<sqm::Piv> PV = sqm::pivots(S, 0, s.n - 1);
      for (int i = 0; i < s.n; ++i) { char b[32]; std::snprintf(b, sizeof b, "%.1f/%.1f ", sqm::stopVal(S, PV, i, 1, 0), sqm::stopVal(S, PV, i, -1, 0)); o += b; }
      eq(o, "0.0/0.0 0.0/0.0 0.0/0.0 0.0/0.0 0.0/0.0 0.0/0.0 3.0/0.0 0.0/0.0 1.3/0.0 1.4/0.0 1.5/0.0 ", "strip: the break candle, blank under 1.0, then every candle under the level inside 5 candles, no VWAP level");
      std::string u; for (int i = 0; i < s.n; ++i) u += sqm::stopUsed(S, PV, i, 1, 0) || sqm::stopUsed(S, PV, i, -1, 0) ? "U" : "."; eq(u, ".......U...", "strip U: under the level after the stops fired, on a burst under 0.75"); }
    // 8. (1.4.3) a level price falls through from far beyond is not a run; a second push just past a level poked 2 candles earlier is
    { Sess s; for (int i = 0; i < 8; ++i) add(s, 1000 + i * 180, 130, 126, 128);                     // 4-point candles far above both levels
      add(s, 2440, 128, 98, 100, 3, 3);                                                              // the flush: down through 101 and 100.5, back to 100
      add(s, 2620, 104, 99, 103, 3, 0.5);                                                            // back up through 101
      s.runs.push_back(kr(2440, "PHH", 101.0, 1, 4.0)); s.runs.push_back(kr(2440, "HrLO", 100.5, -1, 4.0)); s.runs.push_back(kr(2620, "PHH", 101.0, 1, 4.0));
      std::string o; for (int i = 0; i < s.n; ++i) { Src S{ &s, i }; for (const sqm::Emit& e : sqm::decideAt(S, i, 0)) { o += std::to_string(e.bar) + sqm::label(e.m) + (e.m.dir > 0 ? "+ " : "- "); } }
      eq(o, "8SR+ 9R+ ", "flush: sell stops under the hour low are a run; the high it fell through is not, on the way down or back up");
      Src S{ &s, s.n - 1 }; const std::vector<sqm::Piv> PV = sqm::pivots(S, 0, s.n - 1); char b[48]; std::snprintf(b, sizeof b, "%.1f %.1f %.1f", sqm::stopVal(S, PV, 8, 1, 0), sqm::stopVal(S, PV, 8, -1, 0), sqm::stopVal(S, PV, 9, -1, 0)); eq(b, "4.0 0.0 0.0", "strip: the run's own burst under the hour low; no buy-stop value on the level it fell through"); }
    { Sess s; for (int i = 0; i < 8; ++i) add(s, 1000 + i * 180, 108, 104, 106); add(s, 2440, 112, 106, 109); add(s, 2620, 110.5, 107, 108); add(s, 2800, 115, 108, 114, 3, 1);
      s.runs.push_back(kr(2800, "AsiaHI", 110.0, 1, 4.0)); Src S{ &s, 10 }; eq(str(sqm::marks(S, 10, 0)), "SR-", "second push: poked 2 points over the level 2 candles earlier, still a run"); }
    // 9. (1.5.1) a level price traded 2 points above 6 candles ago, came back under and crosses again: not untouched, not a run
    { Sess s; for (int i = 0; i < 8; ++i) add(s, 1000 + i * 180, 108, 104, 106); add(s, 2440, 112, 106, 111); for (int i = 0; i < 5; ++i) add(s, 2620 + i * 180, 109.5, 106, 108); add(s, 3520, 115, 108, 114, 3, 1);
      s.runs.push_back(kr(3520, "HrHI", 110.0, 1, 4.0)); Src S{ &s, 14 }; eq(str(sqm::marks(S, 14, 0)), "", "re-crossed level: no run"); const std::vector<sqm::Piv> PV = sqm::pivots(S, 0, 14); char b[16]; std::snprintf(b, sizeof b, "%.1f", sqm::stopVal(S, PV, 14, -1, 0)); eq(b, "0.0", "re-crossed level: no strip value"); }
    // 10. (1.6.0) sides: sell stops only under a low, buy stops only over a high
    { eq(sqm::sideName("VAH/AsiaLO", -1), "AsiaLO", "the low of a joined name"); eq(sqm::sideName("VAH/AsiaLO", 1), "VAH", "the high of a joined name"); eq(sqm::sideName("ONH/LonHI+ONH/LH/HrHI", -1), "", "no low in the name");
      eq(sqm::sideName("Open", -1) + sqm::sideName("Open", 1) + sqm::sideName("CR/GW0+VWAP-1", -1), "", "the Open and options / VWAP names are no stop level"); eq(sqm::sideName("LL/HrLO+LonLO+PHL", -1), "LonLO", "LL = LonLO"); eq(sqm::sideName("PHH", 1) + sqm::sideName("AL", -1) + sqm::sideName("PDL", 1), "PhrHAL", "short names");
      Sess s; for (int i = 0; i < 6; ++i) add(s, 1000 + i * 180, 105, 101, 103); add(s, 2080, 103, 98, 99, 1, 3.0); s.runs.push_back(kr(2080, "PDH", 100.0, -1, 3.0));
      Src S{ &s, 6 }; eq(str(sqm::marks(S, 6, 0)), "", "sell stops under a HIGH: no run"); const std::vector<sqm::Piv> PV = sqm::pivots(S, 0, 6); char b[16]; std::snprintf(b, sizeof b, "%.1f", sqm::stopVal(S, PV, 6, 1, 0)); eq(b, "0.0", "and no strip value"); }
    // 11. (1.6.1) the local f: big fuel beyond the broken swing, on its own candle
    { Sess s; const double H[] = { 110, 111, 112, 113, 112, 108, 105, 107, 109, 111, 113, 114, 113, 110 }, L[] = { 108, 109, 110, 111, 107, 104, 103, 104, 106, 108, 110, 111, 108, 105 };
      for (int i = 0; i < 14; ++i) add(s, 1000 + i * 180, H[i], L[i], (H[i] + L[i]) / 2, 0.5, 0.5);
      add(s, 1000 + 14 * 180, 106, 102, 103.5, 1, 1.2); add(s, 1000 + 15 * 180, 104, 101, 103.2, 0.5, 0.9); add(s, 1000 + 16 * 180, 105, 100.5, 104, 0.5, 2.0); add(s, 1000 + 17 * 180, 106, 103.5, 105, 0.5, 0.9);
      s.fu[15] = 1; s.fu[16] = 1; std::string o; for (int i = 0; i < s.n; ++i) { Src S{ &s, i }; for (const sqm::Emit& e : sqm::decideAt(S, i, 0)) { o += std::to_string(e.bar) + sqm::label(e.m) + (e.m.dir > 0 ? "+ " : "- "); } }
      eq(o, "16sr+ 16r+ 15f+ ", "local f on the first candle with big fuel, once per run"); }
    // 12. (1.7.0) A / E on the reclaim candle, from the push against the swing leg; the thin extreme; the strip on crossing candles only
    { auto mk = [](int seP, int buP, double vp, double vn) { Sess s; const double H[] = { 110, 111, 112, 113, 112, 108, 105, 107, 109, 111, 113, 114, 113, 110 }, L[] = { 108, 109, 110, 111, 107, 104, 103, 104, 106, 108, 110, 111, 108, 105 };
          for (int i = 0; i < 14; ++i) add(s, 1000 + i * 180, H[i], L[i], (H[i] + L[i]) / 2, 0.5, 0.5);
          add(s, 1000 + 14 * 180, 106, 102, 103.5, 1, 1.2); add(s, 1000 + 15 * 180, 104, 101, 104, 0.5, 0.9);
          for (int i = 4; i <= 6; ++i) { s.se[(size_t)i] = 300; s.bu[(size_t)i] = 100; }   // the swing leg (after the 113 high at 3 to the 103 low at 6): delta 600, volume 1200
          for (int i = 12; i <= 15; ++i) { s.se[(size_t)i] = seP; s.bu[(size_t)i] = buP; }  // the push (after the 114 high at 11 to the reclaim at 15)
          s.vp[15] = vp; s.vn[15] = vn; return s; };
      auto all = [](const Sess& s) { std::string o; for (int i = 0; i < s.n; ++i) { Src S{ &s, i }; for (const sqm::Emit& e : sqm::decideAt(S, i, 0)) { o += std::to_string(e.bar) + sqm::label(e.m) + (e.m.dir > 0 ? "+ " : "- "); } } return o; };
      eq(all(mk(400, 100, 0, 0)), "15A+ 14sr+ 15r+ ", "A: push delta 1200 = 2.0x, volume 2000 = 1.7x the swing leg");
      eq(all(mk(80, 60, 0, 0)), "15E+ 14sr+ 15r+ ", "E: push delta 80 = 0.13x, volume 560 = 0.47x");
      eq(all(mk(200, 100, 0, 0)), "14sr+ 15r+ ", "neither: 0.67x delta, 1.0x volume");
      eq(all(mk(200, 100, 100, 90)), "15E+ 14sr+ 15r+ ", "E: a thin extreme (30 per price at the low against 100 average)");
      eq(all(mk(200, 100, 100, 200)), "14sr+ 15r+ ", "not thin (67 per price)");
      { Sess q = mk(400, 100, 0, 0); q.xD[14] = 0.8; eq(all(q), "15A+ ", "A without stops: no sr, the A stays"); }
      { Sess q = mk(400, 100, 0, 0); Src S{ &q, 15 }; std::vector<sqm::Mark> v; for (const sqm::Emit& e : sqm::decideAt(S, 15, 0)) if (e.bar == 15) v.push_back(e.m); eq(str(sqm::drawn(v)), "A+ R+", "A drawn first"); }
      { Sess q = mk(200, 100, 0, 0); q.xD[14] = 1.3; q.xD[15] = 2.0; add(q, 1000 + 16 * 180, 102.8, 101.5, 102.7, 0.5, 2.5);   // 16: under the level, not crossing it
        Src S{ &q, q.n - 1 }; const std::vector<sqm::Piv> PV = sqm::pivots(S, 0, q.n - 1); char b[48]; std::snprintf(b, sizeof b, "%.1f %.1f %.1f", sqm::stopVal(S, PV, 14, 1, 0), sqm::stopVal(S, PV, 15, 1, 0), sqm::stopVal(S, PV, 16, 1, 0));
        eq(b, "1.3 2.0 0.0", "strip: crossing candles only for a swing (16 trades under it without crossing)"); }
      // 13. (1.8.0) the E needs its reclaim candle (15, close 104) to close above the session VWAP; unknown VWAP keeps it; the A is untouched
      { Sess q = mk(80, 60, 0, 0); q.vw.assign((size_t)q.n, 0.0); q.vw[15] = 105.0; eq(all(q), "14sr+ 15r+ ", "E dropped: the reclaim closed 104 under the VWAP 105"); }
      { Sess q = mk(80, 60, 0, 0); q.vw.assign((size_t)q.n, 0.0); q.vw[15] = 103.0; eq(all(q), "15E+ 14sr+ 15r+ ", "E kept: the reclaim closed 104 over the VWAP 103"); }
      { Sess q = mk(400, 100, 0, 0); q.vw.assign((size_t)q.n, 0.0); q.vw[15] = 105.0; eq(all(q), "15A+ 14sr+ 15r+ ", "the A keeps no VWAP rule"); } }
    // 20. (1.9.0) FOCUS mode: key levels only, A on the run candle, HL from the defender's book (run candle + 2), no H, no local letters
    sqm::focus() = true;
    { auto mk = [](double runSell, double runClose, double bk1, int hm) { Sess s; for (int i = 0; i < 22; ++i) { add(s, 1000 + i * 180, 105, 101, 103); s.se.back() = 100; s.bu.back() = 100; }
          add(s, 1000 + 22 * 180, 103, 98, runClose, 1, 3); s.se.back() = (long long)runSell; s.bu.back() = 100;
          add(s, 1000 + 23 * 180, 104, 100.5, 103.5); add(s, 1000 + 24 * 180, 105, 103, 104.5); add(s, 1000 + 25 * 180, 105, 103, 104);
          s.bkU.assign((size_t)s.n, 0.0); s.bkU[23] = bk1; s.hmU[23] = hm; s.runs.push_back(kr(1000 + 22 * 180, "PDL", 100.0, -1, 3.0)); return s; };
      auto seq = [](const Sess& s) { std::string o; for (int i = 22; i < s.n; ++i) { Src S{ &s, i }; for (const sqm::Emit& e : sqm::decideAt(S, i, 0)) o += std::to_string(e.bar) + ":" + sqm::label(e.m) + (e.m.dir > 0 ? "+ " : "- "); } return o; };
      { const Sess s = mk(300, 101, 2.5, 1); eq(seq(s), "22:SR+ 22:A+ 23:R+ 23:HL+ ", "SR + A on the run candle (3x sellers, closed back above), HL + R next candle, no H"); }
      { const Sess s = mk(300, 99.5, 0, 0); eq(seq(s), "22:SR+ 23:R+ ", "closed beyond the level: no A; no book: no HL"); }
      { const Sess s = mk(150, 101, 1.5, 0); eq(seq(s), "22:SR+ 23:R+ ", "1.5x sellers / 1.5x book: no A, no HL"); }
      { Sess s = mk(150, 101, 0, 0); s.bkU[24] = 3.0; eq(seq(s), "22:SR+ 23:R+ 24:HL+ ", "HL on the run candle + 2 still counts"); }
      { Sess s = mk(150, 101, 0, 0); s.bkU[25] = 3.0; eq(seq(s), "22:SR+ 23:R+ ", "HL on the run candle + 3: too late"); }
      { Sess s = mk(300, 101, 2.5, 1); s.runs[0].lvl = "VAL"; eq(seq(s), "", "(1.9.1) a run under VAL (volume level) is no major stop run"); s.runs[0].lvl = "LL+VWAP-1"; eq(seq(s), "22:SR+ 22:A+ 23:R+ 23:HL+ ", "(1.9.1) LonLO counts"); }
      // drawn(): no local / H / E, SR > A > HL > R > U > F, at most 3
      { std::vector<sqm::Mark> v; for (int c : { sqm::F, sqm::R, sqm::H, sqm::HL, sqm::A, sqm::SR }) { sqm::Mark m; m.code = c; m.dir = 1; v.push_back(m); } sqm::Mark lo; lo.code = sqm::SR; lo.loc = true; v.push_back(lo);
        eq(str(sqm::drawn(v)), "SR+ A+ HL+", "drawn order / cap"); }
      // runState(): bright with A / HL on the SR candle .. +2, grey without, -1 with no SR
      { std::map<int, std::vector<sqm::Mark> > M; auto mm = [](int c, int d) { sqm::Mark m; m.code = c; m.dir = d; return m; };
        M[10] = { mm(sqm::SR, 1) }; M[11] = { mm(sqm::R, 1) }; M[12] = { mm(sqm::HL, 1) }; M[20] = { mm(sqm::SR, -1) }; M[21] = { mm(sqm::R, -1) }; M[24] = { mm(sqm::HL, -1) };
        auto get = [&](int q) -> const std::vector<sqm::Mark>* { const auto it = M.find(q); return it == M.end() ? nullptr : &it->second; };
        eq(std::to_string(sqm::runState(get, 11, 1, 0)) + std::to_string(sqm::runState(get, 21, -1, 0)) + std::to_string(sqm::runState(get, 5, 1, 0)), "10-1", "runState bright / grey (HL at +4 too late) / none"); }
    }
    std::cout << (fails ? "FAILED " : "all passed ") << fails << "\n"; return fails ? 1 : 0;
}
