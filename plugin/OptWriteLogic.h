// OptWriteLogic.h 3.0.0 (2026-12-23, lsOptionsProfile 3.4.0) - THE LAST 30 MINUTES: at every strike, who sold and who bought the options, the "Last 30 min" column (writing only) beside the
// Options column and the two lines under its title.
// Rassul 2026-12-23: 20:12 CT "should we do it differently like based on the last hour instead of the high ?", 21:02 "go with 30 min which would show the change at multiple strikes letting you know
// where support and resistance is in advance right without requirement structure to form , it may even help identify where the rly will stop"; 19:54 "for es , we use the spx and prism and ... for
// everything else we use menthorq and databento"; 21:46 "lets just stick to  spx" (ES options instead of SPX was the other choice). (2.0.0, never installed: since the wave's high; 1.x: two bars a strike, five lines.)
//   data     ES: MenthorQ's SPX rows and Prism (the market makers' net position: what they end up with, somebody sold), 8:30 AM - 3:00 PM, only while Prism answers.
//            NQ, gold, crude: the live trades of their own options (sold at the bid / bought at the ask). Gas, copper, the euro: too few trades, no column
//   window   the last 30 minutes (at the open: what there is, from 10 minutes on). No wave needed
//   column   one bar a strike, WRITING only (21:56 CT "is it better to only indicate writing for this column"): at / under price the puts written (green, "PW 1.4x"), over price the calls written
//            (red, "CW 1.4x"). Length = the ratio (full at 3x). Bright with its code: new contracts and sold 1.2x+ the bought; dim, no text: a weaker lean (1.1x+) or not new; nothing: bought, even, few
//   new      2%+ of the interest it had 30 minutes ago AND today's volume over the open interest
//   lines    1  the PS badge's strike (a down wave: the CR badge's): "Put writing: Moderate 2.0x ?", "Puts building", "No new puts"
//            2  the calls from price up to half a normal day (a down wave: the puts below): "Call buying: ...", "Call writing: ...", "Calls even 1.0x", "Few calls"
//   MEASURED on the ES' own options (live trades, 57 days, strikes whose volume was over the open interest; outputs/press4 voi60.py), stopped there v normal: puts written 49 of 91 (54% v 43%),
//            puts bought 67 of 116 (58% v 43%, both halves +14 / +16) = no sign of a break; calls written 62 of 121 (51% v 44%), calls bought 62 of 138 (45% v 44%). Volume under the open
//            interest: nothing (398 of 995, 40% v 43%); all strikes, 159 days: nothing (46% v 45%, 50% v 48%). Gold: puts bought at the PS held 3 of 15 (20% v 45%). A mark that left the 30
//            minutes is worth nothing (11 of 40, 28% v 43%): it is not kept. 60 minutes: no better (50% v 44%). SPX with Prism: one day only (2026-12-23), not measured. A hint, no signal
// SDK-free; tests_optprofile/t_two.cpp.
#pragma once
#include "OptLeftLogic.h"
#include "OptLiveLogic.h"
#include "ReinforceLogic.h"

