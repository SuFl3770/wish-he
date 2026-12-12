/*
 * uart_ch32.c — Raven61 가상 UART (USB CDC 단일 채널)
 *
 * Raven61 에는 물리 디버그 UART 헤더가 없으므로 모든 콘솔·로그를 USB CDC 로 보낸다.
 */

#include "uart.h"


#ifdef _USE_HW_UART

#include "cli.h"
#if HW_USE_CDC == 1
#include "cdc.h"
#endif

typedef struct
{
  bool           is_open;
  uint32_t       baud;
  uint32_t       rx_cnt;
  uint32_t       tx_cnt;
  uart_driver_t *p_driver;
} uart_tbl_t;

static bool       is_init = false;
static uart_tbl_t uart_tbl[UART_MAX_CH];

#if CLI_USE(HW_UART)
static void cliUart(cli_args_t *args);
#endif


bool uartInit(void)
{
  for (int i = 0; i < UART_MAX_CH; i++)
  {
    uart_tbl[i].is_open  = false;
    uart_tbl[i].baud     = 115200;
    uart_tbl[i].rx_cnt   = 0;
    uart_tbl[i].tx_cnt   = 0;
    uart_tbl[i].p_driver = NULL;
  }

  is_init = true;

#if CLI_USE(HW_UART)
  cliAdd("uart", cliUart);
#endif

  return true;
}

bool uartDeInit(void)   { return true; }
bool uartIsInit(void)   { return is_init; }

bool uartOpen(uint8_t ch, uint32_t baud)
{
  if (ch >= UART_MAX_CH) return false;

  if (uart_tbl[ch].p_driver != NULL)
  {
    uart_tbl[ch].baud    = baud;
    uart_tbl[ch].is_open = uart_tbl[ch].p_driver->open(baud);
    return uart_tbl[ch].is_open;
  }

  uart_tbl[ch].baud    = baud;
  uart_tbl[ch].is_open = true;
  return true;
}

bool uartIsOpen(uint8_t ch)
{
  if (ch >= UART_MAX_CH) return false;
  return uart_tbl[ch].is_open;
}

bool uartSetDriver(uint8_t ch, uart_driver_t *p_driver)
{
  if (ch >= UART_MAX_CH) return false;
  uart_tbl[ch].p_driver = p_driver;
  return true;
}

bool uartClose(uint8_t ch)
{
  if (ch >= UART_MAX_CH) return false;
  uart_tbl[ch].is_open = false;
  return true;
}

uint32_t uartAvailable(uint8_t ch)
{
  if (ch >= UART_MAX_CH || uart_tbl[ch].is_open == false) return 0;

  if (uart_tbl[ch].p_driver != NULL)
  {
    return uart_tbl[ch].p_driver->available();
  }
#if HW_USE_CDC == 1
  if (ch == HW_UART_CH_USB) return cdcAvailable();
#endif
  return 0;
}

bool uartFlush(uint8_t ch)
{
  if (ch >= UART_MAX_CH) return false;

  if (uart_tbl[ch].p_driver != NULL)
  {
    return uart_tbl[ch].p_driver->flush();
  }
#if HW_USE_CDC == 1
  if (ch == HW_UART_CH_USB)
  {
    uint32_t pre_time = millis();
    while (uartAvailable(ch) > 0)
    {
      if (millis() - pre_time >= 10) break;
      uartRead(ch);
    }
    return true;
  }
#endif
  return true;
}

uint8_t uartRead(uint8_t ch)
{
  uint8_t ret = 0;

  if (ch >= UART_MAX_CH || uart_tbl[ch].is_open == false) return 0;

  if (uart_tbl[ch].p_driver != NULL)
  {
    return uart_tbl[ch].p_driver->read();
  }
#if HW_USE_CDC == 1
  if (ch == HW_UART_CH_USB)
  {
    ret = cdcRead();
    uart_tbl[ch].rx_cnt++;
    return ret;
  }
#endif
  return 0;
}

uint32_t uartWrite(uint8_t ch, uint8_t *p_data, uint32_t length)
{
  uint32_t ret = 0;

  if (ch >= UART_MAX_CH || uart_tbl[ch].is_open == false) return 0;

  if (uart_tbl[ch].p_driver != NULL)
  {
    return uart_tbl[ch].p_driver->write(p_data, length);
  }
#if HW_USE_CDC == 1
  if (ch == HW_UART_CH_USB)
  {
    ret = cdcWrite(p_data, length);
    uart_tbl[ch].tx_cnt += ret;
    return ret;
  }
#endif
  return 0;
}

uint32_t uartPrintf(uint8_t ch, const char *fmt, ...)
{
  char buf[160];
  va_list args;
  int len;

  va_start(args, fmt);
  len = vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);

  if (len <= 0) return 0;
  if ((uint32_t)len >= sizeof(buf)) len = (int)sizeof(buf) - 1;

  return uartWrite(ch, (uint8_t *)buf, (uint32_t)len);
}

uint32_t uartGetBaud(uint8_t ch)
{
  if (ch >= UART_MAX_CH) return 0;
#if HW_USE_CDC == 1
  if (ch == HW_UART_CH_USB) return cdcGetBaud();
#endif
  return uart_tbl[ch].baud;
}

uint32_t uartGetRxCnt(uint8_t ch)
{
  if (ch >= UART_MAX_CH) return 0;
  return uart_tbl[ch].rx_cnt;
}

uint32_t uartGetTxCnt(uint8_t ch)
{
  if (ch >= UART_MAX_CH) return 0;
  return uart_tbl[ch].tx_cnt;
}

#if CLI_USE(HW_UART)
static void cliUart(cli_args_t *args)
{
  if (args->argc == 1 && args->isStr(0, "info"))
  {
    cliPrintf("ch0 USB(CDC) : %d bps, open %d, rx %d, tx %d\n",
              (int)uartGetBaud(0), uart_tbl[0].is_open,
              (int)uart_tbl[0].rx_cnt, (int)uart_tbl[0].tx_cnt);
    return;
  }
  cliPrintf("uart info\n");
}
#endif

#endif
