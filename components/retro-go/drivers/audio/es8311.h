#pragma once

#include "rg_i2c.h"

#define ES8311_ADDR         0x18

// ES8311 registers (from official Espressif es8311_reg.h)
#define ES8311_RESET_REG00              0x00  // reset digital, csm, clock manager etc.
#define ES8311_CLK_MANAGER_REG01        0x01  // select clk src for mclk, enable clock for codec
#define ES8311_CLK_MANAGER_REG02        0x02  // clk divider and clk multiplier
#define ES8311_CLK_MANAGER_REG03        0x03  // adc fsmode and osr
#define ES8311_CLK_MANAGER_REG04        0x04  // dac osr
#define ES8311_CLK_MANAGER_REG05        0x05  // clk divider for adc and dac
#define ES8311_CLK_MANAGER_REG06        0x06  // bclk inverter and divider
#define ES8311_CLK_MANAGER_REG07        0x07  // tri-state, lrck divider
#define ES8311_CLK_MANAGER_REG08        0x08  // lrck divider
#define ES8311_SDPIN_REG09              0x09  // dac serial digital port
#define ES8311_SDPOUT_REG0A             0x0A  // adc serial digital port
#define ES8311_SYSTEM_REG0B             0x0B  // system
#define ES8311_SYSTEM_REG0C             0x0C  // system
#define ES8311_SYSTEM_REG0D             0x0D  // system, power up/down
#define ES8311_SYSTEM_REG0E             0x0E  // system, power up/down
#define ES8311_SYSTEM_REG0F             0x0F  // system, low power
#define ES8311_SYSTEM_REG10             0x10  // system
#define ES8311_SYSTEM_REG11             0x11  // system
#define ES8311_SYSTEM_REG12             0x12  // system, Enable DAC
#define ES8311_SYSTEM_REG13             0x13  // system
#define ES8311_SYSTEM_REG14             0x14  // system, select DMIC, select analog pga gain
#define ES8311_ADC_REG15                0x15  // ADC, adc ramp rate, dmic sense
#define ES8311_ADC_REG16                0x16  // ADC
#define ES8311_ADC_REG17                0x17  // ADC, volume
#define ES8311_ADC_REG18                0x18  // ADC, alc enable and winsize
#define ES8311_ADC_REG19                0x19  // ADC, alc maxlevel
#define ES8311_ADC_REG1A                0x1A  // ADC, alc automute
#define ES8311_ADC_REG1B                0x1B  // ADC, alc automute, adc hpf s1
#define ES8311_ADC_REG1C                0x1C  // ADC, equalizer, hpf s2
#define ES8311_DAC_REG31                0x31  // DAC, mute
#define ES8311_DAC_REG32                0x32  // DAC, volume
#define ES8311_DAC_REG33                0x33  // DAC, offset
#define ES8311_DAC_REG34                0x34  // DAC, drc enable, drc winsize
#define ES8311_DAC_REG35                0x35  // DAC, drc maxlevel, minilevel
#define ES8311_DAC_REG37                0x37  // DAC, ramprate
#define ES8311_GPIO_REG44               0x44  // GPIO, dac2adc for test
#define ES8311_GP_REG45                 0x45  // GP CONTROL
#define ES8311_CHD1_REGFD               0xFD  // CHIP ID1
#define ES8311_CHD2_REGFE               0xFE  // CHIP ID2
#define ES8311_CHVER_REGFF              0xFF  // VERSION

static void es8311_codec_init(void)
{
    rg_i2c_init();

    // --- Three-step reset + power-on (from official Espressif driver) ---
    rg_i2c_write_byte(ES8311_ADDR, ES8311_RESET_REG00, 0x1F);  // Assert reset
    rg_usleep(20000);                                            // Wait 20ms
    rg_i2c_write_byte(ES8311_ADDR, ES8311_RESET_REG00, 0x00);  // De-assert reset
    rg_i2c_write_byte(ES8311_ADDR, ES8311_RESET_REG00, 0x80);  // Power-on command

    // --- Clock configuration ---
    // 0x3F = enable all internal clocks. Bit 7=0 means MCLK from MCLK pin (GPIO 8).
    // If audio is silent after this fix, change to 0xBF to use BCLK pin instead.
    rg_i2c_write_byte(ES8311_ADDR, ES8311_CLK_MANAGER_REG01, 0x3F);
    // NOTE (hardware verification item): REG02-08 clock dividers are left at chip defaults and
    // driver_set_sample_rates() does not reconfigure the codec. Verify on hardware across sample
    // rate changes (e.g. 48kHz game → 44.1kHz game): pitch drift or silence there means the clock
    // manager registers must be recomputed for the new rate in set_sample_rate. Don't change blind.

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
    // DAC_REG32: value = (volume% * 256 / 100) - 1. 75% = 191.
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_REG32, 191);

    // --- Unmute DAC ---
    // DAC_REG31: bits 6,5 = mute. 0x00 = unmuted.
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_REG31, 0x00);

    rg_usleep(50000);

    // Chip ID readback for field diagnostics (a dead I2C bus reads 0x00/0xFF).
    uint8_t id1 = rg_i2c_read_byte(ES8311_ADDR, ES8311_CHD1_REGFD);
    uint8_t id2 = rg_i2c_read_byte(ES8311_ADDR, ES8311_CHD2_REGFE);
    uint8_t ver = rg_i2c_read_byte(ES8311_ADDR, ES8311_CHVER_REGFF);
    if (id1 == 0x00 || id1 == 0xFF)
        RG_LOGW("ES8311 not detected on I2C (FD=%02X FE=%02X FF=%02X)\n", id1, id2, ver);
    else
        RG_LOGI("ES8311 initialized (ID=%02X%02X ver=%02X)\n", id1, id2, ver);
}
