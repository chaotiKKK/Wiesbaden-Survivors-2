"""Prüft die gerenderten Screenshot- und UI-Belege der Restpunkte-Schließung.

Die Tests lesen die eingecheckten Bilder und Protokolle unter
Docs/evidence/remaining-points-closure-20261218 und vergleichen sie mit den
Layoutgrenzen (1280x720) sowie den im UI-Proof geloggten Rechtecken.
"""
from __future__ import annotations

import hashlib
import re
import unittest
from pathlib import Path

try:
    from PIL import Image, ImageChops, ImageStat
except ImportError:  # pragma: no cover - CI installs Pillow explicitly
    Image = None

ROOT = Path(__file__).resolve().parents[1]
EVIDENCE = ROOT / "Docs" / "evidence" / "remaining-points-closure-20261218"
MOBILE_STATES = ROOT / "Docs" / "evidence" / "android-mobile-states-20261220"
MOBILE_STATE_CARDS = {
    "waiting": 0,
    "reserved_sold": 4,
    "fusion": 4,
    "contract": 4,
    "levelup": 3,
}
# Tight bands around the measured 1600x720 phone proof (tolerance <= 0.5 % width, <= 0.3 % panel height).
MOBILE_WIDTH_BAND = (0.980, 0.990)
MOBILE_HEIGHT_BANDS = {
    "waiting": (0.313, 0.319),
    "levelup": (0.476, 0.482),
    "reserved_sold": (0.957, 0.963),
    "contract": (0.957, 0.963),
    "fusion": (0.957, 0.963),
}
RECIPE_PAGE_TOKENS = (
    "formulaFits=1",
    "formulaInside=1",
    "descriptionFits=1",
    "descriptionInside=1",
    "clipped=0",
)


def recipe_page_problems(page_lines: list[str]) -> list[str]:
    """Return reasons a logged fusion recipe page is not fully readable."""
    problems: list[str] = []
    for line in page_lines:
        for token in RECIPE_PAGE_TOKENS:
            if token not in line:
                problems.append(f"missing {token}: {line[:100]}")
        formula = re.search(r'formula="([^"]*)"', line)
        description = re.search(r'description="([^"]*)"', line)
        if not formula or not formula.group(1).strip():
            problems.append("empty recipe formula")
        if not description or not description.group(1).strip():
            problems.append("empty recipe description")
        for match in (formula, description):
            if match and ("…" in match.group(1) or "..." in match.group(1)):
                problems.append(f"truncated recipe text: {match.group(1)}")
    return problems


