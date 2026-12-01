// SeqAe.h 1.0.0 (2026-12-01 11:29 CT, Rassul 10:53 CT "i want the signal like E or A also on top of the green reclaim candle", 11:29 "go"; mockup
// reclaim-marks.html) - SDK-free reader of the A / E letters lsRevRead's stop-run sequence records (SeqMarks.h 1.7.0) for lsRevReadMarks 0.62.0,
// which draws them on the price candle: over the green reclaim candle of a bullish sweep, under the red one of a bearish sweep.
// File: lsFlexLevels\RevRead\sqm-<MKT>-<spb>.txt   "SQM|1" / "W|<key>" / "<key>|<code>|<dir>[|<v>]"   (key = the candle's IRT time stamp)
// Only "A" / "E" lines are read; a candle holding both keeps the A. A file without the "SQM|1" head = not a record (keep the last good set).
#pragma once
#include <cstdlib>
#include <map>
#include <string>
namespace sqa {
static const char* const VERSION = "1.0.0";
static const size_t MAX_BYTES = 2 * 1024 * 1024;
struct AE { char code = 0; int dir = 0; };
inline bool fullNum(const std::string& t, long long& v) { if (t.empty() || t.size() > 18) return false; char* e = nullptr; const long long x = std::strtoll(t.c_str(), &e, 10); if (!e || *e) return false; v = x; return true; }
// -> false = not a sequence record (nothing changed in out)
inline bool parse(const std::string& txt, std::map<long long, AE>& out) {
    std::map<long long, AE> m; size_t a = 0; bool head = false;
    while (a < txt.size()) {
        size_t e = txt.find('\n', a); if (e == std::string::npos) e = txt.size();
        std::string l = txt.substr(a, e - a); a = e + 1;
        if (!l.empty() && l[l.size() - 1] == '\r') l.erase(l.size() - 1);
        if (l.empty()) continue;
        if (!head) { if (l != "SQM|1") return false; head = true; continue; }
        const size_t p1 = l.find('|'); if (p1 == std::string::npos) continue;
        const size_t p2 = l.find('|', p1 + 1); if (p2 == std::string::npos) continue;
        const std::string code = l.substr(p1 + 1, p2 - p1 - 1); if (code != "A" && code != "E") continue;
        const size_t p3 = l.find('|', p2 + 1); const std::string ds = l.substr(p2 + 1, p3 == std::string::npos ? std::string::npos : p3 - p2 - 1);
        long long k = 0, d = 0; if (!fullNum(l.substr(0, p1), k) || k <= 0 || !fullNum(ds, d) || (d != 1 && d != -1)) continue;
        AE& x = m[k]; if (x.code == 'A' && code == "E") continue; x.code = code[0]; x.dir = (int)d;
    }
    if (!head) return false;
    out.swap(m); return true;
}
}  // namespace sqa
