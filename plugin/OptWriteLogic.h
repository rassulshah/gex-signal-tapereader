// OptWriteLogic.h 3.5.0 (2026-12-25, lsOptionsProfile 3.13.0: the contracts over the ratio; 3.4.0, lsOptionsProfile 3.12.0: the "Day" number alone, Rassul 09:25 CT "removing the 30 day column and simplifying it to just have Day column which would indicate the most writing like it does today", 09:42 "yes"; 3.3.0: only the 3 biggest strikes a side by contracts, within half a normal day of price, in both numbers; the box = the first of them; 3.2.0: a filled box round the Day number of the strike with the most contracts written, one a side; gold and crude need 20 contracts in the 30 minutes, was 10) - THE LAST 30 MINUTES AND THE DAY: at every strike, who sold and who bought the options, the "30 min | Day" column (writing only) beside the
// Options column and the two lines under its title.
// Rassul 2026-12-23: 20:12 CT "should we do it differently like based on the last hour instead of the high ?", 21:02 "go with 30 min which would show the change at multiple strikes letting you know
// where support and resistance is in advance right without requirement structure to form , it may even help identify where the rly will stop"; 19:54 "for es , we use the spx and prism and ... for
// everything else we use menthorq and databento"; 21:46 "lets just stick to  spx" (ES options instead of SPX was the other choice). (2.0.0, never installed: since the wave's high; 1.x: two bars a strike, five lines.)
//   data     ES: MenthorQ's SPX rows and Prism (the market makers' net position: what they end up with, somebody sold), 8:30 AM - 3:00 PM, only while Prism answers.
//            NQ, gold, crude: the live trades of their own options (sold at the bid / bought at the ask). Gas, copper, the euro: too few trades, no column
//   window   the last 30 minutes (at the open: what there is, from 10 minutes on). No wave needed
//   column   WRITING only (21:56 CT "is it better to only indicate writing for this column"), (3.5.0) "Day": the contracts written and under them their ratio; was two (3.1.0, 22:26 CT "multiple values like last 30 m and day", 22:30 "build"): at / under price
//            the puts written (green), over price the calls written (red), as sold / bought. "30 min": bright = new contracts and 1.2x+; dim = a weaker lean (1.1x+) or not new. "Day": the 30 minutes
//            with the most contracts written at the strike so far (new, 1.2x+); ES since 8:30 AM, the others since their options session opened; kept by strike once shown (Mem). Nothing: bought, even, few. No bars, no codes: colour and place say which
//   shown    (3.3.0) the 3 strikes a side with the most contracts (sold less bought), each number by itself, on the chart and within half a normal day's range of price; the filled box = the most of the day
//   new      2%+ of the interest it had 30 minutes ago AND today's volume over the open interest
//   lines    1  the PS badge's strike (a down wave: the CR badge's): "Put writing: Moderate 2.0x ?", "Puts building", "No new puts"
//            2  the calls from price up to half a normal day (a down wave: the puts below): "Call buying: ...", "Call writing: ...", "Calls even 1.0x", "Few calls"
//   MEASURED on the ES' own options (live trades, 57 days, strikes whose volume was over the open interest; outputs/press4 voi60.py), stopped there v normal: puts written 49 of 91 (54% v 43%),
//            puts bought 67 of 116 (58% v 43%, both halves +14 / +16) = no sign of a break; calls written 62 of 121 (51% v 44%), calls bought 62 of 138 (45% v 44%). Volume under the open
//            interest: nothing (398 of 995, 40% v 43%); all strikes, 159 days: nothing (46% v 45%, 50% v 48%). Gold: puts bought at the PS held 3 of 15 (20% v 45%). A mark that left the 30
//            minutes was no stop by itself (11 of 40, 28% v 43%): "30 min" is the signal, "Day" only shows which strikes were worked. 60 minutes: no better (50% v 44%). SPX with Prism: one day only (2026-12-23), not measured. A hint, no signal
// SDK-free; tests_optprofile/t_two.cpp.
#pragma once
#include "OptLeftLogic.h"
#include "OptLiveLogic.h"
#include "ReinforceLogic.h"

