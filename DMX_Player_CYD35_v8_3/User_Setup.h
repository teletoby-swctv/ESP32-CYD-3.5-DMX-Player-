#define USER_SETUP_INFO "CYD 2USB ILI9341"

// ── Treiber ───────────────────────────────────────────
#define ST7796_DRIVER
//#define TFT_INVERSION_ON

// ── Auflösung ─────────────────────────────────────────
#define TFT_WIDTH  320
#define TFT_HEIGHT 480

// ── Display SPI Pins (Config 1) ───────────────────────
#define TFT_MISO 12
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST  -1
#define TFT_BL   27

#define TFT_BACKLIGHT_ON HIGH

// ── Touch Pin ─────────────────────────────────────────
#define TOUCH_CS 33

// ── Fonts ─────────────────────────────────────────────
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF
#define SMOOTH_FONT

// ── SPI Frequenzen ────────────────────────────────────
#define SPI_FREQUENCY        40000000
#define SPI_READ_FREQUENCY   20000000
#define SPI_TOUCH_FREQUENCY   2500000