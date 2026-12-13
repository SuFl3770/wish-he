#pragma once

/*
 * QMK · 하드웨어 보드 설정 — raven61-he (61키 60%, CH32V305RBT6 + IS31FL3733)
 *
 * 출처: Raven61WebDriver/docs/custom-firmware.md
 *   - 매트릭스: 8 MUX 스텝(PC0~PC2, PC3=0) x 8 ADC 채널(PC4, PA7, PA0, PA1, PA4, PA6, PA2, PA3)
 *   - RGB: IS31FL3733 1칩 (I2C2 PB10/PB11, 400 kHz, 7비트 주소 0x50), 61 LED
 */

#define MATRIX_ROWS                 8
#define MATRIX_COLS                 8
#define HW_KEYS_CH_MAX              8
#define DEBOUNCE                    0

/*
 * EEPROM — CH32V305 32 KB SRAM 제약에 맞춰 4 KB (0x026000 ~ 0x026FFF).
 *   4 프로파일 x 4 레이어 x 64키 x 2 B = 2048 B, 나머지 ~2 KB 가 매크로·사용자 영역.
 */
#define TOTAL_EEPROM_BYTE_COUNT     4096
#define DYNAMIC_KEYMAP_LAYER_COUNT  4
#define KEYMAP_PROFILE_COUNT        4

#define DYNAMIC_KEYMAP_ENCODER_EEPROM_ADDR                                     \
  (DYNAMIC_KEYMAP_EEPROM_ADDR +                                                \
   (KEYMAP_PROFILE_COUNT * DYNAMIC_KEYMAP_LAYER_COUNT * MATRIX_ROWS *          \
    MATRIX_COLS * 2))
#define EECONFIG_USER_DATA_SIZE     256

#define VIA_FIRMWARE_VERSION        1

/* RGB — IS31FL3733 61 LED (언더글로우 없음; 전류 제한은 HW_IS31_GCC_DEFAULT=0xA0 가 담당) */
#define RGB_MATRIX_LED_COUNT        61
#define RGB_MATRIX_MAXIMUM_BRIGHTNESS   255
#define RGB_MATRIX_SLEEP
#define RGB_MATRIX_KEYPRESSES

#define ENABLE_RGB_MATRIX_BREATHING
#define ENABLE_RGB_MATRIX_GRADIENT_UP_DOWN
#define ENABLE_RGB_MATRIX_CYCLE_ALL
#define ENABLE_RGB_MATRIX_CYCLE_LEFT_RIGHT
#define ENABLE_RGB_MATRIX_RAINBOW_MOVING_CHEVRON

#define RGB_MATRIX_CUSTOM_KB
#define ENABLE_RGB_MATRIX_HE_DEPTH
#define ENABLE_RGB_MATRIX_HE_DEPTH_HUE
#define ENABLE_RGB_MATRIX_HE_DEPTH_RIPPLE
#define RGB_MATRIX_DEFAULT_MODE     RGB_MATRIX_CYCLE_LEFT_RIGHT

#define RGB_MATRIX_LED_PROCESS_LIMIT    ((RGB_MATRIX_LED_COUNT + 4) / 5)
#define RGB_MATRIX_LED_FLUSH_LIMIT      16

/* ------------------------------------------------------------------ *
 *  하드웨어 — ADC · MUX · IS31FL3733
 * ------------------------------------------------------------------ */

/*
 * ADC 채널 (랭크 r0..r7 순서):
 *   r0=PC4(ch14), r1=PA7(ch7), r2=PA0(ch0), r3=PA1(ch1),
 *   r4=PA4(ch4),  r5=PA6(ch6), r6=PA2(ch2), r7=PA3(ch3)
 *
 * 8개 모두 CH32V305 ADC1/ADC2 공용 채널이라 4+4 동시 변환으로 묶을 수 있다.
 */
#define HW_KEYS_ADC0_SEQ_CH         { 14, 7, 0, 1 }
#define HW_KEYS_ADC1_SEQ_CH         {  4, 6, 2, 3 }

/*
 * MUX 세틀링 & ADC 샘플 시간 — 이중 파이프라인 + 순수 하드웨어 풀정착 (custom-firmware.md §10)
 *
 *   - ADC: 순정과 동일한 PCLK2 = 144 MHz, ADCCLK = 18 MHz, 13.5 cyc (Dual ADC1+ADC2 ~6.4 us/step).
 *   - MUX 정착: 실기 경계값 실측(`Q->A`, `]->[` 등 랭크 0 최악 조건) = 666 (~33 us + 처리 ~7 us ≈ 40 us).
 *     순정 펌웨어의 실제 정착 시간(process ~20 us + TIM4 ~19 us ≈ 40 us, stock-sensor-pipeline.md §6)과
 *     정확히 일치한다. 8열 합계 ~370 us (약 2.7 kHz, 전 키 100% 풀스트로크 · 무간섭).
 */
#define HW_KEYS_SETTLE_CYCLES       666
#define HW_KEYS_SAMPLE_CYCLES       14      /* CH32 ADC_SampleTime_13Cycles5 (순정과 동일) */
#define HW_KEYS_PRESS_RISES         0       /* 누르면 ADC 값이 내려간다 */
#define HW_KEYS_CAL_OUTLIER_12B     500

/*
 * 필터 · RT 하한 — Raven61 실측 원시 12비트 노이즈 p-p 2~3(±1.5) 기준.
 *
 *   PCB 아날로그 RC 필터 덕분에 원시 노이즈가 HPM5361(p-p 12)보다 4~6배 낮다.
 *   누적 1회(군지연 0 ms) + 데드밴드 0(반전 지연 0) + RT 하한 6(원시 p-p 3의 2배)으로
 *   3.4 kHz 스캔에서의 뗌(방향 반전) 지연을 최소화한다.
 */
#define HW_KEYS_ACC_CNT             1
#define HW_KEYS_DEADBAND            0
#define HW_KEYS_RT_MIN_CNT          6

/* IS31FL3733 I2C2 7비트 주소 및 Global Current Control (순정 0xA0 = 63%, 0xFF = 100%) */
#define HW_IS31_I2C_ADDR            0x50
#define HW_IS31_GCC_DEFAULT         0xFF

#include "layout_qmk.h"
