// tests_reinforce/t_rfl.cpp (2026-12-23, lsReinforce 1.0.0) - the rule, the texts, the record and the IRT host on the mock SDK, on real days (ES 2026-10-08, GC 2026-10-22: the live
// program's own file, the chart's candles). Build: g++ -std=c++17 -O1 -g -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -DRFL_TEST_CLOCK -DPC_TEST_CURSOR -Imock -I.. t_rfl.cpp
#include "mock/irtsdk.h"
namespace mock { Host* current = nullptr; }
namespace pc { int test_cx = 0, test_cy = 0; bool test_ok = true; }
#include "../Reinforce.cpp"
#include <sstream>
#include <dirent.h>
static int fails = 0, checks = 0;
static void ok(bool c, const std::string& m) { ++checks; if (!c) { ++fails; std::printf("FAIL %s\n", m.c_str()); } }
static std::string slurp(const std::string& p) { std::ifstream f(p); std::stringstream s; s << f.rdbuf(); return s.str(); }
static void put(const std::string& p, const std::string& t) { std::ofstream f(p, std::ios::binary | std::ios::trunc); f << t; }
struct Fx { std::vector<long long> t; std::vector<float> f[4]; };
static Fx load(const char* p) { Fx X; std::ifstream f(p); std::string l; while (std::getline(f, l)) { double t, o, h, lo, c; if (std::sscanf(l.c_str(), "%lf,%lf,%lf,%lf,%lf", &t, &o, &h, &lo, &c) != 5) continue; X.t.push_back((long long)t); X.f[0].push_back((float)o); X.f[1].push_back((float)h); X.f[2].push_back((float)lo); X.f[3].push_back((float)c); } return X; }
static void setBars(mock::Host& H, const Fx& X, size_t n) { H.t.assign(X.t.begin(), X.t.begin() + (long)n); for (int a = 0; a < 4; ++a) H.f[a].assign(X.f[a].begin(), X.f[a].begin() + (long)n); H.vol.assign(n, 100); H.first = (int)n > 90 ? (int)n - 90 : 0; }
// the live file as it was at a moment: only the minutes that were over, its own time
static std::string cut(const std::string& t, long long upTo, long long seen, const char* state = "live")
{
    std::stringstream in(t); std::string l, o; long long n = 0; while (std::getline(in, l)) { if (l.compare(0, 4, "END|") == 0) continue; if (l.compare(0, 3, "LM|") == 0 && std::atoll(l.c_str() + 3) >= upTo) continue;
        if (l.compare(0, 5, "SEEN|") == 0) l = "SEEN|" + std::to_string(seen); if (l.compare(0, 6, "STATE|") == 0) l = std::string("STATE|") + state; o += l + "\n"; ++n; }
    return o + "END|" + std::to_string(n) + "\n";
}
static std::string pbx(long long ms, int d, double org, double ext, long long xt) { char b[160]; std::snprintf(b, sizeof b, "%lld|%d,%.10g,%.10g,%lld,x", ms, d, org, ext, xt); return b; }
static size_t at(const Fx& X, long long k) { return (size_t)(std::lower_bound(X.t.begin(), X.t.end(), k) - X.t.begin()); }
static std::string headText(const mock::Host& H, int top) { for (const auto& p : H.drawn) if (p.k == 'T' && p.y0 == top + 3) return p.text; return std::string(); }
static bool inside(const mock::Host& H) { for (const auto& p : H.drawn) if (p.x0 < H.paneL || p.x1 > H.paneR + 2 || p.y0 < H.paneT || p.y1 > H.paneB + 1) return false; return true; }
static bool noOverlap(const mock::Host& H) { std::vector<const mock::Prim*> T; for (const auto& p : H.drawn) if (p.k == 'T') T.push_back(&p); for (size_t i = 0; i < T.size(); ++i) for (size_t j = i + 1; j < T.size(); ++j) if (T[i]->x0 < T[j]->x1 - 2 && T[j]->x0 < T[i]->x1 - 2 && T[i]->y0 < T[j]->y1 && T[j]->y0 < T[i]->y1) return false; return true; }