namespace owl {

static const char* const VERSION = "3.7.1";   // 3.7.1 (the review) a dot has the side of the strike's ratio
// was static const char* const VERSION = "3.7.0";   // 3.7.0 (Rassul 2026-12-29 12:49 CT "ok", mockup big_strike_selling): dotsOf - the Day column's strikes as dots in the Options column
// was static const char* const VERSION = "3.6.0";   // 3.6.0 (Rassul 2026-12-29 09:15 CT "instead of having the day column , lets have a signal column instead", 09:39 "yes buyild"): decSig, sigList, signalColumn
// was static const char* const VERSION = "3.5.0";   // 3.5.0 (Rassul 2026-12-25 10:04 CT "give the number there too  put the number on top and ration below"): the contracts written over the ratio, both of the SAME 30 minutes - the ones with the most contracts; until now the ratio could be another half hour's. was 3.4.0 (Rassul 2026-12-25 09:25 / 09:42 CT): no "30 min" half any more, the column is the Day half (44 px). What was written in the last 30 minutes still counts for the day and for the two lines. was 3.3.0 (Rassul 2026-12-24 11:14 CT "why is there no badge for the call writing strike ?   why are there so many strikes ?" - NQ: 39 strikes, the calls' box on 28625, 305 points up and off the chart; 11:20 "i 'll go withtyour recommendaiton"): the 3 biggest a side
static const int TOP_N = 3;
static const long long WIN_S = 1800, MIN_S = 600, OLD_S = 2700;   // the window; the least there must be of it; a reading gap may stretch it to 45 minutes
static const double DIM_X = 1.1, NEAR_PCT = 0.001;
static const int W = 44, ROW_H = 25, HEAD_H = 22, BOX_H = 13, UP = 8, DN = 5, NUDGE = 6;   // (3.4.0) the Day half of the 88 px it had; (3.5.0) two lines a strike: the number UP over the strike, the ratio DN under it (his ES chart had strikes 25 px apart); 10:06 CT "keep only the ratio highlighted": the box is behind the ratio only

inline bool known(const std::string& mkt) { return mkt == "NQ" || mkt == "GC" || mkt == "CL"; }          // the live trades
inline bool proven(const std::string& mkt) { return mkt == "ES" || mkt == "NQ"; }                        // line 1 in colour
inline rfl::Mode modeOf(const std::string& mkt) { rfl::Mode L = rfl::modeOf(mkt); if (mkt == "CL") { L.nAway = 20; L.allExp = true; } if (mkt == "GC" || mkt == "CL") L.nKey = 20; return L; }   // crude as measured: every expiry, contracts
// (3.2.0, Rassul 2026-12-23 23:44 CT "use 20") was 10 contracts. 43 crude and 55 gold days (outputs/press4 clt.py, clt2.py): calls written over price, price turned away before the strike: 10 - 25 contracts
// 288 of 542 (53% v 55%), 25+ 300 of 494 (61% v 54%); at the strike no difference between 10, 25 and 50 (crude 53%, 53%, 52% v 46%). A hint, no proof

struct Flow { double n = 0, sold = 0, bought = 0, err = 0, net = 0; bool side = false, few = true, isNew = false, known = false, read = false; double x() const { return (sold + 1) / (bought + 1); } bool sure() const { return side && std::fabs(sold - bought) > err; }
    int lead(double t) const { return few || !sure() ? 0 : x() >= t - 1e-9 ? 1 : x() <= 1 / t + 1e-9 ? -1 : 0; } };   // n = contracts; known = whether they are new can be told; read = the sides can be told; net = sold less bought (Prism); err = how far the count itself can be off (Prism); lead +1 sold, -1 bought
struct Strike { Flow p, c; };
struct Read { bool ok = false; std::string why = "not read", src; std::vector<Strike> s; std::vector<double> lk; std::vector<Strike> ls; std::vector<double> bp, bc, ap, ac; double nAway = 0; long long t0 = 0, t1 = 0; };   // bp, bc: a row's strongest 30 minutes of put / call writing today (0 = none); ap, ac: the most contracts written there in 30 minutes (sold less bought); s: one per row of the Options column; lk, ls: the live strikes themselves, for the two lines (Prism: the rows are its strikes); t0 .. t1 = the window read
inline double leadOf(double x) { return x >= 1 ? x : x > 0 ? 1 / x : 0; }
inline bool isNew(double inWin, double today, double oi) { return today > std::max(0.0, oi) && inWin / std::max(1.0, oi + std::max(0.0, today - inWin)) >= rfl::NEW_SHARE; }   // (second opinion) the day's volume can come a minute after the window's: never less than nothing before it

inline bool more(double a, double x, double A, double X) { return a > A + 1e-6 || (a > A - 1e-6 && x > X + 1e-9); }   // (3.5.0) more contracts; as many: the higher ratio
struct Day { std::vector<double> p, c, np, nc; void clear(size_t n) { p.assign(n, 0); c.assign(n, 0); np.assign(n, 0); nc.assign(n, 0); } void take(size_t i, bool call, const Flow& f) { const double q = f.sold + f.bought; if (!(q > 0)) return; double &x = call ? c[i] : p[i], &a = call ? nc[i] : np[i]; const double v = f.n * (f.sold - f.bought) / q; if (more(v, f.x(), a, x)) { a = v; x = f.x(); } } };   // (review) contracts: in NQ sold and bought are weighted by delta, n is not   // the 30 minutes with the most contracts written so far and their ratio. Prism: one per row; trades: one per live strike
// (3.5.0, review) what a strike once showed stays: kept by STRIKE (the file's strikes move with price; SPX: the index' own strike, whatever its price on the future is now) and by session (key), one memory a market for every chart
inline double ratioOf(const std::string& ln) { const size_t a = ln.find('|', 6); const double r = a == std::string::npos ? 0 : std::strtod(ln.c_str() + a + 1, nullptr); return r > 0.97 && r < 1.05 ? r : 0; }   // "OVSRC|SPX|1.009273|..."; 0 = not there
inline double indexStrike(double k, double ratio) { return ratio > 0 ? std::round(k / ratio / 5) * 5 : k; }   // SPX lists every 5 points; the file's prices are strike x ratio on whole points
struct Mem { std::string key; std::vector<double> k, p, c, np, nc, op, oc; };   // p, c: the ratios; np, nc: the contracts; op, oc: the open interest the marks were judged with (NaN: not known, after a restart)
inline bool carry(Mem& M, const std::string& key, const std::vector<double>& ks, Day& D, const std::vector<double>& op, const std::vector<double>& oc)   // D and the memory: the one with more contracts, both ways; a strike whose open interest changed (a new or a corrected count) starts over from D. true = the memory changed
{
    const size_t n = ks.size(); if (D.p.size() != n || D.c.size() != n || D.np.size() != n || D.nc.size() != n || op.size() != n || oc.size() != n) return false; bool ch = false; if (M.key != key) { ch = !M.k.empty(); M = Mem(); M.key = key; }
    auto both = [&](double& mx, double& mn, double& dx, double& dn) { if (more(dn, dx, mn, mx)) { mx = dx; mn = dn; ch = true; } else { dx = mx; dn = mn; } };   // (3.5.0) ratio and contracts stay together
    for (size_t i = 0; i < n; ++i) { long b = -1; for (size_t j = 0; j < M.k.size(); ++j) if (std::fabs(M.k[j] - ks[i]) < 1e-4) { b = (long)j; break; }
        if (b < 0) { if ((!(D.p[i] > 0) && !(D.c[i] > 0)) || M.k.size() >= 400) continue; b = (long)M.k.size(); M.k.push_back(ks[i]); for (std::vector<double>* v : { &M.p, &M.c, &M.np, &M.nc }) v->push_back(0); M.op.push_back(op[i]); M.oc.push_back(oc[i]); }
        const size_t q = (size_t)b; auto fresh = [&](double& was, double now, double& r, double& n) { if (!std::isfinite(now)) return; if (std::isfinite(was) && was != now && (r > 0 || n > 0)) { r = n = 0; ch = true; } was = now; };   // (second opinion) an open interest that is not known for a moment changes nothing
        fresh(M.op[q], op[i], M.p[q], M.np[q]); fresh(M.oc[q], oc[i], M.c[q], M.nc[q]); both(M.p[q], M.np[q], D.p[i], D.np[i]); both(M.c[q], M.nc[q], D.c[i], D.nc[i]); }
    return ch;
}
static const char MEM_ROWS[6] = "KPCNO";   // strikes, put ratios, call ratios, puts written, calls written
inline std::string memText(const Mem& M, const std::string& mkt)   // the memory's file: a restart of IRT keeps the day
{
    std::string o = "DAY|4|" + mkt + "|" + M.key; char b[40]; const std::vector<double>* v[5] = { &M.k, &M.p, &M.c, &M.np, &M.nc }; for (int j = 0; j < 5; ++j) { o += std::string("\r\n") + MEM_ROWS[j] + "|"; for (size_t i = 0; i < v[j]->size(); ++i) { std::snprintf(b, sizeof b, "%s%.6f", i ? "," : "", (*v[j])[i]); o += b; } }
    return o + "\r\nEND\r\n";
}
inline Mem memParse(const std::string& t, const std::string& mkt)   // anything that does not fit: an empty memory
{
    Mem M; const std::string h = "DAY|4|" + mkt + "|";   // 4: the ratio is that of the contracts' own 30 minutes; older files are not taken over
    std::vector<std::string> l; size_t i = 0; while (i < t.size() && l.size() < 8) { const size_t j = std::min(t.find("\r\n", i), t.size()); l.push_back(t.substr(i, j - i)); i = j + 2; }
    if (l.size() < 7 || l[6] != "END" || l[0].compare(0, h.size(), h) != 0) return M; std::vector<double> v[5];
    for (int j = 0; j < 5; ++j) { const std::string& q = l[(size_t)j + 1]; if (q.size() < 3 || q[0] != MEM_ROWS[j] || q[1] != '|' || !ovl::splitNums(q.substr(2), v[j], 400) || v[j].size() != v[0].size()) return M; for (double x : v[j]) if (!std::isfinite(x) || x < 0 || x > 1e9) return M; }
    M.key = l[0].substr(h.size()); M.k.swap(v[0]); M.p.swap(v[1]); M.c.swap(v[2]); M.np.swap(v[3]); M.nc.swap(v[4]); M.op.assign(M.k.size(), std::nan("")); M.oc = M.op; return M;
}
inline Day dayPrism(const oll::Feed& F, const olp::Out& O, const ovl::Hist& H)   // Prism's rows are the same-day options; "volume over open interest" is every expiry against every expiry (H: the volume at that time), as in fromPrism
{
    Day D; D.clear(O.rows.size()); if (!O.ok || !O.oiOk || O.src != "SPX" || F.src != "SPX" || !F.ok() || !H.ok()) return D; const oll::Limits L = oll::limitsOf(F.src);
    std::vector<long> at(O.rows.size(), -1); for (size_t r = 0; r < O.rows.size(); ++r) for (size_t j = 0; j < F.k.size(); ++j) if (std::fabs(F.k[j] - O.rows[r].k) <= oll::K_TOL && (at[r] < 0 || std::fabs(F.k[j] - O.rows[r].k) < std::fabs(F.k[(size_t)at[r]] - O.rows[r].k))) at[r] = (long)j;
    std::vector<long> hk(O.rows.size(), -1); for (size_t r = 0; r < O.rows.size(); ++r) for (size_t j = 0; j < H.k.size(); ++j) if (std::fabs(H.k[j] - O.rows[r].k) < 1e-6) { hk[r] = (long)j; break; }
    size_t b = 0; long h = -1;
    for (size_t z = 1; z < F.g.size(); ++z) { while (h + 1 < (long)H.t.size() && H.t[(size_t)(h + 1)] <= F.g[z].t + 60) ++h; if (h < 0 || (size_t)h >= H.p.size() || (size_t)h >= H.v.size() || H.p[(size_t)h].size() != H.k.size() || H.v[(size_t)h].size() != H.k.size()) continue; const long long to = F.g[z].t - WIN_S; while (b + 1 < z && std::llabs(F.g[b + 1].t - to) < std::llabs(F.g[b].t - to)) ++b; const long long dt = F.g[z].t - F.g[b].t; if (F.g[z].t / 86400 != F.g.back().t / 86400 || dt < MIN_S || dt > OLD_S || !F.g[z].full() || !F.g[b].full()) continue;
        for (size_t r = 0; r < at.size(); ++r) { if (at[r] < 0 || hk[r] < 0) continue; const size_t i = (size_t)at[r], j = (size_t)hk[r]; const double pv = H.p[(size_t)h][j], cv = H.v[(size_t)h][j] - pv;
            for (int c = 0; c < 2; ++c) { double V = 0, N = 0, m = 0; if (!oll::step(F, b, z, i, c == 0, V, N, m)) continue; Flow f; f.side = oll::split(V, N, f.sold, f.bought); f.n = V; f.few = V < L.nKey; f.err = oll::COUNT_ERR * m;
                if (f.lead(rfl::WRITE_X) <= 0 || !isNew(V, c ? cv : pv, c ? O.rows[r].callOI : O.rows[r].putOI)) continue; D.take(r, c == 1, f); } } }
    return D;
}
inline Day dayTrades(const rfl::Feed& F, long long tEnd)
{
    const size_t n = F.k.size(); Day D; D.clear(n); if (!F.ok || !F.oiOk) return D; const rfl::Mode L = modeOf(F.mkt); const double w = L.allExp ? 1.0 : 0.1;
    std::vector<Strike> s(n); std::vector<double> day[2], win[2]; for (int c = 0; c < 2; ++c) { day[c].assign(n, 0); win[c].assign(n, 0); } size_t a = 0;
    auto add = [&](const rfl::Minute& M, double g) { for (const rfl::Cell& q : M.c) { const size_t i = (size_t)q.i; for (int c = 0; c < 2; ++c) { Flow& f = c ? s[i].c : s[i].p; const int b = (L.allExp ? 8 : 2) + 2 * c; win[c][i] += g * q.v[c]; f.sold += g * q.v[b] * w; f.bought += g * q.v[b + 1] * w; f.n += g * (L.allExp ? q.v[b] + q.v[b + 1] : q.v[6 + c]); } } };
    auto look = [&](const rfl::Minute& M) { for (const rfl::Cell& q : M.c) { const size_t i = (size_t)q.i; for (int c = 0; c < 2; ++c) { Flow f = c ? s[i].c : s[i].p; f.side = true; f.few = f.n < L.nKey - 1e-6; if (f.lead(rfl::WRITE_X) <= 0 || !isNew(win[c][i], day[c][i], c ? F.oc[i] : F.op[i])) continue; D.take(i, c == 1, f); } } };
    if (F.m.empty()) return D; size_t z = 0; bool first = true;   // (review) every minute's end, also those without a trade: a window changes when old trades leave it, too
    for (long long e = std::max(F.start, F.m.front().t) / 60 * 60 + 60; e <= tEnd; e += 60) { const size_t z0 = z, a0 = a; for (; z < F.m.size() && F.m[z].t < e; ++z) { add(F.m[z], 1); for (const rfl::Cell& q : F.m[z].c) for (int c = 0; c < 2; ++c) day[c][(size_t)q.i] += q.v[c]; }
        while (a < z && F.m[a].t < e - WIN_S) add(F.m[a++], -1); if (e - F.start < MIN_S) continue; for (size_t q = first ? a : z0; q < z; ++q) look(F.m[q]); for (size_t q = a0; q < a; ++q) look(F.m[q]); first = false; }   // a strike's ratio only changes when something is added or leaves
    return D;
}

inline void dayTo(Read& R, const Day& D);
// ES: the SPX strikes from MenthorQ's Prism
inline Read fromPrism(const oll::Feed& F, const olp::Out& O, long long nowKey, const Day* D = nullptr)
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
    if (D && D->p.size() == O.rows.size()) dayTo(R, *D);
    R.ok = true; R.why = "ok"; return R;
}

