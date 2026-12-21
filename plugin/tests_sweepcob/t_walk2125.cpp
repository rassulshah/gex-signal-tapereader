// t_walk2125.cpp - (2.13.7: P always 50-80% back - the walk, else the highlighted block, else the busiest there) Price Wave 2.12.5 (Rassul 2026-12-19 04:46-04:49 CT "when i draw it manually looking at the prices below 50% , i get the yellow
// line", "i used irt profile tool , drew it from low to high and then moved the high point backward finding the poc below 50%", "go"): wavePocWalk -
// the wave's profile with its end moved back one candle at a time; the first window whose POC is deeper than the 50% gives P (deeper than 80%: the
// busiest 50-80% of that window - REMOVED 04:53 "we need to continue to use the approach that the manual tool uses even if it is deeper than
// 80%": the window POC stays); none: wavePocPick (the busiest 50-80% of the whole wave).
// GC Fri 12/18, IRT's 1-minute footprint grouped into the 3-minute candles (price in ticks of 0.1, lots).
#include "../SweepCobLogic.h"
#include <cstdio>
#include <string>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
typedef std::vector<std::vector<std::pair<long long, double> > > Bars;
static swc::WavePoc wave(int dir, double org, double ext, const Bars& b) { swc::WavePoc P; P.dir = dir; P.org = org; P.ext = ext; std::map<long long, double> acc;
    for (const auto& c : b) for (const auto& r : c) acc[r.first] += r.second; for (const auto& q : acc) P.rows.push_back({q.first * 0.1, q.second}); return P; }
