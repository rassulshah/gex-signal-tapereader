// RangeRead.cpp  --  lsRangeRead 1.28.1 (2026-12-12 16:11 CT: an R within 4 candles and 1 ATR 8 of its pivot; 13:22 CT: grey bars, ATR 3 / ATR 8 lines, R / B bars green / red; 2026-12-11: bars in their candle colour; 2026-12-08: Range pane bars no longer coloured; 2026-12-07 10:01 CT: the Volume pane colours only BVMax 50+ bars; 2026-12-06 19:35 CT: no Cx (Volume pane; the Range pane never had one); 2026-12-03 00:05 CT: status lists the Rly / Cob list and the last dots shown / hidden; 2026-12-02 14:40 CT: no Bk; 14:15 CT: the thrust dot only after a same-side Rly / Cob, bearish red): the Range pane of the Volume / Range reader (same source as lsVolRead, VolRead.cpp).
// gex-build reads the version from this line:  p->setVersion("1.28.1")
#define VR_RANGE 1
#include "VolRead.cpp"
