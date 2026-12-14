#!/usr/bin/env python3
"""
mkimage_raven61.py — Raven61 순정 부트로더(19F5:FF11)용 업로드 이미지 생성.

custom-firmware.md §1 · §2.4 · §3.2 계약:
  - 앱은 0x08005000 ~ 0x0801FFFF (108 KB, 0x1B000 B) 안에 들어가야 한다.
  - 오프셋 0x1B000 (= 0x08020000) 신원 페이지:
      F5 19 D0 FE 10 01  (첫 워드 0xFED019F5 가 앱 점프 조건)
  - 오프셋 0x1B100 (= 0x08020100) 전역 설정 페이지:
      50 00 ... (byte0 bit0 = 0 이므로 부트로더가 앱으로 진입)
  - 0x08020200 (총 0x1B200 = 111,104 B) 에서 끝내서 0x08020300 의 순정 보정과
    0x08024000+ 의 wish-he 저장소를 덮어쓰지 않는다.
"""

import re
import struct
import sys
from pathlib import Path

APP_MAX_SIZE = 0x1B000     # 0x05000 ~ 0x1FFFF (108 KB)
PAGE_SIZE    = 0x100       # 256 B

ID_HEADER    = bytes([0xF5, 0x19, 0xD0, 0xFE, 0x10, 0x01])
CFG_HEADER   = bytes([0x50, 0x00, 0xAA, 0xBB])


HW_DEF = Path(__file__).resolve().parent.parent / "src" / "hw" / "hw_def.h"
VER_RE = re.compile(r'#define\s+_DEF_FIRMWATRE_VERSION\s+"([^"]+)"')


def read_fw_version() -> str:
    if HW_DEF.exists():
        m = VER_RE.search(HW_DEF.read_text(encoding="utf-8"))
        if m:
            return m.group(1)
    return "V000000R0"


def make_image(src: Path, dst: Path) -> None:
    app = src.read_bytes()
    if len(app) == 0:
        raise SystemExit("[E_] 입력 바이너리가 비어 있다")
    if len(app) > APP_MAX_SIZE:
        over = len(app) - APP_MAX_SIZE
        raise SystemExit(
            f"[E_] 앱 크기 초과: {len(app)} B > {APP_MAX_SIZE} B (108 KB, +{over} B)"
        )

    out = bytearray(APP_MAX_SIZE + PAGE_SIZE * 2)
    out[:] = b"\xFF" * len(out)

    # 0x08005000 ~ : 앱 본문
    out[0:len(app)] = app

    # 0x08020000 (오프셋 0x1B000): 신원 페이지
    out[APP_MAX_SIZE : APP_MAX_SIZE + len(ID_HEADER)] = ID_HEADER

    # 0x08020100 (오프셋 0x1B100): 전역 설정 페이지 (bit0 = 0)
    cfg_off = APP_MAX_SIZE + PAGE_SIZE
    out[cfg_off : cfg_off + len(CFG_HEADER)] = CFG_HEADER

    dst.write_bytes(out)

    # hw_def.h 버전(V<YYMMDD>R<N>)을 붙인 사본 생성 (예: raven61-he-V261214R1-tag.bin)
    ver = read_fw_version()
    stem = dst.name
    if stem.endswith("-tag.bin"):
        dated_name = f"{stem[:-8]}-{ver}-tag.bin"
    else:
        dated_name = f"{dst.stem}-{ver}{dst.suffix}"
    dated_dst = dst.with_name(dated_name)
    dated_dst.write_bytes(out)

    # 확인
    magic = struct.unpack_from("<I", out, APP_MAX_SIZE)[0]
    assert magic == 0xFED019F5, f"unexpected id magic 0x{magic:08X}"
    assert (out[cfg_off] & 1) == 0, "boot flag bit0 must be 0"
    print(
        f"[OK] {dated_dst.name} (+ {dst.name}): app {len(app)} / {APP_MAX_SIZE} B "
        f"({len(app) * 100.0 / APP_MAX_SIZE:.1f}%), total {len(out)} B (0x05000..0x20200)"
    )


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit(f"usage: {sys.argv[0]} <in.bin> <out-tag.bin>")
    make_image(Path(sys.argv[1]), Path(sys.argv[2]))
