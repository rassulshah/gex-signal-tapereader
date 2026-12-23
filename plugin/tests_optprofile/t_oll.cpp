// t_oll.cpp - OptLiveLogic.h: g++ -std=c++17 -O1 -g -fsanitize=address,undefined -Wall -Wextra -Werror -I.. t_oll.cpp
#include "OptLiveLogic.h"
#include <limits>
static int fails = 0, n = 0;
#define C(c, why) do { ++n; if (!(c)) { ++fails; std::printf("FAIL %d %s: %s\n", __LINE__, #c, why); } } while (0)
static const long long D0 = 20809LL * 86400;   // 2026-12-22 (Central key)
static long long at(int h, int m) { return D0 + h * 3600LL + m * 60; }
// strikes 7340 .. 7400 by 10; high 7390 at 12:48, start 7340: the 38.2% is 7370.9
struct Mk { std::string rows; std::string op = "100,900,200,500,50,10,10", oc = "5,5,5,5,300,100,900"; std::string state = "live", und = "ESH7", mkt = "ES"; long long seen = at(13, 30);
    void add(long long t, const char* c) { rows += "LM|" + std::to_string(t) + "|" + c + "\n"; }
    std::string text() const { std::string s = "VERSION|options_live 1.0.0\nMKT|" + mkt + "\nSESS|2026-12-22\nSTATE|" + state + "\nSEEN|" + std::to_string(seen) + "\nUND|" + und + "\nPX|7375\nLEGS|1\nLK|7340,7350,7360,7370,7380,7390,7400\nLOP|5|" + op + "\nLOC|5|" + oc + "\n" + rows;
        long k = 0; for (char c : s) k += c == '\n'; return s + "END|" + std::to_string(k) + "\n"; } };
static oll::Read rd(const Mk& m, int dir = 1, double px = 7375, double was = NAN) { const oll::Feed F = oll::parse(m.text()); C(F.ok, F.why.c_str());
    return dir > 0 ? oll::build(F, 1, 7340, 7390, at(12, 48), px, 60, was) : oll::build(F, -1, 7400, 7350, at(12, 48), px, 60, was); }
