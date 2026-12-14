#!/usr/bin/env python3
"""
bump_version.py — hw_def.h 의 _DEF_FIRMWATRE_VERSION 을 V<YYMMDD>R<N> 규칙으로 갱신한다.

  - 오늘 날짜(YYMMDD)와 같으면 R 번호를 +1 (예: V261214R1 -> V261214R2)
  - 날짜가 다르면 오늘 날짜의 R1 로 초기화 (예: V261129R1 -> V261214R1)
"""

from datetime import datetime
import re
import sys
from pathlib import Path

HW_DEF = Path(__file__).resolve().parent.parent / "src" / "hw" / "hw_def.h"
VER_RE = re.compile(r'(#define\s+_DEF_FIRMWATRE_VERSION\s+")(V(\d{6})R(\d+))(")')


def bump(path: Path = HW_DEF) -> str:
    raw = path.read_bytes()
    newline = "\r\n" if b"\r\n" in raw else "\n"
    text = raw.decode("utf-8")

    m = VER_RE.search(text)
    if not m:
        raise SystemExit(f"[E_] _DEF_FIRMWATRE_VERSION 을 찾지 못했다: {path}")

    today = datetime.now().strftime("%y%m%d")
    old_ver, old_date, old_rev = m.group(2), m.group(3), int(m.group(4))
    new_rev = (old_rev + 1) if old_date == today else 1
    new_ver = f"V{today}R{new_rev}"

    updated = VER_RE.sub(rf"\g<1>{new_ver}\g<5>", text, count=1)
    if newline == "\r\n":
        updated = updated.replace("\r\n", "\n").replace("\n", "\r\n")
    path.write_bytes(updated.encode("utf-8"))
    print(f"[OK] version: {old_ver} -> {new_ver} ({path.name})")
    return new_ver


if __name__ == "__main__":
    target = Path(sys.argv[1]) if len(sys.argv) > 1 else HW_DEF
    bump(target)
