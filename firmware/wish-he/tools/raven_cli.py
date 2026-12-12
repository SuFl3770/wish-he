#!/usr/bin/env python3
"""
raven_cli.py — 의존성 없는 Windows용 RAVEN61-HE (0483:5309) USB CDC CLI 터미널.

pyserial / PuTTY 없이 표준 Python(ctypes + msvcrt)만으로 동작한다.
DTR=1 을 자동으로 세우고 Windows 콘솔 VT100 모드를 켜므로 `keys cal`, `keys show`,
`keys raw`, `keys time` 같은 라이브 화면도 그대로 표시된다.

사용법:
    python tools/raven_cli.py                       # 대화형 터미널 (Ctrl+] 종료)
    python tools/raven_cli.py "keys info"           # 단발 명령 실행 후 종료
    python tools/raven_cli.py --port COM5           # 포트 직접 지정
    python tools/raven_cli.py --pid 0x5309          # PID 지정 (기본 0x5309)
"""

import argparse
import ctypes
from ctypes import wintypes
import msvcrt
import re
import subprocess
import sys
import threading
import time

kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)

GENERIC_READ = 0x80000000
GENERIC_WRITE = 0x40000000
OPEN_EXISTING = 3
INVALID_HANDLE_VALUE = wintypes.HANDLE(-1).value
PURGE_RXCLEAR = 0x0008
PURGE_TXCLEAR = 0x0004
SETDTR = 5
SETRTS = 3
STD_OUTPUT_HANDLE = -11
ENABLE_VIRTUAL_TERMINAL_PROCESSING = 0x0004


class DCB(ctypes.Structure):
    _fields_ = [
        ("DCBlength", wintypes.DWORD),
        ("BaudRate", wintypes.DWORD),
        ("fBits", wintypes.DWORD),
        ("wReserved", wintypes.WORD),
        ("XonLim", wintypes.WORD),
        ("XoffLim", wintypes.WORD),
        ("ByteSize", wintypes.BYTE),
        ("Parity", wintypes.BYTE),
        ("StopBits", wintypes.BYTE),
        ("XonChar", ctypes.c_char),
        ("XoffChar", ctypes.c_char),
        ("ErrorChar", ctypes.c_char),
        ("EofChar", ctypes.c_char),
        ("EvtChar", ctypes.c_char),
        ("wReserved1", wintypes.WORD),
    ]


class COMMTIMEOUTS(ctypes.Structure):
    _fields_ = [
        ("ReadIntervalTimeout", wintypes.DWORD),
        ("ReadTotalTimeoutMultiplier", wintypes.DWORD),
        ("ReadTotalTimeoutConstant", wintypes.DWORD),
        ("WriteTotalTimeoutMultiplier", wintypes.DWORD),
        ("WriteTotalTimeoutConstant", wintypes.DWORD),
    ]


kernel32.CreateFileW.restype = wintypes.HANDLE
kernel32.CreateFileW.argtypes = [
    wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD,
    ctypes.c_void_p, wintypes.DWORD, wintypes.DWORD, wintypes.HANDLE,
]
kernel32.ReadFile.argtypes = [
    wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD,
    ctypes.POINTER(wintypes.DWORD), ctypes.c_void_p,
]
kernel32.WriteFile.argtypes = [
    wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD,
    ctypes.POINTER(wintypes.DWORD), ctypes.c_void_p,
]
kernel32.CloseHandle.argtypes = [wintypes.HANDLE]


def enable_vt_mode():
    h = kernel32.GetStdHandle(STD_OUTPUT_HANDLE)
    mode = wintypes.DWORD()
    if kernel32.GetConsoleMode(h, ctypes.byref(mode)):
        kernel32.SetConsoleMode(h, mode.value | ENABLE_VIRTUAL_TERMINAL_PROCESSING)


def find_com_port(vid, pid):
    """PnP 장치 목록에서 VID/PID 에 해당하는 COM 포트를 찾는다."""
    target = f"VID_{vid:04X}&PID_{pid:04X}"
    ps = (
        "Get-CimInstance Win32_PnPEntity -Filter \"Name LIKE '%(COM%)'\" "
        "| ForEach-Object { $_.PNPDeviceID + ' || ' + $_.Name }"
    )
    out = subprocess.check_output(
        ["powershell", "-NoProfile", "-Command", ps],
        text=True, encoding="utf-8", errors="replace",
    )
    found_all = []
    for line in out.splitlines():
        if "||" not in line:
            continue
        pnp, name = line.split("||", 1)
        m = re.search(r"\((COM\d+)\)", name)
        if not m:
            continue
        com = m.group(1)
        found_all.append((com, pnp.strip(), name.strip()))
        if target in pnp.upper():
            return com
    listed = "\n".join(f"  {c:6s} {n}  ({p})" for c, p, n in found_all) or "  (없음)"
    sys.exit(f"[E_] {target} COM 포트를 못 찾았다.\n현재 감지된 COM 포트:\n{listed}")


