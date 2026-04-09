#include "pico/stdlib.h"

#include "display.h"
#include "pins.h"

static void blink_debug_led(uint32_t on_ms, uint32_t off_ms, uint32_t times) {
    for (uint32_t i = 0; i < times; ++i) {
        gpio_put(DEBUG_LED_PIN, 1);
        sleep_ms(on_ms);
        gpio_put(DEBUG_LED_PIN, 0);
        sleep_ms(off_ms);
    }
}

static void display_color_cycle_test(void) {
    const uint16_t colors[] = {COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_BLACK};
    for (uint32_t i = 0; i < 4u; ++i) {
        display_fill_screen(colors[i]);
        sleep_ms(400);
    }
}

static void draw_static_menu(void) {
    display_fill_screen(COLOR_DARK_BLUE);

    display_draw_text_5x7(52, 18, "GAME MENU", COLOR_YELLOW, 4);

    display_draw_text_5x7(60, 85, "FLAPPY BIRD", COLOR_WHITE, 3);
    display_draw_text_5x7(60, 125, "TETRIS", COLOR_WHITE, 3);
    display_draw_text_5x7(60, 165, "SETTINGS", COLOR_WHITE, 3);

    // Highlight box around option 1.
    display_fill_rect(46, 78, 228, 3, COLOR_CYAN);
    display_fill_rect(46, 78, 3, 30, COLOR_CYAN);
    display_fill_rect(271, 78, 3, 30, COLOR_CYAN);
    display_fill_rect(46, 105, 228, 3, COLOR_CYAN);

    // Visual center marker for address sanity (can be removed later).
    display_draw_center_test_rect(COLOR_DARK_GRAY);
    display_draw_text_5x7(120, 118, "TEST", COLOR_MAGENTA, 2);
}

int main(void) {
    stdio_init_all();

    gpio_init(DEBUG_LED_PIN);
    gpio_set_dir(DEBUG_LED_PIN, GPIO_OUT);
    gpio_put(DEBUG_LED_PIN, 0);

    // LED blink confirms firmware executes even if TFT stays white.
    blink_debug_led(120, 120, 6);

    display_init();
    display_color_cycle_test();
    draw_static_menu();

    // Keep menu visible; do not clear repeatedly.
    while (true) {
        gpio_put(DEBUG_LED_PIN, 1);
        sleep_ms(500);
        gpio_put(DEBUG_LED_PIN, 0);
        sleep_ms(500);
    }
}
