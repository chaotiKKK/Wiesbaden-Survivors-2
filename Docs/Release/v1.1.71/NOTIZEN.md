# Wiesbaden Survivors 2 · 1.1.71 (Windows und Android)

Stand 26. Dezember 2026. 1.1.71 ist ein Wartungsupdate. Spiel, Balance und
Bedienung bleiben wie in 1.1.70. Verbessert sind die Release-Werkzeuge.

## Änderungen

### Release-Werkzeuge

- **Schalter `--draft-only`** (`Tools/release_all.py`): führt den vollen
  Veröffentlichungsweg bis zu einem geprüften privaten Entwurf aus und endet
  mit `RELEASE_ALL_DRAFT_OK`. Der Entwurf bleibt privat. `releases/latest`
  wird nicht geprüft oder geändert. Der Schalter lässt sich nicht mit
  `--stop-after-sim` kombinieren und wird abgelehnt, wenn das Release schon
  öffentlich ist. Tests decken Erfolgspfad, Konflikt, Ablehnung und den
  Zweig selbst ab (`Tools/test_release_flow.py`).
- **Ersatz-Runner:** Der Tag-Workflow liest die Runner-Labels aus der
  Repository-Variable `RELEASE_RUNNER_LABELS`. Ohne Variable gelten die
  bisherigen Labels `self-hosted, windows, x64, unreal-5.9`. Die Anleitung
  steht in `Docs/Runner-Ersatz.md`. Die Vorprüfung
  `Tools/check_release_workflow.py` prüft den Standard, und
  `Tools/test_release_runner_fallback.py` testet das Lesen der Labels.
- **Testpläne:** `Docs/Plan-Naechstes-Release.md` nennt für die Telefon-Testrunde
  und den LAN-Test mit zwei Geräten jetzt Schritte und Bestehens-Kriterien.

### Enthalten aus 1.1.70

- Ergebnisstatistik nach dem Lauf („SCHADEN JE QUELLE“) und die Option
  „Bildschirm-Erschütterung aus“. Vollständige Beschreibung in
  `Docs/Release/v1.1.70/NOTIZEN.md`.

### Version und Update

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.71`, `Tag=v1.1.71`;
  `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.71`,
  `StoreVersion=88`; `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: Eintrag
  1.1.71; `Tools/check_android_arm64_device.py` und
  `Tools/test_check_android_arm64_device.py`: erwarten `1.1.71` (88).

## Prüfungen und Release-Build

- Release-Lauf `Tools/release_all.py --version 1.1.71 --ue-root
  D:/Epic-Unreal/UE_5.9` auf dem lokalen Rechner mit UE 5.9 (der Runner
  `WS2-HP-UE59` ist offline): Shipping-, Editor- und BuildCookRun-Schritt,
  Windows-ZIP, Android-APK, Größenprüfung, Delta 1.1.70 → 1.1.71 und
  Update-Simulation. Belege: `Build/release_all_1.1.71_local.log`.
- Python-Tests und Workflow-Vorprüfung laufen vor dem Bau und danach grün.

## Offen

- Die menschliche Testrunde auf dem Telefon (BINKA-40-Hörbarkeit,
  Flash-Empfänger, Spielgefühl, Ergebnisbildschirm per Touch) und der LAN-Test
  mit zwei echten Geräten brauchen Personen und Geräte.
