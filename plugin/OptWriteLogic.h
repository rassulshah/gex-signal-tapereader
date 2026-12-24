// OptWriteLogic.h 2.0.0 (2026-12-23, lsOptionsProfile 3.3.0) - THE TWO LINES under "Options" for the markets without SPX: NQ, gold and crude, from the live trades of their own options
// (his Databento plan; lra.options_live -> LRA-OptLive-<MKT>.csv). ES has the same two lines from MenthorQ's Prism (OptLiveLogic.h).
// Rassul 2026-12-23: 19:07 CT "we wil have the read focus on only what it did before which was the put writing and call buying and then below that there will be the bars then tags then the badge",
// 19:46 "i want it like it was before but we are just making it relative to bo waves, rly waves and cobs", 19:54 "this will be our base line . it is simple and effective ... for es , we use the spx
// and prism and that for everything else we use menthorq and databento". (1.x: a second column beside the Options column, "Since the high / low", and a five-line read: gone.)
//   strike   the PS badge's own strike (a down wave: the CR badge's), as the nearest strike of the live file
//   new      2%+ of the interest it had at the extreme was traded since AND today's volume is over the open interest
//   line 1   new and sold 1.2x+ as many as bought (kept to 1.1x): "Put writing: Moderate 2.0x ?"; new: "Puts building"; else "No new puts"
//   line 2   the calls from price up to half a normal day (a down wave: the puts below): "Call buying: ...", "Call writing: ...", "Calls even 1.0x", "Few calls"
//   colour   line 1 green (a down wave red) only in NQ (ES + NQ, 54 days: held 62 of 96, 65%, 50% normal); white in gold (9 of 20, 48% normal) and crude (24 of 37, 60%)
//   nothing  no live trades, another contract, the extreme is the forming candle: no lines
// SDK-free; tests_optprofile/t_two.cpp.
#pragma once
#include "OptLiveLogic.h"
#include "ReinforceLogic.h"

