/*
 * board.h — CH32V305RBT6 (Raven61) 보드 계층
 */

#ifndef BOARD_H
#define BOARD_H

#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>

#include "ch32v30x.h"

#define BOARD_NAME                 "raven61-he"

/* CH32V305RBT6 내장 플래시 (제로 웨이트 128 KB + 확장 128 KB = 256 KB 실사용) */
#define BOARD_FLASH_BASE_ADDRESS   (0x08000000UL)
#define BOARD_FLASH_SIZE           (256UL * 1024UL)

/* HPM SDK 호환 매크로 — 공용 드라이버가 그대로 컴파일되게 한다 */
#ifndef ATTR_PLACE_AT
#define ATTR_PLACE_AT(sec)         __attribute__((section(sec)))
#endif
#ifndef ATTR_RAMFUNC
#define ATTR_RAMFUNC
#endif
#ifndef CSR_MSTATUS_MIE_MASK
#define CSR_MSTATUS_MIE_MASK       (1UL << 3)
#endif

static inline uint32_t disable_global_irq(uint32_t mask)
{
  uint32_t prev;
  __asm volatile("csrrc %0, mstatus, %1" : "=r"(prev) : "r"(mask) : "memory");
  return prev & mask;
}

static inline void restore_global_irq(uint32_t mask)
{
  __asm volatile("csrs mstatus, %0" : : "r"(mask) : "memory");
}

#if defined(__cplusplus)
extern "C" {
#endif

void board_init(void);
void board_init_usb_hs(void);

#if defined(__cplusplus)
}
#endif

#endif /* BOARD_H */
