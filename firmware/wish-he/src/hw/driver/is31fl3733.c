/*
 * is31fl3733.c — IS31FL3733 12x16 LED 드라이버 (CH32V305 I2C2 PB10/PB11 + DMA1_CH4)
 *
 *   - 부팅 시 PA11/PA12(SDB/LED 전원)를 HIGH 로 올리고 On/Off 마스크 · PWM 클리어 ·
 *     GCC · SSD=1 초기화 후 Page 1(PWM)에 고정한다.
 *   - 런타임 갱신은 192 B 전체 프레임을 tx_frame[193] 에 스냅샷 떠서 단일 I2C+DMA1_CH4
 *     트랜잭션(400 kHz 기준 ~4.4 ms)으로 비동기 송신한다.
 *     행별 분할 전송 시 하위 행(SW9..11)이 기아(starvation)로 R/G/B 어긋남이 생기는
 *     문제를 원천 차단하고, is31Update() 는 상태기계 1단계만 확인해 HE 스캔을 막지 않는다.
 */

#include "is31fl3733.h"

#ifdef _USE_HW_IS31FL3733

#include <string.h>
#include "cli.h"
#include "log.h"

#define IS31_REG_CMD            0xFD
#define IS31_REG_CMD_LOCK       0xFE
#define IS31_CMD_UNLOCK_KEY     0xC5

#define IS31_PAGE_CTRL          0x00   /* LED On/Off (0x00..0x17, 24 B) */
#define IS31_PAGE_PWM           0x01   /* PWM        (0x00..0xBF, 192 B) */
#define IS31_PAGE_FUNC          0x03   /* Function   (0x00 Config, 0x01 GCC, 0x0F/0x10 Pull) */

#define IS31_ROW_CNT            12U
#define IS31_COL_CNT            16U
#define IS31_PWM_BYTES          (IS31_ROW_CNT * IS31_COL_CNT)
#define IS31_CTRL_BYTES         (IS31_ROW_CNT * 2U)
#define IS31_ADDR_8B            ((uint8_t)(HW_IS31_I2C_ADDR << 1))
#define IS31_XFER_TIMEOUT_MS    50U
#define IS31_BUSY_TIMEOUT_MS    20U
#define IS31_RECOVER_COOLDOWN_MS 100U

typedef enum
{
  IS31_FSM_IDLE = 0,
  IS31_FSM_WAIT_SB,
  IS31_FSM_WAIT_ADDR,
  IS31_FSM_WAIT_DMA,
  IS31_FSM_WAIT_BTF,
} is31_fsm_t;

/* 보드별 LED 인덱스 -> (sw_base << 4) | cs 매핑 (rgb_config.c 제공) */
extern const uint8_t is31_led_map[HW_IS31_LED_CNT];

static bool       is_init          = false;
static uint8_t    on_off_mask[IS31_CTRL_BYTES];
static uint8_t    pwm_buf[IS31_PWM_BYTES];
static uint8_t    tx_frame[IS31_PWM_BYTES + 1U];  /* [0]=0x00 시작주소, [1..192]=PWM 192B */
static uint8_t    cur_gcc          = HW_IS31_GCC_DEFAULT;
static bool       is_dirty         = false;
static bool       flush_req        = false;
static is31_fsm_t fsm_state        = IS31_FSM_IDLE;
static uint32_t   fsm_start_ms     = 0;
static uint32_t   busy_start_ms    = 0;
static uint32_t   last_recover_ms  = 0;
static uint32_t   err_cnt          = 0;
static uint32_t   frame_cnt        = 0;


static void is31BusRecover(void);
static void is31InitI2c(void);
static void is31InitDma(void);
static bool is31WriteBlocking(uint8_t reg, const uint8_t *data, uint16_t len);
static bool is31SelectPage(uint8_t page);
static bool is31ConfigureChip(bool clear_pwm);
static void is31AbortAndRecover(void);
static void cliIs31(cli_args_t *args);


