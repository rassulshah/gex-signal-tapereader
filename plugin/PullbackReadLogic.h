// PullbackReadLogic.h 1.0.0 (2026-12-04 21:02 CT, Limit Profile 2.86.0) - the two read boxes under the candles, bottom centre, side by side:
//   LIMITS   who is in control (line 1), then the buyers and the sellers from the last closed candle's Lmt change: how big (Light under 1.0x /
//            Moderate 1.0-2.0x / Big 2.0x+ of the normal biggest row = the median biggest added row of the 10 candles before the Rly / Cob extreme),
//            where (the two biggest rows), how much was added and filled, and what was pulled
//   OPTIONS  call resistance (line 1) and put support (line 2): OptVolLogic::sideLine
// Rassul 2026-12-04 19:58-20:35 CT: "you see how you mention buyers accumulating and then you can indicate the magnitude", "the first box will be
// describing the limit and the second box will be describing the options activity ... the interaction between buyers and sellers", 20:30 "put the
// verdict on the top", 20:31 "for options, put resistance on top and support below", 20:32 "get rid of line 3 options", 21:02 "build all"
// (mockup claude.ai/artifact/N5dsKA1ufQ3xgqf9wifq9r). Facts only - the read is not yet scored (the nightly scores it once it is recorded).
// SDK-free; tests_lqz/t_pbr.cpp.
#pragma once
#include "LimitColLogic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace pbr {

static const char* const VERSION = "1.0.0";
static const double LIGHT = 1.0, BIG = 2.0;   // Light under 1.0x, Moderate 1.0 - 2.0x, Big 2.0x+
static const int BASE_BARS = 10;

struct Line { std::string text; int col = 0; };   // col 1 green, -1 red, 0 grey
struct Box { std::string head; std::vector<Line> lines; };

inline const char* sizeWord(double r) { return r < LIGHT ? "Light" : r < BIG ? "Moderate" : "Big"; }
inline std::string ratio(double r) { char b[16]; std::snprintf(b, sizeof b, "%.1fx", r); return b; }
inline std::string num(long long n) { char b[32]; const long long a = n < 0 ? -n : n;
    if (a >= 1000) std::snprintf(b, sizeof b, "%s%lld,%03lld", n < 0 ? "-" : "", a / 1000, a % 1000); else std::snprintf(b, sizeof b, "%lld", n); return b; }