inline void dayTo(Read& R, const Day& D) { R.bp = D.p; R.bc = D.c; R.ap = D.np; R.ac = D.nc; }
inline void addNow(Day& D, const Read& R)   // Prism: what stands bright now belongs to the day (its volume is the newest one, the day's that of the reading)
{
    if (D.p.size() != R.s.size()) return; for (size_t i = 0; i < R.s.size(); ++i) for (int c = 0; c < 2; ++c) { const Flow& f = c ? R.s[i].c : R.s[i].p; if (!f.isNew || f.lead(rfl::WRITE_X) <= 0) continue; D.take(i, c == 1, f); }
}

// NQ, gold, crude: the live trades; tEnd = the end of the last minute read (Central key). Each live strike sits on the Options column's nearest row, one strike a row
inline Read fromTrades(const rfl::Feed& F, const olp::Out& O, long long tEnd, double price, const Day* D = nullptr)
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
    if (D && D->p.size() == n) { Day x; x.clear(O.rows.size()); for (size_t i = 0; i < n; ++i) if (row[i] >= 0) { const size_t r = (size_t)row[i]; x.p[r] = D->p[i]; x.c[r] = D->c[i]; x.np[r] = D->np[i]; x.nc[r] = D->nc[i]; } dayTo(R, x); }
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

