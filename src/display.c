#include "display.h"

#include <stddef.h>

#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"
#include "pins.h"

// SPI mode for ILI9341 on this module:
// CPOL=0, CPHA=0 (SPI mode 0). The MSP2202 datasheet indicates SPI0 timing.
// Start conservative (e.g. 20 MHz). Raise later only after stable bring-up.
#define ILI9341_SPI_BAUD_HZ 20000000u

#define ILI9341_CMD_SWRESET 0x01
#define ILI9341_CMD_SLPOUT 0x11
#define ILI9341_CMD_DISPOFF 0x28
#define ILI9341_CMD_DISPON 0x29
#define ILI9341_CMD_CASET 0x2A
#define ILI9341_CMD_PASET 0x2B
#define ILI9341_CMD_RAMWR 0x2C
#define ILI9341_CMD_MADCTL 0x36
#define ILI9341_CMD_PIXFMT 0x3A
#define ILI9341_CMD_FRMCTR1 0xB1
#define ILI9341_CMD_DFUNCTR 0xB6
#define ILI9341_CMD_PWCTR1 0xC0
#define ILI9341_CMD_PWCTR2 0xC1
#define ILI9341_CMD_VMCTR1 0xC5
#define ILI9341_CMD_VMCTR2 0xC7
#define ILI9341_CMD_GMCTRP1 0xE0
#define ILI9341_CMD_GMCTRN1 0xE1

#define MADCTL_MY 0x80
#define MADCTL_MX 0x40
#define MADCTL_MV 0x20
#define MADCTL_BGR 0x08

static inline void cs_select(void) { gpio_put(TFT_PIN_CS, 0); }
static inline void cs_deselect(void) { gpio_put(TFT_PIN_CS, 1); }
static inline void dc_command(void) { gpio_put(TFT_PIN_DC, 0); }
static inline void dc_data(void) { gpio_put(TFT_PIN_DC, 1); }

static void write_bytes(const uint8_t *data, size_t len) {
    if (len == 0u) {
        return;
    }
    spi_write_blocking(TFT_SPI_PORT, data, len);
}

static void write_command(uint8_t cmd) {
    cs_select();
    dc_command();
    write_bytes(&cmd, 1u);
    cs_deselect();
}

static void write_data(const uint8_t *data, size_t len) {
    cs_select();
    dc_data();
    write_bytes(data, len);
    cs_deselect();
}

static void write_data_u8(uint8_t data) { write_data(&data, 1u); }

static void hardware_reset(void) {
    // Reset timing matters. Too-short reset pulses are a common cause of white screen.
    gpio_put(TFT_PIN_RST, 1);
    sleep_ms(5);
    gpio_put(TFT_PIN_RST, 0);
    sleep_ms(20);
    gpio_put(TFT_PIN_RST, 1);
    sleep_ms(150);
}

static void set_address_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    uint8_t buf[4];

    write_command(ILI9341_CMD_CASET);
    buf[0] = (uint8_t)(x0 >> 8);
    buf[1] = (uint8_t)(x0 & 0xFF);
    buf[2] = (uint8_t)(x1 >> 8);
    buf[3] = (uint8_t)(x1 & 0xFF);
    write_data(buf, sizeof(buf));

    write_command(ILI9341_CMD_PASET);
    buf[0] = (uint8_t)(y0 >> 8);
    buf[1] = (uint8_t)(y0 & 0xFF);
    buf[2] = (uint8_t)(y1 >> 8);
    buf[3] = (uint8_t)(y1 & 0xFF);
    write_data(buf, sizeof(buf));

    write_command(ILI9341_CMD_RAMWR);
}

