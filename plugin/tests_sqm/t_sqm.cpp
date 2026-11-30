// tests for SeqMarks.h 1.0.0: synthetic rule checks + a replay mode (t_sqm <dump>) that prints the marks of a recorded session for the
// cross-check against the independent Python replay; no-repaint: marks(i) on the full series == marks(i) on the series cut at i.
#include "SeqMarks.h"
#include <fstream>
#include <iostream>
#include <sstream>
struct Sess { std::vector<long long> key; std::vector<double> c, l, h, xU, xD; std::vector<int> hlU, hlD, hbU, hbD, fu; std::vector<prd::KeyRun> runs; int n = 0; double minRel = 1.0; };
struct Src { const Sess* s; int cut;
    bool ok(int k) const { return k >= 0 && k < s->n && k <= cut; }
    double c(int k) const { return s->c[(size_t)k]; } double l(int k) const { return s->l[(size_t)k]; } double h(int k) const { return s->h[(size_t)k]; }
    sqm::Run run(int k, int dir) const { std::vector<prd::KeyRun> r; for (const prd::KeyRun& q : s->runs) if (q.end <= s->key[(size_t)cut]) r.push_back(q); return sqm::keyRun(r, s->key[(size_t)k], dir, s->minRel); }
    bool hl(int k, int dir) const { return (dir > 0 ? s->hlU : s->hlD)[(size_t)k] != 0; }
    bool hb(int k, int dir) const { return (dir > 0 ? s->hbU : s->hbD)[(size_t)k] != 0; }
    double burst(int k, int dir) const { return dir > 0 ? s->xD[(size_t)k] : s->xU[(size_t)k]; }
    bool fuel(int k0, int k, int) const { return s->fu[(size_t)k] != 0 && k >= k0; } };
static void add(Sess& s, long long key, double h, double l, double c, double xU = 1, double xD = 1) { s.key.push_back(key); s.h.push_back(h); s.l.push_back(l); s.c.push_back(c); s.xU.push_back(xU); s.xD.push_back(xD); s.hlU.push_back(0); s.hlD.push_back(0); s.hbU.push_back(0); s.hbD.push_back(0); s.fu.push_back(0); s.n++; }
static std::string str(const std::vector<sqm::Mark>& v) { std::string o; for (const sqm::Mark& m : v) { if (!o.empty()) o += " "; o += sqm::name(m.code); o += m.dir > 0 ? "+" : "-"; } return o; }
static int fails = 0;
static void eq(const std::string& a, const std::string& b, const char* what) { if (a != b) { ++fails; std::cout << "FAIL " << what << ": got [" << a << "] want [" << b << "]\n"; } }
static prd::KeyRun kr(long long end, const char* lvl, double px, int side, double x) { prd::KeyRun r; r.end = end; r.lvl = lvl; r.px = px; r.side = side; r.x = x; r.vol = 100; return r; }
int main(int argc, char** argv) {
    if (argc > 1) {   // replay: lines "C key h l c xU xD hlU hlD" / "R end side x px lvl"
        Sess s; std::ifstream f(argv[1]); std::string ln;
        while (std::getline(f, ln)) { std::istringstream is(ln); char t; is >> t;
            if (t == 'C') { long long k; double h, l, c, xu, xd; int a, b; is >> k >> h >> l >> c >> xu >> xd >> a >> b; add(s, k, h, l, c, xu, xd); s.hlU.back() = a; s.hlD.back() = b; }
            else if (t == 'R') { long long e; int sd; double x, px; std::string lv; is >> e >> sd >> x >> px >> lv; s.runs.push_back(kr(e, lv.c_str(), px, sd, x)); } }
        for (int i = 0; i < s.n; ++i) { Src S{ &s, i }; const std::vector<sqm::Mark> v = sqm::marks(S, i, 0); Src F{ &s, s.n - 1 }; const std::vector<sqm::Mark> w = sqm::marks(F, i, 0);
            if (str(v) != str(w)) { std::cout << "REPAINT " << s.key[(size_t)i] << "\n"; return 2; }
            if (!v.empty()) { std::cout << s.key[(size_t)i] << " " << str(v) << "\n"; } }
        return 0;
    }
    // 1. the sequence: SR on the run candle, U on the next quiet push, HL + R on the reclaim candle, nothing twice
    { Sess s; for (int i = 0; i < 6; ++i) add(s, 1000 + i * 180, 105, 101, 103);
      add(s, 2080, 103, 98, 99, 1, 3.0); add(s, 2260, 100, 97.5, 99, 1, 0.4); add(s, 2440, 102, 99, 101.5); add(s, 2620, 103, 101, 102); add(s, 2800, 102, 99, 99.5); add(s, 2980, 102, 99, 101);  add(s, 3160, 102, 99, 99.0); add(s, 3340, 102, 99, 101);
      s.runs.push_back(kr(2080, "PDL", 100.0, -1, 3.0)); s.hlU[8] = 1; s.hlU[9] = 1; s.fu[8] = 1; s.fu[9] = 1; s.hbU[9] = 1;
      const char* want[] = { "", "", "", "", "", "", "SR+", "U+", "R+ HL+ F+", "H+", "", "R+", "", "" };
      for (int i = 0; i < s.n; ++i) { Src S{ &s, i }; eq(str(sqm::marks(S, i, 0)), want[i], "sequence"); }
      Src S{ &s, 8 }; eq(str(sqm::drawn(sqm::marks(S, 8, 0))), "R+ HL+", "two drawn by priority"); }
    // 2. SR and R on one candle; the mirror above a high; a MenthorQ-only / VWAP level is not a run; a weak run is not a run
    { Sess s; for (int i = 0; i < 6; ++i) add(s, 1000 + i * 180, 105, 101, 103); add(s, 2080, 103, 99, 101, 1, 3);
      s.runs.push_back(kr(2080, "CR/GW0+LL", 100.0, -1, 2.5)); Src S{ &s, 6 }; eq(str(sqm::marks(S, 6, 0)), "SR+ R+", "same candle"); eq(sqm::keyRun(s.runs, 2080, 1, 1.0).lvl, "LonLO", "price name"); }
    { Sess s; for (int i = 0; i < 6; ++i) add(s, 1000 + i * 180, 105, 101, 103); add(s, 2080, 111, 104, 110.5, 3, 1); add(s, 2260, 112, 108, 109);
      s.runs.push_back(kr(2080, "ONH", 110.0, 1, 2.0)); Src A{ &s, 6 }; eq(str(sqm::marks(A, 6, 0)), "SR-", "mirror SR"); Src B{ &s, 7 }; eq(str(sqm::marks(B, 7, 0)), "R-", "mirror R"); }
    { Sess s; for (int i = 0; i < 7; ++i) add(s, 1000 + i * 180, 105, 99, 101);
      s.runs.push_back(kr(2080, "CR/GW0", 100.0, -1, 4.0)); s.runs.push_back(kr(2080, "VWAP+1", 100.0, -1, 4.0)); s.runs.push_back(kr(2080, "PDL", 100.0, -1, 1.4)); s.runs.push_back(kr(2080, "PFL", 100.0, -1, 1.6));
      Src S{ &s, 6 }; eq(str(sqm::marks(S, 6, 0)), "", "no price level / weak (1.6 < 1.7 typical)"); s.minRel = 0.9; eq(str(sqm::marks(S, 6, 0)), "SR+ R+", "tuned minimum"); }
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
    std::cout << (fails ? "FAILED " : "all passed ") << fails << "\n"; return fails ? 1 : 0;
}
