# Einreißen der Brandmauer

Ab Wiesbaden Survivors 2 **1.1.0** öffnet **Brandmauer** im Hauptmenü den
zusätzlichen Einsatz. Im Menü **Einsatz starten** lässt sich eine Solorunde
beginnen oder im LAN gemeinsam die Wiesbadener Innenstadt verteidigen. Ein
erreichter Wellenwechsel wird im Solo-Einsatz unter **Einsatz laden** angeboten.
Das Basisspiel hat eigene Einzelspielstände. Im LAN legt der Gastgeber den
Einsatz für die gesamte Gruppe fest.

## Wahlchronik

Bei der Landtagswahl am 6. September 2026 gewann die AfD 39 von 83 Mandaten.
Am 8. Dezember wählte der Landtag in Magdeburg den Ministerpräsidenten.
Ulrich Siegmund erhielt im ersten Wahlgang 41 Stimmen. Bei einer erforderlichen
Mehrheit von 42 Stimmen führte das zum zweiten Wahlgang. Dort wurde er mit
44 Stimmen gewählt. Tamara Zieschang (CDU) und Eva von Angern (Die Linke)
kandidierten ebenfalls. Die einzelnen Stimmabgaben waren geheim.
[Bundeswahlleiterin](https://www.bundeswahlleiterin.de/service/landtagswahlen/land-15.html) · [Landtag](https://www.landtag.sachsen-anhalt.de/artikel/wahl-des-ministerpraesidenten-am-8-dezember-2026-1) · [Associated Press](https://apnews.com/article/germany-far-right-alternative-for-germany-afd-85c284538c12f85fe6049dab4bfa8ac2)

## Fiktiver Einsatz in Wiesbaden

In der ersten Welle, **Auszählung**, rücken die Automaten bevorzugt frontal an.
In der zweiten Welle, **Lichtbruch**, öffnet sich die Lichtwand, und die Gegner
rücken bevorzugt von zwei Flanken an. Spawnwarnungen kündigen die Angriffe an.
Ab Welle drei spielt das **Nachspiel** mit der regulären Wellenfolge. Die
Wahlchronik steht im Mod-Titel. Spielfiguren und Gegner sind Teil der
erfundenen Wiesbadener Handlung.

| Startparameter für Tests | Wirkung |
| --- | --- |
| `-ws2brandmauer=1` | Öffnet direkt den Mod-Titel. |
| `-ws2brandmauer=2` | Startet einen Solo-Lauf in der Innenstadt mit Leonidas. |
| `-ws2brandmauerskins=0` | Schaltet beim aktiven Mod auf die ursprünglichen Gegnermodelle um. |
| `-ws2brandmauerobs=plenum` | Zeigt die neutrale Plenumskulisse. |
| `-ws2brandmauerobs=ballot` | Zeigt Urne und Stimmkarten im Nahbild. |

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

1. **Parlamentsarena** (Deko über der bestehenden Arena): Pult am Rand,
   leuchtende Lichtwand an der Nordkante, Bänke entlang der Seitenränder,
   Deckenlichtkränze, Pressetribüne.
2. **Wahlurne und Stimmkarten**, separat importierbar.
3. **Lichtwand** als animierte Paneele.
4. **Stofffahnen** mit ruhigem Schwung.
5. **Eigene fiktive Zeichen** (Schild mit abstraktem Fünf-Feld-Symbol).
6. **Gegner-Skins**: Messing-Automaten und Lichtkonstrukte als Farbpalette.
7. Umgebungsrequisiten: Rednerpult, Urne, Bänke, Kronleuchter, Pressetribüne.

Die ersten beiden Wellen verwenden eigene Anmarschrichtungen innerhalb der vorhandenen Spawnlogik.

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
