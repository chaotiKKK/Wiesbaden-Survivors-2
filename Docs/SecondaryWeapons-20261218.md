# Zweitwaffen im Laden und HUD (18. Dezember 2026)

Der Laden zeigt Wirkung, Abklingzeit und Schaden einer Zweitwaffe jetzt
vollständig und vergleichbar. Das HUD zeigt den Zweitwaffen-Slot mit Name,
Bereitschaft und Abklingzeitbalken. Der Katalog bleibt in diesem Schritt bei
45 Waffen; weitere heldengebundene Zweitwaffen sind als nächster Ausbauschritt
unten beschrieben.

## Laden

- `WS2HudStyle::WeaponOfferKind` (`Source/WS2UI/Public/WS2Hud.h`) beschriftet
  eine noch nicht besessene heldengebundene Waffe als
  `ZWEITWAFFE · STUFE <n>`. Ausbau einer bereits besessenen Waffe bleibt
  `AUSBAU · STUFE <alt> AUF <neu>`, normale Waffen bleiben `WAFFE · STUFE <n>`,
  passende Klassen bleiben `STUFE <n> · PASSEND`.
- `WS2HudStyle::WeaponOfferEffect` setzt die Kartenzeile für jede Waffe aus
  Daten in `Content/Data/weapons.json` zusammen:
  - Neu: `Zweitwaffe: Schaden <x>  ·  Takt <y> s` bei heldengebundenen Waffen,
    sonst `Schaden <x>  ·  Takt <y> s`; Zahlen mit deutschem Komma.
  - Ausbau: `Schaden <alt> → <neu>  ·  Takt <alt> → <neu> s`.
  - Zweite Zeile: `Wirkung: <Art>` (Nahkampf, Aura, Strahl, Wasserstrahl,
    Kegel, Kettenblitz, Geschoss, Ladung) plus alle vorhandenen Effekte:
    Gift/Brand, Verlangsamung, Betäubung, Kette, Projektile, Durchschlag,
    Heilung, Rückstoß, Fläche und direkte Heilung.
  - Giftblick zeigt damit z. B. `Zweitwaffe: Schaden 23  ·  Takt 2,60 s` und
    `Wirkung: Strahl · Gift 14/s für 3 s` (Stufe 5).
- `SWS2Hud::GetShopCard` nutzt beide Helfer für Titel, Label und Effekttext;
  die frühere Sonderformatierung nur für Giftblick entfällt, weil der
  Effekttext jetzt generisch aus den Waffendaten entsteht. `Offer.Effect`
  bleibt Vorrang, falls der Anbieter bereits einen Text setzt.

## HUD

- `FWS2SecondaryWeaponHud` (`Source/WS2Core/Public/WS2RunState.h`) trägt Name,
  Id, Stufe, Restabklingzeit, Balkenlänge und `bReady`.
- `AWS2PlayerPawn::GetSecondaryWeaponHud()` (`WS2PlayerPawn.cpp`) liest den
  ersten belegten Slot ab Index 1 (Slot 0 ist die geschützte Primärwaffe).
  Die Balkenlänge ist `GetAttackInterval()` der Waffe, die Restzeit
  `GetCheckpointCooldown()`; bei 0 s gilt die Waffe als bereit. Ein leerer
  Dart-Slot mit leerem Magazin meldet nicht bereit.
- Replikation/Koop: `FWS2CoopPlayer` (`WS2GameState.h`) trägt dieselben Felder,
  `AWS2GameMode::UpdateNetState` füllt sie aus dem Server-Pawn,
  `AWS2GameState::BuildHudState` kopiert sie in `FWS2RunState` (lokal und
  Fallback auf den ersten Mitspieler). `AWS2PlayerController::RefreshHudState`
  übernimmt für den lokalen Pawn die aktuellen Werte, wenn dieser einen
  Zweitwaffen-Slot hat; auf einem reinen Client bleiben die replizierten
  Serverwerte stehen.
