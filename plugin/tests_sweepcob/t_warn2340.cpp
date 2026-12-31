// t_warn2340.cpp - WarnLine.h 1.0.0 (Price Wave 2.34.0): the warning line under the RS box. g++ -std=c++17 -fsanitize=address,undefined -I.. t_warn2340.cpp && ./a.out
#include "../WarnLine.h"
#include <cstdio>
#include <cstdlib>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static long long T(int y, int mo, int d, int h, int mi, int s = 0) { return ecal::minAbs(y, mo, d, h, mi) * 60 + s; }
static std::string J(const std::vector<wln::Line>& L) { std::string s; for (auto& l : L) s += (s.empty() ? "" : " | ") + l.text; return s; }
static void eq(const std::string& a, const std::string& b, const char* w) { chk(a == b, std::string(w) + ": got '" + a + "' want '" + b + "'"); }
int main() {
    const std::string cal = "VERSION,1.0.0\nMARKET,ALL\nBUILT,2026-12-22 00:43\nEV,2026-12-23,09:30,EIA Crude,H,CL\nEV,2026-12-30,13:00,FOMC Minutes,H,ES\nEV,2026-12-30,13:00,FOMC Minutes,H,CL\nEV,2027-01-14,07:30,Jobless Claims,M,ES\nEV,2027-01-14,07:30,PPI,M,ES\nEV,2026-12-29,15:30,API Crude,M,CL\nEV,2027-01-07,09:30,EIA Gas,H,NG\n";
    const ecal::File F = ecal::parse(cal); chk(F.ok && F.ev.size() == 7, "calendar"); const std::vector<ecal::Ev>& E = F.ev; const std::vector<wln::Rng> N; const wln::Feed W0;
    auto L = [&](const char* m, long long t) { return J(wln::lines(m, t, E, W0, N)); };
    // reports: exactly 30 minutes before, counting down, (1.1.0) still there 15 minutes after the release, only this market
    eq(L("CL", T(2026,12,23,8,59,59)), "", "31 min before"); eq(L("CL", T(2026,12,23,9,0)), "EIA Crude 9:30 AM - 30m", "30 min before"); eq(L("CL", T(2026,12,23,9,12)), "EIA Crude 9:30 AM - 18m", "18 min");
    eq(L("CL", T(2026,12,23,9,29,30)), "EIA Crude 9:30 AM - 1m", "the last minute"); eq(L("CL", T(2026,12,23,9,30)), "EIA Crude 9:30 AM - out now", "out"); eq(L("CL", T(2026,12,23,9,30,59)), "EIA Crude 9:30 AM - out now", "the first minute"); eq(L("CL", T(2026,12,23,9,33,20)), "EIA Crude 9:30 AM - out 3m ago", "3 minutes after"); eq(L("CL", T(2026,12,23,9,45)), "EIA Crude 9:30 AM - out 15m ago", "15 minutes after"); eq(L("CL", T(2026,12,23,9,45,1)), "", "then gone"); eq(L("ES", T(2026,12,23,9,33)), "", "not ES's either");
    eq(L("ES", T(2027,1,14,7,31)), "Jobless Claims + PPI 7:30 AM - out 1m ago", "jobless claims stay"); eq(L("ES", T(2026,12,23,9,12)), "", "not ES's");
    eq(L("ES", T(2026,12,30,12,40)), "FOMC Minutes 1:00 PM - 20m", "FOMC"); eq(L("ES", T(2027,1,14,7,18)), "Jobless Claims + PPI 7:30 AM - 12m", "two at once");
    // the close
    eq(L("CL", T(2026,12,22,15,40)), "Market closes 4:00 PM - 20m", "a normal day"); eq(L("CL", T(2026,12,22,16,0)), "", "closed"); eq(L("CL", T(2026,12,22,17,30)), "", "the evening");
    eq(L("CL", T(2026,12,24,12,18)), "Market closes 12:45 PM (holiday) - 27m", "Dec 24 crude"); eq(L("ES", T(2026,12,24,12,0)), "Market closes 12:15 PM (holiday) - 15m", "Dec 24 ES"); eq(L("EU", T(2026,12,24,12,20)), "Market closes 12:45 PM (holiday) - 25m", "Dec 24 euro");
    eq(L("ES", T(2026,12,24,15,45)), "", "nothing at 4 PM that day"); eq(L("ES", T(2026,12,25,11,50)), "", "Christmas"); eq(L("ES", T(2026,12,26,15,45)), "", "Saturday"); eq(L("ES", T(2026,12,27,15,45)), "", "Sunday");
    eq(L("EU", T(2026,11,26,15,45)), "Market closes 4:00 PM - 15m", "Thanksgiving, the euro trades on"); eq(L("GC", T(2026,11,26,13,10)), "Market closes 1:30 PM (holiday) - 20m", "Thanksgiving gold");
    eq(L("CL", T(2026,12,29,15,20)), "API Crude 3:30 PM - 10m", "the report first"); eq(L("CL", T(2026,12,29,15,30)), "API Crude 3:30 PM - out now | Market closes 4:00 PM - 30m", "then the close"); eq(L("CL", T(2026,12,29,15,46)), "Market closes 4:00 PM - 14m", "the close alone");
    eq(L("NQ", T(2027,1,18,11,35)), "Market closes 12:00 PM (holiday) - 25m", "MLK NQ"); eq(L("HG", T(2027,1,18,13,1)), "Market closes 1:30 PM (holiday) - 29m", "MLK copper"); eq(L("EU", T(2027,1,18,15,31)), "Market closes 4:00 PM - 29m", "MLK euro"); eq(L("ES", T(2027,1,1,15,40)), "", "New Year");
    eq(L("ES", T(2026,12,31,15,40)), "Market closes 4:00 PM - 20m", "New Year's Eve"); eq(L("CL", T(2027,6,18,11,45)), "Market closes 12:00 PM (holiday) - 15m", "Juneteenth"); eq(L("ES", T(2027,11,26,12,0)), "Market closes 12:15 PM (holiday) - 15m", "the day after Thanksgiving");
    // every weekday of 2026-12 .. 2027-12, every market, every minute: a close line exactly in the 30 minutes before the close
    { long long n = 0, bad = 0; const long long d0 = ecal::daysFromCivil(2026, 11, 20), d1 = ecal::daysFromCivil(2027, 12, 31); const std::vector<ecal::Ev> none;
      for (const char* m : { "ES", "CL", "EU" }) for (long long d = d0; d <= d1; ++d) { const wln::Close C = wln::closeOf(m, d); const int w = ecal::dowDay(d); if ((w == 0 || w == 6) != (C.min < 0) && !(C.min < 0)) ++bad;
          for (int q = 0; q < 1440; q += 1) { const bool on = !wln::lines(m, d * 86400 + q * 60 + 7, none, W0, N).empty(), want = C.min >= 0 && q * 60 + 7 >= C.min * 60 - 1800 && q < C.min; ++n; if (on != want) ++bad; } }
      chk(bad == 0, "close lines wrong: " + std::to_string(bad) + " of " + std::to_string(n)); std::printf("%lld minutes looked at\n", n); }
    // Forex Factory: only where the calendar has nothing at that minute
    { const wln::Feed W = wln::parse("VERSION,1\nMARKET,CL\nEV,2026-12-23,09:30,Crude Oil Inventories,H\nEV,2026-12-23,10:00,Fed Chair Warsh Speaks,H\nEV,2026-12-23,10:00,JOLTS Job Openings,H\n", "CL"); chk(W.ok && W.ev.size() == 3, "feed " + W.why);
      eq(J(wln::lines("CL", T(2026,12,23,9,12), E, W, N)), "EIA Crude 9:30 AM - 18m", "one name"); eq(J(wln::lines("CL", T(2026,12,23,9,45), E, W, N)), "EIA Crude 9:30 AM - out 15m ago | Fed Chair Warsh Speaks + JOLTS Job Openings 10:00 AM - 15m", "FF's own");
      eq(J(wln::lines("CL", T(2026,12,23,9,29), E, W, N)), "EIA Crude 9:30 AM - 1m", "30 min before 10:00 has not come"); }
    { const wln::Feed W = wln::parse("VERSION,1\nMARKET,CL\nEV,2026-12-29,15:45,Opec Meeting,H\n", "CL"); eq(J(wln::lines("CL", T(2026,12,29,15,31), E, W, N)), "API Crude 3:30 PM - out 1m ago | Opec Meeting 3:45 PM - 14m | Market closes 4:00 PM - 29m", "two lines under the one that is out"); }
    // Forex Factory beside a medium report of the calendar: first, and never the same report twice
    { const wln::Feed W = wln::parse("VERSION,1\nMARKET,ES\nEV,2027-01-14,07:30,Unemployment Claims,H\nEV,2027-01-14,07:30,Retail Sales m/m,H\n", "ES"); eq(J(wln::lines("ES", T(2027,1,14,7,18), E, W, N)), "Retail Sales m/m + Jobless Claims + PPI 7:30 AM - 12m", "a high one first"); }
    // the news and its jump: two earlier days and quiet candles of 0.05 / 0.07, volume 100; the headline at 9:03:07
    { std::vector<wln::Rng> B; const long long h = T(2026,12,7,9,3,7); auto hist = [&](double clk) { B.clear(); for (int d = 4; d >= 1; --d) for (int k = -20; k < 20; ++k) { wln::Rng r; r.t = T(2026,12,7,9,3) - d * 86400 + k * 180; r.r = k >= 1 && k <= 3 ? clk : 0.06; r.v = 100; B.push_back(r); }
          for (int i = 30; i >= 0; --i) { wln::Rng r; r.t = T(2026,12,7,9,3) - i * 180; r.r = i % 2 ? 0.05 : 0.07; r.v = 100; B.push_back(r); } }; hist(0.06);
      const std::string f = "VERSION,1\nMARKET,CL\nHEAD,2026-12-07,09:03:07,0,Iran's Navy: Oil tanker catches fire, eastern Strait of Hormuz\nHEAD,2026-12-07,09:05:00,0,the same story again\n"; const wln::Feed W = wln::parse(f, "CL"); chk(W.heads.size() == 2 && W.heads[0].text.find("fire, eastern") != std::string::npos, "the headline keeps its commas"); const std::vector<ecal::Ev> none;
      auto at = [&](long long t) { return J(wln::lines("CL", t, none, W, B)); }; const std::string want = "News 9:03 AM - Iran's Navy: Oil tanker catches fire, eastern Strait of Hormuz";
      auto add = [&](int k, double r, double v) { wln::Rng x; x.t = T(2026,12,7,9,3) + k * 180; x.r = r; x.v = v; B.push_back(x); };
      add(1, 0.10, 300); eq(at(h + 60), "", "no jump yet"); B.back().r = 0.149; eq(at(h + 60), "", "2.48x"); B.back().r = 0.15; eq(at(h + 60), want, "2.5x, live candle"); B.back().v = 249; eq(at(h + 60), "", "volume 2.49x"); B.back().v = 250; eq(at(h + 60), want, "volume 2.5x");
      B.back().r = 0.10; add(2, 0.10, 100); add(3, 0.16, 100); eq(at(h + 500), want, "the range in the third candle, the volume in the first"); add(4, 0.5, 900); B[B.size() - 2].r = 0.10; eq(at(h + 700), "", "a jump 12 minutes later is not its"); B[B.size() - 2].r = 0.16;
      eq(at(h + 1799), want, "30 minutes"); eq(at(h + 1800), "News 9:05 AM - the same story again", "then the story's next headline"); eq(at(h + 1800 + 113), "", "then gone"); eq(at(h - 1), "", "not before it");
      std::vector<ecal::Ev> rel(1); rel[0].mkt = "CL"; rel[0].t = T(2026,12,7,9,0) / 60; rel[0].name = "ISM"; eq(J(wln::lines("CL", h + 600, rel, W, B)), "ISM 9:00 AM - out 13m ago", "3 minutes after a report: the report's jump, not the news"); rel[0].t = T(2026,12,7,9,10) / 60; eq(J(wln::lines("CL", h + 300, rel, W, B)), "ISM 9:10 AM - 2m", "just before a report"); rel[0].t = T(2026,12,7,9,30) / 60;
      eq(J(wln::lines("CL", h + 600, rel, W, B)), "ISM 9:30 AM - 17m | " + want, "a report ahead and the news");
      { std::vector<ecal::Ev> r3(4, rel[0]); r3[0].t = T(2026,12,7,9,13) / 60; r3[0].name = "A"; r3[1].t = T(2026,12,7,9,14) / 60; r3[1].name = "B"; r3[2].t = T(2026,12,7,9,15) / 60; r3[2].name = "C"; r3[3].t = T(2026,12,7,9,30) / 60;
        eq(J(wln::lines("CL", T(2026,12,7,9,16), r3, W, B)), "B 9:14 AM - out 2m ago | C 9:15 AM - out 1m ago | ISM 9:30 AM - 14m | " + want, "what is out takes no place from the next one and the news; the newest two"); }
      hist(0.10); add(1, 0.16, 900); eq(at(h + 60), "", "a clock time that is always this wide (the open)"); B.back().r = 0.25; eq(at(h + 60), want, "2.5x of that"); for (auto& b : B) if (b.t == T(2026,12,7,9,3) - 86400 + 180) b.t += 1; eq(at(h + 60), want, "11 clock candles are enough"); { std::vector<wln::Rng> C(B.begin() + 80, B.end()); C.back().r = 0.16; eq(J(wln::lines("CL", h + 60, none, W, C)), want, "under 9 clock candles: the 20 before only"); }
      chk(wln::jumpOf(std::vector<wln::Rng>(B.end() - 8, B.end()), h, 180).range == 0 && wln::jumpOf(B, h, 0).range == 0 && wln::jumpOf({}, h, 180).range == 0, "too few candles = not known"); }
    eq(L("ES", T(2028,1,17,15,40)), "", "a holiday past the table: no wrong time"); eq(L("MES", T(2027,1,18,11,40)), "Market closes 12:00 PM (holiday) - 20m", "a micro");
    // bad files
    for (const char* t : { "", "MARKET,CL\n", "VERSION,1\nMARKET,ES\nEV,2026-12-23,10:00,x,H\n", "VERSION,1\nEV,2026-12-23,10:00,x,H\n" }) { const wln::Feed W = wln::parse(t, "CL"); chk(!W.ok && W.ev.empty() && W.heads.empty(), std::string("refused: ") + t); }
    { const wln::Feed W = wln::parse("VERSION,1\nMARKET,CL\nEV,2026-13-23,10:00,x,H\nEV,2026-12-23,25:00,x,H\nEV\nHEAD,2026-12-23,10:00:61,0,x\nHEAD,2026-12-23,10:00:00,z,x\nHEAD,2026-12-23,10:00:00,1,\nHEAD,2026-12-23,10:00:00,1,\x01\x02ok\n", "CL"); chk(W.ok && W.ev.empty() && W.heads.size() == 1 && W.heads[0].text == "ok", "bad rows dropped " + W.why); }
    { std::srand(7); const std::string A = "VERSION,1\nMARKETCLEVHEAD2026-12:03#\r\x80\xff"; for (int i = 0; i < 40000; ++i) { std::string t = i % 2 ? "VERSION,1\nMARKET,CL\n" : ""; const int n = std::rand() % 90; for (int k = 0; k < n; ++k) t += A[(size_t)std::rand() % A.size()]; const wln::Feed W = wln::parse(t, "CL"); wln::lines("CL", T(2026,12,3,10,0), W.ev, W, N); } ++np; }
    // the layout
    { auto tw = [](const std::string& s) { return (int)s.size() * 7; }; std::vector<wln::Line> l(2); l[0].text = "EIA Crude 9:30 AM - 18m"; l[1].text = std::string(200, 'x'); const auto R = wln::layout(l, 6, 74, 586, 900, tw);
      chk(R.size() == 2 && R[0].x0 == 6 && R[0].x1 == 592 && R[0].y0 == 75 && R[0].y1 == 93 && R[1].y0 == 94 && R[1].y1 == 112, "rows"); for (auto& r : R) chk(tw(r.text) <= 576 && r.tx >= r.x0 + 4 && r.tx + tw(r.text) <= r.x1 - 4, "the text inside"); chk(R[1].text.size() >= 80 && R[1].text.substr(R[1].text.size() - 3) == "...", "cut");
      chk(wln::layout(l, 6, 74, 586, 100, tw).size() == 1 && wln::layout(l, 6, 74, 70, 900, tw).empty() && wln::layout(l, 6, 890, 586, 900, tw).empty() && wln::layout({}, 6, 74, 586, 900, tw).empty(), "no room"); }
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
