// WarnLine.h 1.1.0 (2026-12-31; 1.0.0 2026-12-27) - the warning line under Price Wave's RS box: the SDK-free rules and layout (tests_sweepcob/t_warn2340.cpp).
// Rassul 2026-12-27 05:48 CT: "below the rs box , dynamically a warning line. this line would warn me 30m before any major report or relase or high impact
// news item that could move this market as well as 30 min before market close ... if there are holiday hours today and the market closes early , it
// should warn me 30 min before that or if there is fomc or crude inventories etc.. this warning line is particular to the market. Also if there is any
// high impact news event , add it here"; mockup warning_line.html, 05:54 "yes".
//   Reports   the calendar box's list (LRA-Calendar-ALL.csv; EventCalLogic.h source(): the built-in list when the file is old) + Forex Factory's
//             high-impact events of the week (EV rows of LRA-Warn-<MKT>.csv, written by the bridge) when the calendar has nothing at that minute.
//             Shown from 30 minutes before the release: "EIA Crude 9:30 AM - 18m", and (1.1.0, Rassul 2026-12-31 07:31 CT "the warning line about jobless claims dissappeared , it should
//             stay at least 10 min after the event", 07:33 "infact lets update to 15 min , so all important news stays for atleast 15 min after the event") until 15 minutes after it: "EIA Crude 9:30 AM - out now", "- out 3m ago".
//   Close     the exchange's close of this market on that day (closeOf: 4:00 PM, the holidays' early closes): "Market closes 12:45 PM (holiday) - 27m".
//   News      a headline that passed the news filter for this market (HEAD rows) counts only when price AND volume jump with it: a candle of the 9 minutes
//             from the headline has 2.5x the normal range - normal = the larger of the 20 candles before it and the same clock time on the days before (so
//             the open is not a jump) - and one has 2.5x the volume of those 20. Shown until 30 minutes after the headline (of several headlines of one
//             story: the first still under 30 minutes old). Not within 10 minutes after / 9 minutes before a report (that jump is the report's).
//             (Oct 6 - Dec 23 2026, 8 AM - 3 PM, 609 filtered headlines on ES, NQ, crude, gold: 33 pass, 19 would by chance; crude 15 against 8, gold 16
//             against 8, ES and NQ 1 each. The plain 2.0x of 20 candles: 122 against 78.)
//   At most two lines: the next scheduled one, then the news (or the next scheduled one after it); (1.1.0) a report that is out stands over them, it takes no place from them. Nothing = no line.
// Times: local (Central) seconds since 1970, as Price Wave's bars and its clock.
#pragma once
#include "EventCalLogic.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace wln {
static const char* const VERSION = "1.1.0";
static const int BEFORE_S = 30 * 60, NEWS_S = 30 * 60;          // his 30 minutes
static const int AFTER_S = 15 * 60, MAX_OUT = 2;                // (1.1.0) his 15 minutes after a report; at most so many release times that are out (the newest)
static const int JUMP_S = 9 * 60, JUMP_N = 20, JUMP_MIN = 10;   // the headline's candles; the candles before it (at least 10 on the chart)
static const double JUMP_X = 2.5, VOL_X = 2.5;
static const int CLOCK_DAYS = 14, CLOCK_MIN = 9;                // the same clock time: up to 14 days back, at least 9 candles
static const int REL_AFTER_S = 10 * 60;                         // a headline this soon after a report: the jump is the report's
static const int MAX_LINES = 2, MAX_NAMES = 3, MAX_ROWS = 200;
static const unsigned C_WARN = 0x00FFB020;                      // the calendar box's amber