// the median of the positive values (the normal biggest row); 0 = none
inline double medianPos(std::vector<long long> v)
{
    v.erase(std::remove_if(v.begin(), v.end(), [](long long q) { return q <= 0; }), v.end()); if (v.empty()) return 0;
    std::sort(v.begin(), v.end()); const size_t n = v.size(); return n % 2 ? (double)v[n / 2] : 0.5 * ((double)v[n / 2 - 1] + (double)v[n / 2]);
}
// "7404-05": a row of whole points shows the low and the high's last two digits; smaller rows both prices in full
using PxText = std::function<std::string(long long)>;   // ticks -> the chart's price text
inline std::string rowText(const lmc::CRow& x, double tick, const PxText& px)
{
    const double lo = (double)x.lo * tick, hi = (double)(x.lo + x.ticks - 1) * tick;
    if (x.ticks * tick >= 1.0 - 1e-9 && tick > 0) {
        const long long a = (long long)std::floor(lo + 1e-9), b = (long long)std::floor(hi + 1e-9); char s[48];
        if (a == b) { std::snprintf(s, sizeof s, "%lld", a); return s; }
        if (a / 100 == b / 100) std::snprintf(s, sizeof s, "%lld\x96%02lld", a, b % 100); else std::snprintf(s, sizeof s, "%lld\x96%lld", a, b);
        return s; }
    return x.ticks <= 1 ? px(x.lo) : px(x.lo) + "\x96" + px(x.lo + x.ticks - 1);
}
struct Side { std::vector<lmc::CRow> in, out; };   // in = added (net > 0, biggest first), out = pulled (net < 0, most first)
inline Side split(const lmc::Chg& c, int side, int tpr)
{
    Side S; for (const lmc::CRow& x : lmc::chgRows(c, side, LLONG_MIN / 4, LLONG_MAX / 4, tpr)) { if (x.net > 0) S.in.push_back(x); else if (x.net < 0) S.out.push_back(x); }
    std::sort(S.in.begin(), S.in.end(), [](const lmc::CRow& a, const lmc::CRow& b) { return a.net > b.net; });
    std::sort(S.out.begin(), S.out.end(), [](const lmc::CRow& a, const lmc::CRow& b) { return a.net < b.net; });
    return S;
}
// the LIMITS box; baseB / baseA = the normal biggest added row per candle (bids / offers, 0 = not known yet: the candle's own median row)
inline Box limitsBox(const lmc::Chg& c, int tpr, double tick, double baseB, double baseA, const PxText& px, const std::string& head)
{
    Box X; X.head = head; const Side B = split(c, 0, tpr), A = split(c, 1, tpr);
    auto base = [&](const Side& s, double b) { if (b > 0) return b; std::vector<long long> v; for (const lmc::CRow& x : s.in) v.push_back(x.net); const double m = medianPos(v); return m > 0 ? m : 1.0; };
    const double bB = base(B, baseB), bA = base(A, baseA);
    // buyers: the rows that filled first (accumulating = bids bought into), else the biggest added
    std::vector<lmc::CRow> filled; for (const lmc::CRow& x : B.in) if (x.fill > 0) filled.push_back(x);
    const double rB = B.in.empty() ? 0 : (double)B.in[0].net / bB;
    std::string bl;
    if (!B.in.empty()) {
        const std::vector<lmc::CRow>& L = filled.empty() ? B.in : filled;
        bl = std::string(sizeWord(rB)) + " buyers " + (filled.empty() ? "adding bids" : "accumulating") + " (" + ratio(rB) + ") at ";
        for (size_t i = 0; i < L.size() && i < 2; ++i) bl += (i ? ", " : "") + rowText(L[i], tick, px) + " (+" + num(L[i].net) + (L[i].fill > 0 ? ", " + num(L[i].fill) + " filled" : std::string()) + ")"; }
    else bl = "Buyers quiet";
    if (!B.out.empty()) bl += "; bids pulled at " + rowText(B.out[0], tick, px) + " (" + num(B.out[0].net) + ")";
    // sellers: stacking (the biggest added row beats the most pulled) or pulling
    const bool stack = !A.in.empty() && (A.out.empty() || A.in[0].net >= -A.out[0].net), pull = !stack && !A.out.empty();
    const double rA = stack ? (double)A.in[0].net / bA : pull ? (double)(-A.out[0].net) / bA : 0;
    std::string sl;
    if (stack) { sl = std::string(sizeWord(rA)) + " sellers stacking (" + ratio(rA) + ") at ";
        for (size_t i = 0; i < A.in.size() && i < 2; ++i) sl += (i ? ", " : "") + rowText(A.in[i], tick, px) + " (+" + num(A.in[i].net) + ")";
        if (!A.out.empty()) sl += "; offers pulled at " + rowText(A.out[0], tick, px) + " (" + num(A.out[0].net) + ")"; }
    else if (pull) { sl = std::string(sizeWord(rA)) + " sellers pulling (" + ratio(rA) + ") at ";
        for (size_t i = 0; i < A.out.size() && i < 2; ++i) sl += (i ? ", " : "") + rowText(A.out[i], tick, px) + " (" + num(A.out[i].net) + ")";
        if (!A.in.empty()) sl += "; stacked at " + rowText(A.in[0], tick, px) + " (+" + num(A.in[0].net) + ")"; }
    else sl = "Sellers quiet";
    // the verdict (the mockup's rule): buyers' strength vs the sellers' (stacking +, pulling -)
    const double bs = B.in.empty() ? 0 : rB, ss = stack ? rA : pull ? -rA : 0;
    Line v;
    if (bs >= 1.0 && ss <= 0) { v.text = "Buyers in control \x97 accumulating while sellers pull"; v.col = 1; }
    else if (ss > bs) { v.text = "Sellers in control \x97 stacking ahead of price"; v.col = -1; }
    else if (bs > ss) { v.text = "Buyers holding \x97 accumulating against the sellers"; v.col = 1; }
    else { v.text = "Balanced"; v.col = 0; }
    X.lines.push_back(v);
    Line l2; l2.text = bl; l2.col = B.in.empty() ? 0 : 1; X.lines.push_back(l2);
    Line l3; l3.text = sl; l3.col = stack ? -1 : 0; X.lines.push_back(l3);
    return X;
}
// the zone: P and the PS strike together when they are within 0.5 ATR, else P alone; state of the last price against it
struct Zone { bool ok = false; double lo = 0, hi = 0; };
inline Zone zone(double p, double ps, double atrPx)
{
    Zone z;
    if (!(p > 0)) return z;
    z.ok = true; z.lo = z.hi = p;
    if (ps > 0 && atrPx > 0 && std::fabs(ps - p) <= 0.5 * atrPx) { z.lo = std::min(p, ps); z.hi = std::max(p, ps); }
    return z;
}
inline const char* zoneState(const Zone& z, int dir, double last, double tick)
{
    if (!z.ok) return "";
    const double e = tick * 0.5;
    if (dir > 0) return last > z.hi + e ? "not reached" : last >= z.lo - e ? "testing" : "below";
    return last < z.lo - e ? "not reached" : last <= z.hi + e ? "testing" : "above";
}
inline std::string zoneText(const Zone& z, double tick, const PxText& px)
{
    if (!z.ok || !(tick > 0)) return "";
    lmc::CRow r; r.lo = (long long)std::llround(z.lo / tick); r.ticks = (int)(std::llround(z.hi / tick) - r.lo + 1);
    if (r.ticks <= 1) return px(r.lo);
    if (std::fabs(z.lo - std::floor(z.lo)) < 1e-9 && std::fabs(z.hi - std::floor(z.hi)) < 1e-9) {   // whole points: 7400-03
        const long long a = (long long)z.lo, b = (long long)z.hi; char s[48];
        if (a / 100 == b / 100) std::snprintf(s, sizeof s, "%lld\x96%02lld", a, b % 100); else std::snprintf(s, sizeof s, "%lld\x96%lld", a, b);
        return s; }
    return px(r.lo) + "\x96" + px(r.lo + r.ticks - 1);
}
inline std::string clock12(int ctMin)   // "10:27 AM"
{
    ctMin = ((ctMin % 1440) + 1440) % 1440; const int h = ctMin / 60, m = ctMin % 60; char b[16];
    std::snprintf(b, sizeof b, "%d:%02d %s", (h + 11) % 12 + 1, m, h < 12 ? "AM" : "PM"); return b;
}
// word wrap to maxW pixels: continuation lines start under the text (the caller indents them)
using TextW = std::function<int(const std::string&)>;
inline std::vector<std::string> wrap(const std::string& s, int maxW, const TextW& tw)
{
    std::vector<std::string> out; std::string cur; size_t i = 0;
    while (i < s.size()) { size_t j = s.find(' ', i); if (j == std::string::npos) j = s.size();
        const std::string w = s.substr(i, j - i); const std::string t = cur.empty() ? w : cur + " " + w;
        if (!cur.empty() && tw(t) > maxW) { out.push_back(cur); cur = w; } else cur = t;
        i = j + 1; }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

}  // namespace pbr
