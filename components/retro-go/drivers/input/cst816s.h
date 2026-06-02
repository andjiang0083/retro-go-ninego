#pragma once

#include "rg_i2c.h"

#define CST816S_ADDR        0x15
#define CST8xx_REG_STATUS           0x00
#define CST8xx_REG_XPOS_HIGH        0x03
#define CST8xx_REG_XPOS_LOW         0x04
#define CST8xx_REG_YPOS_HIGH        0x05
#define CST8xx_REG_YPOS_LOW         0x06
#define CST8xx_REG_CHIP_ID          0xA7
#define CST8xx_REG_DIS_AUTOSLEEP    0xFE

#define ZONE_SIZE           80    // 240/3 = 80px per zone

// 9-grid mapping: [row][col]
//   [0][0]=SELECT  [0][1]=UP    [0][2]=A
//   [1][0]=LEFT    [1][1]=NONE  [1][2]=RIGHT
//   [2][0]=START   [2][1]=DOWN  [2][2]=B
static const uint32_t cst816s_zone_map[3][3] = {
    {RG_KEY_SELECT, RG_KEY_UP,    RG_KEY_A},
    {RG_KEY_LEFT,   RG_KEY_NONE,  RG_KEY_RIGHT},
    {RG_KEY_START,  RG_KEY_DOWN,  RG_KEY_B},
};

static bool cst816s_touched = false;
static int cst816s_touch_x = -1;
static int cst816s_touch_y = -1;
static int64_t cst816s_start_time = 0;

static void cst816s_init(void)
{
    rg_i2c_init();

    // Hardware reset via RST pin (GPIO 47)
    gpio_set_direction(GPIO_NUM_47, GPIO_MODE_OUTPUT);
    gpio_set_level(GPIO_NUM_47, 0);
    rg_usleep(10000);
    gpio_set_level(GPIO_NUM_47, 1);
    rg_usleep(50000);

    // Read chip ID (register 0xA7)
    int id = rg_i2c_read_byte(CST816S_ADDR, CST8xx_REG_CHIP_ID);
    if (id == 0xB4 || id == 0xB5 || id == 0xB6 || id == 0xB7)
        RG_LOGI("CST816S touch detected (chip=0x%02X).\n", id);
    else
        RG_LOGW("CST816S not found (chip=0x%02X).\n", id);

    // Disable auto-sleep
    rg_i2c_write_byte(CST816S_ADDR, CST8xx_REG_DIS_AUTOSLEEP, 0x01);
    rg_usleep(1000);

    cst816s_start_time = rg_system_timer();
}

static uint32_t cst816s_read(void)
{
    // Suppress touch during first 500ms to avoid stale boot-time touch data
    if (rg_system_timer() - cst816s_start_time < 500000)
        return 0;

    uint8_t buf[13];
    uint32_t buttons = 0;

    // Read 13 bytes from status register (0x00)
    // Byte 0: status, Byte 1: ?, Byte 2: touch count (lower nibble)
    // Byte 3: X high, Byte 4: X low, Byte 5: Y high, Byte 6: Y low
    if (!rg_i2c_read(CST816S_ADDR, CST8xx_REG_STATUS, buf, 13))
    {
        cst816s_touched = false;
        return 0;
    }

    int points = buf[2] & 0x0F;
    if (points == 0 || buf[2] == 0xFF)
    {
        cst816s_touched = false;
        return 0;
    }

    int x = ((buf[CST8xx_REG_XPOS_HIGH] & 0x0F) << 8) | buf[CST8xx_REG_XPOS_LOW];
    int y = ((buf[CST8xx_REG_YPOS_HIGH] & 0x0F) << 8) | buf[CST8xx_REG_YPOS_LOW];

    // Clamp to screen bounds
    if (x >= 240) x = 239;
    if (y >= 240) y = 239;

    cst816s_touched = true;
    cst816s_touch_x = x;
    cst816s_touch_y = y;

    int col = x / ZONE_SIZE;
    int row = y / ZONE_SIZE;

    buttons = cst816s_zone_map[row][col];
    return buttons;
}
