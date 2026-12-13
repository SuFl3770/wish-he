# wish-he — Raven61 (CH32V305RBT6) Port

**Raven61 HE** (`CH32V305RBT6`)에 이식한 기록을 서술한 보고서입니다.

---

## 주요 PCB 사양 

| 항목 | 사양 / 실측값 |
|---|---|
| MCU | WCH `CH32V305RBT6` (144 MHz RISC-V, 제로웨이트 Flash 128 KB / 총 256 KB, SRAM 32 KB) |
| 키 / RGB | 61키 (8 MUX × Dual ADC1+ADC2 4+4) · 61 RGB LED (`IS31FL3733`, I2C2 + DMA1_CH4) |
| 스캔레이트 / USB 폴링 | **~3.44 kHz** (`291 µs`, 전 키 무간섭 풀스트로크) · **8 kHz USB HS** (`125 µs`, `0483:5309`) |
| 펌웨어 용량 (`HW_KEYS_CLI=1` 기준) | Flash **97.0 KB / 108 KB (87.7%)**, RAM **28.6 KB / 32 KB (87.3%)** |

---

## Flash 메모리 맵

```text
0x08000000 ~ 0x08004FFF  ( 20 KB)  순정 부트로더 (19F5:FF11, 순정 보존 · Esc 강제 진입)
0x08005000 ~ 0x0801FFFF  (108 KB)  wish-he 앱 영역 (제로웨이트 영역)
0x08020000 ~ 0x080202FF  (768 B )  부트로더 신원 태그(0xFED019F5) 및 진입 플래그
0x08020300 ~ 0x080204FF  (512 B )  순정 공장 보정표 (읽기 전용 참조)
0x08024000 ~ 0x0803FFFF  (112 KB)  wish-he 보정 · 설정 · 스위치 · QMK EEPROM
```

---

## 빌드 방법

### 준비물
- RISC-V GCC 툴체인 (xPack `riscv-none-elf-gcc` 15.2.0 기준)
- CMake (3.13+) · Ninja · Python 3

### 구성 및 빌드 (`firmware/wish-he`)
```powershell
# 기본 빌드 (경량 CLI 기본값: HW_KEYS_CLI=1)
cmake -G Ninja -DHW_KEYBOARD=raven61-he -DHW_BOARD=raven61-he -S . -B build/raven61-he
cmake --build build/raven61-he
```
- Git Bash / WSL 환경에서는 `tools/build.sh raven61-he` (클린 빌드: `tools/build.sh raven61-he -c`) 사용 가능
- 플래싱 산출물: `build/raven61-he/raven61-he-tag.bin` (`111,104 B`, 부트로더 검증 태그 포함)

### 주요 CMake 옵션
| 옵션 | 기본값 (`raven61-he`) | 설명 |
|---|---|---|
| `-DHW_KEYBOARD=raven61-he` | `wish60-he-7u` | `keyboards/<모델>/` 레이아웃·보드 설정 선택 |
| `-DHW_BOARD=raven61-he` | `wish60-he` | 플랫폼·MCU(`ch32v305`)·링커 스크립트 선택 |
| `-DHW_KEYS_CLI=0\|1\|2` | **`1`** | `0`: CLI 끔 / `1`: 경량(`cal/cfg/time/dump/settle` 등, Flash -13.1 KB) / `2`: 전체 원본 CLI |
| `-DHW_USB_STACK=0\|1` | `0` | `0`: CherryUSB / `1`: TinyUSB |

---

## 플래싱 및 순정 복구

### 펌웨어 플래싱
기본적으로 HE 탭 → 장치 → 펌웨어에서 자동 업데이트를 지원합니다.

만약 수동으로 빌드 했을 경우 다음 지침을 따릅니다.

1. [`via-he`](https://github.com/SuFl3770/via-he)에서 부트로더 진입
2. `build/raven61-he/raven61-he-tag.bin` 선택 후 플래싱

### 순정 복구 / 강제 부트로더 진입
순정 부트로더(`19F5:FF11`)를 그대로 보존하므로, **Esc 키를 누른 채 USB를 연결**하면 언제든 부트로더로 강제 진입할 수 있습니다.

1. **Esc 키를 누른 채 USB를 연결**하거나 `via-he`에서 부트로더를 진입합니다.
2. `via-he`에서 순정 이미지(.bin)을 넣고 플래싱 하거나 제조사에서 공식으로 배포하는 [업데이터](https://www.ciy.ink/2)를 사용해 롤백하면 됩니다.

---

## CLI 진단 (`USB CDC`)

Windows에서 별도 드라이버/패키지 없이 `tools/raven_cli.py`로 접속할 수 있습니다.
```powershell
python firmware/wish-he/tools/raven_cli.py
```
주요 명령: `keys cfg`, `keys cal`, `keys time`, `keys dump`, `keys adc`, `qmk info`, `qmk rgb`, `is31`, `is31 gcc <0~255>`, `boot`

---

## 주요 이슈 / 해결 보고서

### **MUX 아날로그 RC 시정수 문제**
**CH32V305RBT6**의 자체 성능으로는 약 8Khz 스캔이 가능하나 HE 센서 출력이 심하게 불안정해지는 문제가 발생합니다. 원인은 **PCB MUX 출력의 RC 시정수**(`τ ≈ 6.5 µs`)로 인한 문제입니다.

다음 스캔 전에 ADC 핀 전압이 제대로 초기화가 안되어, 4 kHz 이상에서는 인접 센서에 간섭이 발생하거나 키를 꾹 누르고 있어도 바닥까지 안눌린 상태, 즉 바닥 미인식이 발생합니다. 

실기기에서 테스트 하면서 결론적으로 안정적으로 출력이 가능하며 가장 빠른 수치인 ~40 µs 정착(3.44 kHz)으로 확정했습니다.

### **IS31FL3733 RGB 드라이버**
해당 보드는 RGB LED 컨트롤을 위해 별도로 **IS31FL3733**라는 IC 칩을 사용합니다. 호환을 위해 별도 드라이버를 작성했습니다.

* `is31fl3733.h`
* `is31fl3733.c`


- **뗌 응답속도 최적화**: Raven61 원시 12비트 ADC 노이즈(p-p `2~3`)에 맞춰 `HW_KEYS_ACC_CNT=1`, `HW_KEYS_DEADBAND=0`, `HW_KEYS_RT_MIN_CNT=6`을 적용해 이동합 군지연과 방향 반전 지연을 제거했습니다.


작성중