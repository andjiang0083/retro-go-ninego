# Task 1 — Fix ES8311 Register Map and Init Sequence

## Target
Replace the broken `es8311.h` with a correct implementation so the ES8311 audio codec on the ESP32-S3-Touch-LCD-1.54 board initializes properly and outputs audio.

## Root cause
The current `drivers/audio/es8311.h` uses incorrect register addresses starting at 0x02. The register map is shifted. The init sequence also misses the proper reset/power-on sequence and doesn't power up the DAC or unmute.

## Files to modify

### File: `components/retro-go/drivers/audio/es8311.h`

**Action:** Replace ALL content with a correct implementation.

The new file must keep the same `#pragma once` + `#include "rg_i2c.h"` + `#define ES8311_ADDR 0x18` + the static `es8311_codec_init(void)` function pattern so the caller in `i2s.c` doesn't need changes.

**New register defines** (replacing all the old ones at 0x00-0x1E):

```c
#define ES8311_RESET_REG00              0x00
#define ES8311_CLK_MANAGER_REG01        0x01
#define ES8311_CLK_MANAGER_REG02        0x02
#define ES8311_CLK_MANAGER_REG03        0x03
#define ES8311_CLK_MANAGER_REG04        0x04
#define ES8311_CLK_MANAGER_REG05        0x05
#define ES8311_CLK_MANAGER_REG06        0x06
#define ES8311_CLK_MANAGER_REG07        0x07
#define ES8311_CLK_MANAGER_REG08        0x08
#define ES8311_SDPIN_REG09              0x09
#define ES8311_SDPOUT_REG0A             0x0A
#define ES8311_SYSTEM_REG0B             0x0B
#define ES8311_SYSTEM_REG0C             0x0C
#define ES8311_SYSTEM_REG0D             0x0D
#define ES8311_SYSTEM_REG0E             0x0E
#define ES8311_SYSTEM_REG0F             0x0F
#define ES8311_SYSTEM_REG10             0x10
#define ES8311_SYSTEM_REG11             0x11
#define ES8311_SYSTEM_REG12             0x12
#define ES8311_SYSTEM_REG13             0x13
#define ES8311_SYSTEM_REG14             0x14
#define ES8311_ADC_REG15                0x15
#define ES8311_ADC_REG16                0x16
#define ES8311_ADC_REG17                0x17
#define ES8311_ADC_REG18                0x18
#define ES8311_ADC_REG19                0x19
#define ES8311_ADC_REG1A                0x1A
#define ES8311_ADC_REG1B                0x1B
#define ES8311_ADC_REG1C                0x1C
#define ES8311_DAC_REG31                0x31
#define ES8311_DAC_REG32                0x32
#define ES8311_DAC_REG33                0x33
#define ES8311_DAC_REG34                0x34
#define ES8311_DAC_REG35                0x35
#define ES8311_DAC_REG37                0x37
#define ES8311_GPIO_REG44               0x44
#define ES8311_GP_REG45                 0x45
#define ES8311_CHD1_REGFD               0xFD
#define ES8311_CHD2_REGFE               0xFE
#define ES8311_CHVER_REGFF              0xFF
```

**New init function body** (replacing the current `es8311_codec_init(void)`):

```c
static void es8311_codec_init(void)
{
    rg_i2c_init();

    // Read chip ID (not critical, just for debug)
    // int id = rg_i2c_read_byte(ES8311_ADDR, ES8311_CHD1_REGFD);
    // RG_LOGI("ES8311 chip ID: 0x%02X\n", id);

    // --- Three-step reset + power-on (from official Espressif driver) ---
    rg_i2c_write_byte(ES8311_ADDR, ES8311_RESET_REG00, 0x1F);  // Assert reset
    rg_usleep(20000);                                            // Wait 20ms
    rg_i2c_write_byte(ES8311_ADDR, ES8311_RESET_REG00, 0x00);  // De-assert reset
    rg_i2c_write_byte(ES8311_ADDR, ES8311_RESET_REG00, 0x80);  // Power-on command

    // --- Clock configuration ---
    // 0x3F = enable all internal clocks. Bit 7=0 means MCLK from MCLK pin (GPIO 8).
    // If audio is silent, try setting bit 7 (add 0x80) to use BCLK pin instead.
    rg_i2c_write_byte(ES8311_ADDR, ES8311_CLK_MANAGER_REG01, 0x3F);

    // --- Serial port format: I2S 16-bit, slave mode ---
    // SDPIN reg09: bits[5:2] = 0b11 << 2 = 0x0C (16-bit resolution)
    rg_i2c_write_byte(ES8311_ADDR, ES8311_SDPIN_REG09, 0x0C);
    // SDPOUT reg0A: same 16-bit resolution
    rg_i2c_write_byte(ES8311_ADDR, ES8311_SDPOUT_REG0A, 0x0C);

    // --- Power up analog circuitry ---
    rg_i2c_write_byte(ES8311_ADDR, ES8311_SYSTEM_REG0D, 0x01);  // Power up analog
    rg_i2c_write_byte(ES8311_ADDR, ES8311_SYSTEM_REG0E, 0x02);  // Enable ADC PGA + ADC modulator

    // --- Power up DAC and enable headphone drive ---
    rg_i2c_write_byte(ES8311_ADDR, ES8311_SYSTEM_REG12, 0x00);  // Power up DAC
    rg_i2c_write_byte(ES8311_ADDR, ES8311_SYSTEM_REG13, 0x10);  // Enable HP drive output

    // --- Bypass equalizers (keep signal path clean) ---
    rg_i2c_write_byte(ES8311_ADDR, ES8311_ADC_REG1C, 0x6A);     // Bypass ADC equalizer, DC offset cancel
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_REG37, 0x08);     // Bypass DAC equalizer

    // --- Volume control ---
    // DAC_REG32: value = (volume% * 256 / 100) - 1. 75% → ~191.
    // This gives -6dB headroom to avoid clipping on game audio.
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_REG32, 191);

    // --- Unmute DAC ---
    // DAC_REG31: bits 6,5 = mute. 0x00 = unmuted.
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_REG31, 0x00);

    rg_usleep(50000);
    RG_LOGI("ES8311 initialized (correct register map).\n");
}
```

**Remove all the old register defines** (ES8311_RESET through ES8311_DAC_CTRL21) and the old init body.

## What NOT to modify
- Do NOT touch any other file
- Do NOT change i2s.c, rg_audio.c, rg_audio.h, config.h, or any sdkconfig
- Keep the `rg_i2c_init()` call at the start (it's a no-op if already initialized)

## Verification
Build must succeed. Run:
```bash
cd /Users/jiangweizhong/Desktop/gameboymini/retro-go
export IDF_TARGET=esp32s3
export SDKCONFIG_DEFAULTS=$(pwd)/components/retro-go/targets/esp32-s3-touch-lcd-1.54/sdkconfig
idf.py -DRG_PROJECT_APP=launcher -DRG_PROJECT_VER=test -DRG_BUILD_TARGET=RG_TARGET_ESP32_S3_TOUCH_LCD_1_54 app 2>&1 | tail -20
```
Expected: build succeeds, no errors.

## Notes
- Use Python `str.replace()` with unique anchor strings for file editing, NOT sed (macOS sed syntax differs from GNU sed)
- The register map must EXACTLY match official Espressif es8311_reg.h — do not invent or guess register addresses
- After editing, verify the file reads correctly with `wc -l` and `head -10` and `tail -10`