int main()
{
    {   // the basic read: 7350 has the most puts (900 + 800 before the high); 300 new = 17%, 1,100 today = over its 900
        Mk m; m.add(at(9, 0), "1:800:0:9000:0:0:0:900:0"); m.add(at(12, 47), "1:0:0:500:0:0:0:50:0"); m.add(at(12, 48), "1:200:0:400:200:0:0:120:0;4:0:150:0:0:600:900:0:150"); m.add(at(13, 0), "1:100:0:400:190:0:0:80:0;5:0:100:0:0:200:300:0:90");
        const oll::Read r = rd(m); C(r.ok && r.k == 7350, "the strike with the most put interest"); C(std::fabs(r.sold - 80) < 1e-9 && std::fabs(r.bought - 39) < 1e-9 && r.n == 200, "only since the high, the high's own candle left out");
        C(std::fabs(r.share - 300.0 / 1700) < 1e-9 && std::fabs(r.voi - 1100.0 / 900) < 1e-9, "growth and volume v open interest"); C(r.written && r.t1 == 1 && r.l1 == "Put writing 7350: Moderate 2.0x ?", r.l1.c_str());
        C(r.l1s.size() == 3 && r.l1s[1] == "Put writing 7350: Mod 2.0x ?" && r.l1s[2] == "Put writing 7350: 2.0x ?", "the shorter forms"); C(r.aSide == 1 && r.t2 == 1 && r.l2 == "Call buying: Moderate 1.5x ?" && r.an == 240, r.l2.c_str());
        C(rd(m, 1, 7345).k == 7340 && rd(m, 1, 7345).l1 == "No new puts", "price under it: the next one down, nothing new there"); C(rd(m, 1, 7339).l1 == "No new puts" && !std::isfinite(rd(m, 1, 7339).k), "price under the whole wave: no strike"); }
    {   // states of line 1
        auto one = [](int sold, int bought, int cts, int vol, double was = NAN) { Mk m; m.add(at(9, 0), "1:900:0:0:0:0:0:0:0"); char b[80]; std::snprintf(b, sizeof b, "1:%d:0:%d:%d:0:0:%d:0", vol, sold * 10, bought * 10, cts); m.add(at(13, 0), b); return rd(m, 1, 7375, was); };
        C(one(59, 49, 200, 200).l1 == "Put writing 7350: Light 1.2x ?", "1.2x"); C(one(56, 49, 200, 200).l1 == "Puts building 7350" && one(56, 49, 200, 200).t1 == 0, "1.14x: building only"); C(one(56, 49, 200, 200, 7350).written && one(56, 49, 200, 200, 7350).l1 == "Put writing 7350: Light 1.1x ?", "it stays down to 1.1x");
        C(!one(56, 49, 200, 200, 7340).written && !one(53, 49, 200, 200, 7350).written, "another strike's state does not count; under 1.1x it goes"); C(one(90, 20, 99, 200).l1 == "Puts building 7350", "under 100 contracts: no side"); C(one(90, 20, 200, 30).l1 == "No new puts", "under 2% new");
        C(one(20, 90, 200, 200).l1 == "Puts building 7350" && one(20, 90, 200, 200).t1 == 0, "bought: white, not red (it held 55%)"); C(one(200, 30, 400, 400).l1.find("Very Heavy 6.5x") != std::string::npos && one(200, 30, 400, 400).l1s[1] == "Put writing 7350: V Heavy 6.5x ?", "very heavy");
        Mk q; q.add(at(9, 0), "1:500:0:0:0:0:0:0:0"); q.add(at(13, 0), "1:300:0:900:100:0:0:200:0"); C(rd(q).l1 == "No new puts" && rd(q).voi < 1, "today's volume under the open interest"); }
    {   // line 2
        auto two = [](int sold, int bought, int cts, int vol) { Mk m; m.add(at(9, 0), "0:1:0:0:0:0:0:0:0"); char b[80]; std::snprintf(b, sizeof b, "4:0:%d:0:0:%d:%d:0:%d", vol, sold * 10, bought * 10, cts); m.add(at(13, 0), b); return rd(m); };
        C(two(100, 100, 300, 300).l2 == "Calls even 1.0x" && two(100, 100, 300, 300).t2 == 0, "even"); C(two(110, 100, 300, 300).l2 == "Calls even 1.0x" && two(1100, 1000, 3000, 300).l2 == "Calls even 1.0x" && two(118, 100, 300, 300).l2 == "Calls even 1.1x", "the bigger side's number, rounded down");
        {   Mk m; m.add(at(9, 0), "0:1:0:0:0:0:0:0:0"); m.add(at(13, 0), "4:0:900:0:0:1000:1150:0:300"); const oll::Feed F = oll::parse(m.text()); auto s = [&](int w) { return oll::build(F, 1, 7340, 7390, at(12, 48), 7375, 60, NAN, w).aSide; }; C(s(0) == 0 && s(1) == 1 && s(-1) == 0, "1.15x: stays bought, never starts"); } C(two(300, 100, 400, 5000).l2 == "Call writing: Heavy 3.0x ?", two(300, 100, 400, 5000).l2.c_str());
        C(two(300, 100, 400, 5000).t2 == -1 && two(300, 100, 400, 300).l2.find("Call selling: ") == 0, "volume over / under the open interest above: writing / selling"); C(two(100, 300, 199, 300).l2 == "Few calls", "under 200 contracts");
        Mk f; f.add(at(9, 0), "0:1:0:0:0:0:0:0:0"); f.add(at(13, 0), "3:0:900:0:0:9000:0:0:900;6:0:500:0:0:0:3000:0:500"); C(rd(f, 1, 7375).l2.find("Call buying: Very Heavy") == 0, "7370 is under price: not a call above it"); C(oll::build(oll::parse(f.text()), 1, 7340, 7390, at(12, 48), 7375, 40).l2 == "Few calls", "7400 is more than half a day away"); }
    {   // a down wave: calls written at the top, puts below
        Mk m; m.op = "5,5,300,10,10,10,10"; m.oc = "5,5,5,5,300,900,100"; m.add(at(9, 0), "5:0:1000:0:0:0:0:0:0"); m.add(at(13, 0), "5:0:200:0:0:900:300:0:200;2:400:0:200:900:0:0:300:0");
        const oll::Read r = rd(m, -1, 7372); C(r.k == 7390 && r.l1 == "Call writing 7390: Moderate 2.9x ?" && r.t1 == -1, r.l1.c_str()); C(r.l2 == "Put buying: Very Heavy 4.3x ?" && r.t2 == -1, r.l2.c_str());
        Mk e = m; e.rows.clear(); e.add(at(9, 0), "5:0:1000:0:0:0:0:0:0"); e.add(at(13, 0), "5:0:200:0:0:300:300:0:200;2:400:0:900:100:0:0:300:0"); C(rd(e, -1, 7372).l1 == "Calls building 7390" && rd(e, -1, 7372).l2.find("Put writing: ") == 0 && rd(e, -1, 7372).t2 == 1, "puts written under a down wave: green"); }
    {   // NQ needs fewer contracts
        Mk m; m.mkt = "NQ"; m.und = "NQH7"; m.add(at(9, 0), "1:900:0:0:0:0:0:0:0"); m.add(at(13, 0), "1:200:0:200:50:0:0:30:0;4:0:60:0:0:100:300:0:60"); C(rd(m).written && rd(m).aSide == 1, "NQ: 30 at the strike, 60 on the other side"); m.mkt = "ES"; C(!rd(m).written && rd(m).l2 == "Few calls", "not in ES"); }
    {   // broken files are never used
        Mk m; m.add(at(9, 0), "1:1:0:0:0:0:0:0:0"); const std::string g = m.text(); C(oll::parse(g).ok, "good");
        for (size_t cut = 0; cut < g.size(); ++cut) if (oll::parse(g.substr(0, cut)).ok && cut < g.size() - 1) { C(false, "a cut file was used"); break; }
        auto bad = [&](const std::string& a, const std::string& b) { std::string s = g; const size_t i = s.find(a); if (i == std::string::npos) return false; s.replace(i, a.size(), b); return !oll::parse(s).ok; };
        C(bad("LK|7340,7350", "LK|7350,7350") && bad("LK|7340", "LK|x"), "strikes"); C(bad("|1:1:0", "|9:1:0") && bad("|1:1:0", "|-1:1:0") && bad("|1:1:0", "|1:-4:0") && bad("|1:1:0", "|1:1") && bad("|1:1:0", "|1:99999999999999:0") && bad("|1:1:0", "|1:1.5:0"), "cells"); C(bad("END|12", "END|11") && bad("LOP|5|100", "LOP|5|100,1") && bad("LOP|5|100", "LOP|5|-1") && bad("PX|7375", "PX|nan"), "rows");
        C(!oll::parse(g + "X\n").ok && !oll::parse("").ok && oll::parse("").why == "no live file", "text after the end, empty"); std::string cr; for (char c : g) { if (c == '\n') cr += '\r'; cr += c; } C(oll::parse(cr).ok, "CRLF");
        Mk o = m; o.add(at(9, 0), "1:1:0:0:0:0:0:0:0"); C(!oll::parse(o.text()).ok, "the same minute twice"); Mk z = m; z.op = "0,0,0,0,0,0,0"; z.oc = z.op; C(oll::parse(z.text()).ok && !oll::parse(z.text()).oiOk, "no open interest"); C(!oll::build(oll::parse(z.text()), 1, 7340, 7390, at(12, 48), 7375, 60).ok, "then no read");
        const oll::Feed F = oll::parse(g); C(!oll::build(F, 0, 7340, 7390, at(12, 48), 7375, 60).ok && !oll::build(F, 1, 7390, 7340, at(12, 48), 7375, 60).ok && !oll::build(F, 1, 7340, 7390, 0, 7375, 60).ok && !oll::build(F, 1, NAN, 7390, at(12, 48), 7375, 60).ok, "no wave");
        C(!oll::build(F, 1, 7340, 7390, at(8, 0), 7375, 60).ok, "the high was before the feed's first minute"); C(oll::build(F, 1, 7340, 7390, at(12, 48), 7375, 0).ok, "no normal range yet: 0.45% of price"); }
    {   // old or closed
        Mk m; m.add(at(9, 0), "1:1:0:0:0:0:0:0:0"); oll::Feed F = oll::parse(m.text()); const long long s = m.seen; C(oll::fresh(F, s + 75) && !oll::fresh(F, s + 76) && oll::fresh(F, s - 200) && !oll::fresh(F, s - 400), "75 seconds");
        F.state = "closed"; F.seen = at(16, 0); C(oll::fresh(F, at(16, 30)) && oll::fresh(F, at(17, 1)) && !oll::fresh(F, at(17, 5)) && !oll::fresh(F, at(16, 30) + 86400), "the hour 4 - 5 PM"); F.seen = D0 + 3 * 86400 + 57600; C(oll::fresh(F, F.seen + 86400) && oll::fresh(F, F.seen + 2 * 86400) && !oll::fresh(F, F.seen + 2 * 86400 + 7200) && !oll::fresh(F, F.seen + 5 * 86400), "Friday's close through the weekend");
        F.state = "loading"; C(!oll::fresh(F, F.seen), "any other state"); }
    {   // the normal range
        std::vector<oll::DayRange> D; for (int d = 0; d < 14; ++d) for (int b = 1; b <= 130; ++b) oll::addBar(D, D0 - d * 86400 + 30600 + b * 180, 100 + (b == 50 ? d + 1 : 0), 100); C(D.size() == 14 && std::fabs(oll::normalRange(D, D0 / 86400, 180) - 6.5) < 1e-9, "the 10 days before today: 2 .. 11, middle 6.5");
        C(oll::normalRange(D, D0 / 86400 - 10, 180) == 0, "3 days: none"); D.clear(); for (int d = 0; d < 6; ++d) for (int b = 1; b <= (d == 2 ? 20 : 130); ++b) oll::addBar(D, D0 - d * 86400 + 30600 + b * 180, 100 + d, 100); C(std::fabs(oll::normalRange(D, D0 / 86400, 180) - 3.5) < 1e-9, "a short day is left out"); oll::addBar(D, D0 + 30600, 5, 4); oll::addBar(D, D0 + 54180, 5, 4); C(D.size() == 6, "only 8:30 - 3:00"); }
    {   std::string l; oll::fallback(1, true, 34, 1.8, l); C(l == "Puts building ?", "fallback"); oll::fallback(1, true, 1, 1.8, l); C(l == "No new puts", "none"); oll::fallback(-1, true, 5, 1.2, l); C(l == "Calls building ?", "down"); oll::fallback(1, false, 5, 2, l); C(l.empty(), "unknown"); }
    C(std::string(oll::sizeWord(1.44)) == "Light" && std::string(oll::sizeWord(1.45)) == "Moderate" && std::string(oll::sizeWord(2.95)) == "Heavy" && std::string(oll::sizeWord(4)) == "Very Heavy" && oll::xText(1.449) == "1.4x" && oll::xText(150) == "150x" && oll::kText(7350) == "7350" && oll::kText(7352.5) == "7352.50", "words and numbers (by the number shown)");
    std::printf("t_oll: %d pass, %d fail\n", n - fails, fails); return fails ? 1 : 0;
}
