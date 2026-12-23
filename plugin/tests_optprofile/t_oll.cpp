// t_oll.cpp - OptLiveLogic.h 2.1.1: g++ -std=c++17 -O1 -g -fsanitize=address,undefined -Wall -Wextra -Werror -I.. t_oll.cpp
#include "OptLiveLogic.h"
#include <limits>
static int fails = 0, n = 0;
#define C(c, why) do { ++n; if (!(c)) { ++fails; std::printf("FAIL %d %s: %s\n", __LINE__, #c, why); } } while (0)
static const long long D0 = ovl::ctKey(2026, 12, 23, 0);
static long long at(int h, int m) { return D0 + h * 3600LL + m * 60; }
// strikes 7340 .. 7400 by 10. Each grid: puts traded, net puts, calls traded, net calls at every strike
struct Mk {
    std::string src = "SPX", rows, day = "2026-12-23"; int nk = 7;
    static std::string row(const char* tag, long long s, const std::string& d, const std::vector<int>& v) { std::string x = std::string(tag) + "|" + std::to_string(s) + "|" + d + "|"; for (size_t i = 0; i < v.size(); ++i) x += (i ? "," : "") + std::to_string(v[i]); return x + "\n"; }
    void add(long long t, std::vector<int> pv, std::vector<int> pn, std::vector<int> cv, std::vector<int> cn) { const long long s = t % 86400; rows += row("PZPV", s, day, pv) + row("PZPN", s, day, pn) + row("PZCV", s, day, cv) + row("PZCN", s, day, cn); }
    // before = the grid at the high, after = 1:20 PM; puts at 7350 and calls at 7390 get the given trades and market makers' change
    void pair(int V, int N, int cV = 0, int cN = 0) { add(at(12, 45), { 0, 5000, 0, 0, 0, 0, 0 }, { 0, -700, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 800, 0 }, { 0, 0, 0, 0, 0, 90, 0 });
        add(at(13, 20), { 0, 5000 + V, 0, 0, 0, 0, 0 }, { 0, -700 + N, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 800 + cV, 0 }, { 0, 0, 0, 0, 0, 90 + cN, 0 }); }
    std::string text() const { return "PZSRC|" + src + "|1.0092|48000|2026-12-23\nPZK|7340.00,7350.00,7360.00,7370.00,7380.00,7390.00,7400.00\n" + rows; }
    oll::Feed feed() const { return parse(text()); }
    static oll::Feed parse(const std::string& t) { oll::Feed F; size_t i = 0; while (i < t.size()) { size_t j = t.find('\n', i); if (j == std::string::npos) j = t.size(); const std::string ln = t.substr(i, j - i); if (oll::isRow(ln)) oll::parseLine(F, ln); i = j + 1; } return F; }
};
static oll::Read rd(const Mk& m, double grew = 17, double voi = 1.6, double was = NAN, int wasSide = 0, bool known = true, long long now = at(13, 22), int dir = 1, double k = 7350, double px = 7375, long long tExt = at(12, 48))
{ return oll::build(m.feed(), dir, k, known, grew, voi, tExt, px, 60, 0, now, was, wasSide); }
int main()
{
    {   // the example: 3,000 puts since the high, the market makers 1,000 longer = 2,000 sold v 1,000 bought
        Mk m; m.pair(3000, 1000, 5000, -850); const oll::Feed F = m.feed(); C(F.ok() && F.src == "SPX" && F.k.size() == 7 && F.g.size() == 2 && F.g[0].t == at(12, 45), "read back");
        const oll::Read r = rd(m); C(r.ok && r.side && r.isNew && r.written && r.t1 == 1 && r.n == 3000 && r.sold == 2000 && r.bought == 1000, "sold and bought"); C(r.l1 == "Put writing: Moderate 2.0x ?", r.l1.c_str());
        C(r.l1s.size() == 3 && r.l1s[1] == "Put writing: Mod 2.0x ?" && r.l1s[2] == "Put writing: 2.0x ?", "the shorter forms"); C(r.l2 == "Call buying: Light 1.4x ?" && r.t2 == 1 && r.aSide == 1 && r.an == 5000, r.l2.c_str()); C(r.why == "ok", r.why.c_str()); }
    {   // line 1's states
        auto one = [](int V, int N, double grew = 17, double voi = 1.6, double was = NAN) { Mk m; m.pair(V, N); return rd(m, grew, voi, was); };
        C(one(2200, 220).l1 == "Put writing: Light 1.2x ?", "1.2x"); C(one(2000, 110).l1 == "Puts building" && one(2000, 110).t1 == 0, "1.12x: building only"); C(one(2000, 110, 17, 1.6, 7350).written && !one(2000, 110, 17, 1.6, 7340).written && !one(2000, 80, 17, 1.6, 7350).written, "it stays down to 1.1x, for its own strike");
        C(one(2000, -1200).l1 == "Puts building" && one(2000, -1200).t1 == 0 && one(2000, -1200).side, "bought: white, not red"); C(one(999, 500).l1 == "Puts building" && one(1000, 500).written, "1,000 contracts"); C(one(3000, 1000, 1.9).l1 == "No new puts" && one(3000, 1000, 17, 1.0).l1 == "No new puts" && one(3000, 1000, 1.9).t1 == 0, "not new: no writing line, whatever was sold");
        C(one(3000, 2200).l1.find("Very Heavy 6.5x") != std::string::npos && one(3000, 1600).l1.find("Heavy 3.3x") != std::string::npos, "size words"); C(one(1000, 1500).l1 == "Puts building ?" && !one(1000, 1500).side && one(1000, 950).l1 == "Puts building ?", "nearly every trade one way: not believed"); C(one(1000, 890).l1 == "Put writing: Very Heavy 10x+ ?", one(1000, 890).l1.c_str()); }
    {   // a reading of the market makers' whole position can be 4% off: a change smaller than that says nothing
        auto big = [](int pos, int V, int N) { Mk m; m.add(at(12, 45), { 0, 5000, 0, 0, 0, 0, 0 }, { 0, pos, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, pos, 0 }); m.add(at(13, 20), { 0, 5000 + V, 0, 0, 0, 0, 0 }, { 0, pos + N, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, V, 0 }, { 0, 0, 0, 0, 0, pos - N, 0 }); return rd(m); };
        C(!big(9000, 2000, 300).written && big(9000, 2000, 300).l1 == "Puts building" && big(9000, 2000, 300).l2 == "Calls even", big(9000, 2000, 300).l2.c_str()); C(big(9000, 2000, 420).written && big(9000, 2000, 420).aSide == 1 && big(-9000, 2000, 420).written && big(3000, 2000, 300).written, "over it"); }
    {   // strikes that could not be read
        const std::string z = "0,0,0,0,0,0,0"; auto g = [&](long long t, const char* pv, const char* pn, const char* cv, const char* cn) { const std::string h = "|" + std::to_string(t % 86400) + "|2026-12-23|"; auto one = [&](const char* v, const char* w) { return v ? "0," + std::string(v) + ",0,0,0," + (w ? w : "0") + ",0" : z; };
            return "PZPV" + h + one(pv, nullptr) + "\nPZPN" + h + one(pn, nullptr) + "\nPZCV" + h + "0,0,0,0,0," + cv + ",0\nPZCN" + h + "0,0,0,0,0," + cn + ",0\n"; };
        Mk m; m.rows = g(at(12, 47), "5000", "-", "800", "90") + g(at(12, 55), "5200", "-", "900", "90") + g(at(13, 5), "5300", "-700", "2000", "-") + g(at(13, 20), "8300", "300", "5800", "-760"); const oll::Read r = rd(m);
        C(r.written && r.n == 3000 && r.sold == 2000 && r.bought == 1000 && r.l2 == "Call buying: Light 1.4x ?", "the puts from the first grid that could be read: trades and change over the same time");
        Mk h; h.rows = g(at(12, 47), "5000", "-", "800", "-") + g(at(13, 5), "9300", "-700", "2000", "5") + g(at(13, 20), "12300", "300", "5800", "-760"); C(rd(h).l1 == "Puts building ?" && rd(h).l2.empty(), "most of it traded before that: no side");
        Mk e; e.rows = g(at(12, 47), "5000", "-700", "800", "90") + g(at(13, 12), "8000", "300", "5000", "-600") + g(at(13, 20), "8100", "-", "5800", "-"); C(rd(e).written && rd(e).n == 3000 && rd(e).l2.empty(), "price ran away from it 8 minutes ago"); C(rd(e, 17, 1.6, NAN, 0, true, at(13, 26)).l1 == "Puts building ?", "14 minutes ago: old");
        Mk a; a.rows = g(at(12, 47), "5000", "-", "800", "-") + g(at(13, 20), "8100", "-", "5800", "-"); C(rd(a).l1 == "Puts building ?" && rd(a).l2.empty() && rd(a).ok, "never read"); }
    {   // the grid nearest to the high
        Mk m; for (int i = 0; i < 4; ++i) m.add(at(12, 44) + i * 300, { 0, i * 1000, 0, 0, 0, 0, 0 }, { 0, i * 300, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }); const oll::Feed F = m.feed();
        C(oll::baseAt(F, at(12, 45)) == 0 && oll::baseAt(F, at(12, 47)) == 1 && oll::baseAt(F, at(12, 53)) == 2 && oll::baseAt(F, at(12, 58)) == 2 && oll::baseAt(F, at(13, 20)) == 3, "never the newest one while there is an older one"); }
    {   // no Prism, old Prism, started late
        Mk m; C(rd(m).l1 == "Puts building ?" && rd(m).l2.empty() && rd(m).ok && rd(m).why == "no Prism rows", "none"); C(rd(m, 1).l1 == "No new puts" && rd(m, 17, 1.6, NAN, 0, false).ok == false, "nothing new / not known");
        m.pair(3000, 1000, 5000, -850); C(rd(m, 17, 1.6, NAN, 0, true, at(13, 32)).written && rd(m, 17, 1.6, NAN, 0, true, at(13, 33)).l1 == "Puts building ?" && rd(m, 17, 1.6, NAN, 0, true, at(13, 33)).l2.empty(), "12 minutes old");
        Mk q = m; q.src = "NDX"; C(rd(q, 17, 1.6, NAN, 0, true, at(13, 45)).written && !rd(q, 17, 1.6, NAN, 0, true, at(13, 46)).written, "NDX: 25 minutes"); C(!oll::fresh(m.feed(), at(13, 14)) && !oll::fresh(m.feed(), at(13, 22) + 86400), "from the future, another day");
        C(rd(m, 17, 1.6, NAN, 0, false).l1.empty() && rd(m, 17, 1.6, NAN, 0, false).l2 == "Call buying: Light 1.4x ?", "the growth is not known: line 2 alone"); C(rd(m, 17, 1.6, NAN, 0, true, at(13, 22), 1, NAN).l1.empty(), "no badge: no line 1");
        C(rd(m, 17, 1.6, NAN, 0, true, at(13, 22), 1, 7350, 7375, at(12, 25)).written && rd(m, 17, 1.6, NAN, 0, true, at(13, 22), 1, 7350, 7375, at(12, 15)).l1 == "Puts building ?", "a high 25 minutes before the first grid at most"); C(rd(m, 17, 1.6, NAN, 0, true, at(13, 22), 1, 7350, 7375, at(13, 20)).l1 == "Puts building ?", "no grid since the high yet");
        Mk o; o.add(at(8, 31), { 0, 9, 0, 0, 0, 0, 0 }, { 0, 5, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }); o.add(at(8, 50), { 0, 1909, 0, 0, 0, 0, 0 }, { 0, 305, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 });
        C(rd(o, 17, 1.6, NAN, 0, true, at(8, 52), 1, 7350, 7375, at(3, 0)).written && rd(o, 17, 1.6, NAN, 0, true, at(8, 52), 1, 7350, 7375, at(3, 0) - 86400).written, "an overnight high: since the open");
        Mk e; e.add(at(14, 30), { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }); e.add(at(14, 58), { 0, 900, 0, 0, 0, 0, 0 }, { 0, 300, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 });
        C(!rd(e, 17, 1.6, NAN, 0, true, at(14, 59), 1, 7350, 7375, at(14, 35)).written && rd(e, 17, 1.6, NAN, 0, true, at(20, 0), 1, 7350, 7375, at(14, 35)).l1 == "Puts building ?", "after the close: the day's options are gone"); }
    {   // line 2
        auto two = [](int V, int N, int was = 0, double px = 7375) { Mk m; m.pair(0, 0, V, N); return rd(m, 0, 0, NAN, was, true, at(13, 22), 1, 7350, px); };
        C(two(3000, 0).l2 == "Calls even 1.0x" && two(3000, 0).t2 == 0 && two(3000, -240).l2 == "Calls even 1.1x", two(3000, -240).l2.c_str()); C(two(3000, 600).l2 == "Call writing: Moderate 1.5x ?" && two(3000, 600).t2 == -1, two(3000, 600).l2.c_str()); C(two(1999, -900).l2 == "Few calls" && two(1999, -900).t2 == 0, "under 2,000"); C(two(3000, -240, 1).aSide == 1 && two(3000, 240, -1).aSide == -1 && two(3000, -240, -1).aSide == 0, "a side stays down to 1.1x");
        C(two(3000, -9000).l2.empty(), "impossible: nothing said"); C(two(3000, -600, 0, 7391).l2 == "Call buying: Moderate 1.5x ?" && two(3000, -600, 0, 7393).l2 == "Few calls" && two(3000, -600, 0, 7359).l2 == "Few calls" && two(3000, -600, 0, 7360).aSide == 1, "from price up to half a normal day (30 points)");
        Mk m; m.pair(0, 0, 3000, -600); C(oll::build(m.feed(), 1, 7350, true, 0, 0, at(12, 48), 7435, 60, 60, at(13, 22)).aSide == 1, "the contract offset moves the strikes"); C(oll::build(m.feed(), 1, 7350, true, 0, 0, at(12, 48), 7375, 0, 0, at(13, 22)).aSide == 1, "no normal range yet"); C(rd(m, 0, 0, NAN, 0, true, at(13, 22), 1, 7350, 7900).l2.empty(), "no strikes there at all"); }
    {   // a down wave: calls at the top, puts below
        Mk m; m.add(at(12, 45), { 0, 100, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 1000, 0 }, { 0, 0, 0, 0, 0, 0, 0 }); m.add(at(13, 20), { 0, 2100, 0, 0, 0, 0, 0 }, { 0, -800, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 4000, 0 }, { 0, 0, 0, 0, 0, 1500, 0 });
        const oll::Read r = rd(m, 20, 1.5, NAN, 0, true, at(13, 22), -1, 7390, 7372); C(r.l1 == "Call writing: Heavy 3.0x ?" && r.t1 == -1, r.l1.c_str()); C(r.l2 == "Put buying: Moderate 2.3x ?" && r.t2 == -1, r.l2.c_str());
        Mk w; w.add(at(12, 45), { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }); w.add(at(13, 20), { 0, 2000, 0, 0, 0, 0, 0 }, { 0, 1000, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 1000, 0 }, { 0, 0, 0, 0, 0, -10, 0 });
        C(rd(w, 20, 1.5, NAN, 0, true, at(13, 22), -1, 7390, 7372).l1 == "Calls building" && rd(w, 20, 1.5, NAN, 0, true, at(13, 22), -1, 7390, 7372).l2 == "Put writing: Heavy 3.0x ?" && rd(w, 20, 1.5, NAN, 0, true, at(13, 22), -1, 7390, 7372).t2 == 1, "puts sold under price in a down wave: green"); C(rd(w, 0, 0, NAN, 0, true, at(13, 22), -1, 7390, 7372).l1 == "No new calls", "none"); }
    {   Mk m; m.src = "NDX"; m.pair(60, 32, 100, -20); C(rd(m).written && rd(m).aSide == 1, "NDX: 50 at the strike, 100 above"); m.src = "SPX"; C(!rd(m).written && rd(m).l2 == "Few calls", "SPX needs more"); }
    {   // (2.1.1, review) after 3:00 PM the day's options are gone: a 2:59 grid says nothing at 3:01
        Mk m; m.pair(3000, 1000, 5000, -850); oll::Feed F = m.feed(); const long long t = F.g.back().t, d = t / 86400 * 86400; F.g.back().t = d + 53940; C(oll::fresh(F, d + 54000), "3:00:00"); C(!oll::fresh(F, d + 54060), "3:01 PM"); C(!oll::fresh(F, d + 54540), "3:09 PM"); }
    {   // (2.1.0) the dealers line: a down wave, market hours, the future's own gamma at most 30 minutes old
        auto g = [](const char* row, int dir, long long now, bool was = false, bool prism = false) { Mk m; if (prism) m.pair(3000, 1000, 5000, 850); oll::Feed F = Mk::parse(m.text() + row); return oll::build(F, dir, 7390, true, 5, 2, at(12, 48), 7372, 60, 0, now, NAN, 0, was); };
        const char* s = "PZG|48000|2026-12-23|-0.4500\n"; oll::Read r = g(s, -1, at(13, 22)); C(r.ok && r.l3 == "Dealers sell drops ?" && r.t3 == -1 && r.l1 == "Calls building ?", r.l3.c_str()); C(g(s, 1, at(13, 22)).l3.empty(), "an up wave: no line");
        C(g("PZG|48000|2026-12-23|-0.2000\n", -1, at(13, 22)).t3 == -1 && g("PZG|48000|2026-12-23|-0.1999\n", -1, at(13, 22)).l3 == "Dealers: no help" && g("PZG|48000|2026-12-23|-0.1999\n", -1, at(13, 22)).t3 == 0 && g("PZG|48000|2026-12-23|0.5\n", -1, at(13, 22)).l3 == "Dealers: no help", "-20%");
        C(g("PZG|48000|2026-12-23|-0.1700\n", -1, at(13, 22), true).t3 == -1 && g("PZG|48000|2026-12-23|-0.1600\n", -1, at(13, 22), true).t3 == 0, "it stays to -17%"); C(g(s, -1, at(13, 50)).t3 == -1 && g(s, -1, at(13, 51)).l3.empty() && g(s, -1, at(13, 22) + 86400).l3.empty(), "30 minutes old, another day");
        C(g("PZG|30000|2026-12-23|-0.4500\n", -1, at(8, 29)).l3.empty() && g("PZG|30000|2026-12-23|-0.4500\n", -1, at(8, 30)).t3 == -1 && g("PZG|53900|2026-12-23|-0.4500\n", -1, at(15, 0)).t3 == -1 && g("PZG|53900|2026-12-23|-0.4500\n", -1, at(15, 1)).l3.empty(), "market hours");
        C(g(s, -1, at(13, 22), false, true).l3 == "Dealers sell drops ?" && !g(s, -1, at(13, 22), false, true).l2.empty(), "with the other two"); for (const char* b : { "PZG|48000|2026-12-23|-1.2\n", "PZG|48000|2026-12-23|x\n", "PZG|48000|2026-12-23|\n", "PZG|99999|2026-12-23|-0.4\n", "PZG|48000|2026-13-23|-0.4\n", "PZG|\n", "PZG|48000|2026-12-23|-0.4,1\n", "PZG|48000|2026-12-23|nan\n" }) C(g(b, -1, at(13, 22)).l3.empty(), b);
        oll::Feed F = Mk::parse(std::string("PZQ|\nPZK|x\n") + s); C(F.bad && F.gam == -0.45, "a bad row beside it does not matter"); F.clear(); C(!std::isfinite(F.gam) && !F.bad, "cleared"); }
    {   // broken rows are never used
        Mk m; m.pair(3000, 1000); const std::string g = m.text(); C(Mk::parse(g).ok(), "good"); size_t full = 0;
        for (size_t cut = 0; cut < g.size(); ++cut) { const oll::Feed F = Mk::parse(g.substr(0, cut)); if (F.ok() && F.g.size() == 2) ++full; } C(full <= 1, "a cut file: at most the last number is short");
        auto bad = [&](const std::string& a, const std::string& b) { std::string s = g; const size_t i = s.find(a); if (i == std::string::npos) return false; s.replace(i, a.size(), b); return !Mk::parse(s).ok(); };
        C(bad("7340.00,", "7350.00,") && bad("7340.00", "x") && bad("PZK|", "PZQ|") && bad("PZPN|45900", "PZPN|45901") && bad("PZPN|45900", "PZPN|x") && bad("PZPV|48000", "PZPV|99999") && bad("PZPV|48000|2026-12-23", "PZPV|48000|2026-13-23") && bad("PZPV|48000|2026-12-23|0,", "PZPV|48000|2026-12-23|") && bad("PZPV|48000|2026-12-23|0,", "PZPV|48000|2026-12-23|--,") && bad("PZPV|48000", "PZPV|45000") && bad("PZCN|48000", "PZCV|48000"), "each breaks it");
        C(Mk::parse(g + "PZNEW|1|2\nPZ\nPZX\n").ok(), "rows of a later version are skipped"); C(!Mk::parse("").ok() && !Mk::parse("PZSRC|SPX").ok() && !Mk::parse("PZSRC|SPX\nPZK|1,2\n").ok(), "empty"); C(Mk::parse(g + "PZPV|49000|2026-12-23|1,1,1,1,1,1,1\n").ok() == false, "a set that is not complete");
        Mk z; for (int i = 0; i < 260; ++i) z.add(D0 + 30600 + i * 60, { 0, i, 0, 0, 0, 0, 0 }, { 0, i, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0 }); C(z.feed().ok() && z.feed().g.size() == oll::MAX_G && z.feed().g.back().pv[1] == 259, "bounded");
        const oll::Feed F = m.feed(); C(!oll::build(F, 0, 7350, true, 9, 2, at(12, 48), 7375, 60, 0, at(13, 22)).ok && !oll::build(F, 1, 7350, true, 9, 2, 0, 7375, 60, 0, at(13, 22)).ok && !oll::build(F, 1, 7350, true, 9, 2, at(12, 48), NAN, 60, 0, at(13, 22)).ok, "no wave, no price"); }
    {   // the normal range
        std::vector<oll::DayRange> D; for (int d = 0; d < 14; ++d) for (int b = 1; b <= 130; ++b) oll::addBar(D, D0 - d * 86400 + 30600 + b * 180, 100 + (b == 50 ? d + 1 : 0), 100); C(D.size() == 14 && std::fabs(oll::normalRange(D, D0 / 86400, 180) - 6.5) < 1e-9, "the middle of the last 10 finished days");
        C(oll::normalRange(D, D0 / 86400 - 10, 180) == 0, "3 days: none"); }
    C(std::string(oll::sizeWord(1.44)) == "Light" && std::string(oll::sizeWord(1.45)) == "Moderate" && std::string(oll::sizeWord(2.95)) == "Heavy" && std::string(oll::sizeWord(4)) == "Very Heavy" && oll::xText(1.449) == "1.4x" && oll::xText(120) == "10x+" && oll::xText(9.94) == "9.9x", "words");
    std::printf("t_oll: %d pass, %d fail\n", n - fails, fails); return fails ? 1 : 0;
}