namespace owl {

static const char* const VERSION = "2.0.0";
static const double NEAR_PCT = 0.001;            // the badge's strike (gold: a GLD strike moved to gold's price; a chart on another month) and the live file's nearest one: at most 0.1% of the price or half a strike step apart

inline bool known(const std::string& mkt) { return mkt == "NQ" || mkt == "GC" || mkt == "CL"; }
inline bool proven(const std::string& mkt) { return mkt == "NQ"; }
inline rfl::Mode modeOf(const std::string& mkt) { if (mkt != "CL") return rfl::modeOf(mkt); rfl::Mode L; L.nKey = 10; L.nAway = 20; L.allExp = true; return L; }   // crude as measured: every expiry, contracts

struct Mem { long long tExt = 0, key_ = 0; int dir = 0; double k = std::nan(""); int side = 0, aSide = 0; };   // the last CLOSED candle's read in the same pullback (key_ = its end): a side stays down to 1.1x
struct Read {
    bool ok = false; std::string why = "not read"; int dir = 0;
    double k = std::nan(""), sold = 0, bought = 0, n = 0, x = 0; bool isNew = false, few = true, written = false; int side = 0;   // the badge's strike: side +1 sold leads, -1 bought, 0 even / few
    double aSold = 0, aBought = 0, an = 0, ax = 0; bool aFew = true; int aSide = 0;                                             // the other side: +1 bought leads, -1 sold
    std::vector<std::string> l1s, l2s; int t1 = 0, t2 = 0;                                                                     // the lines, shorter each time, and their tone (+1 green, -1 red, 0 white)
};
inline int sideOf(double x, int was) { return x >= (was > 0 ? rfl::KEEP_X : rfl::WRITE_X) - 1e-9 ? 1 : x <= 1 / (was < 0 ? rfl::KEEP_X : rfl::WRITE_X) + 1e-9 ? -1 : 0; }

// the live strike the badge stands for (NaN: none near enough)
inline long indexAt(const rfl::Feed& F, double badge, double price)
{
    long p = -1; if (!std::isfinite(badge)) return p;
    for (size_t i = 0; i < F.k.size(); ++i) if (p < 0 || std::fabs(F.k[i] - badge) < std::fabs(F.k[(size_t)p] - badge)) p = (long)i;
    if (p < 0) return p;
    double step = 0; const size_t q = (size_t)p; if (q > 0) step = F.k[q] - F.k[q - 1]; if (q + 1 < F.k.size()) step = step > 0 ? std::min(step, F.k[q + 1] - F.k[q]) : F.k[q + 1] - F.k[q];
    return std::fabs(F.k[q] - badge) <= std::max(NEAR_PCT * price, 0.5 * step + 1e-9) ? p : -1;
}
inline double strikeAt(const rfl::Feed& F, double badge, double price) { const long p = indexAt(F, badge, price); return p < 0 ? std::nan("") : F.k[(size_t)p]; }

// only the minutes before tEnd (Central key, a full minute); price and adr (a normal day's range, points) at that moment; badge = the PS / CR badge's price (NaN: none, no line 1)
inline Read build(const rfl::Feed& F, const rfl::Wave& W, long long tEnd, double price, double adr, double badge, const Mem& was)
{
    Read R; R.dir = W.dir;
    if (rfl::okWave(W) && F.ok && W.tExt >= tEnd) { R.why = "at the extreme: no pullback yet"; return R; }
    const rfl::Mode L = modeOf(F.mkt); const bool same = was.tExt == W.tExt && was.dir == W.dir;
    const rfl::Read K = rfl::at(F, W, tEnd, price, adr, std::nan(""), 0, same ? was.aSide : 0, &L);
    if (!K.ok) { R.why = K.why; return R; }
    R.ok = true; R.why = "ok"; const bool up = W.dir > 0; const std::string S = up ? "Put" : "Call", s = up ? "puts" : "calls", O = up ? "Call" : "Put", o = up ? "calls" : "puts";
    const long p = indexAt(F, badge, price);
    if (p >= 0) {
        const int A = up ? 0 : 1, b = (L.allExp ? 8 : 2) + 2 * A; const double w = L.allExp ? 1.0 : 0.1; double v = 0, v0 = 0; const double oi = (up ? F.op : F.oc)[(size_t)p]; R.k = F.k[(size_t)p];
        for (const rfl::Minute& M : F.m) { if (M.t >= tEnd) break; for (const rfl::Cell& q : M.c) { if ((long)q.i != p) continue; v += q.v[A]; if (M.t < W.tExt) { v0 += q.v[A]; continue; }
                R.sold += q.v[b] * w; R.bought += q.v[b + 1] * w; R.n += L.allExp ? q.v[b] + q.v[b + 1] : q.v[6 + A]; } }
        R.x = (R.sold + 1) / (R.bought + 1); R.few = R.n < L.nKey; R.isNew = (v - v0) / std::max(1.0, oi + v0) >= rfl::NEW_SHARE && v >= std::max(1.0, oi);
        if (!R.few) R.side = sideOf(R.x, same && std::isfinite(was.k) && std::fabs(was.k - R.k) < 1e-9 ? was.side : 0);
        R.written = R.isNew && R.side > 0;
        if (R.written) { R.l1s = oll::forms(S + " writing", R.x); R.t1 = proven(F.mkt) ? W.dir : 0; } else R.l1s.push_back(R.isNew ? S + "s building" : "No new " + s); }
    R.aSold = K.aSold; R.aBought = K.aBought; R.an = K.an; R.ax = K.ax; R.aFew = K.aFew; R.aSide = K.aSide;
    if (R.aFew) R.l2s.push_back("Few " + o);
    else if (R.aSide > 0) { R.l2s = oll::forms(O + " buying", R.ax); R.t2 = W.dir; }
    else if (R.aSide < 0) { R.l2s = oll::forms(O + " writing", 1 / R.ax); R.t2 = -W.dir; }
    else R.l2s.push_back(O + "s even " + rfl::xText(rfl::lead(R.ax)));
    return R;
}
inline Mem memOf(const Read& R, const rfl::Wave& W, long long key) { Mem m; m.tExt = W.tExt; m.dir = W.dir; m.key_ = key; m.k = R.k; m.side = R.side; m.aSide = R.aSide; return m; }

inline std::string statusText(const Read& R)
{
    char b[220]; std::snprintf(b, sizeof b, "%s | %s,strike %.10g x %.2f sold %.0f bought %.0f contracts %.0f new %d few %d,other side x %.2f sold %.0f bought %.0f contracts %.0f few %d", R.l1s.empty() ? "-" : R.l1s[0].c_str(), R.l2s.empty() ? "-" : R.l2s[0].c_str(),
        std::isfinite(R.k) ? R.k : 0.0, R.x, R.sold, R.bought, R.n, R.isNew ? 1 : 0, R.few ? 1 : 0, R.ax, R.aSold, R.aBought, R.an, R.aFew ? 1 : 0); return b;
}

}   // namespace owl
