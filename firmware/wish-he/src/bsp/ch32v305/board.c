/*
 * board.c — CH32V305RBT6 (Raven61) 보드 초기화
 *
 * 클럭(HSE 8MHz x 18 = 144MHz, APB1 = 72MHz, APB2 = 144MHz)은 startup 의
 * SystemInit() 이 이미 잡아 두었다. 여기서는 주변장치 클럭과 USBHS PHY 클럭,
 * 그리고 MUX 공통 INH(PC3=0) 기본 상태만 맞춘다.
 */

#include "board.h"


void board_init(void)
{
  SystemCoreClockUpdate();
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

  /* GPIOA/B/C · AFIO 클럭 (MUX, ADC, I2C2 공통) */
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                         RCC_APB2Periph_GPIOB |
                         RCC_APB2Periph_GPIOC |
                         RCC_APB2Periph_AFIO, ENABLE);

  /* PC3 = 아날로그 MUX 공통 INH (active-low). 항상 0 으로 고정한다. */
  {
    GPIO_InitTypeDef gpio = {0};

    GPIO_ResetBits(GPIOC, GPIO_Pin_3);
    gpio.GPIO_Pin   = GPIO_Pin_3;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC, &gpio);
  }
}

/*
 * USBHS 480MHz PHY + 컨트롤러 클럭 초기화.
 *
 * custom-firmware.md §8:
 *   - 소스 HSE (8 MHz), 분주 /2 = 기준 4 MHz -> 내장 480 MHz PHY PLL
 *   - RCC->AHBPCENR bit11 (RCC_AHBPeriph_USBHS) 로 USBHS 클럭 활성화
 *
 * CherryUSB usb_dc_usbhs.c 의 usb_dc_init() 이 usb_dc_low_level_init() 을 부른다.
 */
void board_init_usb_hs(void)
{
  /* 부트로더가 남긴 USBHS 컨트롤러 상태를 깨끗이 리셋한다 */
  RCC_AHBPeriphResetCmd(RCC_AHBPeriph_USBHS, ENABLE);
  RCC_AHBPeriphResetCmd(RCC_AHBPeriph_USBHS, DISABLE);

  /* WCH 표준 USBHS 클럭 시퀀스: 48MHz 소스를 USBPHY 로, HSE 8MHz / 2 = 4MHz 기준 */
  RCC_USBCLK48MConfig(RCC_USBCLK48MCLKSource_USBPHY);
  RCC_USBHSPLLCLKConfig(RCC_HSBHSPLLCLKSource_HSE);
  RCC_USBHSConfig(RCC_USBPLL_Div2);
  RCC_USBHSPLLCKREFCLKConfig(RCC_USBHSPLLCKREFCLK_4M);
  RCC_USBHSPHYPLLALIVEcmd(ENABLE);
  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_USBHS, ENABLE);

  /* USBHS PHY PLL 안정화 대기 (~200 us) */
  for (volatile uint32_t i = 0; i < 8000; i++)
  {
  }

  NVIC_ClearPendingIRQ(USBHS_IRQn);
  NVIC_SetPriority(USBHS_IRQn, 1 << 4);
  NVIC_EnableIRQ(USBHS_IRQn);
}

void usb_dc_low_level_init(void)
{
  board_init_usb_hs();
}

void usb_dc_low_level_deinit(void)
{
  NVIC_DisableIRQ(USBHS_IRQn);
  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_USBHS, DISABLE);
}
