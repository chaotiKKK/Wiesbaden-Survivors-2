"""Check LAN invite code vectors and the QR reference matrix in the C++ test.

Requires the Python qrcode package (same dependency as the Android QR check).
This does not test a real phone camera, a real LAN or the rendered Slate UI.
"""
from pathlib import Path
import re

import qrcode
from qrcode.util import QRData, MODE_8BIT_BYTE

ROOT = Path(__file__).resolve().parents[1]
ALPHABET = "0123456789ABCDEFGHJKMNPQRSTVWXYZ"


def crc8(data: bytes) -> int:
    crc = 0
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = ((crc << 1) ^ 0x07) & 0xFF if crc & 0x80 else (crc << 1) & 0xFF
    return crc


def encode(ip: str, port: int) -> str:
    octets = [int(part) for part in ip.split(".")]
    payload = bytes([1, *octets, port >> 8, port & 0xFF])
    address = sum(o << (24 - 8 * i) for i, o in enumerate(octets))
    value = (1 << 56) | (address << 24) | (port << 8) | crc8(payload)
    chars = []
    for _ in range(12):
        chars.append(ALPHABET[value & 31])
        value >>= 5
    text = "".join(reversed(chars))
    return f"{text[0:4]}-{text[4:8]}-{text[8:12]}"


def qr_rows(text: str) -> list[str]:
    code = qrcode.QRCode(version=1, error_correction=qrcode.constants.ERROR_CORRECT_L,
                         box_size=1, border=0, mask_pattern=0)
    code.add_data(QRData(text.encode("ascii"), mode=MODE_8BIT_BYTE), optimize=0)
    code.make(fit=False)
    return ["".join("1" if bit else "0" for bit in row) for row in code.get_matrix()]


if encode("192.168.1.42", 7777) != "3G58-04N1-WREW":
    raise SystemExit("unexpected reference invite code for 192.168.1.42:7777")
if encode("127.0.0.1", 27833) != "2ZR0-000P-SEER":
    raise SystemExit("unexpected reference invite code for 127.0.0.1:27833")
source = (ROOT / "Source/WS2Gameplay/Private/WS2LanAccessTest.cpp").read_text(encoding="utf-8-sig")
rows = re.findall(r'TEXT\("([01]{21})"\)', source)
expected = qr_rows("3G58-04N1-WREW")
if rows != expected:
    raise SystemExit(f"QR matrix differs from qrcode reference ({len(rows)} rows, expected {len(expected)})")
print("LAN_INVITE_ACCESS_OK codes=2 qr_rows=21 qr_version=1-L qr_mask=0; camera scan and real LAN not checked")