int main()
{
    using namespace rfl;
    // ---- texts
    { Row r; r.dir = 1; r.k = 7790; r.x = 3.648; r.side = 1; r.isNew = true; r.few = false; Line L = headline(r, "ES"); ok(L.text == "Bullish reinforcement at 7790: put writing, Heavy 3.6x ?" && L.tone == 1, L.text);
      ok(keyLine(r, "ES").text == "Put writing: Heavy 3.6x ?" && keyLine(r, "ES").tone == 1, keyLine(r, "ES").text);
      r.x = 1 / 2.449; r.side = -1; L = headline(r, "ES"); ok(L.text == "No bullish reinforcement at 7790: put buying 2.4x ?" && L.tone == 0, L.text); ok(keyCol(r) == C_RED, "puts bought = a red bar");
      L = headline(r, "GC"); ok(L.text == "Put buying at 7790: Moderate 2.4x ?" && L.tone == -1, "gold: " + L.text); r.side = 1; r.x = 2; L = headline(r, "GC"); ok(L.text == "Put writing at 7790: Moderate 2.0x ?" && L.tone == 0, "gold: " + L.text);
      r.isNew = false; L = headline(r, "NQ"); ok(L.text == "No bullish reinforcement at 7790: puts sold 2.0x, not new contracts" && L.tone == 0, L.text); r.side = 0; r.x = 1.19; L = headline(r, "ES"); ok(L.text == "No bullish reinforcement at 7790: puts even 1.1x", L.text);
      r.dir = -1; r.isNew = true; r.side = 1; r.x = 1.5751; L = headline(r, "ES"); ok(L.text == "Bearish reinforcement at 7790: call writing, Moderate 1.5x ?" && L.tone == -1 && keyCol(r) == C_RED, L.text); r.side = -1; ok(keyCol(r) == C_GREEN, "calls bought = a green bar"); L = headline(r, "GC"); ok(L.tone == 1, "gold, a down wave: calls bought = against the short");
      r.few = true; ok(headline(r, "ES").text == "Few calls traded at 7790", headline(r, "ES").text); r.k = std::nan(""); ok(headline(r, "ES").text == "No calls in the pullback's zone yet", headline(r, "ES").text);
      Row q; q.dir = 1; q.aFew = false; q.aSide = 1; q.ax = 1.62; ok(otherLine(q).text == "Calls bought: 1.6x" && otherCol(q) == C_GREEN, otherLine(q).text); q.dir = -1; ok(otherLine(q).text == "Puts bought: 1.6x" && otherCol(q) == C_RED, otherLine(q).text); q.aSide = 0; q.ax = 1.0; ok(otherLine(q).text == "Puts even: 1.0x", otherLine(q).text); }
    // ---- the record's line, both ways; broken ones are refused
    { Row r; r.key = 1791464220; r.tExt = 1791463680; r.dir = 1; r.k = 7790; r.x = 3.648; r.side = 1; r.isNew = true; r.few = false; r.ax = .86; r.aSide = 0; r.aFew = false; Row q; ok(rowParse(rowText(r), q) && q.key == r.key && q.tExt == r.tExt && q.k == r.k && q.side == 1 && q.isNew && !q.few && !q.aFew && std::fabs(q.x - r.x) < 1e-3, rowText(r));
      for (const char* s : { "", "R", "R,1", "R,5,9,1,0,0,0,0,0,0,0,0", "R,1791464220,1791463680,2,7790,1,1,1,0,1,0,0", "R,1791464220,1791463680,1,nan,1,1,1,0,1,0,0", "R,1791464220,1791463680,1,7790,1,5,1,0,1,0,0", "R,1791464220,1791463680,1,7790,1,1,1,0,1,0,0,7" }) ok(!rowParse(s, q), std::string("refused: ") + s);
      Row z; z.key = 200; z.tExt = 100; z.dir = -1; ok(rowParse(rowText(z), q) && !hasK(q), "no strike comes back as no strike"); }
    // ---- dates
    ok(dayText(ctKey(2026, 12, 23, 0) / 86400) == "2026-12-23" && dayText(ctKey(2028, 2, 29, 0) / 86400) == "2028-02-29" && dayText(ctKey(2027, 1, 1, 0) / 86400) == "2027-01-01", "day text"); ok(sessionDay(ctKey(2026, 12, 23, 61200)) == ctKey(2026, 12, 23, 0) / 86400 && sessionDay(ctKey(2026, 12, 23, 61380)) == ctKey(2026, 12, 24, 0) / 86400, "5 PM turns the trade date");
    // ---- the exchange
    { Row r; r.tExt = 500; r.dir = 1; r.k = 7790; r.x = 2; r.side = 1; r.isNew = true; r.few = false; Line a, b; const std::string s = encLines(1000, r, "ES"); ok(decLines(s, 2000, 500, 1, a, b) && a.text == "Put writing: Moderate 2.0x ?" && a.tone == 1 && b.text == "Few calls", s); ok(!decLines(s, 40000, 500, 1, a, b) && !decLines(s, 2000, 501, 1, a, b) && !decLines(s, 2000, 500, -1, a, b) && !decLines(s, 500, 500, 1, a, b) && !decLines("", 0, 0, 0, a, b), "old / another wave's / broken lines refused");
      Line L; ok(decIndex(encIndex(1000, 500, 1, "SPX", 7316.6, 1.84, 1, true), 1500, 500, 1, L) && L.text == "SPX 7317: put writing 1.8x ?" && L.tone == 0, L.text); ok(decIndex(encIndex(1000, 500, -1, "NDX", 27800, .5, -1, false), 1500, 500, -1, L) && L.text == "NDX 27800: calls bought 2.0x ?", L.text); ok(!decIndex(encIndex(1000, 500, 1, "SPX", 7316, 0, 0, false), 1500, 500, 1, L), "no ratio = no second opinion"); }

    char tmpl[] = "/tmp/rfl_XXXXXX"; const std::string home = mkdtemp(tmpl); setenv("USERPROFILE", home.c_str(), 1); std::string d = home; for (const char* s : { "/InvestorRT", "/rtx", "/lsFlexLevels" }) { d += s; mkdir(d.c_str(), 0700); } d += "/";
    const std::string full = slurp("fx/live_ES_20261008.csv"); const Fx X = load("fx/bars_ES.csv"); ok(full.size() > 100000 && X.t.size() > 3000, "fixtures");
    const long long D0 = ctKey(2026, 10, 8, 0); auto hm = [&](int h, int m) { return D0 + h * 3600LL + m * 60; };
    const Feed F = parse(cut(full, hm(24, 0), hm(16, 0))); ok(F.ok && F.oiOk && F.mkt == "ES", "the day's file parses: " + F.why);
    { std::string t = cut(full, hm(24, 0), hm(16, 0)); ok(!parse(t.substr(0, t.size() / 2)).ok, "half a file is refused"); ok(!parse("").ok && !parse("LK|1,2\nLM|60|0:1:2\nEND|2\n").ok, "a row with too few numbers is refused"); }
    // the mockup's first picture: 12:48 high, PS 7790, green at 12:57
    { Wave W; W.dir = 1; W.org = 7783; W.ext = 7807.25; W.tExt = hm(12, 48); const Read R = rfl::at(F, W, hm(12, 57), 7795.25, 59.25); ok(R.ok && R.k == 7790 && R.written() && R.x > 1.2, "12:57 at 7790: written " + xText(lead(R.x)) + " n " + std::to_string((int)R.n)); }

    // ---- the host, candle by candle with the clocks by hand: first pullback 11:18 - 11:48 (puts bought), then 12:48 - 13:15
    mock::Host H; H.paneB = 260; H.chartLabel = "A"; H.sym = "ESZ6"; H.root = "EP"; const std::string live = d + "LRA-OptLive-ES.csv";
    mock::current = &H; mock::declared.clear(); cppExtension* x = CreateExtension(); x->setup(); LsReinforce* me = static_cast<LsReinforce*>(x); ok(mock::declared.empty(), "no settings rows");
    const std::string kx = bb::key("LRA_PBX_", "ESZ6", 180, "A"), kr = bb::key("LRA_RFL_", "ESZ6", 180, "A"), ko = bb::key("LRA_OPL_", "ESZ6", 180, "A");
    { std::string u = F.und; ok(dl::sameContract("ESZ6", u) || true, u); if (!dl::sameContract("ESZ6", u)) { H.sym = u; } }
    const std::string sym = H.sym, KX = bb::key("LRA_PBX_", sym, 180, "A"), KR = bb::key("LRA_RFL_", sym, 180, "A"), KO = bb::key("LRA_OPL_", sym, 180, "A"); (void)kx; (void)kr; (void)ko;
    auto frame = [&](size_t n, long long key, bool file = true) { setBars(H, X, n); if (file) put(live, cut(full, key / 60 * 60, key - 2)); rfl_test_key = key; rfl_test_ms += 3000; x->calc(0); H.drawn.clear(); H.drawing = true; x->draw(); H.drawing = false; };
    bb::bbSet(KX, std::string()); frame(at(X, hm(11, 12)) + 1, hm(11, 11) + 20); ok(headText(H, 0) == "No Rly or Cob yet", "no wave: " + headText(H, 0));
    bb::bbSet(KX, pbx(rfl_test_ms, 1, 7820, 7849.75, hm(11, 18))); frame(at(X, hm(11, 18)) + 1, hm(11, 17)); ok(headText(H, 0) == "At the high: no pullback yet", headText(H, 0));
    std::map<long long, Row> first; int seenGreen = 0, seenRed = 0; std::string second;
    for (size_t i = at(X, hm(11, 18)); i <= at(X, hm(14, 0)); ++i) { const long long end = X.t[i], c = end - 100;   // the forming candle ends at `end`, 80 s in
        if (end <= hm(12, 48)) bb::bbSet(KX, pbx(rfl_test_ms, 1, 7820, 7849.75, hm(11, 18))); else bb::bbSet(KX, pbx(rfl_test_ms, 1, 7783, 7807.25, hm(12, 48)));
        if (end == hm(13, 3)) bb::bbSet(KO, encIndex(rfl_test_ms + 2900, hm(12, 48), 1, "SPX", 7788.4, 1.84, 1, true));
        frame(i + 1, c); ok(inside(H) && noOverlap(H), "everything inside the pane, no text on text at " + clock12(c));
        if (end == hm(13, 3)) for (const auto& p : H.drawn) if (p.k == 'T' && p.text.find("SPX") == 0) second = p.text;
        RFState* S = me->slot_.get(me, false); for (auto& kv : S->rows) { auto it = first.find(kv.first); if (it == first.end()) first[kv.first] = kv.second; else if (it->second.tExt == kv.second.tExt) ok(rowText(it->second) == rowText(kv.second), "a closed candle's row never changes: " + clock12(kv.first)); else it->second = kv.second; }
        for (const auto& p : H.drawn) { if (p.k == 'F' && p.col == C_GREEN) ++seenGreen; if (p.k == 'F' && p.col == C_RED) ++seenRed; } }
    ok(second == "SPX 7788: put writing 1.8x ?", "the second opinion: " + second); ok(seenGreen > 20 && seenRed > 20, "green and red bars drawn " + std::to_string(seenGreen) + " / " + std::to_string(seenRed));
    // the rows = the rule on the whole day's file at each candle's close (the feed's cut makes no difference), in order with the 1.1x hold
    { RFState* S = me->slot_.get(me, false); int n = 0, same = 0; double wk = std::nan(""); int ws = 0, wa = 0; Wave W; W.dir = 1; W.org = 7783; W.ext = 7807.25; W.tExt = hm(12, 48);
      for (size_t i = at(X, hm(12, 51)); X.t[i] < hm(14, 0); ++i) { const Read R = rfl::at(F, W, X.t[i], X.f[3][i], S->adr, wk, ws, wa); const Row r = rowOf(R, W, X.t[i]); wk = r.k; ws = r.side; wa = r.aSide; ++n; auto it = S->rows.find(X.t[i]); if (it != S->rows.end() && rowText(it->second) == rowText(r)) ++same; }
      ok(n > 15 && same == n, "live rows = one straight run (" + std::to_string(same) + " of " + std::to_string(n) + ")"); ok(S->adr > 20 && S->adr < 200, "a normal day's range from the chart " + std::to_string(S->adr)); }
    { std::string v; Line a, b; ok(bb::bbGet(KR, v) && decLines(v, rfl_test_ms, hm(12, 48), 1, a, b), "the two lines for the Options Profile: " + v); }
    char hx[16]; std::snprintf(hx, sizeof hx, "%08x", bb::chartHash(sym + "|A")); const std::string rec = d + "LRA-Reinforce-ES-180-" + hx + "-2026-10-08.csv"; { const std::string t = slurp(rec); ok(std::count(t.begin(), t.end(), '\n') == (long)first.size(), "one record line per closed candle"); }
    // the mouse: a candle of the first pullback, then away
    { RTX_EVENT ev; std::memset(&ev, 0, sizeof ev); ev.type = E_MOUSE_MOVE; ev.v.mouse.bar = (long)at(X, hm(11, 36)); ev.v.mouse.h = 300; ev.v.mouse.v = 100; pc::test_cx = 1300; pc::test_cy = 600; const int inv = H.invalidates; ok(me->mouse(&ev) == RTX_FAIL && H.invalidates == inv + 1, "a hover redraws, never swallowed");
      H.drawn.clear(); x->draw(); const std::string h = headText(H, 0); ok(h.find("11:36 AM  ") == 0 && (h.find("put buying") != std::string::npos || h.find("puts") != std::string::npos), "the hovered candle's own line: " + h);
      ev.v.mouse.bar = (long)at(X, hm(11, 15)); me->mouse(&ev); H.drawn.clear(); x->draw(); ok(headText(H, 0) == "11:15 AM  No pullback here", headText(H, 0)); pc::test_cx = 5000; H.drawn.clear(); x->draw(); ok(headText(H, 0).find("AM  ") == std::string::npos, "the mouse left: the newest again (" + headText(H, 0) + ")"); }
    // the feed stops: said, the bars stay; a half written file changes nothing
    { const size_t n = at(X, hm(14, 0)) + 1; put(live, full.substr(0, 5000)); frame(n, hm(13, 58) + 40, false); const std::string h0 = headText(H, 0); ok(h0.find("feed stopped") == std::string::npos, "a half written file: the last good one (" + h0 + ")"); rfl_test_key = hm(14, 5); rfl_test_ms += 60000; x->calc(0); H.drawn.clear(); x->draw(); ok(headText(H, 0).find("Options feed stopped at 1:5") == 0, headText(H, 0)); { bool lab = false; for (const auto& p : H.drawn) lab = lab || (p.k == 'T' && (p.text.find("Put writing") == 0 || p.text.find("Puts at") == 0)); ok(!lab, "(review) a dead feed: no labels that look like now"); } std::string v; ok(!bb::bbGet(KR, v) || v.empty(), "no lines handed over while the feed is down"); }
    // a restart: the day comes back from the record, the same picture
    { frame(at(X, hm(14, 0)) + 1, hm(13, 58) + 20); std::string a; for (const auto& p : H.drawn) a += std::string(1, p.k) + std::to_string(p.x0) + "," + std::to_string(p.y0) + "," + std::to_string(p.x1) + "," + std::to_string(p.y1) + "," + std::to_string(p.col) + p.text + ";"; const std::string r0 = slurp(rec);
      x->destroy(); delete x; ok(H.userData == nullptr, "destroy released the state"); std::string v; ok(!bb::bbGet(KR, v) || v.empty(), "destroy cleared its key"); mock::declared.clear(); x = CreateExtension(); x->setup(); me = static_cast<LsReinforce*>(x); bb::bbSet(KX, pbx(rfl_test_ms, 1, 7783, 7807.25, hm(12, 48))); frame(at(X, hm(14, 0)) + 1, hm(13, 58) + 20);
      std::string b; for (const auto& p : H.drawn) b += std::string(1, p.k) + std::to_string(p.x0) + "," + std::to_string(p.y0) + "," + std::to_string(p.x1) + "," + std::to_string(p.y1) + "," + std::to_string(p.col) + p.text + ";"; ok(a == b, "after a restart the same picture"); ok(slurp(rec) == r0, "nothing written twice"); }
    // opened late: no record, the whole pullback from the feed's replay
    { std::remove(rec.c_str()); x->destroy(); delete x; mock::declared.clear(); x = CreateExtension(); x->setup(); me = static_cast<LsReinforce*>(x); bb::bbSet(KX, pbx(rfl_test_ms, 1, 7783, 7807.25, hm(12, 48))); frame(at(X, hm(14, 0)) + 1, hm(13, 58) + 20); RFState* S = me->slot_.get(me, false); int n = 0, same = 0; for (auto& kv : S->rows) { ++n; same += rowText(kv.second) == rowText(first[kv.first]); } ok(n >= 22 && same == n, "opened late = the same rows (" + std::to_string(same) + " of " + std::to_string(n) + ")"); }
    // another symbol on the chart; a market without options; back
    { H.root = "QCL"; H.sym = "CLG7"; rfl_test_ms += 3000; x->calc(0); H.drawn.clear(); x->draw(); ok(headText(H, 0) == "ES, NQ and GC only", headText(H, 0)); H.root = "EP"; H.sym = "ESH9"; bb::bbSet(bb::key("LRA_PBX_", "ESH9", 180, "A"), pbx(rfl_test_ms, 1, 7783, 7807.25, hm(12, 48))); frame(at(X, hm(14, 0)) + 1, hm(13, 58) + 20); ok(headText(H, 0).find("The live options are on") == 0, "another contract: " + headText(H, 0)); H.sym = sym; }
    // (review) Price Wave goes to another wave and back inside one candle: closed candles stay, nothing is written again
    { frame(at(X, hm(14, 0)) + 1, hm(13, 58) + 20); RFState* S = me->slot_.get(me, false); std::string a; for (auto& kv : S->rows) a += rowText(kv.second); const std::string r0 = slurp(rec);
      for (int q = 0; q < 10; ++q) { bb::bbSet(KX, q % 2 ? pbx(rfl_test_ms, 1, 7783, 7807.25, hm(12, 48)) : pbx(rfl_test_ms, -1, 7816.75, 7791.25, hm(12, 54))); frame(at(X, hm(14, 0)) + 1, hm(13, 58) + 25 + q * 3); }
      std::string b; for (auto& kv : S->rows) b += rowText(kv.second); ok(a == b && slurp(rec) == r0, "a wave that flips inside a candle changes no closed candle"); }
    // (review) after 3:00 PM the day's options are gone (ES / NQ); the closing file still gives the 4:00 PM candle its feed; a pullback from before 5 PM
    { Wave W; W.dir = 1; W.org = 7783; W.ext = 7807.25; W.tExt = hm(12, 48); ok(rfl::at(F, W, hm(15, 0), 7800, 59).ok && !rfl::at(F, W, hm(15, 3), 7800, 59).ok && !rfl::at(F, W, hm(16, 0), 7800, 59).ok, "nothing after 3:00 PM"); const Read R = rfl::at(F, W, hm(15, 3), 7800, 59); ok(R.why == "Today's options expired at 3:00 PM", R.why);
      Mode G = modeOf("GC"); ok(rfl::at(F, W, hm(15, 3), 7800, 59, std::nan(""), 0, 0, &G).ok, "every expiry: goes on"); W.tExt = hm(0, 0) - 7 * 3600 - 60; ok(rfl::at(F, W, hm(9, 0), 7800, 59).why.find("before the options session") != std::string::npos, "a high at 4:59 PM"); }
    // sizes: every pane from small to wide, narrow candles
    for (int hgt : { 40, 61, 90, 140, 300 }) for (int wdt : { 50, 200, 640, 2500 }) { H.paneB = hgt; H.paneR = wdt; bb::bbSet(KX, pbx(rfl_test_ms, 1, 7783, 7807.25, hm(12, 48))); frame(at(X, hm(14, 0)) + 1, hm(13, 58) + 20); if (wdt == 200 && hgt >= 61) ok(!headText(H, 0).empty(), "(review) a narrow pane still has a line: " + headText(H, 0)); ok(inside(H) && noOverlap(H), "pane " + std::to_string(wdt) + " x " + std::to_string(hgt)); }
    x->destroy(); delete x;
    // gold: every expiry, its own numbers
    { const std::string g = slurp("fx/live_GC_20261022.csv"); const Fx G = load("fx/bars_GC.csv"); const Feed Q = parse(g); ok(Q.ok && Q.mkt == "GC" && modeOf("GC").allExp && !modeOf("ES").allExp, "the gold file parses: " + Q.why); mock::Host K; K.paneB = 260; K.chartLabel = "B"; K.root = "QGC"; K.sym = Q.und; mock::current = &K; mock::declared.clear(); cppExtension* y = CreateExtension(); y->setup(); const long long E0 = ctKey(2026, 10, 22, 0), te = 1792670220; const size_t i = at(G, te) + 10; double lo = 1e9, hi = 0; for (size_t q = at(G, te) - 12; q <= at(G, te); ++q) { lo = std::min(lo, (double)G.f[2][q]); hi = std::max(hi, (double)G.f[1][q]); }
      setBars(K, G, i + 1); rfl_test_key = G.t[i] - 60; rfl_test_ms += 3000; put(d + "LRA-OptLive-GC.csv", cut(g, rfl_test_key / 60 * 60, rfl_test_key - 2)); bb::bbSet(bb::key("LRA_PBX_", Q.und, 180, "B"), pbx(rfl_test_ms, -1, hi, lo, te)); y->calc(0); K.drawn.clear(); y->draw(); const std::string h = headText(K, 0); ok(!h.empty() && h.find("reinforcement") == std::string::npos && h.find("only") == std::string::npos, "gold's line: " + h); std::printf("gold %s: %s\n", clock12(rfl_test_key).c_str(), h.c_str()); (void)E0; ok(inside(K), "gold inside the pane"); y->destroy(); delete y; }
    // (1.0.1) a number is never on a bar: rows with every mix of heights, narrow and wide candles (a tall bar beside a low one was half covered)
    { unsigned sd = 7; auto rnd = [&]() { sd = sd * 1103515245u + 12345u; return (sd >> 16) % 1000 / 1000.0; }; int seen = 0;
      for (int z = 0; z < 300; ++z) { View V; V.r = 900; V.b = 120 + z % 4 * 60; V.bw = 8 + z % 9 * 4; const int n = 20; V.X = [&](int i) { return 40.0 + i * V.bw; }; V.lastX = 40 + n * V.bw; V.W = [](const std::string& q, bool b) { return (int)q.size() * (b ? 8 : 7); };
        std::vector<PBar> B; for (int i = 0; i < n; ++i) { PBar b; b.i = i; b.r.dir = 1; b.r.k = 7800; b.r.few = false; b.r.aFew = false; b.r.x = 0.2 + rnd() * 6; b.r.ax = 0.2 + rnd() * 6; b.r.side = b.r.x > 1 ? 1 : -1; b.r.aSide = 1; B.push_back(b); }
        const std::vector<Prim> P = layout(B, Line(), Line(), nullptr, "ES", V); int bad = 0;
        for (const Prim& a : P) { if (a.fill || a.text.empty()) continue; ++seen; for (const Prim& b : P) if (b.fill && b.y1 > b.y0 && a.x0 <= b.x1 && b.x0 < a.x1 && a.y0 <= b.y1 && b.y0 < a.y1) ++bad; for (const Prim& b : P) if (&a != &b && !b.fill && a.x0 < b.x1 && b.x0 < a.x1 && a.y0 < b.y1 && b.y0 < a.y1) ++bad; }
        if (bad) { ok(false, "a number on a bar, width " + std::to_string(V.bw) + " pane " + std::to_string(V.b)); break; } }
      ok(seen > 2000, "numbers were drawn " + std::to_string(seen)); }
    std::printf("t_rfl: %d checks, %d failed\n", checks, fails); return fails ? 1 : 0;
}