namespace owl {

static const char* const VERSION = "3.0.0";
static const long long WIN_S = 1800, MIN_S = 600, OLD_S = 2700;   // the window; the least there must be of it; a reading gap may stretch it to 45 minutes
static const double DIM_X = 1.1, FULL_X = 3.0, NEAR_PCT = 0.001;
static const int W = 88, BAR_L = 4, BAR_MAX = 26, HALF = 4, HEAD_H = 22;   // (21:51 CT "the column is too big , make it smaller by 25%") was 118; "CW 10x+" in bold 10 pt is 54 wide

inline bool known(const std::string& mkt) { return mkt == "NQ" || mkt == "GC" || mkt == "CL"; }          // the live trades
inline bool proven(const std::string& mkt) { return mkt == "ES" || mkt == "NQ"; }                        // line 1 in colour
inline rfl::Mode modeOf(const std::string& mkt) { if (mkt != "CL") return rfl::modeOf(mkt); rfl::Mode L; L.nKey = 10; L.nAway = 20; L.allExp = true; return L; }   // crude as measured: every expiry, contracts

struct Flow { double n = 0, sold = 0, bought = 0, err = 0, net = 0; bool side = false, few = true, isNew = false, known = false, read = false; double x() const { return (sold + 1) / (bought + 1); } bool sure() const { return side && std::fabs(sold - bought) > err; }
    int lead(double t) const { return few || !sure() ? 0 : x() >= t - 1e-9 ? 1 : x() <= 1 / t + 1e-9 ? -1 : 0; } };   // n = contracts; known = whether they are new can be told; read = the sides can be told; net = sold less bought (Prism); err = how far the count itself can be off (Prism); lead +1 sold, -1 bought
struct Strike { Flow p, c; };
struct Read { bool ok = false; std::string why = "not read", src; std::vector<Strike> s; std::vector<double> lk; std::vector<Strike> ls; double nAway = 0; long long t0 = 0, t1 = 0; };   // s: one per row of the Options column; lk, ls: the live strikes themselves, for the two lines (Prism: the rows are its strikes); t0 .. t1 = the window read
inline double leadOf(double x) { return x >= 1 ? x : x > 0 ? 1 / x : 0; }
inline bool isNew(double inWin, double today, double oi) { return today > std::max(0.0, oi) && inWin / std::max(1.0, oi + today - inWin) >= rfl::NEW_SHARE; }

// ES: the SPX strikes from MenthorQ's Prism
inline Read fromPrism(const oll::Feed& F, const olp::Out& O, long long nowKey)
{
    Read R; R.src = F.src; const long long sod = nowKey % 86400; if (sod < 30600 || sod > 54000) { R.why = "outside 8:30 AM - 3:00 PM"; return R; }
    if (!O.ok || O.src != "SPX" || F.src != "SPX") { R.why = "no SPX rows"; return R; } if (!oll::fresh(F, nowKey)) { R.why = "Prism is old or closed"; return R; }
    const size_t z = F.g.size() - 1; long b = -1; const long long to = F.g[z].t - WIN_S; for (size_t j = 0; j < z; ++j) if (b < 0 || std::llabs(F.g[j].t - to) < std::llabs(F.g[(size_t)b].t - to)) b = (long)j;
    if (b < 0 || F.g[z].t - F.g[(size_t)b].t < MIN_S) { R.why = "Prism has run less than 10 minutes"; return R; } if (F.g[z].t - F.g[(size_t)b].t > OLD_S) { R.why = "a gap in Prism"; return R; }
    const oll::Limits L = oll::limitsOf(F.src); R.nAway = L.nAway; R.t0 = F.g[(size_t)b].t; R.t1 = F.g[z].t; R.s.assign(O.rows.size(), Strike());
    for (size_t r = 0; r < O.rows.size(); ++r) { const olp::Row& q = O.rows[r]; long i = -1; for (size_t j = 0; j < F.k.size(); ++j) if (std::fabs(F.k[j] - q.k) <= oll::K_TOL && (i < 0 || std::fabs(F.k[j] - q.k) < std::fabs(F.k[(size_t)i] - q.k))) i = (long)j;
        if (i < 0) continue;
        for (int c = 0; c < 2; ++c) { Flow& f = c ? R.s[r].c : R.s[r].p; double V = 0, N = 0, m = 0; const std::vector<double> &a = c ? F.g[(size_t)b].cv : F.g[(size_t)b].pv, &y = c ? F.g[z].cv : F.g[z].pv;
            if (oll::window(F, (size_t)b, (size_t)i, c == 0, nowKey, V, N, m)) { f.read = true; f.side = oll::split(V, N, f.sold, f.bought); if (!f.side) f.sold = f.bought = 0; f.err = oll::COUNT_ERR * m; f.n = V; f.net = N; f.known = O.oiOk; }
            else { const double x = y[(size_t)i] - a[(size_t)i]; f.n = std::isfinite(x) ? std::max(0.0, x) : 0; f.known = O.oiOk && std::isfinite(x); }
            f.few = f.n < L.nKey; f.isNew = O.oiOk && isNew(f.n, c ? q.callVol : q.putVol, c ? q.callOI : q.putOI); } }
    R.ok = true; R.why = "ok"; return R;
}

// NQ, gold, crude: the live trades; tEnd = the end of the last minute read (Central key). Each live strike sits on the Options column's nearest row, one strike a row
inline Read fromTrades(const rfl::Feed& F, const olp::Out& O, long long tEnd, double price)
{
    Read R; R.src = F.mkt; if (!F.ok) { R.why = F.why; return R; } if (!F.oiOk) { R.why = "No open interest yet"; return R; } if (!O.ok || !(price > 0)) { R.why = "no profile"; return R; }
    const rfl::Mode L = modeOf(F.mkt); const long long sod = tEnd % 86400; if (!L.allExp && sod > 54000 && sod <= 61200) { R.why = "Today's options expired at 3:00 PM"; return R; }
    const long long from = std::max(tEnd - WIN_S, F.start); if (tEnd - from < MIN_S) { R.why = "the options session has run less than 10 minutes"; return R; }
    const size_t n = F.k.size(); std::vector<long> row(n, -1); std::vector<double> at(O.rows.size(), 0);
    for (size_t i = 0; i < n; ++i) { double step = 0; if (i > 0) step = F.k[i] - F.k[i - 1]; if (i + 1 < n) step = step > 0 ? std::min(step, F.k[i + 1] - F.k[i]) : F.k[i + 1] - F.k[i];
        long r = -1; for (size_t j = 0; j < O.rows.size(); ++j) if (r < 0 || std::fabs(O.rows[j].px - F.k[i]) < std::fabs(O.rows[(size_t)r].px - F.k[i])) r = (long)j;
        if (r < 0) continue; const double d = std::fabs(O.rows[(size_t)r].px - F.k[i]); if (d > std::max(NEAR_PCT * price, 0.5 * step + 1e-9)) continue;
        bool taken = false; for (size_t j = 0; j < i; ++j) if (row[j] == r) { if (at[(size_t)r] <= d) taken = true; else row[j] = -1; } if (!taken) { row[i] = r; at[(size_t)r] = d; } }
    R.nAway = L.nAway; R.t0 = from; R.t1 = tEnd; R.s.assign(O.rows.size(), Strike()); R.lk = F.k; R.ls.assign(n, Strike()); std::vector<double> day[2], win[2]; for (int c = 0; c < 2; ++c) { day[c].assign(n, 0); win[c].assign(n, 0); } const double w = L.allExp ? 1.0 : 0.1;
    for (const rfl::Minute& M : F.m) { if (M.t >= tEnd) break; const bool in = M.t >= from; for (const rfl::Cell& q : M.c) { const size_t i = (size_t)q.i; for (int c = 0; c < 2; ++c) { day[c][i] += q.v[c]; if (!in) continue; win[c][i] += q.v[c];
                Flow& f = c ? R.ls[i].c : R.ls[i].p; const int b = (L.allExp ? 8 : 2) + 2 * c; f.sold += q.v[b] * w; f.bought += q.v[b + 1] * w; f.n += L.allExp ? q.v[b] + q.v[b + 1] : q.v[6 + c]; } } }
    for (size_t i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) { Flow& f = c ? R.ls[i].c : R.ls[i].p; f.side = f.read = f.known = true; f.few = f.n < L.nKey; f.isNew = isNew(win[c][i], day[c][i], c ? F.oc[i] : F.op[i]); } if (row[i] >= 0) R.s[(size_t)row[i]] = R.ls[i]; }
    R.ok = true; R.why = "ok"; return R;
}

