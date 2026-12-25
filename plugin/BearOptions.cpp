// BearOptions.cpp  --  Investor/RT RTX extension  lsBearOptions  "Bearish Options"  1.0.0  (2026-12-25)
// Rassul 2026-12-25 13:45 CT "now add another pane for calls" (mockup es_bearish_options_reds.png): the mirror of lsBullOptions for price coming up to CR, volume bars in three
// reds: calls sold at CR (dark), calls unwound under price, puts bought (light). Same source, same rules: BullOptions.cpp / BullOptionsLogic.h with the direction turned.
// gex-build reads the version here: setVersion("1.0.0") = BOP_VERSION in BullOptions.cpp
#define BOP_DIR (-1)
#define LSPERF_PLUGIN "BearOptions"
#include "BullOptions.cpp"
