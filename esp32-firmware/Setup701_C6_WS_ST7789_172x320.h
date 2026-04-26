// TFT_eSPI User Setup for Waveshare ESP32-C6 1.47" Display
// ST7789V2 172x320 LCD

#define USER_SETUP_ID 701

#define ST7789_DRIVER
#define TFT_WIDTH  172
#define TFT_HEIGHT 320

// ESP32-C6 Waveshare pinout
#define TFT_CS    14
#define TFT_DC    15
#define TFT_RST   21
#define TFT_MOSI  6
#define TFT_SCLK  2
#define TFT_BL    22

#define TFT_BACKLIGHT_ON HIGH

#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF

#define SMOOTH_FONT

#define SPI_FREQUENCY       40000000
#define SPI_READ_FREQUENCY  20000000
#define SPI_TOUCH_FREQUENCY 2500000

// Color order
#define TFT_RGB_ORDER TFT_RGB
#define TFT_INVERSION_ON
