/*
 * keys_stub.c — 1단계 브링업(HW_BRINGUP=1) 전용 최소 스텁.
 *
 * USBHS · CDC CLI · Flash · Reset(부트로더 왕복) 만 먼저 검증할 때
 * hid_if.c / hid_exk_if.c / hid_trk_if.c 를 손대지 않고 링크하기 위한 자리표시자다.
 * 2단계(HE 스캔 이식)부터는 실제 keys.c 로 대체된다.
 */

#include "keys.h"
#include "layout.h"

#ifdef _USE_HW_KEYS

bool     keysInit(void)                               { return true; }
bool     keysUpdate(void)                             { return true; }
uint16_t keysGetRaw(uint8_t step, uint8_t ch)         { (void)step; (void)ch; return 0; }
void     keysGetStat(keys_stat_t *p)                  { if (p) memset(p, 0, sizeof(*p)); }
void     keysClearStat(void)                          {}
uint32_t keysGetKeyCount(void)                        { return KEYS_LAYOUT_KEY_CNT; }
uint32_t keysGetScanTime(void)                        { return 0; }
bool     keysIsReportEnabled(void)                    { return false; }
bool     keysCalibrate(void)                          { return true; }
uint8_t  keysProfGet(void)                            { return 0; }
uint8_t  keysProfCount(void)                          { return 1; }
void     keysCfgTouch(void)                           {}
void     keysCfgUpdate(void)                          {}
bool     keysProfSelect(uint8_t idx)                  { (void)idx; return false; }
uint8_t  keysProfGetReq(void)                         { return 0; }
void     keysIsrEnter(void)                           {}
void     keysIsrExit(void)                            {}
uint32_t keysGetDeferCount(void)                      { return 0; }
void     keysLatArm(void)                             {}
void     keysInjectDepth(uint8_t s, uint8_t c, uint16_t u) { (void)s; (void)c; (void)u; }
void     keysLatMarkTask(void)                        {}
void     keysLatMarkScan(void)                        {}
void     keysLatMarkConv(void)                        {}
void     keysLatMarkAct(void)                         {}
void     keysLatMarkArmed(void)                       {}
void     keysLatMarkSent(void)                        {}
void     keysLatMarkLed(void)                         {}
void     keysLatClear(void)                           {}
bool     keysProfSave(void)                           { return true; }
void     keysProfTouch(void)                          {}
__WEAK void keysProfChanged_kb(uint8_t idx)           { (void)idx; }
__WEAK void keysProfUpdate_kb(void)                   {}
bool     keysProfSet(uint8_t idx)                     { (void)idx; return false; }
bool     keysProfCopy(uint8_t dst)                    { (void)dst; return false; }
void     keysCalStart(void)                           {}
void     keysCalCancel(void)                          {}
void     keysCalCollect(void)                         {}
bool     keysCalIsActive(void)                        { return false; }
void     keysCalHostTick(void)                        {}
uint32_t keysCalTotal(void)                           { return KEYS_LAYOUT_KEY_CNT; }
uint32_t keysCalDone(void)                            { return 0; }
uint32_t keysCalBitmap(uint8_t *b, uint32_t l)        { if (b && l) memset(b, 0, l); return 0; }
uint32_t keysCalStrokes(uint32_t s, uint16_t *o, uint32_t m) { (void)s; (void)o; (void)m; return 0; }
bool     keysCalSave(uint32_t *d, uint32_t *sk)       { if (d) *d = 0; if (sk) *sk = 0; return true; }
bool     keysGetPressed(uint16_t r, uint16_t c)       { (void)r; (void)c; return false; }
bool     keysIsPresent(uint16_t r, uint16_t c)        { return (r < KEYS_LAYOUT_ROWS && c < KEYS_LAYOUT_COLS) && ((keys_present[r] & (1U << c)) != 0); }
uint8_t  keysGetKeycode(uint16_t r, uint16_t c)       { return (r < KEYS_LAYOUT_ROWS && c < KEYS_LAYOUT_COLS) ? keys_keymap[r][c] : 0; }
uint16_t keysGetRow(uint16_t r)                       { (void)r; return 0; }
uint16_t keysGetBase(uint8_t s, uint8_t c)            { (void)s; (void)c; return 0; }
int32_t  keysGetDelta(uint8_t s, uint8_t c)           { (void)s; (void)c; return 0; }
uint16_t keysGetTravelUm(uint16_t r, uint16_t c)      { (void)r; (void)c; return 340; }
uint16_t keysGetDepthUm(uint16_t r, uint16_t c)       { (void)r; (void)c; return 0; }
uint8_t  keysGetLevel8(uint16_t r, uint16_t c)        { (void)r; (void)c; return 0; }
uint16_t keysGetPressUm(void)                         { return 100; }
uint16_t keysGetReleaseUm(void)                       { return 60; }
uint8_t  keysGetSwitchType(void)                      { return 0; }
void     keysSetPressUm(uint16_t u)                   { (void)u; }
void     keysSetReleaseUm(uint16_t u)                 { (void)u; }
void     keysSetSwitchType(uint8_t t)                 { (void)t; }
bool     keysSave(void)                               { return true; }
uint32_t keysGetKeyCfg(uint32_t i, uint8_t *b, uint32_t l)       { (void)i; if (b && l) memset(b, 0, l); return 0; }
bool     keysSetKeyCfg(uint32_t i, const uint8_t *b, uint32_t l) { (void)i; (void)b; (void)l; return false; }
uint32_t    keysGetSwitchCount(void)                  { return 1; }
uint32_t    keysGetSwitchGenericCount(void)           { return 0; }
const char *keysGetSwitchName(uint32_t i)             { (void)i; return "BRINGUP"; }
uint16_t    keysGetSwitchTravelUm(uint32_t i)         { (void)i; return 340; }
uint16_t    keysGetSwitchFluxRest(uint32_t i)         { (void)i; return 160; }
uint16_t    keysGetSwitchFluxBottom(uint32_t i)       { (void)i; return 720; }
uint32_t keysSwCustomCount(void)                      { return 0; }
bool     keysSwCustomGet(uint32_t s, keys_sw_info_t *p)       { (void)s; (void)p; return false; }
bool     keysSwCustomSet(uint32_t s, const keys_sw_info_t *p) { (void)s; (void)p; return false; }
void     keysSwUpdate(void)                           {}
uint16_t keysGetRtPressUm(void)                       { return 30; }
uint16_t keysGetRtReleaseUm(void)                     { return 30; }
uint16_t keysGetBottomUm(void)                        { return 0; }
uint16_t keysGetDeadUm(void)                          { return 0; }
uint8_t  keysGetRtFlags(void)                         { return 0; }
void     keysSetRtPressUm(uint16_t u)                 { (void)u; }
void     keysSetRtReleaseUm(uint16_t u)               { (void)u; }
void     keysSetBottomUm(uint16_t u)                  { (void)u; }
void     keysSetDeadUm(uint16_t u)                    { (void)u; }
void     keysSetRtFlags(uint8_t f)                    { (void)f; }
uint32_t       keysGetLayoutCount(void)               { return KEYS_LAYOUT_KEY_CNT; }
const uint8_t *keysGetLayoutEntry(uint32_t idx)       { return (idx < KEYS_LAYOUT_KEY_CNT) ? keys_geo[idx] : NULL; }

#endif
