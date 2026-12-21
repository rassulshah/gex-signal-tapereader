// t_lqhtf.cpp -- lsLiquidityColumn 1.5.0 / engine LiqProfile 1.10.0 (Rassul 2026-12-15 06:05-07:10 CT "build the liqudity profile for the htf",
// "Full build", "Its own space at the right"; mockup htf-liquidity-mockup.html) ON A 3-HOUR CHART, mock SDK: the history for the minutes its own
// day files miss - the nightly's full order data (QGC-GCG7-mbo-<day>.csv) first, then the 3-minute recording (QGC-GCG7-180-<day>.csv), each
// piece cut to the minutes still missing; a 3-hour box needs 5 min at the price; no 3-minute normals; Price Wave HTF's wave (LRA_PBA_ under the
// 3-hour key); its own space at the right (the right margin asked from calc, in IRT's unit) when no Limit Profile gives a slot; the 3-minute
// chart unchanged (no history files read, 30 s, no own space). clipSeg on its own.
// g++ -std=c++17 -DLSPERF_FAKE -DHB_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -Wno-unknown-pragmas
//     -Wno-delete-non-virtual-dtor -Imock -I.. t_lqhtf.cpp ; run from tests_liqprofile
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../LiquidityColumn.cpp"
#include <cstdio>
#include <fstream>
#include <sys/stat.h>
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static std::string K(const char* p, const mock::Host& H) { return bb::key(p, H.symbol, H.seconds, H.chart); }
static void cyc(cppExtension* x, mock::Host& H) { mock::current = &H; H.draws.clear(); H.inPre = true; x->preCalc(); H.inPre = false; x->calc(0); x->draw(); }   // IRT: preCalc, calc, draw
static bool hasText(const mock::Host& H, const std::string& t) { for (const mock::Draw& d : H.draws) if (d.type == "text" && d.text == t) return true; return false; }
static std::string seg(long long t0, long long t1, int side, double px, long long lots, long long since) { char b[160]; std::snprintf(b, sizeof b, "S|%lld|%lld|%d|%.10g|%lld|%lld", t0, t1, side, px, lots, since); return b; }

