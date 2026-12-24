// PriceWaveDaily.cpp  --  lsPriceWaveDaily 1.99.7 (2026-12-15 17:10-17:28 CT, Rassul "I think we first need alignment with the daily and the 3 hr .. i want
// a basic price wave indicator with zigzag and 3ma for the daily too .. similar to the 3 hr", his choices "ZigZag + 3-MA only (Recommended)", "Yes, a line in
// the RS box", 17:22 "build"; mockup daily-price-wave-mockup.html v1.0): Price Wave on the DAILY chart - the 3-bar High/Low ZigZag and the 3-candle MA
// (green / red / grey), nothing else; no volume at price (never asks IRT for ticks). Posts its MA colour at the newest candle (LRA_PWR_<MKT>_86400) for the
// 3-minute charts' Align row (17:28 "both will have to be red or both will have to be green").
// gex-build reads the version from this line:  p->setVersion("2.19.0")
#define SWC_ZIG 1
#define SWC_HTF 1
#define SWC_DAILY 1
#include "SweepCob.cpp"
