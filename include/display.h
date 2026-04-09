#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdbool.h>
#include <stdint.h>

#define ILI9341_WIDTH 320
#define ILI9341_HEIGHT 240

#define COLOR_BLACK 0x0000
#define COLOR_WHITE 0xFFFF
#define COLOR_RED 0xF800
#define COLOR_GREEN 0x07E0
#define COLOR_BLUE 0x001F
#define COLOR_YELLOW 0xFFE0
#define COLOR_CYAN 0x07FF
#define COLOR_MAGENTA 0xF81F
#define COLOR_DARK_BLUE 0x0010
#define COLOR_DARK_GRAY 0x4208

void display_init(void);
void display_draw_pixel(uint16_t x, uint16_t y, uint16_t color);
void display_fill_screen(uint16_t color);
void display_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

void display_draw_char_5x7(uint16_t x, uint16_t y, char c, uint16_t color, uint8_t scale);
void display_draw_text_5x7(uint16_t x, uint16_t y, const char *text, uint16_t color, uint8_t scale);

// Helper for visual pixel-address sanity check.
void display_draw_center_test_rect(uint16_t color);

#endif // DISPLAY_H
