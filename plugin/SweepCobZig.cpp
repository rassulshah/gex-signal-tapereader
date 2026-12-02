// SweepCobZig.cpp  --  lsSweepCobZig 1.11.0 (2026-12-02 12:48 CT: the 20-wave average keeps the outliers again; 1.10.0 12:39 CT: a Cob in RTH is judged against the RTH low / high; 1.9.0 12:20 CT: + the Cob box - every market's session strength and today's Cobs, top left beside the calendar (CobBoxLogic.h); 1.8.0 09:30 CT: 20-wave average without outliers; 1.7.0 08:34 CT: Rly test lines + the B breakout candle, Pb after a Cob (Lvp first); 1.6.0 08:08 CT: + the Cob badge (the Price Wave Cob); 1.5.0 07:54 CT: Pb + Rly badges, stacked clear of the other indicators' labels, published as SignalBoard 'S'; 1.4.0 07:33-07:37 CT: + the blue Rly (his HHRly native, 60-min direction); 1.3.0: live, repaints - SweepCobLogic.h 1.3.0; 1.1.1 2026-11-29, Rassul 16:20 CT "i also need a corresponding zig zag like i am currently using"): the Sweep Cob ZigZag on the
// PRICE pane - legs in the wave's colour, the distance ratio at every pivot. = SweepCob.cpp + SWC_ZIG.
// gex-build reads the version from this line:  p->setVersion("1.11.0")
// (2026-11-29 19:28 CT) reads the nightly's LRA-SweepCobTune-<MKT>.csv like the pane (SweepCob.cpp tuneRead)
#define SWC_ZIG 1
#include "SweepCob.cpp"
