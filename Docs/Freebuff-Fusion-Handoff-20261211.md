# Waffenfusion – Freebuff-Handoff (Stand 2026-12-11)

## Gesicherter Codex-Stand

- Branch: `ws2/weapon-fusion-mutator-20261211`
- Commit: `eca705b Add optional bounded weapon fusion mutator`
- Basis: `63adbfb Avoid unity build navigation name collision`
- Backup-Branch (lokal): `backup/codex-fusion-eca705b` → `eca705b`
- Arbeitsbaum: `C:/Users/HP/.codex/worktrees/ws2-weapon-fusion-mutator-20261211/WiesbadenSurvivors2`
- Codex-Doku: `Docs/Waffenfusion-Mutator-20261211.md`
- Freebuff-Doku außerhalb: `D:/WS2-Freebuff-Codex/WAFFENFUSION-MUTATOR-HANDOFF-20261211.md`

## Meshy-Asset-Inventur

Pfad (außerhalb des Repos): `D:/WS2-Freebuff-Codex/Assets/Meshy/`

| Rezept | Ordner | Dateien |
|---|---|---|
| Glutpfeile | `FusedWeapons/Glutpfeile/` | model.glb, model.obj, model.mtl, texture_0_base_color.png, texture_0_metallic.png, texture_0_normal.png, texture_0_roughness.png, thumbnail.png, meta.json |
| Frostpfeile | `FusedWeapons/Frostpfeile/` | (gleiche Dateien) |
| Thermoschock-Darts | `FusedWeapons/Thermoschock-Darts/` | (gleiche Dateien) |
| Gewitterstrahl | `FusedWeapons/Gewitterstrahl/` | (gleiche Dateien) |
| Eisschrot | `FusedWeapons/Eisschrot/` | (gleiche Dateien) |

Manifest: `D:/WS2-Freebuff-Codex/Assets/Meshy/manifest.json`

Kosten: 75 Credits (5 Vorschau à 5 + 5 Refine à 10). Guthaben vorher 4094,
nachher ~4019. Stil: stylisiert, Smart-Topology 4000 Faces, 2K PBR.

## UE-5.9-Import-Vorbereitung

1. GLB nach `Content/Weapons/Fused/<Rezept>/` importieren (Static Mesh).
2. Kollision: UCX oder Primitive; LOD0 = Import.
3. Auto-LOD: LOD1 50 %, LOD2 25 % Faces.
4. Texturen: BaseColor/Metallic/Roughness/Normal → Material-Instance
   `M_FusedWeapon_Base`; Normal als Normal-Map.
5. Skalierung/Sockets an bestehende HeldWeapon-Attachment-Punkte anpassen.
6. Keine neuen Animationen; bestehende Attack-Posen nutzen.

## Android-Optimierung

- Texture-Kompression ASTC 6x6 (4x4 für Normal-Maps).
- Mipmaps aktivieren.
- Ziel: < 2 MB pro Waffe im Paket.
- Polycount-Ziel nach LOD: < 2000 Faces für LOD2 (Android).
- Polycount/Größe der Meshy-Modelle noch nicht gemessen (offen).

## Testergebnisse (automatisiert, ohne UE-Build)

- Python-Datenvertrag `Tools/test_weapon_fusion_data.py`: 2/2 OK.
- Standalone-C++-Kern `D:/WS2-Fusion-Core-Test/fusion-test.exe`: OK (`WS2_FUSION_STANDALONE_CORE_OK`).
- `Tools/check_cpp_balance.py`: balanced.
- `Tools/check_lobby_ui.py`: 2 fehlende ältere Lobby-Beschriftungen
  (`GASTGEBER · BEREIT`, `MITSPIELER · WARTET AUF START`) – bereits im
  Ausgangscommit `63adbfb` nicht vorhanden, kein Regressionsnachweis.
- UE-Automation (`WS2.Mutator.WeaponFusion.*`, Checkpoint-, LAN-Tests):
  geschrieben, nicht ausgeführt (kein UE-Build).

## Offene Punkte

1. UE-Import und Runtime-Prüfung der Meshy-Modelle steht aus.
2. Polycount/Größe der generierten Modelle nicht gemessen.
3. Neue Rezepte (Dart+Tesla, Schrot+Flammer, Wasser+Frost, Tesla+Frost)
   nur als Datenentwurf, keine Meshes.
4. Fusionierte Waffen nicht zerlegbar/verkäuflich (Designentscheidung).
5. Save v2 von alten Builds nicht erkannt (beabsichtigt).
6. Sichtprüfung Shop/Touch/Controller auf echtem Gerät ausstehend.

## Änderungen durch Freebuff

- Keine Code-Änderungen im Arbeitsbaum.
- Diese Dokumentationsdatei hinzugefügt.
- Meshy-Assets außerhalb des Repos abgelegt.
- Backup-Branch `backup/codex-fusion-eca705b` erstellt.