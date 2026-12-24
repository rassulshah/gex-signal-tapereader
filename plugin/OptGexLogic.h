// OptGexLogic.h 1.0.0 (2026-12-24, lsOptionsProfile 3.8.0): the "GEX" column behind the volume bars of the ES Options Profile - the market makers' net GEX at every SPX strike.
// Rassul 2026-12-24: 16:44 CT "now for spx i wnat to create a secone column behingd the bars that have net gex and net vex for the level", "use the prism mm model"; 16:46 "pointed toward price
// whetehr it is postive value or negative"; 16:50 "1 coll"; 16:51 "make them the same height as the volume bars"; 16:53 "lets first try only net gex"; 16:55 "add the number labels".
//   data     MenthorQ's Prism for SPX (market makers), net GEX of every expiry added up at each strike = the number in MenthorQ's own Net GEX panel (checked 2026-12-24 12:14 PM CT: 24 of 24
//            strikes the same). lra.mq_prism writes it: PZNG|<CT sec-of-day>|<date>|<strike at the future's price>:<net GEX in $ thousands>,...   the newest answer only
//   bars     from the left edge toward price, green = positive, red = negative, gray = none; as high as the volume bars; length against the biggest one on the chart
//   number   as MenthorQ writes it ($: "2.9M", "-30K", "-23.5M", "-126M"), right of the bar; bold from 35% of the biggest. Strikes closer together than a line of text: the biggest first, nothing on top of each other
//   when     ES only, 8:30 AM - 3:00 PM CT, the answer at most 12 minutes old, and only when the "30 min | Day" column still fits beside it. Otherwise no column and the profile stays at the edge
//   MEASURED not yet: whether a strike with a big net GEX holds is an open question (Rassul wants to see it first)
// SDK-free; tests_optprofile/t_gex.cpp.
#pragma once
#include "OptLeftLogic.h"

