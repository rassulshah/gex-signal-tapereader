// ProfileBoard.h 1.0.0 (2026-12-10) -- the ONE shared language of Rassul's three side profiles, so they understand each other.
// Rassul 2026-12-10 06:07 CT: "so now we have the options profile (aka opt vol profile), liquidity profile and levels profile ... the goal is
// to find support and resistance levels, target and entry levels, hod and lod level, levels of major reactions and to help confirm each other",
// 06:10 "ensure that the profiles have understanding of each other and can work together to support combined reads if and when i update this".
// Each profile publishes what it sees on THIS chart in the process board (BannerBoard.h: environment block, no files):
//   LRA_PFL_<sym>_<spb>_<chart>   Levels profile (lsLimitProfile Key Levels column): "<ms>|<name>@<px>@<y>;..."      y = its badge row (-1 none)
//   LRA_PFO_<sym>_<spb>_<chart>   Options profile (lsOptionsProfile):                  "<ms>|<role>@<px>@<ratio>@<state>;..."   role opR / OPoc / opS
//   LRA_PFQ_<sym>_<spb>_<chart>   Liquidity profile (lsLiqProfile level strip):        "<ms>|<side>@<lo>@<hi>@<ratio>@<state>@<level>;..."  side B / A
// <ms> = a steady clock (each plugin's own); a reader treats an entry older than FRESH_MS as gone, and every plugin clears its own entry when it
// is removed. Readers never need the others: a missing entry = that profile is not on the chart. Combined reads (a level + liquidity + options
// together) are built only from these records, so a new read never needs a change in the other plugins. SDK-free; tests_lvq/t_lvq.cpp.
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace pfb {

static const char* const VERSION = "1.1.0";   // 1.1.0 (2026-12-10 08:37 Rassul "the read from the perspective of price targetting the liquidity ... using the multiple profiles ... in the order i mentioned"): Opt.cp (call / put share), every heavy Opt Vol strike (role "S"), the Liquidity Profile's current wave with its pullback and target boxes (LRA_PFP_)
// was static const char* const VERSION = "1.0.0";
static const long long FRESH_MS = 30000;      // a profile that stopped publishing for 30 s is treated as gone
static const size_t MAX_ITEMS = 64;           // records per entry (a board entry stays small)
static const size_t MAX_LEN = 8000;

struct Level { std::string name; double px = 0; int y = -1; };
struct Opt { std::string role; double px = 0; double ratio = 0; std::string state; std::string cp; };   // role opR / OPoc / opS, or "S" = a heavy strike; cp "C93%" / "P64%" (1.1.0)
// (1.1.0) the Liquidity Profile's wave (LRA_PFP_): the pullback boxes (bids for a Rly / offers for a Cob, origin to the 38.2%) and the target boxes (past the extreme, to the 1.68 extension), boxes at 1.5x+ only
struct Box { double lo = 0, hi = 0, ratio = 0, ext = 0; long long filled = 0; bool gold = false; char st = 0; };   // (1.2.0) st = the trace letter A / H / B / P once price has been through the box (0 = live)
struct Wave { int dir = 0; double org = 0, ext = 0, cover = 0; bool frozen = false; std::vector<Box> pb, tg; };
struct Liq { char side = 'B'; double lo = 0, hi = 0, ratio = 0; std::string state, level; long long filled = 0; };   // (1.2.0) filled = lots traded against the node

inline std::string clean(const std::string& s, size_t cap) {
    std::string o; for (char c : s) { if (o.size() >= cap) break; if (c == '|' || c == ';' || c == '@' || c == '\n' || c == '\r') continue; o += c; } return o; }
inline std::string num(double v) { char b[40]; std::snprintf(b, sizeof b, "%.10g", v); return b; }
inline bool toD(const std::string& s, double& v) { if (s.empty() || s.size() > 30) return false; char* e = nullptr; v = std::strtod(s.c_str(), &e); return e && *e == 0 && std::isfinite(v); }
inline bool toI(const std::string& s, long long& v) {
    if (s.empty() || s.size() > 20) return false;
    size_t i = s[0] == '-' ? 1 : 0; if (i == s.size()) return false;
    for (size_t k = i; k < s.size(); ++k) if (s[k] < '0' || s[k] > '9') return false;
    v = std::strtoll(s.c_str(), nullptr, 10); return true; }
inline std::vector<std::string> split(const std::string& s, char d) { std::vector<std::string> f; size_t a = 0; while (true) { const size_t c = s.find(d, a); if (c == std::string::npos) { f.push_back(s.substr(a)); break; } f.push_back(s.substr(a, c - a)); a = c + 1; } return f; }

// (review) decoders accept EXTRA fields after the known ones, so a newer plugin can add fields without the older ones dropping its records
// the header: "<ms>|" + body; false = malformed / stale (nowMs < 0 = any age)
inline bool head(const std::string& s, long long nowMs, std::string& body) {
    if (s.empty() || s.size() > MAX_LEN) return false;
    const size_t b = s.find('|'); long long ms = 0;
    if (b == std::string::npos || !toI(s.substr(0, b), ms) || ms < 0) return false;
    if (nowMs >= 0 && (nowMs < ms || nowMs - ms > FRESH_MS)) return false;
    body = s.substr(b + 1); return true;
}

inline std::string encLevels(long long ms, const std::vector<Level>& v) {
    std::string o = std::to_string(ms) + "|"; size_t n = 0;
    for (const Level& x : v) { if (n >= MAX_ITEMS || !std::isfinite(x.px)) continue; if (n++ > 0) o += ';'; o += clean(x.name, 24) + "@" + num(x.px) + "@" + std::to_string(x.y); }
    return o;
}
inline bool decLevels(const std::string& s, long long nowMs, std::vector<Level>& out) {
    out.clear(); std::string body; if (!head(s, nowMs, body)) return false; if (body.empty()) return true;
    for (const std::string& it : split(body, ';')) { if (out.size() >= MAX_ITEMS) break;
        const std::vector<std::string> f = split(it, '@'); Level x; long long y = 0;
        if (f.size() < 3 || f[0].empty() || !toD(f[1], x.px) || !toI(f[2], y) || y < -1 || y > 100000) continue;
        x.name = f[0]; x.y = (int)y; out.push_back(x); }
    return true;
}
inline std::string encOpts(long long ms, const std::vector<Opt>& v) {
    std::string o = std::to_string(ms) + "|"; size_t n = 0;
    for (const Opt& x : v) { if (n >= MAX_ITEMS || !std::isfinite(x.px)) continue; if (n++ > 0) o += ';'; o += clean(x.role, 12) + "@" + num(x.px) + "@" + num(std::isfinite(x.ratio) ? x.ratio : 0) + "@" + clean(x.state, 16) + "@" + clean(x.cp, 8); }
    return o;
}
inline bool decOpts(const std::string& s, long long nowMs, std::vector<Opt>& out) {
    out.clear(); std::string body; if (!head(s, nowMs, body)) return false; if (body.empty()) return true;
    for (const std::string& it : split(body, ';')) { if (out.size() >= MAX_ITEMS) break;
        const std::vector<std::string> f = split(it, '@'); Opt x;
        if (f.size() < 4 || f[0].empty() || !toD(f[1], x.px) || !toD(f[2], x.ratio)) continue;
        x.role = f[0]; x.state = f[3]; if (f.size() > 4) x.cp = f[4]; out.push_back(x); }
    return true;
}
inline std::string encLiq(long long ms, const std::vector<Liq>& v) {
    std::string o = std::to_string(ms) + "|"; size_t n = 0;
    for (const Liq& x : v) { if (n >= MAX_ITEMS || !std::isfinite(x.lo) || !std::isfinite(x.hi)) continue; if (n++ > 0) o += ';';
        o += std::string(1, x.side == 'A' ? 'A' : 'B') + "@" + num(x.lo) + "@" + num(x.hi) + "@" + num(std::isfinite(x.ratio) ? x.ratio : 0) + "@" + clean(x.state, 12) + "@" + clean(x.level, 24) + "@" + std::to_string(x.filled < 0 ? 0 : x.filled); }
    return o;
}
inline bool decLiq(const std::string& s, long long nowMs, std::vector<Liq>& out) {
    out.clear(); std::string body; if (!head(s, nowMs, body)) return false; if (body.empty()) return true;
    for (const std::string& it : split(body, ';')) { if (out.size() >= MAX_ITEMS) break;
        const std::vector<std::string> f = split(it, '@'); Liq x;
        if (f.size() < 6 || (f[0] != "A" && f[0] != "B") || !toD(f[1], x.lo) || !toD(f[2], x.hi) || !toD(f[3], x.ratio) || x.hi < x.lo) continue;
        x.side = f[0][0]; x.state = f[4]; x.level = f[5]; long long fl = 0; if (f.size() > 6 && toI(f[6], fl) && fl >= 0) x.filled = fl; out.push_back(x); }
    return true;
}

inline std::string encWave(long long ms, const Wave& w) {
    std::string o = std::to_string(ms) + "|";
    if (w.dir != 1 && w.dir != -1) return o;
    o += std::to_string(w.dir) + "@" + num(w.org) + "@" + num(w.ext) + "@" + (w.frozen ? "1" : "0") + "@" + num(w.cover);
    size_t n = 0;
    for (int k = 0; k < 2; ++k) for (const Box& b : k == 0 ? w.pb : w.tg) { if (n++ >= MAX_ITEMS || !std::isfinite(b.lo) || !std::isfinite(b.hi)) continue;
        o += std::string(";") + (k == 0 ? "P" : "T") + "@" + num(b.lo) + "@" + num(b.hi) + "@" + num(std::isfinite(b.ratio) ? b.ratio : 0) + "@" + std::to_string(b.filled) + "@" + (b.gold ? "1" : "0") + "@" + num(std::isfinite(b.ext) ? b.ext : 0) + "@" + ((b.st == 'A' || b.st == 'H' || b.st == 'B' || b.st == 'P') ? std::string(1, b.st) : std::string("-")); }
    return o;
}
inline bool decWave(const std::string& s, long long nowMs, Wave& w) {
    w = Wave(); std::string body; if (!head(s, nowMs, body)) return false; if (body.empty()) return true;
    const std::vector<std::string> it = split(body, ';'); if (it.empty()) return false;
    const std::vector<std::string> h = split(it[0], '@'); long long d = 0;
    if (h.size() < 5 || !toI(h[0], d) || (d != 1 && d != -1) || !toD(h[1], w.org) || !toD(h[2], w.ext) || !toD(h[4], w.cover)) { w = Wave(); return false; }
    w.dir = (int)d; w.frozen = h[3] == "1";
    for (size_t i = 1; i < it.size() && w.pb.size() + w.tg.size() < MAX_ITEMS; ++i) {
        const std::vector<std::string> f = split(it[i], '@'); Box b; long long fl = 0;
        if (f.size() < 7 || (f[0] != "P" && f[0] != "T") || !toD(f[1], b.lo) || !toD(f[2], b.hi) || !toD(f[3], b.ratio) || !toI(f[4], fl) || !toD(f[6], b.ext) || b.hi < b.lo) continue;
        b.filled = fl; b.gold = f[5] == "1"; if (f.size() > 7 && f[7].size() == 1 && std::string("AHBP").find(f[7][0]) != std::string::npos) b.st = f[7][0]; (f[0] == "P" ? w.pb : w.tg).push_back(b); }
    return true;
}

}  // namespace pfb
