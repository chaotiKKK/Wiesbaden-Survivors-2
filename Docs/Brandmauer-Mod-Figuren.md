# Brandmauer: zwei Mod-Figuren und Parteien-Gegner

Arbeitsstand vom 16.12.2026. Basis: `ffa34aa` (v1.1.17).
Dieses Dokument beschreibt das Paket. Es ist kein Freigabe- oder Testbericht für einen Build.

## 1. Figuren

| | AfD-Defender | CDU-Überläufer |
|---|---|---|
| ID (stabil) | `brandmauer_afd` | `brandmauer_cdu` |
| Rolle | Schildwall, Nahkampf | Überläufer, Präzision |
| Startwaffe | `brandmauer_schildstoss` | `brandmauer_ordnungsgewehr` |
| Waffe | Melee, Bogen 1,5–1,8, Betäubung 0,5–0,8 s, Rückstoß 240–370 | Projektil, Durchschlag 2–5, 720–900 u/s |
| Fähigkeit | Sammelbefehl (`schiedsgericht`, zieht Gegner heran), 14 s | Schwachstelle (`markierung`, mehr Schaden), 10 s |
| Werte | +60 Leben, +30 Rüstung, +15 Nahkampf, +20 Rückstoß, −10 Tempo, −5 Ausweichen, +2 Regeneration | +10 Leben, +8 Tempo, +20 Fernkampf, +10 Krit, +15 Krit-Schaden, −5 Rüstung, −10 Nahkampf |
| Rig | `Sebastian` (133 uu) | `Sylvia` (126 uu) |
| Marke | AfD, Blau `#0489DB` | CDU, Schwarz/Weiß-Platte |

Die Fähigkeiten nutzen vorhandene, implementierte Kräfte. Es gibt keine neuen Ability-IDs und keine neue Ability-Logik. Anzeigename und Text sind mod-eigen.

Die Rigs sind vorhandene Meshy-Figuren. Es gibt keine neuen Charaktermodelle. `rig` in `characters.json` hält Arena und Vorschau auf demselben Körper.

Die CDU-Startwaffe `brandmauer_ordnungsgewehr` nutzt seit 16.12.2026 ein eigenes Meshy-Modell (`SM_WS2Starter_brandmauer_ordnungsgewehr`, Import nach `/Game/Art/Weapons/Starter`). Die Waffe läuft über die vorhandene Präzisions-Stilklasse (`slug`) mit eigenem Sound-Cue aus der `Starters()`-Tabelle. Der Content-Import nutzt nur das Mesh mit `M_WS2WeaponTint`; die Meshy-Textur bleibt in der vorbereiteten GLB und den Rohdownloads für Editor-Vorschau und Herkunft erhalten. Der AfD-Schildstoß (`brandmauer_schildstoss`) nutzt weiterhin das vorhandene Wrench-Mesh.

## 2. Mod-exklusive Auswahl

- Titel: `FIGUR WÄHLEN` öffnet die Auswahlseite mit beiden Karten (Marke, Rolle, Startwaffe, Werte, Fähigkeit).
- `MIT DIESER FIGUR WEITER` setzt die Auswahl und öffnet das normale Menü. Das Menü zeigt nur die zwei Mod-Figuren (`Mod`-Feld). Arena und Modus (Solo/LAN) bleiben dort.
- Das normale Menü zeigt keine Mod-Figur (`Hero.Mod.IsEmpty()`-Filter).
- `-ws2brandmauerhero=brandmauer_cdu` pinnt die Figur für Automationsläufe.
- Ein Mod-Held über `-ws2hero=` ohne Mod-Start fällt auf eine normale Figur zurück.

### 2.1 Eine Regel für die Figurenwahl

`WS2::HeroMode` in `WS2Data.h` ist die einzige Stelle, die entscheidet, ob der laufende Modus eine Figur ausgeben darf:

- `Allows(Db, Id, bModMode)` – die ID existiert und gehört zum Roster des Modus. Die Roster sind disjunkt: Figur mit `mod`-Kennzeichen = Modus an, ohne = Modus aus.
- `Resolve(Db, Id, bModMode, Slot)` – gibt die gewünschte ID zurück, wenn sie erlaubt ist. Sonst eine feste Ersatzfigur aus dem eigenen Roster (Slot-Rotation, dann erster Eintrag), danach die gültige Wunsch-ID, zuletzt `leonidas`. Ein kaputter Datensatz blockiert dadurch keinen Beitritt.
- `CountAllowed` – Anzahl der Figuren je Modus; die Tests und die Beitritts-Spur nutzen sie.
- Der Server prüft jede Quelle: Kommandozeile (`-ws2hero`), Solo-Spielstand, Beitritts-Option `hero` in `InitNewPlayer`, freie Plätze über `HeroForSlot` und ein zweites Mal beim Erzeugen des Pawns. Jede Ersetzung schreibt eine Zeile `HERO GATE source=... requested=... resolved=...`.
- `WS2.Brandmauer.HeroGate` prüft die Regel, die Disjunktheit der Roster und die Feld-Marken als Automationstest.

## 3. Gegner

`Content/Data/brandmauer_factions.json` ordnet alle 28 Gegner-IDs genau einer von vier Fraktionen zu:

