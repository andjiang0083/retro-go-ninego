// Target definition
#define RG_TARGET_NAME             "ESP32-S3-TOUCH-LCD-1.54"

// ============================================================================
// Storage (SDMMC 1-bit — board uses GPIO matrix routing on Slot 0)
#define RG_STORAGE_ROOT             "/sd"
#define RG_STORAGE_SDMMC_HOST       SDMMC_HOST_SLOT_0
#define RG_STORAGE_SDMMC_SPEED      SDMMC_FREQ_DEFAULT

// SDMMC GPIO pins (1-bit mode: CLK=16, CMD=15, D0=17)
#define RG_GPIO_SDSPI_CLK           GPIO_NUM_16
#define RG_GPIO_SDSPI_CMD           GPIO_NUM_15
#define RG_GPIO_SDSPI_D0            GPIO_NUM_17

// SD Card (SDSPI) — these are NOT needed when using SDMMC
// #define RG_GPIO_SDSPI_MISO          GPIO_NUM_?
// #define RG_GPIO_SDSPI_MOSI          GPIO_NUM_?
// #define RG_GPIO_SDSPI_CS            GPIO_NUM_?

// ============================================================================
// Audio
// ============================================================================
#define RG_AUDIO_USE_INT_DAC        0
#define RG_AUDIO_USE_EXT_DAC        1
#define RG_AUDIO_USE_ES8311         1

// ============================================================================
// Video
#define RG_SCREEN_DRIVER            0   // 0 = ILI9341/ST7789 (architecture, ST77916 init via RG_SCREEN_INIT)
#define RG_SCREEN_HOST              SPI2_HOST
#define RG_SCREEN_SPEED             SPI_MASTER_FREQ_40M
#define RG_SCREEN_BACKLIGHT         1
#define RG_SCREEN_WIDTH             240
#define RG_SCREEN_HEIGHT            240
#define RG_SCREEN_ROTATE            0
#define RG_SCREEN_VISIBLE_AREA      {0, 0, 0, 0}
#define RG_SCREEN_SAFE_AREA         {0, 0, 0, 0}

// ST77916 minimal init — the long sequence from Arduino driver caused SPI overflow
#define RG_SCREEN_INIT()                                                                                                        \
    /* MADCTL: set RGB order */                                                                                                 \
    ILI9341_CMD(0x36, 0x00);                                                                                                    \
    /* Inversion ON */                                                                                                         \
    ILI9341_CMD(0x21);                                                                                                          \
    /* Column/row range 240x240 */                                                                                              \
    ILI9341_CMD(0x2A, 0x00, 0x00, 0x00, 0xEF);                                                                                 \
    ILI9341_CMD(0x2B, 0x00, 0x00, 0x00, 0xEF);

// ============================================================================
// Physical Buttons (GPIO)
#define RG_GAMEPAD_GPIO_MAP {\
    {RG_KEY_OPTION, .num = GPIO_NUM_0,  .pullup = 1, .level = 0},\
    {RG_KEY_MENU,   .num = GPIO_NUM_5,  .pullup = 1, .level = 0},\
    {RG_KEY_X,      .num = GPIO_NUM_4,  .pullup = 1, .level = 0},\
}

// Recovery: only physical OPTION (BOOT) button triggers recovery
#define RG_RECOVERY_BTN             RG_KEY_OPTION

// ============================================================================
// Touch Input (CST816S) — 9-grid mapping
// ============================================================================
#define RG_GAMEPAD_TOUCH_CST816S    1
#define RG_GAMEPAD_TOUCH_I2C_ADDR   0x15

// ============================================================================
// IMU Input (QMI8658) — tilt to direction
// ============================================================================
#define RG_GAMEPAD_IMU_QMI8658      1
#define RG_GAMEPAD_IMU_I2C_ADDR     0x6B

// ============================================================================
// Battery
#define RG_BATTERY_DRIVER           1
#define RG_BATTERY_ADC_UNIT         ADC_UNIT_1
#define RG_BATTERY_ADC_CHANNEL      ADC_CHANNEL_0
// Voltage divider: ADC = Batt/3 (2M+1M resistor divider)
// raw = esp_adc_cal_raw_to_voltage() in mV
#define RG_BATTERY_CALC_PERCENT(raw) (((raw) * 3.f - 3500.f) / (4200.f - 3500.f) * 100.f)
#define RG_BATTERY_CALC_VOLTAGE(raw) ((raw) * 3.f * 0.001f)
#define RG_BATTERY_CHARGING_PIN     GPIO_NUM_3

// ============================================================================
// I2C Bus (shared: CST816S touch + QMI8658 IMU + ES8311 audio codec)
// ============================================================================
#define RG_GPIO_I2C_SCL             GPIO_NUM_41
#define RG_GPIO_I2C_SDA             GPIO_NUM_42

// ============================================================================
// SPI Display Pins (ST77916 via SPI2_HOST)
// ============================================================================
#define RG_GPIO_LCD_MISO            GPIO_NUM_NC
#define RG_GPIO_LCD_MOSI            GPIO_NUM_39
#define RG_GPIO_LCD_CLK             GPIO_NUM_38
#define RG_GPIO_LCD_CS              GPIO_NUM_21
#define RG_GPIO_LCD_DC              GPIO_NUM_45
#define RG_GPIO_LCD_RST             GPIO_NUM_40
#define RG_GPIO_LCD_BCKL            GPIO_NUM_46

// ============================================================================
// SD Card (SDSPI) — Pins TBD
// ============================================================================
// #define RG_GPIO_SDSPI_MISO          GPIO_NUM_?
// #define RG_GPIO_SDSPI_MOSI          GPIO_NUM_?
// #define RG_GPIO_SDSPI_CLK           GPIO_NUM_?
// #define RG_GPIO_SDSPI_CS            GPIO_NUM_?

// ============================================================================
// External I2S Audio (ES8311 codec)
// ============================================================================
#define RG_GPIO_SND_MCLK            8    // ES8311 requires MCLK
#define RG_GPIO_SND_I2S_BCK         9
#define RG_GPIO_SND_I2S_WS          10
#define RG_GPIO_SND_I2S_DATA        12
#define RG_GPIO_SND_AMP_ENABLE      7    // PA control (RetroGo built-in support)

// ============================================================================
// Battery management
#define RG_CUSTOM_PLATFORM_INIT()   \
    gpio_set_direction(GPIO_NUM_2, GPIO_MODE_OUTPUT); \
    gpio_set_level(GPIO_NUM_2, 1);                    \
    gpio_set_direction(GPIO_NUM_3, GPIO_MODE_INPUT);  \
    gpio_set_pull_mode(GPIO_NUM_3, GPIO_PULLUP_ONLY)

#define RG_CUSTOM_PLATFORM_DEINIT() \
    gpio_set_level(GPIO_NUM_2, 0)

// Status LED (optional, not used on this board)
// #define RG_GPIO_LED                 GPIO_NUM_NC