bool is31Init(void)
{
  cliAdd("is31", cliIs31);

  memset(pwm_buf,     0, sizeof(pwm_buf));
  memset(on_off_mask, 0, sizeof(on_off_mask));
  cur_gcc = HW_IS31_GCC_DEFAULT;

  /*
   * ★ Raven61 LED 전원 / IS31FL3733 SDB 핀 (PA11, PA12 = HIGH):
   *   CH32V305 의 USBHS 는 PB6/PB7 을 쓰므로 PA11/PA12 는 일반 GPIO 다.
   *   순정 Table A/C 는 PA11·PA12 를 Out_PP HIGH 로 두고, 부트로더·슬립(Table B)에서
   *   LOW 로 내린다. LOW 면 I2C(0x50) 는 ACK 하지만 LED 전류원이 하드웨어 차단된다.
   */
  {
    GPIO_InitTypeDef gpio = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    GPIO_SetBits(GPIOA, GPIO_Pin_11 | GPIO_Pin_12);
    gpio.GPIO_Pin   = GPIO_Pin_11 | GPIO_Pin_12;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &gpio);
  }

  is31BusRecover();
  is31InitI2c();
  is31InitDma();

  /* 실장된 LED(R/G/B 3채널)만 On/Off 비트=1 */
  for (uint32_t i = 0; i < HW_IS31_LED_CNT; i++)
  {
    uint8_t entry = is31_led_map[i];
    uint8_t sw    = (uint8_t)(entry >> 4);
    uint8_t cs    = (uint8_t)(entry & 0x0FU);

    for (uint8_t c = 0; c < 3U; c++)
    {
      uint8_t r = (uint8_t)(sw + c);
      if (r < IS31_ROW_CNT)
      {
        on_off_mask[r * 2U + (cs >> 3)] |= (uint8_t)(1U << (cs & 7U));
      }
    }
  }

  if (!is31ConfigureChip(true))
  {
    logPrintf("[E_] is31Init() NACK (addr 0x%02X)\n", (unsigned)HW_IS31_I2C_ADDR);
    return false;
  }

  delay(10);

  is_init       = true;
  is_dirty      = false;
  flush_req     = false;
  fsm_state     = IS31_FSM_IDLE;
  busy_start_ms = 0;

  logPrintf("[OK] is31Init() 0x%02X %d LEDs\n",
            (unsigned)HW_IS31_I2C_ADDR, (int)HW_IS31_LED_CNT);
  return true;
}

bool is31IsInit(void)
{
  return is_init;
}

void is31SetColor(uint16_t ch, uint8_t r, uint8_t g, uint8_t b)
{
  if (!is_init || ch >= HW_IS31_LED_CNT) return;

  uint8_t entry = is31_led_map[ch];
  uint8_t sw    = (uint8_t)(entry >> 4);
  uint8_t cs    = (uint8_t)(entry & 0x0FU);
  uint8_t idx_r = (uint8_t)(sw * IS31_COL_CNT + cs);
  uint8_t idx_g = (uint8_t)((sw + 1U) * IS31_COL_CNT + cs);
  uint8_t idx_b = (uint8_t)((sw + 2U) * IS31_COL_CNT + cs);

  if (pwm_buf[idx_r] != r) { pwm_buf[idx_r] = r; is_dirty = true; }
  if (pwm_buf[idx_g] != g) { pwm_buf[idx_g] = g; is_dirty = true; }
  if (pwm_buf[idx_b] != b) { pwm_buf[idx_b] = b; is_dirty = true; }
}

void is31SetColorAll(uint8_t r, uint8_t g, uint8_t b)
{
  for (uint16_t i = 0; i < HW_IS31_LED_CNT; i++)
  {
    is31SetColor(i, r, g, b);
  }
}

bool is31Refresh(void)
{
  if (!is_init) return false;
  if (!is_dirty) return true;

  flush_req = true;
  is_dirty  = false;
  return true;
}