static const uint8_t *glyph_5x7(char c) {
    // Columns, LSB at top row. Minimal set for menu text.
    static const uint8_t space[5] = {0x00, 0x00, 0x00, 0x00, 0x00};
    static const uint8_t dash[5] = {0x08, 0x08, 0x08, 0x08, 0x08};
    static const uint8_t A[5] = {0x7E, 0x11, 0x11, 0x11, 0x7E};
    static const uint8_t B[5] = {0x7F, 0x49, 0x49, 0x49, 0x36};
    static const uint8_t D[5] = {0x7F, 0x41, 0x41, 0x22, 0x1C};
    static const uint8_t E[5] = {0x7F, 0x49, 0x49, 0x49, 0x41};
    static const uint8_t F[5] = {0x7F, 0x09, 0x09, 0x09, 0x01};
    static const uint8_t G[5] = {0x3E, 0x41, 0x49, 0x49, 0x7A};
    static const uint8_t I[5] = {0x00, 0x41, 0x7F, 0x41, 0x00};
    static const uint8_t L[5] = {0x7F, 0x40, 0x40, 0x40, 0x40};
    static const uint8_t M[5] = {0x7F, 0x02, 0x04, 0x02, 0x7F};
    static const uint8_t N[5] = {0x7F, 0x02, 0x04, 0x08, 0x7F};
    static const uint8_t O[5] = {0x3E, 0x41, 0x41, 0x41, 0x3E};
    static const uint8_t P[5] = {0x7F, 0x09, 0x09, 0x09, 0x06};
    static const uint8_t R[5] = {0x7F, 0x09, 0x19, 0x29, 0x46};
    static const uint8_t S[5] = {0x26, 0x49, 0x49, 0x49, 0x32};
    static const uint8_t T[5] = {0x01, 0x01, 0x7F, 0x01, 0x01};
    static const uint8_t U[5] = {0x3F, 0x40, 0x40, 0x40, 0x3F};
    static const uint8_t Y[5] = {0x03, 0x04, 0x78, 0x04, 0x03};

    switch (c) {
        case 'A': return A;
        case 'B': return B;
        case 'D': return D;
        case 'E': return E;
        case 'F': return F;
        case 'G': return G;
        case 'I': return I;
        case 'L': return L;
        case 'M': return M;
        case 'N': return N;
        case 'O': return O;
        case 'P': return P;
        case 'R': return R;
        case 'S': return S;
        case 'T': return T;
        case 'U': return U;
        case 'Y': return Y;
        case '-': return dash;
        case ' ': return space;
        default: return space;
    }
}

void display_init(void) {
    spi_init(TFT_SPI_PORT, ILI9341_SPI_BAUD_HZ);
    spi_set_format(TFT_SPI_PORT, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    gpio_set_function(TFT_PIN_SCK, GPIO_FUNC_SPI);
    gpio_set_function(TFT_PIN_MOSI, GPIO_FUNC_SPI);

    gpio_init(TFT_PIN_CS);
    gpio_set_dir(TFT_PIN_CS, GPIO_OUT);
    gpio_put(TFT_PIN_CS, 1);

    gpio_init(TFT_PIN_DC);
    gpio_set_dir(TFT_PIN_DC, GPIO_OUT);
    gpio_put(TFT_PIN_DC, 1);

    gpio_init(TFT_PIN_RST);
    gpio_set_dir(TFT_PIN_RST, GPIO_OUT);
    gpio_put(TFT_PIN_RST, 1);

    if (TFT_PIN_BL >= 0) {
        gpio_init(TFT_PIN_BL);
        gpio_set_dir(TFT_PIN_BL, GPIO_OUT);
        gpio_put(TFT_PIN_BL, 1);
    }

    hardware_reset();

    // Common stable ILI9341 init sequence for RGB565.
    write_command(ILI9341_CMD_SWRESET);
    sleep_ms(150);

    write_command(ILI9341_CMD_DISPOFF);

    write_command(ILI9341_CMD_PWCTR1);
    write_data_u8(0x23);

    write_command(ILI9341_CMD_PWCTR2);
    write_data_u8(0x10);

    write_command(ILI9341_CMD_VMCTR1);
    write_data_u8(0x3E);
    write_data_u8(0x28);

    write_command(ILI9341_CMD_VMCTR2);
    write_data_u8(0x86);

    write_command(ILI9341_CMD_MADCTL);
    // Landscape 320x240. If orientation is wrong, change this first.
    write_data_u8((uint8_t)(MADCTL_MV | MADCTL_MX | MADCTL_BGR));

    write_command(ILI9341_CMD_PIXFMT);
    write_data_u8(0x55); // 16-bit RGB565

    write_command(ILI9341_CMD_FRMCTR1);
    write_data_u8(0x00);
    write_data_u8(0x18);

    write_command(ILI9341_CMD_DFUNCTR);
    write_data_u8(0x08);
    write_data_u8(0x82);
    write_data_u8(0x27);

    write_command(0xF2);
    write_data_u8(0x00);

    write_command(0x26);
    write_data_u8(0x01);

    write_command(ILI9341_CMD_GMCTRP1);
    write_data_u8(0x0F);
    write_data_u8(0x31);
    write_data_u8(0x2B);
    write_data_u8(0x0C);
    write_data_u8(0x0E);
    write_data_u8(0x08);
    write_data_u8(0x4E);
    write_data_u8(0xF1);
    write_data_u8(0x37);
    write_data_u8(0x07);
    write_data_u8(0x10);
    write_data_u8(0x03);
    write_data_u8(0x0E);
    write_data_u8(0x09);
    write_data_u8(0x00);

    write_command(ILI9341_CMD_GMCTRN1);
    write_data_u8(0x00);
    write_data_u8(0x0E);
    write_data_u8(0x14);
    write_data_u8(0x03);
    write_data_u8(0x11);
    write_data_u8(0x07);
    write_data_u8(0x31);
    write_data_u8(0xC1);
    write_data_u8(0x48);
    write_data_u8(0x08);
    write_data_u8(0x0F);
    write_data_u8(0x0C);
    write_data_u8(0x31);
    write_data_u8(0x36);
    write_data_u8(0x0F);

    write_command(ILI9341_CMD_SLPOUT);
    sleep_ms(120);

    write_command(ILI9341_CMD_DISPON);
    sleep_ms(50);
}

void display_draw_pixel(uint16_t x, uint16_t y, uint16_t color) {
    if (x >= ILI9341_WIDTH || y >= ILI9341_HEIGHT) {
        return;
    }

    uint8_t px[2] = {(uint8_t)(color >> 8), (uint8_t)(color & 0xFF)};
    set_address_window(x, y, x, y);
    write_data(px, sizeof(px));
}

void display_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if (x >= ILI9341_WIDTH || y >= ILI9341_HEIGHT || w == 0u || h == 0u) {
        return;
    }

    if ((uint32_t)x + w > ILI9341_WIDTH) {
        w = (uint16_t)(ILI9341_WIDTH - x);
    }
    if ((uint32_t)y + h > ILI9341_HEIGHT) {
        h = (uint16_t)(ILI9341_HEIGHT - y);
    }

    set_address_window(x, y, (uint16_t)(x + w - 1u), (uint16_t)(y + h - 1u));

    uint8_t hi = (uint8_t)(color >> 8);
    uint8_t lo = (uint8_t)(color & 0xFF);

    cs_select();
    dc_data();
    for (uint32_t i = 0; i < (uint32_t)w * h; ++i) {
        uint8_t two[2] = {hi, lo};
        write_bytes(two, 2u);
    }
    cs_deselect();
}

