#ifndef EE_USER_H_
#define EE_USER_H_

#include "quantum.h"
#include "socd.h"
#include "ghost.h"
#include "taphold.h"

#define USER_MAGIC    0x5D

/* RGB_MATRIX_ENABLE 꺼짐(3단계)에서도 프로파일 조명 8B x 4 자리를 미리 보존한다 */
typedef struct PACKED
{
#ifdef RGB_MATRIX_ENABLE
  rgb_config_t rgb[KEYMAP_PROFILE_COUNT];
#else
  uint8_t      rgb[KEYMAP_PROFILE_COUNT][8];
#endif
  uint8_t      user_magic;
  uint8_t      hold_okp[KEYMAP_PROFILE_COUNT];
  uint16_t     tapping_term[KEYMAP_PROFILE_COUNT];
  socd_cfg_t   socd[KEYMAP_PROFILE_COUNT][SOCD_PAIR_CNT];
  ghost_cfg_t  ghost[KEYMAP_PROFILE_COUNT];
} ee_user_t;

#define EE_USER(field)                                                         \
  ((void *)((uint32_t)EECONFIG_USER_DATABLOCK + offsetof(ee_user_t, field)))

#define EE_USER_MAGIC           EE_USER(user_magic)
#define EE_USER_RGB(p)          EE_USER(rgb[p])
#define EE_USER_HOLD_OKP(p)     EE_USER(hold_okp[p])
#define EE_USER_TAPPING_TERM(p) EE_USER(tapping_term[p])
#define EE_USER_SOCD(p, i)      EE_USER(socd[p][i])
#define EE_USER_GHOST(p)        EE_USER(ghost[p])

_Static_assert(sizeof(ee_user_t) <= EECONFIG_USER_DATA_SIZE,
               "사용자 영역 항목이 EECONFIG_USER_DATA_SIZE 를 넘는다");
_Static_assert(offsetof(ee_user_t, rgb) == 0,
               "조명 칸은 맨 앞을 지켜야 한다");

#endif
