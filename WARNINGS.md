# Before you flash

**Use this at your own risk.** It is a hobby project, not made, approved, or
supported by Uniden. Modifying firmware can make a detector unusable if something
goes wrong.

- **Your detector must be on Uniden firmware 1.53.** The generator checks that the
  file you load is genuine 1.53 and refuses anything else. If your detector is on a
  different version, update/downgrade to 1.53 through Uniden's own tools first.
- **Keep your original stock `.bin`.** It is your way back. Download 1.53 from
  Uniden and save it somewhere safe before you start.
- **Version only goes up.** Uniden's updater accepts a file only if its version is
  higher than what's installed. Set a higher number each time (max 1023). If you
  reach the ceiling, use your recovery/force path.
- **Settings profiles (e.g. Vortex) overwrite your preferences** — including time
  zone / DST, which will make the clock read wrong until you set it again. That is
  the settings profile, not the theme.
- **This does not touch the bootloader.** A bad theme flash shows a wrong screen or
  fails to boot the UI; it does not brick the device at the bootloader level, so a
  known-good re-flash recovers it.

If a build misbehaves, re-flash a known-good one at a higher version, or restore
stock. Report what you saw so it can be fixed.
