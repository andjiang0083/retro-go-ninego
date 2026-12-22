# NineGo board-port fork

Firmware source for **NineGo** (九宫格), a pocket retro-gaming handheld built
on the [Waveshare ESP32-S3-Touch-LCD-1.54](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.54).

- Product repo, docs & releases: <https://github.com/andjiang0083/NineGo>
- Upstream: <https://github.com/ducalex/retro-go> (configured as remote `upstream`)
- Build target: `esp32-s3-touch-lcd-1.54` — ESP32-S3, 240×240 square SPI LCD,
  CST816S nine-grid touch, ES8311 I2S audio + amp, battery ADC + charge detect
- Toolchain: ESP-IDF **v5.5** (v5.5.2 verified; v6.x does not configure this tree)

```bash
. "$IDF_PATH/export.sh"
python3 rg_tool.py --target esp32-s3-touch-lcd-1.54 build-img
```

## Local delta vs upstream

Board port plus a full code-review fix pass (P0–P3); see the product repo's
`doc/` for the feasibility study and the review/fix log:

- Launcher control scheme for the nine-grid touch pad + physical keys
  (BOOT=MENU, PLUS=OPTION with 3 s power-off, PWR sleep)
- PWR/GPIO5 configured as input with pull-up — the pin was polled raw while
  left floating, which could false-trigger sleep
- Chinese-first localization fixes (language labels, CJK font coverage tooling:
  `tools/gen_arial_font.py`, `tools/check_font_coverage.py`)
- Battery reporting cleanup (single source of truth, no 2 s log spam)
- ES8311 chip-ID readback logging for bring-up diagnostics
- FLASHMODE pinned to the device-verified value (see target sdkconfig comments)

License: GPL-2.0, same as upstream (see `COPYING`).
