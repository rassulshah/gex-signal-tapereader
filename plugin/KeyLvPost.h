// KeyLvPost.h 1.0.0 - the 3-minute chart's session levels handed to the higher time frame charts of the same contract.
// (Rassul 2026-12-24 20:16 CT "yes" to: fix the 4-hour key levels) lsPriceWaveHTF built ONH / ONL, LonHI / LonLO, AsiaHI / AsiaLO and PDH / PDL from its own
// candles, so a level that starts or ends inside a candle was off (PDH right on 57 of 239 sessions on 4 hours). lsSweepCobZig on a 3-minute chart posts the
// levels it works out (Engine::L, at the first closed candle of the day session): LRA_KLV_<SYMBOL>, and keeps them in lsFlexLevels\SweepCob\keylv-<SYMBOL>.txt
// (a 3-minute chart holds about 11 sessions, a 4-hour chart shows more). PFH / PFL / PWH / PWL come out right on any chart and are not posted.
// No clock in the post: a finished session's levels never change.
#ifndef KEY_LV_POST_H
#define KEY_LV_POST_H
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
namespace klp {
typedef std::map<std::string, double> Lv; typedef std::map<long, Lv> Map;   // session (civil day it ends on) -> code -> price
static const char* const CODES[8] = { "ONH", "ONL", "LonHI", "LonLO", "AsiaHI", "AsiaLO", "PDH", "PDL" };
static const size_t KEEP = 160, MAX_TXT = 30000;
inline bool isCode(const std::string& s) { for (const char* c : CODES) if (s == c) return true; return false; }
// the posted codes of the sessions in L (an engine's levels)
inline Map pick(const Map& L) { Map o; for (const auto& s : L) { Lv m; for (const char* c : CODES) { const auto it = s.second.find(c); if (it != s.second.end() && std::isfinite(it->second) && it->second > 0) m[c] = it->second; } if (!m.empty()) o[s.first] = m; } return o; }
// b's levels over a's, level by level (a chart whose history starts inside a session does not know all of its levels: the kept ones stay); true = a changed; the newest KEEP stay
inline bool merge(Map& a, const Map& b) { bool ch = false; for (const auto& s : b) { if (!a.count(s.first) && a.size() >= KEEP && s.first < a.begin()->first) continue; Lv& m = a[s.first]; for (const auto& kv : s.second) { const auto it = m.find(kv.first); if (it == m.end() || it->second != kv.second) { m[kv.first] = kv.second; ch = true; } } }
    while (a.size() > KEEP) a.erase(a.begin()); return ch; }
// "KLV1|<session>:ONH=7485,ONL=7440;<session>:..." oldest first; over MAX_TXT characters = the oldest sessions left out
inline std::string encode(const Map& M) {
    std::string o; char b[64];
    for (auto s = M.rbegin(); s != M.rend(); ++s) { std::string e = std::to_string(s->first) + ":"; bool f = true; for (const auto& kv : s->second) { std::snprintf(b, sizeof b, "%s%s=%.10g", f ? "" : ",", kv.first.c_str(), kv.second); e += b; f = false; }
        if (o.size() + e.size() + 6 > MAX_TXT) break; o = o.empty() ? e : e + ";" + o; }
    return "KLV1|" + o; }
inline bool num(const std::string& s, double& v) { if (s.empty() || s.size() > 24) return false; for (char c : s) if (!((c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+' || c == 'e')) return false; char* e = nullptr; v = std::strtod(s.c_str(), &e); return e && *e == 0 && std::isfinite(v); }
// strict: anything garbled = false and nothing
inline bool decode(const std::string& t, Map& M) {
    M.clear(); if (t.size() > 32000 || t.compare(0, 5, "KLV1|") != 0) return false; Map o; size_t p = 5; if (p >= t.size()) return true;
    while (true) { size_t q = t.find(';', p); if (q == std::string::npos) q = t.size(); const std::string s = t.substr(p, q - p); const size_t c = s.find(':'); double d = 0;
        if (c == std::string::npos || !num(s.substr(0, c), d) || d != std::floor(d) || d < 1 || d > 100000 || o.size() >= 400) return false; const long k = (long)d; if (!o.empty() && k <= o.rbegin()->first) return false;
        Lv m; size_t a = c + 1; while (true) { size_t z = s.find(',', a); if (z == std::string::npos) z = s.size(); const std::string f = s.substr(a, z - a); const size_t e = f.find('='); double v = 0; if (e == std::string::npos || !isCode(f.substr(0, e)) || !num(f.substr(e + 1), v) || !(v > 0) || m.count(f.substr(0, e))) return false; m[f.substr(0, e)] = v; if (z == s.size()) break; a = z + 1; }
        o[k] = m; if (q == t.size()) break; p = q + 1; }
    M = o; return true; }
inline std::string clean(const std::string& sym) { std::string o; for (char c : sym) { if (o.size() >= 24) break; if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) o += c; } return o; }
inline std::string fileText(const std::string& sym, const Map& M) { return "KLV1 " + clean(sym) + "\n" + encode(M) + "\n"; }
inline bool fileParse(const std::string& t, const std::string& sym, Map& M) { M.clear(); const std::string h = "KLV1 " + clean(sym); const size_t a = t.find('\n'); if (a == std::string::npos) return false; std::string l = t.substr(0, a); if (!l.empty() && l.back() == '\r') l.pop_back(); if (l != h) return false;
    size_t b = t.find('\n', a + 1); if (b == std::string::npos) b = t.size(); std::string q = t.substr(a + 1, b - a - 1); if (!q.empty() && q.back() == '\r') q.pop_back(); return decode(q, M); }
}
#endif