| Fraktion | Farbe (UI) | Arena-Tint | Marke | Platte | Gegner |
|---|---|---|---|---|---|
| SPD | `#E3000F` | `#FF4D4D` | `T_SPD` | `#F7D2D4` | runner, shooter, tank, healer, elite, mortar, sentinel, juggernaut |
| Grüne | `#1AA037` | `#4FD46B` | `T_Gruene` | `#D3EDD8` | flyer, spitter, ghost, blinker, weaver, bomber, siren |
| Die Linke | `#BE3075` | `#E86AA8` | `T_DieLinke` | `#F0D5E6` | swarm, walker, exploder, summoner, spliter, shardling, leech |
| BSW | `#8C2E5B` | `#C25A8E` | `T_BSW` | `#3D1F2E` | charger, shielder, shielded, vampire, spinner, mirror |

- Im Arena-Körper: `WS2BrandmauerFactions::EnemyTint` ersetzt den bisherigen Messing-Tint. Autoren-VAT-Körper bekommen eine 55-%-Weiß-Mischung, damit die Atlas-Details sichtbar bleiben.
- In der Oberfläche: Die Auswahlseite zeigt alle vier Gegner-Marken. Der Titel zeigt AfD/CDU/BSW bereits unverändert.

### 3.1 Marke am Feldgegner

- Normale Gegner tragen ihre Marke als flache Plakette auf der Oberseite des Modells. Die Höhe wird aus den Mesh-Grenzen und dem Maßstab abgeleitet; schwebende Untertassen erhalten zusätzlich ihren Höhenversatz. Die Lage und Lesbarkeit bei animierten Modellen müssen im gerenderten Spiel geprüft werden. Bosse erhalten bislang keine eigene Plakette.
- Geometrie und Material sind vorhanden: `/Engine/BasicShapes/Plane` und `M_WS2ArenaZoneOverlay`. Dieses Material ist unlit, transluzent, depth-getestet, für instanzierte Meshes gebaut und hat genau einen Textur-Parameter (`ZoneOverlay`). Farb- und Deckkraftkanal kommen aus derselben Marke, deshalb bleibt das Alpha der Marke erhalten.
- Vier Logo-Schichten und vier Platten-Schichten, je eine pro Fraktion, halten die Zeichenaufrufe bei höchstens acht, egal wie viele Gegner laufen. Kein Actor und kein Bauteil pro Gegner.
- Die Plattenfarbe steht in der JSON (`plate`) und richtet sich nach der Helligkeit der Marke: dunkle Marken (CDU, SPD) bekommen eine helle Platte, die weiße BSW-Marke eine dunkle. `Tools/check_brandmauer_logo_contrast.py` misst die Marken und prüft mindestens 60 Helligkeitsstufen Abstand.
- Boss-Gegner tragen keine Plakette; sie sind über Größe, Namen und Bossleiste erkennbar.
- Schalter: `ws2.BrandmauerBadges=0` schaltet die Marken ab, `ws2.BrandmauerBadgeScale` ändert die Größe, `ws2.BrandmauerBadgeYaw` die Drehung der Plakette (Standard 90).
- Grenze: Die Marken wurden nicht gerendert. Die Lesbarkeit aus der Draufsicht ist deshalb statisch begründet, nicht gesehen.

## 4. Multiplayer und Speicherstand

- Kein neues Netzfeld und kein neuer RPC. Die Helden-ID ist weiterhin ein `FString`.
- `HeroForSlot` (Beitretende) und der Figurenwunsch des Gastes laufen beide durch `WS2::HeroMode`.
- `UWS2SoloCheckpoint` hat bereits `HeroId` und `bBrandmauer`. Keine Versionserhöhung, kein neues Feld.
- Alte Speicherstände mit `leonidas` laden unverändert; ein Stand mit Mod-Figur lädt nur im Modus, der ihn geschrieben hat.
- Ein Gast, der über das normale Menü einem Mod-Gastgeber beitritt, erhält jetzt eine Mod-Figur aus dem Roster des Gastgebers statt seiner normalen Figur. Umgekehrt erhält ein Mod-Gast bei einem normalen Gastgeber eine normale Figur. Beides ist deterministisch und steht als `HERO GATE`-Zeile im Log.

## 5. Android-Budget

- Neue gestagte Datei: `Content/Data/brandmauer_factions.json`, 2.253 Byte (Plattenfarbe ergänzt). Sie fällt unter die bestehende Regel `+DirectoriesToAlwaysStageAsUFS=(Path="Data")`.
- Keine neue Textur, kein neues Mesh, kein neues Material. Die sechs Logo-Texturen (177.467 Byte) sind seit v1.1.17 im Paket. Die Plaketten nutzen `/Engine/BasicShapes/Plane` (über `+DirectoriesToAlwaysCook=(Path="/Engine/BasicShapes")` bereits im Paket) und das Boden-Overlay-Material aus v1.1.17.
- Die Fraktionssuche läuft einmal beim Aufbau der Plaketten, nicht pro Frame.
- Zeichenaufrufe: höchstens vier Logo-Schichten plus vier Platten-Schichten. Die Instanzen werden wie die Gegnerkörper pro Frame neu geschrieben.
- Kostenrisiko: Die Marken haben keine Mipmaps (Import mit `TMGS_NO_MIPMAPS`). Bei kleiner Darstellung kann das flimmern; eine zweite Importreihe mit Mipmaps bräuchte den Editor.
- Laufzeitgröße auf dem Gerät nicht gemessen.

## 6. Grenzen

- Kein Kompilieren, kein Build, kein Automationstest, kein Gerätelauf in diesem Auftrag. Der Code ist damit nicht als lauffähig belegt; die Automationstests sind geschrieben, aber nicht gelaufen.
- Die Optik der Tints, der Auswahlseite und der Feld-Marken wurde nicht angesehen.
- Die Waffenwerte sind gesetzt, nicht im Spiel gemessen.
- Die Parteifarben sind Näherungen an übliche Darstellungen, keine amtlichen Corporate-Design-Werte.
