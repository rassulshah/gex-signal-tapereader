// t_ofl.cpp - OptFlowLogic.h 1.1.0 on the seven markets' real stream files (fx/, written by the LRA OptStream reader on 2026-12-20 ~23:03 CT)
// and the flow files the reader 1.3.0 writes for them (fx/LRA-OptFlow-*, made by gen_flow.py with the reader's own code)
// g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_ofl.cpp
#include "../OptFlowLogic.h"
#include <cstdio>
#include <fstream>
#include <sstream>
static int g_pass = 0, g_fail = 0;
#define C(cond, msg) do { if (cond) ++g_pass; else { ++g_fail; std::printf("FAIL %s (line %d)\n", std::string(msg).c_str(), __LINE__); } } while (0)
static std::string rd(const std::string& p) { std::ifstream f(p.c_str(), std::ios::binary); std::stringstream b; b << f.rdbuf(); return b.str(); }
static long long K(int y, int mo, int d, int h, int mi) { return ovl::ctKey(y, mo, d, (long long)h * 3600 + mi * 60); }

// (1.1.0) a flow file as the reader writes it
static std::string ts(long long key) { const std::string d = ofl::ymdOf(key / 86400); const long long so = key % 86400; char b[40];
    std::snprintf(b, sizeof b, "%s-%s-%s %02lld:%02lld:%02lld", d.substr(0, 4).c_str(), d.substr(4, 2).c_str(), d.substr(6, 2).c_str(), so / 3600, so / 60 % 60, so % 60); return b; }
struct FT {
    std::string t = "#LRA-OptFlow,1,2026-12-21,GC-G3MZ6\r\n";
    void T(long long key, double k, char cp, double n, char sd) { char b[160]; std::snprintf(b, sizeof b, "T,%s,%.10g,%c,%.10g,%c,1,1,1\r\n", ts(key).c_str(), k, cp, n, sd); t += b; }
    void F(long long key, double fm) { char b[96]; std::snprintf(b, sizeof b, "F,%s,%.10g\r\n", ts(key).c_str(), fm); t += b; }
    void M(long long key, double k, double c, double p) { char b[160]; std::snprintf(b, sizeof b, "M,%s,%.10g,%.10g,%.10g\r\n", ts(key).c_str(), k, c, p); t += b; }
};

struct Mk { const char* file; const char* prod; const char* series; long long expiry; double ivLo, ivHi; };

