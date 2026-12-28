// AlignRead.h  --  1.6.0 (2026-12-24; 1.6.0 a period may change colour more than once, "-" too, ALN3 history; 1.5.0 show() = the 3-hour alone; 1.4.0 showD = the Cob gate, ALN2 history; 1.3.0 the overrides Tl::OD / OH - see VERSION)  the ROTATIONS-IN-SYNC gate shared by Price Wave, lsBreakout and lsCobSignal (SDK-free, namespace aln)
// (1.2.0, Rassul 2026-12-16 08:31 CT "cobs require the daily to be favorable") showD / Reader::showD: a Cob (and what hangs off it) needs the DAILY
// colour alone to point its way; every other signal keeps the rule below (daily AND 3-hour).
// Rassul 2026-12-15 20:13 CT "the other thing is that signals need to consistent with the rotations, so update cob , bo , rly's etc. to show only when
// consistent . so the foundation or precondition is that the rotations are in sync , then show the signals"; his choices: not in sync (mixed or grey)
// = "No signals", "D + 3H", all signals (Price Wave 3-minute, the BO indicator, the locked CoB signal, the 3-hour chart vs the daily); 20:2x "Hide
// (as agreed)" for a grey daily. The rule: a signal shows only when the daily (D) and the 3-hour (3H) 3-MA colours at their last CLOSED candle are both
// green and the signal is bullish, or both red and it is bearish (17:28 "both will have to be red or both will have to be green", 17:30 "it is based
// on the last close"). Each signal is judged by the colours at the moment it printed (its candle), so past signals never change.
//
// The 3-minute Price Wave chart posts the timeline for its market (process-wide board, BannerBoard.h):
//   LRA_ALN_<MKT> = "<ms>|<curS>|<curK>|<dNow>|<hNow>|<s:v,s:v,...>|<k:v,k:v,...>"
//     curS / curK = the session / 3-hour bucket of the forming candle; dNow / hNow = the D / 3H colours there (the Align row's);
//     then the closed daily candles (session key : colour) and the closed 3-hour candles (bucket key : colour), oldest first.
// A session key = the CT day a 17:00-16:00 session ends on (local seconds / 86400 after +7 h); a bucket key = session * 6 + 0..5 since 1.7.0 (no gap at the session roll; was session * 8 + 0..7: 17-20, 20-23, 23-2,
// 2-5, 5-8, 8-11, 11-14, 14-16 = his 3-hour chart's candles). Times are local seconds (bar END times).
#ifndef ALIGN_READ_H
#define ALIGN_READ_H
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace aln {
static const char* const VERSION = "1.11.0";   // 1.11.0 (Price Wave 2.47.0, Rassul 2026-12-28 14:03 CT "only count if it was a completed close") the chips' rule changed: ALN8 history, the kept colours start again
// was static const char* const VERSION = "1.10.0";   // 1.10.0 (Price Wave 2.45.0, Rassul 2026-12-28 11:12 CT "a gray dash until it is reinstated with a close above a prior bar high") the chips' rule changed: ALN7 history, the kept colours start again
// was static const char* const VERSION = "1.9.0";   // 1.9.0 (Price Wave 2.41.0, Rassul 2026-12-28 09:15 CT "either the zigzag is up or dn") the chips' rule changed: ALN6 history, the kept colours start again
// was static const char* const VERSION = "1.8.0";   // 1.8.0 (Price Wave 2.40.0, Rassul 2026-12-28 07:36 / 08:07 CT) the daily chip's rule changed: ALN5 history, the kept colours start again
// was static const char* const VERSION = "1.7.0";   // 1.7.0 (Price Wave 2.20.0, Rassul 2026-12-24 19:14 CT "we changed 3 hour to 4 hr charts instead", 19:29 "yes move to 4h"): the H timeline (its colours, keys and overrides) = 4-HOUR candles from the 5 PM session start (HTF_P); was 3 hours; ALN4 history
// was static const char* const VERSION = "1.6.0";   // 1.6.0 (Price Wave 2.18.0, Rassul 2026-12-24 10:59-11:03 CT "there needs to be a close above the dnpivot high ...", "the chip for the dly will just be \"-\""): OD / OH may hold several changes of a period (the newest one counts), a change to "-" (0) too; ALN3 history
// was static const char* const VERSION = "1.5.0";   // 1.5.0 (Price Wave 2.3.2, Rassul 2026-12-17 09:31-09:32 CT "lets limit this just to the 3 hr"): show() = the 3-hour colour alone (Rly, BO / BD and their pullback tests / R); showD (the Cob gate) unchanged
// was static const char* const VERSION = "1.4.0";   // 1.4.0 (Price Wave 2.0.9, Rassul 2026-12-16 15:35-15:43 CT the Cob study "yes", 16:4x "Re-test, then switch"): showD = the Cob gate - signalled 9:30 AM - 4 PM CT, the 3-hour with it, the daily not against it (61%, +0.10R on ~400 sessions vs 52%, -0.04R for all Cobs)
// was static const char* const VERSION = "1.3.0";   // 1.3.0 (Rassul 2026-12-16 10:31-11:00 CT "the bo would need to close below the 3hr that closed above and for gold the 3 hr would need to close below the daily that closed above the 3ma", 10:34 "it could also be a 3min close below the daily bar that closed abvoe the ma too", 10:36 "i'll take your recommendation" (the candle's low / high, kept to the period's end, green or grey alike, the mirror, Cobs too), 11:00 "Yes. Build. The point is for the rotations to be in the same direction"): THE OVERRIDES - Tl::OD / OH = (period key, the END time of the first 3-minute candle that closed beyond the candle before the period, the colour it counts as from then on to the period's end); at() applies them; posted as 2 more fields
// was static const char* const VERSION = "1.2.0";   // 1.2.0 (Rassul 2026-12-16 08:21-08:31 CT "i also want to get the cob signals right but i think the alignment has to be specifically with only the dly timefram rotation", "the moving avg for the dly should be red meaning that the last close is below the 3ma and the rotation is dn", "cobs require the daily to be favorable"): showD() / Reader::showD() = the daily colour alone (Cobs).
// was static const char* const VERSION = "1.1.0";   // 1.1.0 (independent review H1 / H3 / M2 / L5; second review M1 / L5): Hist (a period's colour frozen once
// used, kept across replays and restarts; a post's colour never replaced by the own walk's; periods only move forward), Reader (a post once read
// stays in force; candles newer than it = unknown; decoded only when it changed), at() by binary search
// was static const char* const VERSION = "1.0.0";
inline long long sess(long long tEnd) { const long long a = tEnd - 1 + 7 * 3600; long long k = a / 86400; if (a < 0 && a % 86400) --k; return k; }
static const long long HTF_P = 14400; static const int HTF_N = 6;   // (1.7.0) the higher time frame: 5 PM, 9 PM, 1 AM, 5 AM, 9 AM, 1 PM (was 10800 / 8)
inline int bucket(long long tEnd) { const long long s0 = sess(tEnd) * 86400 - 7 * 3600, k = (tEnd - 1 - s0) / HTF_P; return (int)(k < 0 ? 0 : k > HTF_N - 1 ? HTF_N - 1 : k); }
inline long long bkey(long long tEnd) { return sess(tEnd) * HTF_N + bucket(tEnd); }

// (1.3.0) an override: from the candle that ENDS at t on, period key (a session / a 3-hour bucket) counts as col (the candle before it closed above
// its 3-MA and a 3-minute close went below its low = -1; closed below and a close above its high = +1); kept to the period's end
struct Ov { long long key = 0, t = 0; int col = 0; bool operator==(const Ov& o) const { return key == o.key && t == o.t && col == o.col; } };
struct Tl { long long ms = -1, curS = 0, curK = 0; int dNow = 0, hNow = 0; std::vector<std::pair<long long, int> > D, H; std::vector<Ov> OD, OH; };   // (1.3.0) + OD / OH (ascending keys)
// (1.3.0) the colour of period key at a candle ending at tEnd after its override (base when none, or before the flip)
inline int ovAt(const std::vector<Ov>& L, long long key, long long tEnd, int base) {
    auto it = std::lower_bound(L.begin(), L.end(), key, [](const Ov& o, long long k) { return o.key < k; });
    for (; it != L.end() && it->key == key && tEnd >= it->t; ++it) base = it->col;   // (1.6.0) the newest change at or before tEnd
    return base; }

// the D / 3H colours a candle ending at tEnd was judged by: in the current session / bucket the live ones (dNow / hNow), before that the last
// candle CLOSED before its session / bucket; nothing known = 0
// (1.1.0, review L5) the colour of the last entry with a key under k; none (older than the history) = 0
inline int before(const std::vector<std::pair<long long, int> >& L, long long k) {
    const auto it = std::lower_bound(L.begin(), L.end(), k, [](const std::pair<long long, int>& p, long long x) { return p.first < x; });
    return it == L.begin() ? 0 : (it - 1)->second;
}
inline void at(const Tl& T, long long tEnd, int& d, int& h) {
    const long long s = sess(tEnd), k = s * HTF_N + bucket(tEnd);
    d = s >= T.curS ? T.dNow : before(T.D, s);
    h = k >= T.curK ? T.hNow : before(T.H, k);
    d = ovAt(T.OD, s, tEnd, d); h = ovAt(T.OH, k, tEnd, h);   // (1.3.0) a 3-minute close through the candle before this period
}
// the gate: in sync and the signal's way (dir +1 bullish, -1 bearish)
// (1.5.0, Rassul 2026-12-17 09:31 CT "right now breakouts and rly s need alignment with the dly and the 3hr, lets limit this just to the 3 hr", 09:32 "yes go")
// the 3-hour colour alone points the signal's way (the daily is not asked; grey / unknown 3-hour = hidden)
inline bool show(const Tl& T, long long tEnd, int dir) { int d = 0, h = 0; at(T, tEnd, d, h); (void)d; return h != 0 && h == dir; }
// was: d != 0 && d == h && dir == d (1.0.0 - 1.4.0: the daily AND the 3-hour)
// (1.2.0) the Cob gate: the daily colour alone points the signal's way (the 3-hour is not asked); grey / unknown = hidden
// (1.4.0) the Cob gate (the name kept for its callers): the candle ENDS 9:30 AM - 4 PM CT, the 3-hour colour WITH the Cob, the daily NOT against it (grey is fine)
inline bool cobWindow(long long tEnd) { long long s = tEnd % 86400; if (s < 0) s += 86400; const long long m = s / 60; return m >= 570 && m < 960; }
inline bool showD(const Tl& T, long long tEnd, int dir) { int d = 0, h = 0; at(T, tEnd, d, h); return cobWindow(tEnd) && h != 0 && h == dir && d != -dir; }

inline std::string encode(const Tl& T) {
    std::string o; char b[64];
    std::snprintf(b, sizeof b, "%lld|%lld|%lld|%d|%d|", T.ms, T.curS, T.curK, T.dNow, T.hNow); o = b;
    for (size_t i = 0; i < T.D.size(); ++i) { std::snprintf(b, sizeof b, "%s%lld:%d", i ? "," : "", T.D[i].first, T.D[i].second); o += b; }
    o += "|";
    for (size_t i = 0; i < T.H.size(); ++i) { std::snprintf(b, sizeof b, "%s%lld:%d", i ? "," : "", T.H[i].first, T.H[i].second); o += b; }
    for (int w = 0; w < 2; ++w) { const std::vector<Ov>& L = w ? T.OH : T.OD; o += "|";   // (1.3.0) the overrides "key:t:col,..."
        for (size_t i = 0; i < L.size(); ++i) { std::snprintf(b, sizeof b, "%s%lld:%lld:%d", i ? "," : "", L[i].key, L[i].t, L[i].col); o += b; } }
    return o;
}
inline bool num(const std::string& s, long long& v) { if (s.empty() || s.size() > 20) return false; char* e = nullptr; v = std::strtoll(s.c_str(), &e, 10); return e && *e == 0; }
inline bool col(long long v) { return v == -1 || v == 0 || v == 1; }
inline bool list(const std::string& s, std::vector<std::pair<long long, int> >& L) {
    L.clear(); if (s.empty()) return true; size_t p = 0;
    while (p <= s.size()) { size_t q = s.find(',', p); if (q == std::string::npos) q = s.size();
        const std::string it = s.substr(p, q - p); const size_t c = it.find(':'); if (c == std::string::npos) return false;
        long long k = 0, v = 0; if (!num(it.substr(0, c), k) || !num(it.substr(c + 1), v) || !col(v)) return false;
        if (!L.empty() && k <= L.back().first) return false;   // ascending, no repeats
        L.push_back(std::make_pair(k, (int)v)); if (L.size() > 2000) return false; p = q + 1; if (q == s.size()) break; }
    return true;
}
// (1.3.0) "key:t:col,..." ascending keys (1.6.0: then times), col -1 / 0 / +1, at most 2000
inline bool ovList(const std::string& s, std::vector<Ov>& L) {
    L.clear(); if (s.empty()) return true; size_t p = 0;
    while (p <= s.size()) { size_t q = s.find(',', p); if (q == std::string::npos) q = s.size();
        const std::string it = s.substr(p, q - p); const size_t c1 = it.find(':'), c2 = c1 == std::string::npos ? std::string::npos : it.find(':', c1 + 1); if (c2 == std::string::npos) return false;
        long long k = 0, t = 0, v = 0; if (!num(it.substr(0, c1), k) || !num(it.substr(c1 + 1, c2 - c1 - 1), t) || !num(it.substr(c2 + 1), v) || !col(v)) return false;
        if (!L.empty() && (k < L.back().key || (k == L.back().key && t <= L.back().t))) return false;   // (1.6.0) several changes of a period, by time
        Ov o; o.key = k; o.t = t; o.col = (int)v; L.push_back(o); if (L.size() > 2000) return false; p = q + 1; if (q == s.size()) break; }
    return true;
}
// false = none, garbled, from another clock or older than maxAgeMs
inline bool decode(const std::string& v, long long nowMs, long long maxAgeMs, Tl& T) {
    T = Tl(); if (v.empty() || v.size() > 32000) return false;
    std::vector<std::string> f; size_t p = 0; while (true) { const size_t q = v.find('|', p); f.push_back(v.substr(p, q == std::string::npos ? std::string::npos : q - p)); if (q == std::string::npos) break; p = q + 1; if (f.size() > 10) return false; }
    if (f.size() != 7 && f.size() != 9) return false;   // (1.3.0) 9 = + the overrides; 7 = a 1.2.0 post (none)
    long long ms = 0, s = 0, k = 0, d = 0, h = 0;
    if (!num(f[0], ms) || !num(f[1], s) || !num(f[2], k) || !num(f[3], d) || !num(f[4], h) || !col(d) || !col(h)) return false;
    if (ms < 0 || nowMs < ms || nowMs - ms > maxAgeMs) return false;
    if (!list(f[5], T.D) || !list(f[6], T.H)) { T = Tl(); return false; }
    if (f.size() == 9 && (!ovList(f[7], T.OD) || !ovList(f[8], T.OH))) { T = Tl(); return false; }
    T.ms = ms; T.curS = s; T.curK = k; T.dNow = (int)d; T.hNow = (int)h; return true;
}
// (1.1.0, review H1 / M2) the history a chart's signals are judged by. walk() = every closed candle's colour from the chart's own walk; use() =
// the colour actually USED while a period was current, kept at the key just before that period (so at() finds it for every candle of the period)
// and locked: once used, a period's colour never changes - not when the own walk disagrees later (another contract / data on the daily / 3-hour
// chart), not after a replay with fewer candles, not after a restart (the file, histText / histParse; every loaded entry is locked).
struct Hist {
    std::map<long long, int> v; std::set<long long> lock, post;   // lock = used (or loaded); post = the value came from the daily / 3-hour chart's post
    void clear() { v.clear(); lock.clear(); post.clear(); }
    bool walk(const std::vector<std::pair<long long, int> >& W) { bool ch = false;
        for (const auto& p : W) { if (lock.count(p.first)) continue; const auto it = v.find(p.first); if (it == v.end() || it->second != p.second) { v[p.first] = p.second; ch = true; } }
        return ch; }
    // (second review M1) a period's colour while current: a post's colour is never replaced by the own walk's; never a key older than one already
    // used or loaded (a chart behind the others - an old contract, data not filled in yet - changes nothing)
    bool use(long long k, int c, bool fromPost = false) {
        if (!lock.empty() && k < *lock.rbegin()) return false;
        if (!fromPost && post.count(k)) return false;
        const auto it = v.find(k); const bool ch = it == v.end() || it->second != c || !lock.count(k) || (fromPost && !post.count(k));
        v[k] = c; lock.insert(k); if (fromPost) post.insert(k); return ch; }
    void trim(size_t n) { while (v.size() > n) { lock.erase(v.begin()->first); post.erase(v.begin()->first); v.erase(v.begin()); } }
    std::vector<std::pair<long long, int> > vec(size_t lastN = (size_t)-1) const {
        std::vector<std::pair<long long, int> > o; size_t skip = v.size() > lastN ? v.size() - lastN : 0; o.reserve(v.size() - skip);
        for (const auto& p : v) { if (skip) { --skip; continue; } o.push_back(p); }
        return o; }
};
// the file a chart keeps the USED colours in (the own walk's are worked out again): "ALN2 <MKT>" (1.4.0; "ALN1" = the 3-MA colours, no longer read), "D|k:v,...", "H|k:v,...", "PD|k,..." and
// "PH|k,..." (the keys whose colour came from a post); at most 2000 each, all locked when loaded
inline std::string histText(const std::string& mkt, const Hist& D, const Hist& H) {
    std::string o = "ALN8 " + mkt;   /* (1.11.0) ALN8: the dash by finished candles only, Price Wave 2.47.0; (1.10.0) ALN7: + the dash, Price Wave 2.45.0; (1.9.0) ALN6: the ZigZag alone, Price Wave 2.41.0; (1.8.0) ALN5: the daily rule of Price Wave 2.38.0 - 2.40.0 - an older file is not read */ char b[64];   // (1.7.0) ALN4: 4-hour keys   // (1.6.0) ALN3: the daily chip of Price Wave 2.18.0 (the ZigZag leg and its close) - an older file is not read   // (1.4.0 review M1) ALN2: the prior-candle colours (Price Wave 2.0.9) - an ALN1 file (3-MA colours) is not read: the history starts again
    auto put = [&](const Hist& X, const char* tag) { o += "\n"; o += tag; size_t i = 0, skip = X.lock.size() > 2000 ? X.lock.size() - 2000 : 0;
        for (const long long k : X.lock) { if (skip) { --skip; continue; } const auto it = X.v.find(k); if (it == X.v.end()) continue; std::snprintf(b, sizeof b, "%s%lld:%d", i++ ? "," : "", k, it->second); o += b; } };
    auto keys = [&](const Hist& X, const char* tag) { o += "\n"; o += tag; size_t i = 0, skip = X.post.size() > 2000 ? X.post.size() - 2000 : 0;
        for (const long long k : X.post) { if (skip) { --skip; continue; } std::snprintf(b, sizeof b, "%s%lld", i++ ? "," : "", k); o += b; } };
    put(D, "D|"); put(H, "H|"); keys(D, "PD|"); keys(H, "PH|");
    return o + "\n";
}
inline bool keyList(const std::string& s, std::vector<long long>& K) {
    K.clear(); if (s.empty()) return true; size_t p = 0;
    while (true) { size_t q = s.find(',', p); if (q == std::string::npos) q = s.size(); long long k = 0;
        if (!num(s.substr(p, q - p), k) || (!K.empty() && k <= K.back())) return false;
        K.push_back(k);
        if (K.size() > 2000) return false;
        if (q == s.size()) break;
        p = q + 1; }
    return true;
}
inline bool histParse(const std::string& txt, const std::string& mkt, Hist& D, Hist& H) {
    D.clear(); H.clear(); if (txt.size() > 65536) return false;
    std::vector<std::string> ln; size_t p = 0; while (p < txt.size() && ln.size() < 6) { size_t q = txt.find('\n', p); if (q == std::string::npos) q = txt.size(); std::string l = txt.substr(p, q - p); if (!l.empty() && l.back() == '\r') l.pop_back(); ln.push_back(l); p = q + 1; }
    if (ln.size() < 5 || ln[0] != "ALN8 " + mkt || ln[1].rfind("D|", 0) != 0 || ln[2].rfind("H|", 0) != 0 || ln[3].rfind("PD|", 0) != 0 || ln[4].rfind("PH|", 0) != 0) return false;
    std::vector<std::pair<long long, int> > a, c; std::vector<long long> pa, pc;
    if (!list(ln[1].substr(2), a) || !list(ln[2].substr(2), c) || !keyList(ln[3].substr(3), pa) || !keyList(ln[4].substr(3), pc)) return false;
    Hist d, h; for (const auto& x : a) { d.v[x.first] = x.second; d.lock.insert(x.first); } for (const auto& x : c) { h.v[x.first] = x.second; h.lock.insert(x.first); }
    for (const long long k : pa) { if (!d.v.count(k)) return false; d.post.insert(k); }
    for (const long long k : pc) { if (!h.v.count(k)) return false; h.post.insert(k); }
    D = d; H = h; return true;
}
// (1.1.0, review H3) another indicator's read of the post (lsCobSignal, the Price Wave pane): a post once read stays in force - closed periods
// never change (the 4-5 PM halt, the weekend, the Price Wave chart closed); a candle newer than the post's current 3-hour candle = unknown
// (hidden); no post read yet in this chart's life = no gate (drawn as before)
struct Reader {
    Tl T; bool ever = false; std::string last;
    void read(const std::string* v, long long nowMs) { if (!v || (ever && *v == last)) return; Tl x; if (decode(*v, nowMs, 400LL * 86400000LL, x)) { T = x; ever = true; last = *v; } }   // (second review L5) decoded only when it changed
    bool show(long long tEnd, int dir) const { if (!ever) return true; if (bkey(tEnd) > T.curK) return false; return aln::show(T, tEnd, dir); }
    bool showD(long long tEnd, int dir) const { if (!ever) return cobWindow(tEnd); if (bkey(tEnd) > T.curK) return false; return aln::showD(T, tEnd, dir); }   // (1.2.0) Cobs: the daily alone   // (1.4.0 review L1) no post yet: the colours unknown, the time window still applies
};
// the board key of a market (the same market name Price Wave uses, e.g. ES, NQ, EU for 6E)
inline std::string key(const std::string& mkt) { std::string k = "LRA_ALN_"; for (char c : mkt) if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) k += c; return k; }
}   // namespace aln
#endif
