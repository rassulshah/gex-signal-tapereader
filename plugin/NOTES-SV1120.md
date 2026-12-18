# lsSessionVWAP 1.12.0 - the upper band green, the lower band red (2026-12-18)

## Requests (CT)
- 09:18 "update the lower band to be red and the upper vwap band to be green .. show mockup" (vwap-bands-colour-mockup v1.0, his GC chart 7:21 - 9:12 AM)
- 09:52 "remove the text +2  etc." - the band labels were only in the mockup (v1.1 without them); the chart draws no band text
- 10:5x "Build it"

## Change
- The 2 SD band above VWAP: green 0x22C55E, 1 px; below: red 0xEF4444, 1 px (RTH and the overnight VWAP's bands). VWAP stays magenta; the bands stay at 2 SD; nothing else drawn.
- SV_VERSION / setVersion 1.12.0; SessionVWAPSettings.h PLUGIN_VERSION 1.12.0 (the settings contract pins it; no settings change).

## Tests
- test_sessionvwap_1120.cpp 8 pass (mock SDK): every band segment above VWAP green, below red, 1 px; three colours only; VWAP drawn; nothing else. (test_sessionvwap_1113.cpp still expects 1.11.3 / grey - superseded.)
- Settings contract (local copy) PASS; MinGW (real irtsdk.h) 0 errors / 0 warnings, as 1.11.3.
- Not verified on his chart: needs his IRT restart.
