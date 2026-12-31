@echo off
setlocal EnableDelayedExpansion
REM ============================================================================
REM  GEX BUILD  -- installed by setup-gex-build.bat  (2026-09-17)
REM  Every 2 minutes, hidden: for each RTX plugin, if its source (the .cpp + the
REM  logic headers) changed since the last build, compile it into plugin\out\;
REM  then, if the built DLL is not the installed one, try to copy it into the
REM  Investor/RT extension folder. A loaded DLL cannot be replaced, so while IRT
REM  is open the copy fails harmlessly and is retried every tick -- close IRT
REM  and the new build installs itself within two minutes; reopen IRT to load it.
REM  Nothing changed = nothing happens. Never interactive.
REM  Log: tools\gex-build.log   Status: plugin\out\BUILD-STATUS.txt
REM  (2026-10-22, MBO recorder fix P3) NO INSTALLS ON WEEKDAYS 07:00-15:15 CT: a build made in trading hours is HELD and installs
REM  only after 15:15 (when IRT is closed). An IRT crash or close at midday no longer loads new, unwatched code into the recording
REM  session (10-20 12:43-12:50: 5 installs right after the 12:49 crash; 10-21 11:59-12:30: 47 installs after an 11:52 close).
REM  Rassul can still ask for a midday install: Claude creates plugin\out\INSTALL-NOW.flag (honoured until 15:00, then deleted).
REM  NO POWERSHELL ANYWHERE (Avast flags it: IDP.HELU.PSE88).
REM ============================================================================
set REPO=C:\Dev\gex-signal-tapereader
set PLUG=%REPO%\plugin
set OUT=%PLUG%\out
set LOGF=%REPO%\tools\gex-build.log
set LOCK=%REPO%\tools\gex-build.lock
set STATUS=%OUT%\BUILD-STATUS.txt
set "SDK=C:\Program Files\LinnSoft\InvestorRT\sdk\c++"
set "LIB143=%SDK%\lib\irtsdkV143-x64.lib"
set "DLLDIR=%USERPROFILE%\InvestorRT\dllx64"

if not exist "%PLUG%" exit /b 1
if exist "%LOCK%" exit /b 0
echo %DATE% %TIME% > "%LOCK%"
if not exist "%OUT%" mkdir "%OUT%"
call :window

