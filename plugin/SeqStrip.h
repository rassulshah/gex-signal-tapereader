// SeqStrip.h 1.3.0 (2026-11-29, Rassul 22:12 CT "you really need to distinguish local vs keylevel"): two letters - SR = a stop run through a KEY level,
// LSR = a stop run through a LOCAL swing low / high; recorded, drawn and scored apart (a record written before 1.3.0 has SR for both).
// 1.2.0 (2026-11-29, Rassul 21:54 CT "2. ok" - save the fuel lots; "3. i already have a stop run line, it can just be modified to include additional
// detail like the stops used up"): a mark carries a value (v: F = the trapped lots, SR = the level in ticks; "key|code|dir|v" in the record, old
// lines without it still load); detail() = what followed a run, in order, for the Stop Run line.
// 1.1.0 (2026-11-29, Rassul 21:47 CT "is there a signal for stops being used up ?", 21:48 "go"): U = the stops are USED UP - the first candle after the run
// that pushes beyond the level again on a burst under 0.75x normal (TurnBox.h's "used up").
// 1.0.0 (2026-11-29, Rassul 20:39 CT "you are not marking the indicator with the labels for stop run and other indications", 20:51 "i dont
// want it on the candles.. just on the signal strip in the indicator pane", 20:55 "ok.. build") - the Reversal Read's SEQUENCE strip, SDK-free.
// One letter per step of the turn he trades, on the candle where the step happened:
//   SR  a stop run of the stops beyond a KEY level (PressRead.h context, Moderate+), on the run's candle                           (gold)
//   LSR the same through a LOCAL swing low / high                                                                                (gold)
//   I   the reclaim: the first candle that CLOSES back across the level that was run
//   H   the defender's big market orders hit back (HitBack.h mark)
//   HL  hit back LIMIT: the defender's resting orders built (book pressure at the label threshold or more) on a candle trading at / beyond the level
//   F   big fuel: the losing side's lots traded beyond the level are 1.5x normal or more and under water (TurnBox.h's Trapped line, Big / Huge)
//   U   stops used up: after the run, the first push beyond the level whose burst of small orders is under 0.75x normal
//   E   exhaustion (the existing Reversal Read letter)
// dir +1 = bullish (a run of SELL stops under a low and what the buyers did after), -1 = the mirror. Every step belongs to the newest run of
// its direction within WINDOW candles and prints ONCE per run (the first candle that qualifies). marks(i) depends only on candles <= i, so a
// candle's letters are decided at its close; the host records them (Store) and redraws from the record - no repaint.
#pragma once
#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace seq {
static const char* const VERSION = "1.3.0";
static const int WINDOW = 8;            // candles after the run in which its I / H / HL / F can print (HitBack.h H_CANDLES)
static const double FUEL_X = 1.5;       // Big fuel (TurnBox.h fuelWord)
static const double USED_X = 0.75;      // a push on a burst under this = the stops are used up (TurnBox.h)
static const int PER_CANDLE = 2;        // letters drawn per candle at most (all are recorded)
static const size_t KEEP = 4000, TRIM_AT = 5000;
enum Code { SR = 0, LSR = 1, I = 2, H = 3, HL = 4, U = 5, F = 6, E = 7, NCODE = 8 };   // in order of priority
inline const char* name(int c) { static const char* const n[NCODE] = { "SR", "LSR", "I", "H", "HL", "U", "F", "E" }; return c >= 0 && c < NCODE ? n[c] : ""; }
inline int codeOf(const std::string& s) { for (int c = 0; c < NCODE; ++c) if (s == name(c)) return c; return -1; }

struct Mark { int code = 0; int dir = 0; long long v = 0; };   // v: F = the losing side's lots beyond the level, SR = the level (ticks); 0 = none
inline bool operator==(const Mark& a, const Mark& b) { return a.code == b.code && a.dir == b.dir; }
struct Run { bool ok = false; double px = 0; bool key = true; };   // a stop run ON the candle (its level / swing price)

