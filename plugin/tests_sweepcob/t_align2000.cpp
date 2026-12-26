// t_align2000.cpp - Price Wave 2.0.0 / AlignRead.h 1.0.0 (Rassul 2026-12-15 20:13 CT "signals need to consistent with the rotations ... show only when
// consistent . so the foundation or precondition is that the rotations are in sync , then show the signals"; form: not in sync = "No signals",
// "D + 3H", all signals; a grey daily hides): swc::closedMa = lastMaState(liveView(E, nullptr)) on every candle of 4 charts; aln::Tl encode / decode /
// at / show; alignOf's per-candle histories (tlD / tlH) = an independent walk; a 3-hour chart's own days (per 10800); zigLayout's gate (all / none /
// one side) on ES 3-minute candles. (review) 5: aln::Hist (a period's colour frozen once used, kept over the own walk, replays and the file), histText /
// histParse, before(); 6: the Rly test lines (every Rly / Cob still ends the line before it, M1) and the pane's Cob / Lvp tags (M4) follow the gate.
// (2026-12-26, Price Wave 2.23.0) the Buy / Sell badges are no longer drawn; this file still tests how they were
#ifndef SWC_BS_BADGE
#define SWC_BS_BADGE 1
#endif
#include "../SweepCobLogic.h"
#include "leg_ref.h"
#include <cstdio>
#include <fstream>
#include <set>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static std::vector<swc::Bar> load(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
int main() {
    // ---- 1. closedMa = the slow lastMaState(liveView(E, nullptr)) on every candle
    struct Ds { const char* f; const char* m; double tk; int spb; bool htf; };
    for (const Ds& d : { Ds{ "es3m_align_1211.txt", "ES", 0.25, 180, false }, Ds{ "gc_1215_chart_bars.txt", "GC", 0.1, 180, false }, Ds{ "htf_es3h_1215.txt", "ES", 0.25, 10800, true }, Ds{ "d_es_1215.txt", "ES", 0.25, 86400, true } }) {
        const std::vector<swc::Bar> B = load(d.f); swc::Engine E; E.htfMode = d.htf; E.setMarket(d.m, d.tk, d.spb); int bad = 0, n = 0, g = 0, r = 0;
        const size_t lim = std::min<size_t>(B.size(), 1500);   // the slow side copies the engine: the first 1500 candles
        for (size_t i = 0; i < lim; ++i) { E.addBar(B[i]); const int a = swc::closedMa(E), b = swc::lastMaState(swc::liveView(E, nullptr)); ++n; if (a != b) ++bad; g += a > 0; r += a < 0; }
        chk(bad == 0 && g > 3 && r > 3, std::string(d.f) + ": closedMa = lastMaState(liveView) on every candle (" + std::to_string(n) + ", " + std::to_string(bad) + " differ; green " + std::to_string(g) + " red " + std::to_string(r) + ")"); }
    // ---- 2. aln: the timeline
    {   aln::Tl T; T.ms = 5000; T.curS = 20802; T.curK = 20802 * aln::HTF_N + 4; T.dNow = -1; T.hNow = -1;
        T.D = { { 20798, 1 }, { 20799, 0 }, { 20800, -1 }, { 20801, 0 } }; T.H = { { 20802 * aln::HTF_N + 1, 1 }, { 20802 * aln::HTF_N + 2, -1 }, { 20802 * aln::HTF_N + 3, -1 } };
        const std::string v = aln::encode(T); aln::Tl R;
        chk(aln::decode(v, 5100, 600000, R) && R.curS == T.curS && R.curK == T.curK && R.dNow == -1 && R.hNow == -1 && R.D == T.D && R.H == T.H, "encode / decode (" + v + ")");
        chk(!aln::decode(v, 4999, 600000, R) && !aln::decode(v, 700000, 600000, R), "another clock / older than 10 minutes: ignored");
        for (const char* g : { "", "x|1|2|0|0||", "5|1|2|0|2||", "5|1|2|0|0|3:1,2:1|", "5|1|2|0|0|3:7|", "5|1|2|0|0|3|", "5|1|2|0|0||7:1|8" }) chk(!aln::decode(g, 5000, 600000, R), std::string("garbled '") + g + "': rejected");
        chk(aln::decode("5|1|2|0|0||", 5000, 600000, R) && R.D.empty(), "empty histories: fine");
        // the session / bucket of a candle (bar END times, CT seconds): Dec 15 10:03 AM = the Dec 15 session, bucket 5 (8-11)
        const long long t1003 = 20802LL * 86400 + 10 * 3600 + 180; chk(aln::sess(t1003) == 20802 && aln::bucket(t1003) == 4, "Dec 15 10:03 AM: session Dec 15, the 9 AM-1 PM bucket");
        const long long t1700 = 20801LL * 86400 + 17 * 3600 + 180; chk(aln::sess(t1700) == 20802 && aln::bucket(t1700) == 0, "Dec 14 5:03 PM: the Dec 15 session, the 5-9 PM bucket");
        int d = 9, h = 9;
        aln::at(T, t1003, d, h); chk(d == -1 && h == -1, "the current session / bucket: the live colours (red / red)");
        const long long t0703 = 20802LL * 86400 + 7 * 3600 + 180;   // bucket 4 (5-8 AM): 3H = the last closed before it = bucket 3 (red)
        aln::at(T, t0703, d, h); chk(d == -1 && h == -1, "earlier today 7:03 AM: D now, 3H = the 2-5 AM candle (red)");
        const long long t0203 = 20802LL * 86400 + 2 * 3600 + 180;   // bucket 3: 3H = bucket 2 (green)
        aln::at(T, t0203, d, h); chk(h == 1, "2:03 AM: 3H = the 11 PM-2 AM candle (green)");
        const long long tY = 20801LL * 86400 + 10 * 3600;   // Dec 14 10:00: D = the last day closed before Dec 14 = Dec 13 (20800, red); 3H before the poster's history = unknown
        aln::at(T, tY, d, h); chk(d == -1 && h == 0, "yesterday: D = the day before it (red); 3H older than the history = unknown");
        const long long tOld = 20798LL * 86400 + 10 * 3600; aln::at(T, tOld, d, h); chk(d == 0, "a day older than the history: unknown");
        // the rule
        aln::Tl G; G.curS = 100; G.curK = 100 * aln::HTF_N;
        auto sh = [&](int dd, int hh, int dir) { G.dNow = dd; G.hNow = hh; return aln::show(G, 100LL * 86400 + 10 * 3600, dir); };
        chk(sh(1, 1, 1) && !sh(1, 1, -1), "both green: bullish shown, bearish hidden");
        chk(sh(-1, -1, -1) && !sh(-1, -1, 1), "both red: bearish shown, bullish hidden");
        chk(!sh(1, -1, 1) && sh(1, -1, -1) && sh(-1, 1, 1) && !sh(-1, 1, -1), "(Price Wave 2.3.2, Rassul 09:31 \"lets limit this just to the 3 hr\") mixed: the 3-hour decides");
        chk(sh(0, 1, 1) && !sh(1, 0, 1) && !sh(0, 0, 1) && sh(0, -1, -1) && !sh(-1, 0, -1), "(2.3.2) a grey daily does not matter; a grey 3H: nothing");
        chk(aln::key("ES") == "LRA_ALN_ES" && aln::key("E-U") == "LRA_ALN_EU", "the board key");
    }
    // ---- 3. alignOf's histories = an independent walk; a 3-hour chart's own days
    {   const std::vector<swc::Bar> M = load("es3m_align_1211.txt"); swc::AlignCache C; const swc::Bar F = M.back(); const std::vector<swc::Bar> W(M.begin(), M.end() - 1);
        const swc::AlignOut a = swc::alignOf(W, &F, 180, "ES", 0.25, C);
        std::vector<swc::Bar> HD, H3; swc::alBars(W, &F, 180, HD, H3);
        auto ref = [&](const std::vector<swc::Bar>& H, int spb, bool day, size_t warm) { std::vector<std::pair<long long, int> > R; swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, spb);
            for (size_t i = 0; i + 1 < H.size(); ++i) { E.addBar(H[i]); if (i + 1 >= warm) R.push_back({ day ? aln::sess(H[i].t) : aln::bkey(H[i].t), swc::lastMaState(swc::liveView(E, nullptr)) }); } return R; };
        std::vector<std::pair<long long, int> > RD; { std::vector<swc::Bar> X; for (size_t i = 0; i + 1 < HD.size(); ++i) { X.push_back(HD[i]); if (X.size() >= 8) RD.push_back({ aln::sess(HD[i].t), legRef(X, nullptr) }); } }
        chk(C.tlD == RD && !C.tlD.empty(), "the daily history = an independent walk (" + std::to_string(C.tlD.size()) + " days after 8 warm)");
        chk(C.tlH == ref(H3, 14400, false, 8) && C.tlH.size() > 40, "the 3-hour history = an independent walk (" + std::to_string(C.tlH.size()) + ")");
        chk(C.tlH.back().second == a.h3 && C.tlD.back().second == a.d, "the last entries = the Align colours");
        bool asc = true; for (size_t i = 1; i < C.tlH.size(); ++i) if (C.tlH[i].first <= C.tlH[i - 1].first) asc = false; chk(asc, "ascending keys");
        // a 3-hour chart (per 10800): its candles are the buckets, its days built from them
        const std::vector<swc::Bar> H = load("htf_es4h_1211.txt"); swc::AlignCache C3; const swc::Bar F3 = H.back(); const std::vector<swc::Bar> W3(H.begin(), H.end() - 1);
        const swc::AlignOut b = swc::alignOf(W3, &F3, 14400, "ES", 0.25, C3); std::vector<swc::Bar> hd, h3; swc::alBars(W3, &F3, 14400, hd, h3);
        chk(h3.size() + 0 >= H.size() - 1 && b.n3 == (int)h3.size() - 1 && hd.size() >= 9, "a 3-hour chart: its candles are the 3-hour bars (" + std::to_string(h3.size()) + "), " + std::to_string(hd.size()) + " days");
        bool same = true; for (size_t i = 0; i + 1 < h3.size(); ++i) { const auto it = std::find_if(H.begin(), H.end(), [&](const swc::Bar& x) { return x.t == h3[i].t || (x.t % 86400 == 16 * 3600 && h3[i].t % 86400 == 16 * 3600 && x.t / 86400 == h3[i].t / 86400); }); if (it == H.end() || it->h != h3[i].h || it->l != h3[i].l || it->c != h3[i].c) same = false; }
        chk(same, "each 4-hour bucket = that 4-hour candle");
        { const std::vector<swc::Bar> H1 = load("htf_es3h_1215.txt"); swc::AlignCache C1; const swc::Bar F1 = H1.back(); const std::vector<swc::Bar> W1(H1.begin(), H1.end() - 1); const swc::AlignOut z = swc::alignOf(W1, &F1, 10800, "ES", 0.25, C1); chk(!C1.tlD.empty() && C1.tlH.empty() && z.h3 == 0, "(2.20.0) a 3-hour chart: its days, no 4-hour colours"); }
    }
    // ---- 4. zigLayout's gate on ES 3-minute candles
    {   const std::vector<swc::Bar> M = load("es3m_align_1211.txt"); swc::Engine E; E.dayGate = false; /* (2.18.0) both sides, whatever the daily chip */ E.setMarket("ES", 0.25, 180); for (size_t i = 0; i + 1 < M.size(); ++i) E.addBar(M[i]);
        const swc::Engine T = swc::liveView(E, &M.back());
        swc::View v; v.l = 0; v.t = 0; v.r = 1 << 20; v.b = 1 << 20; v.first = 0; v.last = (int)T.B.size() - 1; v.bw = 4;
        v.X = [](int j) { return 10.0 + j * 4; }; v.Y = [](double p) { return 400000.0 - p * 40; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; };
        const std::set<std::string> names = { "Cob", "Tst", "Tbo", "Tpoc", "TLpoc", "Tor", "Pb", "Lvp", "R", "Buy", "Sell" };
        auto count = [&](const swc::View& vv, std::map<std::string, int>* by = nullptr) { int c = 0; for (const swc::Prim& p : swc::zigLayout(E, vv, &M.back(), &T)) if (p.k == 1 && names.count(p.s)) { ++c; if (by) (*by)[p.s]++; } return c; };
        std::map<std::string, int> all; const int n0 = count(v, &all);
        swc::View vt = v; vt.gate = [](long long, int) { return true; }; const int n1 = count(vt);
        swc::View vf = v; vf.gate = [](long long, int) { return false; }; const int n2 = count(vf);
        chk(n0 > 50 && n1 == n0 && n2 == 0, "gate all true = no gate (" + std::to_string(n0) + " badges); all false = none");
        // bullish only: every remaining badge points up - Cob / Rly on up waves, the pullback badges and R on down pullbacks
        int expect = 0; for (const swc::Wave& w : T.W) { if (w.e < 0) continue; (void)w; }
        swc::View vb = v; vb.gate = [](long long, int dir) { return dir > 0; }; swc::View vs = v; vs.gate = [](long long, int dir) { return dir < 0; };
        std::map<std::string, int> bu, be; const int nb = count(vb, &bu), ns = count(vs, &be); (void)expect;
        chk(nb > 0 && ns > 0 && nb + ns >= n0 - 2 && nb + ns <= n0 + 2, "bullish-only + bearish-only = all (" + std::to_string(nb) + " + " + std::to_string(ns) + " vs " + std::to_string(n0) + ", placement may shift a label)");
        // the direction of each kept badge: a Rly / Cob badge sits on its wave's pivot - with the bullish gate, no Rly / Cob over a down wave's low
        bool okDir = true; for (const swc::Prim& p : swc::zigLayout(E, vb, &M.back(), &T)) if (p.k == 1 && (p.s == "Rly" || p.s == "Cob") && p.bar >= 0) {
            for (const swc::Wave& w : T.W) if (w.e == p.bar && (w.rly || w.cob) && w.dir < 0 && !(w.dir > 0)) { bool upToo = false; for (const swc::Wave& u : T.W) if (u.e == p.bar && (u.rly || u.cob) && u.dir > 0) upToo = true; if (!upToo) okDir = false; } }
        chk(okDir, "bullish gate: no Rly / Cob badge on a down wave");
        // a gate by time: everything before a time hidden
        const long long cut = T.B[(size_t)T.B.size() / 2].t; swc::View vc = v; vc.gate = [cut](long long t, int) { return t >= cut; };
        bool late = true; for (const swc::Prim& p : swc::zigLayout(E, vc, &M.back(), &T)) if (p.k == 1 && names.count(p.s) && p.bar >= 0 && p.bar < (int)T.B.size() && T.B[(size_t)p.bar].t < cut - 3 * 180) late = false;
        chk(late, "a time gate: no badge on a candle before the cut");
    }
    // ---- 5. (review H1 / M2) aln::Hist, the file, before()
    {   aln::Hist D; std::vector<std::pair<long long, int> > W = { { 10, 1 }, { 11, 1 }, { 12, -1 } };
        chk(D.walk(W) && D.vec() == W && !D.walk(W), "the walk fills the history; the same walk again: no change");
        chk(D.use(13, 1) && !D.use(13, 1) && D.use(13, -1), "the colour used now kept at the key before the period (last value while current)");
        std::vector<std::pair<long long, int> > W2 = { { 10, 1 }, { 11, 1 }, { 12, -1 }, { 13, 1 }, { 14, 0 } };
        D.walk(W2); chk(D.v[13] == -1 && D.v[14] == 0, "a later walk that disagrees: the used colour stays (frozen), new closes added");
        std::vector<std::pair<long long, int> > W3 = { { 12, -1 }, { 13, 1 } }; D.walk(W3); chk(D.v.count(10) && D.v.count(11) && D.v[13] == -1, "a replay with fewer candles: the older history kept");
        // (second review M1) a post's colour is never replaced by the own walk's; periods only move forward
        chk(D.use(14, 1, true) && D.post.count(14) && !D.use(14, -1) && D.v[14] == 1 && D.use(14, -1, true) && D.v[14] == -1, "a post's colour: the own walk's never replaces it, a newer post does");
        chk(!D.use(12, 1) && D.v[12] == -1 && !D.use(13, 1, true) && D.v[13] == -1, "an older period than one already used: nothing changes");
        aln::Hist H; H.use(100, 1, true); H.walk({ { 99, -1 } });
        const std::string txt = aln::histText("ES", D, H); aln::Hist d2, h2;
        std::map<long long, int> lockedD; for (const long long k : D.lock) lockedD[k] = D.v[k];
        chk(aln::histParse(txt, "ES", d2, h2) && d2.v == lockedD && h2.v.size() == 1 && h2.v[100] == 1 && d2.post == D.post && h2.post.count(100) && d2.lock.size() == d2.v.size(), "the file: the used colours and which came from a post, all locked when loaded; the walk's not kept (" + txt.substr(0, 60) + "...)");
        d2.walk({ { 13, 1 } }); chk(d2.v[13] == -1, "after a restart the walk cannot change a loaded colour");
        chk(!aln::histParse(txt, "NQ", d2, h2) && d2.v.empty(), "another market's file: rejected");
        for (const char* g : { "", "ALN4 ES\n", "ALN4 ES\nD|1:1\nH|\n", "ALN4 ES\nD|2:1,1:1\nH|\nPD|\nPH|\n", "ALN4 ES\nD|1:5\nH|\nPD|\nPH|\n", "ALN1 ES\nD|\nH|\nPD|\nPH|\n",
                               "ALN4 ES\nD|1:1\nH|\nPD|2\nPH|\n", "ALN4 ES\nD|1:1,2:1\nH|\nPD|2,1\nPH|\n", "ALN4 ES\nD|1:1\nH|\nPD|x\nPH|\n" }) chk(!aln::histParse(g, "ES", d2, h2), std::string("a garbled file rejected: ") + g);
        chk(aln::histParse("ALN4 ES\r\nD|\r\nH|\r\nPD|\r\nPH|\r\n", "ES", d2, h2) && d2.v.empty(), "an empty file with CRLF: fine");
        aln::Hist big; for (int k = 0; k < 2500; ++k) big.use(k, k % 2 ? 1 : -1); big.trim(2000); chk(big.v.size() == 2000 && big.v.begin()->first == 500 && big.lock.size() == 2000 && big.vec(600).size() == 600 && big.vec(600).front().first == 1900, "at most 2000 kept, the newest; vec(n) = the newest n");
        const std::vector<std::pair<long long, int> > L = { { 5, 1 }, { 8, -1 }, { 9, 0 } };
        chk(aln::before(L, 5) == 0 && aln::before(L, 6) == 1 && aln::before(L, 8) == 1 && aln::before(L, 9) == -1 && aln::before(L, 100) == 0 && aln::before({}, 3) == 0, "before(): the last key under k; none = 0");
    }
    // ---- 6. (review M1 / M4) the Rly test lines and the pane's tags under the gate
    {   const std::vector<swc::Bar> M = load("es3m_align_1211.txt"); swc::Engine E; E.dayGate = false; /* (2.17.8) */ E.stopsRule = false; E.srRule = false; /* (2.1.0) the gate mechanics on the 2.0.9 Cob set (the stops rule: t_stops2100) */ E.setMarket("ES", 0.25, 180); for (size_t i = 0; i + 1 < M.size(); ++i) E.addBar(M[i]);
        const swc::Engine T = swc::liveView(E, &M.back());
        swc::View v; v.l = 0; v.t = 0; v.r = 1 << 20; v.b = 1 << 20; v.first = 0; v.last = (int)T.B.size() - 1; v.bw = 4;
        v.X = [](int j) { return 10.0 + j * 4; }; v.Y = [](double p) { return 400000.0 - p * 40; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; };
        auto lines = [&](const swc::View& vv) { std::vector<swc::Prim> o; for (const swc::Prim& p : swc::zigLayout(E, vv, &M.back(), &T)) if (p.k == 2 && p.thin && p.col == swc::C_RLY) o.push_back(p); return o; };
        auto has = [](const std::vector<swc::Prim>& A, const swc::Prim& p) { for (const swc::Prim& q : A) if (q.x0 == p.x0 && q.x1 == p.x1 && q.y0 == p.y0 && q.y1 == p.y1) return true; return false; };
        const std::vector<swc::Prim> all = lines(v); swc::View vb = v; vb.gate = [](long long, int dir) { return dir > 0; }; swc::View vs = v; vs.gate = [](long long, int dir) { return dir < 0; };
        const std::vector<swc::Prim> lb = lines(vb), ls = lines(vs);
        bool sub = true; for (const swc::Prim& p : lb) if (!has(all, p)) sub = false; for (const swc::Prim& p : ls) if (!has(all, p)) sub = false;
        // (2.17.0) with the earlier Rly rules back some Cobs are no Rly any more: a Cob's own line keeps its gate (2.0.4), a Rly's has none
        int cu = 0, cd = 0; for (const auto& w : T.W) if (w.cob && !w.rly) (w.dir > 0 ? cu : cd)++; const int mb = (int)(all.size() - lb.size()), ms = (int)(all.size() - ls.size());
        chk(!all.empty() && !lb.empty() && !ls.empty() && sub && mb >= 0 && ms >= 0 && mb <= cd && ms <= cu && cu + cd < (int)all.size(), "(2.16.0) a Rly's test line is the same whatever the colour: " + std::to_string(lb.size()) + ", " + std::to_string(ls.size()) + " of " + std::to_string(all.size()) + ", missing only Cobs that are no Rly (" + std::to_string(cd) + " down, " + std::to_string(cu) + " up)");
        swc::View vp = v; vp.b = 400; vp.textH = 14; vp.lastX = 1 << 20; vp.first = (int)T.B.size() - 400;
        auto tags = [&](const swc::View& vv) { int c = 0; for (const swc::Prim& p : swc::paneLayout(E, vv, &M.back(), &T)) if (p.k == 1 && (p.s.rfind("Cob", 0) == 0 || p.s == "Lvp")) ++c; return c; };
        swc::View vn = vp; vn.gate = [](long long, int) { return false; }; swc::View vy = vp; vy.gate = [](long long, int) { return true; };
        const int t0 = tags(vp), tn = tags(vn), ty = tags(vy);
        chk(t0 > 0 && ty == t0 && tn == 0, "the pane's Cob / Lvp tags: gate all = as before (" + std::to_string(t0) + "), none = none");
    }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
