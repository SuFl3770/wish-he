#include "bsp.h"
#include "hw_def.h"
#include "cli.h"


bool bspInit(void)
{
  board_init();
  itInit();

  return true;
}

void delay(uint32_t ms)
{
  uint32_t pre_time = millis();

  while ((millis() - pre_time) < ms)
  {
    cliLoopIdle();
  }
}

void delayUs(uint32_t delay_us)
{
  uint32_t pre_time = micros();

  while ((micros() - pre_time) <= delay_us)
  {
  }
}

uint32_t millis(void)
{
  return itGetTickMs();
}

uint32_t micros(void)
{
  return itGetTickUs();
}

void Error_Handler(void)
{
  disable_global_irq(CSR_MSTATUS_MIE_MASK);
  while (1)
  {
  }
}

/*
 * CH32V305 96-bit 칩 고유 ID (0x1FFFF7E8 ~ 0x1FFFF7F3).
 * w[3] 은 0 으로 채워 128비트 인터페이스(bspGetUuid)와 모양을 맞춘다.
 */
bool bspGetUuid(uint32_t w[4])
{
  const volatile uint32_t *uid = (const volatile uint32_t *)0x1FFFF7E8UL;
  uint32_t all_or  = 0;
  uint32_t all_and = 0xFFFFFFFFUL;

  for (uint32_t i = 0; i < 3; i++)
  {
    w[i]     = uid[i];
    all_or  |= w[i];
    all_and &= w[i];
  }
  w[3] = 0;

  return !(all_or == 0 || all_and == 0xFFFFFFFFUL);
}
