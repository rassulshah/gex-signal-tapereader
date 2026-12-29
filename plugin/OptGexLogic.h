// OptGexLogic.h 1.5.0 (2026-12-26, lsOptionsProfile 3.17.0: every bar starts at the left and points to price; 1.4.0, lsOptionsProfile 3.16.0: as MenthorQ's Net GEX page; 1.3.1, 2026-12-25, lsOptionsProfile 3.10.1: per 5 points on ES, 10 on NQ; 1.3.0, lsOptionsProfile 3.10.0: ES / NQ in contracts of the future; 1.2.0, 2026-12-24, lsOptionsProfile 3.9.0: every market has the column; 1.1.0, lsOptionsProfile 3.8.1: stays on after the close with MenthorQ's last reading, Rassul 17:46 / 17:48 CT "ok lets add this"; 1.0.0: lsOptionsProfile 3.8.0): the "GEX" column behind the volume bars of the ES Options Profile - the market makers' net GEX at every SPX strike.
// Rassul 2026-12-24: 16:44 CT "now for spx i wnat to create a secone column behingd the bars that have net gex and net vex for the level", "use the prism mm model"; 16:46 "pointed toward price
// whetehr it is postive value or negative"; 16:50 "1 coll"; 16:51 "make them the same height as the volume bars"; 16:53 "lets first try only net gex"; 16:55 "add the number labels".
//   1.5.0    + mG (19:29 / 19:33 CT): in the middle of the bar of the strike with the biggest net GEX of all
//            Rassul 2026-12-26 19:08 CT "why are there two column under netgex", 19:12 "both positive and negative gamma should be facing price": no zero line in the middle any more, every bar starts at the
//            column's left edge and points right, to price: green = positive, red = negative, the amount after the bar. The column is 88 px wide (was 142)
//   1.4.0    Rassul 2026-12-26 08:49 CT "for the gamma profile , i want to see the gamma like in menthorq": MenthorQ's own dollars on every market and its picture (Options > Exposure > Net GEX): a zero line in the middle,
//            positive = green to the right, negative = red to the left, the amount at the end of the bar, "Net GEX" on top. The contracts of 1.3.x are no longer drawn (contractsOf stays, tested)
//   1.3.1    Rassul 2026-12-25 08:11 CT "i think yes, but can you double check with chatgpt and gemini" (per 5 points on ES, 10 on NQ = one strike to the next, instead of per point): the same number x 5 (x 10).
//            ChatGPT: per 5; Gemini: per 1 (gamma changes near expiry). Measured by repricing 18 SPX readings of 12-22 .. 12-24: strikes within 5 points of price are 0-10% off, 5-10 points 3-25% (40% in
//            the last 30 minutes); further away the strike's own amount is bigger (1.2-4x past 15 points) and the number grows as price comes closer
//   1.3.0    Rassul 2026-12-25 07:36 CT "in the gex column, can you determine the amount the mm will have to hedge instead. for example , on the positive gamma , can you indicate the amount of
//            contracts the market maker will have to buy at that price", 07:48 "just goto this strike version", 07:53 "shouldn't we be consistent with menthorq": ES and NQ show MenthorQ's own number
//            of the strike as contracts of the future for a 1-point move: net GEX $ / (50 ES, 20 NQ x price). MenthorQ's GEX is $ of delta per 1.00 of the index, one future is 50 (20) x price $
//            of delta, so the two always agree and can be checked by hand (12-24 11:34 AM, 7488: +14.0M / (50 x 7492.75) = 37). Asked per 1 or per 5 points: "Per 1 point" (08:00 CT). Exact per point of the
//            index; per point of the future it is 0.8% less (review), left out so that it is MenthorQ's number
//            + green = the market makers BUY when price gets there, - red = they SELL: a strike at or under price is reached falling (positive gamma buys), one over price rising (positive gamma sells,
//            negative gamma buys). Which strikes are over price is looked at again when price has moved more than a point (ES; 4 NQ), so the strike at price does not change sides with every tick. Under half a contract: no number.
//            It is this strike's share at the present price, not the whole book's and not a forecast. The other markets keep "GEX": the dealers' side is an assumption there
//   1.2.0    Rassul 2026-12-24 19:01 CT "for the other markets you can just use the regular model with net gex", 19:03 "use the ndx prism conversion to nq which is 10 min delayed ?":
//            NQ = NDX's Prism (market makers) at NQ prices, the same PZNG row, a reading every 10 minutes (bright up to 25 minutes, idxMaxAge); gold, crude, copper, natgas, the euro = MenthorQ's
//            regular model, the future's own options (gold + GLD): the file's OVG row, the same grid as the volume bars beside it (fromSnap), on exactly while that grid is in use (olp::usable)
//            why Prism where it exists: the regular model assumes the dealers' side; at 55% of the SPX strikes near price (16 readings) and 45% of NQ's (13) its colour was the market makers' real one
//   data     MenthorQ's Prism for SPX (market makers), net GEX of every expiry added up at each strike = the number in MenthorQ's own Net GEX panel (checked 2026-12-24 12:14 PM CT: 24 of 24
//            strikes the same). lra.mq_prism writes it: PZNG|<CT sec-of-day>|<date>|<strike at the future's price>:<net GEX in $ thousands>,...   the newest answer only
//   bars     (1.5.0) from the left edge to the right, toward price: green = positive, red = negative, a gray tick = none; as high as the volume bars; length against the biggest one on the chart
//   number   as MenthorQ writes it ($: "2.9M", "-30K", "-23.5M", "-126M"), at the end of the bar (1.4.0); bold from 35% of the biggest. Strikes closer together than a line of text: the biggest first, nothing on top of each other
//   when     ES (as 1.1.0): always the newest answer, and only when the "30 min | Day" column still fits beside it. While SPX trades (holidays and noon closes known: ovl::tradeDay, closeSec) an answer over 12
//            minutes old is drawn dim; (1.6.0) an earlier day's is not drawn from 8:30 AM on, only the title stands (was: dim); closed = the last session's closing answer as MenthorQ's panel shows it, dim when it is from before the close. Over 6 days old: no column
//   MEASURED not yet: whether a strike with a big net GEX holds is an open question (Rassul wants to see it first)
// SDK-free; tests_optprofile/t_gex.cpp.
#pragma once
#include "OptLeftLogic.h"