// ---- the market's close ---------------------------------------------------------------------------------------------------------
struct Close { int min = -1; bool holiday = false; };           // minutes after midnight; -1 = no close that day (weekend, shut)
inline int groupOf(const std::string& mkt) { return mkt == "ES" || mkt == "NQ" || mkt == "MES" || mkt == "MNQ" ? 0 : mkt == "EU" || mkt == "6E" || mkt == "M6E" ? 2 : 1; }   // index; energy + metals; the euro
struct Hol { int y, m, d; int c[3]; };                          // the close of each group, 0 = shut all day
inline const std::vector<Hol>& holidays() {   // CME; Nov 26 / 27 and Dec 24 2026 checked against the last candles of all 7 markets
    static const std::vector<Hol> H = {
        { 2026,11,26, { 720, 810, 960 } }, { 2026,11,27, { 735, 825, 825 } }, { 2026,12,24, { 735, 765, 765 } }, { 2026,12,25, { 0, 0, 0 } },
        // 2027: the dates are CME's; the hours = the usual ones of each holiday (CME prints them about 2 weeks before). Thu Dec 23 2027 = a normal close until CME says otherwise
        { 2027,1,1, { 0, 0, 0 } }, { 2027,1,18, { 720, 810, 960 } }, { 2027,2,15, { 720, 810, 960 } }, { 2027,3,26, { 0, 0, 0 } }, { 2027,5,31, { 720, 810, 960 } },
        { 2027,6,18, { 720, 720, 720 } }, { 2027,7,5, { 720, 810, 960 } }, { 2027,9,6, { 720, 810, 960 } }, { 2027,11,25, { 720, 810, 960 } }, { 2027,11,26, { 735, 825, 825 } }, { 2027,12,24, { 0, 0, 0 } },
    };
    return H;
}
inline Close closeOf(const std::string& mkt, long long day) {   // day = days since 1970 (CT)
    Close C; const int w = ecal::dowDay(day); if (w == 0 || w == 6) return C;
    C.min = 16 * 60; const int g = groupOf(mkt);
    for (const Hol& h : holidays()) if (ecal::daysFromCivil(h.y, (unsigned)h.m, (unsigned)h.d) == day) { C.min = h.c[g] > 0 ? h.c[g] : -1; C.holiday = C.min >= 0 && C.min != 16 * 60; return C; }
    if (ecal::exHoliday(day)) C.min = -1;                       // a holiday this table does not have yet (2028 on): no close line rather than a wrong time
    return C;
}
// ---- LRA-Warn-<MKT>.csv ---------------------------------------------------------------------------------------------------------
struct Head { long long t = 0; int story = 0; std::string text; };   // t = local seconds
struct Feed { bool ok = false; std::string why = "no file"; std::vector<ecal::Ev> ev; std::vector<Head> heads; };
inline bool hmsOf(const std::string& s, int& h, int& mi, int& se) {   // HH:MM or HH:MM:SS
    if (s.size() == 5) { se = 0; return ecal::timeOf(s, h, mi); }
    return s.size() == 8 && s[5] == ':' && ecal::timeOf(s.substr(0, 5), h, mi) && ecal::num(s.substr(6, 2), 0, 59, se);
}
inline std::string clean(const std::string& s, size_t n) { std::string o; for (char c : s) { if (o.size() >= n) break; const unsigned char u = (unsigned char)c; if (u >= 32 && u < 127) o += c; } return ecal::trim(o); }
inline Feed parse(const std::string& text, const std::string& mkt) {
    Feed F; size_t a = 0; int line = 0; bool mk = false;
    while (a < text.size()) {
        const size_t b = text.find('\n', a); const std::string l = ecal::trim(text.substr(a, b == std::string::npos ? std::string::npos : b - a)); a = b == std::string::npos ? text.size() : b + 1;
        if (l.empty() || l[0] == '#') continue;
        const std::vector<std::string> r = ecal::split(l); ++line;
        if (line == 1) { if (r[0] != "VERSION" || r.size() < 2) { F.why = "VERSION must come first"; return F; } continue; }
        if (r[0] == "MARKET") { if (r.size() < 2 || r[1] != mkt) { F.why = "another market"; return F; } mk = true; continue; }
        if (!mk || r.size() < 5) continue;
        int y, m, d, hh, mi, se; if (!ecal::dateOf(r[1], y, m, d) || !hmsOf(r[2], hh, mi, se)) continue;
        if (r[0] == "EV" && (int)F.ev.size() < MAX_ROWS) { ecal::Ev e; e.t = ecal::minAbs(y, m, d, hh, mi); e.name = clean(r[3], 40); e.tier = 'H'; e.mkt = mkt; if (!e.name.empty()) F.ev.push_back(e); }
        else if (r[0] == "HEAD" && (int)F.heads.size() < MAX_ROWS) {   // the text is the rest of the line: it keeps its commas
            Head h; h.t = ecal::minAbs(y, m, d, hh, mi) * 60 + se; if (!ecal::num(r[3], 0, 999, h.story)) continue;
            size_t p = 0; for (int k = 0; k < 4 && p != std::string::npos; ++k) { p = l.find(',', p); if (p != std::string::npos) ++p; }
            if (p == std::string::npos) continue;
            h.text = clean(l.substr(p), 200); if (!h.text.empty()) F.heads.push_back(h); }
    }
    if (!mk) { F.why = line ? "no MARKET line" : "empty"; F.ev.clear(); F.heads.clear(); return F; }
    F.ok = true; F.why = std::to_string(F.ev.size()) + " events, " + std::to_string(F.heads.size()) + " headlines"; return F;
}
// ---- the jump -------------------------------------------------------------------------------------------------------------------
struct Rng { long long t = 0; double r = 0, v = 0; };           // a candle: its END time, its range, its volume (oldest first; the forming one last)
inline double medianOf(std::vector<double> v) { if (v.empty()) return 0; std::sort(v.begin(), v.end()); const size_t n = v.size(); return n % 2 ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]); }
struct Jump { double range = 0, vol = 0; bool ok() const { return range >= JUMP_X - 1e-6 && vol >= VOL_X - 1e-6; } };   // 0 = not known
inline Jump jumpOf(const std::vector<Rng>& B, long long t, int spb) {
    Jump J; auto at = [&](long long q) { return (size_t)(std::upper_bound(B.begin(), B.end(), q, [](long long a, const Rng& b) { return a < b.t; }) - B.begin()); };
    const size_t i = at(t); if (spb <= 0 || i < (size_t)JUMP_MIN || i >= B.size()) return J;
    std::vector<double> r, v, c; for (size_t k = i > (size_t)JUMP_N ? i - JUMP_N : 0; k < i; ++k) { r.push_back(B[k].r); v.push_back(B[k].v); }
    for (long long e = B[i].t; e <= t + JUMP_S; e += spb) for (int d = 1; d <= CLOCK_DAYS; ++d) { const size_t k = at(e - d * 86400LL); if (k > 0 && B[k - 1].t == e - d * 86400LL) c.push_back(B[k - 1].r); }
    const double med = std::max(medianOf(r), (int)c.size() >= CLOCK_MIN ? medianOf(c) : 0.0), mv = medianOf(v); if (!(med > 0) || !(mv > 0)) return J;
    for (size_t k = i; k < B.size() && B[k].t <= t + JUMP_S; ++k) { J.range = std::max(J.range, B[k].r / med); J.vol = std::max(J.vol, B[k].v / mv); }
    return J;
}
// ---- the lines ------------------------------------------------------------------------------------------------------------------
inline std::string hm(long long t) { const long long s = ((t % 86400) + 86400) % 86400; return ecal::hm12((int)(s / 60)); }
inline std::string left(long long t, long long clock) { return std::to_string((t - clock + 59) / 60) + "m"; }
inline std::string ago(long long t, long long clock) { const long long m = (clock - t) / 60; return m <= 0 ? std::string("out now") : "out " + std::to_string(m) + "m ago"; }
struct Line { std::string text; bool news = false; };
// the same report under two names ("Jobless Claims" / "Unemployment Claims", "ISM Mfg" / "ISM Manufacturing PMI")
inline int keyOf(const std::string& s) { std::string l; for (char c : s) l += (char)(c >= 'A' && c <= 'Z' ? c + 32 : c);
    static const char* const K[] = { "claims", "ppi", "ism", "pmi", "ecb", "retail", "cpi", "gdp", "fomc", "opec", "crude", "gas" };
    for (int i = 0; i < (int)(sizeof K / sizeof K[0]); ++i) if (l.find(K[i]) != std::string::npos) return i + 1;
    return 0; }
