// LiqLines.h 1.0.0 (2026-12-27) - the liquidity lines on the session chart (lsSessionCandles 1.7.0) and the 4-hour chart (ls3hBO 1.3.0).
// Rassul 2026-12-27 CT, 11:52 "That Asia lo liquidity going across was helpfull. I want to see liquidity like that, going acrosss.", 11:53 "The session
// charts should show it like that too to make it obvious liquidity at Asia low", 12:19 "this looks good , its more focused", 12:25 "are you covering
// all the key levels ?", 12:26 "you can abbreviate to LLO and ALO", 12:27 "put the level name before on the left side of the purple line", 12:31 "Irt
// maybe closed so can you just pull it instead", 12:40 "starting the purple liquidity based on the prior day , so they all have a ssymentrical starting
// point", 12:43 "connect the name right next to the purpole line and put the amount on top of the purpole line" (mockup crude_liquidity_amount_on_top.html).
// WHO WORKS THEM OUT: the bridge (analytics\lra\liq_lines.py has the rule) from every order of the exchange feed, IRT open or not; it writes
//   lsFlexLevels\LRA-RestLines-<MKT>.csv  "LLN1|<market>|<contract>|<session start>|<data to>|<state>|<zone>" then "L|<1 bid / 0 offer>|<price>|<lots>|<name>|
//   <from>|<to>|<rest / swept / pulled>" a line, "END|<lines>" (a file without its END is not used). Times: Central seconds (days x 86400 + second of day).
// THE SESSION CHART (13:21 "2 target liquidity and i pullback liqudity", 13:24 "adabpted o the the session bars", 13:28 "look for liqudity above the completed session and instead of saying T1
//   actaully mention the level name", 13:31 "2 external liquidty above and below the prior sessions in the two ranges and then look for the vpoc and lpo inside", 13:35 "at or deepter than 50%
//   similar to the 3 min"; mockup crude_session_vpoc.html) has its own file, LRA-SessLines-<MKT>.csv: "SLN1|..." and a ninth field, P the pullback (LPoc, purple), V the session's volume
//   POC (the 3-minute chart's POC colour, no amount), T an order price past the session's high / low (blue, the level's name). Each starts at the close of its session.
// HERE: reading that file and laying the lines out. The 4-hour chart: purple, all the same width, all from the prior day's end (17:00); the level's name (purple) touches the line's
//   start, the lots (purple too, 12:45 "make the amount purple") stand on top of it there; swept = a white dot ON the candle that reached it, pulled = a white X, still resting = to the last candle. SDK-free; tests_liqlines.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

