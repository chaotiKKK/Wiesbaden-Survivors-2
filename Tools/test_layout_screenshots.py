"""Prüft die gerenderten Screenshot- und UI-Belege der Restpunkte-Schließung.

Die Tests lesen die eingecheckten Bilder und Protokolle unter
Docs/evidence/remaining-points-closure-20261218 und vergleichen sie mit den
Layoutgrenzen (1280x720) sowie den im UI-Proof geloggten Rechtecken.
"""
from __future__ import annotations

import re
import unittest
from pathlib import Path

try:
    from PIL import Image, ImageChops, ImageStat
except ImportError:  # pragma: no cover - CI installs Pillow explicitly
    Image = None

ROOT = Path(__file__).resolve().parents[1]
EVIDENCE = ROOT / "Docs" / "evidence" / "remaining-points-closure-20261218"

WARP_SHOTS = (
    "boss/bossability_active.png",
    "boss/bossability_pulse.png",
    "boss/bossability_end.png",
    "options/desktop/options_top.png",
    "options/desktop/options_accessibility.png",
    "options/desktop/options_motion.png",
    "options/desktop/options_autoquality.png",
    "options/desktop/options_threat.png",
    "options/desktop/options_profile.png",
    "options/touch/options_touch.png",
    "options/touch/options_touch_left.png",
    "options/touch/options_touch_rows.png",
    "shop/shop_merchant.png",
    "lan/lan_waiting_lobby.png",
    "lan/lan_after_kick.png",
)


def _read(relative: str) -> str:
    return (EVIDENCE / relative).read_text(encoding="utf-8", errors="replace")


def _log_lines(relative: str) -> str:
    return _read(relative).replace("\r\n", "\n").replace("\r", "\n")


def _button_inside(log: str, tag: str) -> bool:
    return re.search(
        rf"UI PROOF BUTTON tag={re.escape(tag)} found=1 .*?inside=1 textInside=1",
        log,
    ) is not None


def _text_inside(log: str, tag: str) -> bool:
    return re.search(
        rf"UI PROOF TEXT tag={re.escape(tag)} found=1 .*?inside=1",
        log,
    ) is not None


class LayoutScreenshotTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        if Image is None:
            raise unittest.SkipTest("Pillow ist nicht installiert")
        if not EVIDENCE.is_dir():
            raise AssertionError(f"Evidenzordner fehlt: {EVIDENCE}")

    def test_warp_screenshots_are_full_hd_ready_and_not_blank(self) -> None:
        for relative in WARP_SHOTS:
            with self.subTest(file=relative):
                path = EVIDENCE / relative
                self.assertTrue(path.is_file(), f"Screenshot fehlt: {relative}")
                with Image.open(path) as image:
                    self.assertEqual(image.size, (1280, 720), relative)
                    rgb = image.convert("RGB")
                    stat = ImageStat.Stat(rgb)
                    # A real rendered frame has structure in all three channels.
                    self.assertGreater(max(stat.stddev), 12.0, f"Bild wirkt leer: {relative}")
                    colors = rgb.resize((160, 90)).getcolors(maxcolors=160 * 90)
                    self.assertGreater(len(colors or []), 80, f"Zu wenige Farben: {relative}")

    def test_boss_shield_ring_differs_between_active_pulse_and_end(self) -> None:
        crop_box = (450, 200, 830, 560)  # Arenaflaeche um den Boss in 1280x720

        def crop(name: str):
            with Image.open(EVIDENCE / "boss" / f"bossability_{name}.png") as image:
                return image.convert("RGB").crop(crop_box)

        active, pulse, end = crop("active"), crop("pulse"), crop("end")
        for left, right, label in (
            (active, end, "active_vs_end"),
            (active, pulse, "active_vs_pulse"),
            (pulse, end, "pulse_vs_end"),
        ):
            with self.subTest(pair=label):
                diff = ImageChops.difference(left, right)
                mean = sum(ImageStat.Stat(diff).mean) / 3.0
                changed = diff.convert("L").point(lambda value: 255 if value > 25 else 0)
                changed_share = changed.histogram()[255] / (diff.width * diff.height)
                self.assertGreater(mean, 5.0, f"Schildring unterscheidet sich kaum ({label})")
                self.assertGreater(changed_share, 0.05, f"Zu wenige geaenderte Pixel ({label})")

    def test_boss_proof_log_and_toast_text(self) -> None:
        log = _log_lines("boss/game.log")
        self.assertIn("BOSS ABILITY PROOF RESULT result=PASS fails=0", log)
        for stage in ("ACTIVE", "PULSE", "END"):
            self.assertRegex(log, rf"BOSS ABILITY PROOF {stage} result=PASS")
        self.assertIn('toast="NEUE PHASE · SCHILDWALL — Schild absorbiert · Puls +6 %"', log)
        self.assertIn('toast="SCHILDWALL — Schild absorbiert · Puls +6 %"', log)

    def test_options_desktop_and_touch_controls_inside_viewport(self) -> None:
        desktop = _log_lines("options/desktop/engine.log")
        self.assertIn("OPTIONS PROOF DONE mode=desktop fails=0", desktop)
        for tag in ("options_threat_button", "options_profile_backup",
                    "options_profile_export", "options_profile_import"):
            with self.subTest(mode="desktop", tag=tag):
                self.assertTrue(_button_inside(desktop, tag), f"Button nicht im Viewport: {tag}")
        for tag in ("options_threat_header", "options_profile_header"):
            with self.subTest(mode="desktop", tag=tag):
                self.assertTrue(_text_inside(desktop, tag), f"Text nicht im Viewport: {tag}")

        touch = _log_lines("options/touch/engine.log")
        self.assertIn("OPTIONS PROOF DONE mode=touch fails=0", touch)
        for tag in ("options_touch_profile_label", "options_touch_vibration_label",
                    "options_touch_dpad_label", "options_touch_keys_label"):
            with self.subTest(mode="touch", tag=tag):
                self.assertTrue(_text_inside(touch, tag), f"Touch-Zeile fehlt: {tag}")
        for tag in ("options_threat_button", "options_profile_backup",
                    "options_profile_export", "options_profile_import"):
            with self.subTest(mode="touch", tag=tag):
                self.assertTrue(_button_inside(touch, tag), f"Touch-Button nicht im Viewport: {tag}")

    def test_lan_lobby_kick_and_settings_proof(self) -> None:
        host = _log_lines("lan/host.log")
        self.assertIn("LAN PROOF TWO PLAYERS players=2 result=PASS", host)
        self.assertIn("LAN KICK PROOF before=2 after=1 result=PASS", host)
        self.assertRegex(host, r"LAN PROOF DONE code=[A-Z0-9-]+ kick=1")
        self.assertRegex(host, r"UI PROOF CLICK tag=lan_kick_button found=1 .*inside=1 down=1 up=1")
        self.assertTrue(_text_inside(host, "lan_title"))
        self.assertTrue(_text_inside(host, "lan_settings_header"))
        self.assertTrue(_button_inside(host, "lan_settings_confirm"))
        self.assertRegex(host, r"UI PROOF QR tag=lan_invite_qr found=1 pos=\([^)]*\) size=\([^)]*\) viewport=1280x720")
        # Der Gast wird wirklich getrennt und landet wieder im Menue.
        guest = _log_lines("lan/guest.log")
        self.assertIn("Connection failed; returning to Entry", guest)

    def test_rendered_hud_layout_stays_inside_viewport(self) -> None:
        lines = [line for line in _log_lines("layout/hud_layout.txt").splitlines()
                 if line.startswith("HUD LAYOUT ")]
        self.assertGreaterEqual(len(lines), 3, "Zu wenige HUD-Layoutzeilen")
        rect_re = re.compile(r"^(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?)$")

        def rect(value: str):
            if value == "none":
                return None
            match = rect_re.match(value)
            self.assertIsNotNone(match, f"Ungueltiges Rechteck: {value}")
            return tuple(float(part) for part in match.groups())

        saw_card = False
        for line in lines:
            root_match = re.search(r"root=([^ ]+) dpi=([\d.]+) window=([^ ]+) card=([^ ]+)", line)
            self.assertIsNotNone(root_match, line)
            root = rect(root_match.group(1))
            self.assertEqual(root, (0.0, 0.0, 1280.0, 720.0), line)
            self.assertGreater(float(root_match.group(2)), 0.0, line)
            fields = dict(re.findall(r"(\w+)=([^ ]+)", line))
            card = rect(fields["card"])
            if card is None:
                continue
            saw_card = True
            left, top, width, height = card
            self.assertGreater(width, 40.0, line)
            self.assertLessEqual(width, 320.0, line)
            self.assertGreater(height, 30.0, line)
            for key in ("card", "levelRow", "weaponRow"):
                box = rect(fields[key])
                if box is None:
                    continue
                x, y, w, h = box
                with self.subTest(field=key, line=line[:120]):
                    self.assertGreater(w, 0.0)
                    self.assertGreater(h, 0.0)
                    self.assertGreaterEqual(x, -1.0)
                    self.assertGreaterEqual(y, -1.0)
                    self.assertLessEqual(x + w, 1281.0)
                    self.assertLessEqual(y + h, 721.0)
        self.assertTrue(saw_card, "Keine HUD-Karte im Layoutprotokoll")


if __name__ == "__main__":
    unittest.main()