class WinSerial:
    def __init__(self, port, baud=115200):
        dev = f"\\\\.\\{port}"
        self.h = kernel32.CreateFileW(
            dev, GENERIC_READ | GENERIC_WRITE, 0, None, OPEN_EXISTING, 0, None
        )
        if self.h == INVALID_HANDLE_VALUE:
            err = ctypes.get_last_error()
            sys.exit(f"[E_] {port} 열기 실패 (Win32 error {err}) — 다른 프로그램이 점유 중인지 확인")

        dcb = DCB()
        dcb.DCBlength = ctypes.sizeof(DCB)
        kernel32.GetCommState(self.h, ctypes.byref(dcb))
        dcb.BaudRate = baud
        dcb.fBits = 0x1011  # fBinary=1, fDtrControl=ENABLE, fRtsControl=ENABLE
        dcb.ByteSize = 8
        dcb.Parity = 0
        dcb.StopBits = 0
        kernel32.SetCommState(self.h, ctypes.byref(dcb))
        kernel32.EscapeCommFunction(self.h, SETDTR)
        kernel32.EscapeCommFunction(self.h, SETRTS)

        to = COMMTIMEOUTS(
            ReadIntervalTimeout=0xFFFFFFFF,
            ReadTotalTimeoutMultiplier=0,
            ReadTotalTimeoutConstant=20,
            WriteTotalTimeoutMultiplier=0,
            WriteTotalTimeoutConstant=1000,
        )
        kernel32.SetCommTimeouts(self.h, ctypes.byref(to))
        kernel32.PurgeComm(self.h, PURGE_RXCLEAR | PURGE_TXCLEAR)

    def read(self, n=4096):
        buf = ctypes.create_string_buffer(n)
        got = wintypes.DWORD(0)
        if not kernel32.ReadFile(self.h, buf, n, ctypes.byref(got), None):
            return b""
        return buf.raw[:got.value]

    def write(self, data: bytes):
        if not data:
            return 0
        sent = wintypes.DWORD(0)
        kernel32.WriteFile(self.h, data, len(data), ctypes.byref(sent), None)
        return sent.value

    def close(self):
        if self.h and self.h != INVALID_HANDLE_VALUE:
            kernel32.CloseHandle(self.h)
            self.h = None


def run_oneshot(ser, cmds, wait):
    time.sleep(0.2)
    ser.read(8192)
    for cmd in cmds:
        print(f"$ {cmd}")
        ser.write((cmd + "\r\n").encode("utf-8"))
        end = time.time() + wait
        chunks = []
        while time.time() < end:
            d = ser.read(4096)
            if d:
                chunks.append(d)
        sys.stdout.buffer.write(b"".join(chunks))
        sys.stdout.buffer.flush()
        print("\n" + "-" * 60)


def run_interactive(ser, port):
    enable_vt_mode()
    print(f"[OK] {port} 연결됨 (종료: Ctrl+])")
    stop = threading.Event()

    def reader():
        while not stop.is_set():
            d = ser.read(4096)
            if d:
                sys.stdout.buffer.write(d)
                sys.stdout.buffer.flush()

    t = threading.Thread(target=reader, daemon=True)
    t.start()
    time.sleep(0.15)
    ser.write(b"\r")

    try:
        while True:
            if msvcrt.kbhit():
                ch = msvcrt.getch()
                if ch == b"\x1d":  # Ctrl+]
                    break
                if ch in (b"\x00", b"\xe0"):
                    # 방향키 등 확장키 -> ANSI 시퀀스 변환
                    ext = msvcrt.getch()
                    arrows = {b"H": b"\x1b[A", b"P": b"\x1b[B", b"M": b"\x1b[C", b"K": b"\x1b[D"}
                    ser.write(arrows.get(ext, b""))
                else:
                    ser.write(ch)
            else:
                time.sleep(0.01)
    except KeyboardInterrupt:
        pass
    finally:
        stop.set()
        print("\n[  ] 연결 종료")


def main():
    ap = argparse.ArgumentParser(description="RAVEN61-HE Windows 무의존성 CDC CLI")
    ap.add_argument("--port", help="COM 포트 직접 지정 (예: COM5)")
    ap.add_argument("--vid", default="0x0483")
    ap.add_argument("--pid", default="0x5309")
    ap.add_argument("-w", "--wait", type=float, default=1.0, help="단발 명령 대기 시간(초)")
    ap.add_argument("cmds", nargs="*", help="비워 두면 대화형 터미널, 넣으면 단발 명령 실행")
    args = ap.parse_args()

    port = args.port or find_com_port(int(args.vid, 0), int(args.pid, 0))
    ser = WinSerial(port)
    try:
        if args.cmds:
            run_oneshot(ser, args.cmds, args.wait)
        else:
            run_interactive(ser, port)
    finally:
        ser.close()


if __name__ == "__main__":
    main()