inline bool bigFuel(long long lots, double pxLots, double norm, double close, int dir) {   // lots = the losing side's lots beyond the level; pxLots = sum lots x price
    if (lots <= 0 || !(norm > 0)) return false;
    const double avg = pxLots / (double)lots, under = dir > 0 ? close - avg : avg - close;
    return under > 0 && (double)lots / norm >= FUEL_X;
}

// Src: ok(k) candle known; c(k) / l(k) / h(k) its close / low / high; run(k, dir) the stop run on candle k against dir's losers; hl(k, dir) the
// defender's book pressure met on k; burst(k, dir) the stops' side burst of small orders on k (x normal, < 0 = unknown); hb(k, dir) the H mark on k; fuel(k0, k, dir) big fuel of the run of candle k0 as of candle k; e(k, dir) an E on k
template <class Src>
inline std::vector<Mark> marks(const Src& S, int i, int first) {
    std::vector<Mark> out; if (i < first || !S.ok(i)) return out;
    auto add = [&](int code, int dir) { Mark m; m.code = code; m.dir = dir; out.push_back(m); };
    for (int dir = 1; dir >= -1; dir -= 2) {
        if (S.e(i, dir)) add(E, dir);
        int k = -1; Run R;
        for (int q = i; q >= first && q >= i - WINDOW; --q) { if (!S.ok(q)) continue; const Run r = S.run(q, dir); if (r.ok) { k = q; R = r; break; } }
        if (k < 0) continue;
        if (k == i) add(R.key ? SR : LSR, dir);
        auto firstIs = [&](int from, int code) -> bool {   // is candle i the FIRST of from..i that qualifies for the step
            for (int j = from; j <= i; ++j) { if (!S.ok(j)) continue; bool y = false;
                if (code == I) y = dir > 0 ? S.c(j) > R.px : S.c(j) < R.px;
                else if (code == HL) y = S.hl(j, dir) && (dir > 0 ? S.l(j) <= R.px : S.h(j) >= R.px);
                else if (code == H) y = S.hb(j, dir);
                else if (code == F) y = S.fuel(k, j, dir);
                else if (code == U) { const double bx = j > k && (dir > 0 ? S.l(j) < R.px : S.h(j) > R.px) ? S.burst(j, dir) : -1.0; y = bx >= 0 && bx < USED_X; }
                if (y) return j == i; }
            return false; };
        if (firstIs(k, I)) add(I, dir);
        if (firstIs(k, H)) add(H, dir);
        if (firstIs(k, HL)) add(HL, dir);
        if (firstIs(k, U)) add(U, dir);
        if (firstIs(k, F)) add(F, dir);
    }
    std::stable_sort(out.begin(), out.end(), [](const Mark& a, const Mark& b) { return a.code < b.code; });
    return out;
}

// ---- the layout: two rows, a letter goes in the first row where it does not touch the letter before it; at most PER_CANDLE per candle ----
struct Item { int x = 0, w = 0; long long key = 0; Mark m; };       // x = the candle's centre (px), w = the text width
struct Placed { int l = 0, row = 0; Mark m; };
inline std::vector<Placed> layout(const std::vector<Item>& items, int rows = 2, int gap = 2) {   // items: by candle (left to right), then by priority
    std::vector<Placed> out; std::vector<int> right((size_t)std::max(1, rows), INT_MIN / 2); long long curKey = LLONG_MIN; int n = 0;
    for (const Item& it : items) { if (it.key != curKey) { curKey = it.key; n = 0; } if (n >= PER_CANDLE) continue;
        const int l = it.x - it.w / 2;
        for (int r = 0; r < (int)right.size(); ++r) if (l >= right[(size_t)r] + gap) { Placed p; p.l = l; p.row = r; p.m = it.m; out.push_back(p); right[(size_t)r] = l + it.w; ++n; break; } }
    return out;
}

