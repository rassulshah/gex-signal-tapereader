// BookRows.h 1.0.0 + LevelsProfLogic 1.5.0's exchange orders + LevelsColumn's own rows. Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_bookrows.cpp
#include "BookRows.h"
#include "LevelsColumn.h"
#include <cstdio>
#include <fstream>
static int ok = 0, bad = 0; static void ck(bool c, const char* w) { if (c) ++ok; else { ++bad; std::printf("FAIL %s\n", w); } }
static const std::string H = "BRN1|CL|CLG7|1798045200|1798106640|live|18\n", B = "O|1|80|67|1797958840|1\nO|0|82|338|1798015180|1\nS|VPoc|81.03|0\nS|LPoc|80.88|27\n";
int main(int argc, char** argv) {
    const brw::File f = brw::parse(H + B + "END|4\n", "CL");
    ck(f.ok && f.sym == "CLG7" && f.big == 18 && f.at.size() == 2 && f.at[1].n == 338 && f.at[1].line && f.at[0].px == 80 && f.ses.size() == 2 && f.ses[1].nm == "LPoc" && f.ses[1].lots == 27 && f.ses[0].px == 81.03, "read");
    ck(brw::parse(H + "END|0\n", "CL").ok, "no orders");
    ck(brw::parse("BRN1|CL|CLG7|1798045200|1798106640|live|18\r\nO|1|80|67|1797958840|1\r\nEND|1\r\n", "CL").ok, "CRLF");
    const char* junk[] = { "", "x", "BRN1|CL|CLG7|1798045200|1798106640|live|18\n", "BRN1|CL|CLG7|1798045200|1798106640|live|0\nEND|0\n", "SLN1|CL|CLG7|1798045200|1798106640|live|18\nEND|0\n", "BRN1|ES|CLG7|1798045200|1798106640|live|18\nEND|0\n" };
    for (const char* j : junk) ck(!brw::parse(j, "CL").ok && !brw::parse(j, "CL").why.empty(), j);
    const char* rows[] = { "O|2|80|67|1|1\n", "O|1|0|67|1|1\n", "O|1|80|0|1|1\n", "O|1|80|-5|1|1\n", "O|1|80|67|x|1\n", "O|1|80|67|1|2\n", "O|1|80|67|1\n", "O|1|nan|67|1|0\n", "S|WPoc|80|1\n", "S|VPoc|80|-1\n", "S|VPoc|80\n", "Q|1\n", "\n", "S|VPoc|80|0\nS|VPoc|81|0\n" };
    for (const char* r : rows) { const std::string t = std::string(r); ck(!brw::parse(H + t + "END|" + (t.size() > 14 && t[0] == 'S' && t.find('\n') + 1 < t.size() ? "2" : "1") + "\n", "CL").ok, r); }
    ck(!brw::parse(H + B + "END|3\n", "CL").ok && !brw::parse(H + B + "END|4", "CL").ok && !brw::parse(H + B + "END|4\nO|1|80|67|1|1\n", "CL").ok, "count, cut, more after END");
    { std::string t = H; for (int i = 0; i < 401; ++i) t += "O|1|8|6|1|1\n"; ck(!brw::parse(t + "END|401\n", "CL").ok, "too many"); }
    for (size_t n = 0; n < (H + B).size() + 6; ++n) ck(!brw::parse((H + B + "END|4\n").substr(0, n), "CL").ok, "every cut");
    // when it counts: Dec 24 (Thu) 10:04 = 1798106640
    ck(brw::whyNot(f, "CLG7", 1798106700).empty() && brw::whyNot(f, "QCL", 1798106700).empty(), "now, a continuous chart too");
    ck(!brw::whyNot(f, "CLH7", 1798106700).empty() && !brw::whyNot(f, "CLG7", 1798106640 + 901).empty() && brw::whyNot(f, "CLG7", 1798106640 + 900).empty() && !brw::whyNot(f, "CLG7", 0).empty() && !brw::whyNot(brw::File(), "CLG7", 1).empty(), "another month, 15 minutes behind, no clock, no file");
    { brw::File g = f; g.state = "closed"; g.to = 1798116300; const long long sun = 1798045200 + 4 * 86400;   // Sunday Dec 27 17:00
      ck(sun % 86400 == 61200 && lln::dayStart(sun + 60) == sun, "the week's open");
      ck(brw::whyNot(g, "CLG7", sun - 7200).empty() && brw::whyNot(g, "CLG7", sun + 600).empty() && !brw::whyNot(g, "CLG7", sun + 901).empty(), "a closed market's list holds until the next session has run 15 minutes"); }
    // the profile: one price a level (its biggest), the session chart's order before a bigger one, never summed, a small line shows its lots alone
    { kol::Grid G; for (double k = 79; k <= 83.01; k += 0.5) { G.k.push_back(k); G.oiP.push_back(10); G.oiC.push_back(10); G.put.push_back(5); G.vol.push_back(12); G.gex.push_back(1); } G.key = 1;
      std::vector<lvp::Lvl> lv; auto add = [&](const char* n, double p, bool key) { lvp::Lvl x; x.name = n; x.px = p; x.key = key; lv.push_back(x); };
      add("PDH", 81.95, true); add("PhrH", 80.91, true); add("VPoc", 81.03, false); add("LPoc", 80.88, false); add("DPoc", 81.04, false);
      auto run = [&](lvp::Rest r) { lvp::In in; in.G = &G; in.last = 80.7; in.L = 0; in.R = 194; in.top = 0; in.bot = 900; in.gridTime = "10:04 AM"; in.rest = &r; return lvp::layout(in, lv, [](double p) { return (int)std::lround(500 - (p - 81) * 180); }, [](const std::string& t, int pt, bool b) { return (int)std::lround(t.size() * (pt == 9 ? 5.9 : 6.3) + (b ? 2 : 0)); }); };
      auto txt = [](const lvp::Out& o) { std::string s; for (const lvp::Item& i : o.items) if (i.k == 1 && i.fs == lvp::LIQ_FS && i.col == lvp::C_LIQ_TXT) s += i.s + " "; return s; };
      brw::File g = f; g.at.clear(); auto O = [&](double px, long long n, bool line) { lvp::Rest::O q; q.px = px; q.n = n; q.line = line; g.at.push_back(q); };
      O(82, 338, true); O(81.98, 40, false); O(80, 60, true); O(80.02, 70, false); O(82.5, 40, false); O(79, 40, false); O(80.88, 21, true); O(79.5, 41, false);
      const lvp::Out a = run(brw::rest(g, 1000, 0.15)); ck(a.ok && a.liqNorm == 40.5, "the normal level: the middle of one price a level"); ck(txt(a) == "8x-338 60 21 ", ("the bars: " + txt(a)).c_str());
      { brw::File h = g; h.at.clear(); for (const double k : { 79.0, 79.5, 80.0, 82.5 }) { lvp::Rest::O q; q.px = k; q.n = 50; h.at.push_back(q); } const auto O2 = [&](double px, long long n, bool line) { lvp::Rest::O q; q.px = px; q.n = n; q.line = line; h.at.push_back(q); };
        O2(81.93, 90, true); O2(82.02, 120, true); ck(txt(run(brw::rest(h, 1000, 0.15))).find("120") != std::string::npos && txt(run(brw::rest(h, 1000, 0.15))).find("90") != std::string::npos, ("two lines at one level: both keep their lots: " + txt(run(brw::rest(h, 1000, 0.15)))).c_str());
        h.at.resize(4); O2(80.30, 60, true); O2(80.27, 500, false); ck(txt(run(brw::rest(h, 1000, 0.05))).find("60") != std::string::npos, ("a small line next to a bigger order: " + txt(run(brw::rest(h, 1000, 0.05)))).c_str());
        h.at.resize(4); O2(80.30, 60, true); O2(80.29, 70, true); const std::string t2 = txt(run(brw::rest(h, 1000, 0.05))); ck(t2.find("60") != std::string::npos && t2.find("70") != std::string::npos, ("two lines a tick apart between the levels: " + t2).c_str()); }
      lvp::Rest r = brw::rest(g, 1000, 0.15); r.one = false; const lvp::Out b = run(r); ck(txt(b).find("378") != std::string::npos && txt(b).find("130") != std::string::npos && txt(b).find(" 60") == std::string::npos, ("IRT's own orders are summed as before: " + txt(b)).c_str());
      const lvp::Out z = run(brw::rest(g, 1000, 0)); ck(z.ok && z.liq == 0, "no ATR = no bars");
      // the names on strike 81: VPoc and LPoc before PhrH and DPoc
      int v = 0, l = 0, ph = 0, dp = 0; for (size_t i = 0; i < lv.size(); ++i) { const lvp::Pos& p = a.pos[i]; const bool s = p.on && !p.merged; if (lv[i].name == "VPoc") v = s; if (lv[i].name == "LPoc") l = s; if (lv[i].name == "PhrH") ph = s; if (lv[i].name == "DPoc") dp = s; }
      ck(v && l && !ph && !dp, "two names: VPoc over LPoc+");
      lv.clear(); add("PDH", 81.2, true); add("Open", 81.02, true); add("ONH", 80.9, true); const lvp::Out d = run(brw::rest(g, 1000, 0.15)); ck(d.pos[1].on && !d.pos[1].merged && d.pos[2].on && !d.pos[2].merged && d.pos[0].merged, "no VPoc / LPoc on the strike: the nearest two, as in 1.4.0");
      lv.clear(); add("PDH", 81.2, true); add("Open", 81.02, true); add("VPoc", 81.01, false); add("LPoc", 80.98, false); const lvp::Out c = run(brw::rest(g, 1000, 0.15)); ck(c.pos[0].on && !c.pos[0].merged && c.pos[2].on && !c.pos[2].merged && c.pos[3].merged && c.pos[1].merged, "a day level stays before them"); }
    // the column's rows: an own level never joins and is never joined
    { std::vector<lvc::In> in; auto add = [&](const char* n, double p, bool own) { lvc::In x; x.name = n; x.px = p; x.own = own; x.idx = in.size(); in.push_back(x); };
      add("PhrH", 80.91, false); add("LPoc", 80.90, true); add("Open", 80.89, false); add("VPoc", 80.90, true);
      const std::vector<lvc::Row> R = lvc::group(in, 0.01, 0.15); ck(R.size() == 3, "three rows"); int two = 0, one = 0;
      for (const lvc::Row& r : R) { if (r.members.size() == 2) ++two; if (r.chips.size() == 1 && (r.chips[0].text == "LPoc" || r.chips[0].text == "VPoc")) ++one; }
      ck(two == 1 && one == 2, "PhrH and Open together, the two alone");
      for (lvc::In& x : in) x.own = false;
      ck(lvc::group(in, 0.01, 0.15).size() == 1, "without the mark: one row, as before"); }
    // the reader: keeps the last good one while the file is being written
    { const std::string p = std::string(argc > 1 && std::string(argv[1]).find(".csv") == std::string::npos ? argv[1] : "/tmp") + "/LRA-BookRows-CL.csv"; std::remove(p.c_str()); brw::Reader r; r.poll(p, "CL", 0); ck(!r.f.ok && r.f.why == "no file", "no file");
      { std::ofstream o(p); o << H << B << "END|4\n"; } ck(!r.poll(p, "CL", 1000) && r.poll(p, "CL", 2500) && r.f.ok, "every 2 s"); { std::ofstream o(p); o << H << B; } for (int i = 1; i < 5; ++i) r.poll(p, "CL", 2500 + i * 2000); ck(r.f.ok, "half written: the last good one"); r.poll(p, "CL", 2500 + 10000); ck(!r.f.ok, "five times: gone");
      { std::ofstream o(p); o << H << "END|0\n"; } r.poll(p, "CL", 20000); ck(r.f.ok && r.f.at.empty(), "back"); std::remove(p.c_str()); for (int i = 0; i < 5; ++i) r.poll(p, "CL", 22000 + i * 2000); ck(!r.f.ok, "removed"); }
    for (int i = 1; i < argc; ++i) { const std::string p = argv[i]; if (p.size() < 5 || p.substr(p.size() - 4) != ".csv") continue; std::ifstream i2(p); std::string t((std::istreambuf_iterator<char>(i2)), std::istreambuf_iterator<char>()); const size_t a = p.rfind('-'); const brw::File g = brw::parse(t, p.substr(a + 1, p.size() - a - 5)); std::printf("%s: %s, %zu orders, %zu session\n", p.c_str() + p.rfind('/') + 1, g.why.c_str(), g.at.size(), g.ses.size()); ck(g.ok, "a real file"); }
    std::printf("t_bookrows: %d passed, %d failed\n", ok, bad); return bad ? 1 : 0; }
