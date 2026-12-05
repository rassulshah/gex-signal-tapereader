// PullOfLogic.h 1.0.0 (2026-12-05) - the order-flow letters on Price Wave's Pb / Tst / Tbo / Rly / Cob badges. SDK-free.
// Rassul 2026-12-05 10:11-11:09 CT: "for each type of pullback, add a second line that describes the order flow that helped create the turn",
// "use 1 letter for each", "in some cases you may have to describe the order flow of the bar and the bar before", "for stop run use S",
// "use a comma between different order flow events like I,D", "for the cobs, if they are coming from an orderflow situation like a stop
// run add that on the second line", "the final badge would be rly, having a second line to indicate the orderflow situation it is coming
// from", "you can also get the databento data to fill up the badges".
// Letters (bullish turn; bearish = mirror). Footprint (IRT volume at price, computed live here): A absorbed, E exhausted, T trapped,
// D delta flip. Bars (computed here): S stop run. Order book (the nightly file LRA-PullOf-<MKT>.csv from his recording / Databento):
// K stacking, P pulling, I iceberg, H held big order, B big print. Fixed order A E T S K P I H B D; S first on a Rly / Cob.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace pof {

static const char* const VERSION = "1.0.0";
static const char* const ORDER = "AETSKPIHBD";

struct Row { double px = 0; long long buy = 0, sell = 0; };
struct FpBar { bool ok = false; double o = 0, h = 0, l = 0, c = 0; long long buy = 0, sell = 0; std::vector<Row> rows; };

// the footprint letters of one bar for a turn in direction bull (true = buyers take over at a low)
inline std::string fpLetters(const FpBar& b, const FpBar* prev, bool bull, double tick)
{
    std::string out;
    if (!b.ok || b.rows.empty() || !(tick > 0) || !(b.h >= b.l)) return out;
    const long long tot = b.buy + b.sell; if (tot <= 0) return out;
    const double rng = std::max(b.h - b.l, tick), mid = (b.h + b.l) / 2.0, mean = (double)tot / (double)b.rows.size(), eps = tick * 0.25;
    // A: a row in the turn-side third holds 2x+ the bar's average row volume of the attacking side, and the close is back on the turn side of mid
    { long long mx = 0; for (const Row& r : b.rows) { if (bull ? r.px <= b.l + rng / 3.0 + eps : r.px >= b.h - rng / 3.0 - eps) mx = std::max(mx, bull ? r.sell : r.buy); }
      if ((double)mx >= 2.0 * mean && (bull ? b.c >= mid : b.c <= mid)) out += 'A'; }
    // E: the 2 extreme ticks hold 15% or less of the bar, and the attacking side is under 0.7x the bar before
    if (prev && prev->ok) { long long e2 = 0; for (const Row& r : b.rows) { if (bull ? r.px <= b.l + tick + eps : r.px >= b.h - tick - eps) e2 += r.buy + r.sell; }
      const long long atk = bull ? b.sell : b.buy, atk0 = bull ? prev->sell : prev->buy;
      if ((double)e2 <= 0.15 * (double)tot && atk0 > 0 && (double)atk < 0.7 * (double)atk0) out += 'E'; }
    // T: 55%+ of the volume on the attacking half, close in the turn-side third
    { long long side = 0; for (const Row& r : b.rows) { if (bull ? r.px < mid - eps : r.px > mid + eps) side += r.buy + r.sell; }
      if ((double)side >= 0.55 * (double)tot && (bull ? b.c >= b.l + 2.0 * rng / 3.0 : b.c <= b.h - 2.0 * rng / 3.0)) out += 'T'; }
    // D: delta to the turn side after a bar against it
    if (prev && prev->ok) { const long long d0 = b.buy - b.sell, d1 = prev->buy - prev->sell; if (bull ? (d0 > 0 && d1 < 0) : (d0 < 0 && d1 > 0)) out += 'D'; }
    return out;
}

// the nightly file: VERSION,1 / MARKET,<MKT> / B,<bar end local secs>,<bull letters>,<bear letters> (letters from KPIHB only; '-' = none)
struct Book { std::map<long long, std::pair<std::string, std::string> > at; std::string why; };
inline bool okLetters(const std::string& s) { if (s.size() > 5) return false; for (char ch : s) if (std::string("KPIHB").find(ch) == std::string::npos) return false; return true; }
inline bool parse(const std::vector<std::string>& L, const std::string& market, Book& out)
{
    Book b; size_t n = 0; bool hm = false;
    for (std::string ln : L) {
        while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back();
        if (ln.empty() || ln[0] == '#') continue;
        std::vector<std::string> f; size_t a = 0; while (true) { const size_t k = ln.find(',', a); f.push_back(ln.substr(a, k == std::string::npos ? std::string::npos : k - a)); if (k == std::string::npos) break; a = k + 1; }
        if (n++ == 0) { if (f.size() != 2 || f[0] != "VERSION" || f[1] != "1") { out.why = "VERSION,1 must be first"; return false; } continue; }
        if (f[0] == "MARKET") { if (f.size() != 2 || f[1] != market) { out.why = "another market"; return false; } hm = true; continue; }
        if (f[0] == "ASOF") continue;
        if (f[0] != "B" || f.size() != 4) { out.why = "bad line"; return false; }
        char* e = nullptr; const long long t = std::strtoll(f[1].c_str(), &e, 10);
        if (!e || *e != 0 || f[1].empty() || t <= 0) { out.why = "bad time"; return false; }
        const std::string u = f[2] == "-" ? std::string() : f[2], d = f[3] == "-" ? std::string() : f[3];
        if (!okLetters(u) || !okLetters(d)) { out.why = "bad letters"; return false; }
        b.at[t] = std::make_pair(u, d);
        if (b.at.size() > 20000) { out.why = "too many bars"; return false; }
    }
    if (!hm) { out.why = "MARKET missing"; return false; }
    b.why = "nightly file"; out = b; return true;
}

// letters in the fixed order, each once, comma separated, at most cap
inline std::string join(const std::string& set, size_t cap, bool sFirst = false)
{
    std::string ord; if (sFirst && set.find('S') != std::string::npos) ord += 'S';
    for (const char* p = ORDER; *p; ++p) { if (*p == 'S' && sFirst) continue; if (set.find(*p) != std::string::npos && ord.find(*p) == std::string::npos) ord += *p; }
    if (ord.size() > cap) ord.resize(cap);
    std::string s; for (size_t i = 0; i < ord.size(); ++i) { if (i) s += ','; s += ord[i]; }
    return s;
}
inline std::string uniq(const std::string& a) { std::string s; for (char ch : a) if (s.find(ch) == std::string::npos) s += ch; return s; }

// a pullback: "<bar before>\xB7<turn bar>" (either side may be empty; nothing at all = "")
inline std::string pullLine(const std::string& before, const std::string& turn)
{
    const std::string a = join(uniq(before), 3), b = join(uniq(turn), 4);
    if (a.empty() && b.empty()) return std::string();
    return a + "\xB7" + b;
}
// a Rly / Cob origin: everything from the bar before to the bar after, S first
inline std::string originLine(const std::string& all) { return join(uniq(all), 4, true); }

} // namespace pof