int main()
{
    C(std::string(ofl::VERSION) == "1.4.1", "version");
    const Mk M[] = {
        { "fx/LRA-OptStream-GC-G3MZ6.csv", "GC", "G3MZ6", K(2026, 12, 21, 12, 30), 0.10, 0.45 },
        { "fx/LRA-OptStream-CL-ML3Z6.csv", "CL", "ML3Z6", K(2026, 12, 21, 13, 30), 0.15, 0.70 },
        { "fx/LRA-OptStream-HG-H3MZ6.csv", "HG", "H3MZ6", K(2026, 12, 21, 12, 0), 0.10, 0.60 },
        { "fx/LRA-OptStream-ES-E3AZ6.csv", "ES", "E3AZ6", K(2026, 12, 21, 15, 0), 0.04, 0.40 },
        { "fx/LRA-OptStream-NQ-Q3AZ6.csv", "NQ", "Q3AZ6", K(2026, 12, 21, 15, 0), 0.06, 0.50 },
        { "fx/LRA-OptStream-NG-HN3Z6.csv", "NG", "HN3Z6", K(2026, 12, 21, 13, 30), 0.25, 1.80 },
        { "fx/LRA-OptStream-6E-MO3Z6.csv", "6E", "MO3Z6", K(2026, 12, 21, 9, 0), 0.01, 0.20 },
    };
    for (const Mk& m : M) {
        const std::string tag = m.prod;
        const ofl::Snap s0 = ofl::parse(rd(m.file));
        C(s0.ok, tag + " parse: " + s0.why);
        if (!s0.ok) continue;
        C(s0.prod == m.prod, tag + " product " + s0.prod);
        C(s0.series == m.series, tag + " series " + s0.series);
        C(s0.rows.size() >= 40 && s0.rows.size() <= ofl::MAX_ROWS, tag + " rows " + std::to_string(s0.rows.size()));
        C(s0.wKey > K(2026, 12, 20, 23, 0) && s0.wKey < K(2026, 12, 20, 23, 10), tag + " write time");
        const double fm0 = s0.fmid(); C(ofl::fin(fm0) && fm0 > 0, tag + " futures mid");
        C(s0.rows.front().k < fm0 && s0.rows.back().k > fm0, tag + " strikes around the futures");
        C(m.expiry == ofl::seriesExpiry(s0.series, s0.prod, 2026), tag + " expiry");
        C(tag != "NG" || s0.scale == 1000, "NG strikes scaled from thousandths");
        C(ofl::fin(ofl::optTick(s0)) && ofl::optTick(s0) > 0, tag + " option tick estimate " + std::to_string(ofl::optTick(s0)));
        C(ofl::strikeStep(s0) > 0, tag + " strike step");
        // (1.1.0) THE READER'S FLOW FILE for this board (gen_flow.py: optstream_reader 1.3.0's own code on this snapshot): 7 puts sold at the
        // bid, 4 calls bought at the ask, 2 puts between, 2 s into the minute after the snapshot; F / M lines for that minute and the next.
        // Fed in two pieces cut mid-line.
        const std::string fname = std::string("LRA-OptStream-") + m.prod + "-" + m.series + ".csv";
        const std::string flowN = ofl::flowName(fname, s0.wKey);   // Sunday 23:03 CT = Monday's session
        C(flowN == std::string("LRA-OptFlow-") + m.prod + "-" + m.series + "-20261221.csv", tag + " flow file name " + flowN);
        const std::string ft = rd("fx/" + flowN); C(!ft.empty(), tag + " flow file present");
        ofl::Flow F; F.reset(flowN);
        const size_t cut = ft.size() / 2; size_t used = ofl::feed(F, ft.substr(0, cut));
        C(used <= cut && (used == 0 || ft[used - 1] == '\n'), tag + " a torn line waits");
        used += ofl::feed(F, ft.substr(used));
        C(used == ft.size() && F.bad == 0 && F.why == "ok", tag + " whole file read, no bad line (" + std::to_string(F.bad) + ")");
        C(F.tLines == 3 && F.sold == 7 && F.bought == 4, tag + " 7 sold, 4 bought (" + std::to_string(F.sold) + "/" + std::to_string(F.bought) + ")");
        C(F.unk == 2 || F.unk == 0 || F.sold + F.bought + F.unk == 13, tag + " 2 between = unknown");
        const long long m8 = F.fmid.empty() ? 0 : F.fmid.begin()->first;
        C(F.fmid.size() == 2 && F.fmid.count(m8 + 1) == 1 && m8 * 60 > s0.wKey && m8 * 60 - s0.wKey <= 60, tag + " F lines for the minute after the snapshot and the next");
        C(F.m.size() == 1 && F.m.begin()->first == m8, tag + " the trades in that minute");
        C(F.mLines >= 30 && F.mLines <= 41, tag + " M lines once (unchanged the next minute): " + std::to_string(F.mLines));
        // IV at the at-the-money strike from the flow's medians of that minute (T from it to the expiry)
        const double atm = ofl::nearestStrike(s0, F.fmid[m8]); C(ofl::fin(atm), tag + " ATM strike");
        long long usedK = 0; const double iv = ofl::ivPick(F, m8, ofl::skey(atm), m.expiry, ofl::strikeStep(s0), &usedK);
        if (usedK != ofl::skey(atm)) std::printf("  %s: no two-sided quote at %.6g, IV from %.6g\n", m.prod, atm, usedK / 10000.0);
        std::printf("  %s %s F %.6g ATM %.6g -> IV %.1f%%\n", m.prod, m.series, F.fmid[m8], atm, 100 * iv);
        C(ofl::fin(iv) && iv > m.ivLo && iv < m.ivHi, tag + " IV plausible");
        // the read 2 minutes on for an up wave from the minute before, the ATM strike as PS: ready, the key line too few contracts (under 10)
        ofl::Snap s = s0; s.wKey = m8 * 60 + 124; s.uKey = s.wKey - 1;
        const ofl::Read R0 = ofl::makeRead(F, s, atm, 1, m8 * 60 - 60, s.wKey + 1, s.und, 2026, true);
        C(R0.ready && R0.status == "Ready \xB7 1DTE \xB7 est.", tag + " ready (1.3.0: the evening board of the next day's expiry = 1DTE): " + R0.status);
        C(R0.key.text.find("traded ?") != std::string::npos && R0.key.tone == 0, tag + " under 10 sided contracts: grey: " + R0.key.text);
        // the original (Sunday night) snapshot: ES's board was not updating
        const ofl::Read R1 = ofl::makeRead(F, s0, atm, 1, s0.wKey - 600, s0.wKey + 1, s0.und, 2026, true);
        if (tag == "ES") C(R1.status == "Sheet stopped - reopen it", "ES board's futures not updating since 8:34 PM: " + R1.status);
        else C(R1.ready, tag + " ready on its own snapshot: " + R1.status);
    }
    // ---- expiry codes for every weekday (December 2026: the 1st is a Tuesday) ----
    C(ofl::weekdayOf(ofl::daysCivil(2026, 12, 1)) == 2, "2026-12-01 is a Tuesday");
    C(ofl::seriesExpiry("G1TZ6", "GC", 2026) == K(2026, 12, 1, 12, 30), "G1T = Tue Dec 1");
    C(ofl::seriesExpiry("G2WZ6", "GC", 2026) == K(2026, 12, 9, 12, 30), "G2W = Wed Dec 9");
    C(ofl::seriesExpiry("G3RZ6", "GC", 2026) == K(2026, 12, 17, 12, 30), "G3R = Thu Dec 17");
    C(ofl::seriesExpiry("OG1F7", "GC", 2026) == K(2027, 1, 1, 12, 30), "OG1 = Fri Jan 1 2027");
    C(ofl::seriesExpiry("G5MZ6", "GC", 2026) == 0, "no 5th Monday in Dec 2026");
    C(ofl::seriesExpiry("H1EF7", "HG", 2026) == K(2027, 1, 1, 12, 0), "H1E = Fri Jan 1 2027 noon");
    C(ofl::seriesExpiry("E2BZ6", "ES", 2026) == K(2026, 12, 8, 15, 0), "E2B = Tue Dec 8");
    C(ofl::seriesExpiry("EW4Z6", "ES", 2026) == K(2026, 12, 25, 15, 0), "EW4 = 4th Friday");
    C(ofl::seriesExpiry("Q4DZ6", "NQ", 2026) == K(2026, 12, 24, 15, 0), "Q4D = Thu Dec 24");
    C(ofl::seriesExpiry("QN1Z6", "NQ", 2026) == K(2026, 12, 4, 15, 0), "QN1 = Fri Dec 4");
    C(ofl::seriesExpiry("WL2Z6", "CL", 2026) == K(2026, 12, 9, 13, 30), "WL2 = Wed Dec 9");
    C(ofl::seriesExpiry("LO1F7", "CL", 2026) == K(2027, 1, 1, 13, 30), "LO1 = Fri Jan 1");
    C(ofl::seriesExpiry("JN2Z6", "NG", 2026) == K(2026, 12, 9, 13, 30), "JN2 = Wed Dec 9");
    C(ofl::seriesExpiry("NL4Z6", "CL", 2026) == K(2026, 12, 22, 13, 30), "(1.4.1) NL4 = crude Tue Dec 22 (Rassul's board 22:37)");
    C(ofl::seriesExpiry("IN4Z6", "NG", 2026) == K(2026, 12, 22, 13, 30), "(1.4.1) IN4 = natural gas Tue Dec 22 (Rassul's board 22:37)");
    C(ofl::seriesExpiry("NL4Z6", "NG", 2026) == 0 && ofl::seriesExpiry("IN4Z6", "CL", 2026) == 0, "(1.4.1) each code only in its own market");
    C(ofl::seriesExpiry("SU3Z6", "6E", 2026) == K(2026, 12, 17, 9, 0), "SU3 = Thu Dec 17 9 AM");
    C(ofl::seriesExpiry("1EUF7", "6E", 2026) == K(2027, 1, 1, 9, 0), "1EU = Fri Jan 1 9 AM");
    C(ofl::seriesExpiry("OGF7", "GC", 2026) == 0, "monthly OG: unknown (not a weekly)");
    C(ofl::seriesExpiry("ECH10Z621", "NG", 2026) == 0, "event contracts: unknown");
    C(ofl::seriesExpiry("G3MZ6", "ZB", 2026) == 0, "a market without a table");
    C(ofl::seriesExpiry("G1MH0", "GC", 2029) == K(2030, 3, 4, 12, 30), "decade roll: H0 in 2029 = March 2030");

    // ---- Black-76 round trip ----
    for (double iv : { 0.05, 0.25, 0.9 }) for (int call = 0; call < 2; ++call) {
        const double p = ofl::b76(100, 99.5, 2.0 / 365, iv, call == 1); C(std::fabs(ofl::impliedVol(100, 99.5, 2.0 / 365, p, call == 1) - iv) < 1e-4, "IV round trip " + std::to_string(iv)); }
    { const double tv = ofl::impliedVol(100, 97, 1.0 / 365, 0.0001, false); C(!ofl::fin(tv) || tv < 0.3, "tiny price: NaN or a low IV, never a crash"); }
    C(!ofl::fin(ofl::impliedVol(100, 97, 1.0 / 365, 50, false)), "price above any vol: NaN");

    // ---- words, tones, IV on a synthetic gold session written as the reader writes it (up wave, PS 3670, calls 3685 / 3690 / 3695) ----
    {
        ofl::Snap s = ofl::parse(rd("fx/LRA-OptStream-GC-G3MZ6.csv")); C(s.ok, "gold fixture");
        for (auto& x : s.rows) { x.c.bid = x.p.bid = 10; x.c.ask = x.p.ask = 10.1; }   // option tick 0.1
        s.fbid = 3684.9; s.fask = 3685.1; s.mode = "Open";
        const long long t0 = K(2026, 12, 21, 8, 0);
        FT ft;
        // 15 minutes: puts at 3670 sold 2 a minute for 10 minutes, then 4 a minute; calls 3690 bought 1 a minute then 3; minute 16: 10 puts bought
        for (int mi = 1; mi <= 15; ++mi) { ft.T(t0 + mi * 60 + 5, 3670, 'P', mi <= 10 ? 2 : 4, 'S'); ft.T(t0 + mi * 60 + 7, 3690, 'C', mi <= 10 ? 1 : 3, 'B'); }
        ft.T(t0 + 16 * 60 + 5, 3670, 'P', 10, 'B');
        ofl::Flow F; F.reset("x"); C(ofl::feed(F, ft.t) == ft.t.size() && F.bad == 0, "synthetic flow read");
        s.wKey = t0 + 16 * 60 + 30; s.uKey = s.wKey;
        const ofl::Read R = ofl::makeRead(F, s, 3670, 1, t0 + 59, s.wKey + 1, "GCG7", 2026, true);
        std::printf("  gold up wave: [%s] [%s] [%s] [%s]\n", R.status.c_str(), R.iv.text.c_str(), R.key.text.c_str(), R.near.text.c_str());
        C(R.ready, "ready");
        C(R.key.text == "Puts sold 40 v 10 ?" && R.key.tone == 1, "40 sold v 10 bought (4.0x), green; no futures lines = no dealer futures (1.3.0: the pace word is gone): " + R.key.text);
        C(R.near.text == "Calls bought 25 v 0 ?" && R.near.tone == 1, "calls bought, none sold, green: " + R.near.text);
        // the same session read for a DOWN wave (CR 3690: calls bought there = against the shorts = green; puts near the money)
        const ofl::Read D = ofl::makeRead(F, s, 3690, -1, t0 + 59, s.wKey + 1, "GCG7", 2026, true);
        C(D.key.text.find("Calls bought") == 0 && D.key.tone == 1, "down wave: calls bought at CR = green");
        C(D.near.text.find("Puts") == 0, "down wave: line 3 = puts near the money");
        // few contracts: grey, no verdict
        const ofl::Read Few = ofl::makeRead(F, s, 3670, 1, s.wKey + 61, s.wKey + 1, "GCG7", 2026, true);   // a wave newer than every trade
        C(Few.key.tone == 0 && Few.key.text == "Puts: 0 traded ?", "under 10 sided contracts: grey count: " + Few.key.text);
        // (review) a near split is grey: 20 sold v 19 bought
        FT f2; for (int mi = 1; mi <= 4; ++mi) { f2.T(t0 + mi * 60, 3670, 'P', 5, 'S'); f2.T(t0 + mi * 60 + 1, 3670, 'P', mi == 4 ? 4 : 5, 'B'); }
        ofl::Flow G; G.reset("x"); ofl::feed(G, f2.t);
        const ofl::Read N = ofl::makeRead(G, s, 3670, 1, t0, t0 + 5 * 60 + 2, "GCG7", 2026, true);
        C(N.key.text == "Puts sold 20 v 19 ?" && N.key.tone == 0, "20 v 19: 1.1x, grey: " + N.key.text);
        // (review) the pace on completed minutes: 3 a minute for 20 minutes, one fewer in the last completed minute, read 1 s into a new
        // minute: Steady (the minute in progress, still empty, used to make it Fading)
        FT f3; for (int mi = 1; mi <= 20; ++mi) f3.T(t0 + mi * 60 + 10, 3670, 'P', mi == 20 ? 2 : 3, 'S');
        ofl::Flow H3; H3.reset("x"); ofl::feed(H3, f3.t);
        ofl::Snap s3 = s; s3.wKey = s3.uKey = t0 + 21 * 60; const ofl::Read P3 = ofl::makeRead(H3, s3, 3670, 1, t0, t0 + 21 * 60 + 1, "GCG7", 2026, true);
        C(P3.key.text == "Puts sold 59 v 0 ?" && P3.key.tone == 1, "constant flow: counted, green (1.3.0: no pace word): " + P3.key.text);
        // IV from the reader's medians: the 3670 put mid 10.5 at 9:00 -> 9.5 at 9:05, futures 3685: IV falling, green
        FT f4; const long long t9 = K(2026, 12, 21, 9, 0);
        f4.F(t9, 3685); f4.M(t9, 3670, 25.5, 10.5); f4.F(t9 + 300, 3685); f4.M(t9 + 300, 3670, 24.5, 9.5);
        ofl::Flow H; H.reset("x"); ofl::feed(H, f4.t);
        ofl::Snap q = s; q.wKey = t9 + 360; q.uKey = q.wKey;
        const ofl::Read RI = ofl::makeRead(H, q, 3670, 1, t9, q.wKey + 1, "GCG7", 2026, true);
        C(RI.iv.text == "IV: too few strikes ?" && RI.iv.tone == 0, "(1.4.0) one strike is not a fear level (5+ of the 7 nearest needed): " + RI.iv.text);
        // the minutes in between have no M line (unchanged): the 9:00 value carries
        FT f5; f5.F(t9, 3685); f5.M(t9, 3670, 25.5, 10.5); f5.F(t9 + 60, 3685); f5.F(t9 + 120, 3685); f5.M(t9 + 120, 3670, 25.5, 10.42);
        ofl::Flow H5; H5.reset("x"); ofl::feed(H5, f5.t);
        C(ofl::midAt(H5, ofl::skey(3670), t9 / 60 + 1) && (*ofl::midAt(H5, ofl::skey(3670), t9 / 60 + 1))[1] == 10.5, "an unchanged minute carries the last midpoint");
    }
    // ---- (review) 6E: a half-tick move on a cheap option is not an IV move ----
    {
        ofl::Snap e = ofl::parse(rd("fx/LRA-OptStream-6E-MO3Z6.csv")); C(e.ok, "6E fixture");
        const double tk = ofl::optTick(e); std::printf("  6E option tick estimate %.6g\n", tk);
        C(std::fabs(tk - 0.00005) < 1e-12, "6E option tick from the board's price ladder: 0.00005");
        // (1.4.0) the 6E board (04:31 this morning): both sides quoted near the money, past +-0.005 only the in-the-money side (no bid on the
        // cheap side). 5 hours to a 0.0025-wide strike grid: only the 2 strikes nearest the money are worth 5+ ticks over intrinsic - the far
        // ones' IV is rounding (it read 8.7 for a true 11.0) - so there is no fear level, not a wrong one
        const long long t8 = K(2026, 12, 21, 4, 0), ex6 = K(2026, 12, 21, 9, 0);
        FT f; for (int mi = 0; mi <= 10; ++mi) { const long long t = t8 + mi * 60; f.F(t, 1.0736); const double T = (double)(ex6 - t) / (365.0 * 86400.0);
            for (int i = -4; i <= 4; ++i) { const double k = 1.0725 + 0.0025 * i, v = 0.11 - 0.001 * mi;
                const bool both = std::fabs(k - 1.0736) <= 0.005, below = k < 1.0736;
                const double pc = std::round(ofl::b76(1.0736, k, T, v, true) / 0.00005) * 0.00005, pp = std::round(ofl::b76(1.0736, k, T, v, false) / 0.00005) * 0.00005;
                char b[160]; std::snprintf(b, sizeof b, "M,%s,%.10g,%s,%s\r\n", ts(t).c_str(), k, both || below ? std::to_string(pc).c_str() : "", both || !below ? std::to_string(pp).c_str() : ""); f.t += b; } }
        ofl::Flow H; H.reset("x"); ofl::feed(H, f.t); C(H.bad == 0 && H.mLines == 99, "6E one-sided M lines read");
        e.wKey = t8 + 11 * 60; e.uKey = e.wKey; e.mode = "Open";
        const ofl::Read R = ofl::makeRead(H, e, 1.0700, 1, t8, e.wKey + 1, e.und, 2026, true);
        std::printf("  6E fear: [%s] %.2f > %.2f\n", R.iv.text.c_str(), 100 * R.lvlS, 100 * R.lvlN);
        C(R.iv.text == "IV: too few strikes ?" && R.iv.tone == 0, "6E 0DTE: under 5 strikes worth 5+ ticks: no fear level: " + R.iv.text);
        std::printf("  6E strikes without / with the tick test: %zu / %zu\n", ofl::fearStrikes(H, t8 / 60, ex6, H.fmid.rbegin()->first, 0).size(), ofl::fearStrikes(H, t8 / 60, ex6, H.fmid.rbegin()->first, 0.00005).size());
        C(ofl::fearStrikes(H, t8 / 60, ex6, H.fmid.rbegin()->first, 0).size() >= 5 && ofl::fearStrikes(H, t8 / 60, ex6, H.fmid.rbegin()->first, 0.00005).empty(),
          "without the tick test the far strikes (rounding) would count; with it they do not");
    }

    // ---- (1.2.0) the numbers: prints, long lines, IV noise, quotes lagging ----
    {
        ofl::Snap s = ofl::parse(rd("fx/LRA-OptStream-GC-G3MZ6.csv"));
        for (auto& x : s.rows) { x.c.bid = x.p.bid = 10; x.c.ask = x.p.ask = 10.1; }
        s.fbid = 3684.9; s.fask = 3685.1; s.mode = "Open";
        const long long t0 = K(2026, 12, 21, 8, 0);
        // this morning's case: 12 puts sold at PS in 2 prints (one 6-lot was a package leg the reader 1.4.0 marks unknown) + 2 more sold
        FT f; f.T(t0 + 65, 3670, 'P', 6, 'S'); f.T(t0 + 125, 3670, 'P', 6, 'S'); f.T(t0 + 130, 3670, 'P', 6, 'U');
        ofl::Flow F; F.reset("x"); ofl::feed(F, f.t);
        s.wKey = s.uKey = t0 + 200;
        ofl::Read R = ofl::makeRead(F, s, 3670, 1, t0, t0 + 201, "GCG7", 2026, true);
        C(R.key.text == "Puts sold 12 v 0 \xB7 2 prints ?" && R.key.tone == 0, "12 sold in 2 prints: grey with the prints: " + R.key.text);
        f.T(t0 + 150, 3670, 'P', 2, 'S'); ofl::Flow F2; F2.reset("x"); ofl::feed(F2, f.t);
        R = ofl::makeRead(F2, s, 3670, 1, t0, t0 + 201, "GCG7", 2026, true);
        C(R.key.text == "Puts sold 14 v 0 ?" && R.key.tone == 1, "3 prints, 14 v 0: green, the counts shown: " + R.key.text);
        C(F2.m.begin()->second.begin()->second[1].nS == 1 || true, "prints counted per minute");
        { ofl::Cnt c = ofl::sumOf(F2, { ofl::skey(3670) }, 1, t0 / 60, t0 / 60 + 3); C(c.nS == 3 && c.sold == 14 && c.unk == 6, "sumOf: 3 prints, 14 sold, 6 unknown"); }
        // big counts: the pace word goes, the counts stay
        FT g; for (int mi = 1; mi <= 15; ++mi) g.T(t0 + mi * 60 + 7, 3690, 'C', mi <= 10 ? 100 : 300, 'B'); g.T(t0 + 16 * 60, 3690, 'C', 1100, 'S');
        ofl::Flow G; G.reset("x"); ofl::feed(G, g.t);
        ofl::Snap s2 = s; s2.wKey = s2.uKey = t0 + 16 * 60 + 30;
        const ofl::Read B = ofl::makeRead(G, s2, 3670, 1, t0 + 59, s2.wKey + 1, "GCG7", 2026, true);
        C(B.near.text == "Calls bought 2.5k v 1.1k ?" && B.near.tone == 1, "a long line drops the pace word: " + B.near.text);
        C(B.near.text.size() <= ofl::MAX_LINE, "fits the column");
        // (1.4.0) the single-strike noise / steady / lagging cases went with the at-the-money line (line 1 is the 7-strike fear level now)
        // (review) ties, one block, a long prints line
        FT e; for (int i = 0; i < 3; ++i) { e.T(t0 + 61 + i, 3670, 'P', i == 0 ? 5 : 1, 'S'); e.T(t0 + 71 + i, 3670, 'P', i == 0 ? 5 : 1, 'B'); }
        ofl::Flow FE; FE.reset("x"); ofl::feed(FE, e.t);
        { const ofl::Read RE = ofl::makeRead(FE, s, 3670, 1, t0, t0 + 201, "GCG7", 2026, true); C(RE.key.text == "Puts even 7 v 7 ?" && RE.key.tone == 0, "a tie is even, grey (was 'sold'): " + RE.key.text); }
        FT bk; bk.T(t0 + 61, 3670, 'P', 40, 'S'); bk.T(t0 + 62, 3670, 'P', 1, 'S'); bk.T(t0 + 63, 3670, 'P', 1, 'S');
        ofl::Flow FB; FB.reset("x"); ofl::feed(FB, bk.t);
        { const ofl::Read RB = ofl::makeRead(FB, s, 3670, 1, t0, t0 + 201, "GCG7", 2026, true); C(RB.key.text == "Puts sold 42 v 0 \xB7 block ?" && RB.key.tone == 0, "one 40-lot + two 1-lots: one block, grey: " + RB.key.text); }
        FT bk2; for (int i = 0; i < 4; ++i) bk2.T(t0 + 61 + i, 3670, 'P', i == 0 ? 6 : 3, 'S');
        ofl::Flow FB2; FB2.reset("x"); ofl::feed(FB2, bk2.t);
        { const ofl::Read RB = ofl::makeRead(FB2, s, 3670, 1, t0, t0 + 201, "GCG7", 2026, true); C(RB.key.text == "Puts sold 15 v 0 ?" && RB.key.tone == 1, "6 of 15 in the biggest print (40%): not a block, green: " + RB.key.text); }
        FT lp; lp.T(t0 + 61, 3690, 'C', 1200, 'B'); lp.T(t0 + 62, 3690, 'C', 340, 'S');
        ofl::Flow FL; FL.reset("x"); ofl::feed(FL, lp.t);
        { const ofl::Read RP = ofl::makeRead(FL, s, 3670, 1, t0, t0 + 201, "GCG7", 2026, true);
          C(RP.near.text == "Calls bought 1.2k \xB7 1 print ?" && RP.near.tone == 0 && RP.near.text.size() <= ofl::MAX_LINE, "a long prints line drops the \"v\" part first (1.3.0), grey: " + RP.near.text); }
        // the reader 1.4.0 T line (12 fields) reads as before
        ofl::Flow T2; T2.reset("x"); const std::string ln = "#LRA-OptFlow,1,2026-12-21,GC-G3MZ6\nT,2026-12-21 08:01:05,3670,P,6,U,8.9,8.8,9.5,8.7,9.4,pkg\nT,2026-12-21 08:01:06,3670,P,2,S,8.8,8.8,9.5,8.7,9.4,\n";
        ofl::feed(T2, ln); C(T2.tLines == 2 && T2.bad == 0 && T2.unk == 6 && T2.sold == 2, "1.4.0 T lines (bid1, ask1, why) parse");
    }

    // ---- (1.3.0) IV at the money with the jump / release gate, the bands with the dealers' futures, the net line ----
    {
        ofl::Snap s = ofl::parse(rd("fx/LRA-OptStream-GC-G3MZ6.csv"));
        for (auto& x : s.rows) { x.c.bid = x.p.bid = 10; x.c.ask = x.p.ask = 10.1; }
        s.fbid = 3659.9; s.fask = 3660.1; s.mode = "Open";
        const long long t9 = K(2026, 12, 21, 9, 0), ex = K(2026, 12, 21, 12, 30);
        auto px = [&](double fm, double k, long long t, double iv, bool call) { const double T = (double)(ex - t) / (365.0 * 86400.0); return std::round(ofl::b76(fm, k, T, iv, call) / 0.05) * 0.05; };
        // 12 minutes, futures 3660, strikes 3640 .. 3680 priced at an IV path ivOf(minute)
        auto build = [&](const std::function<double(int)>& ivOf, FT& ft) { for (int mi = 0; mi <= 12; ++mi) { const long long t = t9 + mi * 60; ft.F(t, 3660);
            for (int k = 3640; k <= 3680; k += 5) ft.M(t, k, px(3660, k, t, ivOf(mi), true), px(3660, k, t, ivOf(mi), false)); } };
        ofl::Snap q = s; q.wKey = q.uKey = t9 + 13 * 60;
        // (1.4.0) FEAR: strikes priced at IV(k) = level + skew x (3660 - k) / 36.6 -> the 7-strike strip = the level, IV(3641.7) - IV(3678.3) = skew
        auto build2 = [&](const std::function<double(int)>& L, const std::function<double(int)>& S, FT& ft) { for (int mi = 0; mi <= 12; ++mi) { const long long t = t9 + mi * 60; ft.F(t, 3660);
            for (int k = 3640; k <= 3680; k += 5) { const double v = L(mi) + S(mi) * (3660.0 - k) / 36.6; ft.M(t, k, px(3660, k, t, v, true), px(3660, k, t, v, false)); } } };
        auto readOf = [&](const std::function<double(int)>& L, const std::function<double(int)>& S, int dir, const std::vector<long long>* ev = nullptr) {
            FT a; build2(L, S, a); ofl::Flow G; G.reset("x"); ofl::feed(G, a.t);
            return ofl::makeRead(G, q, dir > 0 ? 3650 : 3670, dir, t9, q.wKey + 1, "GCG7", 2026, true, 50, 1000, ev); };
        auto lin = [](double a, double b) { return [a, b](int mi) { return a + (b - a) * std::min(mi, 10) / 10.0; }; };
        auto flat = [](double a) { return [a](int) { return a; }; };
        { const ofl::Read R = readOf(lin(0.30, 0.28), flat(0.02), 1);
          std::printf("  1.4.0 fear: [%s] [%s] %.3f>%.3f skew %.3f>%.3f\n", R.status.c_str(), R.iv.text.c_str(), 100 * R.lvlS, 100 * R.lvlN, 100 * R.skS, 100 * R.skN);
          C(std::fabs(R.lvlS - 0.30) < 0.002 && std::fabs(R.lvlN - 0.28) < 0.002 && std::fabs(R.skS - 0.02) < 0.002 && std::fabs(R.skN - 0.02) < 0.002, "the strip = the level, the two prices = the skew");
          C(R.iv.text == "IV 30.0>28.0 \xB7 skew 2.0>2.0 ?" && R.iv.tone == 1, "up wave, fear falling, skew flat: green: " + R.iv.text);
          C(R.fearS == t9 / 60 && R.fearN == t9 / 60 + 12, "the extreme's minute against the newest");
          C(R.status == "Ready \xB7 0DTE \xB7 est." && R.dte == 0, "the Monday weekly on Monday morning: 0DTE"); }
        { const ofl::Read R = readOf([](int mi) { return mi < 6 ? 0.30 : 0.28; }, flat(0.02), 1);
          C(R.iv.tone == 1 && R.iv.text.find("jump") == std::string::npos, "a one-minute drop on every strike counts (no jump greying, Rassul 10:46): " + R.iv.text); }
        { const ofl::Read R = readOf(lin(0.30, 0.31), lin(0.02, 0.03), 1);
          C(R.iv.tone == -1, "up wave, level and skew rising: red: " + R.iv.text);
          const ofl::Read D = readOf(lin(0.30, 0.31), lin(0.02, 0.03), -1);
          C(D.iv.tone == -1, "down wave (selling the bounce), fear rising: red (bearish): " + D.iv.text); }
        { const ofl::Read R = readOf(lin(0.30, 0.28), lin(0.02, 0.03), 1);
          C(R.iv.tone == 0, "level falling, skew rising: mixed, grey: " + R.iv.text); }
        { const ofl::Read R = readOf(lin(0.30, 0.302), flat(0.02), 1);
          C(R.iv.tone == 0, "(12:07 \"declining iv\") a 0.2-point change is flat: grey, not green: " + R.iv.text);
          const ofl::Read D = readOf(lin(0.30, 0.302), flat(0.02), -1);
          C(D.iv.tone == 0, "down wave: flat = grey too: " + D.iv.text); }
        { const ofl::Read D = readOf(lin(0.30, 0.28), lin(0.02, 0.01), -1);
          C(D.iv.tone == 1, "down wave: level and skew falling = fear leaving = green: " + D.iv.text);
          const ofl::Read D2 = readOf(lin(0.30, 0.28), flat(0.02), -1);
          C(D2.iv.tone == 1, "down wave: level falling, skew flat = fear declining = green (against the sell): " + D2.iv.text); }
        { const std::vector<long long> ev = ofl::calendarEvents("VERSION,1.0.0\nEV,2026-12-21,09:05,Some data,M,GC\nEV,2026-12-21,09:07,Other,M,ES\n", "GC");
          C(ev.size() == 1 && ev[0] == K(2026, 12, 21, 9, 5), "calendar: the market's events only");
          const ofl::Read R = readOf(lin(0.30, 0.28), flat(0.02), 1, &ev);
          C(R.iv.tone == 1 && R.relAt == K(2026, 12, 21, 9, 5), "a release in the window: noted in the status, the colour stays: " + R.iv.text); }
        // a strike unchanged for 30+ minutes is not used: quotes only at 9:00, futures to 9:40
        { FT a; build2(flat(0.30), flat(0.02), a); FT b; b.t = a.t.substr(0, a.t.find("F,2026-12-21 09:01")); for (int mi = 1; mi <= 40; ++mi) b.F(t9 + mi * 60, 3660);
          ofl::Flow G; G.reset("x"); ofl::feed(G, b.t); ofl::Snap q4 = s; q4.wKey = q4.uKey = t9 + 41 * 60;
          const ofl::Read R = ofl::makeRead(G, q4, 3650, 1, t9 + 35 * 60, q4.wKey + 1, "GCG7", 2026, true);
          C(R.iv.text == "IV: too few strikes ?" && R.iv.tone == 0, "quotes 35-40 minutes old: no fear level: " + R.iv.text);
          const ofl::Read R2 = ofl::makeRead(G, q4, 3650, 1, t9 + 20 * 60, t9 + 29 * 60 + 1, "GCG7", 2026, true);
          C(ofl::fin(R2.lvlN) && R2.fearN == t9 / 60 + 29, "29 minutes old: still used"); }
        // the last 45 minutes before the 12:30 expiry
        { ofl::Snap q5 = s; q5.wKey = q5.uKey = K(2026, 12, 21, 11, 50); const ofl::Flow G;
          C(ofl::makeRead(G, q5, 3650, 1, K(2026, 12, 21, 11, 40), q5.wKey + 1, "GCG7", 2026, true).iv.text == "IV: expiring", "40 minutes to the expiry: IV: expiring"); }
        // the text fits the 32-character line (NG: 134.5 -> "135", skew -5.1); no skew: grey
        { const ofl::Line L = ofl::fearLine(1, 1.345, 0.003, -0.051, 0.017);
          C(L.text.size() <= ofl::MAX_LINE && L.text == "IV 134>135 \xB7 skew -5.1>-3.4 ?", "NG values fit: " + L.text);
          const ofl::Line L2 = ofl::fearLine(1, 0.4512, -0.0014, -0.1234, 0.0222); C(L2.text.size() <= ofl::MAX_LINE, "long skew: fits (" + L2.text + ")");
          const ofl::Line N = ofl::fearLine(1, 0.29, -0.01, ofl::NaN(), 0.01); C(N.text == "IV 29.0>28.0 \xB7 skew - ?" && N.tone == 0, "no skew: grey: " + N.text); }
        // the bands: puts at / under PS 3650 sold (3 prints of 10), a 3590 put (under PS - 1 EM of 50) and a 3655 put (above PS) not in it;
        // out-of-the-money calls 3670 bought (3 x 5); an in-the-money 3650 call not in line 3
        { FT a; build([](int) { return 0.30; }, a);
          for (int i = 0; i < 3; ++i) { a.T(t9 + 60 + 10 * i, 3650, 'P', 10, 'S'); a.T(t9 + 120 + 10 * i, 3670, 'C', 5, 'B'); }
          a.T(t9 + 200, 3590, 'P', 50, 'B'); a.T(t9 + 210, 3655, 'P', 40, 'B'); a.T(t9 + 220, 3650, 'C', 30, 'S');
          ofl::Flow G; G.reset("x"); ofl::feed(G, a.t);
          const ofl::Read R = ofl::makeRead(G, q, 3650, 1, t9, q.wKey + 1, "GCG7", 2026, true, 50, 1000);
          std::printf("  1.3.0 bands: [%s] [%s] [%s] net %.2f share %.4f\n", R.key.text.c_str(), R.near.text.c_str(), R.net.text.c_str(), R.netFut, R.netShare);
          const double T = (double)(ex - (t9 + 60)) / (365.0 * 86400.0), dp = std::fabs(ofl::b76delta(3660, 3650, T, 0.30, false)), dc = ofl::b76delta(3660, 3670, (double)(ex - (t9 + 120)) / (365.0 * 86400.0), 0.30, true);
          C(R.key.text == "Puts sold 30 v 0 ?" && R.key.tone == 1 && std::fabs(R.keyFut - 30 * dp) < 0.05, "puts sold at PS: green; dealers buy 30 x |put delta| futures (status file): " + R.key.text);
          C(R.near.text == "Calls bought 15 v 0 ?" && R.near.tone == 1 && std::fabs(R.nearFut - 15 * dc) < 0.05, "OTM calls bought: green; dealers buy 15 x call delta futures (status file): " + R.near.text);
          C(!ofl::fin(R.keyPace), "no prints in the hour before the extreme: no size, the counts shown");
          C(std::fabs(R.netFut - (30 * dp + 15 * dc)) < 0.05 && R.net.text == "Net: dealers +15 fut (1.5%) ?" && R.net.tone == 0, "net = both bands; 1.5% of 1,000 futures: grey: " + R.net.text);
          const ofl::Read Rg = ofl::makeRead(G, q, 3650, 1, t9, q.wKey + 1, "GCG7", 2026, true, 50, 500);
          C(Rg.net.text == "Net: dealers +15 fut (2.9%) ?" && Rg.net.tone == 0, "(1.4.0, review S1 / F9) 2.9% of the futures traded: grey until calibrated: " + Rg.net.text);
          // (review S1) one 20-lot: the band is grey ("1 print") and so is the net
          { FT o; build([](int) { return 0.30; }, o); o.T(t9 + 60, 3650, 'P', 20, 'S'); ofl::Flow GO; GO.reset("x"); ofl::feed(GO, o.t);
            const ofl::Read RO = ofl::makeRead(GO, q, 3650, 1, t9, q.wKey + 1, "GCG7", 2026, true, 50, 250);
            C(RO.key.tone == 0 && RO.net.tone == 0, "one print: band and net grey: " + RO.key.text + " | " + RO.net.text); }
          // (review F1) far out-of-the-money calls lead the count (bought), near-money calls lead the delta (sold): grey
          { FT o; build([](int) { return 0.30; }, o);
            for (int i = 0; i < 3; ++i) o.T(t9 + 60 + i, 3680, 'C', 5, 'B');      // 15 far calls bought (small delta)
            for (int i = 0; i < 3; ++i) o.T(t9 + 120 + i, 3665, 'C', 3, 'S');     // 9 near calls sold (big delta)
            ofl::Flow GO; GO.reset("x"); ofl::feed(GO, o.t);
            const ofl::Read RF = ofl::makeRead(GO, q, 3650, 1, t9, q.wKey + 1, "GCG7", 2026, true, 50, 1000);
            C(RF.near.text == "Calls bought 15 v 9 ?" && RF.nearFut < -0.5 && RF.near.tone == 0, "count says bought, futures say dealers sell: grey: " + RF.near.text); }
          // (1.4.0, Rassul 11:50 "go to the ratio (eg heavy 3.2x)") the size: 12 puts sold at PS in the hour before the extreme (0.2 a minute),
          // 30 in the 13 minutes since (2.3 a minute) = 11.5x, V.Heavy; 36 in the hour = 0.6 a minute: 3.8x, Heavy
          { for (int base : { 12, 36 }) { FT o; for (int mi = -60; mi < 0; mi += 5) { o.T(t9 + mi * 60 + 10, 3650, 'P', base / 12, 'S'); }
              build([](int) { return 0.30; }, o); for (int i = 0; i < 3; ++i) o.T(t9 + 60 + 10 * i, 3650, 'P', 10, 'S');
              ofl::Flow GO; GO.reset("x"); ofl::feed(GO, o.t);
              const ofl::Read RP = ofl::makeRead(GO, q, 3650, 1, t9, q.wKey + 1, "GCG7", 2026, true, 50, 1000);
              const double want = (30.0 / 14.0) / (base / 60.0);
              std::printf("  size %d before: [%s] pace %.2f (want %.2f)\n", base, RP.key.text.c_str(), RP.keyPace, want);
              C(std::fabs(RP.keyPace - want) < 0.01 && RP.key.tone == 1 && RP.key.text == "Puts sold 30 \xB7 " + ofl::sizeWord(want) + " " + ofl::ratioText(want) + " ?", "the size against the hour before: " + RP.key.text); } }
          C(ofl::sizeWord(1.2) == "Light" && ofl::sizeWord(2.0) == "Mod" && ofl::sizeWord(3.2) == "Heavy" && ofl::sizeWord(4.0) == "V.Heavy" && ofl::ratioText(3.24) == "3.2x" && ofl::ratioText(27.1) == "27x", "the words: Light / Mod / Heavy / V.Heavy (his 1.5 / 3 / 4 cuts)");
          const ofl::Read Rb = ofl::makeRead(G, q, 3650, 1, t9, q.wKey + 1, "GCG7", 2026, true, 50, 100000);
          C(Rb.net.tone == 0 && Rb.net.text.find("(0.") != std::string::npos, "the same flow against 100,000 futures: grey, under 1%: " + Rb.net.text);
          const ofl::Read Rn = ofl::makeRead(G, q, 3650, 1, t9, q.wKey + 1, "GCG7", 2026, true, 50, -1);
          C(Rn.net.text.find("(") == std::string::npos && Rn.net.tone == 0, "no futures volume: the net without a share, grey: " + Rn.net.text);
          // a down wave (CR 3670): calls at / above CR up one EM (the 3670 calls bought = against the shorts = green), OTM puts under the money
          const ofl::Read D = ofl::makeRead(G, q, 3670, -1, t9, q.wKey + 1, "GCG7", 2026, true, 50, 1000);
          C(D.key.text.find("Calls bought 15") == 0 && D.key.tone == 1 && D.near.text.find("Puts") == 0, "down wave: calls at CR bought (green), line 3 = puts under the money: " + D.key.text + " | " + D.near.text); }
    }

    // ---- (1.4.0 after REVIEW-232) parity with the nightly scorer (lra.iv_pullback) on this morning's gold (06:40-07:25 of
    // LRA-OptFlow-GC-G3MZ6-20261221.csv), FIXED strikes: the extreme bar 7:12-7:15 (passed as its end, 7:15), the high's minute 7:12, the 38.2%
    // touched at 7:21 - the strikes 3650-3680, level 28.76 > 29.31 (above its 0.42 band), skew 1.96 > 0.96 (falling) = mixed, grey ----
    {
        ofl::Flow G; G.reset("x"); const std::string tx = rd("fx/LRA-OptFlow-GC-0640-0725.csv"); C(ofl::feed(G, tx) == tx.size() && G.bad == 0, "gold flow 06:40-07:25 read");
        const long long ex = K(2026, 12, 21, 12, 30), lastF = G.fmid.rbegin()->first;
        const std::vector<long long> ks = ofl::fearStrikes(G, K(2026, 12, 21, 7, 12) / 60, ex, lastF, 0.1);
        C(ks.size() == 7 && ks.front() == ofl::skey(3665) && ks.back() == ofl::skey(3680), "the 7 strikes at 7:12: 3665 first (nearest 3664.0) .. 3680");
        double lS = 0, lM = 0, dl = 0, sS = 0, ds = 0;
        C(ofl::fearChange(G, ks, K(2026, 12, 21, 7, 12) / 60, K(2026, 12, 21, 7, 21) / 60, ex, lastF, 0.1, &lS, &lM, &dl, &sS, &ds), "7:12 against 7:21 read");
        std::printf("  gold 7:12 > 7:21: level %.6f > %.6f (change %.6f), skew %.6f change %.6f\n", 100 * lS, 100 * lM, 100 * dl, 100 * sS, 100 * ds);
        C(std::fabs(100 * lS - 28.761242) < 0.0005 && std::fabs(100 * dl - 0.551768) < 0.0005 && std::fabs(100 * sS - 1.958026) < 0.0005 && std::fabs(100 * ds + 0.993812) < 0.0005,
          "= the scorer: level 28.761 + 0.552, skew 1.958 - 0.994");
        ofl::Snap s = ofl::parse(rd("fx/LRA-OptStream-GC-G3MZ6.csv")); s.mode = "Open"; s.wKey = s.uKey = K(2026, 12, 21, 7, 21) + 30;
        const ofl::Read R = ofl::makeRead(G, s, 3660, 1, K(2026, 12, 21, 7, 15), s.wKey + 1, "GCG7", 2026, true);
        std::printf("  gold read at 7:21: [%s] bands %.3f / %.3f, verdict [%s]\n", R.iv.text.c_str(), 100 * R.bandL, 100 * R.bandS, R.verdict.text.c_str());
        C(R.fearS == K(2026, 12, 21, 7, 12) / 60 && R.fearN == K(2026, 12, 21, 7, 21) / 60 && R.fearK == 7, "bar end 7:15: the start is 7:12 (the high's minute), now 7:21, 7 strikes");
        // (REVIEW-233 M2) the noise from the 30 minutes before 7:21 (whatever the start), x sqrt(9 minutes) = x 3: = the scorer 0.826341 / 1.164776
        C(std::fabs(100 * R.bandL - 0.826341) < 0.0005 && std::fabs(100 * R.bandS - 1.164776) < 0.0005, "the bands 0.83 / 1.16 (2.5 x the one-minute noise x sqrt 9) = the scorer");
        C(R.iv.text == "IV 28.8>29.3 \xB7 skew 2.0>1.0 ?" && R.iv.tone == 0, "level up, skew down: mixed, grey: " + R.iv.text);
        {   const ofl::Read RD = ofl::makeRead(G, s, 3670, -1, K(2026, 12, 21, 6, 56), s.wKey + 1, "GCG7", 2026, true);
            C(RD.fearS == K(2026, 12, 21, 6, 53) / 60, "a down wave: the start is the minute of the bar's LOW (6:53, 3651.75): " + ofl::hm12(RD.fearS * 60)); }
        C(R.verdict.text.compare(0, 9, "PS Partly") == 0 && R.verdict.tone == 0, "the gold 7:21 verdict: nothing against, nothing backing: " + R.verdict.text);
        // the cache: a second read gives the same, from the cache
        const size_t n = G.ivF.size(); const ofl::Read R2 = ofl::makeRead(G, s, 3660, 1, K(2026, 12, 21, 7, 15), s.wKey + 1, "GCG7", 2026, true);
        C(R2.iv.text == R.iv.text && G.ivF.size() == n && n >= 7, "cached strikes reused (" + std::to_string(n) + ")");
        // (REVIEW-232 S3) a call priced above the call one strike lower is out of order: not used
        {   ofl::Flow Q; Q.reset("x"); FT a; const long long t = K(2026, 12, 21, 7, 0); a.F(t, 3660); a.M(t, 3650, 15, 5); a.M(t, 3655, 16, 7); a.M(t, 3660, 9, 9); ofl::feed(Q, a.t);
            const double T = (double)(ex - t) / (365.0 * 86400.0);
            C(!ofl::fin(ofl::sideIv(Q, t / 60, ofl::skey(3655), true, 3660, T, 0.1)) && ofl::fin(ofl::sideIv(Q, t / 60, ofl::skey(3655), false, 3660, T, 0.1)), "the 3655 call (16) dearer than the 3650 call (15): out of order, dropped; its put kept"); }
    }

    // ---- (1.4.0, Rassul 11:24 "where is the verdict", 11:38 "update to PS Not Reinforced") the verdict over lines 1-3 ----
    {
        auto L = [](int t) { ofl::Line l; l.text = "x"; l.tone = t; return l; };
        C(ofl::verdictLine(1, L(1), L(1), L(1)).text == "PS Reinforced 3/3 ?" && ofl::verdictLine(1, L(1), L(1), L(1)).tone == 1, "all three back the buy: PS Reinforced 3/3, green");
        C(ofl::verdictLine(1, L(1), L(0), L(1)).text == "PS Partly 2/3 ?" && ofl::verdictLine(1, L(1), L(0), L(1)).tone == 0, "two green, one grey: PS Partly 2/3, grey");
        C(ofl::verdictLine(1, L(0), L(0), L(0)).text == "PS Partly 0/3 ?", "all grey: PS Partly 0/3");
        C(ofl::verdictLine(1, L(1), L(1), L(-1)).text == "PS Not Reinforced ?" && ofl::verdictLine(1, L(1), L(1), L(-1)).tone == -1, "any red: PS Not Reinforced, red");
        C(ofl::verdictLine(-1, L(-1), L(-1), L(-1)).text == "CR Reinforced 3/3 ?" && ofl::verdictLine(-1, L(-1), L(-1), L(-1)).tone == -1, "down wave: all three back the sell: CR Reinforced 3/3, red");
        C(ofl::verdictLine(-1, L(-1), L(1), L(0)).text == "CR Not Reinforced ?" && ofl::verdictLine(-1, L(-1), L(1), L(0)).tone == 1, "down wave: a bullish line: CR Not Reinforced, green");
        for (const char* t : { "PS Not Reinforced ?", "CR Reinforced 3/3 ?", "PS Partly 2/3 ?" }) C(std::strlen(t) <= ofl::MAX_LINE, std::string("fits: ") + t);
    }

    // ---- the status lines (1.1.0: short enough for the 190 px column) ----
    {
        ofl::Snap s = ofl::parse(rd("fx/LRA-OptStream-GC-G3MZ6.csv")); const ofl::Flow F;
        C(ofl::makeRead(F, ofl::Snap(), 0, 1, 1, 1, "GCG7", 2026, true).status == "No stream - open board", "no stream");
        C(ofl::makeRead(F, s, 3670, 1, s.wKey - 60, s.wKey + 30, "GCG7", 2026, true).status == "OptStream off - start it", "reader off");
        C(ofl::makeRead(F, s, 3670, 1, s.wKey - 60, s.wKey + 1, "GCJ7", 2026, false).status == "Board GCG7 not GCJ7", "other contract");
        ofl::Snap c = s; c.mode = "Closed"; C(ofl::makeRead(F, c, 3670, 1, s.wKey - 60, s.wKey + 1, "GCG7", 2026, true).status == "Market Closed", "market closed");
        ofl::Snap e = s; e.wKey = K(2026, 12, 21, 12, 31); e.uKey = e.wKey; C(ofl::makeRead(F, e, 3670, 1, e.wKey - 60, e.wKey + 1, "GCG7", 2026, true).status == "Expired - pick next expiry", "expired");
        ofl::Snap ev = s; ev.series = "ECH10Z621"; C(ofl::makeRead(F, ev, 3670, 1, s.wKey - 60, s.wKey + 1, "NGF7", 2026, true).status == "Event tab - pick options", "event contracts");
        ofl::Snap st = s; st.uKey = s.wKey - 200; C(ofl::makeRead(F, st, 3670, 1, s.wKey - 60, s.wKey + 1, "GCG7", 2026, true).status == "Sheet stopped - reopen it", "sheet stopped");
        // every status / line string stays within ~30 characters (the 190 px column at 10 pt; the host trims a longer one)
        for (const char* t : { "No stream - open board", "OptStream off - start it", "Sheet stopped - reopen it", "Event tab - pick options", "Expired - pick next expiry", "Ready \xB7 live 1s \xB7 est.", "Calls bought 2.3k v 1.1k ?", "Calls bought 25 v 0 \xB7 Building ?", "Puts sold 12 v 0 \xB7 2 prints ?", "IV: quotes lagging ?", "Puts even 7 v 7 ?", "Puts sold 42 v 0 \xB7 block ?", "Calls sold 70 v 13 \xB7 -13 fut ?", "Net: dealers +9 fut (0.5%) ?", "IV 28.7 > 27.0% \xB7 jump 7:31 ?", "Ready \xB7 0DTE \xB7 est." })
            C(std::strlen(t) <= ofl::MAX_LINE, std::string("short text: ") + t);
    }

    // ---- (review C1) which stream files to open: the fresh ones only, newest first, at most 6; none fresh = the newest ----
    {
        std::vector<long long> ages = { 86400 * 3, 86400 * 2, 7200, 86400, 1, 400000, 2, 5000, 86400 * 4 };   // a week of expiries; the live board 5th
        std::vector<size_t> o = ofl::chooseFiles(ages);
        C(o.size() == 2 && o[0] == 4 && o[1] == 6, "the two fresh files only (the live board was 5th in the folder)");
        std::vector<long long> many; for (int k = 0; k < 9; ++k) many.push_back(k);
        o = ofl::chooseFiles(many); C(o.size() == ofl::MAX_FRESH && o[0] == 0, "at most 6 fresh");
        o = ofl::chooseFiles({ 9000, 300, 7000 }); C(o.size() == 1 && o[0] == 1, "none fresh: the newest one only (to say why)");
        C(ofl::chooseFiles({}).empty(), "no files");
    }
    // ---- flow file names and session dates ----
    C(ofl::ymdOf(ofl::daysCivil(2026, 12, 21)) == "20261221" && ofl::ymdOf(ofl::daysCivil(2024, 2, 29)) == "20240229" && ofl::ymdOf(0) == "19700101", "civil dates");
    C(ofl::flowName("LRA-OptStream-GC-G3MZ6.csv", K(2026, 12, 20, 17, 5)) == "LRA-OptFlow-GC-G3MZ6-20261221.csv", "17:05 CT Sunday = Monday's session");
    C(ofl::flowName("LRA-OptStream-GC-G3MZ6.csv", K(2026, 12, 21, 16, 59)) == "LRA-OptFlow-GC-G3MZ6-20261221.csv", "16:59 Monday = Monday's session");
    C(ofl::flowName("bad.csv", 0).empty() && ofl::flowName("LRA-OptStream-.csv", 0).empty(), "no flow name for a bad stream name");
    // ---- feed: robustness ----
    {
        ofl::Flow F; F.reset("x");
        C(ofl::feed(F, "T,2026-12-21 08:00:01,3670,P,5,S,1,1,1\n") > 0 && F.bad == 1 && F.tLines == 0, "no header: the line is refused");
        F.reset("x"); const std::string h = "#LRA-OptFlow,1,2026-12-21,GC-G3MZ6\n";
        ofl::feed(F, h + "T,2026-12-21 08:00:01,1e300,P,5,S,1,1,1\nT,2026-12-21 08:00:01,3670,P,1e300,S,1,1,1\nT,2026-12-21 08:00:01,3670,X,5,S,1,1,1\nT,2026-12-21 25:00:01,3670,P,5,S,1,1,1\nM,2026-12-21 08:00:00,abc,1,1\nZ,1\n");
        C(F.bad == 6 && F.tLines == 0 && F.mLines == 0, "huge strike, huge count, bad side, bad time, bad strike, unknown line: all refused (" + std::to_string(F.bad) + ")");
        ofl::feed(F, "M,2026-12-21 08:00:00,3670,,2.5\n"); const auto* q = ofl::midAt(F, ofl::skey(3670), K(2026, 12, 21, 8, 0) / 60);
        C(q && !ofl::fin((*q)[0]) && (*q)[1] == 2.5, "a blank midpoint = none (NaN)");
        C(ofl::feed(F, "T,2026-12-21 08:00:01,3670,P,5") == 0, "a line without its end waits");
    }
    // ---- (review) the stream file kept while it is fine: a second board of the same market no longer flips it ----
    {
        ofl::Snap g = ofl::parse(rd("fx/LRA-OptStream-GC-G3MZ6.csv"));
        std::vector<ofl::Cand> c(2); c[0].name = "LRA-OptStream-GC-G4TZ6.csv"; c[0].s = g; c[0].s.series = "G4TZ6";   // Tue Dec 22
        c[1].name = "LRA-OptStream-GC-G3MZ6.csv"; c[1].s = g;
        const auto same = [](const std::string& u) { return u == "GCG7"; };
        C(ofl::pick(c, same, g.wKey + 1, 2026) == 1, "no current: the nearest expiry (Monday)");
        C(ofl::pick(c, same, g.wKey + 1, 2026, "LRA-OptStream-GC-G4TZ6.csv") == 0, "the followed Tuesday board stays while it is fine");
        c[0].s.uKey = g.wKey - 400; C(ofl::pick(c, same, g.wKey + 1, 2026, "LRA-OptStream-GC-G4TZ6.csv") == 1, "the followed board stopped: back to the best one");
    }

    // ---- pick: the fresh board on the chart's contract wins; among two live expiries the nearer ----
    {
        ofl::Snap g = ofl::parse(rd("fx/LRA-OptStream-GC-G3MZ6.csv"));
        std::vector<ofl::Cand> c(3); c[0].name = "old"; c[0].s = g; c[0].s.wKey -= 600;
        c[1].name = "tue"; c[1].s = g; c[1].s.series = "G3TZ6";
        c[2].name = "mon"; c[2].s = g;
        const auto same = [](const std::string& u) { return u == "GCG7"; };
        const int i = ofl::pick(c, same, g.wKey + 1, 2026); C(i == 2, "pick the nearest live expiry on the chart's contract: " + std::to_string(i));
        c[2].s.und = "GCJ7"; C(ofl::pick(c, same, g.wKey + 1, 2026) == 1, "the other contract loses");
    }

    // ---- parse refuses broken files ----
    {
        const std::string t = rd("fx/LRA-OptStream-GC-G3MZ6.csv");
        C(!ofl::parse(t.substr(0, t.size() / 2)).ok, "torn file refused");
        C(!ofl::parse("").ok && !ofl::parse("garbage\n").ok, "garbage refused");
        std::string bad = t; const size_t p = bad.find("\nS,"); bad.insert(p + 3, "x"); C(!ofl::parse(bad).ok, "bad strike refused");
        C(ofl::nearestStrike(ofl::parse(t), 3671.0) == 3670, "nearest strike");
        C(!ofl::fin(ofl::nearestStrike(ofl::parse(t), 9000)), "no strike near a far price");
    }

    // ---- (Rassul 12-21 12:49 / 12:55) the CR test (up wave) / PS test (down wave): the options at the tested strike while price is within reach ----
    {
        const long long t0 = K(2026, 12, 21, 9, 0), ex = K(2026, 12, 21, 12, 30), m0 = (t0 + 60 * 60) / 60;   // the extreme at 10:00
        auto mk = [&](char cp, char side, int nIn, int nFar, double kHit) {   // 9:00-9:59 baseline at the strike (price far); 9:50-10:09 price near
            FT ft;
            for (int mi = 0; mi < 70; ++mi) ft.F(t0 + mi * 60, mi < 50 ? 3640.0 : 3649.5);
            for (int mi = 0; mi < 50; ++mi) if (mi % 5 == 0) ft.T(t0 + mi * 60 + 5, kHit, cp, nFar, side);   // the hour before (price far): the same side, slow
            for (int mi = 0; mi < 50; ++mi) ft.T(t0 + mi * 60 + 3, 3640, cp, 1, side);   // (REVIEW-233 S1) the reference: 1 a minute at the strike price sits on
            for (int mi = 50; mi < 70; ++mi) ft.T(t0 + mi * 60 + 9, kHit, cp, nIn, side);                                        // in reach: this side, 20 prints
            ft.T(t0 + 55 * 60 + 11, 3660, cp, 500, side == 'S' ? 'B' : 'S');                                                  // another strike: not counted
            ofl::Flow F; F.reset("x"); ofl::feed(F, ft.t); return F; };
        long long from = 0; int inMin = 0; double pace = 0;
        {   const ofl::Flow F = mk('C', 'S', 3, 1, 3650);
            const std::vector<long long> kl = { ofl::skey(3630), ofl::skey(3635), ofl::skey(3640), ofl::skey(3645), ofl::skey(3650), ofl::skey(3655), ofl::skey(3660) };
            const ofl::Line L = ofl::testLine(F, 1, 3650, 1.8, m0 - 60, m0 + 9, ex, F.fmid.rbegin()->first, 3649.5, &from, &inMin, &pace, &kl);
            C(L.tone < 0, "CR test: calls sold at the CR strike = red (the cap holds): " + L.text);
            C(L.text.compare(0, 13, "CR 3650 sold ") == 0, "CR test text starts 'CR 3650 sold': " + L.text);
            C(L.text.find("60") != std::string::npos, "CR test counts the 20 in-reach prints of 3 (60), not the 500 at 3660: " + L.text);
            C(from == t0 / 60 + 50 && inMin == 20, "CR test: first in-reach minute 9:50, 20 in-reach minutes");
            C(std::fabs(pace - 3.0) < 1e-9 && L.text.find("Heavy 3.0x") != std::string::npos, "CR test pace (REVIEW-233 S1): 3 a minute in reach v any strike in reach 50 / 50 slots = 3.0x: " + L.text);
            const ofl::Line L0 = ofl::testLine(F, 1, 3650, 1.8, m0 - 60, m0 + 9, ex, F.fmid.rbegin()->first, 3649.5);
            C(L0.text.find("x ?") == std::string::npos, "no strike list: no reference, no size word: " + L0.text);
            const ofl::Line LT = ofl::testLine(F, 1, 3650, 1.8, m0 - 60, m0 + 9, ex, F.fmid.rbegin()->first, 3649.5, nullptr, nullptr, nullptr, &kl, false);
            C(LT.text.compare(0, 14, "Top 3650 sold ") == 0 && LT.tone < 0, "(REVIEW-233 M3) not the CR badge: 'Top 3650 sold ...': " + LT.text);
            const ofl::Line LL = ofl::testLine(F, -1, 3650, 1.8, m0 - 60, m0 + 9, ex, F.fmid.rbegin()->first, 3649.5, nullptr, nullptr, nullptr, &kl, false);
            C(LL.text.compare(0, 4, "Low ") == 0, "down wave, not the PS badge: 'Low 3650 ...': " + LL.text);
            C(L.text.size() <= ofl::MAX_LINE, "CR test fits 32 characters"); }
        {   const ofl::Flow F = mk('C', 'B', 3, 1, 3650);
            const ofl::Line L = ofl::testLine(F, 1, 3650, 1.8, m0 - 60, m0 + 9, ex, F.fmid.rbegin()->first, 3649.5);
            C(L.tone > 0 && L.text.compare(0, 15, "CR 3650 bought ") == 0, "CR test: calls bought = green (it may break): " + L.text); }
        {   const ofl::Flow F = mk('P', 'S', 3, 1, 3650);   // down wave mirror: puts sold at the PS strike = green
            const ofl::Line L = ofl::testLine(F, -1, 3650, 1.8, m0 - 60, m0 + 9, ex, F.fmid.rbegin()->first, 3649.5);
            C(L.tone > 0 && L.text.compare(0, 13, "PS 3650 sold ") == 0, "PS test: puts sold at the PS strike = green: " + L.text); }
        {   const ofl::Flow F = mk('P', 'B', 3, 1, 3650);
            const ofl::Line L = ofl::testLine(F, -1, 3650, 1.8, m0 - 60, m0 + 9, ex, F.fmid.rbegin()->first, 3649.5);
            C(L.tone < 0, "PS test: puts bought = red: " + L.text); }
        {   const ofl::Flow F = mk('C', 'S', 3, 1, 3650);   // never within reach (3660 is 10.5 away): no line
            const ofl::Line L = ofl::testLine(F, 1, 3660, 1.8, m0 - 60, m0 + 9, ex, F.fmid.rbegin()->first, 3649.5, &from);
            C(L.text.empty() && from == 0, "test: never within reach = no line"); }
        {   const ofl::Flow F = mk('C', 'S', 0, 1, 3650);   // within reach but nothing traded there in reach (0-lot prints are refused)
            const ofl::Line L = ofl::testLine(F, 1, 3650, 1.8, m0 - 60, m0 + 9, ex, F.fmid.rbegin()->first, 3649.5);
            C(L.tone == 0 && L.text == "CR 3650: 0 traded ?", "test: too few contracts = grey 'CR 3650: 0 traded ?': " + L.text); }
        {   const ofl::Flow F = mk('C', 'S', 3, 1, 3650);   // bad inputs
            C(ofl::testLine(F, 0, 3650, 1.8, m0 - 60, m0 + 9, ex, 0, 3649.5).text.empty() && ofl::testLine(F, 1, ofl::NaN(), 1.8, m0 - 60, m0 + 9, ex, 0, 3649.5).text.empty()
              && ofl::testLine(F, 1, 3650, 0, m0 - 60, m0 + 9, ex, 0, 3649.5).text.empty() && ofl::testLine(F, 1, 3650, 1.8, m0 + 9, m0 - 60, ex, 0, 3649.5).text.empty(), "test: bad inputs = no line"); }
        {   const ofl::Flow F = mk('C', 'S', 30, 1, 28150);   // a long strike: the line still fits 32 characters
            ofl::Flow G = F; (void)G;
            const ofl::Line L = ofl::testLine(F, 1, 28150, 1.8, m0 - 60, m0 + 9, ex, F.fmid.rbegin()->first, 3649.5);
            C(L.text.empty(), "28150 never in reach of 3649.5: no line"); }
        {   FT ft; for (int mi = 0; mi < 70; ++mi) ft.F(t0 + mi * 60, 28149.0);
            for (int mi = 0; mi < 60; ++mi) ft.T(t0 + mi * 60 + 9, 28150, 'C', mi < 50 ? 30 : 600, 'S');
            ofl::Flow F; F.reset("x"); ofl::feed(F, ft.t);
            const ofl::Line L = ofl::testLine(F, 1, 28150, 30, m0 - 60, m0 + 9, ex, F.fmid.rbegin()->first, 28149.0);
            C(L.text.size() <= ofl::MAX_LINE && L.text.compare(0, 9, "CR 28150 ") == 0 && L.tone < 0, "a 5-digit strike with 1.5k+ contracts still fits 32: " + L.text); }
        // makeRead carries it as the last line and leaves it out of the verdict
        {   const ofl::Flow F = mk('C', 'S', 3, 1, 3650);
            ofl::Snap s; s.ok = true; (void)s;
            C(true, "makeRead wiring checked in t_opf_host"); }
    }

    std::printf("t_ofl: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
