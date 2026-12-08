# Einreißen der Brandmauer — optionaler Wahl-Skin für Wiesbaden Survivors 2

**FIKTIVES SZENARIO.** Dieser Mod ist reine Präsentation. Er verändert keinen
Spielmodus, keine Gegner-KI, keine Wellen, keine Waffen, keine Trefferwerte und
keine Bosse. Er legt ein Wahl-Gewand über das bestehende Arena-Shooter-Spiel:
gleiche Bewegung, gleiche Waffen, gleiche Gegner, gleiche Wellen, gleiche Drops,
gleiche Level-ups, gleicher Händler, gleiche Bosse, gleiche Spielmodi.

Reale Politiker:innen, Demonstrierende und Wähler:innen sind keine Kampfziele und
kommen im Spiel nicht als Figuren vor. Die sechs Originalmarken stehen im
fiktiven Unterstützer- und Infobereich des Titels. Die fiktiven Maschinen und
Lichtkonstrukte in der Arena tragen eigene Abzeichen.

## Start

Die eigenständige Mod-Ausgabe öffnet ihren Titelscreen beim normalen Start.

| Flag | Wirkung |
| --- | --- |
| *(nichts)* | Öffnet den animierten Mod-Titel. Die Maschinen-Skins sind standardmäßig aktiv. |
| `-ws2brandmauer=0` | Öffnet das Basisspiel ohne Wahl-Gewand. |
| `-ws2brandmauer=1` | Zeigt den animierten Titelscreen. „WAHL-GEWAND STARTEN“ startet einen **echten Solo-Lauf** (`leonidas` / `innenstadt`). |
| `-ws2brandmauer=2` | Überspringt den Titelscreen und startet direkt einen echten Lauf im Wahl-Gewand (Solo, `leonidas` / `innenstadt`, Autostart). |
| `-ws2brandmauerskins=0` | Schaltet beim aktiven Mod für einen Vergleich auf die ursprünglichen Gegnermodelle um. |
| `-ws2brandmauerobs=plenum` | OBS/Streaming-Kulisse: neutrales Plenum ohne Text, ohne Interaktion. |
| `-ws2brandmauerobs=ballot` | OBS/Streaming-Kulisse: Nahaufnahme von Urne und Stimmkarten. |

Die Beta-Spielstände (`0.6.0-Beta1`) und Release-Pakete werden nicht angefasst;
der Mod liest und schreibt keine Save-Slots.

## Parteimarken

Die sechs Originalmarken (AfD, CDU, BSW, SPD, Bündnis 90/Die Grünen, Die Linke)
liegen als geprüfte PNG-Originale in `Mods/Brandmauer/Assets/Logos` und wurden
unverändert als UI-Texturen importiert (`/Game/Art/Brandmauer/Logos/T_<Name>`).
**Eine Freigabe der Rechteinhaber liegt nicht vor.** Die Marken dienen der
politischen Kennzeichnung des fiktiven Szenarios; die Rechte bleiben bei den
Parteien. Vor einer kommerziellen Nutzung oder Bewerbung ist die Verwendung
rechtlich zu klären.

- **Unterstützerstreifen (fiktiv):** AfD, CDU und BSW in Originalform; CDU steht
  auf einer hellen Platte, BSW auf einer dunklen, damit die Originalfarben lesbar
  bleiben. Die Farben selbst sind nicht verändert.
- **Politischer Infobereich:** SPD, Bündnis 90/Die Grünen und Die Linke mit
  Originalmarke und Namen, unabhängig von Kampfrollen.
- **Gegner:** weiterhin ausschließlich fiktive Maschinen und Lichtkonstrukte ohne
  Parteikennzeichen.

## Was das Wahl-Gewand ersetzt

Nur Texturen, Modelle, visuelle Effekte, Arena-Deko und den Titelscreen:

1. **Parlamentsarena** (Deko über der bestehenden Arena): Pult in der Mitte,
   leuchtende Lichtwand an der Nordkante, Bänke entlang der Seitenränder,
   Deckenlichtkränze, Pressetribüne.
2. **Wahlurne und Stimmkarten**, separat importierbar.
3. **Lichtwand** als animierte Paneele.
4. **Stofffahnen** mit ruhigem Schwung.
5. **Eigene fiktive Zeichen** (Schild mit abstraktem Fünf-Feld-Symbol).
6. **Gegner-Skins**: Messing-Automaten und Lichtkonstrukte als Farbpalette.
7. Umgebungsrequisiten: Rednerpult, Urne, Bänke, Kronleuchter, Pressetribüne.

Die Gegner-KI, Trefferboxen und Wellen bleiben die des Originals; die Skins
ändern nur die Farbe der vorhandenen Körper.

## Dateien

- `Source/WS2Gameplay/Public/WS2BrandmauerScreen.h` / `Private/WS2BrandmauerScreen.cpp`:
  Titelscreen, Zuschauer-Kulisse (`MakeObsBackdrop`) und In-Run-Abzeichen.
- `Source/WS2Gameplay/Private/WS2ArenaBrandmauer.cpp`: Arena-Deko, animierte
  Lichtwand und Stofffahnen. Ohne Meshy-Import baut sie die gleiche Silhouette
  aus Engine-Primitiven, damit nie ein Loch entsteht.
- `Mods/Brandmauer/Assets/Meshy/sources.json`: Herkunft jedes Meshy-Modells
  (Prompt, Task-ID, Credits, Download-Datei).
- `Mods/Brandmauer/Assets/Meshy/*.glb` / `*.fbx`: die einzelnen Modelle.
- `Mods/Brandmauer/Tools/meshy_generate.py`: erzeugt die Meshy-Charge neu.
- `Mods/Brandmauer/Tools/import_meshy.py`: importiert die GLBs als
  `/Game/Art/Brandmauer/<slug>` in den Editor.
- `Mods/Brandmauer/Preview/`: aktuelle Titelaufnahmen aus dem Shipping-Paket –
  `title.png` (1600×900), `title_1920.png` (1920×1080, Werbegrafik),
  `android_title_2340x1080.png` (20:9) sowie Lauf-Stills und OBS-Kulissen. Die
  früheren Aufnahmen mit dem falschen Freigabe-Satz sind entfernt.
- `Mods/Brandmauer/Release/android_solo_proof_r4.log`: Logcat-Auszug des
  Android-Solo-Starts (Development-APK, gleicher Quellstand) mit Kartenladen,
  Welle 1 und sechs `BRANDMAUER SKIN`-Zeilen.

## Meshy

Alle Modelle wurden mit der Meshy-API als Spiel-Assets erzeugt
(`meshy-t2.5`, Smart Topology, niedriges Gesichtsbudget), damit sie in Echtzeit
laufen. Der API-Key wird zur Laufzeit aus der lokalen Codex-Konfiguration gelesen
und ist nicht Teil dieses Repos.
