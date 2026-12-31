// HodLodSettings.h  (lsHodLod 2.6.0: Show pre-open line + Pre-open minutes (the PRE-OPEN BOOK row), parameter version 8; 2.4.4: Offset X / Y removed, the old files' offsets are ignored; 2.4.2, 2026-10-18 settings audit)  -  the ONE table of the HOD / LOD settings window (SettingsSpec.h).
// File: lsFlexLevels\HodLod.settings-<MKT>.txt (keyed). Migrates once from HodLod.place-<MKT>.txt ("pos,dx,dy,table,proj,mark,5 colours").
#pragma once
#include "SettingsSpec.h"

namespace hlset {

static const char* const PLUGIN_VERSION = "2.71.0";   // (2.71.0) = HL_VERSION, no settings change
// was static const char* const PLUGIN_VERSION = "2.70.8";   // (2.70.8) = HL_VERSION, no settings change
// was static const char* const PLUGIN_VERSION = "2.70.5";   // (2.70.3) = HL_VERSION, no settings change
// was static const char* const PLUGIN_VERSION = "2.70.2";   // (2.70.2) = HL_VERSION, no settings change
// was static const char* const PLUGIN_VERSION = "2.70.1";   // (2.70.1) = HL_VERSION, no settings change
// was static const char* const PLUGIN_VERSION = "2.69.0";   // (2.69.0) = HL_VERSION; the Show last 7 label reads "Show last 5 days" (same key, same parameter version)
// was PLUGIN_VERSION "2.68.0";   // (2.68.0) = HL_VERSION, no settings change
// was static const char* const PLUGIN_VERSION = "2.67.0";   // (2.67.0) = HL_VERSION, no settings change
// was PLUGIN_VERSION "2.66.0";   // (2.66.0) = HL_VERSION, no settings change
// was PLUGIN_VERSION "2.65.2";   // (2.65.2) = HL_VERSION, no settings change
// was static const char* const PLUGIN_VERSION = "2.65.1";   // (2.65.1) = HL_VERSION, no settings change
// was static const char* const PLUGIN_VERSION = "2.65.0";   // (2.65.0) = HL_VERSION, no settings change
// was static const char* const PLUGIN_VERSION = "2.64.2";   // (2.64.2) = HL_VERSION
// was static const char* const PLUGIN_VERSION = "2.64.1";   // (2.64.1, 2026-12-13 16:22-16:23 CT) = HL_VERSION; no settings change
// was static const char* const PLUGIN_VERSION = "2.64.0";   // (2.64.0, Rassul 2026-12-13 12:51 "bring back the 7 day hod lod left side panel ... show me the hod lod box", 14:06 "update and build") Show HOD / LOD box and Show last 7 default ON (his settings files have neither key, so the default applies)
// was static const char* const PLUGIN_VERSION = "2.63.0";   // (2.63.0) no settings change
// was static const char* const PLUGIN_VERSION = "2.62.0";   // (2.62.0) no settings change
// was static const char* const PLUGIN_VERSION = "2.61.0";   // (2.61.0) no settings change; was "2.60.0";   // (2.60.0) + Show HOD / LOD box, Show last 7 (both off), parameter version 9; was "2.59.2";   // (2.59.2) no settings change; was "2.59.1";   // (2.59.1) no settings change; was "2.59.0";   // (2.59.0) no settings change; was "2.58.1";   // (2.58.1) no settings change; was "2.58.0";   // (2.58.0) no settings change; was "2.57.3";   // (2.57.3) no settings change; was "2.57.2"   // (2.57.2) no settings change; was "2.57.1"   // (2.57.1) no settings change; was "2.57.0"   // (2.57.0) no settings change; was "2.56.1"   // (2.56.1) no settings change; was "2.56.0"   // (2.56.0) no settings change; was "2.55.0"   // (2.55.0) no settings change; was "2.54.1"   // (2.54.1) no settings change; was "2.54.0"   // (2.54.0) no settings change; was "2.53.0"   // (2.53.0) no settings change; was "2.52.0"   // (2.52.0) no settings change; was "2.51.0"   // (2.51.0) no settings change; was "2.50.0"   // (2.50.0) no settings change; was "2.49.0"   // (2.49.0) no settings change; was "2.48.1"   // (2.48.1) no settings change; was "2.48.0"   // (2.48.0) no settings change; was "2.47.0"   // (2.47.0) no settings change; was "2.46.1"   // (2.46.1) no settings change
// was PLUGIN_VERSION = "2.46.0";   // (2.46.0) no settings change
// was PLUGIN_VERSION = "2.45.1";   // (2.45.1) no settings change
// was PLUGIN_VERSION = "2.45.0";   // (2.45.0) no settings change (Sweep Watch, NowLevels 1.5.0)
// was PLUGIN_VERSION = "2.44.0";   // (2.44.0) no settings change (the Level line's level list)   // was "2.43.0";   // (2.43.0) no settings change (now line only: constants, not settings)   // was "2.42.4";   // (2.42.4) no settings change   // was "2.42.3";   // (2.42.3) no settings change
// was PLUGIN_VERSION = "2.42.2";   // (2.42.2) rows keep the session - no settings change
// was PLUGIN_VERSION = "2.42.1";   // (2.42.1) voice names - no settings change
// was PLUGIN_VERSION = "2.42.0";   // (2.42.0) the two signal rows - no settings change
// was PLUGIN_VERSION = "2.41.4";   // (2.41.4) SweepVoice 1.1.1 - no settings change
// was PLUGIN_VERSION = "2.41.3";   // (2.40.0) the TODAY PLAN sections replace the drawn sweep sections - no settings change
// was PLUGIN_VERSION = "2.39.1";   // (2.39.1) pill at the far left + arrow slots - no settings change
// was PLUGIN_VERSION = "2.39.0";   // (2.39.0) the GAMMA line - no settings change
// was PLUGIN_VERSION = "2.38.0";   // (2.38.0) the Now line liquidity phrase - no settings change   // was PLUGIN_VERSION = "2.37.2";   // (2.37.2) signal tags for 60 min - no settings change   // was "2.37.1";   // (2.37.1) the gamma pill label - no settings change   // was "2.37.0";   // (2.37.0) box top (signal line / line 2), Now row gamma + 0DTE expiry, spoken sweep alerts - no settings change   // was "2.36.0";   // (2.36.0) the Now levels line - no settings change   // was "2.35.0";   // (2.35.0) the top line signal badges - no settings change   // was "2.34.0";   // (2.34.0) the Now read box not drawn - no settings change   // (2.33.0) the LOD | SESSION | HOD order - no settings change   // (2.32.0) no settings change   // was "2.31.0";   // (2.31.0) no settings change   // was "2.30.0";   // (2.30.0) the Cob section - no settings change   // was "2.29.2";   // (2.29.2) no settings change   // was "2.29.1";   // (2.29.1) no settings change   // was "2.29.0";   // (2.29.0) the market strength line - no settings change   // was "2.28.0";   // (2.28.0) header: session close + last trading day - no settings change   // was "2.27.0";   // (2.27.0) the call line removed - no settings change   // was "2.26.0";   // (2.26.0) the Book line - no settings change   // was "2.25.0";   // (2.23.0) header row / read box simplified - no settings change; was 2.22.2:   // (2.22.2) read box further left - no settings change   // was "2.22.1";   // (2.22.1) read box moved up / ASCII - no settings change   // was "2.22.0":   // (2.22.0) the READ BOX left column - no settings change   // was "2.21.0":   // (2.21.0) the HOD / LOD confirm badge - no settings change   // was "2.20.0":   // (2.20.0) the chart read strip - no settings change   // was "2.19.1":   // (2.19.0) the Range Day pill - no settings change   // was "2.18.0":   // (2.18.0) LOD SWEEPS left of HOD SWEEPS - no settings change   // was "2.17.9":   // (2.17.9) the sweep sections kept in a compact form on narrow panes - no settings change   // was "2.17.8":   // (2.17.8) London ends at the earlier of 07:30 and the RTH open - no settings change   // was (2.17.7) the box runs to the price axis - no settings change   // was "2.17.6":   // (2.17.6) no settings change   // (2.17.5) no settings change   // was "2.17.4":   // (2.17.4) no settings change   // was "2.17.3":   // (2.17.3) no settings change   // was "2.17.2":   // (2.17.2) no settings change   // was "2.17.1":   // (2.17.1) no settings change   // was "2.17.0":   // (2.17.0) no settings change   // was "2.16.0":   // (2.16.0) no settings change   // was "2.15.4":   // (2.15.4) no settings change   // was "2.15.3":   // (2.15.3) no settings change   // was "2.15.2":   // (2.15.2) no settings change   // was "2.15.1":   // (2.14.3) no settings change   // was "2.14.2":   // (2.14.2) no settings change   // was "2.14.1":   // (2.14.1) no settings change (compact)   // was "2.14.0":   // (2.14.0) no settings change (new box design)   // was "2.13.0":   // (2.13.0) no settings change (the HOD / LOD sweep sections)   // was "2.12.0":   // (2.12.0) no settings change (box trimmed: no Q-Scores / 1ST-2ND row / Est / footer; column separator)
// was 2.11.0:
//   2.11.0: (2.11.0) no settings change (docks bottom-left, right of the Key Levels column; no S / R squares; smaller spot)
// was 2.9.3
static const char* const POS_CHOICES = "Top left;Top centre;Top right;Middle left;Middle centre;Middle right;Bottom left;Bottom centre;Bottom right";
enum K { K_POSITION, K_SHOW_TABLE, K_TABLE_BG, K_SHOW_PROJ, K_PROJ_UP, K_PROJ_DN, K_SHOW_MARK, K_MARK_LOD, K_MARK_HOD, K_SHOW_PRE, K_PRE_MIN, K_SHOW_BOX, K_SHOW_LAST7, K_N };

inline const ss::Spec& spec() {
    static const ss::Row R[K_N] = {
        ss::listRow("position", "Position", 7, POS_CHOICES, 110),
        ss::masterOf(ss::boolRow("show_table", "Show table", true)),
        ss::same(ss::in(ss::colorRow("table_bg", "Table background", 0x000F1520), "show_table")),
        ss::masterOf(ss::boolRow("show_proj", "Show projection", true)),
        ss::same(ss::in(ss::colorRow("proj_up", "Up (HOD)", 0x0022C55E), "show_proj")),
        ss::same(ss::in(ss::colorRow("proj_dn", "Down (LOD)", 0x00EF4444), "show_proj")),
        ss::masterOf(ss::boolRow("show_mark", "Show 1st-extreme mark", true)),
        ss::same(ss::in(ss::colorRow("mark_lod", "LOD call", 0x0022C55E), "show_mark")),
        ss::same(ss::in(ss::colorRow("mark_hod", "HOD call", 0x00EF4444), "show_mark")),
        ss::masterOf(ss::boolRow("show_pre", "Show pre-open line", true)),                      // (2.6.0) the PRE-OPEN BOOK row
        ss::same(ss::in(ss::intRow("pre_min", "Pre-open minutes", 15, 5, 60, 50), "show_pre")),   // (2.6.0) N: the minutes before the open measured
        ss::boolRow("show_box", "Show HOD / LOD box", true),      // (2.60.0, Rassul 2026-12-04 "options for hod lod box and the last 7, both which are unselected by defaults"); (2.64.0) on by default
        ss::boolRow("show_last7", "Show last 5 days", true),   /* (2.69.0) the last 5 days in the HOD / LOD box (was "Show last 7": the 7-day panel) */           // (2.60.0) the Level line, the Stops / Swept chips stay either way; (2.64.0) on by default
    };
    static const ss::Spec S = { "HodLod", PLUGIN_VERSION, 9, R, K_N, 0 };   // 9 (2.60.0): + Show HOD / LOD box / Show last 7 (default off);   // 8 (2.6.0): + Show pre-open line / Pre-open minutes; 7 (2.4.4): Offset X / Y removed (the 9-spot Position only); his saved offsets were 0
    return S;
}

// The 2.0.5 - 2.4.0 place file: "pos[,dx,dy[,table,proj,mark,tableBg,projUp,projDn,markLod,markHod]]" (colours decimal, -1 = default).
inline bool legacy(const ss::Spec& S, int, const std::string& text, ss::Values& V) {
    std::string ln = text.substr(0, text.find('\n'));
    while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back();
    if (ln.empty() || ln.size() > 200) return false;
    const std::vector<std::string> f = ss::split(ln, ',');
    if (f.size() != 1 && f.size() != 3 && f.size() != 11) return false;
    static const char* const ORDER[11] = { "position", "offset_x", "offset_y", "show_table", "show_proj", "show_mark", "table_bg", "proj_up", "proj_dn", "mark_lod", "mark_hod" };
    std::vector<const char*> order(ORDER, ORDER + 11);
    ss::fromPositional(S, order, f, V);   // -1 colours are invalid -> the default colour (what -1 meant)
    return true;
}

} // namespace hlset
