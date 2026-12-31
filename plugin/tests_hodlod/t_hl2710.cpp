// t_hl2710.cpp -- lsHodLod 2.71.0: the ADR section (Rassul 2026-12-30 17:29 - 17:45 CT, "ADR section mockup v4.html", "build", "can you adapt to different sessions too"), HodLodAdr.h.
// [1] the numbers on real candles of six markets in Asia, London and the Day against a separate calculation (expect.txt), [2] the clock: every session, a weekend, a holiday, [3] the kept sessions' file,
// [4] the box at every width: STOPS | EXP | ADR | DAYS | TIMES, nothing over anything else; the other sections exactly as without it.   argv[1] = the folder with bars_<MKT>.txt, keep_<MKT>.csv
#include "../HodLodLogic.h"
#include "../HodLodSettings.h"
#include "../HodLodLast5.h"
#include "../HodLodStops.h"
#include "../HodLodAdr.h"
#include "lib_widths.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
static int ok = 0, f = 0;
static void C(bool c, const std::string& m) { if (c) ++ok; else { ++f; if (f < 40) std::printf("FAIL %s\n", m.c_str()); } }
static std::string rd(const char* p) { std::ifstream i(p, std::ios::binary); std::stringstream s; s << i.rdbuf(); return s.str(); }
static bool has(const std::string& h, const std::string& n) { return h.find(n) != std::string::npos; }

struct It { int k, l, t, r, b; std::string s; unsigned col, fill; bool bold; int fs; int src; };   // src 0 = the box (hsb), 1 = Stops, 2 = the last days
struct Box { bool adr = false; bool ok = false; int l = 0, t = 0, r = 0, b = 0; bool stops = false, days = false; int nDays = 0; std::vector<It> v; std::string why, text; };
struct Scene { hadr::View a; double pv = 50; hl::View v; std::vector<l5::Day> d; stp::Out so; };

static double LASTBAR = 10;
// the host's steps (HodLod.cpp, the HOD / LOD box): measure the two columns, lay the box out, drop what does not fit, dock it left, draw the columns
static Box host(const Scene& S, int paneL, int paneR, int botY) {
    Box B; const int rBox = paneR - 4, cxC = (paneL + paneR) / 2;
    auto meas = [](const std::string& s, bool b) { return measureLib(s, 10, b); }; auto meas9 = [](const std::string& s, bool b) { return measureLib(s, l5::FS_BOX, b); };
    auto measSt = [](const std::string& s, bool b) { return measureLib(s, stp::FS, b); };
    const stp::Draw SD0 = stp::layout(S.so, measSt, 0, 100000, 0, 0, 1000000, true);
    const int stW = SD0.ok ? SD0.r - (SD0.l + stp::PX) : 0, stH = SD0.ok ? SD0.b - SD0.t + 2 : 0, extraW = SD0.ok ? stW + 2 : 0;
    int l5W = 0; if (!S.d.empty()) { const l5::Draw L0 = l5::layoutBox(S.d, meas9, 0, 0, 1000, 0); if (L0.ok) l5W = L0.r - L0.l + 1; }
    const int adW = S.a.ok ? hadr::width(S.a, S.pv, meas) : 0; bool adLaid = false; hsb::Draw HB; const int lastBar = (int)(paneR * LASTBAR);
    if (adW > 0) { HB = hsb::layout(S.v, meas, cxC, botY, paneL, rBox, extraW, stH, false, true, adW + 1 + l5W); adLaid = HB.ok;
        if (HB.ok && HB.r - HB.l > lastBar - paneL) { const hsb::Draw H2 = hsb::layout(S.v, meas, cxC, botY, paneL, rBox, extraW, stH, true, true, adW + 1 + l5W); if (H2.ok && H2.r - H2.l < HB.r - HB.l) HB = H2; } }
    if (!adLaid) HB = hsb::layout(S.v, meas, cxC, botY, paneL, rBox, extraW, stH, false, true, l5W);
    bool l5Laid = HB.ok && l5W > 0;
    if (!HB.ok && l5W > 0) HB = hsb::layout(S.v, meas, cxC, botY, paneL, rBox, extraW, stH, false, true);
    const bool colLaid = HB.ok && extraW > 0;
    if (!HB.ok && extraW > 0) HB = hsb::layout(S.v, meas, cxC, botY, paneL, rBox);
    if (HB.ok) { const int gap = HB.l - paneL; if (gap > 0) { for (hsb::Item& it : HB.items) { it.l -= gap; it.r -= gap; } HB.l -= gap; HB.r -= gap; } }
    B.ok = HB.ok; B.why = HB.why; B.l = HB.l; B.t = HB.t; B.r = HB.r; B.b = HB.b; B.text = HB.text; if (!HB.ok) return B;
    for (const hsb::Item& it : HB.items) B.v.push_back(It{ it.k, it.l, it.t, it.r, it.b, it.s, it.col, it.fill, it.bold, 10, 0 });
    if (colLaid && HB.r - HB.l > extraW) {
        const stp::Draw SD = stp::layout(S.so, measSt, HB.l + 6 - stp::PX, HB.b, HB.b - HB.t, HB.t, HB.l + 6 - stp::PX + stW + 1, true);
        if (SD.ok) { B.stops = true; for (const stp::Item& it : SD.items) B.v.push_back(It{ it.k, it.l, it.t, it.r, it.b, it.s, it.col, it.fill, it.bold, it.fs, 1 }); } }
    if (adLaid) { const int xA = HB.l + HB.daysX; hadr::Look K; K.txt = hsb::C_TXT; K.head = hsb::C_HEAD; K.gold = l5::C_AMBER; K.sep = hsb::C_SEPV; const hadr::Draw AD = hadr::layout(S.a, S.pv, meas, xA, HB.t, HB.b, adW, K); B.adr = AD.ok;
        for (const hadr::Item& it : AD.items) B.v.push_back(It{ it.k, it.l, it.t, it.r, it.b, it.s, it.col, 0, it.bold, 10, 3 });
        if (l5W > 0) B.v.push_back(It{ 2, xA + adW, HB.t + 4, xA + adW, HB.b - 4, "", hsb::C_SEPV, 0, false, 10, 0 }); }
    if (l5Laid) {
        const int xD = HB.l + HB.daysX + (adLaid ? adW + 1 : 0); const l5::Draw P5 = l5::layoutBox(S.d, meas9, xD, HB.t, HB.b, xD + l5W - 1);
        if (P5.ok) { B.days = true; B.nDays = P5.shown; for (const l5::Item& it : P5.items) B.v.push_back(It{ it.k, it.l, it.t, it.r, it.b, it.s, it.col, it.fill, it.bold, l5::FS_BOX, 2 }); } }
    return B;
}
static std::vector<l5::Day> rows(const std::vector<std::string>& R) {
    std::vector<l5::Day> d; for (const std::string& r : R) { std::vector<std::string> fs; std::stringstream ss(r); std::string x; while (std::getline(ss, x, ',')) fs.push_back(x); l5::Day q; if (l5::parseRow(fs, q)) d.push_back(q); } return d; }
