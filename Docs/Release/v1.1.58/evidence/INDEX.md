# Belege 1.1.58 – Langzeitlauf Poco F7 Pro und HUD-Fix

Stand 23. Dezember 2026. Gerät: Poco F7 Pro (`f030379a`, Android 17,
Adreno 750). Rohlogs und vollständige Traces bleiben lokal in `Build/` und
sind nicht im Repository. Hier liegen die kompakten Auszüge.

## Langzeitlauf 1.1.57 (CampaignProof-Bot, Arena Neroberg, Leonidas, ranged)

Startkommando je Lauf: `-ws2trace=… -ws2hero=leonidas -ws2arena=neroberg
-ws2shoptestsolo=1 -ws2campaignproof -ws2campaignproofmove
-ws2campaignproofevade -ws2campaignprooffire -ws2campaignproofstrategy=ranged
-ws2campaignproofwaves=20 -ws2shot=-1` (keine Unverwundbarkeit).

| Lauf | Zeit | Wellen | Ergebnis | Intervalle | Ø fps | p99 ms | >33 ms | >50 ms | PSS max MB | Akku max °C | Thermal | Peak Gegner | App-Fehler Logcat |
| --- | --- | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: |
| 1 | 12:45–13:11 | 20 | Sieg (`COMPLETE wave=20 hp=279.38`), Boss 5/10/15/20 | 54.810 | 59,36 | 33,05 | 571 (1,04 %) | 19 | 753,9 | 36,0 | 0 | 432 | 0 |
| 2 | 13:16–13:22 | 7 | Niederlage Welle 7 (`kills=405 level=8`), Boss 5 besiegt | 18.164 | 59,50 | 19,07 | 119 (0,65 %) | 9 | 574,3 | 34,1 | 0 | 77 | 0 |
| 3 | 13:23–13:35 | 11 | Niederlage Welle 11 (`kills=1002 level=14`), Boss 5/10 besiegt | 42.202 | 59,59 | 19,64 | 237 (0,56 %) | 19 | 616,0 | 35,2 | 0 | 280 | 0 |

- 5-s-Buckets (Perf.json): Lauf 1 n=261, Ø 59,58 fps, Minimum 49,33 fps
  (1 Bucket < 50, 2 < 55); Lauf 2 n=54, Minimum 58,21 fps (0 < 55);
  Lauf 3 n=125, Minimum 58,22 fps (0 < 55).
- Frame-Abstände p50/p95/p99: 16,65/17,75/33,05 ms (Lauf 1),
  16,65/17,28/19,07 ms (Lauf 2), 16,65/17,24/19,64 ms (Lauf 3).
- Maximale Einzelabstände 152,4 / 101,6 / 115,8 ms (einzelne Spitzen, kein
  anhaltendes Ruckeln).
- Logcat: 0 App-/Engine-Treffer nach Ausschluss fremder
  `BluetoothServiceJni`-Meldungen; sauberer `LOGOUT` je Lauf.

Dateien: `summary_run1.txt`, `summary_run2.txt`, `summary_run3.txt`
(Per-Wave-Tabellen aus `Build/soak-1157/analyze.py`), `logcat_summary.txt`.

## HUD-Regression und Fix

| Datei | Inhalt |
| --- | --- |
| `device_1157_wave1_statcard.png` | Lauf 1, Welle 1: Stat-Karte „GEGNER 12/max 14 · BESIEGT 3 · MATERIAL 49“ oben rechts sichtbar |
| `touch_1157_wave1_statcard.jpg` | Interaktiver Lauf 1.1.57, Welle 1: Karte sichtbar |
| `touch_1157_shop_open.jpg` | Shop offen, Karte ausgeblendet |
| `touch_1157_reroll.jpg` | Nach Tap „Neue Angebote“ (Trace `REROLL 1 mode=paid cost=7`) |
| `touch_1157_after_finish_bug_missing_card.jpg` | Nach „Fertig“ (Trace `SHOP player ready wave=1 revision=2`): Karte weg, Slot bleibt leer |
| `touch_1157_wave3_bug_missing_card.jpg` | Welle 3: Karte weiter unsichtbar (Regression 1.1.57) |
| `touch_1157_pause.jpg` | Pausenmenü mit „Weiterspielen“ |
| `touch_1157_resume_bug_missing_card.jpg` | Nach Resume: Karte weiter unsichtbar, Wellenkarte auf gleicher y-Position |
| `warp_1158_after_shop_statcard.jpg` | 1.1.58 WARP, Welle 2 nach Shop: Karte wieder sichtbar (Ausschnitt rechts) |
| `warp_1158_after_shop_full.jpg` | 1.1.58 WARP, voller Screenshot 1200×540 |
| `touch_trace_excerpt.txt` | Trace-/Touch-Auszug des interaktiven Laufs |