// ---- the record: RevRead\seq-<MKT>-<spb>.txt   "SEQ|1" / "W|<key>" (every candle up to it is decided) / "<key>|<code>|<dir>" ----
struct Store { std::map<long long, std::vector<Mark> > m; long long water = 0; };
inline bool num(const std::string& t, long long& v) { if (t.empty() || t.size() > 18) return false; char* e = nullptr; const long long x = std::strtoll(t.c_str(), &e, 10); if (!e || *e) return false; v = x; return true; }
inline Store load(const std::string& text, long long* bad = nullptr) {
    Store S; long long nb = 0; size_t p = 0; bool head = false;
    while (p < text.size()) { size_t q = text.find('\n', p); if (q == std::string::npos) q = text.size(); std::string ln = text.substr(p, q - p); p = q + 1;
        if (!ln.empty() && ln.back() == '\r') ln.pop_back();
        if (ln.empty()) continue;
        if (!head) { if (ln != "SEQ|1") { if (bad) *bad = 1; return Store(); } head = true; continue; }
        const size_t a = ln.find('|'); if (a == std::string::npos) { ++nb; continue; }
        const std::string f0 = ln.substr(0, a), rest = ln.substr(a + 1); long long k = 0;
        if (f0 == "W") { if (num(rest, k) && k > S.water) S.water = k; else if (!num(rest, k)) ++nb; continue; }
        const size_t b = rest.find('|'); long long d = 0, val = 0; const int code = b == std::string::npos ? -1 : codeOf(rest.substr(0, b));
        std::string ds = b == std::string::npos ? std::string() : rest.substr(b + 1), vs; const size_t c2 = ds.find('|');
        if (c2 != std::string::npos) { vs = ds.substr(c2 + 1); ds = ds.substr(0, c2); }
        if (!num(f0, k) || k <= 0 || code < 0 || !num(ds, d) || (d != 1 && d != -1) || (c2 != std::string::npos && (!num(vs, val) || val < 0))) { ++nb; continue; }
        Mark m; m.code = code; m.dir = (int)d; m.v = val; std::vector<Mark>& v = S.m[k]; if (std::find(v.begin(), v.end(), m) == v.end()) v.push_back(m); }
    if (bad) *bad = nb;
    return S;
}
inline std::string dump(const Store& S) {
    std::string o = "SEQ|1\nW|" + std::to_string(S.water) + "\n";
    for (const auto& kv : S.m) for (const Mark& m : kv.second) o += std::to_string(kv.first) + "|" + name(m.code) + "|" + std::to_string(m.dir) + (m.v > 0 ? "|" + std::to_string(m.v) : std::string()) + "\n";
    return o;
}
inline void trim(Store& S) {
    if (S.m.size() <= TRIM_AT) return;
    while (S.m.size() > KEEP) S.m.erase(S.m.begin());
}
// decide candle `key` (newer than the watermark only): its marks join the record; -> true when the record changed
inline bool decide(Store& S, long long key, const std::vector<Mark>& v) {
    if (key <= S.water) return false;
    S.water = key;
    if (!v.empty()) { S.m[key] = v; trim(S); }
    return true;
}

// ---- the Stop Run line's detail: what followed the run (its direction only), in the order it happened ----
struct Step { int code = 0; int dir = 0; std::string at; };   // at = the candle's clock ("8:06 PM")
inline std::vector<std::string> detail(const std::vector<Step>& st, int dir) {
    std::vector<std::string> out;
    for (const Step& s : st) { if (s.dir != dir) continue;
        if (s.code == U) out.push_back("stops used up " + s.at);
        else if (s.code == HL) out.push_back(std::string(dir > 0 ? "bids" : "offers") + " built " + s.at);
        else if (s.code == H) out.push_back("hit back " + s.at);
        else if (s.code == F) out.push_back("big fuel " + s.at);
        else if (s.code == E) out.push_back("exhaustion " + s.at);
        else if (s.code == I) out.push_back("reclaimed " + s.at); }
    return out;
}
}  // namespace seq