static hl::SwCell sw(const char* n, int p, int r) { hl::SwCell c; c.name = n; c.pct = p; c.rnd = r; return c; }
static stp::Lvl lvl(const char* n) { stp::Lvl x; x.name = n; return x; }
static const int NS = 6;
static Scene scene(int k) {
    Scene S; hl::View& v = S.v; v.has = true;
    // 0 = his ES screenshot (Thu 12-24, 11:30 CT)
    v.side = 1; v.firstFinal = true; v.secondFinal = false; v.lodMod = 513; v.hodMod = 690; v.gapMed = 240;
    v.E[hl::K_1ST].s = "8:33 - 9:03"; v.E[hl::K_1ST].col = hsb::C_TXT; v.E[hl::K_1ST].s3 = "67%"; v.E[hl::K_1ST].col3 = hsb::C_TXT;
    v.A[hl::K_1ST].s = "8:33"; v.A[hl::K_1ST].col = hl::C_GREEN; v.A[hl::K_1ST].s2 = "LOD"; v.A[hl::K_1ST].col2 = hl::C_GREEN;
    v.A[hl::K_2ND].s = "HOD so far 11:30"; v.A[hl::K_2ND].col = hl::C_GREEN; v.A[hl::K_2ND].lv = { hl::LvSeg{ "ONH", hsb::C_TXT }, hl::LvSeg{ "G2", hsb::C_TXT } };
    v.tm2Ok = true; v.tm2Open = 510; { const int c[6] = { 0, 62, 78, 87, 94, 6 }; for (int i = 0; i < 6; i++) v.tm2Cum[i] = c[i]; }
    v.secOk = true; v.secOpen = 510; v.secK = 4; { const int m[4] = { 210, 270, 330, 360 }, p[4] = { 37, 53, 63, 74 }; for (int i = 0; i < 4; i++) { v.secMin[i] = m[i]; v.secPct[i] = p[i]; } } v.secLast = 26;
    v.sxHi = { sw("PHH", 43, 36), sw("ON3", 38, 36), sw("PDH", 15, 15), sw("PFH", 13, 13), sw("DPoc", 23, 19), sw("VAH", 19, 18) };
    v.sxLo = { sw("PHL", 36, 34), sw("ON3", 30, 30), sw("PDL", 7, 9), sw("PFL", 5, 7), sw("DPoc", 28, 18), sw("VAL", 8, 11) };
    S.d = rows({ "L5,2026-12-23,LOD,900,PFH,513,LonLO", "L5,2026-12-22,LOD,900,-,693,ONL", "L5,2026-12-21,HOD,513,ONH,675,LonLO", "L5,2026-12-18,LOD,690,-,516,DPoc", "L5,2026-12-17,LOD,900,-,513,-" });
    S.so.ok = true; S.so.restDn = { lvl("LLO"), lvl("ONL") }; S.so.runHi = { lvl("ONH"), lvl("PhrH") }; S.so.runLo = { lvl("PhrL") };
    if (k == 1) {   // GC 12-18: the HOD first, both called in, 3 times in the 2nd row
        v.side = 2; v.secondFinal = true; v.hodMod = 446; v.lodMod = 726; v.gapMed = 135; v.E[hl::K_1ST].s = "7:24 - 8:12"; v.A[hl::K_1ST].s = "7:26"; v.A[hl::K_1ST].s2 = "HOD"; v.A[hl::K_2ND].s = "12:06"; v.A[hl::K_2ND].s2 = "LOD"; v.A[hl::K_2ND].lv.clear();
        v.tm2Open = 440; v.secOpen = 440; v.secK = 2; v.secMin[1] = 280; v.secPct[0] = 57; v.secPct[1] = 82; v.secLast = 18;
        S.d = rows({ "L5,2026-12-18,LOD,726,PhrH,546,-", "L5,2026-12-17,LOD,747,-,549,LonLO", "L5,2026-12-16,HOD,513,-,639,-", "L5,2026-12-15,LOD,723,VAH,483,-", "L5,2026-12-14,HOD,477,-,681,-", "L5,2026-12-11,HOD,453,PhrH,558,-" }); }
    if (k == 2) { v.sxHi.clear(); v.sxLo.clear(); S.so = stp::Out(); }                    // no swept table, no Stops column
    if (k == 3) { v = hl::View(); S.d.resize(2); }                                        // an empty view ("-" / "?" cells), 2 days
    if (k == 4) S.d.clear();                                                             // no last days rows (or Show last 5 days off)
    if (k == 5) { S.d = rows({ "L5,2026-12-23,LOD,753,PhrH,693,AsiaLO", "L5,2026-12-22,LOD,752,DPoc,691,PhrL", "L5,2026-12-21,HOD,711,AsiaHI,675,DPoc", "L5,2026-12-18,LOD,690,LonHI,716,ONL", "L5,2026-12-17,LOD,900,VAH,713,VAL" });   // the widest cells
        S.so.restUp = { lvl("PDH"), lvl("PFH"), lvl("PWH") }; S.so.restDn = { lvl("PDL"), lvl("PFL"), lvl("PWL") }; S.so.runHi = { lvl("ONH"), lvl("LHI"), lvl("AHI") }; }
    return S;
}
// the box cut at its dividers: section name -> its items, relative to the section's left divider (or the box's left edge) and the box's top
struct Sec { std::string name; int l, r; std::multiset<std::string> items; };
static std::vector<Sec> sections(const Box& B) {
    std::vector<int> x = { B.l }; for (const It& i : B.v) if (i.src == 0 && i.k == 2 && i.l == i.r && i.t == B.t + 4 && i.b == B.b - 4) x.push_back(i.l);
    std::sort(x.begin(), x.end()); x.push_back(B.r);
    std::vector<Sec> o;
    for (size_t q = 0; q + 1 < x.size(); q++) { Sec s; s.l = x[q]; s.r = x[q + 1]; s.name = "?";
        for (const It& i : B.v) { if (i.src == 0 && i.k == 0) continue; if (i.src == 0 && i.k == 2 && i.l == i.r && i.t == B.t + 4 && i.b == B.b - 4) continue;
            const int m = (i.l + i.r) / 2; if (m < s.l || m >= s.r) continue;
            if (i.src == 1) s.name = "STOPS";
            else if (i.src == 2) s.name = "DAYS";
            else if (i.src == 3) s.name = "ADR";
            else if (i.s == "Exp.") s.name = "EXP";
            else if (i.s == "Hod / Lod Times") s.name = "TIMES";
            char b[200]; std::snprintf(b, sizeof b, "%d|%d,%d,%d,%d|%06X|%06X|%d|%d|%s", i.k, i.l - s.l, i.t - B.t, i.r - s.l, i.b - B.t, i.col, i.fill, (int)i.bold, i.fs, i.s.c_str()); s.items.insert(b); }
        o.push_back(s); }
    return o; }
