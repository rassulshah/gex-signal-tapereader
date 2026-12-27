// t_ssn160.cpp - lsSessionCandles 1.6.0 (Rassul 2026-12-26 "why is there so much black space between the candle and the end of the chart ?", "go with empty space"): the right margin of his session
// window on real NQ candles to Dec 24 12:15 PM: 40 px without zones, as wide as the zones' words with them; other charts are never touched; a margin set by hand stays.
// g++ -std=c++17 -w -O1 -DLSPERF_FAKE -DHB_FAKE -I../tests_liqprofile/mock -I.. t_ssn160.cpp   (run from tests_sessioncandles; argument: a file for the drawing dump)
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SessionCandles.cpp"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <filesystem>
static int ok = 0, bad = 0; static void chk(bool c, const std::string& w) { std::printf("%s %s\n", c ? "PASS" : "FAIL", w.c_str()); c ? ++ok : ++bad; }
static bool has(const mock::Host& h, const std::string& t) { for (const auto& d : h.draws) if (d.type == "text" && d.text.find(t) != std::string::npos) return true; return false; }
int main(int ac, char** av) {
    chk(std::string(ssn::VERSION) == "1.6.0", "SessionCandlesLogic 1.6.0"); const std::string root = "ssn160_tmp"; std::filesystem::remove_all(root); std::filesystem::create_directories(root + "/InvestorRT/rtx/lsFlexLevels"); setenv("USERPROFILE", root.c_str(), 1);
    chk(ssn::marginFor(0) == 40 && ssn::marginFor(60) == 140 && ssn::marginFor(120) == 160 && ssn::marginFor(125) == 160 && ssn::marginFor(127) == 180 && ssn::marginFor(900) == 300, "no zone 40 px; words of 60 / 120 / 127 px: 140 / 160 / 180; at most 300");
    {   ssn::Margin m; m.need(180, 0); const bool up = m.want == 180; m.need(40, 1000); m.need(40, 60000); const bool stay = m.want == 180; m.need(40, 61000); const bool down = m.want == 40; m.need(180, 62000); m.need(40, 63000); m.need(180, 100000); m.need(40, 101000); m.need(40, 140000); chk(up && stay && down && m.want == 180, "wider at once, narrower only after a minute of needing less"); }
    const auto load = [](mock::Host& h) { std::ifstream in("nq3m_1224.txt"); long long t; double o, hi, l, c, v; while (in >> t >> o >> hi >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)hi; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; h.bars.push_back(b); } };
    struct Win { mock::Host h; cppExtension* x = nullptr;
        void place() { const int last = (int)h.bars.size() - 1; h.barW = h.ppb = 1; h.xFrom = last - (h.paneRight - h.marginOpt - 50); h.visTo = last; h.visFrom = std::max(0, h.xFrom - 50); }
        void go() { mock::current = &h; h.inPre = true; x->preCalc(); h.inPre = false; x->calc(0); place(); double lo = 0, hi = 0; x->scale(std::max(0, h.visFrom), h.visTo, &lo, &hi); h.priceBase = (float)lo; h.ppp = (float)((h.paneBottom - h.paneTop) / std::max(1e-6, hi - lo)); h.draws.clear(); x->draw(); }
        void open(const char* chart) { h.symbol = "NQH7"; h.root = "NQ"; h.chart = chart; h.seconds = 180; h.tick = 0.25f; h.paneTop = 24; h.paneBottom = 316; h.paneLeft = 0; h.paneRight = 422; h.scaleLeft = 422; h.marginOpt = 270; mock::current = &h; x = CreateExtension(); x->setup(); x->init(); } };
    Win w; load(w.h); w.open("session NQ"); chk((int)w.h.bars.size() > 1000, std::to_string(w.h.bars.size()) + " NQ candles");
    const auto dump = [&](const mock::Host& h, const char* tag, std::ofstream* f) { if (!f) return; *f << "PIC " << tag << " " << h.marginOpt << "\n"; for (const auto& d : h.draws) *f << d.type << "\t" << d.x << "\t" << d.y << "\t" << d.r << "\t" << d.b << "\t" << (unsigned)d.color << "\t" << (unsigned)d.pen << "\t" << d.fstyle << "\t" << d.text << "\n"; };
    std::ofstream* f = ac > 1 ? new std::ofstream(av[1]) : nullptr;
    {   mock::current = &w.h; w.x->calc(0); w.place(); double lo = 0, hi = 0; w.x->scale(std::max(0, w.h.visFrom), w.h.visTo, &lo, &hi); w.h.priceBase = (float)lo; w.h.ppp = (float)((w.h.paneBottom - w.h.paneTop) / (hi - lo)); w.h.draws.clear(); w.x->draw(); dump(w.h, "before", f); }
    w.go(); w.go(); chk(w.h.marginOpt == 40 && w.h.marginSets == 1, "\"session NQ\": the 270 px margin becomes " + std::to_string(w.h.marginOpt) + " px, set " + std::to_string(w.h.marginSets) + " time"); dump(w.h, "after", f);
    chk(has(w.h, "Day") && w.h.marginRefused == 0, "the Day candle is drawn, nothing asked outside pre-calc");
    w.h.marginOpt = 200; for (int k = 0; k < 5; ++k) w.go(); chk(w.h.marginOpt == 200 && w.h.marginSets == 1, "a margin he sets by hand stays"); w.h.marginOpt = 40;
    // the zones: big orders at the read's level -> as wide as their words, at once
    SSNState* S = static_cast<SSNState*>(w.h.data); chk(S && S->R.ok && S->R.dn, "the read has a level below"); if (!S || !S->R.dn) return 1; const double lv = S->R.dn->px; std::printf("  below: %s %.2f\n", S->R.dn->nm.c_str(), lv);
    {   char b[400]; std::snprintf(b, sizeof b, "|10|%.0f|%.0f|3|1,%.0f,40,5.00,0,60;1,%.0f,30,3.40,0,0;1,%.0f,10,1.20,0,0", lv - 200, lv + 400, std::floor(lv / 10) * 10, std::floor(lv / 10) * 10 - 20, std::floor(lv / 10) * 10 - 40); bb::bbSet(bb::key("LRA_LQB_", "NQH7", 180, "NQ 3m"), std::to_string(ssnMs()) + b); }
    S->bookMs = -100000; S->lqbScanMs = -100000; w.go(); const int need = S->mneed.want; w.go(); dump(w.h, "zone", f); std::printf("  book: %s, zone words need %d px\n", S->book.why.c_str(), need); bool in = true; for (const auto& d : w.h.draws) if (d.type == "text" && d.r > w.h.paneRight) in = false;
    chk(S->book.ok && need >= 130 && w.h.marginOpt == need && has(w.h, "bids") && has(w.h, "Cob levels") && has(w.h, "LL 28,143.25"), "big bids at the level: the margin is " + std::to_string(w.h.marginOpt) + " px, the zone and its words are drawn, the read box stays (a 422 px window)"); chk(in, "no word past the axis");
    S->statusCk = -100000; w.go(); { std::ifstream sf(root + "/InvestorRT/rtx/lsFlexLevels/SessionCandles.status-NQ-180.txt"); std::stringstream ss; ss << sf.rdbuf(); const std::string t = ss.str(); const size_t p = t.find("MARGIN,"); chk(p != std::string::npos, "status: " + (p == std::string::npos ? std::string("-") : t.substr(p, t.find('\n', p) - p))); }
    // other charts
    {   Win q; q.h.bars = w.h.bars; q.open("NQ 3m trade"); for (int k = 0; k < 4; ++k) q.go(); chk(q.h.marginOpt == 270 && q.h.marginSets == 0, "a chart without \"session\" in its name: not touched"); q.x->destroy(); }
    {   Win q; q.h.bars = w.h.bars; q.open("Session NQ 2"); bb::bbSet(bb::key("LRA_COLK_", "NQH7", 180, "Session NQ 2"), std::to_string(ssnMs()) + "|326"); for (int k = 0; k < 4; ++k) q.go(); chk(q.h.marginOpt == 270 && q.h.marginSets == 0, "with the Limit Profile's column on it: not touched"); q.x->destroy(); }
    mock::current = &w.h; w.x->destroy(); std::filesystem::remove_all(root); if (f) f->close(); std::printf("t_ssn160: %d pass, %d fail\n", ok, bad); return bad; }
