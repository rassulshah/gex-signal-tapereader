// SrBoard.h - the stop-run (SR) badge rectangles Price Wave (lsSweepCobZig) draws, shared on the banner board (the IRT process
// environment, as BannerBoard.h) so lsHodLod's HOD / LOD pills and Stops / Swept chips keep off them.
// 1.0.0 (Rassul 2026-12-17 15:13 CT, 6E screenshot: lsHodLod's LOD pill sat on the SR PHL badge, "make sure it is visible because other
// badges are being displayed on it").
// Value: "<steady ms>|l,t,r,b|l,t,r,b|..." (at most MAX_RECTS); an entry older than FRESH_MS is ignored; empty / unset = none.
// SDK-free (tests_sweepcob/t_srb.cpp).
#pragma once
#include <cerrno>
#include <cstdlib>
#include <string>
#include <vector>

namespace srb {
static const char* const VERSION = "1.1.0";   // 1.1.0 64 rectangles (Price Wave 2.6.1 shows every session's SR badges); was "1.0.0" (16)
static const char* const PREFIX = "LRA_SRX_";
static const int MAX_RECTS = 64;
static const long long FRESH_MS = 60000;
struct Rect { int l = 0, t = 0, r = 0, b = 0; };

inline bool num(const std::string& s, long long& v) {
    if (s.empty() || s.size() > 18) return false;
    errno = 0; char* e = nullptr; const long long x = std::strtoll(s.c_str(), &e, 10);
    if (errno != 0 || !e || *e != '\0') return false;
    v = x; return true;
}
inline bool ok(const Rect& r) { return r.r > r.l && r.b > r.t && r.r - r.l <= 2000 && r.b - r.t <= 400; }
inline std::string enc(long long ms, const std::vector<Rect>& R) {
    std::string s = std::to_string(ms); int n = 0;
    for (const Rect& r : R) { if (n >= MAX_RECTS) break; if (!ok(r)) continue;
        s += "|" + std::to_string(r.l) + "," + std::to_string(r.t) + "," + std::to_string(r.r) + "," + std::to_string(r.b); ++n; }
    return s;
}
// nowMs < 0 = any age
inline std::vector<Rect> dec(const std::string& s, long long nowMs) {
    std::vector<Rect> out;
    if (s.empty() || s.size() > 8192) return out;
    std::vector<std::string> f; size_t a = 0;
    while (true) { const size_t c = s.find('|', a); f.push_back(s.substr(a, c == std::string::npos ? std::string::npos : c - a)); if (c == std::string::npos) break; a = c + 1; if (f.size() > (size_t)MAX_RECTS + 1) break; }
    long long ms = 0; if (f.empty() || !num(f[0], ms) || ms < 0) return out;
    if (nowMs >= 0 && (nowMs < ms || nowMs - ms > FRESH_MS)) return out;
    for (size_t k = 1; k < f.size() && (int)out.size() < MAX_RECTS; ++k) {
        long long v[4]; size_t p = 0; int m = 0; bool good = true;
        while (good) { const size_t c = f[k].find(',', p); const std::string t = f[k].substr(p, c == std::string::npos ? std::string::npos : c - p);
            if (m >= 4 || !num(t, v[m])) { good = false; break; } ++m; if (c == std::string::npos) break; p = c + 1; }
        if (!good || m != 4) continue;
        Rect r; r.l = (int)v[0]; r.t = (int)v[1]; r.r = (int)v[2]; r.b = (int)v[3]; if (ok(r)) out.push_back(r);
    }
    return out;
}
} // namespace srb
