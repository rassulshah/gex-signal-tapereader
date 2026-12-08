// WaveVolumeHTF.cpp  --  lsWaveVolumeHTF 1.83.0 (2026-12-08 15:03 CT, Rassul "also create a Price Wave and Wave Volume for the HTF chart", "build";
// mockup: 3-Hour Rly Mockup v20): its own pane under the 3-hour chart - one block per ZigZag wave, its volume against the previous 20 same-way
// waves; no read. = SweepCob.cpp + SWC_HTF + SWC_HTF_VOL (swc::htfPaneLayout mode 1)
// gex-build reads the version from this line:  p->setVersion("1.83.0")
#define SWC_HTF 1
#define SWC_HTF_VOL 1
#include "SweepCob.cpp"