void is31Update(void)
{
  if (!is_init) return;

  if (fsm_state != IS31_FSM_IDLE)
  {
    uint16_t sr1 = I2C2->STAR1;

    if ((sr1 & (I2C_STAR1_AF | I2C_STAR1_BERR | I2C_STAR1_ARLO)) != 0U)
    {
      is31AbortAndRecover();
      return;
    }
  }

  switch (fsm_state)
  {
    case IS31_FSM_IDLE:
      if (!flush_req)
      {
        busy_start_ms = 0;
        return;
      }

      /*
       * ★ CH32V305/STM32F1 I2C 에라타:
       *   직전 STOP 비트(CTLR1.STOP)나 BUSY 플래그가 남아 있을 때 START 를 쓰면
       *   I2C 상태기계가 영구 잠긴다. 둘 다 풀릴 때까지 기다리되, 20 ms 이상 고착되면
       *   버스 복구 + 칩 재초기화로 빠져나온다 (기존에는 IDLE 에서 타임아웃 없이 영구 정지).
       */
      if (((I2C2->STAR2 & I2C_STAR2_BUSY) != 0U) ||
          ((I2C2->CTLR1 & I2C_CTLR1_STOP) != 0U))
      {
        uint32_t now = millis();
        if (busy_start_ms == 0U)
        {
          busy_start_ms = now ? now : 1U;
        }
        else if ((now - busy_start_ms) >= IS31_BUSY_TIMEOUT_MS)
        {
          is31AbortAndRecover();
        }
        return;
      }
      busy_start_ms = 0;

      /* 전체 192 B 를 한 번에 스냅샷 떠서 12행 전부 같은 프레임으로 원자 송신 */
      tx_frame[0] = 0x00;
      memcpy(&tx_frame[1], pwm_buf, IS31_PWM_BYTES);
      flush_req    = false;

      fsm_start_ms = millis();
      I2C_GenerateSTART(I2C2, ENABLE);
      fsm_state = IS31_FSM_WAIT_SB;
      break;

    case IS31_FSM_WAIT_SB:
      if ((I2C2->STAR1 & I2C_STAR1_SB) != 0U)
      {
        I2C_Send7bitAddress(I2C2, IS31_ADDR_8B, I2C_Direction_Transmitter);
        fsm_state = IS31_FSM_WAIT_ADDR;
      }
      break;

    case IS31_FSM_WAIT_ADDR:
      if ((I2C2->STAR1 & I2C_STAR1_ADDR) != 0U)
      {
        /* ADDR 해제 전에 DMA 와 I2C_DMAEN 을 먼저 켜야 첫 TXE 에지를 놓치지 않는다 */
        DMA_Cmd(DMA1_Channel4, DISABLE);
        DMA1->INTFCR = DMA1_FLAG_TC4 | DMA1_FLAG_TE4;
        DMA1_Channel4->MADDR = (uint32_t)tx_frame;
        DMA1_Channel4->CNTR  = IS31_PWM_BYTES + 1U;
        DMA_Cmd(DMA1_Channel4, ENABLE);
        I2C_DMACmd(I2C2, ENABLE);

        (void)I2C2->STAR1;
        (void)I2C2->STAR2;

        fsm_state = IS31_FSM_WAIT_DMA;
      }
      break;

    case IS31_FSM_WAIT_DMA:
      if ((DMA1->INTFR & DMA1_FLAG_TE4) != 0U)
      {
        is31AbortAndRecover();
        return;
      }
      if ((DMA1->INTFR & DMA1_FLAG_TC4) != 0U)
      {
        DMA_Cmd(DMA1_Channel4, DISABLE);
        I2C_DMACmd(I2C2, DISABLE);
        DMA1->INTFCR = DMA1_FLAG_TC4 | DMA1_FLAG_TE4;
        fsm_state = IS31_FSM_WAIT_BTF;
      }
      break;

    case IS31_FSM_WAIT_BTF:
      if ((I2C2->STAR1 & I2C_STAR1_BTF) != 0U)
      {
        I2C_GenerateSTOP(I2C2, ENABLE);
        frame_cnt++;
        fsm_state     = IS31_FSM_IDLE;
        busy_start_ms = 0;
      }
      break;

    default:
      fsm_state = IS31_FSM_IDLE;
      break;
  }

  /* 플래시 쓰기 직후 완료된 전송을 불필요하게 깨지 않도록 완료 체크 뒤에 타임아웃 검사 */
  if (fsm_state != IS31_FSM_IDLE &&
      (millis() - fsm_start_ms) >= IS31_XFER_TIMEOUT_MS)
  {
    is31AbortAndRecover();
  }
}

uint32_t is31GetErrCnt(void)
{
  return err_cnt;
}

/* ------------------------------------------------------------------ *
 *  내부 — I2C2 · DMA1_CH4 · 버스 복구
 * ------------------------------------------------------------------ */