// the two lines (each shorter from text to text) and their tone: +1 green, -1 red, 0 white. No wave: no PS / CR, no lines - the column needs none
struct Lines { std::vector<std::string> l1, l2; int t1 = 0, t2 = 0; };
inline const Strike* atPrice(const Read& R, const olp::Out& O, size_t row, double price)   // the live strike nearest a row (within 0.1% of price or half a strike step: another contract month); Prism: the row
{
    if (R.lk.empty()) return row < R.s.size() ? &R.s[row] : nullptr; long p = -1; const double x = O.rows[row].px; const size_t n = R.lk.size();
    for (size_t i = 0; i < n; ++i) if (p < 0 || std::fabs(R.lk[i] - x) < std::fabs(R.lk[(size_t)p] - x)) p = (long)i;
    const size_t q = (size_t)p; double step = 0; if (q > 0) step = R.lk[q] - R.lk[q - 1]; if (q + 1 < n) step = step > 0 ? std::min(step, R.lk[q + 1] - R.lk[q]) : R.lk[q + 1] - R.lk[q];
    return std::fabs(R.lk[q] - x) <= std::max(NEAR_PCT * price, 0.5 * step + 1e-9) ? &R.ls[q] : nullptr;
}
inline Lines linesOf(const Read& R, const olp::Out& O, double price, double adr, bool color)
{
    Lines T; if (!R.ok || !O.ok || O.dir == 0 || R.s.size() != O.rows.size() || R.ls.size() != R.lk.size()) return T; const bool up = O.dir > 0; const std::string S = up ? "Put" : "Call", s = up ? "puts" : "calls", X = up ? "Call" : "Put", x = up ? "calls" : "puts";
    const int k = up ? O.ps : O.cr; const Strike* K = k >= 0 ? atPrice(R, O, (size_t)k, price) : nullptr;
    if (K) { const Flow& f = up ? K->p : K->c; if (f.known) { if (f.isNew && f.lead(rfl::WRITE_X) > 0) { T.l1 = oll::forms(S + " writing", f.x()); T.t1 = color ? O.dir : 0; } else T.l1.push_back(!f.isNew ? "No new " + s : S + (f.side ? "s building" : "s building ?")); } }   // not known (no open interest yet): no line
    Flow a; double e2 = 0, all = 0; const double reach = 0.5 * (adr > 0 ? adr : 0.009 * price), tol = oll::PX_TOL * price; const bool live = !R.lk.empty(); size_t can = 0;
    for (size_t i = 0; i < (live ? R.lk.size() : O.rows.size()); ++i) { const double g = O.dir * ((live ? R.lk[i] : O.rows[i].px) - price); if (g < -tol || g > reach) continue; const Strike& q = live ? R.ls[i] : R.s[i]; const Flow& f = up ? q.c : q.p; all += f.n; if (!f.read) continue;
        ++can; a.n += f.n; a.sold += f.sold; a.bought += f.bought; a.net += f.net; e2 += f.err * f.err; }
    if (!can || a.n < 0.7 * all) return T;   // too much of it traded at strikes that cannot be read: say nothing
    a.few = a.n < R.nAway; a.err = std::sqrt(e2); a.side = live || a.few || oll::split(a.n, a.net, a.sold, a.bought); if (!a.side) return T;   // Prism: added up first, then split
    const int l = a.lead(rfl::WRITE_X);
    if (a.few) T.l2.push_back("Few " + x); else if (l < 0) { T.l2 = oll::forms(X + " buying", 1 / a.x()); T.t2 = O.dir; } else if (l > 0) { T.l2 = oll::forms(X + " writing", a.x()); T.t2 = -O.dir; }
    else { const double v = leadOf(a.x()); T.l2.push_back(X + "s even" + (v < rfl::WRITE_X - 1e-9 ? " " + rfl::xText(v) : std::string())); }
    return T;
}

