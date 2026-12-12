/*
 * rgb_config.c — Raven61 61 LED 배치(g_led_config) 및 IS31FL3733 (SW, CS) 매핑
 *
 * 출처: Raven61WebDriver/docs/custom-firmware.md §6 · §7
 * LED 인덱스 0..60 은 layout.h 의 keys_pos[61] / keys_geo[61] 물리 순서와 1:1 일치한다.
 */
#include "quantum.h"

#define IS31_MAP(sw_base, cs)  ((uint8_t)(((sw_base) << 4) | ((cs) & 0x0FU)))

/* IS31FL3733 61 LED 매핑: 상위 4비트 = R 채널 SW 번호(0/3/6/9), 하위 4비트 = CS(0..15) */
const uint8_t is31_led_map[RGB_MATRIX_LED_COUNT] = {
  /* Row 0 (14): Esc 1 2 3 4 5 6 7 8 9 0 - = Backspace */
  IS31_MAP(0,  0), IS31_MAP(0,  1), IS31_MAP(0,  2), IS31_MAP(0,  3),
  IS31_MAP(0,  4), IS31_MAP(0,  5), IS31_MAP(0,  6), IS31_MAP(0,  7),
  IS31_MAP(0,  8), IS31_MAP(0,  9), IS31_MAP(0, 10), IS31_MAP(0, 11),
  IS31_MAP(0, 12), IS31_MAP(0, 13),
  /* Row 1 (14): Tab Q W E R T Y U I O P [ ] \ */
  IS31_MAP(3,  0), IS31_MAP(3,  1), IS31_MAP(3,  2), IS31_MAP(3,  3),
  IS31_MAP(3,  4), IS31_MAP(3,  5), IS31_MAP(3,  6), IS31_MAP(3,  7),
  IS31_MAP(3,  8), IS31_MAP(3,  9), IS31_MAP(3, 10), IS31_MAP(3, 11),
  IS31_MAP(3, 12), IS31_MAP(3, 13),
  /* Row 2 (13): Caps A S D F G H J K L ; ' Enter */
  IS31_MAP(6,  0), IS31_MAP(6,  1), IS31_MAP(6,  2), IS31_MAP(6,  3),
  IS31_MAP(6,  4), IS31_MAP(6,  5), IS31_MAP(6,  6), IS31_MAP(6,  7),
  IS31_MAP(6,  8), IS31_MAP(6,  9), IS31_MAP(6, 10), IS31_MAP(6, 11),
  IS31_MAP(6, 12),
  /* Row 3 (12): LShift Z X C V B N M , . / RShift */
  IS31_MAP(9,  0), IS31_MAP(9,  2), IS31_MAP(9,  3), IS31_MAP(9,  4),
  IS31_MAP(9,  5), IS31_MAP(9,  6), IS31_MAP(9,  7), IS31_MAP(9,  8),
  IS31_MAP(9,  9), IS31_MAP(9, 10), IS31_MAP(9, 11), IS31_MAP(9, 12),
  /* Row 4 (8): LCtrl LWin LAlt Space RAlt Menu RCtrl Fn */
  IS31_MAP(6, 13), IS31_MAP(6, 14), IS31_MAP(6, 15), IS31_MAP(9, 14),
  IS31_MAP(0, 14), IS31_MAP(0, 15), IS31_MAP(3, 14), IS31_MAP(3, 15),
};

#ifdef RGB_MATRIX_ENABLE

led_config_t g_led_config = {
  {   /* matrix_co: (row=MUX 0..7, col=ADC 0..7) -> LED 인덱스 0..60 */
    {     15,     17,     20,     11,     40,     45,     50,     60 },
    {     29,     31,     33,     23, NO_LED,     44,     49,     58 },
    {     42,     18,     34,     24, NO_LED,     43,     36,     52 },
    {      1,      4,      7,     10,     27,     46,     57,     59 },
    {     41,      3,     19,     22,     13,     53,     35,     37 },
    {      0,      2,      5,      8,     12,     55,     48,     51 },
    {     28,     30,     32,     21,     26, NO_LED,     47,     38 },
    {     14,     16,      6,      9,     25,     54,     56,     39 },
  },
  {   /* point: 물리 좌표 (x 0..224, y 0..64) */
    {  7,  6}, { 22,  6}, { 37,  6}, { 52,  6}, { 67,  6}, { 82,  6},
    { 97,  6}, {112,  6}, {127,  6}, {142,  6}, {157,  6}, {172,  6},
    {187,  6}, {209,  6}, { 11, 19}, { 30, 19}, { 45, 19}, { 60, 19},
    { 75, 19}, { 90, 19}, {105, 19}, {119, 19}, {134, 19}, {149, 19},
    {164, 19}, {179, 19}, {194, 19}, {213, 19}, { 13, 32}, { 34, 32},
    { 49, 32}, { 63, 32}, { 78, 32}, { 93, 32}, {108, 32}, {123, 32},
    {138, 32}, {153, 32}, {168, 32}, {183, 32}, {207, 32}, { 17, 45},
    { 41, 45}, { 56, 45}, { 71, 45}, { 86, 45}, {101, 45}, {116, 45},
    {131, 45}, {146, 45}, {161, 45}, {175, 45}, {203, 45}, {  9, 58},
    { 28, 58}, { 47, 58}, {103, 58}, {159, 58}, {177, 58}, {196, 58},
    {215, 58},
  },
  {   /* flags: 61키 전부 키 백라이트 (언더글로우 없음) */
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT, LED_FLAG_KEYLIGHT,
    LED_FLAG_KEYLIGHT,
  },
};

#endif
