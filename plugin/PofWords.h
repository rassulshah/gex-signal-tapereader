// PofWords.h 1.1.0 (2026-12-11: Price Wave's Tpoc / TLpoc badges are pullbacks too, and an unknown badge type is skipped - a Tpoc used to void the whole banner) 1.0.0 (2026-12-05) - lsRevRead's words for Price Wave's badge letters (lsSweepCobZig 1.48.0 banner LRA_POF_). SDK-free.
// Rassul 2026-12-05 11:02 CT: "update the read info box of the stop run indicator to describe the tags on the pullbacks with their detail".
// Banner: "<ms>|<type>:<chart time>:<turn side>:<bar before letters>:<turn / origin letters>;..." newest first, at most 4.
#pragma once
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace pfw {

static const char* const VERSION = "1.1.0";
static const long long FRESH_MS = 60000;

struct Item { std::string type; long long t = 0; int side = 0; std::string before, turn; bool pull() const { return type == "Pb" || type == "Tst" || type == "Tbo" || type == "Toi" || type == "Tpoc" || type == "TLpoc"; } };

inline const char* word(char c, bool bull) {
    switch (c) {
    case 'A': return bull ? "sellers absorbed" : "buyers absorbed";
    case 'E': return bull ? "sellers exhausted" : "buyers exhausted";
    case 'T': return bull ? "sellers trapped" : "buyers trapped";
    case 'S': return bull ? "stop run under the low" : "stop run over the high";
    case 'K': return bull ? "bids stacking" : "offers stacking";
    case 'P': return bull ? "offers pulled" : "bids pulled";
    case 'I': return bull ? "iceberg bid" : "iceberg offer";
    case 'H': return bull ? "big bid held" : "big offer held";
    case 'B': return bull ? "big buyer" : "big seller";
    case 'D': return bull ? "delta flipped to buyers" : "delta flipped to sellers";
    default: return nullptr;
    }
}
inline std::string words(const std::string& letters, bool bull) {
    std::string s; for (char c : letters) { const char* w = word(c, bull); if (!w) continue; if (!s.empty()) s += ", "; s += w; } return s;
}
inline bool okLetters(const std::string& s) { if (s.size() > 10) return false; for (char c : s) if (!word(c, true)) return false; return true; }

// strict: a stale (over 60 s), garbled or oversized banner = nothing
inline bool parse(const std::string& v, long long nowMs, std::vector<Item>& out) {
    out.clear(); if (v.empty() || v.size() > 2000) return false;
    const size_t bar = v.find('|'); if (bar == std::string::npos) return false;
    const std::string head = v.substr(0, bar); char* e = nullptr; const long long ms = std::strtoll(head.c_str(), &e, 10);   // a named string: e points into it
    if (head.empty() || !e || *e != 0 || ms <= 0 || nowMs - ms > FRESH_MS || ms - nowMs > FRESH_MS) return false;
    size_t a = bar + 1;
    while (a < v.size() && out.size() < 4) {
        size_t z = v.find(';', a); if (z == std::string::npos) z = v.size();
        const std::string it = v.substr(a, z - a); a = z + 1; if (it.empty()) continue;
        std::vector<std::string> f; size_t p = 0; while (true) { const size_t c = it.find(':', p); f.push_back(it.substr(p, c == std::string::npos ? std::string::npos : c - p)); if (c == std::string::npos) break; p = c + 1; }
        if (f.size() != 5) return false;
        Item x; x.type = f[0];
        if (!(x.type == "Pb" || x.type == "Tst" || x.type == "Tbo" || x.type == "Toi" || x.type == "Tpoc" || x.type == "TLpoc" || x.type == "Rly" || x.type == "Cob")) continue;   // (1.1.0) a type this reader does not know is skipped, not the banner
        char* e2 = nullptr; x.t = std::strtoll(f[1].c_str(), &e2, 10); if (!e2 || *e2 != 0 || x.t <= 0) return false;
        if (f[2] == "1") x.side = 1; else if (f[2] == "-1") x.side = -1; else return false;
        if (!okLetters(f[3]) || !okLetters(f[4])) return false;
        x.before = f[3]; x.turn = f[4]; out.push_back(x);
    }
    return true;
}

// the box lines: the newest pullback and the newest Rly / Cob - "<type> <time>" / the words ("before: ... | turn: ..." on a pullback)
struct Line { std::string lab, text; int col = 0; };
inline std::vector<Line> lines(const std::vector<Item>& items, const std::function<std::string(long long)>& clock) {
    std::vector<Line> L; bool havePull = false, haveWave = false;
    for (const Item& x : items) {
        if (x.pull() ? havePull : haveWave) continue;
        const bool bull = x.side > 0; const std::string tm = clock ? clock(x.t) : std::string();
        std::string text;
        if (x.pull()) { const std::string a = words(x.before, bull), b = words(x.turn, bull);
            if (!a.empty()) text += "before: " + a;
            if (!b.empty()) text += (text.empty() ? "" : " | ") + std::string("turn: ") + b; }
        else text = words(x.turn, bull);
        if (text.empty()) text = "no order-flow letters";
        Line l; l.lab = x.type + (tm.empty() ? "" : " " + tm); l.text = text; l.col = bull ? 1 : -1; L.push_back(l);
        if (x.pull()) havePull = true; else haveWave = true;
        if (havePull && haveWave) break;
    }
    return L;
}

} // namespace pfw
