"""Decode the Windows QR matrix with a real decoder and check its link.

The Windows client renders ``WS2AndroidDownloadQr::Rows`` with Slate boxes in
``WS2TitleMenu.cpp``.  This test rebuilds that image from the compiled matrix
at the on-screen module sizes (2, 3 and a 3x DPI scale) and decodes it with
zxing-cpp (or pyzbar/OpenCV when installed).  It also checks that the decoded
URL is exactly the stable alias URL used by ``WS2Share.cpp`` and expected by
``release_all.network_asset_names()`` for the current project version.

Set ``WS2_QR_LIVE_CHECK=1`` to fetch the decoded URL and compare its size and
SHA-256 with ``Dist/Android-<version>/android-package.json``
(``WS2_QR_PROOF_IMAGE=<path>`` saves the module-3 rendered PNG as evidence).
"""
from __future__ import annotations

import hashlib
import json
import os
import re
import sys
import unittest
from pathlib import Path
from urllib.request import Request, urlopen

ROOT = Path(__file__).resolve().parents[1]
QR_HEADER = ROOT / "Source/WS2Gameplay/Private/WS2AndroidDownloadQr.h"
QR_RENDER = ROOT / "Source/WS2Gameplay/Private/WS2TitleMenu.cpp"
SHARE_SOURCE = ROOT / "Source/WS2Gameplay/Private/WS2Share.cpp"
SHARE_HEADER = ROOT / "Source/WS2Gameplay/Private/WS2Share.h"
REPO_URL = "https://github.com/chaotiKKK/Wiesbaden-Survivors-2"
PRODUCT = "WiesbadenSurvivors2"

try:
    import qrcode
except Exception:  # optional reference encoder; test skips when missing
    qrcode = None

try:
    from PIL import Image, ImageDraw
except Exception:  # optional image builder; test skips when missing
    Image = ImageDraw = None

try:
    import zxingcpp
except Exception:
    zxingcpp = None

try:
    from pyzbar import pyzbar
except Exception:
    pyzbar = None

try:
    import cv2
except Exception:
    cv2 = None

HAS_RENDERER = Image is not None
HAS_DECODER = zxingcpp is not None or pyzbar is not None or cv2 is not None


def current_version() -> str:
    text = (ROOT / "Config" / "DefaultGame.ini").read_text(encoding="utf-8-sig")
    match = re.search(r"^\s*ProjectVersion\s*=\s*([0-9][0-9A-Za-z._-]*)\s*$", text, re.M)
    if not match:
        raise AssertionError("ProjectVersion missing in Config/DefaultGame.ini")
    return match.group(1)


def expected_alias_url() -> str:
    sys.path.insert(0, str(ROOT / "Tools"))
    import release_all

    version = current_version()
    alias = release_all.network_asset_names(version)["android_alias"]
    slug = REPO_URL.removeprefix("https://github.com/")
    return release_all.public_latest_download_url(slug, alias)


def read_matrix() -> tuple[str, list[str]]:
    header = QR_HEADER.read_text(encoding="utf-8-sig")
    urls = re.findall(r'constexpr const TCHAR\* Url = TEXT\("([^"]+)"\);', header)
    rows = re.findall(r'TEXT\("([01]+)"\)', header)
    if len(urls) != 1:
        raise AssertionError("expected one QR URL in %s" % QR_HEADER)
    if not rows:
        raise AssertionError("expected QR matrix rows in %s" % QR_HEADER)
    if any(len(row) != len(rows) for row in rows):
        raise AssertionError("QR matrix is not square")
    return urls[0], rows


def render_slate_matrix(rows: list[str], module: int):
    """Rebuild what SWS2AndroidDownloadQr::OnPaint draws: white QR box on dark card."""
    if not HAS_RENDERER:
        raise RuntimeError("Pillow is missing")
    size = len(rows) * module
    margin = 12
    image = Image.new("RGB", (size + 2 * margin, size + 2 * margin), (2, 10, 14))
    draw = ImageDraw.Draw(image)
    draw.rectangle([margin, margin, margin + size - 1, margin + size - 1], fill=(255, 255, 255))
    for row_index, row in enumerate(rows):
        column = 0
        while column < len(row):
            if row[column] != "1":
                column += 1
                continue
            first = column
            column += 1
            while column < len(row) and row[column] == "1":
                column += 1
            left = margin + first * module
            top = margin + row_index * module
            right = margin + column * module - 1
            bottom = margin + (row_index + 1) * module - 1
            draw.rectangle([left, top, right, bottom], fill=(0, 0, 0))
    return image


def decoder_name() -> str:
    if zxingcpp is not None:
        return "zxing-cpp"
    if pyzbar is not None:
        return "pyzbar"
    if cv2 is not None:
        return "opencv"
    return "missing"


def decode_qr(image):
    if zxingcpp is not None:
        result = zxingcpp.read_barcode(image)
        if result is None:
            return None
        if "QR" not in str(getattr(result, "format", "")):
            return None
        return result.text
    if pyzbar is not None:
        found = pyzbar.decode(image)
        return found[0].data.decode("utf-8") if found else None
    if cv2 is not None:
        import numpy as np

        array = np.array(image.convert("RGB"))[:, :, ::-1]
        data, _points, _ = cv2.QRCodeDetector().detectAndDecode(array)
        return data or None
    return None


