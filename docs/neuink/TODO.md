# Open items

Things deliberately left for later. Each one says when to pick it up.

## Battery statistics

Battery health and usage. The page exists (X4 Pro, 0.3.0); what is left is health and cycles.

- X3: the BQ27220 fuel gauge keeps its own counters. Read CycleCount (0x2A), StateOfHealth (0x2E, percent) and
  FullChargeCapacity (0x12, against DesignCapacity 0x3C) over I2C in `BatteryMonitor`, next to the voltage,
  current and charge reads it already does. Check the register addresses against the datasheet and a real X3
  before relying on them.
- X4 Pro: done in 0.3.0 (graph, runtimes, per-app charge; see Settings > Battery). Charge sessions and estimated full
  cycles from the voltage-based percentage are not counted yet.
- Shared page: show real gauge values where there are any, estimates elsewhere, and say which is which.

## Sleep current of the X4 Pro

About 46 days asleep on 0.4.x took the battery from nearly full to 65 %: roughly 350 uA on average for 1100 mAh. The
front light's pins are held off during sleep since then; whether that was the cause is not measured.

- Compare a week asleep before and after (the Battery page's Last long sleep line), or measure the current at the battery.
- If it is still high: GPIO1, the peripheral rail, is held on through sleep for a fast wake (`startDeepSleep()` in
  `HalPowerManager.cpp`). Turning it off should save more but makes the wake a cold boot, so it would be a setting.

## Lexend Deca UI font and Vega greeting (experimental)

The menu font is Lexend Deca now, and the Vega Home greeting is set in Bitter. Both shipped in 0.4.0 without
measurements: nobody has measured their performance or RAM cost on a device yet.

- UI font: each face carries Hebrew, Arabic and IPA fallbacks, so the headers are larger than Inter's. Compare flash use,
  first-draw time and heap on the X4 Pro with the previous Inter build. The 8 px face is the one to check for legibility.
- Greeting: on scalable builds it opens one face, Bitter Bold at 22 pt (`scalableBuiltinDisplayFontId`). The whole
  family it loaded before took so much of the shared font arena that SD-card reader fonts failed to load. Check on
  a device that an installed font loads with the greeting on; if not, set the greeting in the largest built-in UI
  size instead (`greetingFontId()` in `VegaTheme.cpp`).
- If either is not worth it, `git revert` of the commit "Lexend Deca UI font, taller header status row, Vega greeting"
  brings back Inter (the Inter source fonts are still in `lib/EpdFont/builtinFonts/source/Inter`).
