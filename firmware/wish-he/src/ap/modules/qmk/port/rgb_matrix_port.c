/*
 * rgb_matrix_port.c  —  QMK rgb_matrix 를 우리 WS2812 드라이버에 잇는다.
 *
 * QMK 의 ws2812 드라이버는 쓰지 않는다. 우리 것은 SPI + HDMA 논블로킹이고
 * **프레임 전류 리미터**가 붙어 있어서다 (docs/14-led-limiter.md). 여기서는
 * 네 함수만 채우면 된다.
 *
 * ★ flush 가 실패할 수 있다.
 *
 *   ws2812Refresh() 는 앞 프레임이 아직 나가는 중이면 false 를 준다. 83개를
 *   밀어내는 데 2ms 가 걸리므로 60fps(16ms) 에서는 겹칠 일이 없지만, 겹치면
 *   그 프레임을 버리는 것이 맞다 — 기다리면 메인 루프가 막혀 스캔이 밀린다.
 *   다음 플러시가 최신 색으로 다시 나간다.
 */
#include "quantum.h"

#ifdef RGB_MATRIX_ENABLE

#include "rgb_matrix.h"
#if defined(_USE_HW_IS31FL3733)
#include "is31fl3733.h"
#else
#include "ws2812.h"
#endif


static void rgbInit(void)
{
  /* hwInit() 에서 드라이버 초기화가 이미 끝났다. */
}

static void rgbSetColor(int index, uint8_t red, uint8_t green, uint8_t blue)
{
#if defined(_USE_HW_IS31FL3733)
  is31SetColor((uint16_t)index, red, green, blue);
#else
  ws2812SetColor((uint16_t)index, red, green, blue);
#endif
}

static void rgbSetColorAll(uint8_t red, uint8_t green, uint8_t blue)
{
#if defined(_USE_HW_IS31FL3733)
  is31SetColorAll(red, green, blue);
#else
  ws2812SetColorAll(red, green, blue);
#endif
}

static void rgbFlush(void)
{
#if defined(_USE_HW_IS31FL3733)
  (void)is31Refresh();
#else
  (void)ws2812Refresh();   /* 앞 프레임이 나가는 중이면 이번 건 버린다 */
#endif
}

const rgb_matrix_driver_t rgb_matrix_driver =
{
  .init          = rgbInit,
  .set_color     = rgbSetColor,
  .set_color_all = rgbSetColorAll,
  .flush         = rgbFlush,
};

#endif
