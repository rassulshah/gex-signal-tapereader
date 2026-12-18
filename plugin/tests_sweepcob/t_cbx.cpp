// build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_cbx.cpp -o t_cbx && ./t_cbx [bars-dir]   (from plugin\tests_sweepcob)
// CobBoxLogic.h 1.3.0 (2026-12-04: rsLayout / cobLayout; 1.0.0 2026-12-02): sessions, the 2-hour prior-session rule, the RS line (shade, sort, -, *), the Cob line (newest first,
// fading), the shared value round trip, the layout (wraps, stays inside its width); with a bars dir: the real GC / HG / ES / 6E lines of 2026-12-02.
#include "../SweepCobLogic.h"
#include "../CobBoxLogic.h"
#include <cstdio>
#include <fstream>
#include <string>
static int passes = 0, fails = 0;
#define C(x, m) do { if (x) ++passes; else { ++fails; std::printf("FAIL %s (line %d)\n", m, __LINE__); } } while (0)
static long long T(int d, int h, int m) { return (20789LL + d) * 86400 + h * 3600 + m * 60; }   // d 0 = 2026-12-02 (day 20789)
int main(int argc, char** argv) {
    std::printf("[1] sessions\n");
    C(cbx::sessionStart("ES", T(0, 12, 0)) == T(0, 8, 30), "ES noon -> RTH from 8:30");
    C(cbx::sessionStart("ES", T(0, 7, 0)) == T(-1, 17, 0), "ES 7:00 -> overnight from yesterday 5 PM");
    C(cbx::sessionStart("ES", T(0, 18, 0)) == T(0, 17, 0), "ES 6 PM -> overnight from 5 PM");
    C(cbx::sessionStart("GC", T(0, 7, 25)) == T(0, 7, 20), "GC 7:25 -> RTH from 7:20");
    C(cbx::sessionStart("HG", T(0, 7, 9)) == T(-1, 17, 0), "HG 7:09 -> still overnight");
    // (1.5.0) the RS sessions: Asia 5 PM, London 2 AM, RTH at the open
    C(cbx::rsStart("ES", T(0, 1, 59)) == T(-1, 17, 0) && std::string(cbx::rsName("ES", T(0, 1, 59))) == "Asia", "1:59 AM = Asia (from 5 PM)");
    C(cbx::rsStart("ES", T(0, 2, 0)) == T(0, 2, 0) && std::string(cbx::rsName("ES", T(0, 7, 0))) == "Lon", "2:00 AM .. the open = London");
    C(cbx::rsStart("GC", T(0, 7, 25)) == T(0, 7, 20) && cbx::rsStart("ES", T(0, 7, 25)) == T(0, 2, 0), "7:25: GC in RTH, ES still London");
    C(cbx::rsStart("ES", T(0, 18, 0)) == T(0, 17, 0), "6 PM = Asia from 5 PM");
    C(cbx::rsHeader(T(0, 22, 0)) == "RS Asia" && cbx::rsHeader(T(0, 4, 0)) == "RS Lon" && cbx::rsHeader(T(0, 7, 25)) == "RS" && cbx::rsHeader(T(0, 10, 0)) == "RS RTH", "header names the session only when every market shares it");
    C(cbx::isRth("ES", T(0, 15, 30)) && !cbx::isRth("ES", T(0, 17, 1)), "RTH runs to 5 PM");
    std::printf("[2] the producer\n");
    std::vector<cbx::WaveIn> W;
    W.push_back({ T(0, 7, 0), T(0, 7, 45), -1, 5.0, true, "ONH/PDH" });     // overnight Cob 45 min before the open
    W.push_back({ T(0, 6, 0), T(0, 6, 10), 1, 4.0, true, "S1" });           // 2 h 20 min before: never
    W.push_back({ T(0, 8, 33), T(0, 9, 0), 1, 10.0, false, "" });
    W.push_back({ T(0, 8, 0), T(0, 8, 30), 1, 50.0, false, "" });   // starts before the open: not this session's
    W.push_back({ T(0, 9, 0), T(0, 9, 30), -1, 4.0, true, "PDH/PFH" });
    W.push_back({ T(0, 9, 30), T(0, 9, 45), 1, 2.0, false, "" });
    cbx::Line L = cbx::lineOf("ES", T(0, 9, 50), 0.25, W);
    C(L.sess == T(0, 8, 30), "the line's session"); C(std::fabs(L.up - 48) < 1e-9 && std::fabs(L.dn - 16) < 1e-9, "RS ticks from the session's waves only (12 / 0.25 up, 4 / 0.25 down)");
    C(L.cobs.size() == 2 && L.cobs[0].lv == "ONH" && L.cobs[1].lv == "PDH", "Cobs: the 7:45 (inside 2 h before) and 9:30; the first level only; the 6:10 dropped");
    std::printf("[3] the Cob line - the 2-hour rule, newest first, fading\n");
    { std::vector<cbx::Line> Ls{ L }; auto c = cbx::cobLine(Ls, T(0, 9, 50));
      C(c.size() == 2 && c[0].post == "PDH 9:30 AM" && c[1].post == "ONH 7:45 AM", "at 9:50 both, newest left");
      C(c[0].bg == cbx::DN3[2] && c[1].bg == cbx::DN3[0], "newest brightest, the prior-session one darkest");
      c = cbx::cobLine(Ls, T(0, 10, 31)); C(c.size() == 1 && c[0].post == "PDH 9:30 AM", "after 2 h into the session the prior-session Cob is gone");
      c = cbx::cobLine(Ls, T(0, 10, 29)); C(c.size() == 2, "still there at 10:29"); }
    { cbx::Line a; a.mkt = "GC"; a.sess = T(0, 7, 20); a.now = T(0, 11, 48); a.up = 661; a.dn = 934; a.cobs = { { -1, "R2", T(0, 8, 33) }, { -1, "ONH", T(0, 9, 30) } };
      cbx::Line b; b.mkt = "HG"; b.sess = T(0, 7, 10); b.now = a.now; b.up = 264; b.dn = 335; b.cobs = { { -1, "R1", T(0, 1, 12) }, { -1, "ONH", T(0, 8, 27) }, { -1, "ONH", T(0, 9, 30) } };
      cbx::Line e; e.mkt = "EU"; e.sess = T(0, 7, 20); e.now = T(0, 9, 33); e.up = 104; e.dn = 88; e.cobs = { { 1, "ONL", T(0, 8, 30) } };
      std::vector<cbx::Line> Ls{ a, b, e }; auto c = cbx::cobLine(Ls, T(0, 11, 48));
      C(c.size() == 5, "11:48: HG 1:12 AM is not shown (not in the 2 h before HG's session, and past 2 h in)");
      C(c[0].pre == "GC" && c[1].pre == "HG" && c[2].pre == "GC" && c[3].pre == "6E" && c[4].pre == "HG", "order: 9:30 GC, 9:30 HG, 8:33 GC, 8:30 6E, 8:27 HG");
      C(c[0].bg == cbx::DN3[2] && c[1].bg == cbx::DN3[2] && c[2].bg == cbx::DN3[1] && c[3].bg == cbx::UP3[0] && c[4].bg == cbx::DN3[0], "same time same shade, then fading; 6E green");
      std::printf("[4] the RS line\n");
      auto r = cbx::rsLine(Ls, T(0, 11, 48));
      C(r.size() == 7 && r[0].pre == "6E" && r[1].pre == "HG" && r[2].pre == "GC", "most bullish left (6E), most bearish right of those with data (GC)");
      C(r[0].post == "#1*" && r[0].bg == cbx::RS_UP[3] && r[0].fg == cbx::C_BLACK && r[0].top && r[0].dir == 1, "(1.2.0) 6E: the only bull = the leader: brightest green, black text, outlined; two decimals, * (bars stopped 9:33)");
      C(r[1].post == "#2" && r[1].bg == cbx::RS_DN[2] && !r[1].top && r[2].post == "#3" && r[2].bg == cbx::RS_DN[3] && r[2].top, "(1.2.0) by rank from the right: GC 1.4x (weakest) brightest red + outline, HG 1.3x one step darker");
      { cbx::Line f1 = a; f1.up = 102; f1.dn = 100; std::vector<cbx::Line> F{ f1 }; auto rf = cbx::rsLine(F, T(0, 11, 48)); C(rf[0].bg == cbx::RS_UP[0] && rf[0].fg == cbx::C_WHITE, "(1.2.0) a lean under 1.05x stays faintest even as the leader"); }
      C(r[3].none && r[6].none && r[3].post == "-", "markets with no line: - last, no rank");
      { cbx::Line w = a; w.now = T(0, 1, 50); std::vector<cbx::Line> Wl{ w }; auto rw = cbx::rsLine(Wl, T(0, 2, 5)); C(rw[0].none || rw.back().none, "(1.5.0) an Asia line is - once London starts"); }
      { cbx::Line f2 = a; f2.up = 100; f2.dn = 100; f2.sess = T(0, 8, 0); std::vector<cbx::Line> F{ a, f2 }; F[1].mkt = "CL"; auto rf = cbx::rsLine(F, T(0, 11, 48)); C(rf[0].post == "#1" && rf[0].pre == "CL" && rf[0].dir == 0 && rf[1].post == "#2" && rf[1].pre == "GC", "(1.5.0) an even market is ranked too (CL #1 even, GC #2 bearish)"); }
      cbx::Line z; z.mkt = "NG"; z.sess = T(0, 8, 0); z.now = T(0, 11, 48); z.up = 300; z.dn = 100; std::vector<cbx::Line> Z{ z };
      auto rz = cbx::rsLine(Z, T(0, 11, 48)); C(rz[0].pre == "NG" && rz[0].post == "#1" && rz[0].bg == cbx::RS_UP[3] && rz[0].fg == cbx::C_BLACK, "3.0x bright green, black text");
      z.sess = T(-1, 8, 0); Z[0] = z; rz = cbx::rsLine(Z, T(0, 11, 48)); C(rz.back().none || rz[0].none, "yesterday's line = -");
      std::printf("[5] the shared value\n");
      cbx::Line back; C(cbx::decode("HG", cbx::encode(5000, b), 6000, back) && back.cobs.size() == 3 && back.cobs[2].lv == "ONH" && back.sess == b.sess && std::fabs(back.up - 264) < 0.1, "round trip");
      { cbx::Line hb = b; hb.htf = -1; cbx::Line bk2; C(cbx::decode("HG", cbx::encode(5000, hb), 6000, bk2) && bk2.htf == -1 && bk2.cobs.size() == 3, "round trip with the 3-hour rotation (7th field)");
        std::string old6 = cbx::encode(5000, b); { const std::vector<std::string> fs = cbx::split(old6, '|'); old6.clear(); for (int i = 0; i < 6; ++i) old6 += (i ? "|" : "") + fs[(size_t)i]; } C(cbx::decode("HG", old6, 6000, bk2) && bk2.htf == 0, "an old 6-field value still reads (rotation unknown)");
        { const std::vector<std::string> fs = cbx::split(cbx::encode(5000, b), '|'); std::string v6; for (int i = 0; i < 6; ++i) v6 += (i ? "|" : "") + fs[(size_t)i];   // (1.9.0) the value has 9 fields now: the 7th made bad
          C(!cbx::decode("HG", v6 + "|2", 6000, bk2), "a bad rotation value is refused"); } }
      C(!cbx::decode("HG", "garbage", 6000, back) && !cbx::decode("HG", "1|2|3|4|5|1,2;", 6000, back) && !cbx::decode("HG", cbx::encode(0, b), cbx::FRESH_MS + 10, back), "garbled / short / old values refused");
      std::printf("[6] the layout\n");
      auto tw = [](const std::string& s, bool) { return (int)s.size() * 7; };
      auto rowsOf = [](const cbx::Layout& L, int k) { std::vector<int> ys; for (auto& i : L.items) if (i.k == k && std::find(ys.begin(), ys.end(), i.y0) == ys.end()) ys.push_back(i.y0); return (int)ys.size(); };
      auto inside = [](const cbx::Layout& L) { for (auto& i : L.items) if (i.x0 < L.l || i.x1 > L.l + L.w + 2 || i.y0 < L.t || i.y1 > L.t + L.h) return false; return true; };
      // (1.3.0) the RS box: chips two rows tall, market on row 1, ratio on row 2
      cbx::Layout R1 = cbx::rsLayout(r, 100, 10, 2000, 15, tw);
      int chipFills = 0, tall = 0; for (auto& i : R1.items) if (i.k == 0 && i.x1 - i.x0 > 2 && i.y1 - i.y0 > 20) { ++chipFills; if (i.y1 - i.y0 == 30) ++tall; }
      C(R1.w > 0 && R1.l == 100 && R1.t == 10 && R1.h == 2 + 15 + 2 + 15 + 2 + 30 + 3 /* 1.10.0: the RS chip one line; 1.11.0: + the SR row; 1.12.0: + the Align row on top; 1.13.0: one line; 1.16.0: SR + Signal one row */, "RS: one row of chips; the RS chip is one 15 px line (1.10.0), the Signal chip (SR or Cob, 1.16.0) two");
      { int pre = -1, post = -1, xp = -1, xq = -1; for (auto& i : R1.items) { if (i.k == 1 && i.s == r[0].pre) { pre = i.y0; xp = i.x0; } if (i.k == 1 && i.s == r[0].post && post < 0) { post = i.y0; xq = i.x0; } }
        C(pre >= 0 && post > pre && post - pre <= 15 + 2 + 15, "RS (1.12.0, Rassul 18:01 'move the name of the marekt like ES from RS to Align'): the market's name in the Align chip, its RS value in the chip under it"); (void)xp; (void)xq; }
      cbx::Layout R2 = cbx::rsLayout(r, 100, 10, 200, 15, tw); C(R2.h > R1.h && R2.w <= 200 && inside(R2), "RS narrow: wraps onto a 2nd chip row, inside its width");
      C(inside(R1), "RS: everything inside the frame");
      {   // (1.6.1) a width where the normal chips wrap but the tight ones fit: one row
        const int wN = R1.w; cbx::Layout T = cbx::rsLayout(r, 100, 10, wN - 6, 15, tw); C(T.w > 0 && T.h == R1.h && T.w <= wN - 6 && inside(T), "RS: tighter chips instead of a 2nd row when they fit"); }
      {   // (1.6.0) the Signal row: the latest Cob / Rly per market, encoded, decoded and drawn under the RS chip
        cbx::Line Ls; Ls.mkt = "NQ"; Ls.now = 1000000; Ls.sess = 990000; Ls.up = 10; Ls.dn = 5; Ls.htf = -1; Ls.sig.k = 'C'; Ls.sig.dir = -1; Ls.sig.t = 999000; Ls.sig.lv = "PWH";
        cbx::Line Dd; const bool dec = cbx::decode("NQ", cbx::encode(5, Ls), 5, Dd);
        C(dec && Dd.sig.k == 'C' && Dd.sig.dir == -1 && Dd.sig.t == 999000 && Dd.sig.lv == "PWH" && Dd.htf == -1, "Signal: the latest Cob round-trips through the line value");
        cbx::Line Lr = Ls; Lr.sig.k = 'R'; Lr.sig.dir = 1; Lr.sig.lv = ""; cbx::Line Dr; C(cbx::decode("NQ", cbx::encode(5, Lr), 5, Dr) && Dr.sig.k == 'R' && Dr.sig.dir == 1, "Signal: a Rly round-trips");
        cbx::Line Dn; cbx::Line Ln = Ls; Ln.sig = cbx::Sig(); C(cbx::decode("NQ", cbx::encode(5, Ln), 5, Dn) && Dn.sig.k == 0, "Signal: none = '-'");
        cbx::Line D7; C(cbx::decode("NQ", "5|1000000|990000|10.0|5.0||1", 5, D7) && D7.sig.k == 0, "Signal: an old 7-field value still reads");
        cbx::Line Dx; C(!cbx::decode("NQ", "5|1000000|990000|10.0|5.0||1|X,1,5,A", 5, Dx), "Signal: a garbled 8th field is refused");
        std::vector<cbx::WaveIn> W2(3); W2[0].tStart = 1; W2[0].tPivot = 990500; W2[0].dir = 1; W2[0].cob = true; W2[0].lv = "ONL/PDL";
        W2[1].tStart = 2; W2[1].tPivot = 995000; W2[1].dir = -1; W2[1].rly = true; W2[2].tStart = 3; W2[2].tPivot = 996000; W2[2].dir = 1; W2[2].size = 1;
        const cbx::Line Lw = cbx::lineOf("NQ", 1000000, 0.25, W2); C(Lw.sig.k == 'C' && Lw.sig.dir == 1 && Lw.sig.t == 990500 && Lw.sig.lv == "ONL", "(1.11.0) Signal: Cobs only - a later Rly does not replace the Cob");
        { std::vector<cbx::WaveIn> W3(1); W3[0].tStart = 2; W3[0].tPivot = 995000; W3[0].dir = -1; W3[0].rly = true; C(cbx::lineOf("NQ", 1000000, 0.25, W3).sig.k == 0, "(1.11.0) Signal: a Rly alone = none");
          cbx::Line Lr2 = Ls; Lr2.sig.k = 'R'; Lr2.sig.t = 999500; std::vector<cbx::Line> lr{ Lr2 }; bool none = true; for (const cbx::RsChip& c : cbx::rsLine(lr, 1000100)) if (c.pre == "NQ" && c.sig.k) none = false;
          C(none, "(1.11.0) Signal: an Rly sent by an older DLL on another chart is not shown"); }
        W2[2].cob = true; W2[2].lv = "S1/ONL"; const cbx::Line Lw2 = cbx::lineOf("NQ", 1000000, 0.25, W2); C(Lw2.sig.k == 'C' && Lw2.sig.lv == "S1", "Signal: a newer Cob replaces it, with its first level");
        std::vector<cbx::Line> ls{ Ls }; const std::vector<cbx::RsChip> rr = cbx::rsLine(ls, 1000100);
        {   // (1.8.0) only a signal of the last 90 minutes: at 90 min it shows, a second later it does not
            cbx::Line L9 = Ls; L9.now = 999000 + 5401; std::vector<cbx::Line> l9{ L9 };
            const std::vector<cbx::RsChip> a9 = cbx::rsLine(l9, 999000 + 5400), b9 = cbx::rsLine(l9, 999000 + 5401);
            bool sa = false, sb = false; for (const cbx::RsChip& c : a9) if (c.pre == "NQ") sa = c.sig.k == 'C'; for (const cbx::RsChip& c : b9) if (c.pre == "NQ") sb = c.sig.k != 0;
            C(sa && !sb, "(1.8.0) Signal: shown up to 90 minutes after the pivot, not after"); }
        const cbx::Layout Rs = cbx::rsLayout(rr, 100, 10, 2000, 15, tw); bool top = false, tm = false, fillRed = false, hdr = false; int ty = -1, by = -1;
        for (auto& i : Rs.items) { if (i.k == 1 && i.s == "Cob PWH") { top = true; ty = i.y0; } if (i.k == 2 && i.s == cbx::clock12(999000)) { tm = true; by = i.y0; } if (i.k == 0 && i.col == cbx::DN3[1] && i.y1 - i.y0 == 30) fillRed = true; if (i.s == "Signal") hdr = true; }
        C(top && tm && by > ty + 10 && fillRed && hdr && inside(Rs), "Signal: red chip, 'Cob PWH' over the time, header 'Signal', inside the frame");
        {   // (1.11.0) the SR row: between RS and Signal, "SR ONH" + arrow over the time, green / red by side, "-" none, 90-minute rule, newest per market
            std::vector<cbx::RsChip> q = rr; std::vector<cbx::SrIn> in;
            cbx::SrIn a; a.mkt = "NQ"; a.dir = -1; a.t = 999600; a.lv = "ONH"; in.push_back(a);
            cbx::SrIn old = a; old.t = 999000; old.lv = "PDH"; in.push_back(old);                     // an older run of NQ: the newest wins
            cbx::SrIn eu; eu.mkt = "EU"; eu.dir = 1; eu.t = 999700; eu.lv = "4HL"; in.push_back(eu);   // EU -> the "6E" chip
            cbx::SrIn bad; bad.mkt = "CL"; bad.dir = 0; bad.t = 999700; in.push_back(bad);              // no direction = none
            cbx::attachSR(q, in, 1000100);
            const cbx::RsChip* nq = nullptr; const cbx::RsChip* e6 = nullptr; const cbx::RsChip* cl = nullptr;
            for (const cbx::RsChip& c : q) { if (c.pre == "NQ") nq = &c; if (c.pre == "6E") e6 = &c; if (c.pre == "CL") cl = &c; }
            C(nq && nq->sr.dir == -1 && nq->sr.lv == "ONH" && nq->sr.t == 999600 && nq->srTop() == "SR ONH" && e6 && e6->sr.dir == 1 && e6->srTop() == "SR 4HL" && cl && cl->sr.dir == 0 && cl->srTop() == "-",
              "(1.11.0) SR: each market's newest run, EU on the 6E chip, none = '-'");
            {   // (1.11.1, Rassul 16:22 "you may need to abreviate to LHI and AHI etc.") the SR / Signal chips show the short names
                cbx::RsChip k; k.sr.dir = 1; k.sr.lv = "LonLO"; k.sig.k = 'C'; k.sig.lv = "AsiaHI";
                C(k.srTop() == "SR LLO" && k.sigTop() == "Cob AHI", "(1.11.1) short names LonLO -> LLO, AsiaHI -> AHI");
                k.sr.lv = "PFL/PDL / LonLO"; C(k.srTop() == "SR PFL/PDL / LLO", "(1.11.1) combined names keep their separators");
                k.sr.lv = "ONH"; k.sig.lv = "LonHI"; C(k.srTop() == "SR ONH" && k.sigTop() == "Cob LHI", "ON names unchanged, LonHI -> LHI"); }
            std::vector<cbx::RsChip> q9 = rr, q10 = rr; cbx::attachSR(q9, in, 999600 + cbx::SR_MAX_S); cbx::attachSR(q10, in, 999700 + cbx::SR_MAX_S + 1);
            bool s9 = false, s10 = false; for (const cbx::RsChip& c : q9) if (c.pre == "NQ") s9 = c.sr.dir != 0; for (const cbx::RsChip& c : q10) if (c.pre == "NQ" || c.pre == "6E") s10 = s10 || c.sr.dir != 0;
            C(s9 && !s10, "(1.11.0) SR: shown up to 90 minutes after the run's candle, not after");
            std::vector<cbx::RsChip> qf = rr; std::vector<cbx::SrIn> fut{ a }; fut[0].t = 1000100 + 400; cbx::attachSR(qf, fut, 1000100); bool sf = false; for (const cbx::RsChip& c : qf) if (c.pre == "NQ") sf = c.sr.dir != 0;
            C(!sf, "(1.11.0) SR: a run stamped well ahead of the clock (another PC's clock) is not shown");
            // (1.16.0, Rassul 2026-12-18 08:13 CT "combine SR and Signal to one line , which will mention SR or the Cob depending on what came later") one
            // Signal row: NQ's SR ONH (999600) is newer than its Cob PWH (999000) -> "SR ONH"; 6E's SR -> "SR 4HL"; CL none -> "-"; no "SR" row
            const cbx::Layout Q = cbx::rsLayout(q, 100, 10, 2000, 15, tw);
            int ySR = -1, yTm = -1, yCob = -1, yHs = -1, yHg = -1, yRs = -1; bool red = false, green = false, dash = false;
            for (auto& i : Q.items) { if (i.k == 1 && i.s == "SR ONH") ySR = i.y0; if (i.k == 2 && i.s == cbx::clock12(999600)) yTm = i.y0; if (i.k == 1 && i.s == "Cob PWH") yCob = i.y0;
                if (i.k == 2 && i.s == "SR") yHs = i.y0; if (i.k == 2 && i.s == "Signal") yHg = i.y0; if (i.k == 1 && i.s == "NQ") yRs = i.y0;
                if (i.k == 0 && i.col == cbx::UP3[1] && i.y1 - i.y0 == 30) green = true; if (i.k == 1 && i.s == "-" ) dash = true; }
            for (auto& i : Q.items) if (i.k == 0 && i.col == cbx::DN3[1] && i.y1 - i.y0 == 30 && i.y0 == ySR) red = true;
            C(yRs >= 0 && ySR > yRs && yCob < 0 && yTm > ySR + 10 && yHs < 0 && yHg > yRs && red && green && dash && inside(Q),
              "(1.16.0) one Signal row: NQ's newer SR ONH (not its older Cob PWH) over its time; red / green chips; '-' for none; no SR row; inside the frame");
            int arrows = 0; for (auto& i : Q.items) if (i.k == 4 && i.y0 > yRs + 10) ++arrows;
            C(arrows == 2, "(1.16.0) an arrow on each shown chip (NQ SR, 6E SR)");
            {   // the sequence: a stop run, then the Cob from it -> the Cob shows; a Cob at the same candle as the SR -> the Cob
                std::vector<cbx::RsChip> q2 = rr; std::vector<cbx::SrIn> in2; cbx::SrIn a2 = a; a2.t = 998700; in2.push_back(a2); cbx::attachSR(q2, in2, 1000100);
                const cbx::Layout Q2 = cbx::rsLayout(q2, 100, 10, 2000, 15, tw); bool cob = false, sr = false, tmC = false;
                for (auto& i : Q2.items) { if (i.k == 1 && i.s == "Cob PWH") cob = true; if (i.k == 1 && i.s == "SR ONH") sr = true; if (i.k == 2 && i.s == cbx::clock12(999000)) tmC = true; }
                C(cob && tmC && !sr, "(1.16.0) SR at 998700, then the Cob at 999000: the Cob shows (with its time)");
                cbx::RsChip k; k.sr.dir = 1; k.sr.t = 5000; k.sig.k = 'C'; k.sig.dir = 1; k.sig.t = 5000; C(k.sigKind() == 2, "(1.16.0) same candle: the Cob");
                k.sr.t = 5180; C(k.sigKind() == 1, "(1.16.0) a newer SR: the SR"); k.sig.k = 0; k.sr.t = 0; k.sr.dir = 0; C(k.sigKind() == 0, "(1.16.0) neither: none"); }
        }
      }
      {   // (1.4.0) the HTFR row: one chip per market above its RS chip, green up / red down / "-" unknown, same columns
          std::vector<cbx::RsChip> h = r; h[0].htf = 1; if (h.size() > 1) h[1].htf = -1; for (size_t k = 2; k < h.size(); ++k) h[k].htf = 0;
          cbx::Layout H = cbx::rsLayout(h, 100, 10, 2000, 15, tw);
          int up = 0, dn = 0, hdr = 0; for (auto& i : H.items) { if (i.k == 0 && i.y1 - i.y0 == 16) { if (i.col == cbx::UP3[1]) ++up; if (i.col == cbx::DN3[1]) ++dn; } if (i.k == 2 && i.s == "HTFR") hdr = i.y0; }
          int htfX = -1, rsX = -1, htfY = 1 << 30, rsY = -1;
          for (auto& i : H.items) { if (i.k == 0 && i.y1 - i.y0 == 16 && i.col == cbx::UP3[1]) { htfX = i.x0; htfY = i.y0; } if (i.k == 1 && i.s == h[0].pre && i.y0 > htfY + 10) { rsY = i.y0; } }
          for (auto& i : H.items) if (i.k == 0 && i.y1 - i.y0 == 30 && i.x0 == htfX) rsX = i.x0;
          int dash = 0; for (auto& i : H.items) if (i.k == 1 && i.s.size() > 2 && i.s.substr(i.s.size() - 2) == " -") ++dash;
          C(up == 0 && dn == 0 && hdr == 0 && htfX < 0 && dash == 0 && inside(H), "(1.7.0) no HTFR row: no rotation chips, no '-', no HTFR header");
          (void)rsX; (void)rsY; }
      C(cbx::rsLayout(std::vector<cbx::RsChip>(), 100, 10, 2000, 15, tw).w == 0 && cbx::rsLayout(r, 0, 0, 60, 15, tw).w == 0, "RS: nothing / no room = no box");
      // (1.3.0) the Cob box: bottom centre, newest left, wraps upwards
      cbx::Layout Lo = cbx::cobLayout(c, 600, 900, 0, 1200, 15, tw);
      C(Lo.w > 0 && Lo.t + Lo.h == 900 && std::abs((Lo.l + Lo.l + Lo.w) / 2 - 600) <= 1 && rowsOf(Lo, 1) == 1 && inside(Lo), "Cob: one row, centred on 600, its bottom on 900");
      { int x0 = 1 << 30, xL = -1; for (auto& i : Lo.items) if (i.k == 1 && i.s == c[0].post) x0 = i.x0; for (auto& i : Lo.items) if (i.k == 1 && i.s == c.back().post) xL = i.x0; C(x0 < xL, "Cob: the newest on the left"); }
      cbx::Layout Ln = cbx::cobLayout(c, 600, 900, 400, 820, 15, tw);
      C(rowsOf(Ln, 1) >= 2 && Ln.h > Lo.h && Ln.t + Ln.h == 900 && Ln.l >= 400 && Ln.l + Ln.w <= 820 && inside(Ln), "Cob narrow: wraps upwards, bottom kept, inside [400, 820]");
      cbx::Layout Le = cbx::cobLayout(c, 5, 900, 0, 1200, 15, tw); C(Le.l == 0, "Cob: clamped at the left edge");
      cbx::Layout Rr = cbx::cobLayout(c, 1195, 900, 0, 1200, 15, tw); C(Rr.l + Rr.w <= 1200, "Cob: clamped at the right edge");
      C(cbx::cobLayout(std::vector<cbx::CobChip>(), 600, 900, 0, 1200, 15, tw).w == 0, "Cob: no Cobs = no box");
      int arrows = 0; for (auto& i : R1.items) if (i.k == 4) ++arrows; for (auto& i : Lo.items) if (i.k == 4) ++arrows; C(arrows == 3 + 5, "an arrow on every RS chip with a side (6E, HG, GC) and on every Cob");
    }
    if (argc > 1) {   // [7] the real bars of 2026-12-02 (mock/<MKT>x.txt: t o h l c v, bar END local seconds)
        std::printf("[7] real bars 2026-12-02 11:48 AM\n");
        auto run = [&](const char* m, double tick) {
            std::ifstream in((std::string(argv[1]) + "/" + m + "x.txt").c_str()); std::vector<swc::Bar> B; swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b);
            while (!B.empty() && B.back().t > T(0, 11, 48)) B.pop_back();
            swc::Engine E; E.setMarket(m, tick, 180); for (size_t i = 0; i + 1 < B.size(); ++i) E.addBar(B[i]); swc::Bar f = B.back(); swc::Engine V = swc::liveView(E, &f);
            std::vector<cbx::WaveIn> Wi; for (const swc::Wave& w : V.W) { if (w.s < 0 || w.e < 0) continue; Wi.push_back({ V.B[(size_t)w.s].t, V.B[(size_t)w.e].t, w.dir, w.size, w.cob, w.lv }); }
            return cbx::lineOf(m, B.back().t, tick, Wi); };
        std::vector<cbx::Line> Ls{ run("GC", 0.1), run("HG", 0.0005), run("ES", 0.25), run("EU", 0.00005) };
        auto c = cbx::cobLine(Ls, T(0, 11, 48)); std::string all; for (auto& x : c) all += x.text() + " | ";
        std::printf("  %s\n", all.c_str());
        C(c.size() == 8, "8 Cobs today (ES 10:12, 9:30, 8:57, 8:42 - the RTH-extreme rule of 1.10.0 - GC 9:30, GC 8:33, 6E 8:30, HG 8:27; HG 9:30 is 1.7x on the plain mean of 1.11.0)");
        auto r = cbx::rsLine(Ls, T(0, 11, 48)); std::string rs; for (auto& x : r) rs += x.text() + " | "; std::printf("  %s\n", rs.c_str());
        C(r[r.size() - 4].pre == "GC", "GC the most bearish of the four");
    }
    {   // (1.9.0) THE RS = (price - the RS session's opening price) / ADR, ranked
        // ADR: 6 RTH days of ES (8:30-15:00), ranges 10 .. 60 -> the mean of the last 20 complete = 35; today's bars are not in it
        std::vector<long long> T; std::vector<double> O, H, L; const long long d0 = 20790LL * 86400;
        for (int d = 0; d < 7; ++d) for (int i = 1; i <= 130; ++i) { const long long t = d0 + d * 86400 + 8 * 3600 + 30 * 60 + i * 180; if ((t - (d0 + d * 86400)) / 60 > 15 * 60) break;
            T.push_back(t); O.push_back(7000 + d); H.push_back(7000 + d + (i == 50 ? 10.0 * (d + 1) : 1)); L.push_back(7000 + d - 0.0); }
        const long long now = d0 + 6 * 86400 + 10 * 3600;   // day 6 at 10:00 (its RTH started 8:30)
        const double adr = cbx::adrOf("ES", T, H, L, now);
        C(std::fabs(adr - 35.0) < 1e-9, ("ADR = mean RTH range of the complete days: " + std::to_string(adr)).c_str());
        std::vector<long long> T2; std::vector<double> O2; for (size_t i = 0; i < T.size(); ++i) if (T[i] <= now) { T2.push_back(T[i]); O2.push_back(O[i]); }
        double rs = 0; C(cbx::rsOf("ES", T2, O2, 7006 + 7.0, adr, now, rs) && std::fabs(rs - 0.2) < 1e-9, "RS = (7013 - the 8:33 open 7006) / 35 = +0.20 ADR");
        C(!cbx::rsOf("ES", T2, O2, 7010, 0, now, rs), "no ADR -> no RS");
        // the wire: 9 fields, the RS read back
        cbx::Line Ln; Ln.mkt = "ES"; Ln.now = now; Ln.sess = cbx::sessionStart("ES", now); Ln.rs = -0.4321; Ln.hasRs = true;
        cbx::Line Rd; C(cbx::decode("ES", cbx::encode(1000, Ln), 1000, Rd) && Rd.hasRs && std::fabs(Rd.rs + 0.4321) < 1e-9, "RS survives encode / decode (9th field)");
        // ranking by the RS: +0.6 ES #1, +0.1 NQ #2, -0.3 GC last; a stale old-style line still reads
        std::vector<cbx::Line> ls; for (auto mk : { std::make_pair("ES", 0.6), std::make_pair("NQ", 0.1), std::make_pair("GC", -0.3) }) {
            cbx::Line x; x.mkt = mk.first; x.now = now; x.sess = cbx::sessionStart(mk.first, now); x.rs = mk.second; x.hasRs = true; ls.push_back(x); }
        const std::vector<cbx::RsChip> r = cbx::rsLine(ls, now);
        C(r[0].pre == "ES" && r[0].post == "#1" && r[0].dir == 1 && r[1].pre == "NQ" && r[1].post == "#2", "RS ranks: ES #1, NQ #2");
        int gc = -1; for (size_t i = 0; i < r.size(); ++i) if (r[i].pre == "GC") gc = (int)i; C(gc >= 0 && r[(size_t)gc].post == "#3" && r[(size_t)gc].dir == -1, "GC #3, red");
    }
    std::printf("%d passed, %d failed\n", passes, fails);
    return fails ? 1 : 0;
}
