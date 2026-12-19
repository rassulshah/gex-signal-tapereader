// PriceWaveHTF.cpp  --  lsPriceWaveHTF 1.82.0 (2026-12-08 14:56 CT, Rassul "maybe you should create a htf separate version", "go"): Price Wave for the
// 3-HOUR chart only - the 3-hour Rly, Tst / Tbo / Tpoc / Toi (swept key level + retracement) and R, compact block profiles + P, key-level lines with the
// right-side labels, a short white line at each swept level. (1.99.0) a block profile + P on every wave over 3 ATR too (no tests / R on those). (1.99.1) the 3-candle MA, green / red / grey by the immediate trend. (1.99.2) posts its latest Rly / 3-ATR wave for the Liquidity column on the 3-hour chart and draws the TLpoc from that column's LPoc. No RS / Cob box, no Stop Spike / SR badges, no label board, no other posts.
// = SweepCob.cpp + SWC_ZIG + SWC_HTF (Engine::htfMode). mockup: the 3-Hour Rly Mockup v18.
// gex-build reads the version from this line:  p->setVersion("2.12.2")
#define SWC_ZIG 1
#define SWC_HTF 1
#include "SweepCob.cpp"
