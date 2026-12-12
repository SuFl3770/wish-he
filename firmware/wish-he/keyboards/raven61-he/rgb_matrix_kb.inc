/*
 * rgb_matrix_kb.inc — Raven61 HE 전용 깊이 반응 RGB 효과
 */

#ifdef RGB_MATRIX_CUSTOM_EFFECT_IMPLS

#include "keys.h"
#include "layout.h"

static uint8_t heDepth8(uint8_t row, uint8_t col)
{
    return keysGetLevel8(row, col);
}

static uint8_t heDepthMax(void)
{
    static uint8_t  cached   = 0;
    static uint16_t cached_t = 0xFFFF;
    uint16_t        now      = (uint16_t)g_rgb_timer;

    if (now != cached_t) {
        uint8_t mx = 0;
        cached_t = now;
        for (uint8_t r = 0; r < MATRIX_ROWS; r++) {
            for (uint8_t c = 0; c < MATRIX_COLS; c++) {
                uint8_t d = heDepth8(r, c);
                if (d > mx) mx = d;
            }
        }
        cached = mx;
    }
    return cached;
}

static uint8_t heDepthOfLed(uint8_t i)
{
    if (i < KEYS_LAYOUT_KEY_CNT) {
        return heDepth8(keys_pos[i][0], keys_pos[i][1]);
    }
    return 0;
}

void heDbgLed(uint8_t led, uint8_t *p_row, uint8_t *p_col,
              uint16_t *p_travel, uint16_t *p_depth, uint8_t *p_d8)
{
    uint8_t r = (led < KEYS_LAYOUT_KEY_CNT) ? keys_pos[led][0] : 0xFF;
    uint8_t c = (led < KEYS_LAYOUT_KEY_CNT) ? keys_pos[led][1] : 0xFF;

    *p_row = r; *p_col = c;
    *p_travel = (r == 0xFF) ? 0 : keysGetTravelUm(r, c);
    *p_depth  = (r == 0xFF) ? 0 : keysGetDepthUm(r, c);
    *p_d8     = heDepthOfLed(led);
}

#endif


#ifdef ENABLE_RGB_MATRIX_HE_DEPTH
RGB_MATRIX_EFFECT(HE_DEPTH)
#    ifdef RGB_MATRIX_CUSTOM_EFFECT_IMPLS

bool HE_DEPTH(effect_params_t* params) {
    RGB_MATRIX_USE_LIMITS(led_min, led_max);

    HSV hsv = rgb_matrix_config.hsv;
    for (uint8_t i = led_min; i < led_max; i++) {
        RGB_MATRIX_TEST_LED_FLAGS();
        HSV h = hsv;
        h.v   = scale8(heDepthOfLed(i), hsv.v);
        RGB rgb = rgb_matrix_hsv_to_rgb(h);
        rgb_matrix_set_color(i, rgb.r, rgb.g, rgb.b);
    }
    return rgb_matrix_check_finished_leds(led_max);
}

#    endif
#endif


#ifdef ENABLE_RGB_MATRIX_HE_DEPTH_HUE
RGB_MATRIX_EFFECT(HE_DEPTH_HUE)
#    ifdef RGB_MATRIX_CUSTOM_EFFECT_IMPLS

bool HE_DEPTH_HUE(effect_params_t* params) {
    RGB_MATRIX_USE_LIMITS(led_min, led_max);

    HSV     hsv   = rgb_matrix_config.hsv;
    uint8_t depth = heDepthMax();

    for (uint8_t i = led_min; i < led_max; i++) {
        RGB_MATRIX_TEST_LED_FLAGS();
        HSV h = hsv;
        h.h   = (uint8_t)(hsv.h + (depth >> 1));
        RGB rgb = rgb_matrix_hsv_to_rgb(h);
        rgb_matrix_set_color(i, rgb.r, rgb.g, rgb.b);
    }
    return rgb_matrix_check_finished_leds(led_max);
}

#    endif
#endif


#ifdef ENABLE_RGB_MATRIX_HE_DEPTH_RIPPLE
RGB_MATRIX_EFFECT(HE_DEPTH_RIPPLE)
#    ifdef RGB_MATRIX_CUSTOM_EFFECT_IMPLS

#define HE_RIPPLE_REACH  90

bool HE_DEPTH_RIPPLE(effect_params_t* params) {
    RGB_MATRIX_USE_LIMITS(led_min, led_max);

    struct { uint8_t x, y, d; } src[8];
    uint8_t n = 0;

    for (uint8_t r = 0; r < MATRIX_ROWS && n < 8; r++) {
        for (uint8_t c = 0; c < MATRIX_COLS && n < 8; c++) {
            uint8_t d   = heDepth8(r, c);
            uint8_t led = g_led_config.matrix_co[r][c];

            if (d < 16 || led == NO_LED) continue;
            src[n].x = g_led_config.point[led].x;
            src[n].y = g_led_config.point[led].y;
            src[n].d = d;
            n++;
        }
    }

    HSV hsv = rgb_matrix_config.hsv;
    for (uint8_t i = led_min; i < led_max; i++) {
        RGB_MATRIX_TEST_LED_FLAGS();

        uint8_t best = 0;
        for (uint8_t k = 0; k < n; k++) {
            uint8_t  dx    = abs8(g_led_config.point[i].x - src[k].x);
            uint8_t  dy    = abs8(g_led_config.point[i].y - src[k].y);
            uint16_t dist  = (dx > dy) ? (dx + (dy >> 1)) : (dy + (dx >> 1));
            uint16_t reach = ((uint16_t)src[k].d * HE_RIPPLE_REACH) >> 8;
            uint8_t  v;

            if (dist >= reach) continue;
            v = (uint8_t)(255 - (dist * 255U) / (reach ? reach : 1));
            if (v > best) best = v;
        }

        HSV h = hsv;
        h.v   = scale8(best, hsv.v);
        RGB rgb = rgb_matrix_hsv_to_rgb(h);
        rgb_matrix_set_color(i, rgb.r, rgb.g, rgb.b);
    }
    return rgb_matrix_check_finished_leds(led_max);
}

#    endif
#endif