static std::string order(const Box& B) { std::string o; if (!B.ok) return "none"; for (const Sec& s : sections(B)) o += (o.empty() ? "" : " | ") + s.name; return o; }
static std::string shown(const Box& B) { std::set<std::string> n; if (!B.ok) return "none"; for (const Sec& s : sections(B)) n.insert(s.name); std::string o; for (const std::string& x : n) o += (o.empty() ? "" : "+") + x; return o; }
static const int PL = 7, W0 = 200, W1 = 1700, STEP = 5;

static bool near(double a, double b, double e) { return std::fabs(a - b) <= e; }
static const long long DEC30 = 20817;
static long long at(long long day, int h, int m) { return day * 86400 + h * 3600 + m * 60; }
struct Mk { const char* n; double tick; };
static long long K3(long long day, int k) { return hadr::key(day, k); }
static std::vector<hcf::Bar> bars(const std::string& dir, const std::string& m, long long cutAt) { std::vector<hcf::Bar> B; std::ifstream in(dir + "/bars_" + m + ".txt"); long long e, h, l, c, o; while (in >> e >> h >> l >> c >> o) if (e <= cutAt) B.push_back(hcf::Bar{ e, h, l, c, o }); return B; }
static hadr::Days load(const std::string& dir, const std::string& m, double tick, hadr::Days& keep, hadr::Days& chart, long long now) {   // the host's pass: the kept file, the chart's closed candles, the two together
    const hl::Mkt& K = hl::MKTS[hl::mktIndex(m)]; chart = hadr::ofChart(bars(dir, m, now), 180, K.open, K.close, tick);
    keep.clear(); C(hadr::parse(rd((dir + "/keep_" + m + ".csv").c_str()), m, K.open, K.close, keep), m + ": the kept sessions are read"); hadr::merge(keep, chart, now, K.open, K.close, tick); hadr::Days all = keep; for (const auto& q : chart) hadr::over(all, q, tick); return all; }
