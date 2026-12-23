// OptWriteLogic.h 1.1.3 (2026-12-23 12:33 CT, lsOptionsProfile 3.1.6: the bars as tall as the Options column's, 6 px); 1.1.2 (12:15 CT, lsOptionsProfile 3.1.5: Rassul 12:08 "check the alignment" - each C / P pair sits on the Options column's own row [the future's 7410 beside SPX's 7411 was 8 px lower],
// and only the strikes that column shows; 1.1.1, lsOptionsProfile 3.1.1; 1.1.0 had the read on top of this column for 5 minutes, Rassul 10:11 CT "put it back below the options area because that is wehere we have room") - THE WRITING COLUMN beside the Options column: who sold and who bought the calls and the puts at each
// strike since the pullback's high (a down wave: since its low), from the live option trades (his Databento plan; lra.options_live -> LRA-OptLive-<MKT>.csv),
// and the full read on top.
// Rassul 2026-12-23: 08:07 CT "im wonding if it is better to add another column to the options profile instead", 08:12 "we need to consider put writing , callwriting ,
// call buying and put buying , so how do we do this to determine bullish and bearish reinforcement?", 08:53 "how about having two bars for each strike, one for puts
// bought and sold and the other for calls bought and sold", 08:54 "now complete the read at the top", 09:09 "ok i'll go with your recommendation"
// (options-profile-full-read.html).
//   strikes  the future's OWN options (the writing was measured there); PS / CR on the Options column stay MenthorQ's SPX / NDX
//   bars     C = calls: green bought, red sold; P = puts: green sold, red bought (green is always bullish). Length = contracts since the extreme, against the biggest shown
//   key      the defended strike (up wave: the most put interest at / under price inside the pullback; down wave: calls) = ReinforceLogic's rule, measured on 54 days
//   far      the other side's strike, where the Options column has its CR (a down wave: PS): the most interest beyond price inside the wave, from the 38.2% of the
//            counter move on (farFrom) to the extreme; nothing there = from price to half a normal day beyond it (the range that was tested)
//   codes    PW / CW puts / calls written, PB / CB bought: only new contracts (2%+ of the interest at the extreme AND today's volume over the open interest) and one side
//            1.2x+ (kept to 1.1x); else only the ratio
//   answer   new writing at the key strike = "Bullish: reinforced ?" (a down wave "Bearish: reinforced ?"), green / red in ES and NQ (held 62 of 96, 65%, 50% normal), white in
//            gold and crude (no proven help: 9 of 20 v 48%, 24 of 37 v 60%); anything else "Not reinforced"
// SDK-free; tests_optprofile/t_owl.cpp.
#pragma once
#include <limits>
#include "OptLeftLogic.h"
#include "ReinforceLogic.h"
#include "OptLiveLogic.h"

