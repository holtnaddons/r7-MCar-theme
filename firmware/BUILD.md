# Building the STUI M4 theme

This documents the STUI (STM32 image) side of the theme — the part that hooks the
stock R7 UI. The ui_nu painter is built on the SHIMRADAR JET base; see that repo.

## Container format

The R7 update file holds the images in a container encoded with a per-4-byte-group
2-bit-slice transform plus an added key (**key 182**). `decode`/`encode` round-trip
exactly. The STUI container lives at file offset `0x28aa65`, length `0x31000`
(200704 B). Decoding it gives the raw STM32 image at physical base **`0x08008000`**
(a 32 KB bootloader sits below `0x08000000`; getting this base right is essential —
reset handler bytes only line up at `0x08008000`).

## Layout

- LCD: SSD1351 176×60 RGB565, per-row addressing. Command port `0x60000000`, data
  port **`0x60010000`** (STUI uses the A16-select data port, not ui_nu's).
- Theme is packed into two reclaimed font/data regions:
  `.theme1` @ `0x0802c1fc` (fonts), `.theme2` @ `0x08030d80` (code + data) — see
  `build/l_split.ld`. A 4-byte **live gap at `0x8030d7c`** must not be overwritten;
  `.theme1` ends exactly at it.

## Pipeline (`build/build_final.py`)

1. Base = a working full container (carries the ui_nu theme).
2. Compile `theme/shark_stui.c` (clang thumbv7em, -Oz), link with `l_split.ld`,
   extract `.theme1`/`.theme2`.
3. Patch a decoded stock STUI image:
   - place the two theme segments;
   - apply the hook manifest **except `my_state`** (19 hooks) — recomputing each
     branch (BL or B.W per the manifest) to the current ELF symbol. Do **not** reuse
     the manifest's stored `patched` bytes; symbol addresses shift per build.
   - apply the 11 cuts (`manifests/compact_cut_manifest.json`, by file offset);
   - apply the 6 LCD-gate redirects — **compute** `br(site, lcd_x/lcd_y/lcd_px, B.W)`;
     do **not** use the manifest's fixed `replacement` bytes (they target an old
     layout and will point into unmapped memory → black screen);
   - set the STUI internal version at decoded `0x400`.
4. `encode(182)` back into the container; set the STUI footer (`0x2bba65`) and ui_nu
   footer (`0x2fa18`); bump the ui_nu internal version. Version word = `0x1C00 | ver`
   (10-bit, max 1023); set all four slots the same.

**Validation rule:** rebuild the known-good base from its own source at its own
version and confirm the output is byte-identical before trusting a changed build.

## Boot: car instead of band self-test

The stock self-test must run to completion (its body is essential to boot — hooking
or replacing its entry bricks). To hide the band screens, patch the self-test's own
**call sites**, not the drawing functions: NOP (`aff30080`) its band-draw calls
(`bl` to the alert entry) and its beep calls; redirect one boot call into a theme
trampoline that calls the original then releases the theme-gate bit on GPS. Routing
the suppression through the theme's alert path instead leaves alert-state side
effects that destabilize the home — patch the call sites.

## Manifests

- `manifests/hook_manifest.json` — hook sites (old-base), symbol, kind, original bytes.
- `manifests/compact_cut_manifest.json` — dead-code cuts freeing reclaim space.
- `manifests/lcd_gate_manifest.json` — the 6 LCD primitive redirects.
- `manifests/physical_base_audit.json` — the base-`0x08008000` verification.
