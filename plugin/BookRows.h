// BookRows.h 1.0.0 (2026-12-27) - every order of the exchange resting near price, for the options levels profile (lsLimitProfile 3.2.0).
// Rassul 2026-12-27 CT, 15:13 "did you make sure that the levels are also in the options levels profile too ?", 15:16 "fix and look online for confirmaing
// session times" (mockup levels_profile_matched.html): the profile shows the session chart's own orders, so the lots are the same on both charts.
// WHO WORKS THEM OUT: the bridge (analytics\lra\liq_lines.py, btext) from every order of the exchange feed; it writes lsFlexLevels\LRA-BookRows-<MKT>.csv
//   "BRN1|<market>|<contract>|<session start>|<data to>|<live / closed>|<the smallest lots it lists>"
//   "O|<1 bid / 0 offer>|<price>|<lots>|<since>|<1 = a line of the session chart stands on it>"   all orders at one price, resting an hour or more
//   "S|<VPoc / LPoc>|<price>|<lots, 0 = none>"                                                     the last finished session's, while price has not come back to it
//   "END|<lines>"                                                                                  a file without its END is not used
// Times: Central seconds (days x 86400 + second of day). SDK-free; tests_lqz/t_bookrows.cpp.
#pragma once
#include "LiqLines.h"
#include "LevelsProfLogic.h"

namespace brw {

static const char* const VERSION = "1.0.0";
static const size_t MAX_ROWS = 400;
static const long long LATE_S = 900;
struct Sess { std::string nm; double px = 0; long long lots = 0; };
struct File { bool ok = false; std::string why = "not read yet", mkt, sym, state; long long day = 0, to = 0, big = 0; std::vector<lvp::Rest::O> at; std::vector<Sess> ses; };

// strict: anything garbled or unfinished = nothing, with the reason
inline File parse(const std::string& t, const std::string& mkt) {
    File f; auto bad = [](const char* w) { File g; g.why = w; return g; };
    if (t.empty()) return bad("no file");
    if (t.size() > lln::MAX_FILE) return bad("too long");
    size_t i = 0; bool head = false, end = false;
    while (i < t.size()) {
        const size_t j = t.find('\n', i); if (j == std::string::npos) return bad("cut off");
        std::string l = t.substr(i, j - i); i = j + 1; if (!l.empty() && l.back() == '\r') l.pop_back();
        if (end) return bad("text after END");
        const std::vector<std::string> x = lln::split(l, '|');
        if (!head) {
            if (x.size() != 7 || x[0] != "BRN1") return bad("not an orders file");
            if (x[1] != mkt) return bad("another market");
            f.mkt = x[1]; f.sym = x[2]; f.state = x[5];
            if (!lln::toI(x[3], f.day) || !lln::toI(x[4], f.to) || !lln::toI(x[6], f.big) || f.day <= 0 || f.big <= 0) return bad("a bad header");
            head = true; continue; }
        if (x[0] == "END") { long long n = -1; if (x.size() != 2 || !lln::toI(x[1], n) || n != (long long)(f.at.size() + f.ses.size())) return bad("the count does not match"); end = true; continue; }
        if (x[0] == "O") { long long side = 0, line = 0; lvp::Rest::O q;
            if (x.size() != 6 || f.at.size() >= MAX_ROWS || !lln::toI(x[1], side) || side < 0 || side > 1 || !lln::toD(x[2], q.px) || !(q.px > 0) || !lln::toI(x[3], q.n) || q.n <= 0 || !lln::toI(x[4], q.since) || !lln::toI(x[5], line) || line < 0 || line > 1) return bad("a bad line");
            q.line = line == 1; f.at.push_back(q); continue; }
        if (x[0] == "S") { Sess q;
            if (x.size() != 4 || f.ses.size() >= 2 || (x[1] != "VPoc" && x[1] != "LPoc") || !lln::toD(x[2], q.px) || !(q.px > 0) || !lln::toI(x[3], q.lots) || q.lots < 0) return bad("a bad line");
            q.nm = x[1]; for (const Sess& s : f.ses) if (s.nm == q.nm) return bad("a bad line"); f.ses.push_back(q); continue; }
        return bad("a bad line"); }
    if (!head || !end) return bad("cut off");
    f.ok = true; f.why = "ok"; return f; }

// the file, looked at every 2 s; the last good one stays while it is being written
struct Reader { File f; std::string raw, path; long long ms = -1; int bad = 0;
    bool poll(const std::string& p, const std::string& mkt, long long now) {   // true = it changed
        if (p == path && ms >= 0 && now >= ms && now - ms < lln::POLL_MS) return false;
        const bool other = p != path; if (other) { path = p; f = File(); raw.clear(); bad = 0; } ms = now;
        std::ifstream in(p.c_str(), std::ios::binary); if (!in) { if (raw.empty() && !f.ok) { f.why = "no file"; return other; } if (++bad < 5) return other; f = File(); f.why = "no file"; raw.clear(); return true; }
        std::string t(lln::MAX_FILE + 1, '\0'); in.read(&t[0], (std::streamsize)t.size()); t.resize((size_t)in.gcount());
        if (t == raw && !t.empty()) { bad = 0; return other; }
        const File g = parse(t, mkt); if (!g.ok) { if (f.ok && ++bad < 5) return other; f = g; raw = t; return true; }
        f = g; raw = t; bad = 0; return true; } };

// why it is not used now ("" = it is): another contract, or the orders are over 15 minutes behind the clock. A closed market's file holds until the next session has run 15 minutes
inline std::string whyNot(const File& f, const std::string& sym, long long nowCt) {
    if (!f.ok) return f.why;
    if (!lln::sameContract(sym, f.sym)) return "for " + f.sym;
    if (nowCt <= 0) return "no clock";
    if (f.state == "closed") { const long long s = lln::dayStart(nowCt); return s > f.day && nowCt - s > LATE_S ? std::string("of an earlier session") : std::string(); }
    return nowCt - f.to > LATE_S ? "the orders stopped " + std::to_string((nowCt - f.to) / 60) + " min ago" : std::string(); }

// as the Levels Profile takes it: atr = the 3-minute ATR (half of it = how near an order must be to belong to a level)
inline lvp::Rest rest(const File& f, long long nowMs, double atr) {
    lvp::Rest r; r.on = true; r.one = true; r.ms = nowMs; r.t = f.to; r.big = f.big; r.atr = atr; r.at = f.at; r.why = "exchange"; return r; }

} // namespace brw
