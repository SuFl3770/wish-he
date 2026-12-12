/*
 * flash_ch32.c — CH32V305 내장 플래시 드라이버 (256 B 고속 소거/기록)
 *
 * custom-firmware.md §1 · §2.4 안전 규율:
 *   - 0x08000000 ~ 0x08004FFF (부트로더) 와 0x08005000 ~ 0x0801FFFF (앱) 및
 *     0x08020000 ~ 0x08023FFF (신원·순정 설정) 은 일반 flashErase/flashWrite 로
 *     절대 건드리지 못하게 하한(HW_FLASH_USER_BEGIN = 0x024000)을 강제한다.
 *   - 상한도 실기 확인 범위 0x040000 (256 KB) 으로 묶는다.
 *   - 부트 플래그(0x020100) RMW 는 reset_ch32.c 전용 flashWriteBootFlagPage() 로만 허용한다.
 */

#include "flash.h"


#ifdef _USE_HW_FLASH

#include "cli.h"
#include "log.h"

#define FLASH_BASE_ADDR       0x08000000UL
#define FLASH_LIMIT_SIZE      0x00040000UL   /* 256 KB 상한 (custom-firmware.md §1) */
#define FLASH_BOOT_FLAG_OFF   0x00020100UL   /* 전역 설정 페이지 (bit0 = 업데이트 진입) */

static bool              is_init  = false;
static volatile uint32_t err_step = 0;       /* 1=range 2=erase 3=program */
static volatile uint32_t err_stat = 0;
static volatile bool     is_busy  = false;

#if CLI_USE(HW_FLASH)
static void cliFlash(cli_args_t *args);
#endif


static bool flashPageEraseRaw(uint32_t page_off)
{
  uint32_t mask;

  is_busy = true;
  mask = disable_global_irq(CSR_MSTATUS_MIE_MASK);

  FLASH_Unlock_Fast();
  FLASH_ErasePage_Fast(FLASH_BASE_ADDR + page_off);
  FLASH_Lock_Fast();
  FLASH_Lock();

  restore_global_irq(mask);
  is_busy = false;

  return true;
}

static bool flashPageProgramRaw(uint32_t page_off, const uint32_t page_words[64])
{
  uint32_t mask;

  is_busy = true;
  mask = disable_global_irq(CSR_MSTATUS_MIE_MASK);

  FLASH_Unlock_Fast();
  FLASH_ProgramPage_Fast(FLASH_BASE_ADDR + page_off, (uint32_t *)page_words);
  FLASH_Lock_Fast();
  FLASH_Lock();

  restore_global_irq(mask);
  is_busy = false;

  return true;
}


bool flashInit(void)
{
  is_init = true;

#if CLI_USE(HW_FLASH)
  cliAdd("flash", cliFlash);
#endif

  logPrintf("[OK] flashInit() CH32 fast 256B\n");

  return is_init;
}

bool flashRead(uint32_t addr, uint8_t *p_data, uint32_t length)
{
  if (p_data == NULL || length == 0) return false;
  if (addr > FLASH_LIMIT_SIZE || length > (FLASH_LIMIT_SIZE - addr)) return false;

  memcpy(p_data, (const void *)(FLASH_BASE_ADDR + addr), length);

  return true;
}

bool flashErase(uint32_t addr, uint32_t length)
{
  if (is_init == false || length == 0) return false;

  /* 하드 하한/상한 가드 — 부트로더·앱·순정 설정 보호 */
  if (addr < HW_FLASH_USER_BEGIN || addr >= FLASH_LIMIT_SIZE ||
      length > (FLASH_LIMIT_SIZE - addr))
  {
    err_step = 1;
    err_stat = addr;
    return false;
  }

  uint32_t start = addr & ~(HW_FLASH_PAGE_SIZE - 1UL);
  uint32_t end   = (addr + length + HW_FLASH_PAGE_SIZE - 1UL) & ~(HW_FLASH_PAGE_SIZE - 1UL);

  if (end > FLASH_LIMIT_SIZE)
  {
    err_step = 1;
    err_stat = end;
    return false;
  }

  for (uint32_t p = start; p < end; p += HW_FLASH_PAGE_SIZE)
  {
    err_step = 2;
    flashPageEraseRaw(p);
  }

  err_step = 0;
  err_stat = 0;
  return true;
}