inline double amtOf(const Flow& f) { const double q = f.sold + f.bought; return q > 0 ? f.n * (f.sold - f.bought) / q : 0; }   // contracts sold less bought (as Day::take)
struct Mark { int lead = 0; bool strong = false, put = false, most = false; double x = 0, day = 0, amt = 0, now = 0; int dy = 0; };   // (3.3.0) now = the contracts of the last 30 minutes; (3.5.0) dy = moved up / down, NUDGE at most
//   a row of the column: lead 1 = written in the last 30 minutes (x), strong = new and 1.2x+; amt = the most contracts written in 30 minutes so far, day = the ratio of those 30 minutes (0 = none); most = more than at any other strike of its side
inline Mark markOf(const Read& R, const olp::Out& O, size_t i, double price, bool own = false)   // (3.7.1) own: the side the strike's ratio has (olp::putSide)
{
    Mark m; if (i >= R.s.size() || i >= O.rows.size()) return m; m.put = own ? olp::putSide(O, (int)i) : O.rows[i].px <= price + 1e-9; const Flow& f = m.put ? R.s[i].p : R.s[i].c; const std::vector<double>& b = m.put ? R.bp : R.bc; if (i < b.size()) m.day = b[i]; const std::vector<double>& a = m.put ? R.ap : R.ac; if (m.day > 0 && i < a.size()) m.amt = a[i];
    if (f.lead(DIM_X) > 0) { m.lead = 1; m.x = f.x(); m.strong = f.isNew && f.lead(rfl::WRITE_X) > 0; m.now = amtOf(f); if (m.strong && more(m.now, m.x, m.amt, m.day)) { m.day = m.x; m.amt = m.now; } } return m;
}

