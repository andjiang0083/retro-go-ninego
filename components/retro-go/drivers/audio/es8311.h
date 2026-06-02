#pragma once

#include "rg_i2c.h"

#define ES8311_ADDR         0x18

// ES8311 registers (relevant subset for DAC-only playback)
#define ES8311_RESET        0x00
#define ES8311_CLOCK_MANAG  0x01
#define ES8311_MASTER_SLAVE 0x02
#define ES8311_GPIO_PIN     0x03
#define ES8311_SDPIN        0x06
#define ES8311_SDOUT        0x07
#define ES8311_SERDATA_CTRL 0x08
#define ES8311_MISC_CTRL    0x09
#define ES8311_DAC_CTRL1    0x0A
#define ES8311_DAC_CTRL2    0x0B
#define ES8311_DAC_CTRL3    0x0C
#define ES8311_DAC_CTRL4    0x0D
#define ES8311_DAC_CTRL5    0x0E
#define ES8311_DAC_CTRL6    0x0F
#define ES8311_DAC_CTRL7    0x10
#define ES8311_DAC_CTRL8    0x11
#define ES8311_DAC_CTRL9    0x12
#define ES8311_DAC_CTRL10   0x13
#define ES8311_DAC_CTRL11   0x14
#define ES8311_DAC_CTRL12   0x15
#define ES8311_DAC_CTRL13   0x16
#define ES8311_DAC_CTRL14   0x17
#define ES8311_DAC_CTRL15   0x18
#define ES8311_DAC_CTRL16   0x19
#define ES8311_DAC_CTRL17   0x1A
#define ES8311_DAC_CTRL18   0x1B
#define ES8311_DAC_CTRL19   0x1C
#define ES8311_DAC_CTRL20   0x1D
#define ES8311_DAC_CTRL21   0x1E

static void es8311_codec_init(void)
{
    rg_i2c_init();

    int id = rg_i2c_read_byte(ES8311_ADDR, ES8311_RESET);
    if (id < 0)
    {
        RG_LOGI("ES8311 not detected - audio may be unavailable.\n");
        return;
    }
    RG_LOGI("ES8311 audio codec detected.\n");

    // Reset
    rg_i2c_write_byte(ES8311_ADDR, ES8311_RESET, 0x10);
    rg_usleep(10000);

    // Clock Manager: MCLK freq divider for 44100Hz sample rate
    // Assuming MCLK = 22.5792MHz (typical for ES8311)
    rg_i2c_write_byte(ES8311_ADDR, ES8311_CLOCK_MANAG, 0x01);

    // Master/Slave: I2S slave, MCLK input
    rg_i2c_write_byte(ES8311_ADDR, ES8311_MASTER_SLAVE, 0x30);

    // GPIO: PA control via GPIO2
    rg_i2c_write_byte(ES8311_ADDR, ES8311_GPIO_PIN, 0x00);

    // SDPIN: I2S 16-bit, standard I2S format
    rg_i2c_write_byte(ES8311_ADDR, ES8311_SDPIN, 0x28);

    // SDOUT: I2S out control
    rg_i2c_write_byte(ES8311_ADDR, ES8311_SDOUT, 0x00);

    // Misc control: MCLK = 256*fs
    rg_i2c_write_byte(ES8311_ADDR, ES8311_MISC_CTRL, 0x00);

    // DAC power up, digital filter enabled
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL1, 0x1B);

    // DAC volume: -6dB to avoid clipping
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL2, 0x10);

    // DAC L/R volume: soft ramp, no mute
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL3, 0x06);

    // DAC soft mute off, DAC L/R selected
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL4, 0x30);

    // Further DAC control registers (set to safe defaults)
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL5, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL6, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL7, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL8, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL9, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL10, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL11, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL12, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL13, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL14, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL15, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL16, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL17, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL18, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL19, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL20, 0x00);
    rg_i2c_write_byte(ES8311_ADDR, ES8311_DAC_CTRL21, 0x00);

    rg_usleep(50000);
    RG_LOGI("ES8311 initialized for DAC playback.\n");
}
