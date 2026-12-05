# Titelmenü-Rahmen

Der Buttonrahmen wurde für WiesbadenSurvivors2 mit Meshy generiert und in Blender als transparente Frontansicht gerendert. Der Text wird erst im Spiel durch Slate gesetzt.

- Geometrie: Meshy t2.5, Task `01a245c8-2840-771e-b377-9ef3aa1cd7a1`.
- 2K-PBR-Textur: Meshy 7, Task `01a245ca-0c2e-720b-a56e-750f1f0537a1`.
- Verbrauch: zusammen 15 Credits aus dem freigegebenen Projektkontingent.
- `button-textured.glb`: 3.494 Flächen, SHA-256 `e0f6ca63edb3bc630fe303dfd88cbf3d67d4e5b64778803f1a3be125bcd37ec3`.
- `render_nineslice.py` rendert das GLB mit Blender 5.2.1 als transparente 1536 × 480 Pixel große Vorlage. Ein unabhängiger Render war pixelidentisch; PNG-Metadaten können die Dateiprüfsumme ändern. `render_nineslice_256.py` erzeugt eine kleinere Vergleichsversion.
- Das im Spiel verwendete Bild in voller Größe liegt unter `Content/Data/UI/Meshy_Title_Button.png`. Unreal soll den Ordner `Data` als UFS-Dateien für Windows und Android paketieren; die Paketprüfung dieses Entwicklungsstands steht noch aus.
