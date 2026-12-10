// SpikeMarks.h 1.0.0 (2026-12-07) - the Stop Spike SR / SRc / c badges for Price Wave (lsSweepCobZig 1.60.0). SDK-free.
// Rassul 2026-12-07 08:09 CT "its missing the badge , but the indicator is there", 08:12 "lets add it to price wave": Price Wave draws the
// badges of the stop runs lsStopSpike CONFIRMED (its journal lsFlexLevels\StopSpike\<MKT>-<spb>-<session>.csv, R lines), so no extra overlay
// is needed on the price chart. SR (SRc when the stop-run candle confirmed itself) with the level on line 2 over the high (buy stops, red) /
// under the low (sell stops, green); a small c on the confirming candle. Same journal, same decisions as the pane and the SR column; never
// repainted (the journal's first decision stands). Tests: tests_sweepcob/t_spm.cpp.
#pragma once
#include "StopSpikeLogic.h"
#include <climits>
#include <cstdio>
#include <fstream>
#include <map>
#include <iterator>
#include <string>
#include <vector>
#include <sys/stat.h>

namespace spm {
static const char* const VERSION = "1.2.0";   // 1.2.0 (2026-12-09, Stop Spike 1.4.0): only the stop runs sspk::shown() keeps - a pivot on the candle or within PIVOT_BARS (2, since 1.6.2) after it, one per pivot
// was VERSION = "1.1.0";   // 1.1.0 (2026-12-08 10:33 CT, Rassul "if we have multiple stop runs in the same wave, just show the latest one"): latestPerWave

// the session date of a local time (seconds): 17:00 starts the next date - "2026-12-07" for 2026-12-06 17:00 .. 2026-12-07 16:59
inline std::string dateOf(long long local) {
    long long z = sspk::floorDiv(local + 7 * 3600, 86400) + 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097; const long long doe = z - era * 146097;
    const long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; long long y = yoe + era * 400;
    const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    const long long d = doy - (153 * mp + 2) / 5 + 1, m = mp < 10 ? mp + 3 : mp - 9; if (m <= 2) ++y;
    char b[80]; std::snprintf(b, sizeof b, "%04lld-%02lld-%02lld", y, m, d); return b;
}
inline std::string pathOf(const std::string& flex, const std::string& mkt, int spb, const std::string& date) {
    return flex.empty() || mkt.empty() || spb <= 0 || date.empty() ? std::string() : flex + "\\StopSpike\\" + mkt + "-" + std::to_string(spb) + "-" + date + ".csv";
}
inline bool stat2(const std::string& p, long long& mt, long long& sz) { struct stat s; if (p.empty() || stat(p.c_str(), &s) != 0) return false; mt = (long long)s.st_mtime; sz = (long long)s.st_size; return true; }

// a journal read incrementally (append-only; a shorter file = rewritten, read again; over 64 MB = garbage, not read)
struct File {
    std::string path; long long off = 0, mt = -1, sz = -1; sspk::Journal J; std::string partial;
    bool poll() {
        long long m = 0, s = 0; if (path.empty() || !stat2(path, m, s)) return false;
        if (s < off) { off = 0; J = sspk::Journal(); partial.clear(); }
        if (s == sz && m == mt) return false;
        if (s - off > 64LL * 1024 * 1024) { off = s; mt = m; sz = s; return false; }
        std::ifstream in(path.c_str(), std::ios::binary); if (!in.is_open()) return false;
        in.seekg(off); std::string chunk((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        off += (long long)chunk.size(); mt = m; sz = s;
        std::string all = partial + chunk; size_t a = 0, nl;
        while ((nl = all.find('\n', a)) != std::string::npos) { J.add(all.substr(a, nl - a)); a = nl + 1; }
        partial = all.substr(a); if (partial.size() > 4096) partial.clear();
        return true;
    }
};

// one badge: t = the candle end (local seconds, = the bar time Price Wave uses); side +1 = buy stops at a high (red, over the high),
// -1 = sell stops at a low (green, under the low); c = the confirming candle's small "c"
struct Mark { long long t = 0; int side = 0; bool c = false; bool self = false; std::string lvl; long long sr = 0; };   // (1.1.0) sr = the stop run's candle (its c too)

// every confirmed stop run of the journals: SR / SRc (+ level) on its candle, c on the confirming candle (none when it confirmed itself)
inline std::vector<Mark> marks(const std::vector<File>& fs) {
    std::vector<Mark> o;
    for (size_t i = 0; i < fs.size(); ++i)
        for (std::map<std::pair<int, long long>, sspk::Call>::const_iterator it = fs[i].J.calls.begin(); it != fs[i].J.calls.end(); ++it) {
            const sspk::Call& k = it->second; if (!sspk::shown(fs[i].J, k) || (k.side != 1 && k.side != -1)) continue;
            int n = 0; Mark m; m.t = k.srEnd; m.side = k.side; m.self = k.tb == 0; m.lvl = sspk::boardName(k.lvl, n); m.sr = k.srEnd; o.push_back(m);
            if (k.tb > 0 && k.confEnd > k.srEnd) { Mark c; c.t = k.confEnd; c.side = k.side; c.c = true; c.sr = k.srEnd; o.push_back(c); }
        }
    return o;
}

// (1.1.0, Rassul 2026-12-08 10:33 "if we have multiple stop runs in the same wave, just show the latest one") waveOf(t, side) = the id of the
// Price Wave wave holding the stop-run candle (an up wave for buy stops at a high, side +1), -1 = none. Per wave and side only the LATEST stop
// run stays, with its c; a run in no wave stays.
template <class F> inline std::vector<Mark> latestPerWave(const std::vector<Mark>& M, F waveOf) {
    std::map<std::pair<long long, int>, long long> last;   // (wave, side) -> the latest stop run's candle
    std::map<long long, long long> waveAt;                  // stop run candle -> its wave (-1 none)
    for (const Mark& m : M) { if (m.c) continue; const long long w = waveOf(m.t, m.side); waveAt[m.t * 4 + (m.side > 0 ? 1 : 0)] = w;
        if (w < 0) continue; long long& l = last[std::make_pair(w, m.side)]; if (m.sr > l) l = m.sr; }
    std::vector<Mark> o;
    for (const Mark& m : M) { const auto it = waveAt.find(m.sr * 4 + (m.side > 0 ? 1 : 0)); const long long w = it == waveAt.end() ? -1 : it->second;
        if (w >= 0) { const auto l = last.find(std::make_pair(w, m.side)); if (l != last.end() && l->second != m.sr) continue; }
        o.push_back(m); }
    return o;
}

// the journals of this chart: the session of the newest bar and the latest earlier one that exists (5 days back), looked at every 2 s
struct Reader {
    std::string mkt; int spb = 0; long long checkMs = LLONG_MIN; std::vector<File> files;
    void reset() { mkt.clear(); spb = 0; checkMs = LLONG_MIN; files.clear(); }
    // returns true when a journal changed (new badges)
    bool refresh(const std::string& flex, const std::string& m, int s, long long lastLocal, long long nowMs) {
        bool ch = false; if (m != mkt || s != spb) { ch = !files.empty(); reset(); mkt = m; spb = s; }
        if (checkMs != LLONG_MIN && nowMs >= checkMs && nowMs - checkMs < 2000) return ch;
        checkMs = nowMs;
        std::vector<std::string> want; long long mt = 0, sz = 0;
        const std::string p0 = pathOf(flex, m, s, dateOf(lastLocal)); if (stat2(p0, mt, sz)) want.push_back(p0);
        for (int d = 1; d <= 5; ++d) { const std::string p = pathOf(flex, m, s, dateOf(lastLocal - (long long)d * 86400));
            if (p != p0 && stat2(p, mt, sz)) { want.push_back(p); break; } }
        for (size_t k = files.size(); k-- > 0;) { bool keep = false; for (size_t i = 0; i < want.size(); ++i) if (want[i] == files[k].path) keep = true;
            if (!keep) { files.erase(files.begin() + (long)k); ch = true; } }
        for (size_t i = 0; i < want.size(); ++i) { bool have = false;
            for (size_t k = 0; k < files.size(); ++k) if (files[k].path == want[i]) { have = true; if (files[k].poll()) ch = true; }
            if (!have) { files.push_back(File()); files.back().path = want[i]; files.back().poll(); ch = true; } }
        return ch;
    }
};
} // namespace spm
