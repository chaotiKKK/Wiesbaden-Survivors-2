# Plan: Folgeaufgaben für das nächste Release

Stand: 26. Dezember 2026, nach Release 1.1.70.

Dieser Plan ist nur eine Liste. Keine der Aufgaben ist begonnen.

## 1. Menschliche Testrunde auf dem Telefon

**Ziel:** Prüfen, was ein Mensch nur mit dem Telefon sehen oder hören kann.

**Was zu prüfen ist:**
- Die Musik BINKA 40 ist auf dem Telefon hörbar und klar.
- Der Flash-Empfänger funktioniert.
- Das Spielgefühl ist gut.
- Der neue Ergebnisbildschirm lässt sich per Touch gut bedienen und scrollen.

**Schritte:**
1. Die Android-Datei (APK) von Release 1.1.70 auf das Telefon installieren.
2. Eine Spielrunde bis zum Ende spielen, einmal gewinnen und einmal verlieren.
3. Die Punkte in einer Prüfliste notieren: gut, unklar oder Fehler.
4. Fehler mit Datum, Uhrzeit und einem Foto festhalten.

**Fertig, wenn:** Die Prüfliste ist ausgefüllt und jeder Fehler hat einen Eintrag.

**Wer:** Eine Person mit dem Telefon.

## 2. LAN-Test mit zwei echten Geräten

**Ziel:** Prüfen, dass zwei Telefone oder PCs im selben Netzwerk (LAN) zusammen spielen können.

**Schritte:** (Details im `Docs/LAN_VALIDATION_RUNBOOK.md`)
1. Zwei Geräte im selben WLAN oder Kabelnetz starten. Beide mit Version 1.1.70.
2. Ein Gerät startet eine Koop-Partie als Host. Das andere tritt bei.
3. Eine ganze Runde zusammen spielen.
4. Verbindung kurz trennen und wieder verbinden. Prüfen, ob die Partie weiterläuft.
5. Ergebnisse und Fehler in einer Notiz festhalten.

**Fertig, wenn:** Eine ganze Runde läuft mit beiden Geräten ohne Abbruch, und die Notiz ist geschrieben.

**Wer:** Zwei Personen oder ein Gerät plus ein PC.

## 3. Ersatz für den Release-Rechner (Runner)

**Ziel:** Releases sind nicht mehr von einem einzigen PC abhängig.

Hinweis: Der "Runner" ist der Rechner, der das Release baut. Der bisherige Runner `WS2-HP-UE59` ist offline.

**Schritte:**
1. Einen zweiten Rechner mit Unreal Engine 5.9 einrichten (siehe `Docs/BUILD-UE59.md`). Oder den bisherigen Rechner wieder online bringen.
2. Dort einen Probelauf mit `python Tools/release_all.py --version <Version> --ue-root <Pfad> --stop-after-sim` machen. Dieser Befehl baut, verpackt, prüft Größe und Update-Simulation und endet mit `RELEASE_ALL_LOCAL_OK ... (not published)`. Er lädt nichts hoch und ändert kein GitHub-Release. Er prüft aber auch nicht, ob der Git-Baum sauber ist und ob das Tag stimmt. Die Windows-Dateien landen in `Dist/`. Die Android-Dateien landen standardmäßig in `D:/WS2-Android-<Version>`, die Simulation in `D:/WS2-Update-Sim-<Version>`.
3. Eine kurze Anleitung in `Docs/` schreiben: Wie man auf den Ersatz wechselt.
4. Hinweis: `release_all.py` hat den Schalter `--draft-only`. Er führt den vollen Veröffentlichungsweg bis zu einem geprüften Entwurf (Draft) aus. Der Entwurf bleibt privat und wird nicht veröffentlicht. Der Lauf endet mit `RELEASE_ALL_DRAFT_OK`. `--draft-only` und `--stop-after-sim` dürfen nicht zusammen stehen.

**Fertig, wenn:** Der Probelauf ist grün, und die Anleitung steht im Repository.

**Bekannt:** Der Release-Workflow (`.github/workflows/windows-release.yml`) startet bei jedem Tag `v*` und läuft nur auf einem Rechner mit den Labels `self-hosted, windows, x64, unreal-5.9`. Der Ersatz-Rechner braucht dieses Label, sonst startet der Workflow dort nicht. Der Workflow ruft `release_all.py` mit `--skip-build --skip-sim` auf und veröffentlicht das Release danach.

**Wer:** Eine Person mit Zugang zu beiden Rechnern.

## Reihenfolge

1. Telefon-Testrunde (zuerst, weil sie Entscheidungen für den Inhalt liefert).
2. LAN-Test mit zwei Geräten.
3. Release-Rechner-Ersatz (kann parallel zu 1 und 2 laufen).

## Offen für den Nutzer

- Termin für die Telefon-Testrunde festlegen.
- Zwei Geräte für den LAN-Test bereitstellen.
- Entscheiden, welcher Rechner der Ersatz-Runner wird.
