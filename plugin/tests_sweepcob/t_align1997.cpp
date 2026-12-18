#include <map>
// t_align1997.cpp - Price Wave 1.99.7 / CobBoxLogic 1.12.0 (Rassul 2026-12-15 17:10 CT "I think we first need alignment with the daily and the 3 hr",
// 17:28 "both the daily and the 3hr are both rotating up or down and have closes below the 3ma, so both will have to be red or both will have to be
// green", 17:30 "it is based on the last close"): swc::lastMaState = the colour ma3Layout draws at the last candle; swc::alBars / alignOf build
// the daily / 3-hour bars from 3-minute bars (bar END times) and read the colour at the last CLOSED daily / 3-hour candle (the forming one never
// counts); swc::decPwr; the Line's 10th field and the Align row of the RS box.
#include "../SweepCobLogic.h"
#include "../CobBoxLogic.h"
#include <chrono>
#include <cstdio>
#include <fstream>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static std::vector<swc::Bar> load(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
static int segState(const swc::Engine& T) {   // the colour of ma3Layout's last segment: +1 green, -1 red, 0 grey, 9 = none
    const int n = (int)T.B.size(); swc::View v; v.l = 0; v.t = 0; v.r = 20000; v.b = 1000; v.first = 0; v.last = n - 1; v.bw = 4; v.htf = true;
    v.X = [](int j) { return 10.0 + j * 4; }; v.Y = [](double p) { return 500.0 - p * 1e-3; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; };
    const std::vector<swc::Prim> L = swc::ma3Layout(T, v); if (L.empty() || L.back().x1 != (int)std::lround(v.X(n - 1))) return 9;
    return L.back().col == swc::C_UP ? 1 : L.back().col == swc::C_DN ? -1 : 0;
}
int main() {
    setenv("TZ", "UTC", 1);
    // ---- 1. lastMaState = the colour the chart draws at its last candle, for every prefix of his 3-hour and daily candles
    for (const char* f : { "htf_es3h_1215.txt", "d_es_1215.txt" }) {
        const std::vector<swc::Bar> B = load(f); const bool day = std::string(f)[0] == 'd'; int bad = 0, n = 0, g = 0, r = 0, gr = 0;
        swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, day ? 86400 : 10800);
        for (size_t i = 0; i < B.size(); ++i) { E.addBar(B[i]); if (i < 5) continue; const swc::Engine T = swc::liveView(E, nullptr); const int a = swc::lastMaState(T), b = segState(T);
            ++n; if (a != b) ++bad; (a > 0 ? g : a < 0 ? r : gr)++; }
        chk(bad == 0 && n > 70 && g > 5 && r > 5 && gr > 2, std::string(f) + ": the state = the drawn colour at the last candle on every prefix (" + std::to_string(n) + " prefixes, " + std::to_string(bad) + " differ; green " + std::to_string(g) + " red " + std::to_string(r) + " grey " + std::to_string(gr) + ")"); }
    { swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, 10800); chk(swc::lastMaState(E) == 0, "no candles: 0");
      const std::vector<swc::Bar> B = load("htf_es3h_1215.txt"); for (int i = 0; i < 3; ++i) E.addBar(B[(size_t)i]); chk(swc::lastMaState(swc::liveView(E, nullptr)) == 0, "3 candles (no MA segment yet): 0"); }
    // ---- 2. the daily / 3-hour bars from 3-minute bars (ES research bars Nov 24 10:00 - Dec 11 16:00, bar END times)
    const std::vector<swc::Bar> M = load("es3m_align_1211.txt"); chk(M.size() > 5000, "3-minute bars loaded: " + std::to_string(M.size()));
    std::vector<swc::Bar> HD, H3; swc::alBars(M, nullptr, 180, HD, H3);
    {   bool ends = true; for (const swc::Bar& b : H3) { const long long m = ((b.t % 86400) + 86400) % 86400 / 3600; if (!(m == 20 || m == 23 || m == 2 || m == 5 || m == 8 || m == 11 || m == 14 || m == 16) || b.t % 3600) ends = false; }
        chk(ends, "every 3-hour bar ends at 8 PM, 11 PM, 2, 5, 8, 11 AM, 2 or 4 PM (his 3-hour chart's candles)");
        bool dEnds = true; for (const swc::Bar& b : HD) if (((b.t % 86400) + 86400) % 86400 != 16 * 3600) dEnds = false; chk(dEnds, "every daily bar ends at 4 PM");
        chk(HD.front().t == 1795622400LL && HD.size() == 13, "the partial first session (from Nov 24 10 AM) left out: daily bars from Nov 25 (" + std::to_string(HD.size()) + ", first " + std::to_string(HD.front().t) + ")");
        chk(H3.front().t == 1795528800LL, "the partial first 3-hour bucket (Nov 24 8-11 AM, from 10 AM) left out: the first = 11 AM-2 PM (" + std::to_string(H3.front().t) + ")");
        // each bucket = the max / min / last of its own 3-minute bars (a naive recount)
        int bad = 0; for (const swc::Bar& h : H3) { double hi = -1e18, lo = 1e18, c = 0, o = 0; bool first = true; const long long a = h.t - ((((h.t % 86400) + 86400) % 86400) == 16 * 3600 ? 7200 : 10800);
            for (const swc::Bar& b : M) if (b.t > a && b.t <= h.t) { if (first) { o = b.o; first = false; } hi = std::max(hi, b.h); lo = std::min(lo, b.l); c = b.c; }
            if (first || hi != h.h || lo != h.l || c != h.c || o != h.o) ++bad; }
        chk(bad == 0, "each 3-hour bar = the open / high / low / close of its 3-minute bars (" + std::to_string(bad) + " differ of " + std::to_string(H3.size()) + ")");
        int badD = 0; for (const swc::Bar& h : HD) { double hi = -1e18, lo = 1e18, c = 0; bool any = false; for (const swc::Bar& b : M) if (b.t > h.t - 23 * 3600 && b.t <= h.t) { any = true; hi = std::max(hi, b.h); lo = std::min(lo, b.l); c = b.c; }
            if (!any || hi != h.h || lo != h.l || c != h.c) ++badD; }
        chk(badD == 0, "each daily bar = 5 PM - 4 PM of its 3-minute bars");
        // a bar ending exactly at a boundary belongs to the bucket it ends
        std::vector<swc::Bar> T2(3, M[0]); T2[0].t = 1795561200LL - 3 * 3600 + 180; T2[1].t = 1795561200LL; T2[2].t = 1795561200LL + 180;   // ends 8:03 PM, 11 PM, 11:03 PM
        std::vector<swc::Bar> a2, b2; swc::alBars(T2, nullptr, 180, a2, b2);
        chk(b2.size() == 2 && b2[0].t == 1795561200LL && b2[1].t == 1795561200LL + 10800, "3-minute bars ending 8:03 PM and 11 PM = the 8-11 PM bucket, 11:03 PM = the next");
    }
    // ---- 3. alignOf: the colour at the last CLOSED daily / 3-hour candle; the forming one never counts
    {   swc::AlignCache C; const std::vector<swc::Bar> W(M.begin(), M.end() - 1); const swc::Bar F = M.back();
        const swc::AlignOut a = swc::alignOf(W, &F, 180, "ES", 0.25, C);
        std::vector<swc::Bar> hd, h3; swc::alBars(W, &F, 180, hd, h3);
        auto ref = [](const std::vector<swc::Bar>& H, int spb) { swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, spb); for (size_t i = 0; i + 1 < H.size(); ++i) E.addBar(H[i]); return swc::lastMaState(swc::liveView(E, nullptr)); };
        chk(a.d == ref(hd, 86400) && a.h3 == ref(h3, 10800) && a.nD == (int)hd.size() - 1 && a.n3 == (int)h3.size() - 1, "= Price Wave's live view over the closed daily / 3-hour candles (d " + std::to_string(a.d) + ", 3h " + std::to_string(a.h3) + ")");
        // the forming 3-minute bar moved far: same answer (it is in the forming bucket)
        swc::Bar F2 = F; F2.h = F.h + 400; F2.c = F.c + 390; swc::Bar F3 = F; F3.l = F.l - 400; F3.c = F.c - 390;
        const swc::AlignOut b = swc::alignOf(W, &F2, 180, "ES", 0.25, C), c = swc::alignOf(W, &F3, 180, "ES", 0.25, C);
        chk(b.d == a.d && b.h3 == a.h3 && c.d == a.d && c.h3 == a.h3, "the last price (the forming candle) never changes it - 17:30 'it is based on the last close'");
        // without the forming bar: the last closed 3-minute bar's bucket is the forming one
        const swc::AlignOut e = swc::alignOf(M, nullptr, 180, "ES", 0.25, C); chk(e.nD == a.nD && e.n3 == a.n3, "no forming bar: the last bucket still the forming one");
        // a forming bar that opens the next 3-hour bucket: the previous bucket closes and counts
        swc::Bar N = F; N.t = h3.back().t + 3600 + 180; /* 5:03 PM: the next session */ const swc::AlignOut f = swc::alignOf(M, &N, 180, "ES", 0.25, C);
        chk(f.n3 == a.n3 + 1 && f.nD == a.nD + 1, "a candle in the next session closes the 2-4 PM candle and the day (" + std::to_string(f.n3) + ")");
        // the cache: the same closed candles -> no new walk; a changed closed candle -> a new walk
        const long long k3 = C.k3, kD = C.kD; swc::alignOf(M, &N, 180, "ES", 0.25, C); chk(C.k3 == k3 && C.kD == kD, "the same closed candles: walked once (cached)");
        std::vector<swc::Bar> W2 = M; W2[3000].h += 500; swc::alignOf(W2, &N, 180, "ES", 0.25, C); chk(C.k3 != k3 && C.kD != kD, "a closed candle changed (a replay): walked again");
        swc::alignOf(M, &N, 180, "NQ", 0.25, C); chk(C.mkt == "NQ", "another market: walked again");
        // timing: the 3-minute chart calls it once a second
        const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 50; ++i) { swc::Bar G = F; G.c += i * 0.25; swc::alignOf(W, &G, 180, "ES", 0.25, C); }
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 50;
        chk(ms < 5.0, "a cached call (" + std::to_string(M.size()) + " 3-minute bars): " + std::to_string(ms) + " ms");
        // the window the chart holds (5000 candles, about 10 days) = the full history here
        swc::AlignCache Cw; const std::vector<swc::Bar> Wn(W.end() - 5000, W.end()); const swc::AlignOut w = swc::alignOf(Wn, &F, 180, "ES", 0.25, Cw);
        chk(w.h3 == a.h3 && w.d == a.d, "the last 5000 candles: the same colours as all 17 days");
    }
    // ---- 4. bad input
    {   swc::AlignCache C; const swc::Bar F = M.back();
        chk(swc::alignOf(M, &F, 0, "ES", 0.25, C).d == 0 && swc::alignOf(M, &F, 7200, "ES", 0.25, C).h3 == 0, "bar size 0 / 2 h: no read");   // (2.0.4) a 3-hour chart reads (2.0.0: its own daily candles) - its 0 here was incidental
        chk(swc::alignOf(std::vector<swc::Bar>(), nullptr, 180, "ES", 0.25, C).nD == 0, "no bars: no read");
        std::vector<swc::Bar> X(M.begin(), M.begin() + 200); const swc::AlignOut s = swc::alignOf(X, nullptr, 180, "ES", 0.25, C); chk(s.d == 0 && s.h3 == 0, "200 candles (under 4 closed 3-hour bars): unknown");
        std::vector<swc::Bar> Y = M; Y[100].h = NAN; Y[200].c = 0; Y[300].l = Y[300].h + 5; std::vector<swc::Bar> h1, h2; swc::alBars(Y, nullptr, 180, h1, h2);
        bool fin = true; for (const swc::Bar& b : h2) if (!std::isfinite(b.h) || !(b.h >= b.l) || !(b.c > 0)) fin = false; chk(fin, "NaN / zero / crossed candles left out");
        swc::Bar Z = M.back(); Z.t = M.back().t; std::vector<swc::Bar> h4, h5; swc::alBars(M, &Z, 180, h4, h5); chk(h5.size() == H3.size(), "a forming bar with the last closed bar's time: no extra bucket");
    }
    // ---- 5. the post of the daily / 3-hour chart
    {   int d = 9;
        chk(swc::decPwr("100000|1|420", 100500, 600000, d) && d == 1, "\"<ms>|1|n\": green");
        chk(swc::decPwr("100000|-1|420", 100500, 600000, d) && d == -1, "red");
        chk(swc::decPwr("100000|0|420", 100500, 600000, d) && d == 0, "grey");
        chk(!swc::decPwr("100000|1|420", 800001, 600000, d) && d == 0, "older than 10 minutes: ignored");
        chk(!swc::decPwr("100000|1|420", 99999, 600000, d), "from the future (another clock): ignored");
        chk(!swc::decPwr("", 1, 600000, d) && !swc::decPwr("abc|1|2", 1, 600000, d) && !swc::decPwr("100|2|3", 100, 600000, d) && !swc::decPwr("100|1", 100, 600000, d) && !swc::decPwr("100|+1|3", 100, 600000, d), "garbled: ignored");
        chk(!swc::decPwr(std::string(70, '1'), 1, 600000, d), "too long: ignored");
    }
    // ---- 6. the market line's 10th field
    {   cbx::Line L; L.mkt = "ES"; L.now = 1797350000; L.sess = 1797289200; L.up = 12; L.dn = 8; L.hasRs = true; L.rs = 0.31; L.al.ok = true; L.al.d = 1; L.al.h3 = -1; L.al.m3 = 1;
        const std::string v = cbx::encode(5000, L); cbx::Line R;
        chk(cbx::decode("ES", v, 5000, R) && R.al.ok && R.al.d == 1 && R.al.h3 == -1 && R.al.m3 == 1 && R.hasRs && std::fabs(R.rs - 0.31) < 1e-9, "encode / decode: the Align read D,3H,3m and the RS (" + v + ")");
        L.al.d = 0; L.al.h3 = 0; L.al.m3 = -1; chk(cbx::decode("ES", cbx::encode(5000, L), 5000, R) && R.al.ok && R.al.d == 0 && R.al.h3 == 0 && R.al.m3 == -1, "grey / unknown and red");
        L.al.ok = false; chk(cbx::decode("ES", cbx::encode(5000, L), 5000, R) && !R.al.ok, "no read: \"-\"");
        const std::string old = v.substr(0, v.rfind('|')); chk(cbx::decode("ES", old, 5000, R) && !R.al.ok && R.hasRs, "a 9-field line (Price Wave 1.99.6): decoded, no Align read");
        for (const char* g : { "|1,2,1", "|1,1", "|1,1,1,1", "|x,1,1", "|", "|1,,1" }) chk(!cbx::decode("ES", old + g, 5000, R), std::string("garbled 10th field '") + g + "': rejected");
        chk(!cbx::decode("ES", v + "|1", 5000, R), "11 fields: rejected");
    }
    // ---- 7. the Align row: ON TOP of RS (18:01 "put align on top of RS , move the name of the marekt like ES from RS to Align and just have the 3 arrow
    // heads next to it with the time frame like D above the arrow head"), the name in the Align chip, D / 3H / 3m above the arrow heads
    {   const cbx::TextW tw = [](const std::string& s, bool b) { return (int)s.size() * (b ? 7 : 6) + 1; };
        auto mk = [](const char* m, bool ok, int d, int h, int m3) { cbx::RsChip c; c.pre = m; c.post = "+0.10"; c.dir = 1; c.fill = true; c.bg = cbx::RS_UP[0]; c.fg = cbx::C_WHITE; c.al.ok = ok; c.al.d = d; c.al.h3 = h; c.al.m3 = m3; return c; };
        std::vector<cbx::RsChip> rs = { mk("ES", true, 1, 1, 1), mk("NQ", true, -1, -1, 1), mk("CL", true, 1, -1, -1), mk("GC", true, 0, 1, 0), mk("HG", false, 0, 0, 0), mk("NG", true, 1, 1, -1), mk("6E", true, -1, 0, 1) };
        const int lineH = 15; const cbx::Layout A = cbx::rsLayout(rs, 0, 0, 2400, lineH, tw);
        chk(A.w > 0 && A.h == 2 + lineH + 2 + lineH + 2 + 2 * lineH + 3, "(CobBoxLogic 1.16.0, 2026-12-18 08:13 'combine SR and Signal to one line'; 1.13.0 form A) one chip row: a one-line Align + RS + Signal (" + std::to_string(A.h) + " px)");
        int hA = -1, hR = -1, hS = -1; for (const auto& i : A.items) if (i.k == 2) { if (i.s == "Trend") hA = i.y0; if (i.s == "RS") hR = i.y0; if (i.s == "Signal") hS = i.y0; }
        chk(hA >= 0 && hR > hA && hS > hR, "the Align row first (named \"Trend\", CobBoxLogic 1.14.0 - 04:51 \"say Trend instead of D 2H 3m\"), then RS, then Signal");
        const int yA = 2, yR = 2 + lineH + 2;
        auto inA = [&](const cbx::Item& i) { return i.y0 >= yA - 1 && i.y1 <= yA + lineH; };
        auto inR = [&](const cbx::Item& i) { return i.y0 >= yR && i.y1 <= yR + lineH; };
        int names = 0, rsNames = 0; for (const auto& i : A.items) for (const char* m : { "ES", "NQ", "CL", "GC", "HG", "NG", "6E" }) if (i.k == 1 && i.s == m) { if (inA(i)) ++names; if (inR(i)) ++rsNames; }
        chk(names == 7 && rsNames == 0, "the market names in the Align chips, none left in the RS chips");
        int up = 0, dn = 0, gOut = 0, rOut = 0, dash = 0, lab[3] = { 0, 0, 0 }; bool above = true;
        for (const auto& i : A.items) { if (!inA(i)) continue;
            if (i.k == 4) { if ((i.col == cbx::UP3[2] || i.col == cbx::UP3[0]) && i.dir > 0) ++up; else if ((i.col == cbx::DN3[2] || i.col == cbx::DN3[0]) && i.dir < 0) ++dn; }
            if (i.k == 0 && i.col == cbx::UP3[2]) ++gOut; if (i.k == 0 && i.col == cbx::DN3[2]) ++rOut;
            if (i.k == 1 && i.s == "-") ++dash;
            if (i.k == 2) { const int k = i.s == "D" ? 0 : i.s == "3H" ? 1 : i.s == "3m" ? 2 : -1; if (k >= 0) { ++lab[k];
                for (const auto& j : A.items) if (j.k == 4 && inA(j) && j.x0 < i.x1 && i.x0 < j.x1 && !(j.y0 >= i.y1 - 1)) above = false; } } }
        chk(up == 6 && dn == 4, "(CobBoxLogic 1.15.0, 09:56 \"arrow heads for the daily and the 3hr only\") arrow heads D + 3H: 6 green up, 4 red down (" + std::to_string(up) + " / " + std::to_string(dn) + ")");
        {   // (1.14.0, 04:46 / 04:47 "yes") market selection: D and 3H agree = white name + bright arrows; otherwise dimmed (grey name, darkest arrows)
            int bU = 0, bD = 0, dU = 0, dD = 0; std::map<std::string, unsigned> nameCol;
            for (const auto& i : A.items) { if (!inA(i)) continue; if (i.k == 4) { if (i.col == cbx::UP3[2]) ++bU; else if (i.col == cbx::DN3[2]) ++bD; else if (i.col == cbx::UP3[0]) ++dU; else if (i.col == cbx::DN3[0]) ++dD; }
                if (i.k == 1 && i.s.size() == 2 && i.s != "-") nameCol[i.s] = i.col; }
            chk(bU == 4 && bD == 2 && dU == 2 && dD == 2, "bright arrows for ES / NQ / NG (in sync), dark for CL / GC / 6E (" + std::to_string(bU) + " " + std::to_string(bD) + " " + std::to_string(dU) + " " + std::to_string(dD) + ")");
            chk(nameCol["ES"] == cbx::C_TXT && nameCol["NQ"] == cbx::C_TXT && nameCol["NG"] == cbx::C_TXT && nameCol["CL"] == cbx::C_DIM && nameCol["GC"] == cbx::C_DIM && nameCol["HG"] == cbx::C_DIM && nameCol["6E"] == cbx::C_DIM, "the names: white in sync, grey otherwise (no read too)"); }
        chk(gOut == 16 && rOut == 8, "outlined (2 px) where D and 3H agree: ES, NG green, NQ red (" + std::to_string(gOut) + " / " + std::to_string(rOut) + " fills)");
        chk(dash == 4 && lab[0] == 0 && lab[1] == 0 && lab[2] == 0, "grey / unknown = \"-\" (GC D, 6E 3H, HG both; no 3m slot); the time frames only in the row name (" + std::to_string(dash) + ")");
        (void)above;
        {   int wMax = 0; for (const auto& i : A.items) if (inA(i) && (i.k == 4 || i.k == 1)) wMax = std::max(wMax, i.y1 - i.y0); chk(wMax <= lineH, "the Align chip is one line"); }
        {   bool right = true; for (const auto& n : A.items) if (n.k == 1 && n.s == "ES" && inA(n)) for (const auto& j : A.items) if (j.k == 4 && inA(j) && j.x0 < n.x1 + 200 && j.x0 > n.x0 - 200 && j.x0 < n.x1 && j.y0 > n.y0 - lineH) right = right && j.x0 >= n.x1;
            chk(right, "the arrow heads right of the name"); }
        bool inside = true; for (const auto& i : A.items) if (i.k != 3 && (i.x0 < A.l || i.x1 > A.l + A.w || i.y0 < A.t - 1 || i.y1 > A.t + A.h)) inside = false; chk(inside, "everything inside the box");
        bool ov = false; std::vector<cbx::Item> T; for (const auto& i : A.items) if (i.k == 1 || i.k == 2 || i.k == 4) T.push_back(i);
        for (size_t a = 0; a < T.size(); ++a) for (size_t b = a + 1; b < T.size(); ++b) if (T[a].x0 < T[b].x1 && T[b].x0 < T[a].x1 && T[a].y0 < T[b].y1 - 1 && T[b].y0 < T[a].y1 - 1) ov = true;
        chk(!ov, "no text / arrow overlaps another (1 px text leading allowed)");
        {   int rsTxt = 0; for (const auto& i : A.items) if (inR(i) && i.k == 1 && i.s == "+0.10") ++rsTxt; chk(rsTxt == 7, "the RS chip keeps its arrow and value"); }
        // the 7 chips on a narrower chart: tighter chips, still one row
        const cbx::Layout N = cbx::rsLayout(rs, 0, 0, A.w - 20, lineH, tw); chk(N.h == A.h, "a little narrower: tighter chips, still one row");
        cbx::Line L; L.al.ok = true; L.al.d = -1; L.al.h3 = -1; L.al.m3 = 1; const cbx::RsChip c = cbx::rsChip("ES", &L, 1797350000); chk(c.none && c.al.ok && c.al.d == -1 && c.al.m3 == 1 && c.pre == "ES", "a market with no waves yet still shows its name and Align read");
    }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
