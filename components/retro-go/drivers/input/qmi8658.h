#pragma once

#include "rg_i2c.h"

#define QMI8658_ADDR            RG_GAMEPAD_IMU_I2C_ADDR
#define QMI8658_WHO_AM_I        0x00
#define QMI8658_CTRL1           0x02
#define QMI8658_CTRL2           0x03
#define QMI8658_CTRL3           0x04
#define QMI8658_CTRL7           0x08
#define QMI8658_AX_L            0x35
#define QMI8658_STATUS0         0x2E

#define TILT_DEADZONE           25
#define TILT_THRESHOLD          80

static int16_t qmi8658_acc_x = 0;
static int16_t qmi8658_acc_y = 0;
static int16_t qmi8658_acc_z = 0;
static bool qmi8658_initialized = false;
static int64_t qmi8658_start_time = 0;

static void qmi8658_init(void)
{
    rg_i2c_init();

    int id = rg_i2c_read_byte(QMI8658_ADDR, QMI8658_WHO_AM_I);
    if (id == 0x6B || id == 0x05)
    {
        RG_LOGI("QMI8658 IMU detected (WHO_AM_I=0x%02X).\n", id);
    }
    else
    {
        RG_LOGW("QMI8658 not found (WHO_AM_I=0x%02X).\n", id);
        return;
    }

    rg_i2c_write_byte(QMI8658_ADDR, QMI8658_CTRL7, 0x03);
    rg_i2c_write_byte(QMI8658_ADDR, QMI8658_CTRL1, 0x40);
    rg_i2c_write_byte(QMI8658_ADDR, QMI8658_CTRL2, 0x95);
    rg_i2c_write_byte(QMI8658_ADDR, QMI8658_CTRL3, 0xD5);
    rg_usleep(10000);

    qmi8658_initialized = true;
    qmi8658_start_time = rg_system_timer();
}

static uint32_t qmi8658_read_accel(void)
{
    if (!qmi8658_initialized)
        return 0;

    uint8_t buf[6];
    if (!rg_i2c_read(QMI8658_ADDR, QMI8658_AX_L, buf, 6))
        return 0;

    qmi8658_acc_x = (int16_t)((buf[1] << 8) | buf[0]);
    qmi8658_acc_y = (int16_t)((buf[3] << 8) | buf[2]);
    qmi8658_acc_z = (int16_t)((buf[5] << 8) | buf[4]);

    return 0;
}

static uint32_t qmi8658_read(void)
{
    if (!qmi8658_initialized || !rg_imu_enabled)
        return 0;

    // Suppress IMU input during first 500ms to allow sensor to stabilize
    if (rg_system_timer() - qmi8658_start_time < 500000)
        return 0;

    qmi8658_read_accel();

    uint32_t state = 0;

    int16_t ax = qmi8658_acc_x;
    int16_t ay = qmi8658_acc_y;

    if (abs(ax) < TILT_DEADZONE) ax = 0;
    if (abs(ay) < TILT_DEADZONE) ay = 0;

    if (ay < -TILT_THRESHOLD) state |= RG_KEY_UP;
    if (ay >  TILT_THRESHOLD) state |= RG_KEY_DOWN;
    if (ax < -TILT_THRESHOLD) state |= RG_KEY_LEFT;
    if (ax >  TILT_THRESHOLD) state |= RG_KEY_RIGHT;

    return state;
}
