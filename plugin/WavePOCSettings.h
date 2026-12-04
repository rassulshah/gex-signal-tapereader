// WavePOCSettings.h  (lsWavePOC 1.3.0, 2026-10-28; 1.3.0 + row 3 "CoB legs", default on, parameter version 2)  -  the ONE table of the Wave POC settings window (controls only, no how-to text).
// Two rows (Rassul 2026-10-28): "Reversal bars" (the N of the N-bar reversal pivots, 2-10, default 3) and "Show zigzag" (default OFF -
// he already has a zigzag indicator). The defaults give the full behaviour with nothing touched.
// The chart reads these rows from IRT's OWN per-indicator parameters (getParameters, template wpp::TEMPLATE "IB") - the SessionVWAP 1.8.1
// native pattern; a refused / invalid set = the defaults (status PARMS line says which).
#pragma once
#include "SettingsSpec.h"

namespace wpset {
static const char* const PLUGIN_VERSION = "1.17.1";   // (1.17.1) guarded feed read - no settings change   // was "1.17.0";   // (1.17.0) Bk waves - no settings change   // was "1.16.1";   // (1.16.1) liquidity nodes removed - no settings change   // was "1.16.0";   // (1.16.0) no settings change   // was "1.15.2";   // (1.15.2) no settings change   // was "1.15.1";   // (1.15.1) no settings change   // was "1.15.0";   // (1.15.0) no settings change   // was "1.14.0";   // (1.14.0) no settings change   // was "1.13.0";   // (1.12.0) wave POC row only - no settings change
// was "1.11.1";   // (1.11.1) PB POC width = wave POC width - no settings change   // was "1.11.0":   // (1.11.0) PB POC only, 38.2% POC depth - no settings change   // was "1.10.4":   // (1.10.4) no settings change   // was "1.10.3":   // (1.10.3) no settings change   // was "1.10.2":   // (1.10.2) no settings change   // was "1.10.1";   // (1.9.5) no settings change   // was "1.9.4";   // (1.9.4) no settings change   // was "1.9.2";   // (1.9.2) no settings change   // (1.9.1) no settings change   // (1.8.4) letters one further left - no settings change   // was "1.8.3":   // (1.8.3) no settings change   // was "1.8.2";   // (1.8.0) no settings change   // (1.7.1) no settings change   // was "1.7.0":   // (1.7.0) no settings change   // was "1.6.3":   // (1.6.3) no settings change   // was "1.6.2":   // (1.6.2) no settings change   // was "1.6.1":   // (1.6.1) no settings change   // was "1.6.0":   // (1.6.0) no settings change   // (1.5.0) no settings change   // was "1.4.2":   // (1.4.2) no settings change   // was "1.4.1":   // (1.4.1) no settings change   // was "1.4.0":   // (1.4.0) no settings change   // was "1.3.4":   // (1.3.3) 14-bar extreme, AVG or 3 ATR, coloured spine - same rows / parameter version 2
// 1.3.2:   // (1.3.1) crash fix, same rows / parameter version 2
// 1.3.0:   // (1.3.0) + "CoB legs" (every CoB leg gets a profile)
// was 1.2.0:   // (1.2.0) no lines across the chart, smaller profile; (1.1.0) liquidity nodes; (1.1.1) liquidity 1.9x + raw separation; same two rows
enum K { K_REV_BARS, K_ZIGZAG, K_COB_LEGS, K_N };
inline const ss::Spec& spec() {
    static const ss::Row R[K_N] = {
        ss::intRow("rev_bars", "Reversal bars", 3, 2, 10, 40),
        ss::boolRow("zigzag", "Show zigzag", false),
        ss::boolRow("cob_legs", "CoB legs", true),   // (1.3.0, Rassul 17:27 CT) every CoB leg gets a profile
    };
    static const ss::Spec S = { "WavePOC", PLUGIN_VERSION, 2, R, K_N, 0 };   // parameter version 2 (1.3.0: row appended)
    return S;
}
} // namespace wpset