bool flashWrite(uint32_t addr, const uint8_t *p_data, uint32_t length)
{
  uint32_t page_buf[HW_FLASH_PAGE_SIZE / 4];

  if (is_init == false || p_data == NULL || length == 0) return false;

  if (addr < HW_FLASH_USER_BEGIN || addr >= FLASH_LIMIT_SIZE ||
      length > (FLASH_LIMIT_SIZE - addr))
  {
    err_step = 1;
    err_stat = addr;
    return false;
  }

  uint32_t cur = addr;
  uint32_t rem = length;
  const uint8_t *src = p_data;

  while (rem > 0)
  {
    uint32_t page_off = cur & ~(HW_FLASH_PAGE_SIZE - 1UL);
    uint32_t in_off   = cur - page_off;
    uint32_t chunk    = HW_FLASH_PAGE_SIZE - in_off;
    if (chunk > rem) chunk = rem;

    if (in_off == 0 && chunk == HW_FLASH_PAGE_SIZE)
    {
      memcpy(page_buf, src, HW_FLASH_PAGE_SIZE);
    }
    else
    {
      memcpy(page_buf, (const void *)(FLASH_BASE_ADDR + page_off), HW_FLASH_PAGE_SIZE);
      memcpy(((uint8_t *)page_buf) + in_off, src, chunk);
    }

    err_step = 3;
    flashPageProgramRaw(page_off, page_buf);

    if (memcmp((const void *)(FLASH_BASE_ADDR + cur), src, chunk) != 0)
    {
      err_stat = cur;
      return false;
    }

    cur += chunk;
    src += chunk;
    rem -= chunk;
  }

  err_step = 0;
  err_stat = 0;
  return true;
}

/*
 * reset_ch32.c 전용 — 0x08020100 페이지 byte0 bit0 만 세우고 RMW 한다.
 * 이 주소 외에는 절대 쓰지 않는다.
 */
bool flashSetBootFlagBit(void)
{
  uint32_t page_buf[HW_FLASH_PAGE_SIZE / 4];
  uint8_t *bytes = (uint8_t *)page_buf;

  memcpy(page_buf, (const void *)(FLASH_BASE_ADDR + FLASH_BOOT_FLAG_OFF), HW_FLASH_PAGE_SIZE);
  bytes[0] |= 0x01U;

  flashPageEraseRaw(FLASH_BOOT_FLAG_OFF);
  flashPageProgramRaw(FLASH_BOOT_FLAG_OFF, page_buf);

  return ((*(volatile uint8_t *)(FLASH_BASE_ADDR + FLASH_BOOT_FLAG_OFF)) & 0x01U) != 0;
}

bool     flashIsReady(void)      { return is_init && !is_busy; }
uint32_t flashGetErrStep(void)   { return err_step; }
uint32_t flashGetErrStatus(void) { return err_stat; }


#if CLI_USE(HW_FLASH)
static void cliFlash(cli_args_t *args)
{
  bool ret = false;

  if (args->argc == 1 && args->isStr(0, "info"))
  {
    cliPrintf("init        : %d (CH32 fast 256B)\n", is_init);
    cliPrintf("user begin  : 0x%06X .. 0x%06X\n",
              (unsigned)HW_FLASH_USER_BEGIN, (unsigned)FLASH_LIMIT_SIZE);
    cliPrintf("err step    : %d  (1=range 2=erase 3=program)\n", (int)err_step);
    cliPrintf("err status  : 0x%X\n", (unsigned)err_stat);
    ret = true;
  }

  if (args->argc == 3 && args->isStr(0, "read"))
  {
    uint32_t addr = args->getData(1);
    uint32_t len  = args->getData(2);
    uint8_t  buf[16];

    for (uint32_t i = 0; i < len; i += 16)
    {
      uint32_t n = ((len - i) > 16) ? 16 : (len - i);

      if (flashRead(addr + i, buf, n) == false)
      {
        cliPrintf("[E_] 범위 초과\n");
        break;
      }
      cliPrintf("0x%06X  ", (unsigned)(addr + i));
      for (uint32_t k = 0; k < n; k++) cliPrintf("%02X ", buf[k]);
      cliPrintf("\n");
    }
    ret = true;
  }

  if (args->argc == 2 && args->isStr(0, "erase"))
  {
    uint32_t addr = args->getData(1);

    if (addr < HW_FLASH_USER_BEGIN || addr >= FLASH_LIMIT_SIZE)
    {
      cliPrintf("[E_] 0x%06X ~ 0x%06X 범위만 지울 수 있다\n",
                (unsigned)HW_FLASH_USER_BEGIN, (unsigned)FLASH_LIMIT_SIZE);
    }
    else
    {
      uint32_t t  = millis();
      bool     ok = flashErase(addr, HW_FLASH_SECTOR_SIZE);

      cliPrintf("erase 0x%06X : %s (%d ms)\n", (unsigned)addr,
                ok ? "OK" : "E_", (int)(millis() - t));
    }
    ret = true;
  }

  if (ret == false)
  {
    cliPrintf("flash info\n");
    cliPrintf("flash read  [addr] [len]\n");
    cliPrintf("flash erase [addr]\n");
  }
}
#endif

#endif