## Prüfungen 1.1.58

- Editor-Build: `PASS` (`Build/build_1158_editor.log`).
- Lokaler Release: `RELEASE_ALL_LOCAL_OK` für v1.1.58
  (`Build/release_all_1.1.58_local.log`), APK 262.250.447 Bytes, Version 1.1.58
  (75), SHA-256 `DBC1C59F…0736B80`.
- Automation: 208/208 Success (`Build/automation_full_1158.log`).
- Python: 434 Tests OK, 2 übersprungen (`Build/python_release_1.1.58.log`).
- WARP: Auto-Shop-Lauf (`-ws2auto=1 -ws2invuln=1`), Wellen 1 → 2, Karte nach
  Shop sichtbar (`Build/warp-1158/`).
- Gerät 1.1.58 (Poco F7 Pro, `f030379a`, 14:08–14:11): 1.1.58 (75) über 1.1.57
  installiert (Fortschritt erhalten); interaktiver Lauf bis Welle 3
  (`device_1158_summary.txt`): Shop offen, Reroll („Neue Angebote“, 7 Material),
  „Fertig“, Welle 2 mit Statistik-Karte („GEGNER 5 / max 34 · BESIEGT 4 ·
  MATERIAL 43“), Pause/„Weiterspielen“ mit weiter sichtbarer Karte, Fähigkeit X
  (`ABILITY CAST id=loeschstrahl`); Logcat 12.273 Zeilen, 0 App-/Engine-Treffer.

| Datei | Inhalt |
| --- | --- |
| `device_1157_wave1_statcard.png` | 1.1.57, Lauf 1 Welle 1: Stat-Karte sichtbar |
| `touch_1157_wave1_statcard.jpg` | 1.1.57 interaktiv, Welle 1: Karte sichtbar |
| `touch_1157_shop_open.jpg` | 1.1.57 Shop offen, Karte ausgeblendet |
| `touch_1157_reroll.jpg` | 1.1.57 nach „Neue Angebote“ |
| `touch_1157_after_finish_bug_missing_card.jpg` | 1.1.57 nach „Fertig“: Karte weg (Regression) |
| `touch_1157_wave3_bug_missing_card.jpg` | 1.1.57 Welle 3: Karte weiter unsichtbar |
| `touch_1157_pause.jpg` | 1.1.57 Pausenmenü |
| `touch_1157_resume_bug_missing_card.jpg` | 1.1.57 nach Resume: Karte weiter unsichtbar |
| `device_1158_shop_open.jpg` | 1.1.58 Shop offen (Welle 1 beendet) |
| `device_1158_reroll.jpg` | 1.1.58 nach Reroll (Angebote neu, 43 Material) |
| `device_1158_wave2_after_shop_statcard.jpg` | 1.1.58 Welle 2 nach „Fertig“: Karte wieder sichtbar |
| `device_1158_wave2_after_shop_right.jpg` | 1.1.58 Ausschnitt rechts: „GEGNER 5 / max 34 · BESIEGT 4 · MATERIAL 43“ über der Wellenkarte |
| `device_1158_pause.jpg` | 1.1.58 Pausenmenü mit „Weiterspielen“, Karte bleibt sichtbar |
| `device_1158_resume_statcard_right.jpg` | 1.1.58 nach Resume: Karte sichtbar („GEGNER 48 / max 48 · BESIEGT 9 · MATERIAL 51“) |
| `device_1158_wave3_shop.jpg` | 1.1.58 Shop Welle 3 nach Fähigkeit X |
| `warp_1158_after_shop_statcard.jpg` | 1.1.58 WARP, Welle 2 nach Shop: Karte sichtbar (Ausschnitt) |
| `warp_1158_after_shop_full.jpg` | 1.1.58 WARP, voller Screenshot 1200×540 |
| `device_1158_summary.txt` | Logcat-Zähler und Trace-Auszug des 1.1.58-Gerätelaufs |
| `touch_trace_excerpt.txt` | Trace-/Touch-Auszug des 1.1.57-Laufs |