// (3.2.0, Rassul 2026-12-23 23:45 CT "for the day column have some indicator indincating that this is the most amount of writing", 23:47 "build") every row's mark and, a side, the strike with the most
// contracts written today in one 30 minutes (sold less bought; the ratio alone does not tell: 16 contracts and 400 are both 10x+). Even: the strike nearer to price
// (3.3.0, Rassul 2026-12-24 11:20 CT) shown: the TOP_N strikes a side with the most contracts, each number by itself ("30 min": the bright ones first), only strikes price can reach today
// (within half a normal day's range); the rest are left out. The box = the first of them. (3.5.0) the contracts and under them their ratio
inline double reachOf(double price, double adr) { return 0.5 * (adr > 0 ? adr : 0.009 * price) + oll::PX_TOL * price; }
// (review) yOf(row) = where its row stands, -1 = off the chart or covered: only what can be drawn is picked, and nothing within ROW_H of a bigger one - so a side with anything on the chart always has its box. None = every row
inline std::vector<Mark> marksOf(const Read& R, const olp::Out& O, double price, double adr, const std::function<int(size_t)>& yOf = nullptr, bool own = false)
{
    std::vector<Mark> v(O.rows.size()); const double reach = reachOf(price, adr); auto off = [&](size_t i) { return std::fabs(O.rows[i].px - price); }; for (size_t i = 0; i < v.size(); ++i) v[i] = markOf(R, O, i, price, own);
    std::vector<size_t> z[2]; std::vector<int> ys; std::vector<char> on(v.size(), 0);
    for (size_t i = 0; i < v.size(); ++i) if (v[i].day > 0 && off(i) <= reach && (!yOf || yOf(i) >= 0)) z[v[i].put ? 0 : 1].push_back(i);
    for (std::vector<size_t>& q : z) std::stable_sort(q.begin(), q.end(), [&](size_t a, size_t b) { return v[a].amt != v[b].amt ? v[a].amt > v[b].amt : off(a) < off(b); });
    size_t at[2] = { 0, 0 }; for (int r = 0; r < TOP_N; ++r) for (int c = 0; c < 2; ++c) for (; at[c] < z[c].size(); ++at[c]) { const size_t i = z[c][at[c]]; if (yOf) { int y = yOf(i);
                if (r == 0 && c == 1 && ys.size() == 1) { const int s = ROW_H - (ys[0] - y), dn = (s + 1) / 2; if (s > 0 && dn <= NUDGE) { v[i].dy = dn - s; y += dn - s; ys[0] += dn; for (size_t q = 0; q < v.size(); ++q) if (on[q]) v[q].dy = dn; } }   // (3.5.0) the two boxes on neighbouring strikes, price between them: the puts' a little down, the calls' a little up, so neither goes
                bool room = true; for (int q : ys) room = room && std::abs(q - y) >= ROW_H; if (!room) continue; ys.push_back(y); }
            on[i] = 1; if (r == 0 && v[i].amt > 0) v[i].most = true; ++at[c]; break; }
    for (size_t i = 0; i < v.size(); ++i) if (!on[i]) v[i].day = v[i].amt = 0;
    return v;
}

