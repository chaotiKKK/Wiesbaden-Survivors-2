# Wiesbaden Survivors 2 – Version 1.1.28

**[Windows x64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.28/WiesbadenSurvivors2-1.1.28-Windows-x64.zip)** · **[Android ARM64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.28/WiesbadenSurvivors2-1.1.28-Android-arm64.apk)**

Stand: 15. Dezember 2026.

## Änderungen

- **Trefferrichtung.** Der rote Trefferbogen bleibt jetzt 0,55 s sichtbar und
  beginnt erst bei 35 % der Dauer auszublenden (vorher 0,38 s und 17 %). Der
  Hurt-Flash bleibt unverändert bei 0,42 s.
- **Boss-Phasen.** Alle acht Bosse haben für jede ihrer drei Phasen eine kurze
  Aufgabe und ein Gegenmittel in der Boss-Anzeige. Die Muster haben lesbare
  Regeln: Ringe und Kreuzlaser lassen eine Lücke, Fächer werden schmal oder
  breit, Steinschlag lässt einen Platz frei, und seitliche Charges zielen
  versetzt. Beschwörungen ergänzen die Phasen (Läufer, Drohnen, Zünder, Panzer,
  Elite, Geister, Weber, Bomber, Sirene, Spiegel, Spucker, Wächter,
  Juggernaut).
- **Fusionsrezepte im Shop.** Unter „Waffenplätze“ öffnet „Rezepte“ die Liste
  aller fünf Rezepte mit Formel, Wirkung, Status und Fortschritt aus dem
  Inventar. „Ziel“ merkt ein Rezept für die Runde; Shop-Karten zeigen dann
  `FUSION-BASIS` oder `FUSION-ZUTAT`, und die Statuszeile nennt Fortschritt,
  fehlende Zutaten oder `BEREIT`. Vor dem Bestätigen zeigt der Shop
  `Wird: …` mit Rezeptname und Wirkung oder `Wird: Experiment`.
- **Online-Koop per Direkt-IP.** Das Titelmenü und die Lobby heißen jetzt
  „MEHRSPIELER · ONLINE / LAN“. Der Gastgeber leitet UDP 7777 am Router auf
  seinen PC weiter und nennt seine öffentliche IPv4-Adresse; der Gast trägt sie
  im Feld „Öffentliche IP oder LAN-Suche“ ein. Die LAN-Suche über UDP 7779
  bleibt erhalten. Es gibt weiterhin kein Matchmaking, kein Konto und keinen
  Relay-Server.
- **Dokumentation.** `LAN_README.txt` im Paket beschreibt jetzt auch den
  Online-Weg über die öffentliche IP und die Portfreigabe.

## Noch nicht enthalten

- Kein Matchmaking, keine Lobby-Suche im Internet und kein Relay. Online braucht
  eine erreichbare öffentliche IP mit Portfreigabe; CGNAT oder DS-Lite blockiert
  den direkten Weg.
- Kein Test über zwei echte Netze oder mit einem Android-Gerät. Der Online-Weg
  nutzt denselben UDP-Transport wie der geprüfte LAN-Weg.
- Die Boss-Aufgaben sind kurze Hinweise und Musterregeln; die großen
  Phasenmechaniken aus dem Konzept (eigene Arenazustände, neue Gegner-KI)
  stecken nicht vollständig darin.

## Prüfstatus

- Editor-Build: `Result: Succeeded`.
- Gezielte Automationstests: `WS2.UI.PlayMode.DirectChoice`,
  `WS2.Mutator.WeaponFusion.*`, `WS2.Boss.Warning.ViewportIngress`,
  `WS2.Combat.Boss.PartyDamage` – 7 Tests, alle `Success`.
- Vollständige Automation: 112 Tests, alle `Success`, 0 `Fail`.
- Windows-Shipping, BuildCookRun und Paket `--verify`: bestanden.
- Android ARM64 Shipping: `Android package verified`, Version 1.1.28,
  Versionscode 45, Paket `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36.
- `Tools/check_android_release.py` und `package_windows_release.py --check-docs`
  bestanden.
- Windows- und Android-Build sowie Paket-Prüfung: siehe
  [Docs/Release-1.1.28.md](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/blob/v1.1.28/Docs/Release-1.1.28.md).

## Pakete

Die SHA-256-Werte und Byte-Größen stehen in
[Docs/Release-1.1.28.md](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/blob/v1.1.28/Docs/Release-1.1.28.md)
und im Block `DIST_ARTIFACTS` der README.
