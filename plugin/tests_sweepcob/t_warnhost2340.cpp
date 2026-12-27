// t_warnhost2340.cpp - Price Wave 2.34.0 on a test chart: the warning line under the RS box (files -> lines -> drawing -> the box's rectangle on the board). Usage: ./a.out <CL bars "t o h l c v">
#define SWC_ZIG 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <sys/stat.h>
#include <sys/resource.h>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static std::string ds(long long t, bool sec) { const time_t q = (time_t)t; struct tm g; gmtime_r(&q, &g); char b[40]; std::strftime(b, sizeof b, sec ? "%Y-%m-%d,%H:%M:%S" : "%Y-%m-%d,%H:%M", &g); return b; }
static void wr(const std::string& p, const std::string& t) { std::ofstream f(p.c_str(), std::ios::binary | std::ios::trunc); f << t; }
int main(int ac, char** av) {
    if (ac < 2) return 2;
    setenv("TZ", "UTC", 1); tzset(); const std::string root = "warnhost_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels"; for (const char* d : { "", "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels", "/InvestorRT/rtx/lsFlexLevels/SweepCob" }) mkdir((root + d).c_str(), 0755); setenv("USERPROFILE", root.c_str(), 1);
    std::vector<swc::Bar> B; { std::ifstream in(av[1]); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); } chk(B.size() > 300, "bars"); if (B.size() > 1500) B.erase(B.begin(), B.end() - 1500);
    const long long now = (long long)std::time(nullptr), end = now / 180 * 180 + 180, sh = end - B.back().t; const long long ev = (now / 60 + 12) * 60, hd = now - 240;   // the real clock: an event in 12 minutes, a headline 4 minutes ago
    mock::Host h; h.symbol = "CLG7"; h.root = "CL"; h.chart = "cl3"; h.seconds = 180; h.tick = 0.01f; h.priceBase = (float)B.back().c - 2; h.ppp = 200; mock::current = &h;
    for (const swc::Bar& b0 : B) { swc::Bar b = b0; b.t += sh; if (b.t > hd && b.t <= hd + 540) { b.h = std::max(b.o, b.c) + 1.0; b.l = std::min(b.o, b.c); b.v = 1e6; } mock::Bar m; m.time = (unsigned long)b.t; m.open = (float)b.o; m.high = (float)b.h; m.low = (float)b.l; m.close = (float)b.c; m.volume = (float)b.v; h.bars.push_back(m); }
    h.visFrom = (int)h.bars.size() - 150; h.xFrom = h.visFrom; h.visTo = (int)h.bars.size() - 1;
    const std::string cal = flex + "/LRA-Calendar-ALL.csv", wf = flex + "/LRA-Warn-CL.csv"; std::remove(cal.c_str()); std::remove(wf.c_str());
    wr(cal, "VERSION,1.0.0\nMARKET,ALL\nBUILT," + ds(now, false).replace(10, 1, " ") + "\nEV," + ds(ev, false) + ",EIA Crude,H,CL\nEV," + ds(ev, false) + ",FOMC,H,ES\n");
    wr(wf, "VERSION,1\nMARKET,CL\nHEAD," + ds(hd, true) + ",0,Oil tanker catches fire, eastern Strait of Hormuz\n");
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); x->calc(0); SWState* S = x->slot_.get(x, false); chk(S != nullptr, "state");
    struct Got { std::vector<std::string> text; int amber = 0, x0 = 0, y0 = 0, x1 = 0, y1 = 0; bool in = true; };
    auto look = [&]() { h.draws.clear(); S->wlnMs = -100000; S->wlnClock = -1; x->draw(); Got g; std::vector<mock::Draw> R;
        for (const mock::Draw& d : h.draws) { if (d.type == "rect" && (unsigned)d.color == wln::C_WARN) { R.push_back(d); ++g.amber; } }
        std::string v; bb::Rect r; if (bb::bbGet(bb::key("LRA_RSB_", h.symbol.c_str(), 180, "cl3"), v) && !v.empty() && bb::decBanner(v, -1, r)) { g.x0 = r.l; g.y0 = r.t; g.x1 = r.r; g.y1 = r.b; }
        for (const wln::Line& l : S->wlnL) if (l.text.find("Market closes") == std::string::npos) g.text.push_back(l.text); return g; };
    std::string kinds; Got g = look(); { std::set<std::string> K; for (auto& d : h.draws) K.insert(d.type); for (auto& k : K) kinds += k + " "; } std::printf("draw kinds: %s\n", kinds.c_str());
    chk(g.text.size() == 2 && g.text[0].find("EIA Crude ") == 0 && (g.text[0].find(" - 12m") != std::string::npos || g.text[0].find(" - 11m") != std::string::npos), "the report: " + (g.text.empty() ? std::string("-") : g.text[0]));
    chk(g.text.size() == 2 && g.text[1].find("News ") == 0 && g.text[1].find("Hormuz") != std::string::npos, "the news: " + (g.text.size() < 2 ? std::string("-") : g.text[1]));
    int shown = 0; for (const auto& d : h.draws) if (d.type == "text" && ((d.text.find("EIA Crude") == 0) || d.text.find("News ") == 0)) { ++shown; chk(d.color == cbx::C_BLACK && d.fsize >= 10, "black, 10 pt"); } chk(shown == 2, "both drawn: " + std::to_string(shown)); for (const auto& d : h.draws) if (d.type == "text" && d.text == "FOMC") chk(false, "ES's event on crude");
    { std::string v; bb::Rect r; chk(bb::bbGet(bb::key("LRA_ECF_", "CLG7", 180, "cl3"), v) && bb::decBanner(v, -1, r) && r.b == g.y1, "the calendar's room ends under the warning line too"); }   // (review 1) it goes under the box when there is no room beside it
    const int two = g.y1; std::remove(wf.c_str()); g = look(); chk(g.text.size() == 1 && g.y1 == two - 19, "the file gone: one line, the box's rectangle 19 px shorter: " + std::to_string(two - g.y1)); const int one = g.y1;
    wr(cal, "VERSION,1.0.0\nMARKET,ALL\nBUILT," + ds(now, false).replace(10, 1, " ") + "\nEV," + ds(ev + 7200, false) + ",EIA Crude,H,CL\n"); g = look(); chk(g.text.empty() && (S->wlnL.size() ? true : g.y1 == one - 19), "nothing within 30 minutes: only the box");
    std::string info; chk(bb::bbGet("LRA_WLN_CL_180", info) && info.find("calendar nightly file, 1 events") != std::string::npos, "status: " + info); std::printf("%s\n", info.c_str());
    wr(cal, "garbage"); g = look(); chk(bb::bbGet("LRA_WLN_CL_180", info) && info.find("built-in list") != std::string::npos, "a garbled file: the built-in list: " + info);
    wr(cal, "VERSION,1.0.0\nMARKET,ALL\nBUILT," + ds(now, false).replace(10, 1, " ") + "\nEV," + ds(ev, false) + ",EIA Crude,H,CL\nEV," + ds(ev, false) + ",FOMC,H,ES\n"); g = look(); chk(g.text.size() == 1, "back");
    struct rusage a, b; getrusage(RUSAGE_SELF, &a); for (int i = 0; i < 1500; ++i) { if (i == 300) getrusage(RUSAGE_SELF, &a); h.draws.clear(); if (i % 3 == 0) { S->wlnMs = -100000; S->wlnMt[0] = -1; } S->wlnClock = -1; x->draw(); } getrusage(RUSAGE_SELF, &b); std::printf("memory over 1,200 draws + 400 file reads: +%ld KB\n", b.ru_maxrss - a.ru_maxrss); chk(b.ru_maxrss - a.ru_maxrss < 6000, "memory grows");
    h.symbol = "ESH7"; h.root = "ES"; h.tick = 0.25f; x->calc(0); g = look(); chk(g.text.size() == 1 && g.text[0].find("FOMC ") == 0, "another market on the same chart: its own event only: " + (g.text.empty() ? std::string("-") : g.text[0]));
    x->destroy(); delete x; std::string v; chk(!bb::bbGet(bb::key("LRA_RSB_", "ESH7", 180, "cl3"), v) || v.empty(), "the rectangle goes with the indicator");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
