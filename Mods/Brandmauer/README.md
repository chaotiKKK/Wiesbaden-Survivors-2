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
- `Mods/Brandmauer/Tools/import_meshy.py`: importiert die übrigen GLBs als
  `/Game/Art/Brandmauer/<slug>` in den Editor. Für einen isolierten Testlauf
  ohne bestehende Assets zu ändern, können `WS2_MESHY_DEST` (ein temporäres
  `/Game/...`-Ziel), `WS2_MESHY_SOURCES` und `WS2_MESHY_REPORT` (temporäre
  Dateien) gesetzt werden; `WS2_MESHY_FORCE_FS_FALLBACK=1` erzwingt den
  Dateisystem-Fallback in `flatten_scene()`.
- `Mods/Brandmauer/Tools/import_weapon.py`: importiert die Waffen-GLBs als
  `/Game/Art/Weapons/Starter/SM_WS2Starter_<slug>` (Ordnungsgewehr:
  `SM_WS2Starter_brandmauer_ordnungsgewehr`) und ersetzt das Meshy-Material
  durch `M_WS2WeaponTint`; die ungenutzte Textur wird aus Content entfernt.
- `Mods/Brandmauer/Tools/prepare_meshy_weapon.py`: dreht ein rohes Meshy-Waffen-GLB
  um 180° (Mündung +X) und schreibt `SM_WS2Starter_<slug>.glb`.
- `Mods/Brandmauer/Tools/check_weapon_orientation.py`: prüft am GLB, dass +X die
  schmale Laufseite ist.
- `Mods/Brandmauer/Preview/`: aktuelle Titelaufnahmen aus dem Shipping-Paket –
  `title.png` (1600×900), `title_1920.png` (1920×1080, Werbegrafik),
  `android_title_2340x1080.png` (20:9) sowie Lauf-Stills und OBS-Kulissen. Die
  früheren Aufnahmen mit dem falschen Freigabe-Satz sind entfernt.
- `Mods/Brandmauer/Release/android_solo_proof_r4.log`: Logcat-Auszug des
  Android-Solo-Starts (Development-APK, gleicher Quellstand) mit Kartenladen,
  Welle 1 und sechs `BRANDMAUER SKIN`-Zeilen.

### Isolierter Batch-Test

In Git Bash muss `MSYS_NO_PATHCONV=1` gesetzt sein, damit `/Game/...` nicht in
einen Windows-Pfad umgeschrieben wird. Deshalb werden die Dateipfade mit
`pwd -W` in Windows-Form gebildet. Temp-Quellen mit `ballot_box` und der
geskippten Waffe anlegen, dann normal und mit Fallback importieren:

```bash
python - <<'PY'
import json
src = "Mods/Brandmauer/Assets/Meshy/sources.json"
data = json.load(open(src, encoding="utf-8"))
assets = {k: data["assets"][k] for k in ("ballot_box", "brandmauer_ordnungsgewehr")}
json.dump({"version": data.get("version", 1), "assets": assets},
          open("Build/ordnungsgewehr-batch-sources.json", "w", encoding="utf-8"),
          indent=2, ensure_ascii=False)
PY
ROOT="$(pwd -W)"
UE="D:/Epic-Unreal/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
UP="$ROOT/WiesbadenSurvivors2.uproject"
SCRIPT="$ROOT/Mods/Brandmauer/Tools/import_meshy.py"
MSYS_NO_PATHCONV=1 WS2_MESHY_DEST=/Game/__WS2MeshyBatchTest \
  WS2_MESHY_SOURCES="$ROOT/Build/ordnungsgewehr-batch-sources.json" \
  WS2_MESHY_REPORT="$ROOT/Build/ordnungsgewehr-batch-report.json" \
  "$UE" "$UP" -run=pythonscript -script="$SCRIPT" -unattended -nosplash \
  -nullrhi -nosound -nop4 -abslog="$ROOT/Build/ordnungsgewehr-batch-main.log"
MSYS_NO_PATHCONV=1 WS2_MESHY_FORCE_FS_FALLBACK=1 \
  WS2_MESHY_DEST=/Game/__WS2MeshyFallbackTest \
  WS2_MESHY_SOURCES="$ROOT/Build/ordnungsgewehr-batch-sources.json" \
  WS2_MESHY_REPORT="$ROOT/Build/ordnungsgewehr-batch-fallback-report.json" \
  "$UE" "$UP" -run=pythonscript -script="$SCRIPT" -unattended -nosplash \
  -nullrhi -nosound -nop4 -abslog="$ROOT/Build/ordnungsgewehr-batch-fallback.log"
```

Danach die temporären Ziele `/Game/__WS2MeshyBatchTest` und
`/Game/__WS2MeshyFallbackTest` mit
`unreal.EditorAssetLibrary.delete_directory` löschen. Beide Läufe importieren
nur `ballot_box` in das Temp-Ziel und überspringen die Waffe; das
Content-Manifest bleibt unverändert. Belege: `Build/ordnungsgewehr-batch-main.log`,
`Build/ordnungsgewehr-batch-fallback.log` und `Build/ordnungsgewehr-batch-cleanup.log`.

## Meshy

Alle Modelle wurden mit der Meshy-API als Spiel-Assets erzeugt
(`meshy-t2.5`, Smart Topology, niedriges Gesichtsbudget), damit sie in Echtzeit
laufen. Der API-Key wird zur Laufzeit aus der lokalen Codex-Konfiguration gelesen
und ist nicht Teil dieses Repos.

Das Ordnungsgewehr (`brandmauer_ordnungsgewehr`) nutzt die für den Import um
180° gedrehte Fassung `SM_WS2Starter_brandmauer_ordnungsgewehr.glb`; die rohen
Meshy-Downloads bleiben als Herkunftsnachweis in `brandmauer_ordnungsgewehr.glb`
und `.fbx` erhalten. Im Spiel werden gehaltene Waffen wie alle anderen über
`M_WS2WeaponTint` eingefärbt. `import_weapon.py` setzt diesen Tint auch als
Material-Slot der importierten Starterwaffe und entfernt das ungenutzte
Meshy-Material samt 2K-Textur aus `Content/Art/Weapons/Starter`; die vorbereitete
GLB und die Rohdownloads behalten Textur und Material für Editor-Vorschau und
Herkunft.
