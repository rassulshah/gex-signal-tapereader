// SessTimes.h 1.0.0 (2026-12-27) - the Asia and London high / low by the session chart's times, for what the Limit Profile SHOWS (3.2.0).
// Rassul 2026-12-27 15:16 CT "fix and look online for confirmaing session times": the options levels profile named an Asia high / low from 6:00 PM and a London one up to
// 7:30 AM, his session chart Asia from 5:00 PM and London up to the day session's open. London's open (2:00 AM CT) is common ground; its end and Asia's start are not
// standard, so the session chart's times are used on both. The shared LRA-KeyLevels files, the nightly and the CBO / CBD signals keep the old times (KeyLevelsLogic.h).
//   Asia    17:00 (the session's open) to 2:00, shown from 2:00 on       London  2:00 to the day session's open, shown from the open on
// SDK-free; tests_lqz/t_sesstimes.cpp.
#pragma once
#include "KeyLevelsLogic.h"

namespace stm {

inline bool isSess(const std::string& c) { return c == "AsiaHI" || c == "AsiaLO" || c == "LonHI" || c == "LonLO"; }
inline std::vector<klv::Merged> apply(const std::vector<klv::Merged>& K, const std::vector<klv::Bar>& B, int perSec, int openMin, int closeMin, double tick) {
    if (K.empty() || B.empty() || perSec <= 0 || !(tick > 0)) return K;
    const int LON = 2 * 60, EVE = 17 * 3600;
    long firstSess = 0; int firstStart = 0; bool have = false; const svl::Cls last = svl::classify(B.back().days, B.back().endSec, perSec, openMin, closeMin);
    if (last.kind == svl::NONE) return K;
    klv::Agg asia, lon;
    for (const klv::Bar& b : B) {
        if (!std::isfinite(b.h) || !std::isfinite(b.l) || b.h < b.l) continue;
        const svl::Cls c = svl::classify(b.days, b.endSec, perSec, openMin, closeMin); if (c.kind == svl::NONE) continue;
        if (!have) { have = true; firstSess = c.sess; firstStart = c.startSec; }
        if (c.sess != last.sess || c.kind != svl::ON) continue;
        if (b.endSec > openMin * 60 && b.endSec < EVE) continue;   // the candle the open falls into (copper, gold and 6E on 3 minutes) is the day's, as on the session chart
        if (b.endSec >= EVE || b.endSec <= LON * 60) asia.add(b.h, b.l); else lon.add(b.h, b.l); }
    if (!have) return K;
    const bool whole = last.sess > firstSess || (firstStart >= EVE && firstStart <= EVE + 15 * 60);   // the session is loaded from its open
    const bool day = last.kind == svl::RTH || last.kind == svl::POST || (B.back().endSec > openMin * 60 && B.back().endSec < EVE), asiaOver = day || (B.back().endSec < EVE && B.back().endSec > LON * 60);
    std::vector<klv::Level> L;
    for (const klv::Merged& m : K) { size_t a = 0; while (a <= m.name.size()) { size_t e = m.name.find('/', a); if (e == std::string::npos) e = m.name.size();
        const std::string t = m.name.substr(a, e - a); a = e + 1; if (!t.empty() && !isSess(t)) L.push_back(klv::Level{ t, m.price, m.pivotOnly }); } }
    auto add = [&](const char* n, double p) { L.push_back(klv::Level{ n, std::round(p / tick) * tick, false }); };
    if (day && lon.ok() && (whole || (last.sess == firstSess && (firstStart >= EVE || firstStart < LON * 60)))) { add("LonHI", lon.h); add("LonLO", lon.l); }
    if (asiaOver && asia.ok() && whole) for (int i = 0; i < 2; ++i) L.insert(L.begin() + i, klv::Level{ i ? "AsiaLO" : "AsiaHI", std::round((i ? asia.l : asia.h) / tick) * tick, false });   // first: "AsiaHI/CWH", as the shared levels name them
    return klv::merge(L, tick, 0); }

} // namespace stm