// (3.7.0) the dots beside the strikes' ratios: the Day column's picks (the 3 strikes a side with the most contracts written in 30 minutes today: new, 1.2x+ sold over bought, within half a normal day of price) that
// are not being bought back in the last 30 minutes. +1 = puts sold at / under price (possible support), -1 = calls sold over price (possible resistance)
inline std::vector<int> dotsOf(const Read& R, const olp::Out& O, double price, double adr)
{
    std::vector<int> v; if (!R.ok || !O.ok || R.s.size() != O.rows.size() || !(price > 0)) return v; v.assign(O.rows.size(), 0); const std::vector<Mark> m = marksOf(R, O, price, adr, nullptr, true);
    for (size_t i = 0; i < m.size(); ++i) if (m[i].day > 0 && (m[i].put ? R.s[i].p : R.s[i].c).lead(rfl::WRITE_X) >= 0) v[i] = m[i].put ? 1 : -1;
    return v;
}
inline std::string amtText(double v)   // 7  840  1,240  12.4K  124K  1.2M
{
    const long long q = std::max(1LL, (long long)std::llround(v)); char b[32]; if (q < 1000) std::snprintf(b, sizeof b, "%lld", q); else if (q < 10000) std::snprintf(b, sizeof b, "%lld,%03lld", q / 1000, q % 1000); else if (q < 99950) std::snprintf(b, sizeof b, "%.1fK", q / 1e3); else if (q < 999500) std::snprintf(b, sizeof b, "%.0fK", q / 1e3); else std::snprintf(b, sizeof b, "%.1fM", q / 1e6); return b;
}
// the column: L = its left edge, top = under the RS box / the calendar; the rows sit where the Options column has them
inline olp::Draw column(const Read& R, const olp::Out& O, double price, double adr, const std::function<int(double)>& yOf, const std::function<bool(int, int, int, int)>& keep, int L, int top, int bot, unsigned bg,
                        const std::function<std::vector<std::vector<int> >(int, int, int, int)>& parts, int fs = 10, std::vector<int>* rows = nullptr)   // rows = where each row stands on the chart (-1 = not on it), for the status line
{
    olp::Draw d; d.l = L; d.r = L + W; if (!R.ok || !O.ok || R.s.size() != O.rows.size()) { d.why = R.ok ? "no profile" : R.why; return d; } if (bot - top < HEAD_H + 60) { d.why = "no room under the RS box"; return d; }
    auto rect = [&](int l, int t, int r, int b, unsigned c) { if (r <= l || b <= t) return; olp::Item i; i.k = 0; i.l = l; i.t = t; i.r = r; i.b = b; i.col = i.fill = c; d.items.push_back(i); };
    auto text = [&](int x, int y, const std::string& s, unsigned c, bool bold, int al, int f) { olp::Item i; i.k = 1; i.l = x; i.t = y; i.s = s; i.col = c; i.bold = bold; i.align = al; i.fs = f; d.items.push_back(i); };
    for (const std::vector<int>& q : parts(L, top, L + W, bot)) if (q.size() == 4) rect(q[0], q[1], q[2], q[3], bg);
    for (const std::vector<int>& q : parts(L + W, top, L + W + 1, bot)) if (q.size() == 4 && q[3] > q[1]) { olp::Item s; s.k = 2; s.l = s.r = L + W; s.t = q[1]; s.b = q[3] - 1; s.col = olp::C_SEP; d.items.push_back(s); }
    if (keep(L, top, L + W, top + HEAD_H)) { text(L + W / 2, top + 10, "Day", olp::C_TXT, true, 2, fs); olp::Item r; r.k = 2; r.l = L; r.r = L + W - 1; r.t = r.b = top + HEAD_H - 1; r.col = olp::C_SEP; d.items.push_back(r); }
    auto at = [&](size_t i) { const int y = yOf(O.rows[i].px); return y < top + HEAD_H + UP + 6 + NUDGE || y > bot - DN - 8 - NUDGE || !keep(L, y - UP - 5 - NUDGE, L + W, y + DN + 7 + NUDGE) ? -1 : y; };
    const std::vector<Mark> mk = marksOf(R, O, price, adr, at); if (rows) { rows->resize(O.rows.size()); for (size_t i = 0; i < rows->size(); ++i) (*rows)[i] = at(i); }
    for (size_t i = 0; i < mk.size(); ++i) { const Mark& m = mk[i]; const unsigned c = m.put ? olp::C_PUT : olp::C_CALL; int y = m.day > 0 ? at(i) : -1; if (y < 0) continue; y += m.dy;
        ++d.shown; text(L + W / 2, y - UP, amtText(m.amt), c, true, 2, fs); if (m.most) rect(L + 3, y + DN - BOX_H / 2, L + W - 2, y + DN - BOX_H / 2 + BOX_H, c); text(L + W / 2, y + DN, oll::xText(m.day), m.most ? (m.put ? olp::C_BADGE_TXT_G : olp::C_BADGE_TXT_R) : c, true, 2, fs); }
    d.ok = true; return d;
}