class AndroidDownloadQrTests(unittest.TestCase):
    def test_matrix_matches_reference_encoding(self):
        if qrcode is None:
            self.skipTest("python package qrcode missing")
        url, rows = read_matrix()
        self.assertEqual(url, expected_alias_url())
        code = qrcode.QRCode(error_correction=qrcode.constants.ERROR_CORRECT_M,
                             border=4, box_size=1)
        code.add_data(url)
        code.make(fit=True)
        expected = ["".join("1" if bit else "0" for bit in row) for row in code.get_matrix()]
        self.assertEqual(rows, expected)
        self.assertEqual(len(rows), 53)
        self.assertTrue(all(len(row) == 53 for row in rows))
        self.assertFalse(any("1" in row for row in rows[:4] + rows[-4:]))
        self.assertFalse(any("1" in row[:4] + row[-4:] for row in rows))

    def test_share_and_windows_menu_offer_direct_download(self):
        url, _rows = read_matrix()
        expected = expected_alias_url()
        self.assertEqual(url, expected)
        self.assertEqual(url, "%s/releases/latest/download/%s-Android-arm64.apk"
                         % (REPO_URL, PRODUCT))
        self.assertNotIn("/releases/download/", url)
        version = current_version()
        self.assertNotIn(version, url.rsplit("/", 1)[-1])

        share = SHARE_SOURCE.read_text(encoding="utf-8-sig")
        for function in ("ShareText", "CopyAndroidLink", "OpenTelegram", "OpenAndroidDownload"):
            body = re.search(r"%s\(\)\s*\{(.*?)\n\t\}" % function, share, re.S)
            self.assertIsNotNone(body, "function %s missing in WS2Share.cpp" % function)
            self.assertIn("WS2AndroidDownloadQr::Url", body.group(1),
                          "share function %s must use the QR URL constant" % function)
        self.assertNotIn("https://github.com/", share,
                         "WS2Share.cpp must not duplicate the download URL")
        self.assertIn("void OpenAndroidDownload();", SHARE_HEADER.read_text(encoding="utf-8-sig"))

        render = QR_RENDER.read_text(encoding="utf-8-sig")
        for needle in (
            '#include "WS2AndroidDownloadQr.h"',
            "SWS2AndroidDownloadQr",
            "WS2AndroidDownloadQr::Rows[Row][Column]",
            "WS2AndroidDownloadQr::Size",
            "SNew(SWS2AndroidDownloadQr)",
        ):
            self.assertIn(needle, render, "title renderer lost %s" % needle)
        self.assertIn('TEXT("Android-App herunterladen")', render)
        windows_share = re.search(r"#elif PLATFORM_WINDOWS\n(.*?)\n#endif", render, re.S)
        self.assertIsNotNone(windows_share, "Windows share block missing in WS2TitleMenu.cpp")
        self.assertIn("WS2Share::OpenAndroidDownload", windows_share.group(1),
                      "the direct Android download button must stay in the Windows share block")

    def test_rendered_matrix_decodes_to_share_link_alias_url(self):
        if not HAS_RENDERER:
            self.skipTest("Pillow missing")
        if not HAS_DECODER:
            self.skipTest("QR decoder missing (zxing-cpp, pyzbar or OpenCV)")
        url, rows = read_matrix()
        expected = expected_alias_url()
        self.assertEqual(url, expected)

        proof_path = os.environ.get("WS2_QR_PROOF_IMAGE")
        for module in (2, 3, 6):
            image = render_slate_matrix(rows, module)
            if module == 3 and proof_path:
                Path(proof_path).parent.mkdir(parents=True, exist_ok=True)
                image.save(proof_path)
            decoded = decode_qr(image)
            self.assertEqual(decoded, url, "module %dpx decoded %r" % (module, decoded))
            self.assertEqual(decoded, expected)
        print("QR_DECODE_OK decoder=%s modules=2,3,6 url=%s" % (decoder_name(), url))

    def _expected_apk(self):
        version = current_version()
        receipt = ROOT / "Dist" / ("Android-%s" % version) / "android-package.json"
        if not receipt.is_file():
            self.skipTest("local Android receipt missing: %s" % receipt)
        data = json.loads(receipt.read_text(encoding="utf-8-sig"))
        self.assertEqual(str(data.get("version")), version)
        return str(data["sha256"]).lower(), int(data["bytes"])

    @unittest.skipUnless(os.environ.get("WS2_QR_LIVE_CHECK") == "1",
                         "set WS2_QR_LIVE_CHECK=1 for the live alias URL download")
    def test_live_alias_url_serves_expected_apk(self):
        if not HAS_RENDERER:
            self.skipTest("Pillow missing")
        if not HAS_DECODER:
            self.skipTest("QR decoder missing (zxing-cpp, pyzbar or OpenCV)")
        url, rows = read_matrix()
        self.assertEqual(decode_qr(render_slate_matrix(rows, 3)), url)
        self.assertEqual(url, expected_alias_url())
        expected_sha, expected_bytes = self._expected_apk()
        request = Request(url, headers={"User-Agent": "ws2-qr-check"})
        digest = hashlib.sha256()
        total = 0
        with urlopen(request, timeout=300) as response:
            status = getattr(response, "status", None) or response.getcode()
            while True:
                chunk = response.read(1 << 20)
                if not chunk:
                    break
                total += len(chunk)
                digest.update(chunk)
        self.assertEqual(status, 200)
        self.assertEqual(total, expected_bytes)
        self.assertEqual(digest.hexdigest(), expected_sha)
        print("QR_LIVE_OK http=%d bytes=%d sha256=%s url=%s"
              % (status, total, digest.hexdigest().upper(), url))


if __name__ == "__main__":
    unittest.main(verbosity=2)
