/*
 * ch32v305_it.c — 1ms/1us SysTick 타이머 및 HardFault 예외 처리
 *
 * SysTick: HCLK/8 = 18 MHz, 자동 재적재(STRE=1), CMP = 18000 - 1 (1ms).
 *   - 32비트 나눗셈만으로 micros() 를 계산해 __udivdi3 호출을 피한다.
 *   - 플래시 쓰기로 인터럽트가 수 ms 막혀도 카운터가 스스로 되돌아간다.
 *
 * HardFault: mcause/mepc/mtval 을 .noinit 에 남기고 플래시가 준비돼 있으면
 *   순정 부트로더(19F5:FF11)로 넘긴다. SWD 가 없는 보드의 최후 안전망이다.
 */

#include "ch32v305_it.h"
#include "bsp.h"
#include "flash.h"
#include "reset.h"

#ifdef _USE_HW_SWTIMER
#include "swtimer.h"
#endif


static __attribute__((section(".noinit"))) fault_log_t fault_log;

static volatile uint32_t tick_ms  = 0;
static uint32_t          tick_us  = 18;      /* 144MHz / 8 / 1MHz = 18 */
static uint32_t          tick_cmp = 18000;   /* 1ms 당 틱 */


bool itInit(void)
{
  uint32_t clk = SystemCoreClock / 8U;

  tick_us  = clk / 1000000U;
  tick_cmp = clk / 1000U;
  if (tick_us == 0) tick_us = 1;

  tick_ms = 0;

  SysTick->CTLR = 0;
  SysTick->SR   = 0;
  SysTick->CNT  = 0;
  SysTick->CMP  = (uint64_t)(tick_cmp - 1U);
  /* STE(0) | STIE(1) | STCLK=HCLK/8(0<<2) | STRE(3) | MODE=up(0<<4) */
  SysTick->CTLR = (1U << 0) | (1U << 1) | (1U << 3);

  NVIC_SetPriority(SysTick_IRQn, 15U << 4);
  NVIC_EnableIRQ(SysTick_IRQn);

  return true;
}

uint32_t itGetTickMs(void)
{
  return tick_ms;
}

uint32_t itGetTickUs(void)
{
  uint32_t ms;
  uint32_t cnt;
  uint32_t sr;

  do
  {
    ms  = tick_ms;
    cnt = (uint32_t)SysTick->CNT;
    sr  = SysTick->SR;
  } while (ms != tick_ms);

  /* 인터럽트가 막혀 있는 동안 경계를 막 넘었으면 1ms 보정 */
  if ((sr & 1U) && (cnt < (tick_cmp / 2U)))
  {
    ms++;
  }

  return ms * 1000U + (cnt / tick_us);
}

bool itFaultIsValid(void)
{
  return (fault_log.magic == FAULT_LOG_MAGIC);
}

const fault_log_t *itFaultGet(void)
{
  return &fault_log;
}

void itFaultClear(void)
{
  fault_log.magic = 0;
  fault_log.count = 0;
}


void SysTick_Handler(void) __attribute__((interrupt));
void SysTick_Handler(void)
{
  SysTick->SR = 0;
  tick_ms++;

#ifdef _USE_HW_SWTIMER
  swtimerISR();
#endif
}

void HardFault_Handler(void) __attribute__((interrupt));
void HardFault_Handler(void)
{
  uint32_t mcause, mepc, mtval;

  __asm volatile("csrr %0, mcause" : "=r"(mcause));
  __asm volatile("csrr %0, mepc"   : "=r"(mepc));
  __asm volatile("csrr %0, mtval"  : "=r"(mtval));

  if (fault_log.magic != FAULT_LOG_MAGIC)
  {
    fault_log.count = 0;
  }
  fault_log.magic  = FAULT_LOG_MAGIC;
  fault_log.mcause = mcause;
  fault_log.mepc   = mepc;
  fault_log.mtval  = mtval;
  fault_log.count++;

  if (flashIsReady())
  {
    resetToBoot();
  }

  while (1)
  {
  }
}