int main() {
    // ---- clipSeg: a piece cut to the minutes another source does not cover --------------------------------------------------------------
    {   lqp::Seg s; s.t0 = 6000; s.t1 = 6600; s.since = 5900; s.side = 0; s.px = 10; s.size = 20;   // minutes 100..109
        std::set<long long> cov = { 102, 103, 107 }; std::vector<lqp::Seg> o; lqp::clipSeg(s, cov, o);
        CHECK(o.size() == 3 && o[0].t0 == 6000 && o[0].t1 == 6120 && o[1].t0 == 6240 && o[1].t1 == 6420 && o[2].t0 == 6480 && o[2].t1 == 6600 && o[2].since == 5900);
        o.clear(); lqp::clipSeg(s, std::set<long long>(), o); CHECK(o.size() == 1 && o[0].t0 == 6000 && o[0].t1 == 6600);
        std::set<long long> all; for (long long m = 99; m <= 111; ++m) all.insert(m); o.clear(); lqp::clipSeg(s, all, o); CHECK(o.empty());
        lqp::Seg u = s; u.t0 = 6030; u.t1 = 6050; o.clear(); lqp::clipSeg(u, cov, o); CHECK(o.size() == 1 && o[0].t0 == 6030 && o[0].t1 == 6050);   // inside one free minute
        lqp::Seg z = s; z.t1 = z.t0; o.clear(); lqp::clipSeg(z, cov, o); CHECK(o.empty()); }
    const std::string root = "lqhtf_tmp"; mkdir(root.c_str(), 0755);
    for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels", "/InvestorRT/rtx/lsFlexLevels/LiqProfile" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    const std::string dir = root + "/InvestorRT/rtx/lsFlexLevels/LiqProfile/";
    const long long now = lqNowLocal();
    // ---- the 3-hour gold chart: a down wave 3880 -> 3660 (bars 10 -> 18), then the pullback --------------------------------------------
    mock::Host gc; gc.symbol = "GCG7"; gc.root = "QGC"; gc.chart = "gc3h"; gc.seconds = 10800; gc.tick = 0.1f; gc.barW = 10; gc.priceBase = 3600; gc.paneBottom = 1000; gc.visFrom = 0;
    const unsigned long tb = (unsigned long)((now / 10800) * 10800 - 10800 * 29);
    for (int i = 0; i < 30; ++i) { mock::Bar b; b.time = tb + (unsigned long)(i + 1) * 10800; b.open = 3760; b.high = 3770; b.low = 3750; b.close = 3760; gc.bars.push_back(b); }
    gc.bars[10].high = 3880; gc.bars[18].low = 3660; gc.visTo = (int)gc.bars.size() - 1;
    const long long t2 = (long long)gc.bars[18].time;   // the wave's extreme candle (end); the pullback's offers count from here
    for (const char* p : { "LRA_LCW_", "LRA_LCR_", "LRA_PFP_", "LRA_PFQ_", "LRA_LCD_", "LRA_PBA_" }) bb::bbSet(K(p, gc), std::string());
    bb::bbSet(K("LRA_PBA_", gc), std::to_string(lqMs()) + "|-1,3880,3660," + std::to_string(t2) + ",1,,0,0");   // Price Wave HTF's latest wave (1.99.2)
    // its OWN recording covers minutes [t2+3600, t2+7200) only; a 40-lot offer at 3790 in it for that hour
    const long long a0 = t2 + 3600, a1 = t2 + 7200;
    { std::ofstream f((dir + "QGC-GCG7-10800-" + lqYmd(now) + ".csv").c_str()); f << "V|1.10.0|" << a0 << "\r\n";
      for (long long m = a0; m < a1; m += 60) f << "H|" << m << "\r\n";
      f << seg(a0, a1, 0, 3790, 40, a0 - 600) << "\r\n";
      f << seg(a0, a1, 1, 3650, 40, a0 - 600) << "\r\n"; }   // (Rassul 12-15 06:50 "you need to have both the pullback and the target liquidity") a 40-lot BID under the 3660 low: target liquidity
    // the nightly's FULL order data: minutes [t2, t2+10800): 60 lots at 3800 for the whole 3 hours (its hour inside the own file's minutes is
    // cut out), a 30-lot offer at 3810 resting only 4 min (never 5 min at its price: skipped), a fill at 3800 inside the own file's minutes (skipped)
    { std::ofstream f((dir + "QGC-GCG7-mbo-" + lqYmd(t2) + ".csv").c_str()); f << "V|liq_history 1.0.0|" << t2 << "\r\n";
      for (long long m = t2; m < t2 + 10800; m += 60) f << "H|" << m << "\r\n";
      f << seg(t2, t2 + 10800, 0, 3800, 60, t2 - 300) << "\r\n" << seg(t2 + 600, t2 + 840, 0, 3810, 30, t2 + 600) << "\r\n";
      f << "F|" << (a0 + 60) << "|0|3800|5\r\n" << "F|" << (t2 + 300) << "|0|3800|7\r\n"; }
    // the 3-minute recording: minutes [t2+7200, t2+14400): 25 lots at 3770 over [t2+7200, t2+14400) - its first hour is in the full data
    // (cut), the second hour is new; and an offer at 3820 inside the own file's minutes only (cut away completely)
    { std::ofstream f((dir + "QGC-GCG7-180-" + lqYmd(now) + ".csv").c_str()); f << "V|1.9.1|" << (t2 + 7200) << "\r\n";
      for (long long m = t2 + 7200; m < t2 + 14400; m += 60) f << "H|" << m << "\r\n";
      f << seg(t2 + 7200, t2 + 14400, 0, 3770, 25, t2 + 6000) << "\r\n" << seg(a0 + 60, a0 + 1800, 0, 3820, 50, a0) << "\r\n"; }
    mock::feed.ev.clear(); mock::feed.at = 0;
    mock::current = &gc; cppExtension* x = CreateExtension(); x->setup(); x->init();
    cyc(x, gc); cyc(x, gc);
    LQState* S = static_cast<LQState*>(gc.data);
    CHECK(S && S->keyed && S->spb == 10800);
    CHECK(S && S->htfMboFiles == 1 && S->htf3mFiles == 1);
    // the full data: 3800 cut around the own hour -> 2 pieces; 3810 skipped (4 min); the 3-minute file: 3770's second hour only, 3820 nothing
    long long at3800 = 0, at3770 = 0, at3790 = 0, at3810 = 0, at3820 = 0; bool overlapOwn = false;
    if (S) for (const lqp::Seg& s : S->trk.segs) { const long long d = s.t1 - s.t0;
        if (s.px == 3800) { at3800 += d; if (s.t0 < a1 && a0 < s.t1) overlapOwn = true; } if (s.px == 3770) at3770 += d; if (s.px == 3790) at3790 += d; if (s.px == 3810) at3810 += d; if (s.px == 3820) at3820 += d; }
    CHECK(at3800 == 7200 && !overlapOwn);    // 3 h minus the own file's hour
    CHECK(at3790 == 3600);                   // its own piece, whole
    CHECK(at3770 == 3600);                   // only the minutes neither the own file nor the full data cover
    CHECK(at3810 == 0 && at3820 == 0);
    CHECK(S && S->htfMboSegs == 2 && S->htf3mSegs == 1);
    { long long f5 = 0, f7 = 0; if (S) for (const lqp::Fill& f : S->trk.fills) { if (f.lots == 5) ++f5; if (f.lots == 7) ++f7; } CHECK(f5 == 0 && f7 == 1); }   // the fill in the own minutes: the own file's word
    CHECK(S && S->heart.count(lqp::minuteOf(t2)) && S->heart.count(lqp::minuteOf(t2 + 14400 - 60)) && !S->heart.count(lqp::minuteOf(t2 + 14400)));   // coverage = every source
    CHECK(S && S->trk.boxS == 300 && S->trk.boxSAsia == 300 && S->trk.boxSLon == 300 && S->trk.normPb == 0 && S->trk.normTg == 0);
    // the column: Price Wave HTF's wave, drawn in its OWN space (no Limit Profile slot): axis 1978, last candle's right edge 340 -> room
    CHECK(S && S->colOk && S->col.dir == -1 && S->col.org == 3880 && S->col.ext == 3660);
    CHECK(S && S->colPlace.find("own space (3-hour) 1828-1978") == 0);
    CHECK(hasText(gc, "< Liquidity"));
    CHECK(S && S->needPx == LQC_COL_W + LQC_GAP + LQC_HTF_LBL);
    // the TARGET liquidity on the 3-hour chart: the bids under the wave's low, 8 boxes of (3880-3660)/12 = 18.33 out from 3660
    CHECK(S && S->kPub >= 0 && (size_t)S->kPub < S->tgt.size() && S->tgt[(size_t)S->kPub].ok && S->tgt[(size_t)S->kPub].dir == -1 && S->tgt[(size_t)S->kPub].shown == 1 && S->tgt[(size_t)S->kPub].top == 0);
    CHECK(S && S->rowsP >= 1 && S->rowsT >= 1);
    { bool tg = false; if (S) for (const lqn::Row& r : S->rows) if (r.kind == lqn::TG && r.side == 1 && r.lo <= 3650 && 3650 <= r.hi && r.ratio >= lqp::SHOW_X) tg = true; CHECK(tg); }
    CHECK(S && !std::isfinite(S->tgNow.px));        // no TgPoc: the TgPoc is a price with orders STILL resting (the bid left an hour later)
    // (1.11.0) the 3-hour column posts its rows for the 3-minute column (LRA_HTR_, symbol only): the target bids at 3650 among them
    {   std::string v; lqn::H3 h; std::string why; const bool got = bb::bbGet(bb::key("LRA_HTR_", "GCG7", 0, std::string()), v) && lqn::decH3(v, lqMs(), 900000, h, why);
        bool tg = false; if (got) for (const lqn::H3Row& r : h.r) if (r.kind == lqn::TG && r.side == 1 && r.lo <= 3650 && 3650 <= r.hi) tg = true;
        CHECK(got && h.dir == -1 && h.org == 3880 && h.ext == 3660 && h.r.size() == (size_t)(S->rowsP + S->rowsT) && tg);
        }
    // (review H3) the margin in PIXELS (the SDK: OPT_RIGHT_MARGIN "value in pixels"; live IRT gives no OPT_PIXELS_PER_BAR - the mock neither):
    // 150 column (1.13.0, was 210) + 16 gap + 140 for Price Wave HTF's key-level labels (review M2) = 306 px, asked from calc
    CHECK(gc.marginSets >= 1 && gc.marginOpt == LQC_COL_W + LQC_GAP + LQC_HTF_LBL && gc.marginOpt == 306);
    // (second review H3b) set from preCalc (the SDK allows setChartOption only there / in parmsApply; the mock refuses it elsewhere)
    { mock::Host h2 = gc; h2.marginOpt = 0; h2.marginSets = 0; h2.marginRefused = 0; mock::current = &h2; S->mctl = cb::MarginCtl();
      h2.draws.clear(); x->calc(0); x->draw(); x->calc(0); CHECK(h2.marginSets == 0 && h2.marginRefused >= 1);    // calc only: refused, nothing set
      h2.inPre = true; x->preCalc(); h2.inPre = false; CHECK(h2.marginSets == 1 && h2.marginOpt == 306);           // the next preCalc sets it at once
      mock::current = &gc; S->mctl = cb::MarginCtl(); cyc(x, gc); }
    CHECK(S && S->mppb == 10 && S->mprobe.units == cb::PIXELS);   // the bar width from getPixelsPerBar() while drawing
    // the rows' "resting now" on the 3-hour chart: an order counts after the 5-minute box rest (review), as in the boxes
    CHECK(S && S->trk.restAllBox);
    { const int sets = gc.marginSets; cyc(x, gc); CHECK(gc.marginSets == sets); }   // already set: not asked again
    { std::string st; std::ifstream f((root + "/InvestorRT/rtx/lsFlexLevels/LiquidityColumn.status-QGC-GCG7-10800.txt").c_str()); std::getline(f, st, '\0');
      CHECK(st.find("COLUMN_HTF,history 1 full-data day files (2 pieces), 1 3-minute recordings (1 pieces)") != std::string::npos && st.find("box rest 300 s") != std::string::npos); }
    // a squeezed chart (wide candles: the last one ends 1790, gap 188 < 356 - room for the labels too): nothing drawn yet, the margin asked
    { gc.barW = 60; cyc(x, gc); CHECK(S && S->colPlace.find("making room") == 0 && !hasText(gc, "< Liquidity")); gc.barW = 10; }
    // a Limit Profile on the chart gives the slot: used, nothing asked
    { bb::Rect R; R.l = 1500; R.r = 1710; R.t = gc.paneTop; R.b = gc.paneBottom; bb::bbSet(K("LRA_LCR_", gc), bb::encBanner(1, R));
      const int sets = gc.marginSets; cyc(x, gc); CHECK(S && S->colPlace.find("Limit Profile slot 1500-1710") == 0 && S->needPx == 0); cyc(x, gc); CHECK(gc.marginSets == sets);
      bb::bbSet(K("LRA_LCR_", gc), std::string()); }
    // (review) an INVALID Limit Profile record (too narrow) is no slot: the own space stays and the margin stays asked
    { bb::Rect R; R.l = 1500; R.r = 1520; R.t = gc.paneTop; R.b = gc.paneBottom; bb::bbSet(K("LRA_LCR_", gc), bb::encBanner(1, R)); cyc(x, gc);
      CHECK(S && S->colPlace.find("own space (3-hour)") == 0 && S->needPx == 306); bb::bbSet(K("LRA_LCR_", gc), std::string()); }
    // (review M2) another indicator's column at the right of this chart (a Delta Profile drawing): stand down - no margin fight, nothing drawn
    { const int keep = gc.marginOpt;
      cb::publish(cb::DELTA, "GCG7", 10800, "gc3h", lqMs(), 110); cyc(x, gc);
      gc.marginOpt = 200; const int sets = gc.marginSets;   // the Delta Profile set its own margin: the column must not take it back
      cb::publish(cb::DELTA, "GCG7", 10800, "gc3h", lqMs() + 1, 110); cyc(x, gc); cb::publish(cb::DELTA, "GCG7", 10800, "gc3h", lqMs() + 2, 110); cyc(x, gc);
      CHECK(S && S->colPlace.find("no room: the Delta Profile column") == 0 && S->needPx == 0 && !hasText(gc, "< Liquidity") && gc.marginSets == sets && gc.marginOpt == 200);
      cb::clear(cb::DELTA, "GCG7", 10800, "gc3h"); gc.marginOpt = keep; cyc(x, gc); CHECK(S && S->colPlace.find("own space (3-hour)") == 0); }
    { std::string v; CHECK(bb::bbGet(bb::key("LRA_HTR_", "GCG7", 0, std::string()), v) && !v.empty()); }
    x->destroy(); delete static_cast<LiqProfile*>(x);
    { std::string v; CHECK(!bb::bbGet(bb::key("LRA_HTR_", "GCG7", 0, std::string()), v) || v.empty()); }   // (1.11.0 review S2) the removed 3-hour column's rows go at once
    // ---- the 3-MINUTE chart: unchanged - no history files read, 30 s box rest, no own space, nothing drawn without the Limit Profile ------
    {   mock::Host es; es.symbol = "GCG7"; es.root = "QGC"; es.chart = "gc3"; es.seconds = 180; es.tick = 0.1f; es.priceBase = 3600; es.visFrom = 0;
        const unsigned long t0 = (unsigned long)((now / 180) * 180 - 180 * 59);
        for (int i = 0; i < 60; ++i) { mock::Bar b; b.time = t0 + (unsigned long)(i + 1) * 180; b.open = 3760; b.high = 3770; b.low = 3750; b.close = 3760; es.bars.push_back(b); }
        es.visTo = 59; for (const char* p : { "LRA_LCR_", "LRA_PBA_" }) bb::bbSet(K(p, es), std::string());
        mock::current = &es; cppExtension* y = CreateExtension(); y->setup(); y->init(); cyc(y, es); cyc(y, es);
        LQState* T = static_cast<LQState*>(es.data);
        CHECK(T && T->spb == 180 && T->htfMboFiles == 0 && T->htf3mFiles == 0 && T->trk.boxS == 30 && T->needPx == 0 && es.marginSets == 0);
        CHECK(T && T->colPlace.find("no slot") == 0);
        y->destroy(); delete static_cast<LiqProfile*>(y); }
    CHECK(std::string(lqp::VERSION) == "1.15.0" && std::string(LQP_VERSION) == "1.15.0" && std::string(LQC_HOST_VERSION) == "1.13.0" && std::string(lvq::VERSION) == "1.3.0");
    std::printf(fails ? "FAILED: %d checks, %d failed\n" : "ALL PASS: %d checks, %d failed\n", checks, fails); return fails ? 1 : 0;
}