static void is31BusRecover(void)
{
  GPIO_InitTypeDef gpio = {0};

  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);

  GPIO_SetBits(GPIOB, GPIO_Pin_10 | GPIO_Pin_11);
  gpio.GPIO_Pin   = GPIO_Pin_10 | GPIO_Pin_11;
  gpio.GPIO_Mode  = GPIO_Mode_Out_OD;
  gpio.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(GPIOB, &gpio);

  for (uint32_t i = 0; i < 9U; i++)
  {
    GPIO_ResetBits(GPIOB, GPIO_Pin_10);
    delayUs(5);
    GPIO_SetBits(GPIOB, GPIO_Pin_10);
    delayUs(5);
  }
  GPIO_ResetBits(GPIOB, GPIO_Pin_11);
  delayUs(5);
  GPIO_SetBits(GPIOB, GPIO_Pin_10);
  delayUs(5);
  GPIO_SetBits(GPIOB, GPIO_Pin_11);
  delayUs(5);

  gpio.GPIO_Mode = GPIO_Mode_AF_OD;
  GPIO_Init(GPIOB, &gpio);
}

static void is31InitI2c(void)
{
  I2C_InitTypeDef i2c = {0};

  RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C2, ENABLE);
  I2C_DeInit(I2C2);

  i2c.I2C_ClockSpeed          = 400000U;
  i2c.I2C_Mode                = I2C_Mode_I2C;
  i2c.I2C_DutyCycle           = I2C_DutyCycle_2;
  i2c.I2C_OwnAddress1         = 0x00;
  i2c.I2C_Ack                 = I2C_Ack_Enable;
  i2c.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
  I2C_Init(I2C2, &i2c);
  I2C_Cmd(I2C2, ENABLE);
}

static void is31InitDma(void)
{
  DMA_InitTypeDef dma = {0};

  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);
  DMA_DeInit(DMA1_Channel4);

  dma.DMA_PeripheralBaseAddr = (uint32_t)&I2C2->DATAR;
  dma.DMA_MemoryBaseAddr     = (uint32_t)tx_frame;
  dma.DMA_DIR                = DMA_DIR_PeripheralDST;
  dma.DMA_BufferSize         = IS31_PWM_BYTES + 1U;
  dma.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
  dma.DMA_MemoryInc          = DMA_MemoryInc_Enable;
  dma.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
  dma.DMA_MemoryDataSize     = DMA_MemoryDataSize_Byte;
  dma.DMA_Mode               = DMA_Mode_Normal;
  dma.DMA_Priority           = DMA_Priority_Low;
  dma.DMA_M2M                = DMA_M2M_Disable;
  DMA_Init(DMA1_Channel4, &dma);
}

static bool is31WaitFlag(uint16_t mask, uint32_t timeout_us)
{
  uint32_t t0 = micros();

  while ((I2C2->STAR1 & mask) == 0U)
  {
    if ((I2C2->STAR1 & (I2C_STAR1_AF | I2C_STAR1_BERR | I2C_STAR1_ARLO)) != 0U)
    {
      return false;
    }
    if ((micros() - t0) >= timeout_us) return false;
  }
  return true;
}

static bool is31WriteBlocking(uint8_t reg, const uint8_t *data, uint16_t len)
{
  uint32_t t0 = micros();

  while ((I2C2->STAR2 & I2C_STAR2_BUSY) != 0U)
  {
    if ((micros() - t0) >= 2000U) return false;
  }

  I2C_GenerateSTART(I2C2, ENABLE);
  if (!is31WaitFlag(I2C_STAR1_SB, 1000U)) goto fail;

  I2C_Send7bitAddress(I2C2, IS31_ADDR_8B, I2C_Direction_Transmitter);
  if (!is31WaitFlag(I2C_STAR1_ADDR, 1000U)) goto fail;
  (void)I2C2->STAR1;
  (void)I2C2->STAR2;

  I2C2->DATAR = reg;
  for (uint16_t i = 0; i < len; i++)
  {
    if (!is31WaitFlag(I2C_STAR1_TXE, 1000U)) goto fail;
    I2C2->DATAR = data[i];
  }

  if (!is31WaitFlag(I2C_STAR1_BTF, 1000U)) goto fail;
  I2C_GenerateSTOP(I2C2, ENABLE);
  return true;

fail:
  I2C2->STAR1 &= (uint16_t)~(I2C_STAR1_AF | I2C_STAR1_BERR | I2C_STAR1_ARLO);
  I2C_GenerateSTOP(I2C2, ENABLE);
  return false;
}

