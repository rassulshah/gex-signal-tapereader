// HitBack.h 1.1.0 (lsRevRead 0.49.0): the file lines, the time-of-day normal and the hit-back rule checked against the SEHWAT study
// (es_study.txt = 52 ES sessions 2026-09-17 .. 11-27 exported by swat/shw_export.py: candles, big orders, the study's H per day high / low).
// Build + run:  g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror t_hb2.cpp -o t_hb2 && ./t_hb2
#include "../HitBack.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
int main() {
  using namespace hbk;
  { long long k; V v;
    assert(parse("100|5|7", k, v) && k == 100 && v.b == 5 && v.s == 7 && !v.ext);
    assert(parse("100|50|70|10|20|30|40", k, v) && v.lb == 10 && v.ls == 20 && v.hb == 30 && v.hs == 40 && v.ext);
    assert(!parse("", k, v) && !parse("100|5", k, v) && !parse("100|5|7|1", k, v) && !parse("100|5|7|1|2|3|4|5", k, v) && !parse("0|5|7", k, v) && !parse("100|-5|7", k, v));
    assert(!parse("100|5|7|6|0|0|0", k, v) && !parse("100|5|x", k, v) && !parse("100||7", k, v) && !parse("100|99999999|7", k, v) && !parse("100|5|7|", k, v));
    V a; a.b = 9; a.s = 8; assert(line(5, a) == "5|9|8\n"); a.ext = true; a.lb = 1; a.ls = 2; a.hb = 3; a.hs = 4; assert(line(5, a) == "5|9|8|1|2|3|4\n");
    long long bad = 0; size_t n = 0; const Store m = load("5|9|8|1|2|3|4\r\n\n7|1|1\njunk\n", &bad, &n); assert(m.size() == 2 && bad == 1 && n == 3 && m.at(5).ext && !m.at(7).ext && dump(m) == "5|9|8|1|2|3|4\n7|1|1\n");
    std::string big; for (int i = 1; i <= (int)KEEP + 50; ++i) big += std::to_string(i) + "|1|1\n"; assert(load(big).size() == KEEP && load(big).begin()->first == 51); }
  { std::map<long long, long long> Vm; const long long k = 1000000000LL; const int spb = 180;
    assert(todNormal(Vm, k, spb) == 0.0);
    for (int d = 1; d <= 2; ++d) for (int o = -1; o <= 1; ++o) Vm[k - d * 86400LL + o * spb] = (d % 2 ? 100 : -200);
    int n = 0; assert(todNormal(Vm, k, spb, &n) == 0.0 && n == 6);                       // 6 values: not enough
    for (int o = -1; o <= 1; ++o) Vm[k - 5 * 86400LL + o * spb] = 300;                   // a weekend gap is skipped
    assert(std::fabs(todNormal(Vm, k, spb, &n) - 200.0) < 1e-9 && n == 9);
    for (int d = 6; d <= 20; ++d) Vm[k - d * 86400LL] = 100000;                         // only the nearest 10 sessions count
    todNormal(Vm, k, spb, &n); assert(n == 9 + 7);
    Vm[k] = 99999; assert(n == 16); }                                                   // the candle itself is never in its own normal
  { Par P = parFor("ES"); assert(P.ok() && P.hLots == 1039 && P.tod == 2.07 && !parFor("ZB").ok() && parFor("6E").big == 123);
    double r = 0; assert(hScore(2078, 1039, P, &r) == 1.0 && r == 2.0); assert(hScore(500, 0, P) < 0.5); assert(hScore(4000, 3000, P) < 1.0);
    int o = 0, c = 0; assert(rthFor("ES", o, c) && o == 510 && c == 900 && rthFor("GC", o, c) && o == 440 && !rthFor("ZB", o, c)); }
  // ---- the study
  std::ifstream f("es_study.txt"); assert(f);
  std::vector<Cx> C; std::vector<long long> K; std::vector<int> lowS, highS; struct Exp { long long k; int s, hb, hl; }; std::vector<Exp> X;
  std::string tag; long long turns = 0, okc = 0, bad = 0, marks = 0;
  auto flush = [&]() {
    if (C.empty()) return;
    const std::vector<HPair> H = hitBack(C, parFor("ES"));
    for (const Exp& x : X) { int e = -1; for (int i = 0; i < (int)K.size(); ++i) if (K[(size_t)i] == x.k) e = i; assert(e >= 0); ++turns;
      int got = -1; bool late = false;
      for (int j = e; j < (int)C.size() && j <= e + H_CANDLES; ++j) { const HBar& b = x.s == 1 ? H[(size_t)j].lo : H[(size_t)j].hi; if (b.on && b.ext == e && b.mark) { got = j - e; late = b.late; ++marks; break; } }
      const int want = x.hb >= 0 ? x.hb : x.hl; const bool wl = x.hb < 0 && x.hl >= 0;
      if (got == want && (got < 0 || late == wl)) ++okc; else { ++bad; std::cout << "DIFF end " << x.k << " side " << x.s << " study " << x.hb << "/" << x.hl << " rule " << got << (late ? " late" : "") << "\n"; } }
    C.clear(); K.clear(); X.clear(); lowS.clear(); highS.clear(); };
  while (f >> tag) {
    if (tag == "D") { flush(); std::string d; int id; f >> d >> id; }
    else if (tag == "C") { long long k, h, l; int ord, ls, hs, sess, nb; f >> k >> h >> l >> ord >> ls >> hs >> sess >> nb; long long z; for (int i = 0; i < 36; ++i) f >> z;
      Cx c; c.ok = true; c.h = h; c.l = l; c.sess = sess; c.ord = ord != 0; c.v.ext = ord != 0 && ls >= 0 && hs >= 0; C.push_back(c); K.push_back(k); lowS.push_back(ls); highS.push_back(hs); }
    else if (tag == "B") { int sec, side; long long lots, px; f >> sec >> side >> lots >> px; V& v = C.back().v;
      (side > 0 ? v.b : v.s) += lots; if (sec >= lowS.back()) (side > 0 ? v.lb : v.ls) += lots; if (sec >= highS.back()) (side > 0 ? v.hb : v.hs) += lots; }
    else if (tag == "H") { Exp x; int kx; long long a, b; f >> x.k >> x.s >> x.hb >> x.hl >> kx >> a >> b; X.push_back(x); }
    else if (tag == "S") { long long a, b, c, d; f >> a >> b >> c >> d; }
    else { std::cout << "bad tag " << tag << "\n"; return 1; }
  }
  flush();
  std::cout << "study turns " << turns << ", same as the study " << okc << ", different " << bad << ", H marks " << marks << "\n";
  assert(turns == 104 && bad == 0);
  std::printf("t_hb2 OK\n"); return 0;
}
