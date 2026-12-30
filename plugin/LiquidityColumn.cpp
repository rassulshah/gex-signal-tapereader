// LiquidityColumn.cpp  --  Investor/RT RTX extension  lsLiquidityColumn  "Liquidity Profile (column)"  1.25.0  (2026-12-30)
// gex-build reads the version from this line:  p->setVersion("1.25.0")
//
// = LiqProfile.cpp + LQP_COLUMN (as lsSweepCobZig = SweepCob.cpp + SWC_ZIG). Rassul 2026-12-11 20:35 CT "right now i am only keeping the key
// levels and the liquidity column", 20:38 "i have removed liq profile and am using liquidity column seperately independently", 20:41 "go".
//   1.25.0 (Rassul 2026-12-30 10:42 CT "we will make it optional and not displayed by default for now.  right now we have liquidity already round key levels in the options levels profile as well as pullback and target lquidity"):
//          the liquidity profile is a setting, "Show liquidity profile", not ticked by default. Off: nothing is drawn, no rows are kept clear and no extra right margin is asked for; the lines and the Levels column are the same.
//   1.24.1 (Rassul 2026-12-30 09:35 CT "but remember that it is filtered , it is not just the most lots on the screen right"): the cyan LPoc bar = the most lots of the filtered big orders; smaller orders that refilled a bar never count for it.
//   1.24.0 (Rassul 2026-12-30 08:49 CT on the reviewers' suggestions, mockup liquidity_profile_recommendations.html: "1. ok  but keep it small  3. ok", 08:50 "actually 4. is fine , its just a little strip"): a thin strip at the left of each bar (green bids, red offers), a small arrow after the lots (the zone's big
//          orders grew to 1.2x or fell to 0.8x of 15 minutes ago) and a cap: the longest bar at most twice the second one, pointed at its left end. LiqColumnNodes 1.12.0.
//          08:54 "hold refill or filled - how to handle these scenarios" (mockup held_refilled_filled_pulled.html), 08:59 "ok.  lets do this but we need time limits", 09:02 "F and P , keep for 15 min": a letter when price comes to the
//          orders - H held, R refilled, F filled, P pulled; F and P as an empty outline for 15 minutes, H and R for 3 candles after price has left. LiqColumnNodes' class Touches; status "letters / outlines".
//          09:06 "no , this is too low for NQ", 09:08 "ok.. update the rest of the markets too": the profile's smallest order (day / Asia / London): Nasdaq 10 / 5 / 5, copper 8 / 3 / 3, the euro 40 / 30 / 25 lots; ES, crude and gold as
//          they were; the lines keep theirs.
//   1.23.0 (Rassul 2026-12-30 07:29 CT "can you show me a liquidty profile that is filtered", 07:45 "the idea is to filter out all the very small retail orders", 07:52 "ok this looks good ... then build", mockup
//          liquidity_profile_session_minimum.html): THE LIQUIDITY PROFILE on the 3-minute chart, between the last candle and the Levels column: the single big orders resting now (the session's minimum size and more), one bar
//          per price zone - solid = the largest single order, shaded = the others, the lots inside, the ratio outside, the key level / PS / CR within 1 ATR in its colour, the LPoc bar cyan. LiqColumnNodes 1.11.0.
//          It needs room there (the chart's Right Margin); the status line COLUMN_PROFILE says how much it has.
//   1.22.0 (Rassul 2026-12-29 19:13 CT "i see the vpoc but no lpoc", 19:47 "its still not displayed", 19:49 "go", 19:51 "bascially when you show the vpoc , show the lpoc"): every wave's LPoc / T1 / T2 LIVE: the forming candle's
//          value, worked out every second; an LPoc hit inside a candle ends its line there (an order that came after the last close and was hit before the next was never seen: ES 34 of 70, gold 20 of 59
//          in a day); a wave without a big order shows the price with the most SMALLER ones (a third of the big size, 2 lots at least; every order in a thin evening market); the lines are recorded (LiqProfile\...-lines.txt), so a restart does not change them. Status COLUMN_SMALL.
//   1.21.0 (2026-12-29 13:12-13:16 CT, Rassul "review why there were waves that had a vpoc but no lpoc and also see how to analyze lpoc better", "you can also check if the lpoc is growing or lessenting"; the LPoc study)
//          1) the big orders are held against the ladder (every 15 s near price, once a minute everywhere): an order IRT's feed forgot to cancel ends - Nasdaq Dec 24: 42% of the big orders near price were really there. Nasdaq gets its ladder
//          (no lsIRTReader on that chart): the column reads it itself. 2) an order re-priced 3+ times in 30 minutes walks along with price: no LPoc / T1 / T2. Records L| and W|; status LADDER, WALKING, FEED_READS. LiqProfile.cpp / LiqProfileLogic.h
//          1.18.0, LiqColumnNodes.h 1.9.0, lsIRTReader 0.9.1.
//   1.20.0 (2026-12-27 19:28 CT, Rassul "as part of the overnight process we should sharpen and calibrate and improve", 19:34 "make sure that you get the liquidity right")
//          LPOC_MIN|<lots> in LRA-LiqColumn-<MKT>.csv: the fewest lots at one price an LPoc needs, tuned overnight (lra.liq_expert). Status COLUMN_LPOC_HISTORY.
//   1.19.0 (2026-12-27 18:01-18:05 CT, Rassul "a lot of these charts will show the poc on the 3m but not the lpoc", "yes read it") the orders placed
//          before IRT opened: the first whole ladder (lsIRTReader 0.9.0 on a chart of this market) confirms the orders saved at the unload and keeps the big
//          stacks no one saw arrive, so the LPoc / T1 / T2 / rows start right after a restart. LiqProfile.cpp / LiqProfileLogic.h 1.16.0; status OPEN_BOOK.
//   1.18.2 (2026-12-27 10:09 CT, Rassul "try to back fille the blue and purple lines", "for all markets") the LPoc / T1 / T2 of up to 160 waves, 11 days of order files (was 60, 8): 5 sessions over a weekend and a holiday
//   1.18.1 (2026-12-26, the review Rassul asked for at 16:23 CT) the older days: an order resting past midnight counts on both days, no order twice; a candle waits while the order feed is behind
//   1.18.0 (Rassul 2026-12-26 15:23 CT "i also want to merge the lquidity profile with the options levels profile looking for significant liqudity around levels .  so it would just show the liquidity to the left of the bars that are already there", 15:33 "yes, go", 15:34 "you can put the liquidity ratio in the liquidity bar also"):
//          on the 3-minute chart it draws nothing and takes no room: the big orders resting go to the Limit Profile's Levels column (LRA_LQR_), which shows them
//          left of its option bars. It stays on the chart: it reads the orders for that and for Price Wave's LPoc / T1 / T2 lines. Status COLUMN_REST_POST.
//   1.17.0 (Rassul 2026-12-26 14:52 CT "now lets also add the target liquidity also", 14:59 "two target liquidity 1 should be nearby and the other shoudl be up to 1.68", 15:02 "make the tgt liquidity blue and on the left , where the lie nsarts it can say T1  and for the second trarget it can say T2"):
//          with each wave's LPoc also its two targets (LRA_LW1_ / LRA_LW2_, a drawn profile's LRA_LT1_ / LRA_LT2_); the column's own thin TgPoc line is no longer
//          drawn on the 3-minute chart (Price Wave draws T1 / T2), its header has no TgPoc there (15:22 "yes remove it").
//   1.16.0 (2026-12-26 Rassul 13:29 CT "i also want you to update the block profile tool  to also show the lpoc as well"): the profiles he draws with the
//          Block Profile tool get their LPoc too (their list LRA_LWT_, the answer LRA_LWU_), the same rule. Status COLUMN_TOOL_LINES.
//   1.15.0 (2026-12-26 Rassul 12:08 CT "i want to change the liqudity rule.  i want it to match the poc rule", 12:25 "there was a breakdown wave , a
//          vpoc line , and a lpoc line", 12:26 "yes and cbo waves too", 12:27 "yes like that", "look for lpocs 50% to origin", 12:28 "so 95% is in
//          range and vald"; mockup lpoc_line_fit): on the 3-minute chart the LPoc = the price with the most big orders resting deeper than the 50%
//          retracement up to the wave's origin (was: the first highlighted box's busiest price with the 80% rule) - in the header, the TLpoc
//          history and the event lines. For every wave Price Wave 2.25.0+ profiles (Rly, Cob, BO / BD, CBO / CBD; LRA_LWV_) it answers with the
//          LPoc at each closed candle after the extreme (LRA_LWL_); Price Wave draws the lines, so the column's own LPoc line is no longer drawn there.
//          Orders of the last 7 days: its own day files, then the nightly's full order data. The 4-hour chart and the TgPoc are unchanged.
//   1.14.0 (2026-12-21 Rassul 16:31 CT "make the lqiudity profile 25%smaller and this options key levels profile bigger 25%", 17:11 "build"):
//          the column asks the Limit Profile for 112 px (was 150; it accepts 90..240) - the Levels Profile (Limit Profile 2.98.0) takes 250 px
//          right of it. The bars keep W - 70 (42 px); a row's "lots \xB7 time" is fitted to it (lcFit) as before. Nothing else changes.
//   1.13.0 (2026-12-20 Rassul 22:28 CT "now PS and CR should only be in the options profile", 22:29 "also , did you reduce the size of the
//          liqudity column yet ?" - the 150 px plan from "can both be the same and be around 150 each ?  adjust the lqiudity and levels badges as
//          needed"; mockup column-widths v2): the column is 150 px wide (was 210; the Limit Profile accepts 90..240) and draws NO PS / CR labels
//          (they show only in the Options Profile on the left; the dealer file is no longer read here; status COLUMN_OPTIONS "off"). The time
//          inside a row drops AM / PM ("40 \xB7 11:45"; the header keeps it); the bars scale to the narrower room (W - 70 = 80 px) and the
//          "LPoc \xB7 TgPoc" header takes two lines when one does not fit (as before). Rows, records, the nightly and LRA_LQB_ unchanged.
//   1.12.0 (2026-12-18 Rassul 18:36 CT "is it possible to have the put support and call resistance also in the liqudiity column profile  so i dont
//          need another profile column", 18:37 "the idea is to only show the put suppor and call resistance.. so for example , if there is a breakout
//          wave or a rly , i want  to know where the put support is", 18:56 "make the cr and ps more compact and it can be justified on the left side",
//          19:01 "just keep PS and CR with the level on top and the ratio and number below", 19:05 "build"; mockup liquidity-column-ps-cr v3): on the
//          3-MINUTE chart, for the column's wave (Price Wave's newest Rly / Cob / BO / BD), two compact labels at the column's LEFT edge: PS = the
//          strike with the most options volume added since the wave's extreme candle at / below price, CR = the same above price (inside the wave,
//          up to 0.25 ATR past the extreme - the Limit Profile's rule, OptVolLogic 1.1.0); the badge and the level on top, "1.2x +225" below (the
//          pace ratio, the contracts added: puts for PS, calls for CR); the ratio in the badge's colour when that side is Building (1.2x+ and 60%+).
//          Data: LRA-Dealer-<MKT>.csv (MenthorQ grids, the contract offset measured as lsOptionsProfile does); nothing when the newest grid is 30+
//          min old. A label on a row steps away (CR up, PS down) with a leader. Status COLUMN_OPTIONS. ColOptLogic.h 1.0.0. The 3-hour chart: unchanged.
//          19:15 "move the ratio to the left and make sure it and the ps and cr badges are aligne to the left , no black space": both lines flush
//          left in the column (x = left + 2), the ratio directly under the badge.
//   1.11.0 (2026-12-18 Rassul 08:17 CT "i want to make the liquidy profile filtered more so it is more actionable, it should only display pullback
//          target (1.68)  and level liqudiity , but this looks noisy", 08:24 "the broken lqiudity and pulled liquidity , bascially liquidity that is no
//          longer in play is what is also creating noise"; liquidity-in-play mockup v1.0): a pullback / target / level row is drawn only while big
//          orders still rest in it (lqn::inPlay, LiqColumnNodes 1.4.0) - no B / P / ? rows, no "0 left" / "pulled" / "filled" / "gone" rows. Status
//          COLUMN_LPOC "not in play (hidden) N". The rows, the event lines, the nightly and LRA_LQB_ are unchanged. Engine 1.15.0 (lsLiqProfile unchanged).
//   1.10.0 (2026-12-17 Rassul 05:41-06:04 CT "modify the origin pullback so that it can have a low below the origin but has to close above
//          it", "so a low is allowed but not a close", "go"): the pullback and target rows stay until a candle CLOSES past the wave's origin (a
//          wick past it no longer ends them) - with Price Wave 2.3.0's Tor. LiqProfile.cpp 1.15.0 (LiqProfileLogic.h 1.15.0).
//   1.9.0 (2026-12-17 Rassul 05:16 CT "are you looking for iqudity the way you look for it now for levels liquidity" -> "Column's way + 0.2 ADR"):
//          the LRA_LQB_ post for Session Candles carries each box's level-row numbers too (ratio = last-hour lot-seconds / the average box of
//          its side, pulled 10 min, filled 30 min; LevelLiqLogic.h 1.3.0 Result.all). The column itself draws nothing new. LiqProfile.cpp 1.14.0.
//   1.8.0 (2026-12-16 Rassul 21:41-21:47 CT "arent you going to indicate the liquidity around those levels", "when yo umention the liqudition ,
//          describe its amount , so i know if its alot or a little", "ok.. build", "are you giving .2 ADR allowance for liquidity so it is not
//          exactly at the level"): the 3-minute column posts its big orders resting now per level-strip box (LRA_LQB_) - lsSessionCandles 1.1.0
//          shows them on its Cob levels read (the lots within 0.2 ADR of the level, Light / Moderate / Heavy / Very Heavy). LiqProfile.cpp 1.13.0.
//   1.7.0 (2026-12-16 Rassul 18:12 CT "also on the ltf charts , its getting really messy again when it comes to liquidity , lets go back to pullback ,
//          target (updto 1.68) and levels liquidity. on the ltf.. do you understand . but this time we can include waves that have breakouts even if
//          they are not completed rly, so i know where to enter and exit , and we can have poc for breakout waves also", 20:15 "go"; mockup
//          ltf-liquidity-mockup v1): on the 3-MINUTE chart the column follows Price Wave's newest Rly / Cob OR BO / BD wave (LRA_PBX_, Price Wave
//          2.2.0+; an older Price Wave = LRA_PBA_, the Rly / Cob only) - so a breakout wave gets its pullback rows / LPoc and target rows / TgPoc - and
//          draws only the pullback, target and level rows: the regular rows and the 3-hour rows (1.6.0 / 1.6.1) are off on the 3-minute chart. The
//          3-hour chart's column is unchanged. LiqProfile.cpp 1.12.0.
//   1.6.1 (2026-12-15 Rassul 14:21 "Yes" to "Should the regular liquidity rows be faint green for bids and faint red
//          for offers instead of one grey-violet?"): regular rows coloured by side. LiqProfile.cpp 1.11.1.
//   1.6.0 (2026-12-15 Rassul 08:19 "currently the liquiidity profile only shows certain nodes like pullback and target liquidity, levels liquidity but i
//          want to see other liquidity levels , perhaps in a lighter shade just to know the liquidity at various levels , can you build this out also ?
//          finally i want you to build out the htf liquidity on the ltf which should be blue", 08:20 "show mockup", 08:59 "Yes build"; mockup
//          liquidity-layers-mockup v1.0): the 3-MINUTE column adds REGULAR rows - every other big-order cluster resting now (the level strip's
//          boxes: ES 1 pt, NQ 5, CL 5 c, GC $1, HG / NG 0.005, 6E 0.0002), the 8 biggest on the pane, faint violet-grey, "18 \xB7 12:00 PM", never over
//          another row - and the 3-HOUR rows: the 3-hour column's pullback / target rows in blue behind its own rows ("3H 1.7x", "3H LPoc 2.0x",
//          "3H T 2.9x", the lots inside), off the pane = an arrow row at the column's top / bottom; the 3-hour column posts them (LRA_HTR_, symbol
//          only, re-stamped every 5 s). Without a 3-minute Rly / Cob the level, 3-hour and regular rows still show. Status COLUMN_LAYERS /
//          COLUMN_3H_POST. LiqProfile.cpp 1.11.0, LiqColumnNodes.h 1.3.0.
//   1.5.0 (2026-12-15 Rassul 06:05 "the next thing is to build the liqudity profile for the htf", 06:06 "build , but first show mockup and lets see
//          how we can find liquidity", 06:14 "add the zig zag wave", 07:10 "Full build", "Its own space at the right"; mockup htf-liquidity-mockup.html):
//          ON A 3-HOUR CHART the column takes Price Wave HTF's latest Rly / wave over 3 ATR (Price Wave 1.99.2 posts it), reads 7 days back and, for
//          the minutes its own day files miss, the nightly's full order data (LiqProfile\<root>-<contract>-mbo-<day>.csv, lra.liq_history) and
//          then the 3-minute chart's recording; an order counts in a 3-hour box after 5 min at its price (no 3-minute normals); with no Limit
//          Profile on the chart it asks for its own right margin and draws there (status COLUMN_HTF). The 3-minute charts: unchanged. Engine 1.10.0.
//   1.4.1 (2026-12-13 21:12 CT Rassul "explain the nodes" - ES "P 3.2x" was lettered by a crossing at 8:21 PM, before its 20-lot offer existed at
//          8:47 PM): a box is tested only from when its first big order started counting. LiqProfile.cpp / LiqProfileLogic.h 1.9.1.
//   1.4.0 (2026-12-13 19:22-19:39 CT Rassul "no pullback liquidity is being identified", "also look at the nq target lqiudiity .. i dont see
//          the amount of lots", "wasn't it 30 seconds ?", "go"): a box needs one big order x 30 s of counted lots x seconds (was 2 min - ES
//          15 lots x 77 s and 20 lots x 52 s showed nothing tonight); 19:45 his pick "Peak lots": a box's size = the most lots of big orders resting
//          in it at one time (no longer lots x seconds); the ratio = the box / the bigger of the zone average and the nightly's NORMAL box for
//          that market and session; the biggest box always shown; the LPoc 80% rule; the box rest and the normals in LRA-LiqColumn-<MKT>.csv
//          (MIN_BOX_S* / NORM_PB* / NORM_TG*, lra.liqcol_score 1.2.0); a row whose orders all left says how many lots and how: "40 pulled
//          7:21 PM", "15 filled 7:23 PM", "10F 5P \xB7 7:23 PM", "15 gone 7:23 PM" (traded through, nothing heard). LiqProfile.cpp 1.9.0,
//          LiqProfileLogic.h 1.9.0, LiqColumnNodes.h 1.2.0, LiqColumnLogic.h 1.1.0.
//   1.3.0 (2026-12-12 18:14 CT Rassul "yes" on the TgPoc mockup v1.0 - 17:48 "like the Tlpoc, i want to identify target poc too", 17:58 "TgPoc",
//          18:13 "it looks correct"): the TgPoc = the busiest price in the target liquidity (the highest-ratio shown target box, then its
//          busiest price whose big orders still rest there; frozen with the boxes once the run past the extreme starts) - "TgPoc <px>" in the
//          header next to the LPoc, a violet line from the extreme candle; its history for Price Wave's TgPoc badge (LRA_TGC_, Price Wave
//          1.93.0+) and TG event lines for the nightly (lra.liqcol_score, with the first-shown-box pick as alt). LiqProfile.cpp 1.8.0.
//   1.2.0 (2026-12-11 21:32 CT Rassul "yes", mockup v0.3, add-ons "Feed the Levels Read, Nightly scoring and tuning, Letters on target and
//          level nodes"): ROWS for the pullback, target and level liquidity at their prices (purple / purple / green bids, red offers), each
//          with the lots resting now and since when ("20 � 7:59 PM"; hollow "0 � left 8:40 PM" = gone), during a touch the lots filled /
//          pulled so far (white outline, "20F 5P � 3 left"), after it the letter (A / H / B / P / ?) with the frozen ratio ("A 4.4x", "20F 5P � 8 new");
//          the level strip's engine runs here too (the level rows; LRA_PFQ_ for the Levels Read, no strip drawn); the LPoc history for Price
//          Wave's TLpoc (LRA_LPC_, Price Wave 1.90.0+); event lines for the nightly (lsFlexLevels\LiquidityColumn\*-events.csv). Width 210 px.
//   1.1.0: the column is ON ITS OWN - its own order-by-order feed (DEPTH_BY_ORDER), the same big-order tracker, saved order files
//          (lsFlexLevels\LiqProfile\<root>-<contract>-<spb>-<yyyymmdd>.csv, shared with lsLiqProfile: one writer per file across both),
//          profile, traces and LPoc as lsLiqProfile 1.6.1, for the latest Rly / Cob (Price Wave's, else the latest Block Profile drawing).
//          On the chart only the column, in the slot the Limit Profile (2.94.0+) reserves left of the Options Profile: no boxes on the
//          candles, no level strip. It also publishes the wave for the Levels Read (LRA_PFP_). Crash guard: LiqProfile\_opening-col-*.txt.
//          Status: lsFlexLevels\LiquidityColumn.status-<root>-<spb>.txt.
//   1.0.0 (2026-12-11 19:08 "go", installed 20:20): a reader of lsLiqProfile's record (needed the Liq Profile on the chart) - replaced.
// ADD it to the PRICE pane of a chart with the Limit Profile. One setting: "Show liquidity profile" (off). Never touches orders.
#define LQP_COLUMN 1
#define LQC_HOST_VERSION "1.25.0"   // was "1.24.1"   // was "1.24.0"   // was "1.23.0"   // was "1.22.0"   // was "1.21.0"   // was "1.20.0"   // was "1.19.0"   // was "1.18.2"   // was "1.18.1"   // was "1.17.0"   // was "1.16.0"   // was "1.15.0"   // was "1.14.0"   // was "1.13.0"   // was "1.12.0"
#include "LiqProfile.cpp"