namespace ogx {

static const char* const VERSION = "1.0.0";
static const int W = 90, HEAD_H = 22, BAR_X = 6, BAR_MAX = 34, BAR_H = 6, TXT_H = 15, PAD_R = 5;
static const long long MAX_AGE = 12 * 60;
static const size_t MAX_K = 200;
static const double BOLD_SHARE = 0.35;

struct Feed { long long t = 0; std::vector<std::pair<double, double> > v; void clear() { t = 0; v.clear(); } bool ok() const { return t > 0 && !v.empty(); } };   // strike -> net GEX in $ millions

inline bool isRow(const std::string& ln) { return ln.compare(0, 5, "PZNG|") == 0; }
// the row into the feed; anything that does not fit = no feed at all (never half a map)
inline void parseLine(Feed& F, const std::string& ln)
{
    F.clear(); if (!isRow(ln)) return;
    long long s = -1; int y = 0, m = 0, d = 0, used = 0;
    if (std::sscanf(ln.c_str() + 5, "%lld|%d-%d-%d|%n", &s, &y, &m, &d, &used) != 4 || used <= 0 || s < 0 || s >= 86400 || y < 2000 || y > 2100 || m < 1 || m > 12 || d < 1 || d > 31) return;
    std::vector<std::pair<double, double> > v; size_t i = 5 + (size_t)used;
    while (i < ln.size()) { const size_t j = std::min(ln.find(',', i), ln.size()), c = ln.find(':', i); if (c == std::string::npos || c >= j) return;
        const std::string a = ln.substr(i, c - i), b = ln.substr(c + 1, j - c - 1); char *e = nullptr, *g = nullptr; const double k = std::strtod(a.c_str(), &e), x = std::strtod(b.c_str(), &g);
        if (a.empty() || b.empty() || *e != 0 || *g != 0 || !std::isfinite(k) || !std::isfinite(x) || k <= 0 || std::fabs(x) > 1e10 || (!v.empty() && !(k > v.back().first)) || v.size() >= MAX_K) return;
        v.push_back(std::make_pair(k, x / 1000)); if (j == ln.size()) break; i = j + 1; if (i == ln.size()) return; }
    if (v.empty()) return; F.v.swap(v); F.t = ovl::ctKey(y, m, d, s);
}

// "" = it can be shown now, else why not
inline std::string whyNot(const Feed& F, long long nowKey)
{
    if (!F.ok()) return "no net GEX in the file";
    const long long sod = nowKey % 86400; if (nowKey <= 0 || sod < 30600 || sod > 54000) return "outside 8:30 AM - 3:00 PM";
    if (nowKey / 86400 != F.t / 86400) return "net GEX of another day";
    const long long age = nowKey - F.t; return age < -300 || age > MAX_AGE ? "net GEX is " + std::to_string(age / 60) + " min old" : std::string();
}

inline std::string numText(double m)   // $ millions, written as MenthorQ's own panel: 2.9M, -30K, -23.5M, 404K, 126M, 1.2B
{
    char b[32]; const double a = std::fabs(m); if (a < 0.0005) return "0";
    if (a < 0.9995) std::snprintf(b, sizeof b, "%.0fK", m * 1000); else if (a < 99.95) std::snprintf(b, sizeof b, "%.1fM", m); else if (a < 999.5) std::snprintf(b, sizeof b, "%.0fM", m);
    else if (a < 99950) std::snprintf(b, sizeof b, "%.1fB", m / 1000); else std::snprintf(b, sizeof b, "%.0fB", m / 1000);
    return b;
}

// off = the contract offset of the chart (as the profile's strikes); keep / parts = the HOD / LOD table
inline olp::Draw column(const Feed& F, double off, const std::function<int(double)>& yOf, const std::function<bool(int, int, int, int)>& keep, int L, int top, int bot, unsigned bg,
                        const std::function<std::vector<std::vector<int> >(int, int, int, int)>& parts, int fs = 10)
{
    olp::Draw d; d.l = L; d.r = L + W; if (!F.ok()) { d.why = "no net GEX"; return d; } if (bot - top < HEAD_H + 60) { d.why = "pane too short"; return d; }
    auto rect = [&](int l, int t, int r, int b, unsigned c) { if (r <= l || b <= t) return; olp::Item i; i.k = 0; i.l = l; i.t = t; i.r = r; i.b = b; i.col = i.fill = c; d.items.push_back(i); };
    auto text = [&](int x, int y, const std::string& s, unsigned c, bool bold, int al) { olp::Item i; i.k = 1; i.l = x; i.t = y; i.s = s; i.col = c; i.bold = bold; i.align = al; i.fs = fs; d.items.push_back(i); };
    auto rule = [&](int l, int t, int r, int b) { olp::Item s; s.k = 2; s.l = l; s.t = t; s.r = r; s.b = b; s.col = olp::C_SEP; d.items.push_back(s); };
    for (const std::vector<int>& q : parts(L, top, L + W, bot)) if (q.size() == 4) rect(q[0], q[1], q[2], q[3], bg);
    for (const std::vector<int>& q : parts(L + W, top, L + W + 1, bot)) if (q.size() == 4 && q[3] > q[1]) rule(L + W, q[1], L + W, q[3] - 1);
    if (keep(L, top, L + W, top + HEAD_H)) { text(L + W / 2, top + 10, "GEX", olp::C_TXT, true, 2); rule(L, top + HEAD_H - 1, L + W - 1, top + HEAD_H - 1); }
    struct P { int y; double v; }; std::vector<P> p; double mx = 0;
    for (const std::pair<double, double>& q : F.v) { const int y = yOf(q.first + off); if (y < top + HEAD_H + 9 || y > bot - 9 || !keep(L, y - 8, L + W, y + 8)) { ++d.hidden; continue; } p.push_back(P{ y, q.second }); mx = std::max(mx, std::fabs(q.second)); }
    std::stable_sort(p.begin(), p.end(), [](const P& a, const P& b) { return std::fabs(a.v) > std::fabs(b.v); });   // the biggest first: with no room for all, they are the ones that stay
    std::vector<int> yb, yt; auto free = [](const std::vector<int>& v, int y, int gap) { for (int q : v) if (std::abs(q - y) < gap) return false; return true; };
    for (const P& q : p) { if (!free(yb, q.y, BAR_H + 1)) { ++d.hidden; continue; } yb.push_back(q.y); ++d.shown;
        const bool z = std::fabs(q.v) < 0.0005; const unsigned c = z ? olp::C_MUT : q.v > 0 ? olp::C_PUT : olp::C_CALL;
        const int w = std::max(2, mx > 0 ? (int)std::lround(BAR_MAX * std::fabs(q.v) / mx) : 0); rect(L + BAR_X, q.y - BAR_H / 2, L + BAR_X + w, q.y - BAR_H / 2 + BAR_H, c);
        if (free(yt, q.y, TXT_H)) { yt.push_back(q.y); text(L + W - PAD_R, q.y, numText(q.v), c, !z && std::fabs(q.v) >= BOLD_SHARE * mx, 1); } }
    d.ok = true; return d;
}

inline std::string statusText(const Feed& F)   // the time and the three biggest
{
    if (!F.ok()) return "-"; std::vector<std::pair<double, double> > v = F.v; std::stable_sort(v.begin(), v.end(), [](const std::pair<double, double>& a, const std::pair<double, double>& b) { return std::fabs(a.second) > std::fabs(b.second); });
    std::string s = olp::clock12(F.t) + ",strikes " + std::to_string(F.v.size()); for (size_t i = 0; i < v.size() && i < 3; ++i) s += "," + olp::strikeText(v[i].first) + " " + numText(v[i].second); return s;
}

}   // namespace ogx