namespace lln {

static const char* const VERSION = "1.0.0";
static const size_t MAX_FILE = 32768, MAX_LINES = 24, MAX_SESS = 200;
static const long long POLL_MS = 2000, LATE_S = 900;
static const unsigned C_LINE = 0x00B278FF, C_TGT = 0x004A8CFF, C_VPOC = 0x0022D3EE, C_MARK = 0x00EBF0F8, C_BACK = 0x00000000;   // 0x00RRGGBB
static const int LINE_W = 3, DOT_R = 5, GAP = 2;

struct Line { bool bid = true; double px = 0; long long lots = 0; std::string nm; long long t0 = 0, t1 = 0; int end = 0; char role = 0; };   // end 0 still resting, 1 swept, 2 pulled
struct File { bool ok = false; std::string why = "not read yet", mkt, sym, state; long long day = 0, to = 0; double zone = 0; std::vector<Line> L; };

inline std::vector<std::string> split(const std::string& s, char d) { std::vector<std::string> f; size_t a = 0; while (true) { const size_t c = s.find(d, a); f.push_back(s.substr(a, c == std::string::npos ? c : c - a)); if (c == std::string::npos) return f; a = c + 1; } }
inline bool toI(const std::string& s, long long& v) { if (s.empty() || s.size() > 15) return false; for (size_t i = s[0] == '-' ? 1 : 0; i < s.size(); ++i) if (s[i] < '0' || s[i] > '9') return false; if (s == "-") return false; v = std::strtoll(s.c_str(), nullptr, 10); return true; }
inline bool toD(const std::string& s, double& v) { if (s.empty() || s.size() > 24) return false; for (char c : s) if (!((c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+' || c == 'e')) return false; char* e = nullptr; v = std::strtod(s.c_str(), &e); return e && *e == 0 && std::isfinite(v); }
inline unsigned colorOf(const Line& q) { return q.role == 'T' ? C_TGT : q.role == 'V' ? C_VPOC : C_LINE; }
// strict: anything garbled or unfinished = nothing, with the reason; ses = the session chart's file
inline File parse(const std::string& t, const std::string& mkt, bool ses = false) {
    File f; auto bad = [&](const char* w) { File g; g.why = w; return g; };
    if (t.empty()) return bad("no file");
    if (t.size() > MAX_FILE) return bad("too long");
    size_t i = 0; bool head = false, end = false;
    while (i < t.size()) {
        size_t j = t.find('\n', i); if (j == std::string::npos) return bad("cut off"); std::string l = t.substr(i, j - i); i = j + 1; if (!l.empty() && l.back() == '\r') l.pop_back();
        if (end) return bad("text after END");
        const std::vector<std::string> x = split(l, '|');
        if (!head) {
            if (x.size() != 7 || x[0] != (ses ? "SLN1" : "LLN1")) return bad("not a lines file");
            if (x[1] != mkt) return bad("another market");
            f.mkt = x[1]; f.sym = x[2]; f.state = x[5];
            if (!toI(x[3], f.day) || !toI(x[4], f.to) || !toD(x[6], f.zone) || f.day <= 0) return bad("a bad header");
            head = true; continue; }
        if (x[0] == "END") { long long n = -1; if (x.size() != 2 || !toI(x[1], n) || n != (long long)f.L.size()) return bad("the count does not match"); end = true; continue; }
        long long side = 0; Line q;
        if (x[0] != "L" || x.size() != (ses ? 9u : 8u) || f.L.size() >= (ses ? MAX_SESS : MAX_LINES) || !toI(x[1], side) || side < 0 || side > 1 || !toD(x[2], q.px) || !(q.px > 0) || !toI(x[3], q.lots) || q.lots <= 0 || x[4].empty() || x[4].size() > 8 || !toI(x[5], q.t0) || !toI(x[6], q.t1) || q.t1 < q.t0) return bad("a bad line");
        q.bid = side == 1; q.nm = x[4]; q.end = x[7] == "swept" ? 1 : x[7] == "pulled" ? 2 : x[7] == "rest" ? 0 : -1; if (q.end < 0) return bad("a bad line");
        if (ses) { if (x[8] != "P" && x[8] != "T" && x[8] != "V") return bad("a bad line"); q.role = x[8][0]; }
        f.L.push_back(q); }
    if (!head || !end) return bad("cut off");
    f.ok = true; f.why = "ok"; return f; }

// the start (17:00 CT) of the session a candle ending at t belongs to: Monday's began on Sunday, Friday evening / the weekend = Monday's
inline long long dayStart(long long t) {
    long long d = (t - 1 + 7 * 3600) / 86400; const int w = (int)(((d % 7) + 11) % 7);   // 0 = Sunday (1970-01-01 was a Thursday)
    if (w == 6) d += 2; else if (w == 0) d += 1;
    return (d - 1) * 86400 + 61200; }
// the same contract: month letter and the year's last digit ("NGG27" = "NGG7", "ESH7"); a chart without a month (a continuous one) shows the front
inline bool sameContract(const std::string& chart, const std::string& file) {
    auto key = [](const std::string& s) { size_t n = s.size(), i = n; while (i > 0 && s[i - 1] >= '0' && s[i - 1] <= '9') --i; if (i == n || i == 0 || n - i > 2) return std::string(); const char m = s[i - 1]; if (std::string("FGHJKMNQUVXZ").find(m) == std::string::npos) return std::string(); return std::string(1, m) + s[n - 1]; };
    const std::string a = key(chart), b = key(file); return a.empty() || b.empty() || a == b; }

// the file, looked at every 2 s; the last good one stays while it is being written
struct Reader { File f; std::string raw, path; long long ms = -1; int bad = 0; bool ses = false;
    bool poll(const std::string& p, const std::string& mkt, long long now) {   // true = it changed
        if (p == path && ms >= 0 && now >= ms && now - ms < POLL_MS) return false;
        const bool other = p != path; if (other) { path = p; f = File(); raw.clear(); bad = 0; } ms = now;
        std::ifstream in(p.c_str(), std::ios::binary); if (!in) { if (raw.empty() && !f.ok) { f.why = "no file"; return other; } if (++bad < 5) return other; f = File(); f.why = "no file"; raw.clear(); return true; }
        std::string t(MAX_FILE + 1, '\0'); in.read(&t[0], (std::streamsize)t.size()); t.resize((size_t)in.gcount());
        if (t == raw && !t.empty()) { bad = 0; return other; }
        const File g = parse(t, mkt, ses); if (!g.ok) { if (f.ok && ++bad < 5) return other; f = g; raw = t; return true; }
        f = g; raw = t; bad = 0; return true; } };
// what the chart shows of it: the lines of the session its last candle belongs to, this contract's; the orders behind the chart by more than 15 minutes = none.
// nowT = the clock on the chart's time (a forming candle's time is its end)
inline std::string whyNot(const File& f, const std::string& sym, long long lastT, long long nowT = 0) {
    if (!f.ok) return f.why;
    if (!sameContract(sym, f.sym)) return "for " + f.sym;
    if (lastT <= 0) return "no candles";
    if (f.L.empty() || !f.L[0].role) { if (dayStart(lastT) != f.day) return "of another session"; }   // the session chart's lines span the days: each stands at its own time
    const long long at = nowT > 0 ? std::min(lastT, nowT) : lastT;
    if (f.state != "closed" && at - f.to > LATE_S) return "the orders stopped " + std::to_string((at - f.to) / 60) + " min ago";
    return std::string(); }

struct Rect { int l = 0, t = 0, r = 0, b = 0; };
inline bool hit(const Rect& a, const Rect& b) { return a.l < b.r && b.l < a.r && a.t < b.b && b.t < a.b; }
struct Prim { int k = 0; int x0 = 0, y0 = 0, x1 = 0, y1 = 0; unsigned col = 0; std::string s; };   // 0 a filled box, 1 bold text (top left), 2 a line, 3 an oval
// (Session Candles 1.7.1 / 3h BO 1.3.1, Rassul 2026-12-27 17:49 CT "when i move the chart , sometimes i get all of these levels") the place of a candle that is out of view is counted on in bar
// widths from the first / last candle in view; with empty hours on the axis (a holiday, the weekend) those have no candles of their own, so the count fell
// short and lines of sessions left of the view were drawn on the empty hours. A candle out of view is never placed inside the pane
inline long long outOfView(long long x, long long bar, long long first, long long last, int paneL, int paneR) { return bar < first ? std::min(x, (long long)paneL - 1) : bar > last ? std::max(x, (long long)paneR + 1) : x; }
// the chart: pane, x of the start (off = the start is left of the pane; X0 = each line its own), a line's end x, price -> y, the text width, the candles
struct In { Rect pane; int x0 = 0; bool off = false; std::function<int(double)> Y; std::function<int(const Line&)> X0, X1; std::function<int(const std::string&)> W; int th = 13; };
struct Row { Line q; int y = 0, xa = 0, xb = 0; bool out = false; };   // a line on the pane: from xa to xb
struct Plan { std::vector<Row> rows; int offPane = 0; };
inline Plan plan(const std::vector<Line>& L, const In& in) {
    Plan P; for (const Line& q : L) { Row r; r.q = q; r.y = in.Y(q.px); const int xe = in.X1(q);
        if (r.y < in.pane.t + 3 || r.y > in.pane.b - 3 || xe <= in.pane.l + 4) { ++P.offPane; continue; }
        const int w = in.W(q.nm), s = in.X0 ? in.X0(q) : in.x0; if (s > in.pane.r - 4) { ++P.offPane; continue; }
        r.out = in.off || s - GAP - w < in.pane.l + 1;        // the start is out of view: the name at the pane's left edge, the line after it
        r.xa = r.out ? in.pane.l + 2 + w + GAP : s; r.xb = std::min(xe, in.pane.r - 1);
        if (r.xb < r.xa + 4) { ++P.offPane; continue; }   // it ended at the pane's left edge
        P.rows.push_back(r); }
    std::sort(P.rows.begin(), P.rows.end(), [](const Row& a, const Row& b) { return a.y != b.y ? a.y < b.y : a.q.t0 < b.q.t0; });
    return P; }
// the space the lines take (texts of the chart keep out of it)
inline std::vector<Rect> rects(const Plan& P) { std::vector<Rect> o; for (const Row& r : P.rows) { const int p = r.q.end ? DOT_R + 1 : 2; if (r.xb >= r.xa) o.push_back(Rect{ r.xa, r.y - 2, r.xb + 1, r.y + 3 }); if (r.q.end) o.push_back(Rect{ r.xb - p, r.y - p, r.xb + p + 1, r.y + p + 1 }); } return o; }
inline std::vector<Prim> lines(const Plan& P) {
    std::vector<Prim> o; auto add = [&](int k, int x0, int y0, int x1, int y1, unsigned c) { Prim q; q.k = k; q.x0 = x0; q.y0 = y0; q.x1 = x1; q.y1 = y1; q.col = c; o.push_back(q); };
    for (const Row& r : P.rows) { const unsigned c = colorOf(r.q); if (r.xb > r.xa) add(0, r.xa, r.y - LINE_W / 2, r.xb, r.y + LINE_W / 2, c);
        if (r.q.end == 1) { add(3, r.xb - DOT_R, r.y - DOT_R, r.xb + DOT_R, r.y + DOT_R, c); add(3, r.xb - DOT_R + 2, r.y - DOT_R + 2, r.xb + DOT_R - 2, r.y + DOT_R - 2, C_MARK); }
        else if (r.q.end == 2) for (int d = 0; d < 2; ++d) { add(2, r.xb - 4 + d, r.y - 4, r.xb + 4 + d, r.y + 4, C_MARK); add(2, r.xb - 4 + d, r.y + 4, r.xb + 4 + d, r.y - 4, C_MARK); } }
    return o; }
// the names touch the start of their lines; something there (a candle, a text, another name) = a little higher (offers) / lower (bids), never left out. The lots
// stand on top of the line at its start; something there = a little further along, behind the line's end when the line above is too close, else under it.
// No free place for a name beside the start (a candle's body) = it stands on top of the line, before the lots
inline std::vector<Prim> names(const Plan& P, const In& in, std::vector<Rect> busy) {
    std::vector<Prim> o; const int h = in.th; std::vector<Rect> own = rects(P); busy.insert(busy.end(), own.begin(), own.end());
    auto clash = [&](const Rect& q) { if (q.t < in.pane.t || q.b > in.pane.b || q.r > in.pane.r) return true; for (const Rect& b : busy) if (hit(q, b)) return true; return false; };
    auto box = [&](int x, int y, int w) { return Rect{ x - 1, y + 2, x + w + 1, y + h - 2 }; };   // the letters themselves, not the empty rows over and under them
    auto put = [&](const std::string& s, int x, int y, unsigned col) { const Rect q = box(x, y, in.W(s)); busy.push_back(q); Prim g; g.k = 0; g.x0 = q.l; g.y0 = q.t; g.x1 = q.r - 1; g.y1 = q.b - 1; g.col = C_BACK; o.push_back(g);
        Prim a; a.k = 1; a.x0 = x; a.y0 = y; a.x1 = x + in.W(s); a.y1 = y + h; a.col = col; a.s = s; o.push_back(a); };
    std::vector<std::string> pre(P.rows.size());
    for (size_t i = 0; i < P.rows.size(); ++i) { const Row& r = P.rows[i]; const int w = in.W(r.q.nm), x = r.xa - GAP - w, s = r.q.bid ? 1 : -1, y0 = r.y - h / 2; int y = y0; bool ok = false;
        for (int d : { 0, 3 * s, 6 * s, 9 * s, -3 * s, -6 * s, 12 * s }) { Rect q = box(x, y0 + d, w); q.r = x + w; if (!clash(q)) { y = y0 + d; ok = true; break; } }
        if (!ok && !r.out) { pre[i] = r.q.nm; continue; }
        put(r.q.nm, x, y, colorOf(r.q)); }
    for (size_t i = 0; i < P.rows.size(); ++i) { const Row& r = P.rows[i]; const std::string s = r.q.role == 'V' ? pre[i] : pre[i].empty() ? std::to_string(r.q.lots) : pre[i] + " " + std::to_string(r.q.lots); if (s.empty()) continue;
        const int w = in.W(s), up = r.y - 3 - h, dn = r.y + 3; int bx = r.xa + 3, by = up; bool ok = false;
        auto take = [&](int x, int y) { if (!ok && !clash(box(x, y, w))) { bx = x; by = y; ok = true; } };
        for (int step = 0; step < 6; ++step) { const int x = r.xa + 3 + step * (std::min(w, 24) + 6); if (step && x + w > r.xb - DOT_R) break; take(x, up); }   // on top, at the start or a little along
        take(r.xa + 3, dn); take(r.xb + DOT_R + 4, r.y - h / 2);                                                                        // the next line is too close: under it, else behind its end
        put(s, bx, by, colorOf(r.q)); }
    return o; }
inline std::string statusText(const Reader& R, const std::string& why, const Plan& P) {
    std::string o = std::string("LIQ_LINES,LiqLines ") + VERSION + "," + (why.empty() ? std::string("shown ") + std::to_string(P.rows.size()) + " of " + std::to_string(R.f.L.size()) : "none (" + why + ")") + ",file " + R.f.state + "," + R.f.sym;
    for (const Line& q : R.f.L) { char b[96]; std::snprintf(b, sizeof b, ",%s %s %.10g %lld %s", q.nm.c_str(), q.bid ? "buy" : "sell", q.px, q.lots, q.end == 1 ? "swept" : q.end == 2 ? "pulled" : "rest"); o += b; }
    return o + "\n"; }
}   // namespace lln
