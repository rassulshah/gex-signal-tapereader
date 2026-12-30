// DealerProfileSettings.h  (lsDealerProfile 2.17.1, 2026-10-18 settings audit)  -  the ONE table of the Dealer Profile settings window.
// Same 12 rows in the same order (parameter version 6 kept). File: lsFlexLevels\DealerProfile.settings-<MKT>.txt (keyed, per MARKET -
// DealerProfile.settings.txt was keyed by the contract root, so a roll reset every setting), migrated once from that file (left in place).
// lsHodLod reads the "banner" key of this file (it read column 9 of the old positional row).
#pragma once
#include "SettingsSpec.h"

namespace dprset {
static const char* const PLUGIN_VERSION = "3.7.1";   // (3.7.0) no settings change (3.6.3) no settings change (3.6.1) no settings change (3.6.0) no settings change (3.5.1) no settings change (3.5.0) the prior session's POC / LPoc - no settings change; was "3.4.1";   // (3.4.1) the ratio at the PS / CR badges - no settings change. (3.3.0) the PS / CR band - no settings change. (3.1.0) the narrow Levels column - no settings change. (3.0.2, 3.0.1, 3.0.0) the liquidity bars - no settings change. (2.99.8) no mG tag - no settings change. (2.99.7) the CR over the PS in the read - no settings change. (2.99.6) no amounts on the Levels Profile - no settings change. (2.99.5) the closing levels over a holiday - no settings change. (2.99.4) the number = the longer bar - no settings change. (2.99.0) one PS / one CR - no settings change; was "2.98.0";   // (2.98.0) the Levels Profile (LevelsProfLogic) - no settings change; was "2.97.0";   // (2.97.0) PS / CR line 2 under the key-level badges (KeyOptLogic) - no settings change; was "2.96.0";   // (2.96.0) Key Levels 150 px + "+" on a cut merged row - no settings change; was "2.95.0";   // (2.95.0) LevelsColumn 1.2.0 key-chip order - no settings change; was "2.94.0";   // (2.94.0) the Liquidity Profile column slot - no settings change; was "2.93.0";   // (2.93.0) no settings change; was "2.92.0";   // (2.92.0) no settings change; was "2.91.0";   // (2.91.0) no settings change; was "2.90.0";   // (2.90.0) no settings change; was "2.89.0";   // (2.89.0) no settings change; was "2.88.0";   // (2.88.0) no settings change; was "2.87.0";   // (2.87.0) no settings change; was "2.86.2";   // (2.86.2) no settings change; was "2.86.1";   // (2.86.1) no settings change; was "2.86.0";   // (2.86.0) no settings change; was "2.85.0";   // (2.85.0) no settings change; was "2.84.0";   // (2.84.0) no settings change; was "2.83.0";   // (2.83.0) no settings change; was "2.82.0";   // (2.82.0) no settings change; was "2.81.0";   // (2.81.0) Vol column + one entry / two exits / price-ratio badges - no settings change
// was PLUGIN_VERSION = "2.80.2";   // (2.80.2) guarded feed read - no settings change   // was "2.80.1";   // (2.80.1) blue level stretches not drawn - no settings change
// was PLUGIN_VERSION "2.80.0";   // (2.80.0) abs GEX, badges by default - no settings change; was "2.79.0"   // (2.79.0) the GEX column - no settings change; was "2.78.0"   // (2.78.0) E1 / E2 - no settings change; was "2.77.1"   // (2.77.1) Lm1 / Lm2 - no settings change; was "2.77.0"   // (2.77.0) one-price S1 / S2 / EXIT - no settings change; was "2.76.0"   // (2.76.0) nearest EXIT band + shadow - no settings change; was "2.75.0"   // (2.75.0) zones v2 per market - no settings change; was "2.74.0"     // (2.74.0) the 3 ENT slots - no settings change; was "2.73.0"   //   // (2.73.0) the Liq strip (ENT / EXIT zones) - no settings change; was "2.72.0"   // (2.72.0) the Asia line drawn - no settings change; was "2.71.1"   // (2.71.1) Asia 6:00 PM - 2:00 AM CT - no settings change; was "2.71.0"   // (2.71.0) the Liquidity column hidden - no settings change; was "2.70.0"   // (2.70.0) fewer levels (no gamma / VWAP / volume except DPoc / Asia / prior hour; Asia, Open, DPoc faded) - no settings change; was "2.69.1"   // (2.69.1) R / S level lines red / green - no settings change; was "2.69.0"   // (2.69.0) brighter 2 px key level lines - no settings change; was "2.68.0"   // (2.68.0) level-line liquidity states (LevelLiq.h) - no settings change; was "2.67.0";   // (2.67.0) one king + L / P marks - no settings change; was "2.66.2";   // (2.66.2) no settings change; was "2.66.1";   // (2.66.1) S / R lines across the chart - no settings change; was "2.66.0";   // (2.66.0) the standing 3-hour R1 / R2 / S1 / S2 in the level list - no settings change; was "2.65.2";   // (2.65.0) level liquidity rows, dark lot text - no settings change; was "2.64.0";   // (2.64.0) performance fix (status files) - no settings change; (2.63.0) the own order feed - no settings change
// was PLUGIN_VERSION "2.62.0";   // (2.62.0) Limit Profile only (header tag LP) - no settings change
// was PLUGIN_VERSION "2.61.0";   // (2.61.0) the level-line stretches recorded - no settings change
// was PLUGIN_VERSION "2.60.0";   // (2.60.0) liquidity on the level lines - no settings change
// was PLUGIN_VERSION "2.59.0";   // (2.59.0) the node profile - no settings change
// was PLUGIN_VERSION "2.58.0";   // (2.58.0) badge order name then price - no settings change
// was "2.57.0";   // (2.57.0) entry badge params file - no settings change   // was "2.56.0":   // (2.56.0) entry / exit tags - no settings change   // was "2.55.1":   // (2.55.1) % real removed - no settings change   // was "2.55.0":   // (2.55.0) % real on the Liquidity rows - no settings change   // was "2.54.0":   // (2.54.0) native top book - no settings change   // was "2.53.1":   // (2.53.1) level history file - no settings change   // was "2.53.0":   // (2.53.0) dim level lines - no settings change   // was "2.52.4":   // (2.52.4) PhrH / PhrL shown - no settings change   // was "2.52.3":   // (2.52.3) no settings change (key level badges at their price; band before the on-screen test)   // was (2.52.2) no settings change (K = the Liquidity Profile king, warming state)   // was "2.52.1":   // (2.52.1) no settings change (rank boxes sized to their text, centred)   // was "2.52.0": (2.52.0) no settings change (liquidity rank box at the row front)   // was "2.51.0": (2.51.0) no settings change (HELD lines off)   // (2.50.1) no settings change   // was "2.50.0":   // (2.50.0) no settings change   // was "2.49.0":   // (2.49.0) no settings change   // was "2.48.0":   // (2.48.0) no settings change   // was "2.47.0":   // (2.47.0) no settings change   // was "2.46.0":   // (2.46.0) no settings change   // was "2.45.0":   // (2.45.0) no settings change (label next to the bar)   // was "2.44.0":   // (2.44.0) no settings change (CR0 / PS0 in Key Levels)   // was "2.43.0":   // (2.43.0) no settings change (the grade)   // was "2.42.0": (columns 170 + 170)   // was "2.41.0":   // (2.41.0) no settings change (PHH / PHL key levels; HG RTH from 07:10)   // was "2.40.2":   // (2.40.2) no settings change   // was "2.40.1":   // (2.40.1) no settings change (cleanup)   // was "2.40.0":   // (2.40.0) no settings change (whole-book liquidity column, Key Levels column right, no odds / rank chips: the odds checkbox has no effect)   // was "2.39.0":   // (2.39.0) no settings change (weekly POC marker, no Wave POC badge, liquidity column width)   // was "2.38.0":   // (2.38.0) no settings change (zone age, R?)   // was "2.37.0":   // (2.37.0) no settings change (badge order, 0.25 ATR one-level rank, rank history)   // was "2.36.1":   // (2.36.1) no settings change (the Key Levels column ground solid, chart background colour)
// was 2.36.0:   // (2.36.0) no settings change (no level / order / HELD lines in the price area)
// was PLUGIN_VERSION "2.35.0";   // (2.35.0) no settings change (the zone candidate rule)
// was PLUGIN_VERSION "2.34.0";   // (2.34.0) no settings change (key + volume levels + one VWAP; odds left, names + price right; HOD/LOD box right of the column)
// was 2.32.0   // (2.32.0) no settings change (top 3 within 3 ATR, touch tags, HELD)   // (2.31.2) no settings change (top 5 in total)   // (2.31.1) no settings change (liquidity ranked over the whole book, moving levels dimmed ~)   // (2.31.0) no settings change (right liquidity column, steady top 10)   // (2.30.0) no settings change   // (2.29.0) no settings change (level lines, liquidity column)   // (2.28.0) no settings change (the combined Levels + Liquidity column, Dealer bars off)   // (2.27.0, 2026-10-27) the 5 queue meter rows hidden (meter not drawn; values kept in the file) //   // (2.26.0, 2026-10-26) self-awareness SELFGEX (SelfAware.h, SELF-AWARE.md; ships OFF per market) // (2.25.0) badges: no ratio, no level line (no new rows)   // (2.21.0) the outline follows the 10-s call (no new rows)
// (2.20.0, Rassul approved the QUEUE METER 2026-10-22 13:51 CT) + "Queue meter" on / off, "Queue meter reach (ATR)", its bid / offer / warning
// colours, appended (earlier rows keep their positions) -> parameter version 9
// (2.19.0, Rassul 2026-10-21 approved Option B) + "Level % badges" (on by default) -> parameter version 8
// (2.17.2, his decision list) "Snapshot outline" removed (dashed: against his no-dashed rule; a saved snap key is ignored);
// Market / Clock offset / Indicators text hidden (kept in the file with their defaults / saved values, not shown) -> parameter version 7.
enum K { K_MARKET, K_WIDTH, K_LEVELS_W, K_BADGE_FONT, K_LIQ_BADGE, K_LEVEL_PCT, K_FONT, K_CLOCK, K_LABELS, K_FADEFAR, K_BANNER, K_INDS, K_QUEUE_METER, K_QM_REACH, K_QM_BID, K_QM_ASK, K_QM_WARN, K_N };
inline const ss::Spec& spec() {
    static const ss::Row R[K_N] = {
        ss::hide(ss::listRow("market", "Market", 0, "Auto;ES;NQ;CL;GC;HG;NG;EU", 70)),
        ss::intRow("width", "Dealer column px (40-250)", 80, 40, 250, 50),
        ss::intRow("levels_w", "Levels column px (30-150)", 78, 30, 150, 50),
        ss::same(ss::intRow("badge_font", "Badge font (pt)", 9, 8, 14, 50)),
        ss::boolRow("liq_badge", "Liquidity in badge", true),
        ss::boolRow("level_pct", "Level % badges", true),
        ss::same(ss::intRow("font", "Font size (pt)", 10, 10, 24, 50)),
        ss::hide(ss::intRow("clock", "Clock offset (min)", 0, -720, 720, 50)),
        ss::boolRow("labels", "Show buy / sell text in node", true),
        ss::boolRow("fadefar", "Fade strikes beyond 1.2 EM", true),
        ss::same(ss::boolRow("banner", "Whole-book banner", false)),
        ss::hide(ss::textRow("inds", "Indicators in the bar file", "cob_bull,cob_bear", 160, 160)),
        ss::hide(ss::boolRow("queue_meter", "Queue meter", true)),
        ss::hide(ss::floatRow("qm_reach", "Reach (ATR)", 1.0, 0.25, 2.0, 50)),
        ss::hide(ss::colorRow("qm_bid", "Meter bids", 0x22C55E, 40)),
        ss::hide(ss::colorRow("qm_ask", "Meter offers", 0xEF4444, 40)),
        ss::hide(ss::colorRow("qm_warn", "Originals gone", 0xFACC15, 40)),
    };
    static const ss::Spec S = { "DealerProfile", PLUGIN_VERSION, 10, R, K_N, 0 };   // (2.27.0) 9 -> 10: the queue rows hidden
    return S;
}

// DealerProfile.settings.txt (2.11.0+): "key|market|width|font|clock|labels|snap|fadefar|banner|inds|c2|levelsW|badgeFont|liqBadge";
// 2.10 and older: "key|market|width|font|clock|labels|snap|fadefar|banner|inds" (width = the old bar length: 50 -> default 80).
// One row per contract root ("EPZ26", "NQ"): the row of THIS market is used, a 2.11 (c2) row first. Per-chart keys ("EPZ26~3 Minutes*~",
// his file of 10-05) were never matched by 2.2 - 2.17.0, which drew the defaults: they are skipped so nothing he sees changes.
inline bool parseRow(const ss::Spec& S, const std::vector<std::string>& t, ss::Values& V) {
    if (t.size() < 9) return false;
    std::vector<const char*> order; const char* o[] = { "", "market", "", "font", "clock", "labels", "snap", "fadefar", "banner", "inds" };
    for (size_t i = 0; i < 10 && i < t.size(); ++i) order.push_back(o[i]);
    std::vector<std::string> f(t.begin(), t.begin() + (t.size() < 10 ? t.size() : 10));
    if (f.size() > 9 && f[9].empty()) order[9] = "";             // blank = keep the default text (the old reader did the same)
    ss::fromPositional(S, order, f, V);
    char* e = nullptr; const long w = std::strtol(t[2].c_str(), &e, 10); const bool wok = e && !*e && !t[2].empty();
    const bool v2 = t.size() >= 13 && t[10] == "c2";
    if (v2) {
        if (wok && ss::valid(S.rows[K_WIDTH], (double)w)) V.v[K_WIDTH] = (double)w;
        std::vector<const char*> o2(14, ""); o2[11] = "levels_w"; o2[12] = "badge_font"; o2[13] = "liq_badge";
        ss::fromPositional(S, o2, t, V);
    } else if (wok) V.v[K_WIDTH] = w == 50 ? 80.0 : (double)(w < 40 ? 40 : (w > 250 ? 250 : w));
    return true;
}
inline bool legacy(const ss::Spec& S, int mkt, const std::string& text, ss::Values& V) {
    const std::vector<std::string> lines = ss::split(text, '\n');
    int best = -1, bestRank = 99;
    for (size_t i = 0; i < lines.size() && i < 512; ++i) {
        std::string ln = lines[i]; while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back();
        if (ln.size() > 600) continue;
        const std::vector<std::string> t = ss::split(ln, '|'); if (t.size() < 9 || ss::marketOfRoot(t[0]) != mkt) continue;
        if (t[0].find('~') != std::string::npos) continue;   // a pre-2.2 per-chart key: 2.2-2.17.0 never matched it (they drew the defaults) - kept so
        const int rank = (!V.hint.empty() && t[0] == V.hint) ? -1 : ((t.size() >= 13 && t[10] == "c2") ? 0 : 1);   // the chart's own root first (what 2.17.0 read)
        if (rank < bestRank) { bestRank = rank; best = (int)i; }
    }
    if (best < 0) return false;
    std::string ln = lines[(size_t)best]; while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back();
    return parseRow(S, ss::split(ln, '|'), V);
}
} // namespace dprset