namespace owl {

static const char* const VERSION = "1.2.0";
static const int W = 128, BAR_MAX = 46, BAR_X = 21, HALF = olp::BAR_H / 2, DY = 7, GAP = 30, HEAD_H = 22;   // GAP = the smallest distance between two rows
static const unsigned C_NONE = 0x005B6470;       // traded, but no side known

inline bool known(const std::string& mkt) { return mkt == "ES" || mkt == "NQ" || mkt == "GC" || mkt == "CL"; }
inline bool proven(const std::string& mkt) { return mkt == "ES" || mkt == "NQ"; }
inline rfl::Mode modeOf(const std::string& mkt) { if (mkt != "CL") return rfl::modeOf(mkt); rfl::Mode L; L.nKey = 10; L.nAway = 20; L.allExp = true; return L; }   // crude as measured: every expiry, contracts

struct Flow { double n = 0, sold = 0, bought = 0; };
struct Strike { double k = 0; Flow p, c; };
struct Side { int i = -1; bool put = false, isNew = false, few = true, known = true; double x = 0; int lead = 0; };   // x = sold / bought; lead +1 sold, -1 bought, 0 even / few
struct Mem { long long tExt = 0, key_ = 0; int dir = 0; double kKey = std::nan(""), kFar = std::nan(""); int key = 0, far = 0; };   // the last CLOSED candle's read in the same pullback (key_ = its end; as measured): a side stays down to 1.1x
struct Read {
    bool ok = false; std::string why = "not read"; int dir = 0; std::vector<Strike> s; Side key, far;
    std::string src; bool net = false; long long t0 = 0, t1_ = 0;   // (1.2.0) src = whose options ("SPX", "ES"); net: the bars are what is left after sold and bought cancel out; the first and last reading used (Prism)
    bool atExt = false, written = false; std::string v, l1, l2; int tv = 0, t1 = 0;   // the lines and their tone (+1 green, -1 red, 0 white)
};

inline std::string code(const Side& d) { return d.few || d.lead == 0 || !d.isNew ? std::string() : std::string(d.put ? "P" : "C") + (d.lead > 0 ? "W" : "B"); }
// (1.1.2) a ratio of 10 and more is a handful of contracts against none: "10x+"
inline std::string ratioText(double v) { return v >= 9.95 ? std::string("10x+") : rfl::xText(v); }
inline std::string words(const Side& d)
{
    const std::string S = d.put ? "Puts" : "Calls"; if (d.i < 0 || d.few) return "Few " + std::string(d.put ? "puts" : "calls") + " traded";
    const double v = rfl::lead(d.x); if (!d.known) return S + ": side not known"; if (d.lead == 0) return S + (v >= rfl::WRITE_X - 1e-9 ? std::string(" about even") : " even: " + ratioText(v));   // (1.2.0) Prism: too far from price to be read; more on one side, but within what the count can be off
    if (!d.isNew) return S + (d.lead > 0 ? " sold " : " bought ") + ratioText(v) + ", not new";
    return S + (d.lead > 0 ? " written: " : " bought: ") + rfl::sizeWord(v) + " " + ratioText(v);
}
inline int sideOf(double x, int was) { return x >= (was > 0 ? rfl::KEEP_X : rfl::WRITE_X) - 1e-9 ? 1 : x <= 1 / (was < 0 ? rfl::KEEP_X : rfl::WRITE_X) + 1e-9 ? -1 : 0; }

// only the minutes before tEnd (Central key, a full minute); price and adr (a normal day's range, points) at that moment
inline Read build(const rfl::Feed& F, const rfl::Wave& Wv, long long tEnd, double price, double adr, const Mem& was, double farFrom = std::nan(""), double farTo = std::nan(""))
{
    Read R; R.dir = Wv.dir;
    if (Wv.tExt >= tEnd && rfl::okWave(Wv) && F.ok) { R.ok = R.atExt = true; R.src = F.mkt; R.why.clear(); R.v = Wv.dir > 0 ? "At the high: no pullback yet" : "At the low: no pullback yet"; return R; }   // (review) the extreme is the forming candle
    const rfl::Mode L = modeOf(F.mkt); const bool same = was.tExt == Wv.tExt && was.dir == Wv.dir;
    const rfl::Read K = rfl::at(F, Wv, tEnd, price, adr, same ? was.kKey : std::nan(""), same ? was.key : 0, 0, &L);
    if (!K.ok) { R.why = K.why; return R; }
    R.src = F.mkt;   // (1.2.0) the title says whose options
    const size_t n = F.k.size(); const int A = Wv.dir > 0 ? 0 : 1, B = 1 - A; const double w = L.allExp ? 1.0 : 0.1; std::vector<double> v[2], v0[2]; for (int c = 0; c < 2; ++c) { v[c].assign(n, 0); v0[c].assign(n, 0); }
    R.s.resize(n); for (size_t i = 0; i < n; ++i) R.s[i].k = F.k[i];
    for (const rfl::Minute& M : F.m) { if (M.t >= tEnd) break; const bool in = M.t >= Wv.tExt;
        for (const rfl::Cell& q : M.c) { const size_t i = (size_t)q.i; for (int c = 0; c < 2; ++c) { v[c][i] += q.v[c]; if (!in) { v0[c][i] += q.v[c]; continue; }
            Flow& f = c == 0 ? R.s[i].p : R.s[i].c; const int b = (L.allExp ? 8 : 2) + 2 * c; f.sold += q.v[b] * w; f.bought += q.v[b + 1] * w; f.n += L.allExp ? q.v[b] + q.v[b + 1] : q.v[6 + c]; } } }
    R.ok = true; R.why.clear(); R.key.put = A == 0; R.far.put = B == 0;
    if (std::isfinite(K.k)) { for (size_t i = 0; i < n; ++i) if (std::fabs(F.k[i] - K.k) < 1e-9) R.key.i = (int)i; R.key.x = K.x; R.key.few = K.few; R.key.isNew = K.isNew; R.key.lead = K.side; }
    {   const std::vector<double>& o = B == 0 ? F.op : F.oc; const double reach = 0.5 * (adr > 0 ? adr : 0.009 * price); double best = 0;
        for (int pass = std::isfinite(farFrom) ? 0 : 1; pass < 2 && R.far.i < 0; ++pass) for (size_t i = 0; i < n; ++i) { const double g = Wv.dir * (F.k[i] - price), q = o[i] + v[B][i]; if (g < -1e-9 || (int)i == R.key.i) continue;
            if (pass == 0 ? Wv.dir * (F.k[i] - farFrom) < -1e-9 || Wv.dir * (F.k[i] - (std::isfinite(farTo) ? farTo : Wv.ext)) > 1e-9 : g > reach) continue;
            if (q > best) { best = q; R.far.i = (int)i; } }
        if (R.far.i >= 0) { const size_t i = (size_t)R.far.i; const Flow& f = B == 0 ? R.s[i].p : R.s[i].c; R.far.x = (f.sold + 1) / (f.bought + 1); R.far.few = f.n < L.nKey;
            R.far.isNew = (v[B][i] - v0[B][i]) / std::max(1.0, o[i] + v0[B][i]) >= rfl::NEW_SHARE && v[B][i] >= std::max(1.0, o[i]);
            if (!R.far.few) R.far.lead = sideOf(R.far.x, same && std::isfinite(was.kFar) && std::fabs(was.kFar - F.k[i]) < 1e-9 ? was.far : 0); } }
    R.written = R.key.i >= 0 && !R.key.few && R.key.isNew && R.key.lead > 0; const bool up = Wv.dir > 0;
    R.v = R.written ? std::string(up ? "Bullish" : "Bearish") + ": reinforced ?" : "Not reinforced"; R.tv = R.written && proven(F.mkt) ? (up ? 1 : -1) : 0;
    R.l1 = words(R.key); R.l2 = words(R.far); R.t1 = R.tv;
    if (F.mkt == "GC" && !R.key.few && R.key.isNew && R.key.lead < 0) { R.l1 += " ?"; R.t1 = up ? -1 : 1; }   // gold's one warning: new puts BOUGHT at the key strike held 3 of 15 (20%, 45% normal)
    return R;
}
// (1.2.0, Rassul 2026-12-23 14:41 CT "The column for the es should use prism and use spx") the same column from MenthorQ's Prism: SPX puts and calls traded at each strike since the
// extreme and the change of the market makers' net position there (oll::split: a put a market maker takes from a seller = one put sold). In SPX the two sides nearly cancel (the net is about
// 5 - 10% of the volume), so a bar is the NET contracts (net = true). key / far = the Options column's own PS and CR (O), new = as topRead: 2%+ since the extreme and today's volume over the
// open interest. Not measured yet (Prism keeps no history; the nightly learns from 2026-12-23 on): the answer stays white.
inline Read fromPrism(const oll::Feed& F, const olp::Out& O, const rfl::Wave& Wv, long long nowKey, const Mem& was, bool net = true)
{
    Read R; R.dir = Wv.dir; R.src = F.src; R.net = net; if (!rfl::okWave(Wv)) { R.why = "no wave"; return R; }
    if (!oll::fresh(F, nowKey)) { R.why = !F.ok() ? (F.bad ? "bad Prism rows" : "no Prism rows") : "Prism is old or closed"; return R; }
    const int b = oll::baseAt(F, Wv.tExt); if (b < 0) { R.why = "Prism started after the extreme"; return R; }
    const bool up = Wv.dir > 0; const size_t z = F.g.size() - 1; R.ok = true; R.why.clear(); R.key.put = up; R.far.put = !up; R.t0 = F.g[(size_t)b].t; R.t1_ = F.g[z].t;
    if ((size_t)b >= z) { R.atExt = true; R.v = up ? "At the high: no pullback yet" : "At the low: no pullback yet"; return R; }
    const oll::Limits L = oll::limitsOf(F.src); const size_t n = F.k.size(); R.s.resize(n); std::vector<double> err[2]; std::vector<char> side[2]; for (int c = 0; c < 2; ++c) { err[c].assign(n, 0); side[c].assign(n, 0); }
    for (size_t i = 0; i < n; ++i) { R.s[i].k = F.k[i]; for (int c = 0; c < 2; ++c) { Flow& f = c == 0 ? R.s[i].p : R.s[i].c; double V = 0, N = 0, m = 0;
            if (oll::window(F, (size_t)b, i, c == 0, nowKey, V, N, m)) { f.n = V; if (oll::split(V, N, f.sold, f.bought)) { side[c][i] = 1; err[c][i] = m; } else f.sold = f.bought = 0; }
            else { const double x = c == 0 ? F.g[z].pv[i] - F.g[(size_t)b].pv[i] : F.g[z].cv[i] - F.g[(size_t)b].cv[i]; f.n = std::isfinite(x) ? std::max(0.0, x) : 0; } } }
    const bool same = was.tExt == Wv.tExt && was.dir == Wv.dir;
    auto fill = [&](Side& d, int row, double kWas, int lead0) { if (!O.ok || row < 0 || (size_t)row >= O.rows.size()) return; const olp::Row& r = O.rows[(size_t)row]; int p = -1;
        for (size_t i = 0; i < n; ++i) if (std::fabs(F.k[i] - r.k) <= oll::K_TOL && (p < 0 || std::fabs(F.k[i] - r.k) < std::fabs(F.k[(size_t)p] - r.k))) p = (int)i;
        if (p < 0) return; const int c = d.put ? 0 : 1; const Flow& f = d.put ? R.s[(size_t)p].p : R.s[(size_t)p].c; d.i = p; d.few = f.n < L.nKey; d.known = side[c][(size_t)p] != 0; d.x = side[c][(size_t)p] ? (f.sold + 1) / (f.bought + 1) : 1;
        const double vol = d.put ? r.putVol : r.callVol, oi = d.put ? r.putOI : r.callOI, add = d.put ? r.putAdd : r.callAdd, base = oi + vol - add;
        d.isNew = O.oiOk && O.baseOk && base > 0 && 100 * add / base >= oll::NEW_PCT && vol > oi;
        if (!d.few && side[c][(size_t)p] && std::fabs(f.sold - f.bought) > oll::COUNT_ERR * err[c][(size_t)p]) d.lead = sideOf(d.x, same && std::isfinite(kWas) && std::fabs(kWas - F.k[(size_t)p]) < 1e-9 ? lead0 : 0); };
    fill(R.key, up ? O.ps : O.cr, was.kKey, was.key); fill(R.far, up ? O.cr : O.ps, was.kFar, was.far);
    R.written = R.key.i >= 0 && !R.key.few && R.key.isNew && R.key.lead > 0;
    R.v = R.written ? std::string(up ? "Bullish" : "Bearish") + ": reinforced ?" : "Not reinforced"; R.tv = 0;
    R.l1 = R.key.i < 0 ? std::string(up ? "No put strike in the move" : "No call strike in the move") : words(R.key); R.l2 = R.far.i < 0 ? std::string() : words(R.far); return R;
}
inline Mem memOf(const Read& R, const rfl::Wave& Wv, long long candle = 0)
{
    Mem m; m.key_ = candle; m.tExt = Wv.tExt; m.dir = Wv.dir; if (!R.ok || R.atExt) return m;
    if (R.key.i >= 0) { m.kKey = R.s[(size_t)R.key.i].k; m.key = R.key.lead; } if (R.far.i >= 0) { m.kFar = R.s[(size_t)R.far.i].k; m.far = R.far.lead; } return m;
}
// a line and its shorter forms, for the host's width check: without the size word, then without ", not new"
inline std::vector<std::string> shorter(const std::string& t)
{
    std::vector<std::string> o(1, t); for (const char* w : { "Very Heavy ", "Moderate ", "Heavy ", "Light " }) { const size_t i = t.find(w); if (i == std::string::npos) continue; o.push_back(t.substr(0, i) + t.substr(i + std::string(w).size())); break; }
    { const size_t i = t.find(", not new"); if (i != std::string::npos) o.push_back(t.substr(0, i)); } return o;
}

// the column: L = its left edge, [top, bot) = its height, yOf = the chart's y of a price, keep = false on something that must stay visible, parts = the pieces of the
// background that may be painted
// (1.1.2) the Options column's rows (their chart prices, low to high; SPX / NDX strikes come rounded to whole points) and the row a strike belongs to. One shift for all strikes:
// the badge (PS, a down wave CR) and the key strike side by side when they are the same level (within 0.7 of a strike distance), else the middle distance to the nearest rows.
// No row near = the strike's own price; outside() = a strike the Options column does not reach
struct Rows { std::vector<double> px; double g = 0, shift = 0; bool on() const { return px.size() >= 2 && g > 0; }
    static double nearest(const std::vector<double>& v, double x) { const auto it = std::lower_bound(v.begin(), v.end(), x); if (it == v.end()) return v.back(); if (it == v.begin()) return *it; return *it - x < x - *(it - 1) ? *it : *(it - 1); }
    bool outside(double k) const { return on() && (k + shift < px.front() - 0.4 * g || k + shift > px.back() + 0.4 * g); }
    double at(double k) const { if (!on()) return k; const double a = nearest(px, k + shift); if (std::fabs(a - k - shift) <= 0.4 * g + 1e-6) return a; const double b = nearest(px, k); return std::fabs(b - k) <= 0.5 * g + 1e-6 ? b : k; } };
inline Rows rowsOf(const Read& R, std::vector<double> px, double badge = std::numeric_limits<double>::quiet_NaN())
{
    Rows o; std::sort(px.begin(), px.end()); if (px.size() < 2 || R.s.size() < 2) return o; double g = 1e300;
    for (size_t i = 1; i < px.size(); ++i) if (px[i] - px[i - 1] > 1e-9) g = std::min(g, px[i] - px[i - 1]);
    for (size_t i = 1; i < R.s.size(); ++i) if (R.s[i].k - R.s[i - 1].k > 1e-9) g = std::min(g, R.s[i].k - R.s[i - 1].k);
    if (!(g < 1e299)) return o; o.px = px; o.g = g;
    if (std::isfinite(badge) && R.key.i >= 0 && std::fabs(badge - R.s[(size_t)R.key.i].k) <= 0.7 * g + 1e-6) { o.shift = badge - R.s[(size_t)R.key.i].k; return o; }
    std::vector<double> d; for (const Strike& z : R.s) if (z.k >= px.front() - g / 2 && z.k <= px.back() + g / 2) d.push_back(Rows::nearest(px, z.k) - z.k);
    if (!d.empty()) { std::sort(d.begin(), d.end()); o.shift = d[d.size() / 2]; if (std::fabs(o.shift) > 0.6 * g) o.shift = 0; } return o;
}
// (Rassul 12:15 "double check for all the markets and make sure it makes sense") a line about a strike that is not the PS / CR badge beside it says which one: gold's PS was 3610 (GC + GLD), its trades were read at
// 3615, the future's own most put interest: "3615 puts bought 2.8x, not new"; the calls over a new high: "7450 calls sold ..."
inline std::string named(const std::string& t, double k)
{
    if (t.compare(0, 4, "Few ") == 0) return t + " at " + olp::strikeText(k);
    return t.compare(0, 5, "Calls") == 0 || t.compare(0, 4, "Puts") == 0 ? olp::strikeText(k) + (t[0] == 'C' ? " c" : " p") + t.substr(1) : t;
}
inline std::string lineFor(const Read& R, const Side& d, const std::string& t, const Rows& w, double badge)
{
    if (d.i < 0 || t.empty()) return t; const double k = R.s[(size_t)d.i].k; return R.net || (std::isfinite(badge) && std::fabs((w.on() ? w.at(k) : k) - badge) < 1e-6) ? t : named(t, k);
}
// (1.2.0) how long a bar is: the contracts, or what is left of them after both sides cancel out
inline double barOf(const Read& R, const Flow& f) { return R.net ? std::fabs(f.sold - f.bought) : f.n; }
inline olp::Draw column(const Read& R, const std::function<int(double)>& yOf, const std::function<bool(int, int, int, int)>& keep, int L, int top, int bot, unsigned bg,
                        const std::function<std::vector<std::vector<int> >(int, int, int, int)>& parts, int fs = 10, const Rows& rows = Rows())
{
    olp::Draw d; d.l = L; d.r = L + W; if (!R.ok) { d.why = R.why; return d; } if (bot - top < HEAD_H + 60) { d.why = "no room under the RS box"; return d; }
    auto rect = [&](int l, int t, int r, int b, unsigned c) { if (r <= l || b <= t) return; olp::Item i; i.k = 0; i.l = l; i.t = t; i.r = r; i.b = b; i.col = i.fill = c; d.items.push_back(i); };
    auto text = [&](int x, int y, const std::string& s, unsigned c, bool bold, int al, int f) { olp::Item i; i.k = 1; i.l = x; i.t = y; i.s = s; i.col = c; i.bold = bold; i.align = al; i.fs = f; d.items.push_back(i); };
    for (const std::vector<int>& q : parts(L, top, L + W, bot)) if (q.size() == 4) rect(q[0], q[1], q[2], q[3], bg);
    for (const std::vector<int>& q : parts(L + W, top, L + W + 1, bot)) if (q.size() == 4 && q[3] > q[1]) { olp::Item s; s.k = 2; s.l = s.r = L + W; s.t = q[1]; s.b = q[3] - 1; s.col = olp::C_SEP; d.items.push_back(s); }
    if (keep(L, top, L + W, top + HEAD_H)) { text(L + W / 2, top + 10, (R.src.empty() ? std::string("Since the ") : R.src + " since ") + (R.dir > 0 ? "high" : "low"), olp::C_TXT, true, 2, fs + 1);
        olp::Item r; r.k = 2; r.l = L; r.r = L + W - 1; r.t = r.b = top + HEAD_H - 1; r.col = olp::C_SEP; d.items.push_back(r); }
    // the rows: the key strike, the far one, then the busiest first, 30 px apart at least
    struct V { int y, i; double n; }; std::vector<V> all, on; const int y0 = top + HEAD_H + DY + 9, y1 = bot - DY - 9;
    for (size_t i = 0; i < R.s.size(); ++i) { V q; if (rows.outside(R.s[i].k) && (int)i != R.key.i && (int)i != R.far.i) continue; q.y = yOf(rows.at(R.s[i].k)); q.i = (int)i; q.n = R.s[i].p.n + R.s[i].c.n; if (q.y < y0 || q.y > y1 || !keep(L, q.y - DY - 8, L + W, q.y + DY + 8)) { ++d.hidden; continue; }
        const int r = q.i == R.key.i ? 2 : q.i == R.far.i ? 1 : 0; if (!r && q.n < 1) continue; if (r) q.n = 1e15 * r; all.push_back(q); }
    std::stable_sort(all.begin(), all.end(), [](const V& a, const V& b) { return a.n > b.n; });
    double mx = 0; for (const V& q : all) { bool ok = true; for (const V& o : on) if (std::abs(o.y - q.y) < GAP) ok = false; if (!ok) { ++d.hidden; continue; } on.push_back(q); mx = std::max(mx, std::max(barOf(R, R.s[(size_t)q.i].p), barOf(R, R.s[(size_t)q.i].c))); }
    for (const V& q : on) { const Strike& s = R.s[(size_t)q.i]; ++d.shown; bool tagged = false;
        for (int c = 0; c < 2; ++c) { const bool put = c == 1; const Flow& f = put ? s.p : s.c; const int y = q.y + (put ? DY : -DY), x = L + BAR_X;
            text(L + 3, y, put ? "P" : "C", olp::C_MUT, false, 0, fs);
            if (R.net) { const double g = f.sold - f.bought; if (std::fabs(g) >= 1 && mx > 0) { const int len = std::max(2, (int)std::lround(std::fabs(g) / mx * BAR_MAX)); rect(x, y - HALF, x + len, y + HALF, (g > 0) == put ? olp::C_PUT : olp::C_CALL); } }   // (1.2.0) one colour: puts sold / calls bought green, puts bought / calls sold red
            else if (f.n >= 1 && mx > 0) { const int len = std::max(3, (int)std::lround(f.n / mx * BAR_MAX)); const double t = f.sold + f.bought, g = put ? f.sold : f.bought;
                if (t < 0.5) rect(x, y - HALF, x + len, y + HALF, C_NONE); else { const int m = (int)std::lround(len * g / t); rect(x, y - HALF, x + m, y + HALF, olp::C_PUT); rect(x + m, y - HALF, x + len, y + HALF, olp::C_CALL); } }
            const Side* e = q.i == R.key.i && R.key.put == put ? &R.key : q.i == R.far.i && R.far.put == put ? &R.far : nullptr;
            if (!e) continue; tagged = true;
            if (!e->few && e->known && (e->lead != 0 || rfl::lead(e->x) < rfl::WRITE_X - 1e-9)) { const std::string cd = code(*e); const unsigned col = e == &R.key && R.t1 != 0 && !cd.empty() ? (R.t1 > 0 ? olp::C_PUT : olp::C_CALL) : olp::C_TXT; text(L + W - 3, y, (cd.empty() ? std::string() : cd + " ") + ratioText(rfl::lead(e->x)), col, true, 1, fs); }
            text(L + W - 3, q.y + (put ? -DY : DY), olp::strikeText(s.k), olp::C_MUT, false, 1, fs); }   // the strike on the row's other line
        if (!tagged) text(L + W - 3, q.y, olp::strikeText(s.k), olp::C_MUT, false, 1, fs);   // (1.1.2, Rassul 12:15 "double check for all the markets and make sure it makes sense") every pair says its strike: on NQ the Options column shows only the badges' strikes
    }
    d.ok = true; return d;
}
inline std::string detail(const Read& R)
{
    auto one = [&](const char* nm, const Side& d) { if (d.i < 0) return std::string(nm) + " none"; const Strike& s = R.s[(size_t)d.i]; const Flow& f = d.put ? s.p : s.c; char b[160];
        std::snprintf(b, sizeof b, "%s %s %s x %.2f sold %.0f bought %.0f contracts %.0f new %d few %d", nm, olp::strikeText(s.k).c_str(), code(d).empty() ? "-" : code(d).c_str(), d.x, f.sold, f.bought, f.n, d.isNew ? 1 : 0, d.few ? 1 : 0); return std::string(b); };
    return R.v + " | " + R.l1 + " | " + R.l2 + "," + one("key", R.key) + "," + one("far", R.far);
}
inline std::string statusText(const Read& R)
{
    if (!R.ok) return "none: " + R.why; if (R.net) return R.src + " Prism " + (R.t0 > 0 ? rfl::clock12(R.t0) + " - " + rfl::clock12(R.t1_) + " " : std::string()) + (R.atExt ? R.v : detail(R)); if (R.atExt) return R.v; return detail(R);
}

}   // namespace owl
