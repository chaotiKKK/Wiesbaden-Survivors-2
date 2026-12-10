# Waffen-Balance-Pass — T3-Ausreißer (9. Dezember 2026)

## Ziel und Messlatte

Dieser Pass behebt die **klaren Ausreißer** in der Waffenkurve, nicht die
gesamte Balance. Gemessen wird die rohe Einzelziel-DPS einer Waffe auf T3:

`DPS = damage × pellets / cooldown`

Die rohe DPS zählt alle Schrote als Treffer. Bei Streuung ist das eine
Obergrenze; die Berichtsspalte `T3 hit` multipliziert sie mit
`max(0,55, 1 − spread/2)`. Die Prüfung benutzt bewusst die rohe DPS, damit ein
neuer Ausreißer nicht durch eine günstige Streuannahme durchrutscht.

Leitplanken:

- Nicht-legendäre Waffen: T3 rohe DPS **höchstens 500**.
- Legendäre Waffen (`leg_…`): T3 rohe DPS **höchstens 1000**.
- Jede Waffe hat vier Stufen; Preis und rohe DPS sinken zwischen den Stufen nie.
- Keine Untergrenze: Linien- und Support-Waffen wie `giftblick` (Beam, 9,2 rohe
  DPS) oder `vortex` (Aura) wirken über Fläche und Nutzen, nicht über
  Einzelziel-DPS.

## Änderungen

| Waffe | T3 vorher | T3 nachher | Grund |
|---|---:|---:|---|
| RHEINGOLD-ORGEL (`leg_rheingold`) | 2916,7 | 909,1 | 6,6× über der nächsten Nicht-Legendären; die ganze Kurve war steil |
| Dienstpistole (`pistol`) | 68,0 | 80,0 | Start- und Fallback-Waffe lag unter jeder anderen Schusswaffe |
| Sporenwerfer (`spore`) | 40,0 | 52,3 | niedrigste T3-DPS; Giftwolke bleibt unverändert |
| Schwerkraftkanone (`gravgun`) | 40,0 | 50,0 | Pull und Explosion bleiben; Basisschaden war zu niedrig |
| Plasmawerfer (`plasma`) | 46,7 | 56,0 | Explosionsradius bleibt; Direktschaden war zu niedrig |
| Lichtbogenwerfer (`arc`) | 52,9 | 64,7 | Ladung bleibt; ungeladene Treffer waren zu schwach |
| Frostkanone (`frost`) | 55,6 | 64,4 | Verlangsamung bleibt; Schaden war zu niedrig |

Die RHEINGOLD-ORGEL wurde über alle Stufen geglättet, nicht nur auf T3:

| Stufe | Vorher | Nachher |
|---|---:|---:|
| T0 | 300,0 | 300,0 |
| T1 | 630,0 | 466,7 |
| T2 | 1303,7 | 711,1 |
| T3 | 2916,7 | 909,1 |

Die Salve behält zehn Rohre, die Explosion und den Elementarauftritt. Nur
Schaden und Takt sind angepasst; die Waffe bleibt die stärkste rohe
Einzelziel-Waffe im Spiel.

## Absichtlich nicht geändert

- **Taubenschwarm (444), Starfall (412), Schrottkanone (400):** hohe rohe DPS,
  aber 0,36–0,70 Streuung; nach Streufaktor bleiben rund 290–340. Eine
  zusätzliche Nerf-Runde ohne Playtest wäre geraten, nicht gemessen.
- **Kettensäge (273):** Nahkampf mit kurzer Reichweite und Bleed; rohe DPS ist
  hier kein fairer Vergleich zu Projektilen.
- **Giftblick (9,2):** Linien-Beam, der alle Gegner auf der Linie trifft; die
  Einzelziel-DPS unterschätzt die Wirkung.
- **Waffen mit Fläche, Ketten oder Kontrolle** (Tesla, Blitzableiter, Vortex,
  Flammer): ihr Nutzen steht nicht in der rohen DPS.

## Prüfung

```bash
py -3 Tools/weapon_balance.py --check
```

Erwartet: `PASS 43 weapons, 172 tiers`. Das Werkzeug liest die Laufzeitdatei
`Content/Data/weapons.json`, prüft Stufenform, Preise, DPS-Verlauf und die
T3-Obergrenzen. Die Referenztabelle `Data/weapons.csv` wurde für die sieben
geänderten Waffen mitgezogen.

**Grenze:** Das ist eine berechnete Datenprüfung, kein Playtest. Die echten
Trefferzahlen, TTK und das Gefühl im Kampf sind nicht gemessen. Der nächste
Schritt ist ein Lauf mit `Tools/playtest_waves.py` und eine menschliche Runde;
erst danach sind weitere Nerfs oder Buffs belegbar.