static bool is31SelectPage(uint8_t page)
{
  uint8_t key = IS31_CMD_UNLOCK_KEY;
  if (!is31WriteBlocking(IS31_REG_CMD_LOCK, &key, 1)) return false;
  return is31WriteBlocking(IS31_REG_CMD, &page, 1);
}

static bool is31ConfigureChip(bool clear_pwm)
{
  uint8_t val;

  /* Page 0: LED On/Off 설정 */
  if (!is31SelectPage(IS31_PAGE_CTRL) ||
      !is31WriteBlocking(0x00, on_off_mask, sizeof(on_off_mask)))
  {
    return false;
  }

  /* Page 1: 부팅 시 PWM 전체 0 초기화 */
  if (clear_pwm)
  {
    uint8_t zero16[IS31_COL_CNT];
    memset(zero16, 0, sizeof(zero16));

    if (!is31SelectPage(IS31_PAGE_PWM)) return false;
    for (uint8_t r = 0; r < IS31_ROW_CNT; r++)
    {
      if (!is31WriteBlocking((uint8_t)(r * IS31_COL_CNT), zero16, sizeof(zero16)))
        return false;
    }
  }

  /* Page 3: 풀업/풀다운 끔, GCC 설정, SSD=1 정상 동작 */
  if (!is31SelectPage(IS31_PAGE_FUNC)) return false;
  val = 0x00;
  if (!is31WriteBlocking(0x0F, &val, 1)) return false;
  if (!is31WriteBlocking(0x10, &val, 1)) return false;
  val = cur_gcc;
  if (!is31WriteBlocking(0x01, &val, 1)) return false;
  val = 0x01;
  if (!is31WriteBlocking(0x00, &val, 1)) return false;

  /* 런타임 PWM DMA 가 페이지 전환 없이 바로 쓰도록 Page 1 에 고정 */
  return is31SelectPage(IS31_PAGE_PWM);
}

static void is31AbortAndRecover(void)
{
  uint32_t now = millis();

  err_cnt++;
  DMA_Cmd(DMA1_Channel4, DISABLE);
  I2C_DMACmd(I2C2, DISABLE);
  DMA1->INTFCR = DMA1_FLAG_TC4 | DMA1_FLAG_TE4;
  I2C2->STAR1 &= (uint16_t)~(I2C_STAR1_AF | I2C_STAR1_BERR | I2C_STAR1_ARLO);

  /* 연속 장애 시 HE 스캔을 막지 않도록 복구는 최소 100 ms 간격으로 제한 */
  if ((now - last_recover_ms) >= IS31_RECOVER_COOLDOWN_MS || last_recover_ms == 0U)
  {
    last_recover_ms = now ? now : 1U;
    is31BusRecover();
    is31InitI2c();
    is31InitDma();
    (void)is31ConfigureChip(false);
  }
  else
  {
    I2C_GenerateSTOP(I2C2, ENABLE);
  }

  fsm_state     = IS31_FSM_IDLE;
  busy_start_ms = 0;
  flush_req     = true;   /* 복구 직후 최신 프레임을 다시 송신 */
}

static void cliIs31(cli_args_t *args)
{
  if (args->argc == 2 && args->isStr(0, "gcc"))
  {
    uint32_t v = args->getData(1);
    uint8_t  g = (v > 255U) ? 255U : (uint8_t)v;
    /* 진행 중인 DMA 프레임이 끝난 뒤 Page 3 GCC(0x01)를 갱신하고 Page 1 로 복귀한다 */
    uint32_t t0 = millis();
    while (fsm_state != IS31_FSM_IDLE && (millis() - t0) < 100U) is31Update();
    cur_gcc = g;
    bool ok = is31SelectPage(IS31_PAGE_FUNC) &&
              is31WriteBlocking(0x01, &cur_gcc, 1) &&
              is31SelectPage(IS31_PAGE_PWM);
    cliPrintf("is31 gcc=%d (%s)\n", (int)cur_gcc, ok ? "OK" : "E_");
    return;
  }

  cliPrintf("is31 init=%d frames=%u err=%u fsm=%d SR=0x%X/0x%X CR1=0x%X\n",
            (int)is_init, (unsigned)frame_cnt, (unsigned)err_cnt, (int)fsm_state,
            (unsigned)I2C2->STAR1, (unsigned)I2C2->STAR2, (unsigned)I2C2->CTLR1);
}

#endif
