// OptWriteLogic.h 1.1.0 (2026-12-23, lsOptionsProfile 3.1.0: Rassul 10:03 CT "werhe is the read at the top for the reinforcement column" - the read sits on top of this column) - THE WRITING COLUMN beside the Options column: who sold and who bought the calls and the puts at each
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
#include "OptLeftLogic.h"
#include "ReinforceLogic.h"

namespace owl {

static const char* const VERSION = "1.1.0";
static const int W = 128, BAR_MAX = 46, BAR_X = 21, HALF = 4, DY = 7, GAP = 30, HEAD_H = 100;   // GAP = the smallest distance between two rows
static const unsigned C_NONE = 0x005B6470;       // traded, but no side known

inline bool known(const std::string& mkt) { return mkt == "ES" || mkt == "NQ" || mkt == "GC" || mkt == "CL"; }
inline bool proven(const std::string& mkt) { return mkt == "ES" || mkt == "NQ"; }
inline rfl::Mode modeOf(const std::string& mkt) { if (mkt != "CL") return rfl::modeOf(mkt); rfl::Mode L; L.nKey = 10; L.nAway = 20; L.allExp = true; return L; }   // crude as measured: every expiry, contracts

struct Flow { double n = 0, sold = 0, bought = 0; };
struct Strike { double k = 0; Flow p, c; };
struct Side { int i = -1; bool put = false, isNew = false, few = true; double x = 0; int lead = 0; };   // x = sold / bought; lead +1 sold, -1 bought, 0 even / few
struct Mem { long long tExt = 0, key_ = 0; int dir = 0; double kKey = std::nan(""), kFar = std::nan(""); int key = 0, far = 0; };   // the last CLOSED candle's read in the same pullback (key_ = its end; as measured): a side stays down to 1.1x
struct Read {
    bool ok = false; std::string why = "not read"; int dir = 0; std::vector<Strike> s; Side key, far;
    bool atExt = false, written = false; std::string v, l1, l2; int tv = 0, t1 = 0;   // the lines and their tone (+1 green, -1 red, 0 white)
};

inline std::string code(const Side& d) { return d.few || d.lead == 0 || !d.isNew ? std::string() : std::string(d.put ? "P" : "C") + (d.lead > 0 ? "W" : "B"); }
inline std::string words(const Side& d)
{
    const std::string S = d.put ? "Puts" : "Calls"; if (d.i < 0 || d.few) return "Few " + std::string(d.put ? "puts" : "calls") + " traded";
    const double v = rfl::lead(d.x); if (d.lead == 0) return S + " even: " + rfl::xText(v);
    if (!d.isNew) return S + (d.lead > 0 ? " sold " : " bought ") + rfl::xText(v) + ", not new";
    return S + (d.lead > 0 ? " written: " : " bought: ") + rfl::sizeWord(v) + " " + rfl::xText(v);
}
inline int sideOf(double x, int was) { return x >= (was > 0 ? rfl::KEEP_X : rfl::WRITE_X) - 1e-9 ? 1 : x <= 1 / (was < 0 ? rfl::KEEP_X : rfl::WRITE_X) + 1e-9 ? -1 : 0; }

// only the minutes before tEnd (Central key, a full minute); price and adr (a normal day's range, points) at that moment
inline Read build(const rfl::Feed& F, const rfl::Wave& Wv, long long tEnd, double price, double adr, const Mem& was, double farFrom = std::nan(""))
{
    Read R; R.dir = Wv.dir;
    if (Wv.tExt >= tEnd && rfl::okWave(Wv) && F.ok) { R.ok = R.atExt = true; R.why.clear(); R.v = Wv.dir > 0 ? "At the high: no pullback yet" : "At the low: no pullback yet"; return R; }   // (review) the extreme is the forming candle
    const rfl::Mode L = modeOf(F.mkt); const bool same = was.tExt == Wv.tExt && was.dir == Wv.dir;
    const rfl::Read K = rfl::at(F, Wv, tEnd, price, adr, same ? was.kKey : std::nan(""), same ? was.key : 0, 0, &L);
    if (!K.ok) { R.why = K.why; return R; }
    const size_t n = F.k.size(); const int A = Wv.dir > 0 ? 0 : 1, B = 1 - A; const double w = L.allExp ? 1.0 : 0.1; std::vector<double> v[2], v0[2]; for (int c = 0; c < 2; ++c) { v[c].assign(n, 0); v0[c].assign(n, 0); }
    R.s.resize(n); for (size_t i = 0; i < n; ++i) R.s[i].k = F.k[i];
    for (const rfl::Minute& M : F.m) { if (M.t >= tEnd) break; const bool in = M.t >= Wv.tExt;
        for (const rfl::Cell& q : M.c) { const size_t i = (size_t)q.i; for (int c = 0; c < 2; ++c) { v[c][i] += q.v[c]; if (!in) { v0[c][i] += q.v[c]; continue; }
            Flow& f = c == 0 ? R.s[i].p : R.s[i].c; const int b = (L.allExp ? 8 : 2) + 2 * c; f.sold += q.v[b] * w; f.bought += q.v[b + 1] * w; f.n += L.allExp ? q.v[b] + q.v[b + 1] : q.v[6 + c]; } } }
    R.ok = true; R.why.clear(); R.key.put = A == 0; R.far.put = B == 0;
    if (std::isfinite(K.k)) { for (size_t i = 0; i < n; ++i) if (std::fabs(F.k[i] - K.k) < 1e-9) R.key.i = (int)i; R.key.x = K.x; R.key.few = K.few; R.key.isNew = K.isNew; R.key.lead = K.side; }
    {   const std::vector<double>& o = B == 0 ? F.op : F.oc; const double reach = 0.5 * (adr > 0 ? adr : 0.009 * price); double best = 0;
        for (int pass = std::isfinite(farFrom) ? 0 : 1; pass < 2 && R.far.i < 0; ++pass) for (size_t i = 0; i < n; ++i) { const double g = Wv.dir * (F.k[i] - price), q = o[i] + v[B][i]; if (g < -1e-9 || (int)i == R.key.i) continue;
            if (pass == 0 ? Wv.dir * (F.k[i] - farFrom) < -1e-9 || Wv.dir * (F.k[i] - Wv.ext) > 1e-9 : g > reach) continue;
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

// (1.1.0) the read on top of the column, short enough for 118 px: the answer with its size, the key strike's side, the other side's; each line with its shorter forms
struct Top { std::vector<std::string> t; unsigned col = 0; };
inline std::vector<Top> topLines(const Read& R)
{
    std::vector<Top> o; auto put = [&](std::vector<std::string> t, int tone) { Top q; q.t = t; q.col = tone > 0 ? olp::C_PUT : tone < 0 ? olp::C_CALL : olp::C_TXT; o.push_back(q); };
    const bool up = R.dir > 0; if (R.atExt) { put({ up ? "At the high" : "At the low" }, 0); put({ "No pullback yet" }, 0); return o; }
    if (R.written) { const std::string B = up ? "Bullish: " : "Bearish: ", z = rfl::sizeWord(rfl::lead(R.key.x)); put({ B + z + " ?", B + (z == "Very Heavy" ? "V. Heavy" : z) + " ?", B + "yes ?" }, R.tv); } else put({ "Not reinforced" }, 0);
    auto side = [&](const Side& d, int tone) { const std::string S = d.put ? "Puts " : "Calls "; if (d.i < 0 || d.few) { put({ "Few " + std::string(d.put ? "puts" : "calls") }, 0); return; }
        const std::string x = rfl::xText(rfl::lead(d.x)); put({ S + (d.lead == 0 ? "even " : d.lead < 0 ? "bought " : d.isNew ? "written " : "sold ") + x, S + x }, tone); };
    side(R.key, R.t1); side(R.far, 0); return o;
}

inline bool roomFor(int top, int bot) { return bot - top >= HEAD_H + 90; }

// the column: L = its left edge, [top, bot) = its height, yOf = the chart's y of a price, keep = false on something that must stay visible, parts = the pieces of the
// background that may be painted
inline olp::Draw column(const Read& R, const std::function<int(double)>& yOf, const std::function<bool(int, int, int, int)>& keep, int L, int top, int bot, unsigned bg,
                        const std::function<std::vector<std::vector<int> >(int, int, int, int)>& parts, int fs = 10,
                        const std::function<std::string(const std::vector<std::string>&, int)>& fit = std::function<std::string(const std::vector<std::string>&, int)>())
{
    olp::Draw d; d.l = L; d.r = L + W; if (!R.ok) { d.why = R.why; return d; } if (!roomFor(top, bot)) { d.why = "no room under the RS box"; return d; }
    auto rect = [&](int l, int t, int r, int b, unsigned c) { if (r <= l || b <= t) return; olp::Item i; i.k = 0; i.l = l; i.t = t; i.r = r; i.b = b; i.col = i.fill = c; d.items.push_back(i); };
    auto text = [&](int x, int y, const std::string& s, unsigned c, bool bold, int al, int f) { olp::Item i; i.k = 1; i.l = x; i.t = y; i.s = s; i.col = c; i.bold = bold; i.align = al; i.fs = f; d.items.push_back(i); };
    for (const std::vector<int>& q : parts(L, top, L + W, bot)) if (q.size() == 4) rect(q[0], q[1], q[2], q[3], bg);
    for (const std::vector<int>& q : parts(L + W, top, L + W + 1, bot)) if (q.size() == 4 && q[3] > q[1]) { olp::Item s; s.k = 2; s.l = s.r = L + W; s.t = q[1]; s.b = q[3] - 1; s.col = olp::C_SEP; d.items.push_back(s); }
    if (keep(L, top, L + W, top + HEAD_H)) { text(L + W / 2, top + 10, "Reinforcement", olp::C_TXT, true, 2, fs + 1); text(L + W / 2, top + 27, R.dir > 0 ? "since the high" : "since the low", olp::C_MUT, false, 2, fs);
        int y = top + 46; for (const Top& q : topLines(R)) { text(L + 5, y, fit ? fit(q.t, W - 10) : q.t[0], q.col, false, 0, fs); y += 18; }
        olp::Item r; r.k = 2; r.l = L; r.r = L + W - 1; r.t = r.b = top + HEAD_H - 4; r.col = olp::C_SEP; d.items.push_back(r); }
    // the rows: the key strike, the far one, then the busiest first, 30 px apart at least
    struct V { int y, i; double n; }; std::vector<V> all, on; const int y0 = top + HEAD_H + DY + HALF + 3, y1 = bot - DY - HALF - 3;
    for (size_t i = 0; i < R.s.size(); ++i) { V q; q.y = yOf(R.s[i].k); q.i = (int)i; q.n = R.s[i].p.n + R.s[i].c.n; if (q.y < y0 || q.y > y1 || !keep(L, q.y - DY - HALF - 3, L + W, q.y + DY + HALF + 3)) { ++d.hidden; continue; }
        const int r = q.i == R.key.i ? 2 : q.i == R.far.i ? 1 : 0; if (!r && q.n < 1) continue; if (r) q.n = 1e15 * r; all.push_back(q); }
    std::stable_sort(all.begin(), all.end(), [](const V& a, const V& b) { return a.n > b.n; });
    double mx = 0; for (const V& q : all) { bool ok = true; for (const V& o : on) if (std::abs(o.y - q.y) < GAP) ok = false; if (!ok) { ++d.hidden; continue; } on.push_back(q); mx = std::max(mx, std::max(R.s[(size_t)q.i].p.n, R.s[(size_t)q.i].c.n)); }
    for (const V& q : on) { const Strike& s = R.s[(size_t)q.i]; ++d.shown;
        for (int c = 0; c < 2; ++c) { const bool put = c == 1; const Flow& f = put ? s.p : s.c; const int y = q.y + (put ? DY : -DY), x = L + BAR_X;
            text(L + 3, y, put ? "P" : "C", olp::C_MUT, false, 0, fs);
            if (f.n >= 1 && mx > 0) { const int len = std::max(3, (int)std::lround(f.n / mx * BAR_MAX)); const double t = f.sold + f.bought, g = put ? f.sold : f.bought;
                if (t < 0.5) rect(x, y - HALF, x + len, y + HALF, C_NONE); else { const int m = (int)std::lround(len * g / t); rect(x, y - HALF, x + m, y + HALF, olp::C_PUT); rect(x + m, y - HALF, x + len, y + HALF, olp::C_CALL); } }
            const Side* e = q.i == R.key.i && R.key.put == put ? &R.key : q.i == R.far.i && R.far.put == put ? &R.far : nullptr;
            if (!e) continue;
            if (!e->few) { const std::string cd = code(*e); const unsigned col = e == &R.key && R.t1 != 0 && !cd.empty() ? (R.t1 > 0 ? olp::C_PUT : olp::C_CALL) : olp::C_TXT; text(L + W - 3, y, (cd.empty() ? std::string() : cd + " ") + rfl::xText(rfl::lead(e->x)), col, true, 1, fs); }
            text(L + W - 3, q.y + (put ? -DY : DY), olp::strikeText(s.k), olp::C_MUT, false, 1, fs); }   // the strike on the row's other line
    }
    d.ok = true; return d;
}
inline std::string statusText(const Read& R)
{
    if (!R.ok) return "none: " + R.why; if (R.atExt) return R.v;
    auto one = [&](const char* nm, const Side& d) { if (d.i < 0) return std::string(nm) + " none"; const Strike& s = R.s[(size_t)d.i]; const Flow& f = d.put ? s.p : s.c; char b[160];
        std::snprintf(b, sizeof b, "%s %s %s x %.2f sold %.0f bought %.0f contracts %.0f new %d few %d", nm, olp::strikeText(s.k).c_str(), code(d).empty() ? "-" : code(d).c_str(), d.x, f.sold, f.bought, f.n, d.isNew ? 1 : 0, d.few ? 1 : 0); return std::string(b); };
    return R.v + " | " + R.l1 + " | " + R.l2 + "," + one("key", R.key) + "," + one("far", R.far);
}

}   // namespace owl
