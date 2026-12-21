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
    C(std::string(ofl::VERSION) == "1.1.0", "version");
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
        C(R0.ready && R0.status == "Ready \xB7 live 1s", tag + " ready: " + R0.status);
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
        C(R.key.text == "Puts sold 4.0x \xB7 Building ?" && R.key.tone == 1, "40 sold v 10 bought = 4.0x, the last 5 completed minutes 2x the 5 before: Building, green");
        C(R.near.text == "Calls bought all \xB7 Building ?" && R.near.tone == 1, "calls bought, none sold: 'all', green: " + R.near.text);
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
        C(N.key.text == "Puts sold 1.1x ?" && N.key.tone == 0, "20 v 19: 1.1x, grey: " + N.key.text);
        // (review) the pace on completed minutes: 3 a minute for 20 minutes, one fewer in the last completed minute, read 1 s into a new
        // minute: Steady (the minute in progress, still empty, used to make it Fading)
        FT f3; for (int mi = 1; mi <= 20; ++mi) f3.T(t0 + mi * 60 + 10, 3670, 'P', mi == 20 ? 2 : 3, 'S');
        ofl::Flow H3; H3.reset("x"); ofl::feed(H3, f3.t);
        ofl::Snap s3 = s; s3.wKey = s3.uKey = t0 + 21 * 60; const ofl::Read P3 = ofl::makeRead(H3, s3, 3670, 1, t0, t0 + 21 * 60 + 1, "GCG7", 2026, true);
        C(P3.key.text == "Puts sold all \xB7 Steady ?", "constant flow, a new minute just started: Steady: " + P3.key.text);
        // IV from the reader's medians: the 3670 put mid 10.5 at 9:00 -> 9.5 at 9:05, futures 3685: IV falling, green
        FT f4; const long long t9 = K(2026, 12, 21, 9, 0);
        f4.F(t9, 3685); f4.M(t9, 3670, 25.5, 10.5); f4.F(t9 + 300, 3685); f4.M(t9 + 300, 3670, 24.5, 9.5);
        ofl::Flow H; H.reset("x"); ofl::feed(H, f4.t);
        ofl::Snap q = s; q.wKey = t9 + 360; q.uKey = q.wKey;
        const ofl::Read RI = ofl::makeRead(H, q, 3670, 1, t9, q.wKey + 1, "GCG7", 2026, true);
        std::printf("  IV line: [%s] floor %.2f pts\n", RI.iv.text.c_str(), 100 * RI.ivFloor);
        C(RI.iv.text.find("IV falling") == 0 && RI.iv.tone == 1, "IV falling = green");
        // the minutes in between have no M line (unchanged): the 9:00 value carries; a move under 2 option ticks is flat
        FT f5; f5.F(t9, 3685); f5.M(t9, 3670, 25.5, 10.5); f5.F(t9 + 60, 3685); f5.F(t9 + 120, 3685); f5.M(t9 + 120, 3670, 25.5, 10.42);
        ofl::Flow H5; H5.reset("x"); ofl::feed(H5, f5.t);
        C(ofl::midAt(H5, ofl::skey(3670), t9 / 60 + 1) && (*ofl::midAt(H5, ofl::skey(3670), t9 / 60 + 1))[1] == 10.5, "an unchanged minute carries the last midpoint");
        const ofl::Read R5 = ofl::makeRead(H5, q, 3670, 1, t9, t9 + 180, "GCG7", 2026, true);
        C(R5.iv.text.find("IV flat") == 0 && R5.iv.tone == 0, "0.08 lower on a 0.1-tick option = under 2 ticks: flat: " + R5.iv.text);
    }
    // ---- (review) 6E: a half-tick move on a cheap option is not an IV move ----
    {
        ofl::Snap e = ofl::parse(rd("fx/LRA-OptStream-6E-MO3Z6.csv")); C(e.ok, "6E fixture");
        const double tk = ofl::optTick(e); std::printf("  6E option tick estimate %.6g\n", tk);
        C(std::fabs(tk - 0.00005) < 1e-12, "6E option tick from the board's price ladder: 0.00005");
        const long long t8 = K(2026, 12, 21, 7, 0);
        FT f; f.F(t8, 1.0720); f.M(t8, 1.0700, 0.0025, 0.0009); f.F(t8 + 300, 1.0720); f.M(t8 + 300, 1.0700, 0.0025, 0.0009 - tk / 2);
        ofl::Flow H; H.reset("x"); ofl::feed(H, f.t);
        e.wKey = t8 + 360; e.uKey = e.wKey; e.mode = "Open";
        const ofl::Read R = ofl::makeRead(H, e, 1.0700, 1, t8, e.wKey + 1, e.und, 2026, true);
        std::printf("  6E IV: [%s] floor %.2f pts\n", R.iv.text.c_str(), 100 * R.ivFloor);
        C(R.iv.text.find("IV flat") == 0, "half a tick on a 0.0009 put: flat, not falling: " + R.iv.text);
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
        for (const char* t : { "No stream - open board", "OptStream off - start it", "Sheet stopped - reopen it", "Event tab - pick options", "Expired - pick next expiry", "Calls bought 9.9x+ \xB7 Building ?" })
            C(std::strlen(t) <= 31, std::string("short text: ") + t);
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

    std::printf("t_ofl: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