set VCOK=
set ANY=
REM (2026-10-18 settings audit, Rassul 15:13 CT "make sure every indicator always has its settings verified and tested so there are not bugs
REM   anymore") THE SETTINGS CONTRACT GATES EVERY BUILD: plugin\tests_settings\settings_contract.cpp (SettingsSpec.h + every <Name>Settings.h +
REM   the migrated sources) is compiled and run first; FAIL = nothing is built this tick (the installed DLLs stay), the log says why once,
REM   plugin\out\SETTINGS-CONTRACT.txt has every failing check. SETSRC = the plugin sources on the layer (add one when it migrates).
set "SETSRC=HodLod.cpp DeltaProfile.cpp TapeReader.cpp BidAskStats.cpp BookFlow.cpp LiquidityProfile.cpp TradeManager.cpp DealerProfile.cpp SessionVWAP.cpp BigBidAsk.cpp CVD.cpp CobImpulse.cpp DefenseLines.cpp KeyLevels.cpp DealerHedge.cpp ReversalStage.cpp SweepRefill.cpp StopRunMark.cpp Trapped.cpp TrappedTraders.cpp WavePOC.cpp ZoneDefense.cpp"
call :settings
if defined SETFAIL (
  call :status
  del "%LOCK%" >nul 2>&1
  exit /b 0
)
rem (2026-11-17 21:15 retired, Rassul "aren't you going to remove what i dont use ?" - off his charts) call :one GammaProfile lsGammaProfile GammaProfileLogic.h ContractOffsetLogic.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
REM (MT100 2026-10-09) lsDayModel + lsDayStats RETIRED - superseded by lsHodLod (+ SessionInfo) and the HOD / LOD studies.
REM   Their sources are kept in plugin\retired\ (see plugin\retired\RETIRE-NOTES.md); they are no longer built or installed.
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one KingTracker  lsKingTracker  KingTrackerLogic.h ContractOffsetLogic.h SettingsGuard.h SettingsHost.h SettingsSpec.h BoxDock.h BannerBoard.h KeepOutDraw.h PerfGuard.h
REM (2026-10-18 night) Market State posts: MarketState.h / BannerBoard.h / SignalBoard.h 1.1.0 / Fresh.h added to the hash lists of every plugin that posts or reads it (LQP 0.44.0, BidAskStats 1.13.0, BookFlow 1.3.0, DeltaProfile 2.17.0, BigBidAsk 1.15.0, HodLod 2.4.0, DealerProfile 2.17.0, SessionVWAP 1.6.0, CobImpulse 0.4.1, TapeReader 1.3.0)
REM (2026-10-14 CR5200) the right-side columns: ColumnBoard.h shared by DealerProfile 2.11.0 / DeltaProfile 2.8.0 / LiquidityProfile + Flow 0.16.0
REM (2026-10-27) lsDealerProfile 2.28.0 combined Levels + Liquidity column: LevelsColumn.h + LineLevelTag.h hashed; ColumnBoard.h 1.4.0 (Levels up to 460) rebuilds Delta / Liquidity / BigBidAsk too
REM (2026-10-21 night) lsDealerProfile 2.19.0 level % badges: LevelPctLogic.h added to its hash list; ColumnBoard.h 1.3.0 (Levels column up to 250 px) rebuilds Delta / Liquidity / BigBidAsk too
REM (2026-10-28 07:xx CT) lsDealerProfile 2.31.0 right liquidity column + steady top 10: Top10Stable.h hashed; ColumnBoard.h 1.8.0 (Levels outside Delta) rebuilds Delta / Liquidity / BigBidAsk / DefenseLines / HodLod too
REM (2026-10-28 09:5x CT) lsDealerProfile 2.31.1 liquidity top 10 ranked over the whole book (not the visible pane), moving levels dimmed ~: LevelFade.h hashed
rem (2026-11-10 21:41 CT, Rassul "retire that and only call it the limit profile": lsDealerProfile retired - the Limit Profile (lsLimitProfile, the next line) is the one indicator; DealerProfile.cpp stays as its source) call :one DealerProfile lsDealerProfile DealerLogic.h DealerProfileAuditLogic.h HostSlot.h OnTouchParams.h KeyLevelsLogic.h SessionVWAPLogic.h OnTouchLogic.h ColumnBoard.h DealerColumnsLogic.h BoxPlace.h BannerBoard.h ClaimGates.h Fresh.h MarketState.h DealerProfileSettings.h SettingsSpec.h SettingsHost.h SettingsGuard.h LevelPctLogic.h QueueMeter.h NewsWindow.h MarkParams.h SwingRef.h PerfGuard.h SelfAware.h LevelsColumn.h LineLevelTag.h SignalBoard.h Top10Stable.h LevelFade.h BoxDock.h LiqTouch.h LiqTouch.h LiqPick.h EntryBadge.h
REM (2026-11-05 12:06 CT, Rassul "lets rename the dealer profile to limit profile") lsLimitProfile = DealerProfile.cpp under the new name (LimitProfile.cpp wrapper)
REM (2026-11-10 22:16 CT, Rassul "it needs to read the feed directly") lsLimitProfile 2.63.0: its own order feed (LimitFeed.h) + the TopBook engine hashed
REM (2026-11-20 05:05 CT, Rassul "no, just 1 king.. we can have the mark as well") lsLimitProfile 2.67.0: the one king + L / P marks (KingMark.h) hashed
REM (2026-12-04 21:02 CT, Rassul "build all") lsLimitProfile 2.86.0 the Pullback Read boxes: PullbackReadLogic.h hashed
REM (2026-12-14 pre-trading review of the ES indicators) every header a plugin really includes (g++ -MM) is now on its "call :one" line, so an edit to it rebuilds the plugin: SessionVWAP, Breakout(1), CobSignal, ZzoCombo(Marks), SweepCob + Zig + HTF, JournalProbe, Sot, RevReadMarks, VolRead, RangeRead, HodLod
REM (2026-12-21 17:11 CT, Rassul "this looks correct ... build") lsLimitProfile 2.98.0 the Levels Profile: LevelsProfLogic.h hashed
call :one LimitProfile lsLimitProfile DealerProfile.cpp ProfileBoard.h LevelsProfLogic.h BookRows.h SessTimes.h LiqLines.h KeyOptLogic.h OptVolLogic.h LimitColLogic.h PullbackReadLogic.h DealerLogic.h DealerProfileAuditLogic.h HostSlot.h OnTouchParams.h KeyLevelsLogic.h SessionVWAPLogic.h OnTouchLogic.h ColumnBoard.h DealerColumnsLogic.h BoxPlace.h BannerBoard.h ClaimGates.h Fresh.h MarketState.h DealerProfileSettings.h SettingsSpec.h SettingsHost.h SettingsGuard.h LevelPctLogic.h QueueMeter.h NewsWindow.h MarkParams.h SwingRef.h PerfGuard.h SelfAware.h LevelsColumn.h LineLevelTag.h SignalBoard.h Top10Stable.h LevelFade.h BoxDock.h LiqTouch.h LiqTouch.h LiqPick.h EntryBadge.h LimitFeed.h TopBook.h HtfSr.h KingMark.h LevelLiq.h LiqZoneLogic.h GexColLogic.h SessPocs.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one DealerRead   lsDealerRead   DealerLogic.h HostSlot.h BoxPlace.h ClaimGates.h DealerReadGates.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one DealerSig    lsDealerSig    DealerLogic.h ClaimGates.h SettingsGuard.h SettingsHost.h SettingsSpec.h BoxDock.h BannerBoard.h KeepOutDraw.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one DealerSummary lsDealerSummary DealerLogic.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
REM (2026-10-21) DeltaProfile 2.20.0 / BigBidAsk 1.20.0 hash AbsorbLogic.h (wick absorption + absorbed-print circle); BidAskStats 1.25.0 hashes SignalBoard.h (posts kind O)
REM (2026-10-22) the SHARED absorption A: SharedAbsorb.h 1.0.0 in DeltaProfile 2.22.0 / BidAskStats 1.27.0 / BookFlow 1.22.0 / BigBidAsk 1.22.0 (one rule, one record lsFlexLevels\SharedAbsorb\SAB-<MKT>-<spb>.csv)
REM (2026-10-28 overnight) lsDeltaProfile 2.28.0 (right column, READ strip, facts R / N / C, the layer-3 combiner): CombinerLogic.h 0.1.0 hashed; SignalBoard.h 1.4.0 (Fact API) + ColumnBoard.h 1.6.0 (Levels on the LEFT) rebuild every user
REM (2026-11-07 night) lsDeltaProfile 2.33.0 the Intelligent Delta Profile: DeltaIntel.h 1.0.0 + DeltaCtxParams.h (written nightly by lra.dp_intel) hashed
call :one DeltaProfile lsDeltaProfile DeltaIntel.h DeltaCtxParams.h AbsorbLogic.h TrapLogic.h DeltaProfileCore.h ColumnBoard.h BoxPlace.h BannerBoard.h SignalBoard.h ZoneNear.h MarketState.h DeltaProfileSettings.h SettingsSpec.h SettingsHost.h SettingsGuard.h BoxDock.h KeepOutDraw.h SharedAbsorb.h PerfGuard.h AwareHook.h ContextRead.h SelfAware.h CombinerLogic.h NodeLadder.h DeltaProfileHourlyRead.h
rem (2026-11-29 19:06 retired, Rassul on the unused-indicator list "i dont need them": not on a chart for a week or more, nothing reads its files) call :one DeltaProfileHourly lsDeltaProfileHourly DeltaProfileHourlyCore.h DeltaProfileHourlyEngine.h DeltaProfileHourlyParams.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h DeltaProfileHourlyRead.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one SessionInfo  lsSessionInfo  DealerLogic.h SessionInfoLayout.h HodLodLogic.h HodLodExpected.h HodLodExpectedV2.h HodLodMedians.h HodLodReadTables.h HodLodEvents.h HostSlot.h PerfGuard.h
REM (2026-11-19 19:29 CT) lsHodLod 2.37.0 - box top (signal line Cob | Sw | BkTst, line 2), Now row gamma + 0DTE expiry, spoken sweep alerts: HodLodTop.h + SweepVoice.h hashed
REM (2026-10-22) lsHodLod 2.6.0 - the PRE-OPEN BOOK row (Rassul 15:57 CT "yes hod lod box"; MBO Roadmap T-20261022-29): PreOpenLogic.h hashed
REM (2026-10-22 evening) news / settle window + feed check + per-market SHOW / LOG params (NewsWindow.h / MarkParams.h 1.0.0; lsHodLod 2.7.0 + DayTypeLogic.h)
REM (2026-11-20 07:45 CT) lsHodLod 2.39.0 - the GAMMA line between the Now line and the box (Rassul "build"): GammaLine.h hashed
call :one HodLod       lsHodLod       TodayPlan.h GammaLine.h HodLodTop.h SweepVoice.h NowLevels.h OptProbe.h TopSignals.h ChartRead.h ReadBox.h NearLevels.h HodLodConfirm.h HodLodAdr.h HodLodLogic.h HodLodGex.h HodLodExpected.h HodLodExpectedV2.h HodLodMedians.h HodLodReadTables.h HodLodEvents.h HostSlot.h HodLodFx.h HodLodQ.h FirstExtremeLogic.h FirstExtremeView.h first_extreme_inference.cpp first_extreme_state.hpp BoxPlace.h Fresh.h MarketState.h BannerBoard.h VwapTrendLogic.h BoxDock.h HodLodSettings.h SettingsSpec.h SettingsHost.h DealerProfileSettings.h OnTouchLogic.h OnTouchParams.h SessionVWAPLogic.h SettingsGuard.h PreOpenLogic.h DayTypeLogic.h MarkParams.h NewsWindow.h PerfGuard.h AwareHook.h ContextRead.h SelfAware.h ColumnBoard.h HodLodSweeps.h HodLodLast5.h HodLodStops.h HodLodHtf.h HodLodRange.h HtfSr.h MktMove.h SignalBoard.h SrBoard.h
REM (CR204 2026-10-12) lsFirstExtreme: the First Final Extreme v2 model, shadow mode - (CR210) RETIRED stub 2.0.0: the model runs inside lsHodLod 2.0.0
call :one FirstExtreme lsFirstExtreme FirstExtremeLogic.h FirstExtremeView.h first_extreme_inference.cpp first_extreme_state.hpp HostSlot.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one TradeManager lsTradeManager DealerLogic.h HostSlot.h TradeGuardLayout.h ClaimGates.h TradeManagerSettings.h SettingsSpec.h SettingsHost.h SettingsGuard.h PerfGuard.h
REM (2026-10-27) lsSessionVWAP 1.8.0: + PivotVwapLogic.h (the 3-bar pivot VWAP)
call :one SessionVWAP  lsSessionVWAP  DealerLogic.h TouchParams.h HostSlot.h SessionVWAPLogic.h OnTouchParams.h OnTouchLogic.h VwapTrendLogic.h VwapOddsLogic.h VwapOddsParams.h SessionVWAPStyle.h MarketState.h BannerBoard.h SessionVWAPSettings.h SettingsSpec.h SettingsHost.h SettingsGuard.h BoxDock.h KeepOutDraw.h PerfGuard.h SelfAware.h PivotVwapLogic.h ColumnBoard.h BoxPlace.h
REM (2026-10-28) lsWavePOC 1.0.0 "Wave POC" (Rassul approved 10:59 CT "just build now"): each big wave's own volume profile + its nodes as lines; WavePOCLogic.h / WavePOCSettings.h (native parameters, SessionVWAP 1.8.1 pattern)
REM (2026-10-28 11:4x CT) lsWavePOC 1.1.0: + WavePOCLiq.h (liquidity nodes from the order-by-order book, Rassul approved 11:27 CT)
REM (2026-11-05 08:46 CT, Rassul "now") lsWavePOC 1.9.0: volume profile right + POC + up to 2 HVNs at / beyond the break level = lsBreakout's BO candle (bko::Engine runs inside lsWavePOC) - its headers added to the hash list
call :one WavePOC lsWavePOC ColumnBoard.h WavePOCLogic.h WavePOCLiq.h WavePOCSettings.h SettingsSpec.h SettingsHost.h HostSlot.h BreakoutLogic.h BigBidAskLogic.h RallyLogic.h VwapTrendLogic.h SessionVWAPLogic.h SwingRef.h ZzoDeltaLogic.h ZzoParams.h PerfGuard.h CobSignalLogic.h RangeRLogic.h
REM (2026-11-01) lsCandleAbsorb 1.0.0 "Candle Absorb" (Rassul 2026-10-31 "implement waht we have disuccessed"): A / Ae / D / S at ZigZag pivots + the delta POC dash on every candle; no settings
rem (2026-11-17 21:15 retired, Rassul "aren't you going to remove what i dont use ?" - off his charts) call :one CandleAbsorb lsCandleAbsorb CandleAbsorbLogic.h CandleAbsorbSettings.h SettingsSpec.h SettingsHost.h SettingsGuard.h HostSlot.h
REM (2026-11-03) lsBreakout 1.0.0 "BO" (Rassul approved the mockup, "build"): letters only - BO / BD (lsBigBidAsk's breakout via bba::boFromCandles) + Rly (RallyLogic.h); no settings (SS_SAFE_DIALOG). lsBigBidAsk 1.32.0 stops drawing these letters
REM (2026-11-03) lsBreakout 1.1.0: + Pb (a pullback pivot testing the BO / BD candle) on the 3-bar ZigZag of ZzoDeltaLogic.h (zzd::Engine::step) - headers added
REM (2026-11-09) lsBreakout 1.12.0: + WavePOCLogic.h / WavePOCLiq.h (Pboc: the wave volume POC natively, lsWavePOC's rule)
REM (2026-11-09) lsBreakout 1.11.1: + BreakoutHide.h (lsCobSignal's Cob / Lvp natively - Rly / Pb letters hidden under them) and its headers
REM (2026-11-09 16:34 CT, Rassul "Ok build") lsBreakout 1.14.0 fact kind E (EntryFacts.h) / lsDealerProfile + lsLimitProfile 2.56.0 ENT / EXIT tags (EntryBadge.h) added to their hash lists
REM (2026-12-18 11:2x CT, Rassul 10:01 "we will use this as a universal trigger ... anywhere we use a trgger", 10:5x "Use the trigger") lsBreakout 1.30.0 (PB Rev) / lsCobSignal (Mub / Mdb): the universal trigger of RangeRLogic.h - RangeRLogic.h added to the hash lists of every plugin that includes BreakoutLogic.h or CobSignalLogic.h without it (WavePOC, Breakout, Breakout1, CobSignal, ZzoCombo, ZzoComboMarks)
call :one Breakout lsBreakout BreakoutLogic.h BigBidAskLogic.h RallyLogic.h VwapTrendLogic.h SessionVWAPLogic.h SwingRef.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h ColumnBoard.h BoxPlace.h BannerBoard.h BoxDock.h SignalBoard.h ZzoDeltaLogic.h ZzoParams.h BreakoutHide.h CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h MarketKey.h WavePOCLogic.h WavePOCLiq.h EntryFacts.h StepTrendLogic.h PerfGuard.h WyRead.h LevelMarks.h WyMarks.h OnTouchLogic.h OnTouchParams.h ThrustDot.h RangeRLogic.h
REM (2026-11-04 21:31 CT, Rassul "there needs to be a 1bar option for breakout indicator .. for higher timeframes", "go") lsBreakout1 "BO 1-bar" = Breakout.cpp with BKO_ONE_BAR (Breakout1.cpp wrapper)
call :one Breakout1 lsBreakout1 Breakout.cpp BreakoutLogic.h BigBidAskLogic.h RallyLogic.h VwapTrendLogic.h SessionVWAPLogic.h SwingRef.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h ColumnBoard.h BoxPlace.h BannerBoard.h BoxDock.h SignalBoard.h ZzoDeltaLogic.h ZzoParams.h BreakoutHide.h CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h MarketKey.h WavePOCLogic.h WavePOCLiq.h EntryFacts.h StepTrendLogic.h PerfGuard.h WyRead.h LevelMarks.h WyMarks.h OnTouchLogic.h OnTouchParams.h ThrustDot.h RangeRLogic.h
REM (2026-11-01 22:24 CT, Rassul "build") lsCobSignal 1.0.0 "CoB Signal": his CoB natively (+ PHH / PHL), Cob / Cob+R / Cob+V; no settings
REM (2026-11-04) lsCobSignal 1.3.0: + LVP on the 3-bar ZigZag of ZzoDeltaLogic.h (zzd::Engine::step) - headers added
call :one CobSignal lsCobSignal CobSignalLogic.h AccumLogic.h KeyLevelsLogic.h SessionVWAPLogic.h OnTouchLogic.h CobImpulseLogic.h HostSlot.h SettingsGuard.h ZzoDeltaLogic.h ZzoParams.h PerfGuard.h SignalBoard.h BannerBoard.h MarketKey.h OnTouchParams.h SettingsHost.h SettingsSpec.h AlignRead.h RangeRLogic.h
REM (2026-11-02 19:45 CT, Rassul "ok lets do option 2") lsZzoDelta 1.0.0 "ZZO Delta": 1-bar H/L ZigZag wave delta / median of the last 5 same-way waves (RTH restarts); own pane; no settings
call :one ZzoDelta lsZzoDelta ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h HostSlot.h SettingsGuard.h
REM (2026-11-02 21:33 CT, Rassul "add a zig zag also" / "yes, fix it") lsZzoZigZag 1.0.0 "ZZO ZigZag": the 1-bar H/L ZigZag ZZO Delta uses, on the price chart; no settings
call :one ZzoZigZag lsZzoZigZag ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h HostSlot.h SettingsGuard.h
REM (2026-11-02 22:40 CT, Rassul "use delta as default ... add the cmx and cob tags for volume") lsZzoVolume 1.0.0 "ZZO Volume": ZzoDelta.cpp in the volume view (Weis Wave + Ab? / Cmx / CoB); no settings
rem (2026-11-17 21:15 retired, Rassul "aren't you going to remove what i dont use ?" - off his charts) call :one ZzoVolume lsZzoVolume ZzoDelta.cpp ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h HostSlot.h SettingsGuard.h
REM (2026-11-03 08:49 CT, Rassul "build" - ZZO Combo Mockup v19) lsZzoCombo 2.0.0 "ZZO Combo": volume ramps + count + Cmx / AR / ST, CoB / weak, Ab (heavy extreme); own pane; no settings
REM (2026-11-12 09:02 CT, Rassul "go") lsZzoCombo 2.3.0 the CoB finder: ZzoCobFinder.h (Cob / Lvp tags) + MarketKey.h hashed
REM (2026-11-15) lsZzoCombo / lsZzoComboMarks 3.0.0: the 3-hour-sweep CoBs of lsCobSignal + the checklist (CobCheck.h -> CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h hashed)
REM (2026-11-17 21:17 CT, Rassul "more human readable and simplified", "lets do this") the plain pane reads: PlainRead.h 1.0.0 (+ CombRead.h / VRRead.h / WaveRead.h / SplitText.h) hashed by lsRevRead 0.16.0, lsZzoCombo 3.3.0, lsVolRead / lsRangeRead 1.6.0
call :one ZzoCombo lsZzoCombo ZzoComboView.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h HostSlot.h SettingsGuard.h ZzoCobFinder.h MarketKey.h CobCheck.h CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h WaveRead.h SplitText.h PlainRead.h PerfGuard.h SignalBoard.h BannerBoard.h WaveStory.h PaneCursor.h SettingsHost.h SettingsSpec.h RangeRLogic.h
REM (2026-11-12) lsZzoComboMarks 2.7.0 (ZzoComboMarks.cpp = ZzoCombo.cpp + ZC_MARKS): SR / CB badges on the price pane
call :one ZzoComboMarks lsZzoComboMarks ZzoCombo.cpp ZzoComboView.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h HostSlot.h SettingsGuard.h ZzoCobFinder.h MarketKey.h CobCheck.h CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h PerfGuard.h SignalBoard.h BannerBoard.h WaveStory.h PaneCursor.h PlainRead.h SettingsHost.h SettingsSpec.h SplitText.h WaveRead.h RangeRLogic.h
REM (2026-11-29 16:23 CT, Rassul "create an indictor ... look for a cob especially when levels are swept", "i also need a corresponding zig zag", "go") lsSweepCob 1.0.0 (its own pane) + lsSweepCobZig 1.0.0 (SweepCobZig.cpp = SweepCob.cpp + SWC_ZIG, the price pane): distance ratio per ZigZag wave, Cob = swept level + 1.8x, Lvp = 0.7x pullback that holds
REM (2026-11-30 07:32 CT, Rassul "ok build", 07:51 "go") lsSweepCob 1.2.0 = the Price Wave pane, lsZzoCombo 3.4.0 = the Wave Volume pane: WaveStory.h 1.0.0 (the reads right of the last candle) hashed
REM (2026-12-02 12:20 CT, Rassul "ok.. build") lsSweepCob / lsSweepCobZig 1.9.0: the Cob box (CobBoxLogic.h) - every market's session strength + today's Cobs; lsEventCal 1.3.0 top-left
REM (2026-12-05 11:04 CT, Rassul "ok.. to all") lsSweepCob / lsSweepCobZig 1.47.0: PullOfLogic.h 1.0.0 (order-flow letters on the Pb / Tst / Tbo / Rly / Cob badges) hashed
REM (2026-12-14 10:16-10:37 CT, Rassul "i am not using stop spike indicator , can another indicator place the badge instead ?", "build the badge", "remove these stp badges") Price Wave 1.96.0: BarStopRun.h 1.0.0 (its own SR / SRc / c) hashed
call :one SweepCob lsSweepCob ColumnBoard.h KeyLvPost.h SweepCobLogic.h AlignRead.h RangeRLogic.h PullOfLogic.h CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h MarketKey.h HostSlot.h SettingsGuard.h WaveStory.h SignalBoard.h BannerBoard.h CobBoxLogic.h HodLodSweeps.h HodLodLast5.h StopRunHL.h SpikeMarks.h BarStopRun.h StopSpikeLogic.h BoxPlace.h SettingsHost.h SettingsSpec.h SrBoard.h SessPocs.h LiqLines.h
REM (2026-12-27 CT, Rassul "below the rs box , dynamically a warning line") lsSweepCobZig 2.34.0: WarnLine.h 1.0.0 (reports, the close, sudden news) + EventCalLogic.h hashed
call :one SweepCobZig lsSweepCobZig WarnLine.h EventCalLogic.h ColumnBoard.h KeyLvPost.h SweepCob.cpp SweepCobLogic.h AlignRead.h RangeRLogic.h PullOfLogic.h CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h MarketKey.h HostSlot.h SettingsGuard.h WaveStory.h SignalBoard.h BannerBoard.h CobBoxLogic.h HodLodSweeps.h HodLodLast5.h StopRunHL.h SpikeMarks.h BarStopRun.h StopSpikeLogic.h BoxPlace.h SettingsHost.h SettingsSpec.h SrBoard.h SessPocs.h LiqLines.h
REM (2026-12-08 14:56 CT, Rassul "maybe you should create a htf separate version", "go") lsPriceWaveHTF 1.82.0 = SweepCob.cpp + SWC_ZIG + SWC_HTF: the 3-hour Price Wave only
call :one PriceWaveHTF lsPriceWaveHTF ColumnBoard.h KeyLvPost.h SweepCob.cpp SweepCobLogic.h AlignRead.h RangeRLogic.h PullOfLogic.h CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h MarketKey.h HostSlot.h SettingsGuard.h WaveStory.h SignalBoard.h BannerBoard.h CobBoxLogic.h HodLodSweeps.h HodLodLast5.h StopRunHL.h SpikeMarks.h BarStopRun.h StopSpikeLogic.h BoxPlace.h SettingsHost.h SettingsSpec.h SrBoard.h SessPocs.h LiqLines.h
REM (2026-12-15 17:22 CT, Rassul "i want a basic price wave indicator with zigzag and 3ma for the daily too .. similar to the 3 hr", "build") lsPriceWaveDaily 1.99.7 = SweepCob.cpp + SWC_ZIG + SWC_HTF + SWC_DAILY: the daily ZigZag + 3-MA only, no volume at price
call :one PriceWaveDaily lsPriceWaveDaily ColumnBoard.h KeyLvPost.h SweepCob.cpp SweepCobLogic.h AlignRead.h RangeRLogic.h PullOfLogic.h CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h MarketKey.h HostSlot.h SettingsGuard.h WaveStory.h SignalBoard.h BannerBoard.h CobBoxLogic.h HodLodSweeps.h HodLodLast5.h StopRunHL.h SpikeMarks.h BarStopRun.h StopSpikeLogic.h BoxPlace.h SettingsHost.h SettingsSpec.h SrBoard.h SessPocs.h LiqLines.h
REM (2026-12-15 20:13 CT, Rassul "signals need to consistent with the rotations ... show only when consistent") Price Wave 2.0.0 / lsCobSignal 1.20.0: AlignRead.h (the rotations-in-sync gate) hashed on every plugin that includes SweepCobLogic.h and on lsCobSignal
REM (2026-12-08 15:03 CT, Rassul "also create a Price Wave and Wave Volume for the HTF chart", "build") lsPriceWaveHTFPane / lsWaveVolumeHTF 1.83.0 = SweepCob.cpp + SWC_HTF (+ SWC_HTF_VOL): the 3-hour panes, no read
call :one PriceWaveHTFPane lsPriceWaveHTFPane ColumnBoard.h KeyLvPost.h SweepCob.cpp SweepCobLogic.h AlignRead.h RangeRLogic.h PullOfLogic.h CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h MarketKey.h HostSlot.h SettingsGuard.h WaveStory.h SignalBoard.h BannerBoard.h CobBoxLogic.h HodLodSweeps.h HodLodLast5.h StopRunHL.h SpikeMarks.h BarStopRun.h StopSpikeLogic.h BoxPlace.h SettingsHost.h SettingsSpec.h SrBoard.h SessPocs.h LiqLines.h
call :one WaveVolumeHTF lsWaveVolumeHTF ColumnBoard.h KeyLvPost.h SweepCob.cpp SweepCobLogic.h AlignRead.h RangeRLogic.h PullOfLogic.h CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h MarketKey.h HostSlot.h SettingsGuard.h WaveStory.h SignalBoard.h BannerBoard.h CobBoxLogic.h HodLodSweeps.h HodLodLast5.h StopRunHL.h SpikeMarks.h BarStopRun.h StopSpikeLogic.h BoxPlace.h SettingsHost.h SettingsSpec.h SrBoard.h SessPocs.h LiqLines.h
REM (2026-12-08 05:46 CT, Rassul "build" on the block-profile-tool.html mockup) lsBlockProfile 1.0.0: the Block Profile drawing tool (BlockProfileLogic.h -> SweepCobLogic.h)
call :one BlockProfile lsBlockProfile BlockProfileLogic.h PaneCursor.h PerfGuard.h SweepCobLogic.h AlignRead.h RangeRLogic.h PullOfLogic.h CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h MarketKey.h HostSlot.h SettingsGuard.h WaveStory.h SignalBoard.h BannerBoard.h CobBoxLogic.h HodLodSweeps.h HodLodLast5.h StopRunHL.h SpikeMarks.h StopSpikeLogic.h SessPocs.h LiqLines.h
REM (2026-12-09) lsJournalProbe 0.1.0 (Rassul 10:05 CT "create a journal feature, which allows me to journal a trade by adding text to the chart", 10:06 "you need to see if irt will support this and not break. I want to be able to write a small paragraph", 10:09 "go"):
REM   a TEST plugin: Ctrl+click a candle opens IRT's own edit box (createControl), Save keeps the note on the chart; logs what IRT supports to lsFlexLevels\Journal\probe.txt.
call :one JournalProbe lsJournalProbe JournalProbeLogic.h HostSlot.h SettingsGuard.h PerfGuard.h SettingsHost.h SettingsSpec.h
REM (2026-12-10) lsLevelsRead 1.0.0 (Rassul 08:06 CT "a complete levels read here looking at levels, liquidity and options data ... coordinate the 3 profiles", 08:21 "build it"): add to the Momentum pane
call :one LevelsRead lsLevelsRead LevelsReadLogic.h ProfileBoard.h BannerBoard.h MarketKey.h HostSlot.h SettingsGuard.h PerfGuard.h
REM (2026-12-13) lsSOT 1.0.0 (Rassul 04:43-04:55 CT "create an indicator called sot . it is the combination of 2 existing indicators", "just build me the indicator"): its own pane - his sot_highs_wave + sot_Lows_wave
call :one Sot lsSOT SotLogic.h PaneCursor.h MarketKey.h HostSlot.h SettingsGuard.h PerfGuard.h SettingsHost.h SettingsSpec.h
REM (2026-12-16 20:15 CT) lsSessionCandles 1.0.0 (Rassul 17:09-20:52 CT "is there such a thing as a session chart", "go", "i had asked for a read to be on the session chart right ?"): its own pane - one candle per Asia / London / Day session, the last 5 days, penetrations, Stops, the Cob levels read at the top
call :one SessionCandles lsSessionCandles SessionCandlesLogic.h LiqLines.h MarketKey.h HostSlot.h BannerBoard.h SettingsGuard.h PerfGuard.h SettingsHost.h SettingsSpec.h
REM (2026-12-23 07:45 CT, Rassul 07:07 "yes" to the mockup, 07:13 "try databento  also test gc") lsReinforce 1.0.0: its own pane - are the options at put support / call resistance sold or bought, candle by candle, from lra.options_live
call :one Reinforce lsReinforce ReinforceLogic.h DealerLogic.h BannerBoard.h PaneCursor.h HostSlot.h PerfGuard.h SettingsGuard.h SettingsHost.h SettingsSpec.h
REM (2026-12-25 14:00 CT, Rassul 13:25 "i dont want to update the profile, can you carea a seperate pane below", 13:41 "this is good , use different shades of green") lsBullOptions 1.0.0: its own pane - puts sold at PS + puts unwound + calls bought per candle, as volume bars
call :one BullOptions lsBullOptions BullOptionsLogic.h ReinforceLogic.h DealerLogic.h BannerBoard.h PaneCursor.h HostSlot.h PerfGuard.h SettingsGuard.h SettingsHost.h SettingsSpec.h
REM (2026-12-25, Rassul 13:45 CT "now add another pane for calls") lsBearOptions 1.0.0 = the same source turned over: calls sold at CR + calls unwound + puts bought
call :one BearOptions lsBearOptions BullOptions.cpp BullOptionsLogic.h ReinforceLogic.h DealerLogic.h BannerBoard.h PaneCursor.h HostSlot.h PerfGuard.h SettingsGuard.h SettingsHost.h SettingsSpec.h
REM (2026-12-09 13:00 CT) lsOptionsProfile 1.0.0 (Rassul "lets make this part of the seperate options profile", "ok build"): Opt Vol + 30m change
REM columns, OpRes / OpSup / OPoc, the options read; sits in the slot lsLimitProfile 2.92.0 reserves left of the Key Levels column
rem (2026-12-20 23:50 CT, lsOptionsProfile 2.1.0 review) OptFlowLogic.h added: the options read from the Rithmic stream - a change to it alone rebuilds the plugin
rem (2026-12-21 21:30 CT, lsOptionsProfile 2.4.0, Rassul 20:52 "yes") OptFeedLogic.h added: the options read from IRT (imported symbols) and written as the stream file - a change to it alone rebuilds the plugin
rem (2026-12-22 21:00 CT, lsOptionsProfile 2.6.0, Rassul 20:03 "go and then lets finalize the design") OptLiveLogic.h added: put writing + call buying from the live option trades
rem (2026-12-24 17:30 CT, lsOptionsProfile 3.8.0, Rassul 16:53 "lets first try only net gex") OptGexLogic.h added: the GEX column of the ES profile
call :one OptionsProfile lsOptionsProfile OptLeftLogic.h OptProfileLogic.h BoxDock.h ProfileBoard.h OptVolLogic.h DealerLogic.h BannerBoard.h LimitColLogic.h HostSlot.h PerfGuard.h SettingsGuard.h OptFlowLogic.h SettingsHost.h SettingsSpec.h OptFeedLogic.h OptLiveLogic.h OptWriteLogic.h ReinforceLogic.h OptGexLogic.h
REM (2026-12-09 18:40 CT) lsLiqProfile 1.0.0 (Rassul "build" on the Rly liquidity profile mockup liq-markets.html v10): big resting orders per Block Profile box, order-by-order feed
REM (2026-12-11 21:32 CT, Rassul "yes" on the Liquidity column mockup v0.3 + add-ons) lsLiqProfile 1.7.0 / lsLiquidityColumn 1.2.0: LiqColumnNodes.h 1.0.0 (the column's rows, LPoc history, events) hashed
call :one LiqProfile lsLiqProfile LiqColumnNodes.h LiqColumnLogic.h LiqProfileLogic.h LevelLiqLogic.h ProfileBoard.h NearLevels.h BlockProfileLogic.h PaneCursor.h PerfGuard.h SweepCobLogic.h AlignRead.h RangeRLogic.h PullOfLogic.h CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h MarketKey.h HostSlot.h SettingsGuard.h WaveStory.h SignalBoard.h BannerBoard.h CobBoxLogic.h HodLodSweeps.h HodLodLast5.h StopRunHL.h SpikeMarks.h StopSpikeLogic.h ColumnBoard.h BoxPlace.h SettingsHost.h SettingsSpec.h IRTReaderLogic.h BarStopRun.h SessPocs.h LiqLines.h
REM (2026-12-11 19:25 CT) lsLiquidityColumn 1.0.0 (Rassul 19:03 "create liquidityprofile indicator", 19:08 "go"): the Liquidity Profile column in its own slot LEFT of the Options Profile (Limit Profile 2.94.0 LRA_LCW_ -> LRA_LCR_); reads lsLiqProfile 1.6.0's record LRA_LCD_; ColumnBoard.h 1.12.0 (LEVELS up to 760 px) also rebuilds SweepCob / SweepCobZig / PriceWaveHTF / PriceWaveHTFPane / WaveVolumeHTF / WavePOC (they read the Limit Profile's published width); (2026-12-11 20:45 CT) lsLiquidityColumn 1.1.0 = LiqProfile.cpp + LQP_COLUMN (Rassul 20:38 "using liquidity column seperately independently", 20:41 "go"): its own order feed, only the column drawn
call :one LiquidityColumn lsLiquidityColumn LiqProfile.cpp LiqColumnNodes.h LiqColumnLogic.h LiqProfileLogic.h LevelLiqLogic.h ProfileBoard.h NearLevels.h BlockProfileLogic.h PaneCursor.h PerfGuard.h SweepCobLogic.h AlignRead.h RangeRLogic.h PullOfLogic.h CobSignalLogic.h KeyLevelsLogic.h CobImpulseLogic.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h MarketKey.h HostSlot.h SettingsGuard.h WaveStory.h SignalBoard.h BannerBoard.h CobBoxLogic.h HodLodSweeps.h HodLodLast5.h StopRunHL.h SpikeMarks.h StopSpikeLogic.h ColumnBoard.h BoxPlace.h SettingsHost.h SettingsSpec.h ColOptLogic.h OptVolLogic.h DealerLogic.h IRTReaderLogic.h BarStopRun.h SessPocs.h LiqLines.h
REM (2026-11-01 22:24 CT) lsBigPrint 1.0.0 "Big Print": one pane - biggest ask / bid print in N bars, V in N, BGB / BRB; replaces his BV_Since / BRB / BGB panes; no settings
rem (2026-11-17 21:15 retired, Rassul "aren't you going to remove what i dont use ?" - off his charts) call :one BigPrint lsBigPrint BigPrintLogic.h HostSlot.h SettingsGuard.h
call :one IRTReader    lsIRTReader    IRTReaderLogic.h DealerLogic.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h ArrivalStamp.h PerfGuard.h BannerBoard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one FootprintReaderES lsFootprintReaderES IRTReader.cpp IRTReaderLogic.h DealerLogic.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h ArrivalStamp.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one FootprintReaderNQ lsFootprintReaderNQ IRTReader.cpp IRTReaderLogic.h DealerLogic.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h ArrivalStamp.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one FootprintReaderCL lsFootprintReaderCL IRTReader.cpp IRTReaderLogic.h DealerLogic.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h ArrivalStamp.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one FootprintReaderGC lsFootprintReaderGC IRTReader.cpp IRTReaderLogic.h DealerLogic.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h ArrivalStamp.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one FootprintReaderHG lsFootprintReaderHG IRTReader.cpp IRTReaderLogic.h DealerLogic.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h ArrivalStamp.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one FootprintReaderNG lsFootprintReaderNG IRTReader.cpp IRTReaderLogic.h DealerLogic.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h ArrivalStamp.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one FootprintReaderEU lsFootprintReaderEU IRTReader.cpp IRTReaderLogic.h DealerLogic.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h ArrivalStamp.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one TapeFlowES lsTapeFlowES TapeFlow.cpp TapeFlowLogic.h TapeFlowSupport.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one TapeFlowNQ lsTapeFlowNQ TapeFlow.cpp TapeFlowLogic.h TapeFlowSupport.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one TapeFlowCL lsTapeFlowCL TapeFlow.cpp TapeFlowLogic.h TapeFlowSupport.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one TapeFlowGC lsTapeFlowGC TapeFlow.cpp TapeFlowLogic.h TapeFlowSupport.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one TapeFlowHG lsTapeFlowHG TapeFlow.cpp TapeFlowLogic.h TapeFlowSupport.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one TapeFlowNG lsTapeFlowNG TapeFlow.cpp TapeFlowLogic.h TapeFlowSupport.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one TapeFlowEU lsTapeFlowEU TapeFlow.cpp TapeFlowLogic.h TapeFlowSupport.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one TapeFlowMarks lsTapeFlowMarks TapeFlowLogic.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h BoxDock.h BannerBoard.h KeepOutDraw.h PerfGuard.h
call :one ChartView    lsChartView    ChartViewLogic.h HostSlot.h DealerLogic.h ChartViewCamera.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one MboCheck     lsMboCheck     MboCheckLogic.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
REM (LQ010 2026-10-11) the Liquidity Profile - native depth + VAP, TESTING
REM (LQ150 2026-10-13) 0.15.0 includes the order-by-order feed: rebuild when OrderFlowFeed.h / OptionsFlow.h / NearLevels.h change
REM (2026-10-14 night) lsLiquidityProfile 0.18.0: the biggest resting order lines (BigOrderLines.h)
REM (2026-10-22) lsLiquidityProfile / lsLiquidityFlow 0.48.0: the LMT zones (LmtZonesLogic.h)
REM (2026-10-26) lsLiquidityProfile / lsLiquidityFlow 0.55.0: the limit-order lines (OrderLinesLogic.h)
REM (2026-10-22 evening fix build) QueueMeter.h 1.3.0 includes SwingRef.h (the ZigZag pivots): hashed by lsLiquidityProfile 0.51.0 / lsLiquidityFlow / lsDealerProfile 2.23.0
REM (2026-10-27 evening) lsLiquidityProfile 0.61.0 the Ex mark at key price levels: ExhaustLogic.h 1.0.0 (hashed by the Profile and the Flow build, which compiles the same source)
REM (2026-10-28) lsLiquidityProfile / lsLiquidityFlow 0.65.2: LMT F split column, exact-row placement (LabelPlace.h)
rem (2026-11-17 21:15 retired, Rassul "aren't you going to remove what i dont use ?" - off his charts) call :one LiquidityProfile lsLiquidityProfile LiquidityProfileLogic.h HostSlot.h KeyLevelsLogic.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h OrderFlowFeed.h OptionsFlow.h NearLevels.h HoverBoard.h BannerBoard.h BoxPlace.h ColumnBoard.h ZoneRule.h ZoneRead.h BigOrderLines.h MarketState.h SignalBoard.h BigFlow.h LiquidityProfileSettings.h SettingsSpec.h SettingsHost.h BannerSettings.h LargeLotPool.h SettingsGuard.h ZoneNear.h MoveLogic.h AirPocketLogic.h BoxDock.h KeepOutDraw.h LmtZonesLogic.h OrderLinesLogic.h QueueMeter.h NewsWindow.h MarkParams.h ImpliedFill.h ReversalEvidence.h LetterStrips.h SwingRef.h PerfGuard.h SelfAware.h LineLevelTag.h ExhaustLogic.h NodeLadder.h DpBanner.h LmtFTiers.h LabelPlace.h LiqTouch.h
REM (LQ020 2026-10-11) the aggression / defense panes - the same source built as its own pane
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one LiquidityFlow lsLiquidityFlow LiquidityProfile.cpp LiquidityProfileLogic.h HostSlot.h KeyLevelsLogic.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h BannerBoard.h BoxPlace.h ColumnBoard.h OrderFlowFeed.h OptionsFlow.h NearLevels.h HoverBoard.h ZoneRule.h ZoneRead.h MarketState.h SignalBoard.h BigOrderLines.h BigFlow.h LiquidityProfileSettings.h SettingsSpec.h SettingsHost.h BannerSettings.h LargeLotPool.h SettingsGuard.h ZoneNear.h MoveLogic.h AirPocketLogic.h BoxDock.h KeepOutDraw.h LmtZonesLogic.h OrderLinesLogic.h QueueMeter.h NewsWindow.h MarkParams.h ImpliedFill.h ReversalEvidence.h LetterStrips.h SwingRef.h PerfGuard.h SelfAware.h LineLevelTag.h ExhaustLogic.h NodeLadder.h DpBanner.h LmtFTiers.h LabelPlace.h
REM (2026-10-11) lsPulling - who pulled their orders near price, from the order-by-order (MBO) feed
REM (2026-10-14 night) lsPulling RETIRED stub 1.0.0: its read is lsPullStats 1.5.0's line (ZoneRead.h 1.1.0); the stub includes no header (0.3.0 source in plugin\retired\Pulling_0_3_0.cpp)
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one Pulling lsPulling
REM (2026-10-11) lsExhaustion - the pusher fading at a new extreme, per-market settings from lra.exh_study
rem (2026-11-01 Rassul "remove exhaustion indicator") lsExhaustion retired - no longer built: call :one Exhaustion lsExhaustion ExhaustionLogic.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
REM (2026-10-12) lsExhaustionV2 - pullback watch E? / trend response R? / EXIT? warnings (outside review), calibration from lra.exh2_nightly
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one ExhaustionV2 lsExhaustionV2 ExhaustionV2Logic.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
REM (2026-10-12) lsCVD - CVD line + delta-pct bars + Div / Abs / Exh / BR marks on the CVD line (outside package CVD Signals v0.1, reviewed), TESTING
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one CVD lsCVD CvdEngine.h CvdFeed.h HostSlot.h KeyLevelsLogic.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h CVDSettings.h SettingsSpec.h SettingsHost.h SettingsGuard.h PerfGuard.h
REM (2026-10-13) lsBidAskStats - biggest bid (red) / biggest ask (green) per candle, BBid / BAsk / BidRatio / AskRatio box
REM (2026-10-13) lsBidAskStats 1.3.0 - who is attacking: S / L letters from the order feed, message line + info box, spike labels (shared OrderFlowFeed.h)
REM (2026-10-13 of140) BidAskStats 1.5.0 / PullStats 1.1.0 / StackStats 1.1.0 also hash OptionsFlow.h (BidAskStats StopRun.h); TapeReader 1.1.0 hashes OptionsFlow.h
REM (2026-10-13 fix1) BidAskStats 1.5.1 / PullStats 1.1.1 / StackStats 1.1.1 / TapeReader 1.1.1 / LiquidityProfile also hash HoverBoard.h (the chart-wide hover)
REM (2026-10-21 20:23 CT) lsBidAskStats 1.26.0 attacker letters: AttackLogic.h + DefenseTurn.h / TrapLogic.h / DefenseLinesSettings.h hashed (G / Tr / Defense letters read from lsBookFlow / the Delta Profile records)
rem (2026-11-17 21:15 retired, Rassul "aren't you going to remove what i dont use ?" - off his charts) call :one BidAskStats lsBidAskStats SignalBoard.h BidAskStatsLogic.h OrderFlowFeed.h NearLevels.h HostSlot.h StopRun.h OptionsFlow.h HoverBoard.h BoxPlace.h ZoneRule.h ZoneRead.h MarketState.h BannerBoard.h OrderFlowPaneSettings.h SettingsSpec.h SettingsHost.h BigLotTiers.h SessionVWAPLogic.h PaneCursor.h BoxRead.h BoxReadDraw.h EffortReward.h LargeLotPool.h OnTouchLogic.h OnTouchParams.h SettingsGuard.h MoveLogic.h AttackLogic.h DefenseTurn.h TrapLogic.h DefenseLinesSettings.h SharedAbsorb.h LetterStrips.h ImpliedFill.h ReversalEvidence.h PerfGuard.h AwareHook.h ContextRead.h SelfAware.h NodeLadder.h
REM (2026-10-14 night) lsPullStats 1.5.0 - lsPulling's arrival read merged in (ZoneRead.h 1.1.0; the line shows only the locked read)
REM (2026-10-13) lsPullStats 1.0.0 - who is leaving: resting orders pulled near price per candle (MBO), L, message line + info box (Rassul "number of bids and ask pulled like a histogram")
REM (retired 2026-10-16) call :one PullStats lsPullStats PullStatsLogic.h OrderFlowFeed.h NearLevels.h HostSlot.h OptionsFlow.h HoverBoard.h MboRecord.h BoxPlace.h ZoneRule.h ZoneRead.h
REM (2026-10-13) lsStackStats 1.0.0 - who is arriving: orders added near price per candle (MBO), refill dash, R / L, message line + info box (Rassul "add a stacking indicator", "keep seperate")
REM (retired 2026-10-16) call :one StackStats lsStackStats StackStatsLogic.h OrderFlowFeed.h NearLevels.h HostSlot.h OptionsFlow.h HoverBoard.h BoxPlace.h ZoneRule.h ZoneRead.h
REM (2026-10-16 Rassul 07:49 CT "dont keep the old panes, replace them") lsPullStats + lsStackStats RETIRED from the build: lsBookFlow 1.0.0 replaces both
REM   (one net bar per side; it still writes the StackStats\ and PullStats\ records and the PullStats zone read). Their sources stay in plugin\ for reference.
REM (2026-10-21) lsBookFlow 1.19.0 reads the Delta Profile's TR record (Tr on the Defense badge): TrapLogic.h hashed
REM (2026-10-26) lsBookFlow 1.28.0: FMirror.h (F?) + OrderLinesLogic.h (the re-test big-order floor) hashed
REM (2026-11-04) lsBookFlow 1.34.0 level box: BookLevelBox.h (+ ZzoDeltaLogic.h / ZzoParams.h for the Pb wave origin, SessionVWAPLogic.h / OnTouch*.h for the RTH VWAP levels) hashed
REM (2026-11-09) lsBookFlow 1.37.0: TopBook.h 1.0.0 (+ Top10Stable.h) - the native top 3 bids / offers posted as SignalBoard kind G for lsDealerProfile 2.54.0
call :one BookFlow lsBookFlow BookFlowLogic.h StackStatsLogic.h PullStatsLogic.h OrderFlowFeed.h NearLevels.h HostSlot.h OptionsFlow.h HoverBoard.h MboRecord.h BoxPlace.h ZoneRule.h ZoneRead.h MarketState.h BannerBoard.h OrderFlowPaneSettings.h SettingsSpec.h SettingsHost.h PaneCursor.h BoxRead.h BoxReadDraw.h DefenseTurn.h DefenseLinesSettings.h EffortReward.h LargeLotPool.h SettingsGuard.h MoveLogic.h TrapLogic.h SharedAbsorb.h ArrivalStamp.h LetterStrips.h ImpliedFill.h ReversalEvidence.h FMirror.h OrderLinesLogic.h PerfGuard.h SelfAware.h SignalBoard.h NodeLadder.h BookLevelBox.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h TopBook.h Top10Stable.h
REM (2026-11-16) lsBookFlowBg (BookFlowBg.cpp = BookFlow.cpp + BF_BACKGROUND): lsBookFlow on the PRICE pane, drawing nothing - same records, no pane (Rassul 06:00 CT "i dont have space for too many indicators").
call :one BookFlowBg lsBookFlowBg BookFlow.cpp BookFlowLogic.h StackStatsLogic.h PullStatsLogic.h OrderFlowFeed.h NearLevels.h HostSlot.h OptionsFlow.h HoverBoard.h MboRecord.h BoxPlace.h ZoneRule.h ZoneRead.h MarketState.h BannerBoard.h OrderFlowPaneSettings.h SettingsSpec.h SettingsHost.h PaneCursor.h BoxRead.h BoxReadDraw.h DefenseTurn.h DefenseLinesSettings.h EffortReward.h LargeLotPool.h SettingsGuard.h MoveLogic.h TrapLogic.h SharedAbsorb.h ArrivalStamp.h LetterStrips.h ImpliedFill.h ReversalEvidence.h FMirror.h OrderLinesLogic.h PerfGuard.h SelfAware.h SignalBoard.h NodeLadder.h BookLevelBox.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h TopBook.h Top10Stable.h
REM (2026-11-08) lsZoneDefense 1.0.0 (Rassul "Zone Defense is good. lets build it"): its own pane on the order feed (off::MboPane, as BookFlow) - the 4 Read lines
REM   + sold / left bars; lsZoneDefenseMarks 1.0.0 (ZoneDefenseMarks.cpp = ZoneDefense.cpp + ZD_MARKS) draws the zones / reload diamond / sweep triangle on the
REM   price chart from the pane journal. ZoneDefenseParams.h is written by the jumpstart and then ONLY by the nightly lra.zone_defense (judge passed).
rem (2026-11-29 18:09 retired, Rassul "check if bookflow zone defense and wave poc can be removed" / "ok.. do it": Zone Defense is read by nothing and idle on his charts) call :one ZoneDefense lsZoneDefense ZoneDefenseLogic.h ZoneDefenseParams.h ZoneDefenseRead.h ZoneDefenseSettings.h MarketKey.h BookFlowLogic.h StackStatsLogic.h PullStatsLogic.h OrderFlowFeed.h NearLevels.h HostSlot.h OptionsFlow.h HoverBoard.h MboRecord.h BoxPlace.h ZoneRule.h ZoneRead.h MarketState.h BannerBoard.h OrderFlowPaneSettings.h SettingsSpec.h SettingsHost.h PaneCursor.h BoxRead.h BoxReadDraw.h DefenseTurn.h DefenseLinesSettings.h EffortReward.h LargeLotPool.h SettingsGuard.h MoveLogic.h TrapLogic.h SharedAbsorb.h ArrivalStamp.h LetterStrips.h ImpliedFill.h ReversalEvidence.h FMirror.h OrderLinesLogic.h PerfGuard.h SelfAware.h SignalBoard.h NodeLadder.h BookLevelBox.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h MboQuiet.h
REM (2026-11-09) lsZoneDefense / lsZoneDefenseMarks 1.0.8: MboQuiet.h (the "MBO QUIET 12m" pane notice) added to both hash lists
rem (2026-11-29 18:09 retired, Rassul "check if bookflow zone defense and wave poc can be removed" / "ok.. do it": Zone Defense is read by nothing and idle on his charts) call :one ZoneDefenseMarks lsZoneDefenseMarks ZoneDefense.cpp ZoneDefenseLogic.h ZoneDefenseParams.h ZoneDefenseRead.h ZoneDefenseSettings.h NearLevels.h MarketKey.h SettingsSpec.h SettingsHost.h SettingsGuard.h HostSlot.h PerfGuard.h MboQuiet.h
REM (2026-11-12) lsSR 1.1.0: + SRGradeParams.h (the stop-run strength grade), hashed
REM (2026-11-10) lsSR 1.0.0 (Rassul "build it ... call the new indicator SR ... add it to the overnight process"): its own pane on the order feed (off::MboPane) -
REM   stop runs through key / MenthorQ levels: gold bar + ratio, reversal arrow, pull diamond. SRParams.h is written by hand from the 2026-11-10 study and then
REM   ONLY by the nightly lra.sr_score (judge passed). No settings (not on the settings layer list).
call :one SR lsSR SRLogic.h SRParams.h SRGradeParams.h OrderFlowFeed.h MarketKey.h NearLevels.h HostSlot.h PerfGuard.h SettingsGuard.h SettingsSpec.h SettingsHost.h BoxPlace.h HoverBoard.h ImpliedFill.h LargeLotPool.h MoveLogic.h NodeLadder.h OptionsFlow.h ZoneRead.h ZoneRule.h
REM (2026-12-06 17:48 CT, Rassul "lets build this .. double check for memory leaks and efficiency and proper design and code review once built") lsStopSpike 1.0.0:
REM   its own pane on the order feed (off::MboPane) - confirmed stop runs at key / 3-hour levels from four data points (speed, burst, stops, tiny stops); one bar
REM   per confirmed run + the read / info box. lsStopSpikeMarks (StopSpikeMarks.cpp = StopSpike.cpp + SS_MARKS) puts SR / SRc and c on the price chart. No settings.
call :one StopSpike lsStopSpike StopSpikeLogic.h BannerBoard.h HtfSr.h OrderFlowFeed.h MarketKey.h NearLevels.h HostSlot.h PerfGuard.h SettingsGuard.h SettingsSpec.h SettingsHost.h BoxPlace.h HoverBoard.h ImpliedFill.h LargeLotPool.h MoveLogic.h NodeLadder.h OptionsFlow.h ZoneRead.h ZoneRule.h
call :one StopSpikeMarks lsStopSpikeMarks StopSpike.cpp StopSpikeLogic.h HtfSr.h MarketKey.h NearLevels.h HostSlot.h PerfGuard.h SettingsGuard.h SettingsSpec.h SettingsHost.h
REM (2026-11-11) lsStepTrend 1.0.0 (Rassul 2026-11-10 22:28 CT "a stepwise trend indicator ... hourly breakout", 23:53 "build"): on the price chart, hourly breakouts as
REM   connected steps over the wave tops (StepTrendLogic.h; per-market rule values StepTrendParams.h, by hand; scored nightly by lra.step_trend_score). No settings.
call :one StepTrend lsStepTrend StepTrendLogic.h StepTrendParams.h MarketKey.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
REM (2026-11-11 22:18 CT Rassul "lets go with reversal read": renamed from lsRevStory / "Reversal Story" the same night) lsRevRead 0.1.1 (Rassul 21:13-21:33 CT "i want you to create a similar pane that has each candles poc and also makes a dash ont he candle ... the read as well as
REM   mark the candles with letters like c for climax", "jumpstart this indicator for all markets and refine", "go"): its own pane on the order feed (off::MboPane) - the candle POC
REM   bars, the story letters C / A / E / I and the read line; lsRevReadMarks (RevReadMarks.cpp = RevRead.cpp + RVS_MARKS) draws the white POC dash on each candle.
REM   Thresholds: lsFlexLevels\LRA-RevRead-<MKT>.csv, written ONLY by the nightly lra.rev_read. lsRevRead: no settings; lsRevReadMarks 0.4.0 (2026-11-12): POC dash, Hold read dots (off) - RevReadSettings.h.
REM (2026-11-18 08:15 CT Rassul "lets build this") lsRevRead / lsRevReadMarks 0.17.0: the Wyckoff strip E / A / Sp / Ut / I - WyRead.h 1.0.0 hashed
REM (2026-12-05 11:27 CT, Rassul "ok.. to all") lsRevRead 0.74.0: PofWords.h 1.0.0 (Price Wave badge letters in words, banner LRA_POF_) hashed
call :one RevRead lsRevRead RevReadLogic.h AccumLogic.h SRBack.h SRLogic.h SRParams.h SRGradeParams.h StepTrendLogic.h SignalBoard.h PerfGuard.h MarketKey.h BookFlowLogic.h StackStatsLogic.h PullStatsLogic.h OrderFlowFeed.h NearLevels.h HostSlot.h OptionsFlow.h HoverBoard.h MboRecord.h BoxPlace.h ZoneRule.h ZoneRead.h MarketState.h BannerBoard.h PofWords.h OrderFlowPaneSettings.h SettingsSpec.h PaneCursor.h BoxRead.h BoxReadDraw.h DefenseTurn.h DefenseLinesSettings.h EffortReward.h LargeLotPool.h MoveLogic.h TrapLogic.h SharedAbsorb.h ArrivalStamp.h LetterStrips.h ImpliedFill.h ReversalEvidence.h FMirror.h OrderLinesLogic.h PerfGuard.h SelfAware.h SignalBoard.h NodeLadder.h BookLevelBox.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h MboQuiet.h CombRead.h FlowRead.h SplitText.h PlainRead.h WyRead.h LevelMarks.h EventCalLogic.h BsRead.h ThrustDot.h PressRead.h TurnBox.h HitBack.h SeqStrip.h SeqMarks.h StopRunRead.h HtfSr.h
REM (2026-11-28 18:00 CT Rassul "go") lsRevRead 0.48.0: the Hit back half - HitBack.h hashed (both); OrderFlowFeed 1.19.0 Rec.hbC
REM (2026-11-18 17:11 CT Rassul "go") lsRevReadMarks 0.18.0 - the Reversal Read I on the candle: WyMarks.h hashed
call :one RevReadMarks lsRevReadMarks RevRead.cpp RevReadLogic.h StepTrendLogic.h SignalBoard.h BannerBoard.h NearLevels.h MarketKey.h HostSlot.h PerfGuard.h RevReadSettings.h SettingsSpec.h SettingsHost.h SettingsGuard.h CombRead.h PlainRead.h WyRead.h WyMarks.h LevelMarks.h EventCalLogic.h ThrustDot.h PressRead.h TurnBox.h HitBack.h SeqStrip.h SeqMarks.h StopRunRead.h SeqAe.h BsRead.h HtfSr.h OnTouchLogic.h OnTouchParams.h SessionVWAPLogic.h VwapTrendLogic.h WyFreeze.h
REM (2026-11-15) lsVolRead / lsRangeRead 1.0.0 (Rassul 2026-11-14 21:58 CT "a little reader for the volume and range ... BVG, BVR, BV ... BVMax", 2026-11-15 17:06 "go build"): two panes -
REM   the bars' volume / range, the Max count over closed bars that are the biggest in 20+ bars, and a read box (Max, BV, BVG, BVR). VolRangeLogic.h; RangeRead.cpp = VolRead.cpp + VR_RANGE. No settings.
call :one VolRead lsVolRead VolRangeLogic.h RangeRLogic.h HtfSr.h MarketKey.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h VRRead.h SplitText.h PlainRead.h PerfGuard.h BigTier.h TurnVRead.h BsRead.h BannerBoard.h PaneCursor.h
call :one RangeRead lsRangeRead VolRead.cpp VolRangeLogic.h RangeRLogic.h HtfSr.h MarketKey.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h VRRead.h SplitText.h PlainRead.h PerfGuard.h BigTier.h TurnVRead.h BsRead.h BannerBoard.h PaneCursor.h
REM (2026-11-15) lsHtfSR 1.0.0 (Rassul 20:33 CT "did you build any indicator for s1 s2 r1 and r2 for the hourly", 20:55 "just build them"): the standing 3-hour R1 / R2 / S1 / S2
REM   as stepped lines on the price pane (HtfSr.h, shared with lsLimitProfile 2.66.0). No settings.
call :one HtfSR lsHtfSR HtfSr.h MarketKey.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
REM (2026-12-27) LiqLines.h: the liquidity lines on lsSessionCandles 1.7.0 and ls3hBO 1.3.0 (Rassul 11:52-12:45 CT "I want to see liquidity like that, going acrosss"); worked out by analytics\lra\liq_lines.py
REM (2026-11-23) ls3hBO 1.0.0 "3h BO" (Rassul 20:17 CT "rename the bo indicator to  3h BO", 20:20 "dont mess up the 3min bo indicator", 20:25 "1"): its own indicator - BO / BD / Tst on a 180-minute chart (Bo3h.cpp, Bo3hLogic.h); lsBreakout is not touched
call :one Bo3h ls3hBO Bo3hLogic.h LiqLines.h MarketKey.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
REM (2026-11-17) lsEventCal 1.0.0 (Rassul 18:09 CT "the calendar at the top center of important events that are coming up for the market that im trading", 18:22 "only market moving events medium and high impact", 18:25 "build"):
REM   the next 3 medium / high impact events of the chart's market, top centre beside the HOD / LOD table; input lsFlexLevels\LRA-Calendar-ALL.csv (nightly lra.event_calendar).
call :one EventCal lsEventCal EventCalLogic.h BoxDock.h BannerBoard.h MarketKey.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
REM (2026-11-18) lsSDMO 0.1.0 (Rassul 11:20 CT "create an indicator called sdmomo ... sd and sdma ... and create its read too", 12:51 "letsgo with yours.. build" - SD MA 8, average MA 14): SD momentum pane + read
rem (2026-11-29 19:06 retired, Rassul on the unused-indicator list "i dont need them": not on a chart for a week or more, nothing reads its files) call :one SDMO lsSDMO SdmoLogic.h MarketKey.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
REM (2026-11-19) lsMorrisRSI 0.1.0 (Rassul 11:55 CT "make a morris modified rsi based on 20 bars ... blue but below 30 make it green and above 70 make it red and if there are diversions also", 12:07 "go"): Morris RSI 20 smoothed 3 + divergences, own pane
call :one MorrisRSI lsMorrisRSI MorrisRsiLogic.h MarketKey.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
REM (2026-12-01 19:18 CT Rassul "build both") lsMFI 1.0.0 (Money Flow Index 5 / 2) and lsMOM 1.0.0 (Momentum 5), each its own pane, coloured green / red on with-trend sweep divergences held to the reclaim - SweepDiv.h + SweepDivHost.h
call :one MoneyFlow lsMFI SweepDiv.h SweepDivHost.h SweepCobLogic.h AlignRead.h RangeRLogic.h PullOfLogic.h WaveStory.h CobSignalLogic.h CobImpulseLogic.h KeyLevelsLogic.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h MarketKey.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h SessPocs.h LiqLines.h
call :one Momentum lsMOM SweepDiv.h SweepDivHost.h SweepCobLogic.h AlignRead.h RangeRLogic.h PullOfLogic.h WaveStory.h CobSignalLogic.h CobImpulseLogic.h KeyLevelsLogic.h ZzoDeltaLogic.h ZzoParams.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h MarketKey.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h SessPocs.h LiqLines.h
REM (2026-11-21) lsEffortRewardPane 0.2.0 (Rassul "build it. make sure you do an independed code review and no memory leasks etc... then build"): Effort Reward v0.2 pane - green up / red down per-level effort at the top / bottom 25%% of each candle + the sweep read strip (strict absorption lots, NO / LIGHT / MODERATE / HEAVY, hidden lots, turn pill); params lsFlexLevels\LRA-EffortReward-MKT.csv (nightly lra.effort_reward)
call :one EffortRewardPane lsEffortRewardPane ErPaneLogic.h MarketKey.h HostSlot.h PerfGuard.h
REM (2026-11-22) lsTurn 1.0.0 (Rassul "Let's rename the indicator to Turn since it describes the process of a turn", "build"): Turn v1.0 pane - Stop Run / Effort / Exhaustion / Answer at a swept key level and the read strip (STAND ASIDE / WAIT / BEST ODDS ? / UNCLEAR); an upgrade of lsEffortRewardPane (left as it is); params lsFlexLevels\LRA-TurnPane-MKT.csv (nightly lra.turn_pane)
call :one Turn lsTurn TurnLogic.h MarketKey.h HostSlot.h PerfGuard.h BigTier.h TurnVRead.h
REM (2026-10-20 Rassul 12:22 CT "first build the lines, do it now") lsDefenseLines 1.0.0 - the Defense pane's pivot turns + refill lines on the price chart
REM (2026-10-22) lsDefenseLines 1.10.0 trails (MoveLogic 1.2.0) + the trail hover: HoverBoard.h hashed
rem (2026-11-01 21:29 CT, Rassul "get rid of the defense lines" - retired) call :one DefenseLines lsDefenseLines DefenseTurn.h DefenseLinesSettings.h SettingsSpec.h SettingsHost.h HostSlot.h SettingsGuard.h MoveLogic.h BoxDock.h BannerBoard.h KeepOutDraw.h HoverBoard.h MarkParams.h PerfGuard.h ColumnBoard.h
REM (2026-10-22 Rassul approved layout-stages-2strips.png 11:41-11:46 CT, build 15:20 CT) lsReversalStage 1.0.0 - "Which stage is the pivot in?" staircase pane, reads the Strips\ letter records of lsBidAskStats 1.28.0 / lsBookFlow 1.23.0
REM (2026-10-23) lsReversalStage 2.0.0 - the 4-step model; the gate reads SwingRef.h (swings) + NearLevels.h (key / MenthorQ levels)
REM (2026-10-25) lsReversalStage 2.1.0: StageBox.h hashed (the stage info box + letters 1 2 3 C)
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one ReversalStage lsReversalStage AwareHook.h ContextRead.h MarketState.h BannerBoard.h ReversalStageLogic.h LetterStrips.h HostSlot.h SettingsGuard.h ReversalStageSettings.h SettingsSpec.h SettingsHost.h NewsWindow.h MarkParams.h ReversalEvidence.h ReversalStageStream.h SwingRef.h NearLevels.h StageBox.h PerfGuard.h SelfAware.h
REM (2026-10-26) lsContext 0.1.0 - Market Awareness Layer: the shared context (CTX) + team read (TEAM), draws nothing, perf-guarded, links OFF per market (TEAM-DESIGN.md)
call :one Context lsContext ContextPump.h ContextLogic.h ContextRead.h MarketState.h BannerBoard.h HostSlot.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h AwarePlus.h MarketProfile.h Expectations.h NewsGate.h SourceHealth.h Memory.h CrossTf.h
REM (2026-10-20 22:41 CT Rassul "a seperate levels indicator without the open .. for my hourly charts") lsKeyLevels 1.0.0 - key levels across the chart, badges right-justified
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one KeyLevels lsKeyLevels KeyLevelsHLogic.h KeyLevelsHSettings.h DealerProfileAuditLogic.h DealerLogic.h SettingsSpec.h SettingsHost.h HostSlot.h SettingsGuard.h BoxDock.h BannerBoard.h KeepOutDraw.h PerfGuard.h
REM (2026-10-13) lsTapeReader - the Tape Reader (bias, voters, turn odds from LRA-Turns / LRA-TapeReader); sources deployed by the 4:05 PM task
REM (2026-10-14 claim gates) DealerRead 4.6.0 / TapeReader 1.1.4 also hash ClaimGates.h (DealerRead DealerReadGates.h)
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one TapeReader lsTapeReader TapeReaderLogic.h TapeReaderText.h DealerLogic.h VwapTrendLogic.h SessionVWAPLogic.h OnTouchLogic.h OnTouchParams.h HostSlot.h OptionsFlow.h HoverBoard.h BoxPlace.h BannerBoard.h ClaimGates.h MarketState.h ZoneStory.h OddsTable.h SignalBoard.h TapeReaderSettings.h SettingsSpec.h SettingsHost.h SettingsGuard.h PerfGuard.h
REM (2026-10-14) lsCobImpulse 0.1.0 - CoB impulse tag Cob+R? / Cob+V? / Cob+RV? + 1 px box on the impulse bar (Rassul 12:07 CT approved; CR5500); 0.3.0 gamma part Cob+R+CR? (reads ClaimGates.h)
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one CobImpulse lsCobImpulse CobImpulseLogic.h HostSlot.h HoverBoard.h ClaimGates.h CobOdds.h OddsTable.h MarketState.h BannerBoard.h CobImpulseSettings.h SettingsSpec.h SettingsHost.h SettingsGuard.h BoxDock.h KeepOutDraw.h PerfGuard.h SelfAware.h
REM (2026-10-14 night) lsBigBidAsk 1.0.0 - biggest bid (red, left) / biggest ask (green, right) lots on every candle of the price chart, bold >= 2.0x, thin circle = absorption (Rassul approved the mockup 20:41 CT)
REM (2026-10-18) lsBigBidAsk 1.16.0 compact Big Lot box docked to the lsHodLod 2.4.1 table (BoxDock.h), category order 1 > 4 > 2 / 3, settings window fixes
REM (2026-10-22) lsBigBidAsk 1.23.0 BO / BD: green / red only + the same-wave confirmation (bba::boWaves in BigBidAskLogic.h, already hashed); failed wick breaks logged only
REM (2026-10-22) lsBigBidAsk 1.24.0 Rly (rally) on 3-min charts: RallyLogic.h 1.0.0 added to its hash list (Rassul approved the Rly mockup v0.2 15:10-15:15 CT)
REM (2026-10-22) lsBigBidAsk 1.25.0 OB / BO boxes of strong waves: OrderBlockLogic.h 1.0.0 added to its hash list (agreed with Rassul 16:00-16:01 CT)
REM (2026-10-22 evening) lsBigBidAsk 1.26.0 OB / BO as prints + letters (no boxes): SwingRef.h added to its hash list (the BO pivot = an intact swing of the last 3, the SweepRefill / StopRun rule)
rem (2026-11-17 21:15 retired, Rassul "aren't you going to remove what i dont use ?" - off his charts) call :one BigBidAsk lsBigBidAsk AbsorbLogic.h RallyLogic.h OrderBlockLogic.h BigBidAskLogic.h ColumnBoard.h HoverBoard.h BoxPlace.h BannerBoard.h HostSlot.h SignalBoard.h ZoneNear.h VwapTrendLogic.h KeyLevelsLogic.h SessionVWAPLogic.h OnTouchLogic.h BoxDock.h BigBidAskSettings.h SettingsSpec.h SettingsHost.h SettingsGuard.h OnTouchParams.h SharedAbsorb.h MarkParams.h SwingRef.h PerfGuard.h
REM (2026-10-22) lsStopRun 1.0.0 - St / Sta stop-run mark on the price chart (Rassul 15:33-15:37 CT "show yes", "Sta can indicate the stop run absorbed"; MBO Roadmap T-20261022-15)
REM (2026-10-22 evening) lsStopRun 1.2.0 + lsSweepRefill 1.1.0 - the SHARED swing / level reference SwingRef.h 1.0.0 (Rassul 17:39 / 18:05 / 18:07 CT; ZigZag last 3 swings, key / MenthorQ / volume-profile levels; per-market params LRA-StopSweep-<MKT>.csv); StopRunMark also reads the Sr record (SweepRefillLogic.h)
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one StopRunMark lsStopRun StopRunLogic.h StopRunMarkSettings.h NearLevels.h HostSlot.h SettingsSpec.h SettingsHost.h SettingsGuard.h NewsWindow.h MarkParams.h SwingRef.h SweepRefillLogic.h PerfGuard.h
REM (2026-10-22) lsTurnOrder 1.0.0 - the TURN ORDER mark: the resting limit order that made each pivot (Rassul 15:45 CT "I'll go with your recommendation"; MBO Roadmap T-20261022-25)
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one TurnOrder lsTurnOrder TurnOrderLogic.h TurnOrderSettings.h OrderFlowFeed.h LmtZonesLogic.h HostSlot.h SettingsSpec.h SettingsHost.h SettingsGuard.h HoverBoard.h BoxPlace.h LargeLotPool.h MoveLogic.h NearLevels.h OptionsFlow.h ZoneRead.h ZoneRule.h NewsWindow.h MarkParams.h ImpliedFill.h PerfGuard.h NodeLadder.h
REM (2026-10-22) lsDealerHedge 0.1.0 - "oH" dealer-hedging zones on the price pane (Rassul agreed 15:23-15:24 CT, build 15:31 CT; MBO Roadmap T-20261022-27): gamma level +/- 0.5 ATR, lights / pulses on programmatic MBO flow, settles faint, never removed
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one DealerHedge lsDealerHedge DealerHedgeLogic.h DealerHedgeSettings.h HostSlot.h HoverBoard.h KeepOutDraw.h BoxDock.h BannerBoard.h SettingsGuard.h SettingsHost.h SettingsSpec.h PerfGuard.h
REM (2026-10-22) lsSweepRefill 1.0.0 - "Sr" SWEEP REFILLED on the price chart (Rassul approved 16:16 CT, 16:18 no adjacent candles, 16:28 bearish drawn + the v3 taken-out rule; MBO Roadmap "Did the swept prices refill fast after a sweep?")
REM (2026-10-22 evening) IMPLIED FILLS option B: ImpliedFill.h 1.0.0 (side "?" FILLs excluded from aggressor counts) hashed by every OrderFlowFeed.h user + lsSweepRefill 1.1.1 (OrderFlowFeed 1.14.0, lsBidAskStats 1.29.0, lsBookFlow 1.24.0)
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one SweepRefill lsSweepRefill SweepRefillLogic.h SweepRefillSettings.h NearLevels.h HostSlot.h SettingsSpec.h SettingsHost.h SettingsGuard.h NewsWindow.h MarkParams.h SwingRef.h ImpliedFill.h PerfGuard.h
REM (2026-10-24) lsTrapped 1.0.0 (pane: trap spike vs normal + fuel-left line + message line) and lsTrappedMarks 1.0.0 (the "Tr" letter on the price chart; TrappedMarks.cpp = Trapped.cpp + TRP_MARKS) - Rassul 23:28 CT "istrapped is a go" (Option A mockup)
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one Trapped lsTrapped TrappedLogic.h TrappedSettings.h SwingRef.h HostSlot.h SettingsSpec.h SettingsHost.h SettingsGuard.h KeepOutDraw.h BoxDock.h BannerBoard.h PerfGuard.h
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one TrappedMarks lsTrappedMarks Trapped.cpp TrappedLogic.h TrappedSettings.h SwingRef.h HostSlot.h SettingsSpec.h SettingsHost.h SettingsGuard.h KeepOutDraw.h BoxDock.h BannerBoard.h PerfGuard.h
REM (2026-10-26) lsTrappedTraders 0.1.0 "LRA Trapped Traders" (pane "Who is trapped?": green = sell lots below the close, red = buy lots above it; stage 3 trigger at his pivot, levels only by default) - Rassul 20:15 CT "lets just call underwater traders trapped traders. build it." lsTrapped unchanged
REM (2026-10-28 overnight) lsTrappedTraders 0.1.1 (C fallback from lsDeltaProfile, posts T) / lsBookFlow 1.31.0 (posts D) / lsDealerProfile 2.30.0 (reads B, posts V / Q): SignalBoard.h hashed
rem (2026-11-01 cleanup, Rassul approved: not loaded on any chart - retired) call :one TrappedTraders lsTrappedTraders TrappedTradersLogic.h TrappedTradersSettings.h HostSlot.h SettingsSpec.h SettingsHost.h SettingsGuard.h NearLevels.h MarketState.h BannerBoard.h PerfGuard.h SignalBoard.h
REM (2026-10-18 HOT-RELOAD) hot-reload test indicator lsHotReloadDemo: its implementation publishes WHILE IRT IS OPEN (refresh the chart),
REM   the shim installs only when IRT is closed - tools\gex-hot-build.bat, docs\build\HOT-RELOAD.md
rem (2026-11-01 cleanup) the hot-reload demo is retired: if not defined HOLD if exist "%REPO%\tools\gex-hot-build.bat" call "%REPO%\tools\gex-hot-build.bat" HotReloadDemo
del "%LOCK%" >nul 2>&1
exit /b 0

REM ---- :one <Name> <lsName> <header...> ---------------------------------------
:one
set NAME=%~1
rem (2026-11-29, Rassul 19:14 CT "for the nightly process to get rid of stuff we dont use") a name listed in tools\gex-retired.txt (written by lra.unused_audit; delete its line to bring it back) is not built
if exist "%REPO%\tools\gex-retired.txt" ( findstr /x /i /c:"%~1" "%REPO%\tools\gex-retired.txt" >nul 2>&1 && goto :eof )
set DLL=%~2.dll
set SRCHASH=
call :hashof "%PLUG%\%NAME%.cpp"
set SRCHASH=!H!
for %%X in (%*) do (
  if exist "%PLUG%\%%X" ( call :hashof "%PLUG%\%%X" & set SRCHASH=!SRCHASH!-!H! )
)
set BUILT=
if exist "%OUT%\%NAME%.built" set /p BUILT=<"%OUT%\%NAME%.built"
if not "!BUILT!"=="!SRCHASH!" (
  call :vc
  if not defined VCOK ( call :log %NAME%: VISUAL STUDIO C++ TOOLS NOT FOUND - cannot build & goto :eof )
  cd /d "%PLUG%"
  cl /nologo /LD /EHsc /O2 /MD %NAME%.cpp /I "%SDK%\include" /Fo"%OUT%\\" /Fe:"%OUT%\%DLL%" /link "%LIB143%" > "%OUT%\%NAME%.compile.txt" 2>&1
  if errorlevel 1 (
    call :log %NAME%: BUILD FAILED - see plugin\out\%NAME%.compile.txt
    call :status
    goto :eof
  )
  > "%OUT%\%NAME%.built" echo !SRCHASH!
  set BUILT=!SRCHASH!
  call :ver
  call :log %NAME%: BUILT %DLL% !VER!
)
REM ---- install when the built DLL is not the installed one
set INST=
if exist "%OUT%\%NAME%.installed" set /p INST=<"%OUT%\%NAME%.installed"
if "!INST!"=="!BUILT!" goto :eof
if not exist "%OUT%\%DLL%" goto :eof
if not exist "%DLLDIR%" ( call :log %NAME%: extension folder not found: %DLLDIR% & goto :eof )
if defined HOLD (
  REM (P3) trading hours: never copy now; say so once per build
  if not exist "%OUT%\%NAME%.held" ( call :log %NAME%: HELD - built in trading hours !HOLDWHY!, installs after 3:00 PM CT when Investor/RT is closed - do not restart IRT for it & > "%OUT%\%NAME%.held" echo !BUILT! )
  call :status
  goto :eof
)
copy /Y "%OUT%\%DLL%" "%DLLDIR%\%DLL%" >nul 2>&1
if errorlevel 1 (
  REM the DLL is loaded (Investor/RT open) - retried next tick; say so once per build
  if not exist "%OUT%\%NAME%.pending" ( call :log %NAME%: PENDING - installs by itself within 2 min of closing Investor/RT & > "%OUT%\%NAME%.pending" echo !BUILT! )
  call :status
  goto :eof
)
> "%OUT%\%NAME%.installed" echo !BUILT!
del "%OUT%\%NAME%.pending" >nul 2>&1
del "%OUT%\%NAME%.held" >nul 2>&1
call :log %NAME%: INSTALLED %DLLDIR%\%DLL% - reopen Investor/RT to load it
call :status
goto :eof

REM ---- :ver  -> VER  the setVersion("x.y") of the plugin (outside any block: the delims hold parentheses) --
:ver
set VER=
for /f "tokens=2 delims=()" %%v in ('findstr /c:"setVersion(" "%PLUG%\%NAME%.cpp"') do set VER=%%v
REM (GP 0.71) a plugin that passes a CONSTANT (setVersion(GP_VERSION)) carries the literal on its definition line
if /i "!VER!"=="GP_VERSION" for /f "tokens=2 delims==;" %%v in ('findstr /c:"GP_VERSION = " "%PLUG%\%NAME%.cpp"') do set VER=%%v
goto :eof

REM ---- :hashof <file>  -> H  (certutil, no PowerShell) -------------------------
:hashof
set H=
for /f "usebackq delims=" %%l in (`certutil -hashfile "%~1" SHA1 ^| findstr /v /i "hash CertUtil"`) do set H=%%l
set H=!H: =!
REM (2026-10-18 settings audit) only the first 12 hex digits: "set /p" reads at most 1023 characters back from the .built file, and
REM   HodLod's list (26 files x 41 characters) passed that at 16:26 CT - it rebuilt on every tick. 12 digits keep every list far below.
set H=!H:~0,12!
goto :eof

REM ---- :vc  load the x64 compiler once -----------------------------------------
:vc
if defined VCOK goto :eof
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :eof
set "VSINST="
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2^>nul`) do set "VSINST=%%i"
if not defined VSINST goto :eof
call "%VSINST%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 goto :eof
if not exist "%SDK%\include\irtsdk.h" goto :eof
set VCOK=1
goto :eof

REM ---- :log <text> ---------------------------------------------------------------
:log
echo %DATE% %TIME% %* >> "%LOGF%"
goto :eof

REM ---- :settings  the settings contract (run when its inputs change; a failure blocks every build until fixed) ---------------
:settings
set SETFAIL=
set SH=
for %%X in (SettingsSpec.h SettingsHost.h %SETSRC%) do (
  if exist "%PLUG%\%%X" ( call :hashof "%PLUG%\%%X" & set SH=!SH!-!H! )
)
for %%F in ("%PLUG%\*Settings.h" "%PLUG%\tests_settings\settings_contract.cpp") do ( call :hashof "%%~F" & set SH=!SH!-!H! )
set SOK=
set SBAD=
if exist "%OUT%\settings-contract.ok" set /p SOK=<"%OUT%\settings-contract.ok"
if exist "%OUT%\settings-contract.fail" set /p SBAD=<"%OUT%\settings-contract.fail"
if "!SOK!"=="!SH!" goto :eof
if "!SBAD!"=="!SH!" ( set SETFAIL=1& goto :eof )
call :vc
if not defined VCOK goto :eof
if not exist "%PLUG%\tests_settings\settings_contract.cpp" goto :eof
cd /d "%PLUG%\tests_settings"
cl /nologo /EHsc /O1 settings_contract.cpp /Fo"%OUT%\\" /Fe:"%OUT%\settings_contract.exe" > "%OUT%\SETTINGS-CONTRACT.txt" 2>&1
if errorlevel 1 (
  set SETFAIL=1
  > "%OUT%\settings-contract.fail" echo !SH!
  call :log SETTINGS CONTRACT DID NOT COMPILE - nothing built, see plugin\out\SETTINGS-CONTRACT.txt
  goto :eof
)
"%OUT%\settings_contract.exe" "%PLUG%" >> "%OUT%\SETTINGS-CONTRACT.txt" 2>&1
if errorlevel 1 (
  set SETFAIL=1
  > "%OUT%\settings-contract.fail" echo !SH!
  call :log SETTINGS CONTRACT FAILED - nothing built, see plugin\out\SETTINGS-CONTRACT.txt
  goto :eof
)
> "%OUT%\settings-contract.ok" echo !SH!
del "%OUT%\settings-contract.fail" >nul 2>&1
call :log SETTINGS CONTRACT PASSED
goto :eof

REM ---- :window  (P3, 2026-10-22) HOLD=1 on Monday-Friday 06:10-15:00 since 2026-11-07, was 07:00-15:15 (this PC's clock = Central) unless plugin\out\INSTALL-NOW.flag
REM   exists. %TIME% is " 7:05:12.34" or "07:05:12.34"; %DATE% starts with the day name ("Thu 10/22/2026"). The "1HH*60 + 1MM - 6100"
REM   form avoids cmd reading 08 / 09 as octal. An unreadable time or day name counts as a weekday in the window (holds: the safe side).
:window
set HOLD=
set HOLDWHY=
REM (2026-11-07 16:49 CT) Rassul approved option A: the hold is BACK, Mon-Fri 06:10-15:00 CT (IRT closed for plugin installs
REM   in RTH caused the 10-27..11-06 MBO recording gaps). Builds compile any time; installs wait for the first IRT close after 15:00.
set "HT=%TIME: =0%"
set HMIN=
set /a HMIN=1!HT:~0,2!*60 + 1!HT:~3,2! - 6100 >nul 2>&1
if not defined HMIN set HMIN=-1
if !HMIN! GTR 1439 set HMIN=-1
set "HDAY=%DATE:~0,3%"
set WEEKEND=
if /i "!HDAY!"=="Sat" set WEEKEND=1
if /i "!HDAY!"=="Sun" set WEEKEND=1
if defined WEEKEND ( set "HOLDWHY=(!HDAY! - weekend)" & goto :windowflag )
REM (2026-11-11 10:50 CT) Rassul: "why are you waiting for 3pm.. remove that rule ! i want immediate build and installs" - the weekday hold is REMOVED: a build installs the first time Investor/RT is closed, any day, any time
if !HMIN! LSS 0 ( set "HOLDWHY=(clock unreadable: %TIME%)" & goto :windowflag )
REM was: if !HMIN! GEQ 370 if !HMIN! LSS 900  set HOLD=1  (weekday hold 6:10 AM-3:00 PM)
if not defined HOLD set "HOLDWHY=(!HDAY! %TIME:~0,5% CT)"
:windowflag
if exist "%OUT%\INSTALL-NOW.flag" (
  if defined HOLD ( set HOLD=& set "HOLDWHY=!HOLDWHY! - INSTALL-NOW.flag: Rassul asked for a midday install" ) else ( del "%OUT%\INSTALL-NOW.flag" >nul 2>&1 )
)
goto :eof

REM ---- :status  one file a human (or Claude, over the bridge) can read at a glance -
:status
> "%STATUS%" echo GEX BUILD STATUS  %DATE% %TIME%
if defined HOLD ( >> "%STATUS%" echo INSTALL WINDOW: HELD !HOLDWHY! - no plugin installs on weekdays 6:10 AM-3:00 PM CT; new builds install the first time Investor/RT is closed after 3:00 PM ^(weekends any time^) ) else ( >> "%STATUS%" echo INSTALL WINDOW: open !HOLDWHY! - builds install when Investor/RT is closed ^(any day, any time^) )
if defined SETFAIL ( >> "%STATUS%" echo SETTINGS CONTRACT: FAILED - nothing is built until it passes, see plugin\out\SETTINGS-CONTRACT.txt ) else if exist "%OUT%\settings-contract.ok" ( >> "%STATUS%" echo SETTINGS CONTRACT: passed )
for %%N in (LimitProfile OptionsProfile BlockProfile LiqProfile LiquidityColumn LevelsRead JournalProbe DeltaProfile HodLod SessionVWAP WavePOC Breakout Breakout1 CobSignal IRTReader ChartView FirstExtreme BookFlow BookFlowBg Context SR StepTrend RevRead RevReadMarks ZzoCombo ZzoComboMarks VolRead RangeRead HtfSR EventCal MorrisRSI EffortRewardPane Turn Bo3h SweepCob SweepCobZig PriceWaveHTF PriceWaveDaily PriceWaveHTFPane WaveVolumeHTF MoneyFlow Momentum StopSpike StopSpikeMarks Sot SessionCandles Reinforce BullOptions BearOptions) do (
  set B=& set I=& set P=& set RT=
  if exist "%REPO%\tools\gex-retired.txt" ( findstr /x /i /c:"%%N" "%REPO%\tools\gex-retired.txt" >nul 2>&1 && set RT=1 )
  if exist "%OUT%\%%N.built" set /p B=<"%OUT%\%%N.built"
  if exist "%OUT%\%%N.installed" set /p I=<"%OUT%\%%N.installed"
  if exist "%OUT%\%%N.pending" set "P=- PENDING, installs when Investor/RT is closed"
  if exist "%OUT%\%%N.held" if defined HOLD set "P=- HELD until 3:00 PM CT (trading hours), do not restart Investor/RT for it"
  if defined RT ( >> "%STATUS%" echo %%N: retired - on no chart, see tools\gex-retired.txt ) else if "!B!"=="" ( >> "%STATUS%" echo %%N: not built yet ) else if "!B!"=="!I!" ( >> "%STATUS%" echo %%N: installed ) else ( >> "%STATUS%" echo %%N: built, not installed !P! )
)
goto :eof
REM (2026-12-20 17:30 CT) lsHodLod 2.70.0 - the OPTIONS PROBE (Rassul 17:05 "ok lets do the probe"): OptProbe.h hashed on the HodLod line
REM (2026-12-20 18:30 CT) lsOptionsProfile 2.0.0 - the left Options profile + zone (Rassul 17:35 "can you build the option profile we have so far ?"): OptLeftLogic.h + BoxDock.h hashed
