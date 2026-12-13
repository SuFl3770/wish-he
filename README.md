# wish-he

홀이펙트 키보드용 커스텀 펌웨어인 [chcbaram](https://github.com/chcbaram)님의 [wish-he](https://github.com/chcbaram/wish-he) 포크 프로젝트입니다. 이 저장소에서는 원본 저장소에서 없는 보드에 이식한 펌웨어를 저장합니다.

원본 저장소랑 동일하게 **QMK/VIA 를 최소한의 수정으로 포팅하고, 홀이펙트는 그 아래에 끼워 넣습니다.** 

### 설정은 WebHID 지원하는 브라우저에서 가능합니다. → https://sufl3770.github.io/via-he/

**해당 펌웨어의 자세한 설명은 [원본 저장소](https://github.com/chcbaram/wish-he)의 markdown 문서를 참고해주세요.**

---

## 지원 PCB

아래는 원본 저장소에서 공식으로 지원하는 PCB 목록입니다.

| 보드 | PCB | 빌드 이름 | 키 | LED | USB |
|---|---|---|---|---|---|
| **WISH60 HE (7U)** | Geonworks VENOM60HE 7U | `wish60-he-7u` (기본) | 63 | 83 | `0483:5304` |
| **WISH61 HE** | EverGlide AE61 Pro | `wish61-he` | 61 | 104 | `0483:5305` |
| **WISH40 HE** | 직접 설계 ([회로도](hardware/wish40-he/)) | `wish40-he` | 42 | 없음 | `0483:5307` |

여기부터는 해당 저장소에서 추가적으로 지원하는 PCB 목록입니다.
| PCB | 칩셋 | 키 | LED | VID:PID | 보고서 |
|---|---|---|---|---|---|
| **Teamwolf Raven61 HE** | `CH32V305RBT6` | 61 | 61 | `19F5:FED0` | [#](firmware/wish-he/docs/PortingLog/raven61-he.md) |

**해당 저장소에 등록된 비공식 PCB 또한 순정 부트로더를 유지합니다.** 순정 펌웨어를 가지고 있다면 언제든 롤백이 가능합니다.

## 사용법

포크한 via-he에 접속해서 부트로더 진입 후 플래싱 하면 됩니다. **기타  JTAG, UART 같은 장비는 필요하지 않습니다.**

직접 소스를 빌드하실 경우 해당 보드의 문서를 참조해주세요.


## 이 저장소

```
firmware/wish-he/
  src/          펌웨어
  boot/         wish40-he 보드의 부트로더 
  keyboards/    보드별 레이아웃·키맵
  docs/         설계 문서
  tools/        굽기·측정·릴리즈
hardware/       wish40-he 보드의 회로도 
```

추가 PCB를 위한 via-he 포크 저장소는 여기 있습니다. → [SuFl3770/via-he](https://github.com/sufl3770/via-he)