struct Mark { int lead = 0; bool strong = false, put = false; double x = 0; std::string text; };   // what a row of the column shows; lead 0 = nothing (bought ones too)
inline Mark markOf(const Read& R, const olp::Out& O, size_t i, double price)
{
    Mark m; if (i >= R.s.size() || i >= O.rows.size()) return m; m.put = O.rows[i].px <= price + 1e-9; const Flow& f = m.put ? R.s[i].p : R.s[i].c; if (f.lead(DIM_X) <= 0) return m;
    m.lead = 1; m.x = f.x(); m.strong = f.isNew && f.lead(rfl::WRITE_X) > 0; if (m.strong) m.text = (m.put ? "PW " : "CW ") + oll::xText(m.x); return m;   // rounded as the lines are
}

// the column: L = its left edge, top = under the RS box / the calendar; the rows sit where the Options column has them
inline olp::Draw column(const Read& R, const olp::Out& O, double price, const std::function<int(double)>& yOf, const std::function<bool(int, int, int, int)>& keep, int L, int top, int bot, unsigned bg,
                        const std::function<std::vector<std::vector<int> >(int, int, int, int)>& parts, int fs = 10)
{
    olp::Draw d; d.l = L; d.r = L + W; if (!R.ok || !O.ok || R.s.size() != O.rows.size()) { d.why = R.ok ? "no profile" : R.why; return d; } if (bot - top < HEAD_H + 60) { d.why = "no room under the RS box"; return d; }
    auto rect = [&](int l, int t, int r, int b, unsigned c) { if (r <= l || b <= t) return; olp::Item i; i.k = 0; i.l = l; i.t = t; i.r = r; i.b = b; i.col = i.fill = c; d.items.push_back(i); };
    auto text = [&](int x, int y, const std::string& s, unsigned c, bool bold, int al, int f) { olp::Item i; i.k = 1; i.l = x; i.t = y; i.s = s; i.col = c; i.bold = bold; i.align = al; i.fs = f; d.items.push_back(i); };
    for (const std::vector<int>& q : parts(L, top, L + W, bot)) if (q.size() == 4) rect(q[0], q[1], q[2], q[3], bg);
    for (const std::vector<int>& q : parts(L + W, top, L + W + 1, bot)) if (q.size() == 4 && q[3] > q[1]) { olp::Item s; s.k = 2; s.l = s.r = L + W; s.t = q[1]; s.b = q[3] - 1; s.col = olp::C_SEP; d.items.push_back(s); }
    if (keep(L, top, L + W, top + HEAD_H)) { text(L + W / 2, top + 10, "Last 30 min", olp::C_TXT, true, 2, fs); olp::Item r; r.k = 2; r.l = L; r.r = L + W - 1; r.t = r.b = top + HEAD_H - 1; r.col = olp::C_SEP; d.items.push_back(r); }
    struct V { int y; Mark m; }; std::vector<V> v; for (size_t i = 0; i < O.rows.size(); ++i) { V q; q.y = yOf(O.rows[i].px); q.m = markOf(R, O, i, price); if (q.m.lead == 0) continue; if (q.y < top + HEAD_H + 9 || q.y > bot - 9 || !keep(L, q.y - 8, L + W, q.y + 8)) { ++d.hidden; continue; } v.push_back(q); }
    std::stable_sort(v.begin(), v.end(), [](const V& a, const V& b) { return a.m.strong != b.m.strong ? a.m.strong : a.m.x > b.m.x; });   // the strong ones first: zoomed out, a weaker one never covers them
    std::vector<int> bars, words; auto free_ = [](const std::vector<int>& o, int y, int gap) { for (int q : o) if (std::abs(q - y) < gap) return false; return true; };
    for (const V& q : v) { if (!free_(bars, q.y, 2 * HALF + 1)) { ++d.hidden; continue; } bars.push_back(q.y); ++d.shown; const bool g = q.m.put;
        const int len = std::max(4, (int)std::lround((std::min(q.m.x, FULL_X) - 1) / (FULL_X - 1) * BAR_MAX)); rect(L + BAR_L, q.y - HALF, L + BAR_L + len, q.y + HALF, q.m.strong ? (g ? olp::C_PUT : olp::C_CALL) : (g ? olp::C_PUT_OI : olp::C_CALL_OI));
        if (q.m.strong && free_(words, q.y, 15)) { words.push_back(q.y); text(L + W - 3, q.y, q.m.text, g ? olp::C_PUT : olp::C_CALL, true, 1, fs); } }
    d.ok = true; return d;
}

inline std::string statusText(const Read& R, const olp::Out& O, double price, const Lines& T)
{
    std::string s = (T.l1.empty() ? std::string("-") : T.l1[0]) + " | " + (T.l2.empty() ? std::string("-") : T.l2[0]) + "," + olp::clock12(R.t0) + " - " + olp::clock12(R.t1); int dim = 0;
    for (size_t i = 0; i < R.s.size(); ++i) { const Mark m = markOf(R, O, i, price); if (m.strong) s += "," + olp::strikeText(O.rows[i].k) + " " + m.text; else if (m.lead) ++dim; } return s + ",dim " + std::to_string(dim);
}

}   // namespace owl
