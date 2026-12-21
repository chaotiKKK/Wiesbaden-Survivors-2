# Android-Bedienung und Barrierefreiheit (20./21. Dezember 2026)

> Committeter Stand: nur die Rang-9-Absätze; die vollständige UI-Doku steht im
> Arbeitsbaum.

## Übrige Standardansichten (Android)

- Mit dem Branch-Build 1.1.54 (Shipping, 21. Dezember 2026) liegen neue
  Telefon-Screenshots vom Poco F7 Pro vor: Titel mit Ladehinweis (vor/nach dem
  Update 1.1.53→1.1.54), Solo-Lobby, Solo-Bestätigung, Spielstart, Gameplay in
  Welle 1 und Niederlagen-Karte (`Docs/evidence/android-device-20261221/INDEX.md`);
  die Ansichten sind vollständig und lesbar. Optionen, Shop, Fusion und
  Level-up wurden in diesem Lauf auf dem Telefon nicht geöffnet; Optionen und
  Ergebnispanel wurden in dieser Runde nicht geändert.

## Offen

- Rang-9-Telefonabnahme mit dem Branch-Build 1.1.54 ist am 21. Dezember 2026
  durchgeführt: Lauf 1 (`ANDROID_ARM64_ACCEPTANCE_OK`, Exit 0; Update
  1.1.53→1.1.54, 30-min-Dauerlauf, 12 Screenshots: 3 Skript, 9 eigene); Lauf 2
  mit gehärtetem FPS-Gate als Historie (`ANDROID_ARM64_ACCEPTANCE_OK`, 9
  Screenshots in `run2_gehaertet/`); Lauf 3 mit dem finalen Skript (kein
  `gfxinfo`-Fallback, `find_crash_hits` mit Wortgrenze) bestätigte die
  Abnahme endgültig (Exit 0, alle 13 Checks `true`, `errors=[]`; 167 von 181
  Proben aus fortgeschriebener `Perf.json`, 0 Proben aus `gfxinfo`; 9
  Screenshots in `run3_final/`, zusammen 30;
  `Docs/evidence/android-device-20261221/INDEX.md`).
  Der Proof der fünf Nicht-Standard-Zustände läuft weiter auf Windows/WARP;
  diese Zustände (Warten, Level-up, Händler, Fusion, Rezepte) wurden in keinem
  Telefonlauf geöffnet. Offen bleiben Ton/Vibration (Q40), LAN mit
  zweitem Gerät, die Sichtprüfung der 1024er-Texturen und die menschliche
  Testrunde (Rang 1); die Automatik hielt keine Runde über Welle 1 hinaus am
  Leben.