namespace ogx {

static const char* const VERSION = "1.7.1";   // (1.7.1, 2026-12-29, the independent review Rassul asked for 13:06 CT) the total without jumps, room for the ratios
// was static const char* const VERSION = "1.7.0";   // (1.7.0, Rassul 2026-12-29 12:49 CT "review the netGex as well . because the size of the gamma is very important", 13:02 "ok but it thinkj a ratio would also help", mockups net_gex_total, net_gex_ratio) the title: "GEX" and the total of the strikes near price; from BIG_X a strike's size against the average strike under its amount
// was static const char* const VERSION = "1.6.0";   // (1.6.0, Rassul 2026-12-28 08:43 / 08:51 CT "are you getign the net gex and options from spx", "ok..") from 8:30 AM an earlier day's net GEX is not drawn (state 3: the column with its title only) until the day's first reading; was "1.5.0"
static const int W = 88, HEAD_H = 22, ZERO_X = 3, BAR_MAX = 38, BAR_H = 6, TXT_H = 15, TXT_GAP = 3;   // (1.5.0) W = the edge (ZERO_X), the longest bar, the gap and "-23.5M" in bold 10 pt (7 px a letter); was 142, 71, 25: two sides
static const int TITLE_X = 33, RATIO_DY = 15;   // (1.7.0) "GEX" ends at TITLE_X, its total begins 4 px on; the ratio stands RATIO_DY under the amount
static const int MG_H = 13, MG_FS = 8;   // (1.5.0) the bar of the strike with the biggest net GEX of all is taller, "mG" in its middle
static const long long MAX_AGE = 12 * 60, MAX_AGE_NQ = 25 * 60, KEEP = 6 * 86400;
static const unsigned C_PUT_DIM = 0x00338A55, C_CALL_DIM = 0x00B04545;   // as the 30 min column's weak numbers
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

// (1.2.0) which markets take the market makers' row (Prism) and how old a reading may be there
inline bool isIndex(const std::string& mkt) { return mkt == "ES" || mkt == "NQ"; }
inline long long idxMaxAge(const std::string& mkt) { return mkt == "NQ" ? MAX_AGE_NQ : MAX_AGE; }
// (1.2.0) the other markets: MenthorQ's regular net GEX of the file's newest grid ($ -> $ millions); a strike with none is left out
inline void fromSnap(Feed& F, const std::vector<double>& k, const std::vector<double>& gex, long long t)
{
    F.clear(); if (t <= 0 || k.empty() || k.size() != gex.size()) return;
    std::vector<std::pair<double, double> > v;
    for (size_t i = 0; i < k.size(); ++i) { if (!std::isfinite(k[i]) || !std::isfinite(gex[i]) || k[i] <= 0) return; if (std::fabs(gex[i]) >= 500) v.push_back(std::make_pair(k[i], gex[i] / 1e6)); }
    if (v.empty()) return; F.v.swap(v); F.t = t;
}

// 2 = MenthorQ's current reading, 1 = an older one (dim), 3 = (1.6.0) SPX trades and the reading is an earlier day's: the empty column, 0 = nothing to show; why = the status file's word
inline int stateOf(const Feed& F, long long nowKey, std::string& why, long long maxAge = MAX_AGE)
{
    if (!F.ok()) { why = "no net GEX in the file"; return 0; }
    const long long age = nowKey - F.t; if (nowKey <= 0 || age < -300 || age > KEEP) { why = "net GEX is " + std::to_string(age / 3600) + " hours old"; return 0; }
    const long long d = nowKey / 86400, sod = nowKey % 86400; const bool td = ovl::tradeDay(d);
    if (td && sod >= 30600 && sod <= ovl::closeSec(d) && F.t / 86400 < d) { why = "waiting for the first reading of the day"; return 3; }   // (1.6.0)
    if (td && sod >= 30600 && sod <= ovl::closeSec(d)) { why = age <= maxAge ? "live" : "old " + std::to_string(age / 60) + " min"; return age <= maxAge ? 2 : 1; }   // SPX trades
    long long last = d; if (!(td && sod > ovl::closeSec(d))) { do --last; while (!ovl::tradeDay(last)); }   // the last session
    const bool ok = age <= maxAge || F.t >= last * 86400 + ovl::closeSec(last); why = ok ? "last reading (closed)" : "from before the last close"; return ok ? 2 : 1;   // (review) one from before the close still has the expired options in it
}

// (1.7.0) near price = within 0.4 of a normal day (em, MenthorQ's expected move; not known: 0.35% of price), two strike steps at least. Net = the sum, + or -; n = how many strikes
static const double NEAR_EM = 0.4, NEAR_PCT = 0.0035, BIG_X = olp::BIG_X;
struct Near { bool ok = false; double net = 0, avg = 0; int n = 0; };   // avg = the average strike's |net GEX| within a normal day of price (8 strike steps at least), as the Options column's average strike
inline Near nearOf(const Feed& F, double off, double price, double em)
{
    Near r; if (!F.ok() || !(price > 0) || !std::isfinite(price) || !std::isfinite(off)) return r; std::vector<double> d; for (size_t i = 1; i < F.v.size(); ++i) d.push_back(F.v[i].first - F.v[i - 1].first);
    std::sort(d.begin(), d.end()); const double step = d.empty() ? 0 : d[d.size() / 2]; if (!(em > 0) || !std::isfinite(em)) em = NEAR_PCT / NEAR_EM * price;
    const double a = std::max(NEAR_EM * em, 2 * step) + step * 1e-6, b = std::max(em, olp::NEAR_STEPS * step) + step * 1e-6; double s = 0; int m = 0;
    for (const std::pair<double, double>& q : F.v) { const double x = std::fabs(q.first + off - price), w = step > 0 ? std::max(0.0, std::min(1.0, (a + step / 2 - x) / step)) : x <= a ? 1.0 : 0.0; if (w > 0) { r.net += w * q.second; ++r.n; }   // (1.7.1, the review: at the edge one tick moved the total by a whole strike, up to $60M) the strike at the edge counts in part, so the total moves smoothly
        if (x <= b && std::fabs(q.second) >= 0.0005) { s += std::fabs(q.second); ++m; } }
    r.avg = m > 0 ? s / m : 0; r.ok = r.n > 0; return r;
}

inline std::string numText(double m)   // $ millions, written as MenthorQ's own panel: 2.9M, -30K, -23.5M, 404K, 126M, 1.2B
{
    char b[32]; const double a = std::fabs(m); if (a < 0.0005) return "0";
    if (a < 0.9995) std::snprintf(b, sizeof b, "%.0fK", m * 1000); else if (a < 99.95) std::snprintf(b, sizeof b, "%.1fM", m); else if (a < 999.5) std::snprintf(b, sizeof b, "%.0fM", m);
    else if (a < 99950) std::snprintf(b, sizeof b, "%.1fB", m / 1000); else std::snprintf(b, sizeof b, "%.0fB", m / 1000);
    return b;
}

// (1.3.0) ES / NQ: dollars of delta in one future per 1.00 of its price; 0 = the market keeps its GEX in dollars
inline double pointValue(const std::string& mkt) { return mkt == "ES" ? 50 : mkt == "NQ" ? 20 : 0; }
// (1.3.1) the move the contracts are for: one strike to the next
inline int movePts(const std::string& mkt) { return mkt == "ES" ? 5 : mkt == "NQ" ? 10 : 1; }
// the feed ($ millions of net GEX) as contracts per pts points the market makers trade when price gets to the strike, + = buy; empty = no price
inline double sidePrice(double was, double px, const std::string& mkt) { return std::isfinite(was) && was > 0 && std::fabs(px - was) <= (mkt == "NQ" ? 4.0 : 1.0) ? was : px; }   // (review) the price the sides are taken from
inline Feed contractsOf(const Feed& G, double off, double price, double mult, double side = 0, int pts = 1)
{   if (!(side > 0)) side = price;
    Feed F; if (!G.ok() || !std::isfinite(price) || price <= 0 || !(mult > 0) || pts < 1) return F; F = G;
    for (std::pair<double, double>& q : F.v) { const double n = q.second * 1e6 * pts / (mult * price); q.second = q.first + off > side ? -n : n; }
    return F;
}
inline std::string contractsText(double v)   // +336  -4  0  +1,250  +12.5K
{
    const long long n = std::llround(std::fabs(v)); if (n == 0) return "0"; const char* sg = v > 0 ? "+" : "-"; char b[32];
    if (n >= 99950) std::snprintf(b, sizeof b, "%s%.0fK", sg, n / 1000.0); else if (n >= 9950) std::snprintf(b, sizeof b, "%s%.1fK", sg, n / 1000.0);
    else if (n >= 1000) std::snprintf(b, sizeof b, "%s%lld,%03lld", sg, n / 1000, n % 1000); else std::snprintf(b, sizeof b, "%s%lld", sg, n);
    return b;
}

// off = the contract offset of the chart (as the profile's strikes); keep / parts = the HOD / LOD table; F = MenthorQ's net GEX in $ millions
inline olp::Draw column(const Feed& F, double off, const std::function<int(double)>& yOf, const std::function<bool(int, int, int, int)>& keep, int L, int top, int bot, unsigned bg,
                        const std::function<std::vector<std::vector<int> >(int, int, int, int)>& parts, int fs = 10, bool dim = false, bool empty = false, const Near* nr = nullptr)
{
    olp::Draw d; d.l = L; d.r = L + W; if (!F.ok()) { d.why = "no net GEX"; return d; } if (bot - top < HEAD_H + 60) { d.why = "pane too short"; return d; }
    const int zx = L + ZERO_X;
    auto rect = [&](int l, int t, int r, int b, unsigned c) { if (r <= l || b <= t) return; olp::Item i; i.k = 0; i.l = l; i.t = t; i.r = r; i.b = b; i.col = i.fill = c; d.items.push_back(i); };
    auto text = [&](int x, int y, const std::string& s, unsigned c, bool bold, int al) { olp::Item i; i.k = 1; i.l = x; i.t = y; i.s = s; i.col = c; i.bold = bold; i.align = al; i.fs = fs; d.items.push_back(i); };
    auto rule = [&](int l, int t, int r, int b) { olp::Item s; s.k = 2; s.l = l; s.t = t; s.r = r; s.b = b; s.col = olp::C_SEP; d.items.push_back(s); };
    for (const std::vector<int>& q : parts(L, top, L + W, bot)) if (q.size() == 4) rect(q[0], q[1], q[2], q[3], bg);
    for (const std::vector<int>& q : parts(L + W, top, L + W + 1, bot)) if (q.size() == 4 && q[3] > q[1]) rule(L + W, q[1], L + W, q[3] - 1);
    if (keep(L, top, L + W, top + HEAD_H)) { if (nr && nr->ok && !empty) { const bool z = std::fabs(nr->net) < 0.0005; text(L + TITLE_X, top + 10, "GEX", dim ? olp::C_MUT : olp::C_TXT, true, 1); text(L + TITLE_X + 4, top + 10, numText(nr->net), z ? olp::C_MUT : nr->net > 0 ? (dim ? C_PUT_DIM : olp::C_PUT) : dim ? C_CALL_DIM : olp::C_CALL, true, 0); d.total = true; }   // (1.7.0)
        else text(L + W / 2, top + 10, "Net GEX", dim ? olp::C_MUT : olp::C_TXT, true, 2); rule(L, top + HEAD_H - 1, L + W - 1, top + HEAD_H - 1); }
    if (empty) { d.ok = true; return d; }   // (1.6.0) the day's first reading is not here yet
    struct P { int y; double v; }; std::vector<P> p, on; double mx = 0;
    for (const std::pair<double, double>& q : F.v) { const int y = yOf(q.first + off); if (y < top + HEAD_H + 9 || y > bot - 9 || !keep(L, y - 8, L + W, y + 8)) { ++d.hidden; continue; } p.push_back(P{ y, q.second }); mx = std::max(mx, std::fabs(q.second)); }
    std::stable_sort(p.begin(), p.end(), [](const P& a, const P& b) { return std::fabs(a.v) > std::fabs(b.v); });   // the biggest first: with no room for all, they are the ones that stay
    // (1.5.0, Rassul 2026-12-26 19:29 CT "move the mg to the gamma profile instead", 19:33 "you can put mG in the middle of the gamma bar") mG = the strike with the biggest net GEX, + or -, of ALL
    // strikes: when it is on the screen its bar (the longest one) is taller and carries "mG"; rows too close for that = the plain bar
    double bv = 0; int by = 0, near = 1000; for (const std::pair<double, double>& q : F.v) if (std::fabs(q.second) > std::fabs(bv)) { bv = q.second; by = yOf(q.first + off); } for (const P& q : p) if (q.y != by) near = std::min(near, std::abs(q.y - by));
    std::vector<int> yb, yt; auto free = [](const std::vector<int>& v, int y, int gap) { for (int q : v) if (std::abs(q - y) < gap) return false; return true; }; auto wOf = [&](double v) { return std::max(2, mx > 0 ? (int)std::lround(BAR_MAX * std::fabs(v) / mx) : 0); };
    for (const P& q : p) { if (!free(yb, q.y, BAR_H + 1)) { ++d.hidden; continue; } yb.push_back(q.y); on.push_back(q); ++d.shown;
        const bool z = std::fabs(q.v) < 0.0005, up = z || q.v > 0; const unsigned c = z ? olp::C_MUT : up ? (dim ? C_PUT_DIM : olp::C_PUT) : dim ? C_CALL_DIM : olp::C_CALL;
        const int w = wOf(q.v), t = q.y - BAR_H / 2;
        if (q.y == by && q.v == bv && std::fabs(bv) >= 0.0005 && near >= MG_H / 2 + BAR_H / 2 + 2) { const int t2 = q.y - MG_H / 2; rect(zx, t2, zx + w, t2 + MG_H, c); d.mg = true;
            olp::Item i; i.k = 1; i.l = zx + w / 2; i.t = q.y; i.s = "mG"; i.col = up ? olp::C_BADGE_TXT_G : olp::C_BADGE_TXT_R; i.bold = true; i.align = 2; i.fs = MG_FS; d.items.push_back(i); }
        else rect(zx, t, zx + w, t + BAR_H, c); }
    // the amounts and, from 2.0x, the ratios (1.7.0; 1.7.1, the review: zoomed out and on NQ the ratios had no room): the big strikes' amounts first, then their ratios in white under them, then the other strikes' amounts where there is room
    const double avg = nr && nr->ok ? nr->avg : 0; auto big = [&](const P& q) { return avg > 0 && std::floor(std::fabs(q.v) / avg * 10 + 0.5 + 1e-9) / 10 >= BIG_X - 1e-9; };
    auto amount = [&](const P& q) { if (!free(yt, q.y, TXT_H)) return false; yt.push_back(q.y); const bool z = std::fabs(q.v) < 0.0005; text(zx + wOf(q.v) + TXT_GAP, q.y, numText(q.v), z ? olp::C_MUT : q.v > 0 ? (dim ? C_PUT_DIM : olp::C_PUT) : dim ? C_CALL_DIM : olp::C_CALL, !z && std::fabs(q.v) >= BOLD_SHARE * mx, 0); return true; };
    std::vector<P> rt; for (const P& q : on) if (big(q) && amount(q)) rt.push_back(q);
    for (const P& q : rt) { const int y = q.y + RATIO_DY, w = wOf(q.v); bool room = y + 8 <= bot && keep(L, y - 7, L + W, y + 8) && free(yt, y, 13); for (const P& o : on) if (o.y != q.y && std::abs(o.y - y) < MG_H / 2 + 7 && wOf(o.v) > w) room = false;   // a longer bar would run into it
        if (!room) continue; yt.push_back(y); text(zx + w + TXT_GAP, y, olp::sizeText(std::fabs(q.v) / avg), dim ? olp::C_MUT : olp::C_TXT, true, 0); ++d.dots; }   // white (Rassul 13:05 CT "mybe make the ratio white so it sticks out")
    for (const P& q : on) if (!big(q)) amount(q);
    d.ok = true; return d;
}

inline std::string statusText(const Feed& F, bool con = false, const Near* nr = nullptr)   // the time and the three biggest; (1.7.0) the total near price, the ratios
{
    if (!F.ok()) return "-"; std::vector<std::pair<double, double> > v = F.v; std::stable_sort(v.begin(), v.end(), [](const std::pair<double, double>& a, const std::pair<double, double>& b) { return std::fabs(a.second) > std::fabs(b.second); });
    std::string s = olp::clock12(F.t) + ",strikes " + std::to_string(F.v.size()); for (size_t i = 0; i < v.size() && i < 3; ++i) s += "," + olp::strikeText(v[i].first) + " " + (con ? contractsText(v[i].second) : numText(v[i].second)) + (nr && nr->ok && nr->avg > 0 ? " " + olp::sizeText(std::fabs(v[i].second) / nr->avg) : std::string()); if (nr && nr->ok) s += ",near price " + numText(nr->net) + " (" + std::to_string(nr->n) + " strikes),average strike " + numText(nr->avg); return s;
}

}   // namespace ogx
