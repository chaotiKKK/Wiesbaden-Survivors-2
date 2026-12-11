# UE 5.9 Import und Android-Optimierung – Waffenfusions-Modelle

## Quelle

Meshy AI (Text-to-3D, Smart-Topology 4000 Faces, 2K PBR). Assets liegen
außerhalb des Repos unter `D:/WS2-Freebuff-Codex/Assets/Meshy/FusedWeapons/`.
Kosten: 75 Credits (5 Modelle). Manifest: `.../Assets/Meshy/manifest.json`.

## Import-Schritte (UE 5.9)

1. GLB nach `Content/Weapons/Fused/<Rezept>/` importieren (Static Mesh).
2. Kollision: UCX oder vereinfachte Primitive; LOD0 = Import.
3. Auto-LOD: LOD1 50 %, LOD2 25 % Faces.
4. Texturen BaseColor/Metallic/Roughness/Normal → Material-Instance
   `M_FusedWeapon_Base`; Normal als Normal-Map.
5. Skalierung/Sockets an bestehende HeldWeapon-Attachment-Punkte.
6. Keine neuen Animationen; bestehende Attack-Posen nutzen.

## Android-Optimierung

- Texture-Kompression ASTC 6x6 (4x4 für Normal-Maps).
- Mipmaps aktivieren.
- Ziel: < 2 MB pro Waffe im Paket.
- LOD2-Ziel: < 2000 Faces.
- Polycount/Größe der Meshy-Modelle noch nicht gemessen (offen).

## Offen

- Kein UE-Build durchgeführt; Import nicht verifiziert.
- Polycount/Größe der Modelle nicht gemessen.