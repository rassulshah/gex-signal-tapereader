// HitBack.h (1.0.0, 2026-11-28) - SDK-free logic of the Reversal Read pane's HIT BACK half (lsRevRead 0.48.0).
// Rassul 2026-11-28 17:59-18:00 CT "it can be consdiered 1 indicator. ok.. lets build it", "go" (the SEHWAT pages' Hit back pane, 17:21-17:56 CT):
//   per closed candle ONE bar = the net of the big aggressor orders (big buys - big sells, lots; big = the SEHWAT size per market, off::hbLotFor)
//   against the mean |net| of the 14 candles before it (floor = the big size itself, so a quiet stretch does not blow a small net up);
//   bars grow up from zero, green = big buyers bigger, red = big sellers bigger; a ratio label at 1.9x+ (as the pressure bars).
// The lots come from the order feed (Rec.hbC, live only - IRT has no order-by-order history) and are kept per candle in
// lsFlexLevels\RevRead\hb-<MKT>-<spb>.txt ("stamp|buy|sell", one line per decided candle) so they come back after a restart.
#pragma once
#include <cmath>
#include <cstdlib>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace hbk {
static const char* const VERSION = "1.0.0";
static const int NORM_N = 14;
static const double LABEL_X = 1.9;
static const size_t KEEP = 6000, TRIM_AT = 8000;   // file lines kept / the size that triggers a rewrite

typedef std::map<long long, std::pair<long long, long long> > Store;   // candle stamp -> (big buy lots, big sell lots)

// one file line "stamp|buy|sell" (strict: digits only, sane sizes); false = not a line
inline bool parse(const std::string& ln, long long& k, long long& b, long long& s) {
    if (ln.empty() || ln.size() > 64) return false;
    const size_t p1 = ln.find('|');
    if (p1 == std::string::npos) return false;
    const size_t p2 = ln.find('|', p1 + 1);
    if (p2 == std::string::npos) return false;
    if (ln.find('|', p2 + 1) != std::string::npos) return false;
    const std::string f[3] = { ln.substr(0, p1), ln.substr(p1 + 1, p2 - p1 - 1), ln.substr(p2 + 1) };
    long long v[3];
    for (int i = 0; i < 3; ++i) { if (f[i].empty() || f[i].size() > 15) return false; for (char c : f[i]) if (c < '0' || c > '9') return false; v[i] = std::strtoll(f[i].c_str(), nullptr, 10); }
    if (v[0] <= 0 || v[1] > 10000000 || v[2] > 10000000) return false;
    k = v[0]; b = v[1]; s = v[2]; return true;
}
inline std::string line(long long k, long long b, long long s) { return std::to_string(k) + "|" + std::to_string(b) + "|" + std::to_string(s) + "\n"; }
// the file's text -> the store (newest KEEP candles); bad lines skipped and counted
inline Store load(const std::string& text, long long* bad = nullptr, size_t* lines = nullptr) {
    Store m; std::istringstream in(text); std::string ln; long long nb = 0; size_t n = 0;
    while (std::getline(in, ln)) { if (!ln.empty() && ln.back() == '\r') ln.pop_back(); if (ln.empty()) continue; ++n; long long k, b, s; if (parse(ln, k, b, s)) m[k] = std::make_pair(b, s); else ++nb; }
    while (m.size() > KEEP) m.erase(m.begin());
    if (bad) *bad = nb;
    if (lines) *lines = n;
    return m;
}
inline std::string dump(const Store& m) { std::string o; for (const auto& kv : m) o += line(kv.first, kv.second.first, kv.second.second); return o; }

struct Bar { bool ok = false; long long net = 0; double x = 0; };   // ok = the candle has big-order lots counted
// nets[i] = big buys - big sells of candle i, have[i] = counted; ratio of candle i vs the mean |net| of the 14 counted candles before it
inline Bar bar(const std::vector<long long>& nets, const std::vector<char>& have, int i, long long floorLots) {
    Bar b; if (i < 0 || i >= (int)nets.size() || !have[(size_t)i]) return b;
    b.ok = true; b.net = nets[(size_t)i];
    double sum = 0; int n = 0;
    for (int j = i - 1; j >= 0 && n < NORM_N; --j) if (have[(size_t)j]) { sum += (double)std::llabs(nets[(size_t)j]); ++n; }
    double nrm = n > 0 ? sum / n : 0.0; if (nrm < (double)floorLots) nrm = (double)floorLots;
    b.x = nrm > 0 ? (double)std::llabs(b.net) / nrm : 0.0;
    return b;
}
} // namespace hbk