// (3.6.0) THE SIGNAL COLUMN, in the Day column's place: the newest Buy / Sell of every market (Rassul 2026-12-29 09:49 CT "the signals mockup will be for all markets so it needs to mention the name of the market"),
// the newest on top, each from its candle's close for 15 minutes at most; a market's newer one takes the place of its older one
// LRA_BSA_<MKT> (Price Wave's 3-minute charts): "<ms>|<1 / -1>|<Vpoc | LPoc | CR | PS>|<close>|<END time>|<ms it goes>"; LRA_BSG_ of the chart: the same or "<ms>|0". on = the text is Price Wave's
struct Sig { bool on = false; int d = 0; std::string nm; double px = 0; long long t = 0, end = 0; std::string mkt; };
inline Sig decSig(const std::string& s, long long nowMs) {
    Sig g; if (s.empty() || s.size() > 200) return g; std::vector<std::string> x; size_t p = 0; for (;;) { const size_t q = s.find('|', p); x.push_back(s.substr(p, q == std::string::npos ? std::string::npos : q - p)); if (q == std::string::npos || x.size() > 7) break; p = q + 1; }
    const auto num = [](const std::string& v, long long& o) { char* e = nullptr; o = std::strtoll(v.c_str(), &e, 10); return !v.empty() && e && !*e; };
    long long ms = 0, d = 0; if (x.size() < 2 || !num(x[0], ms) || ms > nowMs || !num(x[1], d)) return g; g.on = true; if (x.size() != 6 || (d != 1 && d != -1)) return g;
    long long t = 0, end = 0; char* e = nullptr; const double c = std::strtod(x[3].c_str(), &e); if (x[3].empty() || !e || *e || !std::isfinite(c) || !(c > 0) || !num(x[4], t) || !num(x[5], end) || x[2].empty() || x[2].size() > 6 || nowMs >= end) return g;
    g.d = (int)d; g.nm = x[2]; g.px = c; g.t = t; g.end = end; return g; }
