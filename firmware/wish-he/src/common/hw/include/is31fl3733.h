/*
 * is31fl3733.h — IS31FL3733 12x16 LED 매트릭스 드라이버 (CH32V305 I2C2 + DMA1_CH4)
 */
#ifndef IS31FL3733_H_
#define IS31FL3733_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "hw_def.h"

#ifdef _USE_HW_IS31FL3733

bool     is31Init(void);
bool     is31IsInit(void);
void     is31SetColor(uint16_t ch, uint8_t r, uint8_t g, uint8_t b);
void     is31SetColorAll(uint8_t r, uint8_t g, uint8_t b);
bool     is31Refresh(void);
void     is31Update(void);
uint32_t is31GetErrCnt(void);

#endif

#ifdef __cplusplus
}
#endif

#endif