static std::string said(const hadr::View& v, double pv) { std::string t = v.head + ": "; for (const hadr::Row& q : hadr::rows(v, pv, hadr::Look())) { t += q.name + " "; for (const hadr::Seg& g : q.v) t += g.s; t += " | "; } return t; }

int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "."; const Mk MK[6] = { { "ES", .25 }, { "NQ", .25 }, { "CL", .01 }, { "GC", .1 }, { "HG", .0005 }, { "EU", .00005 } };
    C(std::string(hl::HL_VERSION) == "2.71.0" && std::string(hlset::PLUGIN_VERSION) == hl::HL_VERSION && has(rd("../HodLod.cpp"), "p->setVersion(\"2.71.0\")") && std::string(hadr::VERSION) == "1.0.0", "lsHodLod 2.71.0 everywhere");
    // [1] Tue 10:00 PM (Asia), Wed 5:00 AM (London), Wed 4:50 PM (the Day), against the separate calculation
    std::map<std::string, hadr::View> V; { std::ifstream in(dir + "/expect.txt"); std::string ln; int n = 0; while (std::getline(in, ln)) { std::istringstream s(ln); std::string m, k; long long now; double r, u, fh, a, b; int n50; if (!(s >> m >> k >> now >> r >> u >> fh >> a >> b >> n50)) continue; ++n;
        double tick = 0; for (const Mk& q : MK) if (m == q.n) tick = q.tick; const hl::Mkt& K = hl::MKTS[hl::mktIndex(m)]; hadr::Days keep, ch; const hadr::Days all = load(dir, m, tick, keep, ch, now); const hadr::View v = hadr::compute(all, now, K.open, K.close); V[m + k] = v; const int kind = k == "A" ? 0 : k == "L" ? 1 : 2;
        C(v.ok && v.today && v.has && v.kind == kind && v.name == (kind == 2 ? "Today" : "So far") && v.head == (kind == 0 ? "Asia ADR" : kind == 1 ? "Lon ADR" : "Day ADR") && v.day == DEC30 && near(v.r * K.pv, r, .02) && near(v.used, u, 1e-4) && near(v.fh, fh, 1e-4) && near(v.a10 * K.pv, a, .02) && near(v.a50 * K.pv, b, .02) && near(v.q, a / b, 1e-4) && v.n10 == 10 && v.n50 == n50 && v.hourDone,
          m + " " + k + ": so far " + std::to_string(v.r * K.pv) + " used " + std::to_string(v.used) + " 1st hour " + std::to_string(v.fh) + " ADR 10 " + std::to_string(v.a10 * K.pv) + " ADR 50 " + std::to_string(v.a50 * K.pv) + " of " + std::to_string(v.n50));
        std::printf("  %s %s\n", m.c_str(), said(v, K.pv).c_str()); } C(n == 18, "six markets, three sessions"); }
    C(said(V["ESD"], 50) == "Day ADR: Today $5,075 107% | 1st hour 0.4x Quiet | ADR 10 $4,731 | ADR 50 $5,282 | 10 / 50 0.90x Normal | ", "ES reads as worked out: " + said(V["ESD"], 50));
    // [2] the clock, ES
    const int O = 510, Z = 900; struct Ck { int d, h, m; const char* head; const char* name; bool has, today; long long day; } CK[] = {
        { -1, 16, 59, "Day ADR", "Today", true, true, DEC30 - 1 }, { -1, 17, 0, "Asia ADR", "So far", false, true, DEC30 }, { -1, 17, 4, "Asia ADR", "So far", true, true, DEC30 }, { -1, 23, 59, "Asia ADR", "So far", true, true, DEC30 }, { 0, 0, 1, "Asia ADR", "So far", true, true, DEC30 }, { 0, 1, 59, "Asia ADR", "So far", true, true, DEC30 },
        { 0, 2, 0, "Lon ADR", "So far", false, true, DEC30 }, { 0, 2, 3, "Lon ADR", "So far", true, true, DEC30 }, { 0, 8, 29, "Lon ADR", "So far", true, true, DEC30 }, { 0, 8, 30, "Day ADR", "Today", false, true, DEC30 }, { 0, 8, 33, "Day ADR", "Today", true, true, DEC30 }, { 0, 15, 30, "Day ADR", "Today", true, true, DEC30 },
        { 2, 12, 0, "Day ADR", "Wed 30", true, false, DEC30 }, { 3, 12, 0, "Day ADR", "Wed 30", true, false, DEC30 }, { 4, 16, 59, "Day ADR", "Wed 30", true, false, DEC30 }, { 4, 17, 0, "Asia ADR", "So far", false, true, DEC30 + 5 } };
    for (const Ck& q : CK) { hadr::Days keep, ch; const long long now = at(DEC30 + q.d, q.h, q.m); const hadr::View v = hadr::compute(load(dir, "ES", .25, keep, ch, now), now, O, Z); char b[200]; std::snprintf(b, sizeof b, "day %+d %d:%02d: %s", q.d, q.h, q.m, said(v, 50).c_str());
        C(v.ok && v.head == q.head && v.name == q.name && v.has == q.has && v.today == q.today && v.day == q.day && v.n10 == 10 && v.n50 >= 40, b); if (!v.has) C(hadr::rows(v, 50, hadr::Look())[0].v[0].s == "-" && hadr::rows(v, 50, hadr::Look())[1].v[0].s == "-", std::string(b) + " (both -)"); }
    { hadr::Days keep, ch; hadr::Days all = load(dir, "ES", .25, keep, ch, at(DEC30, 9, 0)); hadr::View v = hadr::compute(all, at(DEC30, 9, 1), O, Z); C(v.has && !v.hourDone && v.r > 0 && v.r <= 17.75 && near(v.a10 * 50, 4731.25, .01) && !keep.count(K3(DEC30, 2)) && keep.count(K3(DEC30, 1)) && keep.count(K3(DEC30, 0)), "9:00 AM: the averages without today; Asia and London of today kept, the running Day not");
      C(hadr::rows(v, 50, hadr::Look())[1].v[1].s == " so far", "\"so far\" before the hour is over"); all = load(dir, "ES", .25, keep, ch, at(DEC30, 9, 30)); v = hadr::compute(all, at(DEC30, 9, 30), O, Z); C(v.hourDone && near(v.fh, .350964, 1e-4) && hadr::rows(v, 50, hadr::Look())[1].v.size() == 2, "9:30 AM: the hour is over, its word"); }
    { hadr::Days few; for (int i = 1; i <= 12; ++i) for (int k = 0; k < 3; ++k) { hadr::Ses d; d.r = 10 + k; d.f = 5; d.min = hadr::minutes(k, O, Z); few[K3(DEC30 - 16 + i, k)] = d; } hadr::View v = hadr::compute(few, at(DEC30 - 2, 7, 0), O, Z); C(v.ok && v.kind == 1 && v.a10 == 11 && !std::isfinite(v.a50) && !std::isfinite(v.q) && v.n50 == 12, "12 sessions: ADR 10 only, London's own"); C(hadr::rows(v, 50, hadr::Look())[3].v[0].s == "-" && hadr::rows(v, 50, hadr::Look())[4].v[0].s == "-", "ADR 50 - and 10 / 50 -");
      C(!hadr::compute(hadr::Days(), at(DEC30, 9, 0), O, Z).ok, "nothing known: no section"); }
    { std::vector<hcf::Bar> B = bars(dir, "ES", at(DEC30, 23, 0)); std::vector<hcf::Bar> H; for (const hcf::Bar& b : B) if (!(b.absEnd > at(DEC30 - 1, 18, 0) && b.absEnd <= at(DEC30, 0, 0))) H.push_back(b); const hadr::Days a = hadr::ofChart(B, 180, O, Z, .25), h = hadr::ofChart(H, 180, O, Z, .25);
      C(hadr::full(a.at(K3(DEC30, 0)), 0, O, Z) && !hadr::full(h.at(K3(DEC30, 0)), 0, O, Z) && hadr::full(h.at(K3(DEC30, 1)), 1, O, Z), "Asia with six hours missing is not whole, London is");
      std::vector<hcf::Bar> Q; int n = 0; for (const hcf::Bar& b : B) if (hcf::modOf(b.absEnd) > 1030 || hcf::modOf(b.absEnd) < 118) { if (++n % 3) Q.push_back(b); } else Q.push_back(b); const hadr::Days q = hadr::ofChart(Q, 180, O, Z, .25); C(hadr::full(q.at(K3(DEC30, 0)), 0, O, Z), "a quiet night (one candle in three without a trade) is still whole");
      C(a.begin()->first >= K3(hcf::tradeDayOf(B.front().absEnd), 0) && hadr::ofChart(std::vector<hcf::Bar>(), 180, O, Z, .25).empty() && hadr::ofChart(B, 0, O, Z, .25).empty() && hadr::ofChart(B, 180, O, Z, NAN).empty(), "no candles, no candle length, no tick: nothing");
      std::vector<hcf::Bar> T(B.begin() + 60, B.end()); const hadr::Days t = hadr::ofChart(T, 180, O, Z, .25); C(!t.count(K3(hcf::tradeDayOf(T.front().absEnd), 0)), "a session cut by the first loaded candle is left out"); }
    {   // the review's cases: a hole in the middle, a first hour with candles missing, a chart of the day session alone
      const std::vector<hcf::Bar> B = bars(dir, "ES", at(DEC30, 23, 0)); const auto cut = [&](long long a, long long z) { std::vector<hcf::Bar> H; for (const hcf::Bar& b : B) if (!(b.absEnd > a && b.absEnd <= z)) H.push_back(b); return H; };
      const hadr::Days a = hadr::ofChart(B, 180, O, Z, .25); const long long k = K3(DEC30, 2); hadr::Days keep, h = hadr::ofChart(cut(at(DEC30, 10, 0), at(DEC30, 12, 30)), 180, O, Z, .25); hadr::merge(keep, a, at(DEC30, 23, 0), O, Z, .25); const double r0 = keep[k].r;
      C(!hadr::full(h.at(k), 2, O, Z) && !hadr::merge(keep, h, at(DEC30, 23, 0), O, Z, .25) && keep[k].r == r0 && hadr::full(keep[k], 2, O, Z), "10:00 - 12:30 missing: not whole, the kept range stays"); keep.clear(); hadr::merge(keep, h, at(DEC30, 23, 0), O, Z, .25); C(hadr::merge(keep, a, at(DEC30, 23, 0), O, Z, .25) && keep[k].r == r0, "and is put right when the candles are there");
      C(hadr::full(hadr::ofChart(cut(at(DEC30, 10, 0), at(DEC30, 10, 27)), 180, O, Z, .25).at(k), 2, O, Z), "27 minutes without a candle: still whole"); C(!hadr::full(hadr::ofChart(cut(at(DEC30, 10, 0), at(DEC30, 10, 36)), 180, O, Z, .25).at(k), 2, O, Z) && !hadr::full(hadr::ofChart(cut(at(DEC30 - 1, 20, 0), at(DEC30 - 1, 20, 45)), 180, O, Z, .25).at(K3(DEC30, 0)), 0, O, Z), "36 minutes in the Day, 45 in Asia: not whole"); C(!hadr::full(hadr::ofChart(cut(at(DEC30, 8, 30), at(DEC30, 9, 6)), 180, O, Z, .25).at(k), 2, O, Z), "its first 36 minutes missing: not whole");
      h = hadr::ofChart(cut(at(DEC30, 8, 30), at(DEC30, 9, 15)), 180, O, Z, .25); C(h.at(k).f == 0 && h.at(k).r > 0, "8:30 - 9:15 missing: the first hour is not known"); hadr::Days all = h; for (int i = 1; i <= 60; ++i) all[K3(DEC30 - i, 2)] = a.at(k); hadr::View v = hadr::compute(all, at(DEC30, 10, 0), O, Z); C(v.has && !std::isfinite(v.fh) && hadr::rows(v, 50, hadr::Look())[1].v[0].s == "-", "1st hour -"); C(hadr::ofChart(cut(at(DEC30, 9, 12), at(DEC30, 9, 30)), 180, O, Z, .25).at(k).f == 0 && hadr::ofChart(bars(dir, "ES", at(DEC30, 9, 12)), 180, O, Z, .25).at(k).f > 0 && hadr::ofChart(cut(at(DEC30, 9, 6), at(DEC30, 9, 12)), 180, O, Z, .25).at(k).f > 0, "its end missing: not known; the hour still running, or 6 minutes missing: known");
      const std::vector<hcf::Bar> G = bars(dir, "GC", at(DEC30, 23, 0)); std::vector<hcf::Bar> D1; for (const hcf::Bar& b : G) if (hcf::modOf(b.absEnd) > 440 && hcf::modOf(b.absEnd) <= 750) D1.push_back(b); const hadr::Days g = hadr::ofChart(G, 180, 440, 750, .1), d = hadr::ofChart(D1, 180, 440, 750, .1); int n = 0; bool none = true; for (const auto& q : d) { ++n; if (q.second.half) none = false; } hadr::Days kg; hadr::merge(kg, g, at(DEC30, 23, 0), 440, 750, .1); const std::string t0 = hadr::text(kg, "GC", 440, 750, 2);
      C(n >= 8 && none && !hadr::merge(kg, d, at(DEC30, 23, 0), 440, 750, .1) && hadr::text(kg, "GC", 440, 750, 2) == t0 && kg[K3(DEC30 - 6, 2)].half, "a gold chart of 7:20 - 12:30 alone: no early closes made up, the file as it was (Dec 24 stays one)");
      hadr::Days one; one[K3(DEC30 - 1, 2)] = hadr::Ses(); C(!hadr::merge(kg, one, at(DEC30, 23, 0), 440, 750, .1), "a range of 0 is not kept"); }
    // [3] the file
    { hadr::Days keep, ch, b; const long long L = at(DEC30, 23, 0); load(dir, "GC", .1, keep, ch, L); C(keep.count(K3(DEC30 - 6, 2)) && keep[K3(DEC30 - 6, 2)].half && keep[K3(DEC30 - 6, 2)].min >= 300 && !keep[K3(DEC30 - 6, 1)].half && !keep[K3(DEC30 - 6, 0)].half, "gold's Dec 24: a whole day session, but an early close; its night counts"); const std::string t = hadr::text(keep, "GC", 440, 750, 2);
      C(hadr::parse(t, "GC", 440, 750, b) && b.size() == keep.size() && hadr::text(b, "GC", 440, 750, 2) == t, "written and read back the same"); C(!hadr::merge(b, ch, L, 440, 750, .1), "a second pass has nothing new to write");
      C(!hadr::parse(t, "CL", 440, 750, b) && b.empty() && !hadr::parse(t, "GC", 430, 750, b) && b.empty() && !hadr::parse("", "GC", 440, 750, b), "another market's file, other hours, an empty file: not taken");
      C(hadr::parse(t + "D,20261231,abc,1,310\nD,20261301,1,1,310\nD,2026123,1,1,3\nD,20261231,5,9,310\nD,20261231,5,2,310,x\nX,20261231,5,2,310\nD,20261231,5", "GC", 440, 750, b) && b.size() == keep.size(), "bad lines are left out");
      hadr::Days big; for (int i = 0; i < 200; ++i) for (int k = 0; k < 3; ++k) { hadr::Ses d; d.r = 1 + i; d.f = 1; d.min = 310; big[K3(DEC30 - 300 + i, k)] = d; } hadr::merge(big, hadr::Days(), L, 440, 750, .1); C(big.size() == 390 && big.begin()->first == K3(DEC30 - 230, 0) && hadr::text(big, "GC", 440, 750, 2).size() < 40000, "the newest 130 days are kept, well inside the 64 KB the plugin reads");
      hadr::Days part = keep; hadr::Ses d = part[K3(DEC30, 2)]; d.min = 60; hadr::Days c2; c2[K3(DEC30, 2)] = d; C(!hadr::merge(part, c2, L, 440, 750, .1) && part[K3(DEC30, 2)].min > 60, "a chart that holds less of it changes nothing"); part[K3(DEC30, 2)].min = 60; C(hadr::merge(part, ch, L, 440, 750, .1) && part[K3(DEC30, 2)].min > 300, "one that holds more puts it right"); }
    C(hadr::money(5074.6) == "$5,075" && hadr::money(349.9) == "$350" && hadr::money(1234567) == "$1,234,567" && hadr::money(NAN) == "-" && hadr::money(0) == "$0" && hadr::dayName(DEC30) == "Wed 30" && hadr::dayName(DEC30 + 6) == "Tue 5", "money and day names");
    { auto M = [](const std::string& s2, bool b2) { return measureLib(s2, 10, b2); }; const int wd = hadr::width(V["ESD"], 50, M); C(hadr::width(V["ESA"], 50, M) == wd && hadr::width(V["ESL"], 50, M) == wd && hadr::width(V["EUL"], 125000, M) == wd && wd < 170, "the same width in every session (" + std::to_string(wd) + ")"); }
    // [4] the box at every width, with each market's numbers
    std::map<std::string, int> seen; const char* MM[6] = { "ES", "NQ", "CL", "GC", "HG", "EU" };
    for (int ses = 0; ses < 3; ++ses) for (int k = 0; k < NS; k++) for (int lb = 0; lb < 2; ++lb) { LASTBAR = lb ? .5 : 10; Scene S = scene(k); const Scene N = S; S.a = V[std::string(MM[k]) + "ALD"[ses]]; S.pv = hl::MKTS[hl::mktIndex(MM[k])].pv;
        for (int w = W0; w <= W1; w += 1) { const Box B = host(S, PL, PL + w, 600), O = host(N, PL, PL + w, 600); const std::string at2 = "scene " + std::to_string(k) + ", pane " + std::to_string(w) + " px: "; seen[order(B)]++; C(B.ok == O.ok && B.stops == O.stops && (B.adr || B.days == O.days), at2 + "nothing else leaves the box because of it");
            if (!B.ok) continue;
            bool in = B.l == PL && B.r <= PL + w - 4 && B.b == 600 && B.b - B.t == O.b - O.t; std::string bad; for (const It& i : B.v) if ((std::min)(i.l, i.r) < B.l || (std::max)(i.l, i.r) > B.r || (std::min)(i.t, i.b) < B.t || (std::max)(i.t, i.b) > B.b) bad = i.s.empty() ? "a line / box" : i.s;
            C(in && bad.empty(), at2 + "inside, not taller (" + bad + ")");
            const std::vector<Sec> sc = sections(B); bad.clear(); for (const It& i : B.v) { if (i.k != 1 && !(i.k == 0 && i.src == 2)) continue; bool whole = false; for (const Sec& s : sc) if (i.l >= s.l + 4 && i.r <= s.r - 4) whole = true; if (!whole) bad = i.s; } C(bad.empty(), at2 + "a text on a divider: " + bad);
            for (size_t a = 0; a < B.v.size() && bad.empty(); a++) for (size_t b = a + 1; b < B.v.size(); b++) { const It& x = B.v[a]; const It& y = B.v[b]; if (x.k == 1 && y.k == 1 && x.l < y.r && y.l < x.r && x.t < y.b && y.t < x.b) { bad = x.s + " / " + y.s; break; } } C(bad.empty(), at2 + "texts overlap: " + bad);
            const std::string o = order(B); C(o.find('?') == std::string::npos && (!B.adr || has(o, "EXP | ADR")) && (!has(o, "DAYS") || has(o, "DAYS | TIMES")), at2 + "order " + o);
            if (B.adr && lb == 0 && O.days == B.days) { std::map<std::string, Sec> m1, m2; for (const Sec& s : sc) m1[s.name] = s; for (const Sec& s : sections(O)) m2[s.name] = s; bool same = true, tight = false; for (const auto& e : m2) if (m1[e.first].items != e.second.items || m1[e.first].r - m1[e.first].l != e.second.r - e.second.l) same = false; tight = (B.r - B.l) - (O.r - O.l) < m1["ADR"].r - m1["ADR"].l - 4;   /* it grew by less than the section: the gaps are the tight ones */ C(same || tight, at2 + "the other sections as without it (" + std::to_string(B.r - B.l) + " / " + std::to_string(O.r - O.l) + ")"); } } }
    for (const auto& e : seen) std::printf("  %5d widths: %s\n", e.second, e.first.c_str());
    C(seen["STOPS | EXP | ADR | DAYS | TIMES"] > 100 && seen["STOPS | EXP | DAYS | TIMES"], "wide: with it; no room for both: the box as before");
    { LASTBAR = 10; Scene S = scene(0); S.a = V["ESD"]; const Box B = host(S, 0, 1600, 125), O = host(scene(0), 0, 1600, 125); LASTBAR = .5; const Box T = host(S, 0, 1600, 125); std::printf("  box %d px, with the section %d, tighter gaps %d\n", O.r, B.r, T.r); C(B.adr && T.r < B.r, "tighter gaps when it would reach the profiles");
      if (argc > 2) { std::ofstream o(argv[2]); o << B.l << ' ' << B.t << ' ' << B.r << ' ' << B.b << "\n"; for (const It& i : B.v) o << i.k << '\t' << i.l << '\t' << i.t << '\t' << i.r << '\t' << i.b << '\t' << i.col << '\t' << i.fill << '\t' << (int)i.bold << '\t' << i.fs << '\t' << i.s << "\n"; } }
    std::printf("t_hl2710 (lsHodLod %s): %d passed, %d failed\n", hl::HL_VERSION, ok, f); return f ? 1 : 0;
}