static const char* const SIG_MKTS[7] = { "ES", "NQ", "CL", "GC", "HG", "EU", "NG" };
static const int SIG_W = 56, SIG_H = 30, SIG_GAP = 4;   // the column; a badge: "NQ Sell" in black, its level in white, as under the candle
// get(market) = its LRA_BSA_ text; the ones that still show, newest first
template <class G> std::vector<Sig> sigList(G get, long long nowMs) {
    std::vector<Sig> v; for (const char* m : SIG_MKTS) { Sig g = decSig(get(std::string(m)), nowMs); if (!g.d) continue; g.mkt = m; v.push_back(g); }
    std::stable_sort(v.begin(), v.end(), [](const Sig& a, const Sig& b) { return a.t > b.t; }); return v; }
inline std::string sigText(const Sig& g) { return (g.mkt == "EU" ? std::string("6E") : g.mkt) + (g.d > 0 ? " Buy" : " Sell"); }
inline olp::Draw signalColumn(const std::vector<Sig>& v, const std::function<bool(int, int, int, int)>& keep, int L, int top, int bot, unsigned bg, const std::function<std::vector<std::vector<int> >(int, int, int, int)>& parts, int fs = 10)
{
    const int W2 = SIG_W; olp::Draw d; d.l = L; d.r = L + W2; if (bot - top < HEAD_H + 60) { d.why = "no room under the RS box"; return d; }
    auto rect = [&](int l, int t, int r, int b, unsigned c) { if (r <= l || b <= t) return; olp::Item i; i.k = 0; i.l = l; i.t = t; i.r = r; i.b = b; i.col = i.fill = c; d.items.push_back(i); };
    auto text = [&](int x, int y, const std::string& s, unsigned c, bool bold, int f) { olp::Item i; i.k = 1; i.l = x; i.t = y; i.s = s; i.col = c; i.bold = bold; i.align = 2; i.fs = f; d.items.push_back(i); };
    for (const std::vector<int>& q : parts(L, top, L + W2, bot)) if (q.size() == 4) rect(q[0], q[1], q[2], q[3], bg);
    for (const std::vector<int>& q : parts(L + W2, top, L + W2 + 1, bot)) if (q.size() == 4 && q[3] > q[1]) { olp::Item s; s.k = 2; s.l = s.r = L + W2; s.t = q[1]; s.b = q[3] - 1; s.col = olp::C_SEP; d.items.push_back(s); }
    if (keep(L, top, L + W2, top + HEAD_H)) { text(L + W2 / 2, top + 10, "Signal", olp::C_TXT, true, fs); olp::Item r; r.k = 2; r.l = L; r.r = L + W2 - 1; r.t = r.b = top + HEAD_H - 1; r.col = olp::C_SEP; d.items.push_back(r); }
    int y = top + HEAD_H + 3; for (const Sig& g : v) { while (y + SIG_H + 2 <= bot && !keep(L, y - 2, L + W2, y + SIG_H + 2)) y += 2;   // off the HOD / LOD table
        if (y + SIG_H + 2 > bot) { ++d.hidden; continue; }   // no room: the oldest ones
        ++d.shown; rect(L + 3, y, L + W2 - 2, y + SIG_H, g.d > 0 ? olp::C_PUT : olp::C_CALL); text(L + W2 / 2 + 1, y + 8, sigText(g), 0x00000000, true, fs); text(L + W2 / 2 + 1, y + 21, g.nm, 0x00FFFFFF, false, fs); y += SIG_H + SIG_GAP; }
    d.ok = true; return d;
}

inline std::string statusText(const Read& R, const olp::Out& O, double price, double adr, const Lines& T, const std::vector<int>* rows = nullptr)   // rows: from the last drawing, so it says what the chart shows
{
    std::string s = (T.l1.empty() ? std::string("-") : T.l1[0]) + " | " + (T.l2.empty() ? std::string("-") : T.l2[0]) + "," + olp::clock12(R.t0) + " - " + olp::clock12(R.t1);
    std::string y, z; const bool fit = rows && rows->size() == O.rows.size(); const std::vector<Mark> mk = marksOf(R, O, price, adr, fit ? std::function<int(size_t)>([rows](size_t i) { return (*rows)[i]; }) : nullptr); for (size_t i = 0; i < R.s.size() && i < mk.size(); ++i) { const Mark& m = mk[i]; const std::string k = olp::strikeText(O.rows[i].k) + (m.put ? " PW " : " CW "); if (m.day > 0) y += " " + k + amtText(m.amt) + " " + oll::xText(m.day) + ";"; if (m.most) z += " " + k + std::to_string((long long)std::llround(m.amt)) + ";"; }
    return s + ",day" + (y.empty() ? " -" : y) + ",most" + (z.empty() ? " -" : z);
}

}   // namespace owl