inline std::vector<Line> lines(const std::string& mkt, long long clock, const std::vector<ecal::Ev>& cal, const Feed& F, const std::vector<Rng>& B, int spb = 180) {
    std::vector<Line> O; if (clock <= 0) return O;
    struct G { long long t; int kind; std::string text; };      // kind 0 = reports, 1 = the close
    std::map<long long, std::vector<std::string> > at; std::map<long long, bool> high;   // by time; high = the calendar has a high-impact report there
    std::vector<long long> rel;
    auto due = [&](const ecal::Ev& e) { if (e.mkt != mkt) return false; const long long t = e.t * 60; rel.push_back(t); return t > clock ? t - clock <= BEFORE_S : clock - t <= AFTER_S; };
    for (const ecal::Ev& e : cal) if (due(e)) { std::vector<std::string>& v = at[e.t * 60]; if (std::find(v.begin(), v.end(), e.name) == v.end()) v.push_back(e.name); if (e.tier == 'H') high[e.t * 60] = true; }
    std::map<long long, size_t> ff;                             // Forex Factory (all high impact): only where the calendar has no high-impact report, before its medium ones, never twice
    for (const ecal::Ev& e : F.ev) if (due(e) && !high.count(e.t * 60)) { std::vector<std::string>& v = at[e.t * 60]; bool same = false; const int k = keyOf(e.name);
        for (const std::string& n : v) if (n == e.name || (k && keyOf(n) == k)) same = true;
        if (!same) { size_t& n = ff[e.t * 60]; v.insert(v.begin() + (long)n, e.name); ++n; } }
    std::vector<G> g; std::vector<std::string> out;            // out = the reports that are out, oldest first
    for (const auto& q : at) { std::string s; for (size_t k = 0; k < q.second.size() && k < (size_t)MAX_NAMES; ++k) s += (k ? " + " : "") + q.second[k]; if (q.first <= clock) { out.push_back(s + " " + hm(q.first) + " - " + ago(q.first, clock)); continue; } g.push_back(G{ q.first, 0, s + " " + hm(q.first) + " - " + left(q.first, clock) }); }
    const long long day = clock / 86400; const Close C = closeOf(mkt, day);
    if (C.min >= 0) { const long long t = day * 86400 + C.min * 60; if (t > clock && t - clock <= BEFORE_S) g.push_back(G{ t, 1, "Market closes " + hm(t) + (C.holiday ? " (holiday)" : "") + " - " + left(t, clock) }); }
    std::stable_sort(g.begin(), g.end(), [](const G& a, const G& b) { return a.t < b.t || (a.t == b.t && a.kind < b.kind); });
    // the news: each story from its first headline that jumped; the newest story
    std::map<int, Head> st;
    for (const Head& h : F.heads) {
        if (h.t > clock || clock - h.t >= NEWS_S) continue;
        bool r = false; for (long long t : rel) if (h.t - t < REL_AFTER_S && t - h.t < JUMP_S) r = true;
        if (r || !jumpOf(B, h.t, spb).ok()) continue;
        const auto it = st.find(h.story); if (it == st.end() || h.t < it->second.t) st[h.story] = h;
    }
    const Head* n = nullptr; for (const auto& q : st) if (!n || q.second.t > n->t) n = &q.second;
    for (size_t k = out.size() > (size_t)MAX_OUT ? out.size() - MAX_OUT : 0; k < out.size(); ++k) O.push_back(Line{ out[k], false });
    const int cap = (int)O.size() + MAX_LINES;
    if (!g.empty()) O.push_back(Line{ g[0].text, false });
    if (n) O.push_back(Line{ "News " + hm(n->t) + " - " + n->text, true });
    for (size_t k = 1; k < g.size() && (int)O.size() < cap; ++k) O.push_back(Line{ g[k].text, false });
    return O;
}
// ---- the layout: full-width amber rows right under the RS box -----------------------------------------------------------------------
struct Row { int x0 = 0, y0 = 0, x1 = 0, y1 = 0, tx = 0, ty = 0; std::string text; };
static const int ROW = 18, GAP = 1;
inline std::string fit(const std::string& s, int w, const std::function<int(const std::string&)>& tw) {
    if (tw(s) <= w) return s;
    size_t lo = 0, hi = s.size(); while (lo < hi) { const size_t m = (lo + hi + 1) / 2; if (tw(s.substr(0, m) + "...") <= w) lo = m; else hi = m - 1; }
    std::string o = s.substr(0, lo); while (!o.empty() && o.back() == ' ') o.pop_back(); return o.empty() ? std::string() : o + "...";
}
inline std::vector<Row> layout(const std::vector<Line>& L, int x, int y, int w, int maxB, const std::function<int(const std::string&)>& tw) {   // (x, y) = the RS box's bottom-left, w its width
    std::vector<Row> R; int yy = y + GAP;
    for (const Line& l : L) {
        if (w < 80 || yy + ROW > maxB) break;
        Row r; r.x0 = x; r.x1 = x + w; r.y0 = yy; r.y1 = yy + ROW; r.text = fit(l.text, w - 10, tw); if (r.text.empty()) break;
        r.tx = x + (w - tw(r.text)) / 2; r.ty = yy; R.push_back(r); yy += ROW + GAP;
    }
    return R;
}
}   // namespace wln
