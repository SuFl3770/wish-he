/*
 * reset_ch32.c — CH32V305 리셋 및 Raven61 순정 부트로더(19F5:FF11) 진입
 *
 * custom-firmware.md §2.4:
 *   - 0x08020100 byte0 bit0 = 1 로 RMW(256 B 페이지)
 *   - PFIC->CFGR = 0xBEEF0080 소프트 리셋
 *   - 부트로더가 bit0 을 스스로 지우고 업데이트 모드(19F5:FF11)에 머문다
 */

#include "reset.h"


#ifdef _USE_HW_RESET

#include "cli.h"
#include "log.h"

extern bool flashSetBootFlagBit(void);   /* flash_ch32.c */

#define BOOT_ID_ADDR          0x08020000UL
#define BOOT_FLAG_ADDR        0x08020100UL
#define PFIC_SW_RESET_KEY     0xBEEF0080UL

static bool     is_init    = false;
static uint32_t reset_bits = 0;
static uint32_t boot_mode  = 0;

#if CLI_USE(HW_RESET)
static void cliReset(cli_args_t *args);
#endif


bool resetInit(void)
{
  reset_bits = RCC->RSTSCKR;
  RCC_ClearFlag();

  is_init = true;

#if CLI_USE(HW_RESET)
  cliAdd("reset", cliReset);
#endif

  return is_init;
}

void resetLog(void)
{
  logPrintf("Reset Flag \t\t: 0x%08X\r\n", (unsigned int)reset_bits);
  logPrintf("Boot ID    \t\t: 0x%08X\r\n", (unsigned int)(*(volatile uint32_t *)BOOT_ID_ADDR));
  logPrintf("Boot Flag  \t\t: 0x%02X\r\n", (unsigned int)(*(volatile uint8_t *)BOOT_FLAG_ADDR));
}

void resetToBoot(void)
{
  if (resetSetBootMode(1U << MODE_BIT_BOOT) == false)
  {
    return;
  }
  resetToReset();
}

void resetToReset(void)
{
  disable_global_irq(CSR_MSTATUS_MIE_MASK);
  PFIC->CFGR = PFIC_SW_RESET_KEY;
  while (1)
  {
  }
}

uint32_t resetGetBits(void)
{
  return reset_bits;
}

void resetSetBits(uint32_t data)
{
  reset_bits = data;
}

bool resetSetBootMode(uint32_t data)
{
  boot_mode = data;
  return flashSetBootFlagBit();
}

uint32_t resetGetBootMode(void)
{
  return boot_mode;
}


#if CLI_USE(HW_RESET)
static void cliReset(cli_args_t *args)
{
  bool ret = false;

  if (args->argc == 1 && args->isStr(0, "info"))
  {
    cliPrintf("reset flag : 0x%08X\n", (unsigned int)reset_bits);
    cliPrintf("boot id    : 0x%08X (expect 0xFED019F5)\n",
              (unsigned int)(*(volatile uint32_t *)BOOT_ID_ADDR));
    cliPrintf("boot flag  : 0x%02X (bit0=1 -> bootloader)\n",
              (unsigned int)(*(volatile uint8_t *)BOOT_FLAG_ADDR));
    ret = true;
  }

  if (args->argc == 1 && args->isStr(0, "boot"))
  {
    if (resetSetBootMode(1U << MODE_BIT_BOOT) == false)
    {
      cliPrintf("[E_] boot flag 기록 실패\n");
    }
    else
    {
      cliPrintf("boot flag set, jumping to 19F5:FF11...\n");
      delay(100);
      resetToReset();
    }
    ret = true;
  }

  if (args->argc == 1 && args->isStr(0, "reset"))
  {
    cliPrintf("reset...\n");
    delay(100);
    resetToReset();
    ret = true;
  }

  if (ret == false)
  {
    cliPrintf("reset info\n");
    cliPrintf("reset boot\n");
    cliPrintf("reset reset\n");
  }
}
#endif

#endif