def _mobile_rects(text: str) -> list[tuple[str, float, float, float, float]]:
    rect_re = re.compile(
        r"([A-Za-z0-9_]+)=(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?)"
    )
    return [(m.group(1), *(float(v) for v in m.groups()[1:])) for m in rect_re.finditer(text)]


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


    def test_mobile_recipe_page_validation_rejects_clipped_text(self) -> None:
        good = (
            'MOBILE UI STATE PROOF recipe_page state=fusion page=2/5 name="Thermoschock-Darts" '
            'formula="REZEPT · Thermoschock-Darts · SAMMELN 0/2 · Dartpfeile + Feuerwehrflammer + Frostkanone" '
            'description="Dartpfeile entzünden und verlangsamen Gegner." '
            'formulaFits=1 formulaInside=1 descriptionFits=1 descriptionInside=1 clipped=0'
        )
        self.assertEqual(recipe_page_problems([good]), [])
        clipped = good.replace("clipped=0", "clipped=1").replace("descriptionFits=1", "descriptionFits=0")
        self.assertTrue(recipe_page_problems([clipped]), "Abgeschnittener Rezepttext muss abgelehnt werden")
        ellipsis = good.replace("Dartpfeile entzünden und verlangsamen Gegner.", "Dartpfeile entzünden …")
        self.assertTrue(recipe_page_problems([ellipsis]), "Gekürzter Rezepttext muss abgelehnt werden")

    def test_mobile_state_screenshots_and_rendered_proof(self) -> None:
        """1600x720 non-default phone states: readable cards, controls in view, no overlap."""
        self.assertTrue(MOBILE_STATES.is_dir(), f"Evidenzordner fehlt: {MOBILE_STATES}")
        digests = set()
        for state in MOBILE_STATE_CARDS:
            with self.subTest(state=state):
                path = MOBILE_STATES / f"{state}.png"
                self.assertTrue(path.is_file(), f"Screenshot fehlt: {path.name}")
                digests.add(hashlib.sha256(path.read_bytes()).hexdigest())
                with Image.open(path) as image:
                    self.assertEqual(image.size, (1600, 720), state)
                    rgb = image.convert("RGB")
                    self.assertGreater(max(ImageStat.Stat(rgb).stddev), 12.0, f"Bild wirkt leer: {state}")
                    colors = rgb.resize((160, 90)).getcolors(maxcolors=160 * 90)
                    self.assertGreater(len(colors or []), 80, f"Zu wenige Farben: {state}")
        self.assertEqual(len(digests), len(MOBILE_STATE_CARDS), "Zustandsbilder sind nicht unterscheidbar")

        recipe_digests = set()
        for page in range(1, 6):
            with self.subTest(recipe_page=page):
                path = MOBILE_STATES / "fusion_recipes" / f"recipe_{page}.png"
                self.assertTrue(path.is_file(), f"Rezept-Screenshot fehlt: {path.name}")
                recipe_digests.add(hashlib.sha256(path.read_bytes()).hexdigest())
                with Image.open(path) as image:
                    self.assertEqual(image.size, (1600, 720), f"recipe_{page}")
                    colors = image.convert("RGB").resize((160, 90)).getcolors(maxcolors=160 * 90)
                    self.assertGreater(len(colors or []), 80, f"Rezeptseite wirkt leer: {page}")
        self.assertEqual(len(recipe_digests), 5, "Rezeptseiten sind nicht unterscheidbar")
        self.assertTrue(recipe_digests.isdisjoint(digests), "Rezeptseite gleicht einem Zustandsbild")

        log = (MOBILE_STATES / "ui_state_proof.log").read_text(encoding="utf-8")
        self.assertIn("MOBILE UI STATE PROOF DONE result=PASS fails=0 states=5", log)
        self.assertNotIn("kind=issue", log)
        self.assertNotIn("Rezepte wischen", log)
        lines = log.splitlines()
        markers = {
            "waiting": ("Warten auf Mitspieler", "Schelle"),
            "reserved_sold": ("Vormerkung lösen", "Nicht verfügbar"),
            "fusion": ("REZEPT", "Gewitterstrahl", "Wird:", "Fusion bestätigen", "Thermoschock-Darts", "ZIEL LÖSEN"),
            "contract": ("GEWÄHLT", "OHNE TREFFER"),
            "levelup": ("Stufenaufstieg",),
        }
        for state, expected_cards in MOBILE_STATE_CARDS.items():
            with self.subTest(state=state):
                result = [line for line in lines if line.startswith(f"MOBILE UI STATE PROOF state={state} ")]
                self.assertEqual(len(result), 1, f"Ergebniszeile fehlt: {state}")
                line = result[0]
                self.assertIn("result=PASS fails=0 viewport=1600x720", line)
                self.assertIn("onboarding=0", line)
                fields = dict(re.findall(r"(\w+)=([^\s]+)", line))
                self.assertEqual(fields["cards"], str(expected_cards), state)
                self.assertEqual(fields["effects"], str(expected_cards), state)
                self.assertEqual(fields["effectsReadable"], str(expected_cards), state)
                self.assertEqual(fields["titles"], str(expected_cards), state)
                self.assertEqual(fields["titlesReadable"], str(expected_cards), state)
                self.assertEqual(fields["prices"], str(expected_cards), state)
                self.assertEqual(fields["pricesReadable"], str(expected_cards), state)
                self.assertEqual(fields["texts"], fields["textsReadable"], state)
                self.assertGreater(int(fields["texts"]), 0, state)
                self.assertEqual(fields["buttons"], fields["buttonsInside"], state)
                width_share = float(fields["widthShare"])
                self.assertGreaterEqual(width_share, MOBILE_WIDTH_BAND[0], state)
                self.assertLessEqual(width_share, MOBILE_WIDTH_BAND[1], state)
                height_share = float(fields["heightShare"])
                low, high = MOBILE_HEIGHT_BANDS[state]
                self.assertGreaterEqual(height_share, low, state)
                self.assertLessEqual(height_share, high, state)
                if state == "waiting":
                    self.assertEqual(fields["slapVisible"], "1", state)
                    self.assertEqual(fields["slapEnabled"], "1", state)
                    self.assertEqual(fields["topCards"], "2", state)
                    self.assertEqual(fields["topCardsHiddenByDesign"], "0", state)
                elif state == "levelup":
                    self.assertEqual(fields["levelup"], "1", state)
                    self.assertEqual(fields["topCards"], "0", state)
                    self.assertEqual(fields["topCardsHiddenByDesign"], "1", state)
                else:
                    self.assertEqual(fields["topCards"], "0", state)
                    self.assertEqual(fields["topCardsHiddenByDesign"], "1", state)

                card_texts = [l for l in lines if l.startswith(f"MOBILE UI STATE PROOF cardTexts state={state} ")]
                self.assertEqual(len(card_texts), 1, f"cardTexts fehlt: {state}")
                self.assertIn(
                    f"titles={expected_cards} titlesReadable={expected_cards} prices={expected_cards} pricesReadable={expected_cards}",
                    card_texts[0], state)
                hud_texts = [l for l in lines if l.startswith(f"MOBILE UI STATE PROOF hudTexts state={state} ")]
                self.assertEqual(len(hud_texts), 1, f"hudTexts fehlt: {state}")
                hud_fields = dict(re.findall(r"(\w+)=([^\s]+)", hud_texts[0]))
                self.assertEqual(hud_fields["readable"], hud_fields["total"], state)
                self.assertEqual(hud_fields["clipped"], "0", state)

                top = [l for l in lines if l.startswith(f"MOBILE UI STATE PROOF top state={state} ")]
                self.assertEqual(len(top), 1, f"Top-Karten-Zeile fehlt: {state}")
                if state == "waiting":
                    self.assertIn("candidates=4 visible=2 hiddenByDesign=0 reason=waiting_on_peers", top[0])
                    rects = _mobile_rects(top[0].split("reason=waiting_on_peers", 1)[1])
                    self.assertGreaterEqual(len(rects), 2, "Mindestens zwei obere HUD-Karten messen")
                    for name, x, y, w, h in rects:
                        self.assertGreater(w, 1.0, name)
                        self.assertGreater(h, 1.0, name)
                        self.assertGreaterEqual(x, -1.5, name)
                        self.assertGreaterEqual(y, -1.5, name)
                        self.assertLessEqual(x + w, 1601.5, name)
                        self.assertLessEqual(y + h, 721.5, name)
                    for first in range(len(rects)):
                        for second in range(first + 1, len(rects)):
                            _, ax, ay, aw, ah = rects[first]
                            _, bx, by, bw, bh = rects[second]
                            overlap_x = min(ax + aw, bx + bw) - max(ax, bx)
                            overlap_y = min(ay + ah, by + bh) - max(ay, by)
                            self.assertFalse(overlap_x > 1.0 and overlap_y > 1.0,
                                             f"Obere HUD-Karten überlappen: {rects[first][0]}/{rects[second][0]}")
                else:
                    self.assertIn("candidates=4 visible=0 hiddenByDesign=1 reason=shop_open", top[0], state)

                buttons = [l for l in lines if l.startswith(f"MOBILE UI STATE PROOF button state={state} ")]
                self.assertEqual(len(buttons), int(fields["buttons"]), state)
                non_empty = 0
                for button in buttons:
                    if 'text=""' in button:
                        continue
                    non_empty += 1
                    self.assertIn("textInside=1 textFits=1", button, f"Buttontext abgeschnitten: {button[:120]}")
                if state != "levelup":
                    self.assertGreater(non_empty, 0, state)

                sections = [l for l in lines if l.startswith(f"MOBILE UI STATE PROOF sections state={state} ")]
                self.assertEqual(len(sections), 1, f"Sektionszeile fehlt: {state}")
                marker_lines = [l for l in lines if l.startswith(f"MOBILE UI STATE PROOF markers state={state} ")]
                self.assertEqual(len(marker_lines), 1, f"Markerzeile fehlt: {state}")
                for marker in markers[state]:
                    self.assertIn(marker, marker_lines[0], f"Marker fehlt in {state}: {marker}")
                state_text = "\n".join(l for l in lines if f"state={state}" in l)
                if state == "fusion":
                    self.assertIn("recipes=", sections[0])
                    self.assertIn("Basis gewählt", state_text)
                    self.assertIn("Zutat gewählt", state_text)

        # Fusion must be reached and driven through the real UI paths.
        actions = [l for l in lines if l.startswith("MOBILE UI STATE PROOF action state=fusion ")]
        self.assertTrue(any('name=fusion_enter clicked=1 label_before="Waffen fusionieren"' in l for l in actions),
                        "Einstieg über echten Waffen-fusionieren-Knopf fehlt")
        self.assertTrue(any("name=fusion_base slot=0 clicked=1" in l for l in actions), "Basis-Auswahl fehlt")
        self.assertTrue(any("name=fusion_ingredient slot=1 clicked=1" in l for l in actions), "Zutaten-Auswahl fehlt")
        self.assertTrue(any("name=fusion_recipe_swipe side=left handled=1 inside=1" in l and "page_after=2" in l for l in actions),
                        "Echter Wisch auf Rezeptseite 2 fehlt")
        self.assertTrue(any(
            'name=fusion_recipe_goal page=2 recipe="Thermoschock-Darts" clicked=1 label_before="ZIEL" label_after="ZIEL LÖSEN"' in l
            for l in actions), "Tap auf zweites Rezept-ZIEL fehlt")
        for page in (3, 4, 5):
            self.assertTrue(any(f"name=fusion_recipe_next clicked=1" in l and f"page_after={page}" in l for l in actions),
                            f"Weiterblättern auf Rezeptseite {page} fehlt")
        for page in (4, 3, 2):
            self.assertTrue(any(f"name=fusion_recipe_prev clicked=1" in l and f"page_after={page}" in l for l in actions),
                            f"Zurückblättern auf Rezeptseite {page} fehlt")

        recipe_pages = [l for l in lines if l.startswith("MOBILE UI STATE PROOF recipe_page state=fusion ")]
        self.assertEqual(len(recipe_pages), 5, "Alle fünf Rezeptseiten müssen gemessen sein")
        for page, line in enumerate(recipe_pages, start=1):
            self.assertIn(f"page={page}/5 name=", line)
        self.assertEqual(recipe_page_problems(recipe_pages), [], "Rezeptseite nicht vollständig lesbar")
        self.assertIn(
            'role=recipe_formula text="REZEPT · Thermoschock-Darts · SAMMELN 0/2 · Dartpfeile + Feuerwehrflammer + Frostkanone" fits=1 inside=1',
            log)
        self.assertIn(
            'role=recipe_description text="Dartpfeile entzünden und verlangsamen Gegner." fits=1 inside=1', log)
        self.assertIn('role=recipe_page text="2/5" fits=1 inside=1', log)

        # 135 % text on the compact phone scale: page 1 recipe row must stay complete.
        proof_135 = ROOT / "Docs" / "evidence" / "android-mobile-states-20261221-135"
        self.assertTrue((proof_135 / "ui_state_proof.log").is_file(), "135-%-Proof-Log fehlt")
        log_135 = (proof_135 / "ui_state_proof.log").read_text(encoding="utf-8")
        self.assertIn("MOBILE UI STATE PROOF config textPercent=135 interfaceScalePercent=80", log_135)
        self.assertIn("MOBILE UI STATE PROOF DONE result=PASS fails=0 states=5", log_135)
        self.assertNotIn("kind=issue", log_135)
        lines_135 = log_135.splitlines()
        recipe_pages_135 = [l for l in lines_135 if l.startswith("MOBILE UI STATE PROOF recipe_page state=fusion ")]
        self.assertEqual(len(recipe_pages_135), 5, "135-%-Proof misst nicht alle fünf Rezeptseiten")
        self.assertEqual(recipe_page_problems(recipe_pages_135), [], "Rezeptseite bei 135 % nicht vollständig")
        self.assertTrue(any(
            'page=2/5 name="Thermoschock-Darts"' in l and 'clipped=0' in l for l in recipe_pages_135),
            "135-%-Proof Seite 1/2 Thermoschock-Darts fehlt")
        for name in ("waiting", "reserved_sold", "fusion", "contract", "levelup"):
            path = proof_135 / f"{name}.png"
            self.assertTrue(path.is_file(), f"135-%-Screenshot fehlt: {path.name}")
            with Image.open(path) as image:
                self.assertEqual(image.size, (1600, 720), f"135 % {name}")
        for page in range(1, 6):
            path = proof_135 / "fusion_recipes" / f"recipe_{page}.png"
            self.assertTrue(path.is_file(), f"135-%-Rezept-Screenshot fehlt: {path.name}")
            with Image.open(path) as image:
                self.assertEqual(image.size, (1600, 720), f"135 % recipe_{page}")

    def test_live_chat_corner_keeps_fertig_clear(self) -> None:
        """Der echte Slate-Chat-Button im 135-%-Lauf verdeckt 'Fertig' nicht."""
        proof = ROOT / "Docs" / "evidence" / "android-mobile-states-20261221-chat"
        log_path = proof / "ui_state_proof.log"
        self.assertTrue(log_path.is_file(), f"Chat-Proof-Log fehlt: {log_path}")
        log = log_path.read_text(encoding="utf-8")
        self.assertIn("MOBILE UI STATE PROOF config textPercent=135 interfaceScalePercent=80", log)
        self.assertIn("MOBILE UI STATE PROOF DONE result=PASS fails=0 states=5", log)
        self.assertNotIn("kind=issue", log)
        self.assertNotIn("shop_button_overlapped_by_chat", log)
        lines = log.splitlines()
        rect_re = re.compile(
            r"=(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?)"
        )
        for state in ("reserved_sold", "fusion", "contract", "levelup"):
            state_line = [l for l in lines if l.startswith(f"MOBILE UI STATE PROOF state={state} ")]
            self.assertEqual(len(state_line), 1, f"Zustandszeile fehlt: {state}")
            self.assertIn("result=PASS fails=0 viewport=1600x720", state_line[0], state)
            chat = [l for l in lines if l.startswith(f"MOBILE UI STATE PROOF chat state={state} ")]
            self.assertEqual(len(chat), 1, f"Echte Chat-Geometrie fehlt: {state}")
            self.assertIn("visible=1", chat[0], chat[0])
            cm = rect_re.search(chat[0].split("visible=1", 1)[1])
            self.assertIsNotNone(cm, chat[0])
            cx, cy, cw, ch = (float(v) for v in cm.groups())
            self.assertGreater(cw, 20.0, chat[0])
            self.assertGreater(ch, 20.0, chat[0])
            self.assertGreaterEqual(cx, 0.0, chat[0])
            self.assertGreaterEqual(cy, 0.0, chat[0])
            self.assertLessEqual(cx + cw, 1600.5, chat[0])
            self.assertLessEqual(cy + ch, 720.5, chat[0])
            if state == "levelup":
                cards = [l for l in lines if l.startswith("MOBILE UI STATE PROOF button state=levelup ")
                         and 'text=""' in l]
                self.assertEqual(len(cards), 3, "Drei Stufenaufstiegs-Karten erwartet")
                lm = rect_re.search(cards[-1].split("rect=", 1)[1] if False else cards[-1])
                self.assertIsNotNone(lm, cards[-1])
                lx, ly, lw, lh = (float(v) for v in lm.groups())
                self.assertLessEqual(lx + lw, cx - 1.0,
                                     f"Levelup-Karte ({lx + lw:.1f}) ueberlappt Chat ({cx:.1f})")
                self.assertEqual(lw, 447.5, cards[-1])
                continue
            fertig = [l for l in lines if l.startswith(f"MOBILE UI STATE PROOF button state={state} ")
                      and 'text="Fertig"' in l]
            self.assertEqual(len(fertig), 1, f"Fertig-Button fehlt: {state}")
            self.assertIn("enabled=1 textInside=1 textFits=1", fertig[0], fertig[0])
            fm = rect_re.search(fertig[0])
            self.assertIsNotNone(fm, fertig[0])
            fx, fy, fw, fh = (float(v) for v in fm.groups())
            self.assertLessEqual(fx + fw, cx - 1.0,
                                 f"Fertig ({fx + fw:.1f}) ueberlappt Chat ({cx:.1f}) in {state}")
        if Image is not None:
            for name in ("waiting", "reserved_sold", "fusion", "contract", "levelup"):
                path = proof / f"{name}.png"
                self.assertTrue(path.is_file(), f"Chat-Proof-Screenshot fehlt: {path.name}")
                with Image.open(path) as image:
                    self.assertEqual(image.size, (1600, 720), f"Chat-Proof {name}")

    def test_live_bounty_panel_stays_above_elite_bar(self) -> None:
        """Kopfgeld-Panel und Elite-Leiste im echten Welle-1-Lauf ueberlappen nicht."""
        proof = ROOT / "Docs" / "evidence" / "android-bounty-proof-20261221"
        log_path = proof / "hud_layout.txt"
        self.assertTrue(log_path.is_file(), f"Bounty-Layoutlog fehlt: {log_path}")
        lines = log_path.read_text(encoding="utf-8").splitlines()
        rect_re = re.compile(
            r"bounty=(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?) "
            r"boss=(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?),(-?\d+(?:\.\d+)?)"
        )
        samples = 0
        for line in lines:
            if not line.startswith("HUD LAYOUT "):
                continue
            match = rect_re.search(line)
            if not match:
                continue
            bx, by, bw, bh, ex, ey, ew, eh = (float(v) for v in match.groups())
            with self.subTest(sample=samples):
                self.assertGreater(bw, 40.0)
                self.assertGreater(bh, 40.0)
                self.assertGreater(ew, 40.0)
                self.assertGreater(eh, 20.0)
                self.assertGreaterEqual(bx, 0.0)
                self.assertGreaterEqual(by, 0.0)
                self.assertLessEqual(bx + bw, 1600.5)
                self.assertLessEqual(ey + eh, 720.5)
                self.assertAlmostEqual(bx, ex, delta=1.0)
                self.assertLessEqual(by + bh, ey - 1.0,
                                     f"Kopfgeld ({by + bh:.2f}) ueberlappt Elite ({ey:.2f})")
            samples += 1
        self.assertGreaterEqual(samples, 3, "Zu wenige Messungen mit Kopfgeld und Elite")
        trace = (proof / "trace.log").read_text(encoding="utf-8")
        self.assertIn("BOUNTY SPAWN wave=1 enemy=", trace)
        if Image is not None:
            shot = proof / "bounty_wave1.png"
            self.assertTrue(shot.is_file(), "Bounty-Screenshot fehlt")
            with Image.open(shot) as image:
                self.assertEqual(image.size, (1600, 720))
                self.assertGreater(max(ImageStat.Stat(image.convert("RGB")).stddev), 12.0)

if __name__ == "__main__":
    unittest.main()