void display_fill_screen(uint16_t color) { display_fill_rect(0, 0, ILI9341_WIDTH, ILI9341_HEIGHT, color); }

void display_draw_char_5x7(uint16_t x, uint16_t y, char c, uint16_t color, uint8_t scale) {
    if (scale == 0u) {
        return;
    }

    const uint8_t *glyph = glyph_5x7(c);
    for (uint8_t col = 0; col < 5u; ++col) {
        uint8_t bits = glyph[col];
        for (uint8_t row = 0; row < 7u; ++row) {
            if ((bits >> row) & 0x01u) {
                display_fill_rect((uint16_t)(x + col * scale), (uint16_t)(y + row * scale), scale, scale, color);
            }
        }
    }
}

void display_draw_text_5x7(uint16_t x, uint16_t y, const char *text, uint16_t color, uint8_t scale) {
    if (text == NULL || scale == 0u) {
        return;
    }

    uint16_t cursor_x = x;
    while (*text != '\0') {
        display_draw_char_5x7(cursor_x, y, *text, color, scale);
        cursor_x = (uint16_t)(cursor_x + (6u * scale)); // 5 columns + 1 spacing
        ++text;
    }
}

void display_draw_center_test_rect(uint16_t color) {
    const uint16_t w = 120;
    const uint16_t h = 80;
    const uint16_t x = (uint16_t)((ILI9341_WIDTH - w) / 2u);
    const uint16_t y = (uint16_t)((ILI9341_HEIGHT - h) / 2u);
    display_fill_rect(x, y, w, h, color);
}

/*
DISPLAY DEBUG CHECKLIST
1) SPI mode wrong:
   - ILI9341 on this module expects SPI mode 0 (CPOL=0, CPHA=0).
2) Rotation/MADCTL wrong:
   - Menu may be off-screen or mirrored if MADCTL bits are incorrect.
3) Missing reset timing:
   - Keep reset pulse and post-reset delays; too short often causes white screen.
4) Backlight not enabled:
   - Many modules need LED pin tied high or driven high externally.
5) CS/DC handling mistakes:
   - DC low for command, high for data; CS must wrap each transfer correctly.
6) Incorrect init sequence:
   - Wrong pixel format / sleep-out / display-on order can leave panel white.

If screen stays white but LED blinks, firmware is running:
- Check power/GND and wiring first.
- Then verify SCK/MOSI/CS/DC/RST pins.
- Then test lower SPI frequency (e.g. 8 MHz) and retest.
*/
