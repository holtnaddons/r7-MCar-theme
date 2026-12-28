# R7 M4 Theme

A clean, minimal **“M4” HUD** for the **Uniden R7** radar detector. Speed, time,
mode and a tidy rounded alert card on the home screen, with an M4 car that fades
into the home when GPS locks.

This is a hobby project. It is **not** made, approved, or supported by Uniden. It
builds on the open-source [SHIMRADAR JET](https://github.com/shimbimmy/uniden-r7-jet-firmware)
firmware work (MIT) — the code that talks to Uniden's own routines is reused from
there; the painter, layout, and the M4 look are new. The “M” stripes and the M4
badge are a generic design cue and are not affiliated with BMW.

## Generate your own firmware

Open **[the generator](installer/)** (GitHub Pages: `https://<you>.github.io/<repo>/installer/`).

1. Load your own copy of Uniden's R7 firmware **1.53** (`.bin`). Download it from
   Uniden — it is **not** distributed here. The file never leaves your browser;
   everything runs locally.
2. Pick a boot style:
   - **M4 Ignition** — the car fades into the home on GPS lock; band self-test
     screens are hidden and boot is silent.
   - **Classic** — the original build; the band self-test shows on boot, then the
     M4 home.
3. Set a **version** higher than what's on your detector now (max 1023) and
   download the flashable `.bin`.

Flash it with Uniden's updater. The updater only accepts a file whose version is
**higher** than the one currently installed — that's why you set the version.

## How it works

The R7 update file holds two code images in a simple container format (a 2-bit
slice transform plus an added key, key 182). This theme patches both:

- **ui_nu** image — the home/alert painter (the M4 look), built on the JET base.
- **STUI** (STM32) image — hooks into the stock UI at the correct physical base
  (`0x08008000`), with the theme packed into two reclaimed font/data regions and
  the stock LCD primitives redirected to the theme's own 176×60 SSD1351 writer.

The generator ships the theme as a binary patch against stock 1.53 and applies it
in-browser, then stamps the version fields. See [`firmware/`](firmware/) for the
source and the exact build pipeline.

## Recovery

Keep your original stock `.bin`. If a flash ever looks wrong, generate a
**Classic** build at a higher version and re-flash, or restore stock through your
recovery path. The theme never touches the bootloader.

## Credits

- [SHIMRADAR JET](https://github.com/shimbimmy/uniden-r7-jet-firmware) — the
  container format work and the Uniden-facing glue (MIT).
- M4 theme, STUI port, and this generator — this repo.

See [WARNINGS.md](WARNINGS.md) before flashing and [LICENSE](LICENSE) for terms.