static Bars mirror(const Bars& b, long long sum) { Bars o; for (const auto& c : b) { o.emplace_back(); for (const auto& r : c) o.back().push_back({sum - r.first, r.second}); } return o; }
int main() {
    chk(std::string(swc::VERSION) == "2.13.9", std::string("Price Wave ") + swc::VERSION);
    const Bars B15 = {{{36674,1},{36675,2},{36676,3},{36677,4},{36679,1},{36685,2},{36687,3},{36688,1},{36689,3},{36690,2},{36692,3},{36693,1},{36694,1},{36695,3},{36696,2},{36697,3},{36698,3}},
      {{36689,1},{36690,3},{36691,5},{36692,4},{36693,5},{36694,2},{36697,2}},
      {{36694,2},{36695,1},{36696,2},{36697,3},{36699,1},{36703,9},{36704,5},{36705,1},{36706,3},{36707,5},{36708,4},{36709,1},{36710,16},{36712,1},{36714,10}},
      {{36710,1},{36713,3},{36714,6},{36715,11},{36716,4},{36717,4},{36718,1},{36719,4},{36720,10},{36721,2}},
      {{36716,1},{36717,2},{36719,3},{36720,9},{36722,4},{36723,2},{36724,5},{36725,2},{36727,2},{36728,4},{36729,8},{36730,20},{36731,7},{36732,4},{36733,2},{36734,9},{36735,8},{36736,1},{36737,1},{36738,1},{36739,3},{36740,2},{36741,1}},
      {{36726,2},{36727,3},{36728,4},{36729,5},{36730,5},{36731,4},{36732,4},{36733,8},{36734,2},{36735,2},{36736,5},{36737,5},{36738,1},{36739,2},{36740,4},{36741,2}},
      {{36732,2},{36734,2},{36735,7},{36736,6},{36737,1},{36738,3},{36739,7},{36740,4},{36741,4},{36742,2},{36744,1}},
      {{36728,1},{36729,1},{36731,6},{36732,5},{36733,2},{36734,2},{36735,7},{36736,2},{36738,2},{36739,3},{36740,2},{36742,3},{36743,13},{36744,9},{36745,8},{36746,10},{36747,17},{36748,8},{36749,6},{36750,11},{36751,7},{36752,8}},
      {{36741,1},{36742,1},{36743,3},{36744,12},{36745,2},{36746,11},{36747,15},{36748,3},{36749,8},{36750,8},{36751,8},{36752,1},{36753,3},{36754,5},{36756,1}},
      {{36747,1},{36749,7},{36750,7},{36751,7},{36752,19},{36753,10},{36754,6},{36755,12},{36756,11}},
      {{36752,5},{36753,6},{36754,20},{36755,6},{36756,18},{36757,16},{36758,4},{36759,5},{36760,12},{36761,6},{36762,4},{36763,5},{36764,8},{36765,29},{36766,20},{36767,5},{36768,10},{36769,14},{36770,1},{36772,2},{36773,1}}};
    const Bars B11 = {{{36612,1},{36613,2},{36614,4},{36615,3},{36616,3},{36619,8},{36620,3},{36621,2},{36622,2},{36623,11},{36624,10},{36625,20},{36626,5},{36627,5},{36628,9},{36629,19},{36630,9},{36631,8},{36632,17},{36633,9},{36634,14},{36635,18},{36636,22},{36637,7},{36638,6},{36639,1},{36640,1},{36643,2},{36644,4},{36645,13},{36646,6},{36647,4},{36648,3},{36649,1}},
      {{36626,2},{36627,2},{36628,5},{36629,1},{36630,2},{36631,3},{36632,9},{36633,2},{36634,4},{36635,1},{36636,1},{36637,3},{36638,2},{36640,4},{36641,10},{36642,3},{36645,1},{36646,2},{36647,2},{36648,2},{36649,1},{36650,15},{36651,5},{36652,2},{36653,2},{36654,3},{36655,4},{36656,41},{36657,11},{36658,6},{36660,3},{36662,4},{36663,1}},
      {{36663,2},{36664,12},{36665,1},{36667,1},{36668,4},{36669,5},{36670,2},{36671,4},{36672,15},{36673,2},{36674,3},{36675,1},{36676,1},{36677,4},{36678,10},{36679,12},{36680,55},{36681,6},{36682,10},{36683,12},{36684,19},{36685,18},{36686,27},{36687,62},{36688,20},{36689,4},{36690,8},{36691,3},{36692,3},{36693,5},{36694,5},{36695,7},{36696,13}},
      {{36671,1},{36672,3},{36673,11},{36674,5},{36676,11},{36677,9},{36678,18},{36679,3},{36680,3},{36681,5},{36682,7},{36683,10},{36684,7},{36685,12},{36686,5},{36687,14},{36688,17},{36689,9},{36690,13},{36691,4},{36692,7},{36693,6},{36694,9},{36695,9},{36696,2}},
      {{36693,2},{36694,7},{36695,7},{36696,11},{36697,7},{36698,11},{36699,1},{36700,7},{36701,4},{36702,3},{36703,7},{36704,6},{36705,2},{36706,4},{36707,2},{36708,10},{36709,14},{36710,9},{36711,13},{36712,15},{36713,48},{36714,13},{36715,16},{36716,16},{36717,25},{36718,26},{36719,13},{36720,17},{36721,5},{36722,10},{36723,8},{36724,35},{36725,11},{36726,4},{36727,6},{36728,5},{36729,6},{36730,14},{36731,47},{36732,13},{36733,17},{36734,12},{36735,18},{36736,20},{36737,10},{36738,4},{36739,5},{36740,4},{36741,4},{36742,1}},
      {{36729,5},{36730,24},{36731,15},{36732,12},{36733,15},{36734,13},{36735,9},{36736,15},{36737,30},{36738,21},{36739,14},{36740,10},{36741,14},{36742,2},{36743,6}},
      {{36718,5},{36719,11},{36720,4},{36721,7},{36722,5},{36723,4},{36724,7},{36725,11},{36726,9},{36727,4},{36728,3},{36729,4},{36730,11},{36731,15},{36732,7},{36733,7},{36734,9},{36735,9},{36736,1},{36737,5},{36738,7},{36739,5},{36740,6},{36741,4},{36742,6},{36743,9},{36744,2},{36745,1}},
      {{36707,3},{36708,5},{36709,6},{36710,7},{36711,4},{36712,7},{36713,8},{36714,19},{36715,7},{36716,7},{36717,6},{36718,4},{36719,1},{36720,7},{36721,10},{36722,12},{36723,5},{36724,5},{36725,1},{36726,1},{36727,2},{36728,1},{36730,3},{36731,3},{36732,2},{36733,9},{36734,6},{36735,4},{36736,5},{36737,16},{36738,6},{36739,5},{36740,3},{36741,4},{36742,6},{36743,2},{36744,4},{36745,5},{36746,3},{36747,1},{36748,1}}};
    {   swc::WavePoc P = wave(1, 3667.4, 3677.3, B15); const bool ok = swc::wavePocWalk(P, B15, 0.1);
        chk(B15.size() == 11 && ok && std::fabs(P.pocPx - 3671.0) < 1e-6 && P.pocVol == 17, "3:27 PM Rly: P 3671.0 (17 lots) = his line, the window to 3:36 (got " + std::to_string(P.pocPx) + ", " + P.why + ")");
        swc::WavePoc Q = wave(1, 3667.4, 3677.3, B15); swc::wavePocPick(Q, 0.1);
        chk(std::fabs(Q.pocPx - 3672.0) < 1e-6, "the whole-wave busiest 50-80% was 3672.0 (19 lots: the 3:39 candle added 9) - 2.12.4");
        const Bars M = mirror(B15, 36674 + 36773); swc::WavePoc R = wave(-1, 3677.3, 3667.4, M);
        chk(swc::wavePocWalk(R, M, 0.1) && std::fabs(R.pocPx - (3667.4 + 3677.3 - 3671.0)) < 1e-6, "bearish mirror: P 3673.7");
        chk(swc::wpPocText(P, 0.1) == "64% POC 3671.0" && swc::wpPocText(R, 0.1) == "64% POC 3673.7", "(2.13.8) labels \"" + swc::wpPocText(P, 0.1) + "\" / bearish \"" + swc::wpPocText(R, 0.1) + "\""); }
    {   swc::WavePoc P = wave(1, 3661.2, 3674.8, B11); const bool ok = swc::wavePocWalk(P, B11, 0.1);
        chk(B11.size() == 8 && ok && std::fabs(P.pocPx - 3665.6) < 1e-6 && P.why.find("walk-back") != std::string::npos, "(2.13.9, 11:33 \"prioritize the walkback\") 11:33 AM Rly: P 3665.6 = his yellow line (the window to candle 2, " + std::to_string(P.pocVol) + " lots, " + std::to_string((int)std::lround(100 * (3674.8 - P.pocPx) / (3674.8 - 3661.2))) + "% back); the block's 3667.8 (2.13.7) is no longer first (got " + std::to_string(P.pocPx) + ", " + P.why + ")");
        { swc::WavePoc Q = wave(1, 3661.2, 3674.8, B11); const Bars none; swc::wavePocWalk(Q, none, 0.1);
          chk(std::fabs(Q.pocPx - 3667.8) < 1e-6 && Q.pocVol == 28 && Q.why.find("highlighted block") != std::string::npos, "without the candles (no walk-back): the block's 3667.8 (28 lots) - the 1:27 PM pullback low 3668.0 held 2 ticks above it"); } }
    // made-up: wave 100 -> 112 (50% = 106, 80% = 102.4), ticks of 0.1
    {   Bars b = { { {1003, 50}, {1010, 5} }, { {1080, 60} }, { {1100, 70} } };   // the windows' POCs: 110 / 108 (above the 50%), then 100.3 (97.5% back); the POC stays (deeper than 80%)
        swc::WavePoc P = wave(1, 100, 112, b); chk(swc::wavePocWalk(P, b, 0.1) && std::fabs(P.pocPx - 100.3) < 1e-6, "(2.13.7) no window POC 50-80%, no block or trade 50-80%: the busiest deeper than 50% (still 100.3)");
        Bars c = { { {1003, 50}, {1040, 20} }, { {1080, 60} }, { {1100, 70} } };
        swc::WavePoc Q = wave(1, 100, 112, c); chk(swc::wavePocWalk(Q, c, 0.1) && std::fabs(Q.pocPx - 104.0) < 1e-6 && Q.pocVol == 20 && Q.why.find("highlighted block") != std::string::npos, "(2.13.7) the window POC 100.3 is 97.5% back: not 50-80% - the 104.0 row in its highlighted block (1.6x) instead (was 100.3 under 04:53)");
        Bars c2 = { { {1003, 5}, {1018, 50}, {1040, 20} }, { {1080, 60} }, { {1100, 70} } };   // 101.8 = 85% back: deeper than 80% but under 90% - it stays (04:53)
        swc::WavePoc Q2 = wave(1, 100, 112, c2); chk(swc::wavePocWalk(Q2, c2, 0.1) && std::fabs(Q2.pocPx - 104.0) < 1e-6 && Q2.why.find("no highlighted block") != std::string::npos, "(2.13.7) a window POC 85% back (101.8) no longer counts; no block 50-80%: the busiest 50-80% (104.0)");
        Bars d = { { {1080, 60} }, { {1100, 70}, {1050, 10} } };   // every window's POC above the 50%: the busiest 50-80% of the whole wave (105.0)
        swc::WavePoc R = wave(1, 100, 112, d); chk(swc::wavePocWalk(R, d, 0.1) && std::fabs(R.pocPx - 105.0) < 1e-6 && R.why.find("no window POC") != std::string::npos, "no window's POC below the 50%: the whole wave's busiest 50-80% (105.0)");
        Bars e = { { {1020, 30} }, { {1050, 40} }, { {1090, 90} } };   // window to candle 2: POC 105.0 (58%) - the latest window wins over the one before
        swc::WavePoc T = wave(1, 100, 112, e); chk(swc::wavePocWalk(T, e, 0.1) && std::fabs(T.pocPx - 105.0) < 1e-6 && T.pocVol == 40, "the latest window whose POC is below the 50% (to candle 2: 105.0, 40 lots)"); }
    // (05:05 "it needs to match the tool") the tool's box top = the dragged-back candle's high: an earlier candle's 108.0 (above it) is not counted
    {   Bars f = { { {1010, 30} }, { {1080, 50} }, { {1050, 40}, {1060, 10} }, { {1110, 100} } };
        swc::WavePoc P = wave(1, 100, 112, f); chk(swc::wavePocWalk(P, f, 0.1) && std::fabs(P.pocPx - 105.0) < 1e-6 && P.pocVol == 40,
            "window to candle 3: box top 106.0 (its high) - the 108.0 row of candle 2 is above the box: POC 105.0 (counting it would give 108.0, then 101.0)");
        const Bars M = mirror(f, 1000 + 1120); swc::WavePoc Q = wave(-1, 112, 100, M);
        chk(swc::wavePocWalk(Q, M, 0.1) && std::fabs(Q.pocPx - 107.0) < 1e-6, "bearish mirror: box bottom = the candle's low (P 107.0)"); }
    // (2.13.7, Rassul 2026-12-20 07:55 CT) HG Fri 12/18, the 9:09 -> 9:27 AM Cob ONL 1.8x (5.4255 -> 5.4470), the recorded trades per 3-minute candle
    // (price in ticks of 0.0005, lots): the whole wave's POC is the low itself (63 lots at the 9:06 sweep, 100% back) - P = the busiest 50-80%: 5.4310 (54 lots)
    {   const Bars H = {{{10851,63},{10852,10},{10853,16},{10854,9},{10855,11},{10856,27},{10857,40},{10858,21},{10859,33},{10860,27},{10861,14},{10862,10},{10863,11},{10864,8},{10865,1},{10866,5},{10869,1},{10870,1},{10871,1}},{{10867,8},{10868,18},{10869,12},{10870,25},{10871,6},{10872,7},{10873,1}},{{10860,3},{10861,3},{10862,7},{10866,3},{10867,7},{10868,2},{10869,8},{10870,16},{10871,6},{10872,6},{10873,2},{10874,5},{10875,8}},{{10861,1},{10862,37},{10863,35},{10864,37},{10865,7},{10866,6},{10867,3}},{{10863,2},{10864,6},{10865,5},{10866,1},{10867,1},{10868,4},{10870,2},{10871,2},{10872,1},{10873,2},{10876,3},{10877,3},{10878,1},{10879,7},{10880,6},{10881,4}},{{10874,5},{10875,2},{10876,10},{10877,2},{10878,5},{10880,1},{10881,1},{10882,1},{10883,7},{10884,14},{10885,8},{10886,17},{10887,3},{10888,11}},{{10883,5},{10884,9},{10885,5},{10886,6},{10887,11},{10888,25},{10889,13},{10890,8},{10891,12},{10892,8},{10893,10},{10894,5}}};
        swc::WavePoc P; P.dir = 1; P.org = 5.4255; P.ext = 5.447; std::map<long long, double> acc; for (const auto& c : H) for (const auto& r : c) acc[r.first] += r.second;
        for (const auto& q : acc) P.rows.push_back({q.first * 0.0005, q.second});
        const bool okH = swc::wavePocWalk(P, H, 0.0005);
        chk(okH && std::fabs(P.pocPx - 5.431) < 1e-9 && P.pocVol == 54 && P.why.find("highlighted block") != std::string::npos,
            "HG 9:27 AM Cob ONL: P 5.4310 (54 lots, 74% back, in the green block) - not the 9:06 sweep's 5.4255 (got " + std::to_string(P.pocPx) + ", " + P.why + ")");
        chk(swc::wpPocText(P, 0.0005) == "74% POC 5.4310", "(2.13.8) HG label \"" + swc::wpPocText(P, 0.0005) + "\" (his chart: \"74% POC 5.4310 \xB7 54\")"); }
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