- HUD-Zeile im linken Statusfeld (`WS2Hud.cpp`), direkt unter der
  Dart-Anzeige: `ZWEITWAFFE · <Name> · Bereit` in Grün oder
  `ZWEITWAFFE · <Name> · <x,y> s` in Orange, darunter ein 4 px hoher
  Fortschrittsbalken (grün bei bereit, orange beim Laden, Füllung
  `1 - Rest/Laenge`). Ohne Zweitwaffe ist die Zeile ausgeblendet. Mobile
  Ansicht: 20-px-Schrift mit Umbruch. Die Layout-Trace-Zeile enthält
  zusätzlich `secondaryRow=<x,y,w,h>`.
- `WS2HudStyle::SecondaryWeaponStateText` und `::SecondaryWeaponCharge` sind
  reine, testbare Formatierer für Text und Balkenfüllung.

## Tests und Belege

- Editor-Build: `RELEASE_BUILD_OK` (`Build/release_editor_secondary.log`).
- Headless-Automation (`UnrealEditor-Cmd.exe -NullRHI ... Automation RunTests
  WS2.`): 130/130 `Success`, 0 `Fail` (`Build/automation_secondary.log`).
  - Neu `WS2.Gameplay.SecondaryWeapon.HudState`: Sylvia kauft Giftblick als
    Zweitwaffe; Slot liefert Name/Id/Stufe/Balkenlänge, Start bereit,
    Restabklingzeit 1,5 s → nicht bereit, 0 s → bereit.
  - Neu `WS2.Gameplay.SecondaryWeapon.HudSnapshot`: `BuildHudState` kopiert
    Zweitwaffen-Felder aus der Koop-Zeile in den HUD-Zustand.
  - Erweitert `WS2.UI.Shop.RankFive`: `ZWEITWAFFE · STUFE 1`, Ausbau-Label,
    Giftblick-Effektzeile mit Schaden/Takt/Wirkung/Gift, Vergleichspfeile,
    normale Waffen bleiben `WAFFE · STUFE 1`, HUD-Text „Bereit“/„1,3 s“ und
    Balkenfüllung 0,5/1,0.
- Python: 208 Tests OK in den bestehenden Suiten (`Build/python_secondary.log`).
- `git diff --check` grün; `python Tools/package_windows_release.py
  --check-docs` → `DOC_ARTIFACTS_OK`.
- Belege: `Docs/evidence/secondaryweapons-20261218/`.

## Offene Grenzen

- Keine gerenderte Sichtprüfung der neuen HUD-Zeile in diesem Lauf
  (Headless-Automation prüft Zustand, Text und Balkenlogik, aber kein
  Screenshot); ein Zwei-Geräte-LAN-Lauf mit sichtbarem HUD steht aus.
  Beim nächsten sichtbaren HUD-Lauf prüfen: Zeile sitzt unter den Darts, ist
  bei Sylvia mit Giftblick sichtbar und wechselt beim Feuern von „Bereit“ auf
  Sekundenanzeige.
- Keine 2–3 weiteren heldengebundenen Zweitwaffen in diesem Schritt. Jede
  neue Katalogwaffe braucht eigenes Modell/Icon/Audio, fünf Stufen im
  Balance-Rahmen (`Tools/weapon_balance.py`), Muzzle-Proof-Erwartungen
  (`Tools/check_muzzle_proof.py`, 45 → neue Zahl) und eigene
  Balancing-Abnahme; ohne diese Daten wäre die Wahl nur ein Daten-Duplikat.
  Vorschlag für den nächsten Schritt: je eine weitere taktische Zweitwaffe
  für Leonidas (Fläche/Kegel), David (schwerer Durchschlag) und Petra
  (Rüstungsbrecher) mit eigener Art/Audio; danach `HeroWeapons`, Preisbänder
  und Muzzle-Proof gemeinsam aktualisieren.
- Tag `v1.1.43`, `Dist/Release-1.1.43` und veröffentlichte Pakete wurden
  nicht verändert.
