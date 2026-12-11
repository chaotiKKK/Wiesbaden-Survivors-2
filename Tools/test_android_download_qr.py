"""Check that the compiled QR matrix encodes the documented stable APK link.

Requires the Python qrcode package. This does not test the public URL or a
rendered Slate screenshot; release automation must verify both separately.
"""
from pathlib import Path
import re
import sys

import qrcode

root = Path(__file__).resolve().parents[1]
header = (root / "Source/WS2Gameplay/Private/WS2AndroidDownloadQr.h").read_text(encoding="utf-8-sig")
urls = re.findall(r'constexpr const TCHAR\* Url = TEXT\("([^"]+)"\);', header)
rows = re.findall(r'TEXT\("([01]+)"\)', header)
if len(urls) != 1:
    raise SystemExit("expected one QR URL")
url = urls[0]
expected_url = "https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/latest/download/WiesbadenSurvivors2-Android-arm64.apk"
if url != expected_url:
    raise SystemExit("unexpected QR URL")
code = qrcode.QRCode(error_correction=qrcode.constants.ERROR_CORRECT_M, border=4, box_size=1)
code.add_data(url)
code.make(fit=True)
expected = ["".join("1" if bit else "0" for bit in row) for row in code.get_matrix()]
if rows != expected or len(rows) != 53 or any(len(row) != 53 for row in rows):
    raise SystemExit("QR matrix differs from the encoded URL")
if any("1" in row for row in rows[:4] + rows[-4:]) or any("1" in row[:4] + row[-4:] for row in rows):
    raise SystemExit("missing four-module quiet zone")
print("QR_MATRIX_OK size=53 quiet_zone=4; public URL and on-screen scan not checked")
