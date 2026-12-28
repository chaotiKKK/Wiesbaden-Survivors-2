#include "WS2WhatsNew.h"

#include "Misc/ConfigCacheIni.h"

namespace
{
	struct FVersionNotes
	{
		const TCHAR* Version;
		const TCHAR* Lines[4];
	};

	// Small table on purpose: a new release adds one entry and the title screen
	// shows it once on every installation until the player confirms it.
	constexpr FVersionNotes Notes[] = {
		{
			TEXT("1.1.75"),
			{
				TEXT("Wartungsupdate: Spiel, Balance und Darstellung wie 1.1.74. Die Shop-Schelle im LAN kommt jetzt zuverlässig an (Flash und Ton)."),
				TEXT("Release-Werkzeuge: Der Abschluss wartet nach der Veröffentlichung auf den Preflight-Job, wiederholt leere oder fehlerhafte Abfragen kurz und bricht bei dauerhaften HTTP-Fehlern sofort mit klarer Meldung ab."),
				TEXT("Ersatz-Runner und Prüfungen: Docs/Runner-Ersatz.md beschreibt Einrichtung, Labels und den lokalen Weg; neue Tests sichern Preflight-Wiederholung und Doku. Eine Offline-Vorprüfung misst Musik- und SFX-Pegel."),
				TEXT("Android: Versionscode 92; das Update von 1.1.74 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.74"),
			{
				TEXT("Wartungsupdate: Spiel, Balance, Bedienung und Darstellung bleiben wie in 1.1.73."),
				TEXT("Release-Werkzeuge: Ein Befehl schließt ein Release ab (Tag, Veröffentlichung, CI-Prüfung, Endkontrolle); Größen, Hashes und Prüfwerte kommen aus einem Manifest und werden in die Dokumente synchronisiert."),
				TEXT("Prüfungen: Design-Dokumente werden auf Farbaussagen und Zahlen geprüft; Telefon- und LAN-Testrunden haben ein eigenes Paket; die Android-Prüfsumme trennt Laufzeit und Werkzeuge."),
				TEXT("Android: Versionscode 91; das Update von 1.1.73 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.73"),
			{
				TEXT("Keine gelben oder amber-farbenen Boden- und Zielmarkierungen mehr: Stun-Ring, Bresche-Ring, Shooter-Marker und alle übrigen Marker nutzen die neue zentrale Palette WS2GroundMarkers."),
				TEXT("Klare Farben: Stun-Ring eis-cyan, Bresche-Füllung kühlweiß, Shooter-Marker himmelblau; Rollen-, Koop-, Upgrade-, Flow- und Boss-Akzente sind ohne Gelb, Gold oder Amber neu abgestimmt."),
				TEXT("Tests: WS2.Visual.GroundMarkers.NoYellowAmber und Tools/test_marker_palette prüfen die Palette und alle Marker-Quellen und schlagen bei Gelb oder Amber fehl. Spielwerte und Balance bleiben gleich."),
				TEXT("Android: Versionscode 90; das Update von 1.1.72 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.72"),
			{
				TEXT("Keine gelben Kreise mehr: Das perfekte Ausweichen zeigt keinen Goldring; Zeitlupe, Zugabe, Klang, Haptik und Banner bleiben."),
				TEXT("Held: Die goldenen Bodenkreise von Notfall-Geschütz, Powerchord, Power-Paket und Sprengsatz sind entfernt. Die Linie der Abschleppkralle ist jetzt blau, die Explosion des Sprengsatzes magenta."),
				TEXT("Werkzeuge: Die Tests für Runner-Ersatz, UX, Kamera-Beweis und den neuen Versionssprung `python Tools/bump_release.py --version X.Y.Z` laufen jetzt in den CI-Gates; die Vorprüfung prüft, dass beide Workflows dieselben Testmodule ausführen."),
				TEXT("Android: Versionscode 89; das Update von 1.1.71 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.71"),
			{
				TEXT("Wartungsupdate: Spiel, Balance und Bedienung bleiben wie in 1.1.70."),
				TEXT("Die Release-Werkzeuge sind verbessert: Der neue Schalter --draft-only prüft einen privaten Entwurf, ohne ihn zu veröffentlichen, und ein Ersatz-Runner kann über die Repository-Variable RELEASE_RUNNER_LABELS einspringen."),
				TEXT("Aus 1.1.70 enthalten: Ergebnisstatistik nach dem Lauf („SCHADEN JE QUELLE“) und die Option „Bildschirm-Erschütterung aus“."),
				TEXT("Android: Versionscode 88; das Update von 1.1.70 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.70"),
			{
				TEXT("Ergebnisstatistik: Nach Sieg und Niederlage zeigt der Ergebnis-Bildschirm „SCHADEN JE QUELLE“ – die stärksten Quellen (Waffen, Heldenfähigkeit, Ohne Zuordnung) sortiert nach Schaden, mit Zahl und Anteil in Prozent. Die Werte gelten pro Lauf und beginnen mit jedem neuen Lauf bei null."),
				TEXT("Neue Option „Bildschirm-Erschütterung aus“ (Standard: AUS – wie bisher) unter LESBARKEIT UND FARBEN: Eingeschaltet unterdrückt sie Kamera-Impulse (Wackeln und Schub) durch Waffen, Treffer, Explosionen und Boss-Aktionen vollständig, unabhängig von KAMERAEFFEKTE. Blitze, Klänge, Schaden und Warnungen bleiben unverändert."),
				TEXT("Die Ergebnisübersicht führt bis zu fünf Quellen einzeln auf; weitere Quellen erscheinen als eine Sammelzeile mit Anzahl, Schaden und Anteil."),
				TEXT("Android: Versionscode 87; das Update von 1.1.69 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.69"),
			{
				TEXT("Grafik-Politur: Die Filmkurve der Arena-Kamera ist leicht nachgeschärft, der Bloom erfasst jetzt nur helle Effekte statt aller Pixel, und eine dezente Höhennebel-Tönung im Farbton jeder Arena gibt der Szene mehr Tiefe."),
				TEXT("Boden: Prozedurales Rauschen bricht die große einfarbige Fläche sanft in weiche Flecken auf; der helle Mittelbereich bleibt für Figuren, Markierungen und Projektile frei."),
				TEXT("HUD, Text, Bedienung, Balance, Wellen und Gegner bleiben unverändert; die Option „Angriffswarnung für normale Gegner“ bleibt standardmäßig AUS."),
				TEXT("Android: Versionscode 86; das Update von 1.1.67 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.68"),
			{
				TEXT("Neue Option „Angriffswarnung für normale Gegner“ (standardmäßig AUS): Eingeschaltet zeigen Nichtboss-Angriffe wieder klare Bodenmarkierungen und ihre Warntöne spielen lauter; aus bleibt die aufgeräumte Ansicht unverändert."),
				TEXT("Gegner-Warntöne: Die sieben Angriffsgeräusche normaler Gegner sind jetzt klare, kräftigere Alarmtöne und heben sich deutlich von Waffen- und Trefferklängen ab."),
				TEXT("Shop: Angebote, die mit deiner gehaltenen Waffe fusionieren, tragen „FUSION MIT DEINER WAFFE“, zeigen die entstehende Fusion samt Gewinnen und nennen fehlende Zutaten."),
				TEXT("Android: Versionscode 85; das Update von 1.1.67 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.67"),
			{
				TEXT("Aufgeräumtes HUD: Kopfgeld und Elite-Badges entfallen, die Wellenzeit läuft doppelt so groß in Rot, und über dem Spieler sitzt eine WoW-artige Lebensleiste."),
				TEXT("Fusionen zeigen ihre Gewinne oben links bei der Waffe und im Fusionstext; die Kamera folgt fest im Brotato-Stil ohne Zoom, Schub oder Wackeln."),
				TEXT("Der gelbe Flowkreis und Bodenmarkierungen von Nichtbossen sind entfernt; Bosswarnungen bleiben. Statische Helden haben eine Laufanimation in Arena und Vorschau."),
				TEXT("Ö heißt jetzt Denise McKay, farbige Air-Force-Technikerin. Android: Versionscode 84; das Update von 1.1.66 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.66"),
			{
				TEXT("Leistung: Die vier Fluch-Symbole werden einmalig beim HUD-Aufbau geladen statt beim Zeichnen; Vibrationspulse bauen nur bei aktiver Diagnose Trace-Text."),
				TEXT("Android: Die Frame- und Haptik-Aufzeichnung für die Geräteabnahme ist standardmäßig aus; das Verhalten auf Windows bleibt unverändert."),
				TEXT("Android: Versionscode 83; das Update von 1.1.65 ist auf Windows als Delta verfügbar."),
				TEXT("Balance, Klänge, Fluchtexte und Spielinhalte bleiben gegenüber 1.1.65 unverändert."),
			}
		},
		{
			TEXT("1.1.65"),
			{
				TEXT("GROXS: Neues Meshy-Modell mit gelbem RAM-T-Shirt, Brille und PBR-Texturen; die vier russischen Flüche erscheinen als eigene Bildsymbole in einer gelb-schwarzen Sprechblase."),
				TEXT("Mobile-Leistung: Vibrationspulse laufen über einen eigenen Java-Arbeitsthread und werden gebündelt; auf Android entfällt der kurze Zeitstopp bei Treffern, Kamera-Kick und Klang bleiben."),
				TEXT("Android: Versionscode 82; das Update von 1.1.64 ist auf Windows als Delta verfügbar."),
				TEXT("Balance, Klänge und übrige Spielinhalte bleiben gegenüber 1.1.64 unverändert."),
			}
		},
		{
			TEXT("1.1.64"),
			{
				TEXT("GROXS: T.Boehmer heißt jetzt GROXS, trägt ein gelbes T-Shirt mit großem RAM-Aufdruck und eine schwarze Brille und flucht bei seiner Fähigkeit auf Russisch (Бляха-муха! und mehr)."),
				TEXT("Weihnachtstitel und 2,5D-Isometrie: feste Kamera in allen Modi, hohe Objekte sinken weich ab, wenn sie Held oder Gegner verdecken, und der Titel zeigt das Winterbild."),
				TEXT("Intelligente Wellen: Ab Welle 4 wechseln Schwarm-, Kessel- und Belagerungswellen mit Schwarmverhalten; Waffen- und Fusionseffekte sind klarer lesbar."),
				TEXT("Android: Versionscode 81; das Update von 1.1.63 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.63"),
			{
				TEXT("HUD: Neues HUD-Profil VOLL / KOMPAKT / MINIMAL in den Optionen; KOMPAKT blendet Tipps, FPS-Zeile und Wellenvorschau während der Welle aus, MINIMAL zusätzlich die Build-Leiste."),
				TEXT("Übersicht: Fernkampf- und Hilfsgegner tragen ein eigenes Bodensymbol (Schütze vier Striche, Spucker drei Balken, Mörser vier Ecken, Heiler vier Rauten, Beschwörer sechs Punkte); Fähigkeitseingaben kurz vor Ende der Abklingzeit gehen nicht verloren."),
				TEXT("Leistung und Größe: weniger Speicherarbeit pro Frame in HUD und Gegnerdarstellung, Proof-Code nur noch in Entwicklungs-Builds; die Android-APK sinkt durch die 1024er-Texturgrenze auf rund 229,6 MB (Boden am Telefon etwas weicher)."),
				TEXT("Android: Versionscode 80; das Update von 1.1.62 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.62"),
			{
				TEXT("Übersicht: Kontakt-Schatten unter regulären Gegnern sind jetzt standardmäßig an und machen Figuren in dichten Wellen besser unterscheidbar (-ws2enemyshadow=0 schaltet sie ab, 2 macht sie breiter)."),
				TEXT("HUD: Die Zeilen für Waffe und Synergiehinweis kopieren ihren Text nicht mehr in jedem Frame; die Anzeige bleibt gleich."),
				TEXT("Balance, Klang und Spielinhalte bleiben gegenüber 1.1.61 unverändert."),
				TEXT("Android: Versionscode 79; das Update von 1.1.61 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.61"),
			{
				TEXT("Fusion: Eine Basis, deren Waffe bereits in eine Fusion aufgenommen wurde, kann nicht mehr gekauft oder aufgewertet werden."),
				TEXT("Die Fusion und Waffelleveln bleiben sonst unverändert; bestehende Tests und Guards bleiben gruen."),
				TEXT("Android: Versionscode 78; das Update von 1.1.60 ist auf Windows als Delta verfuegbar."),
			}
		},
		{
			TEXT("1.1.60"),
			{
				TEXT("Performance: Fruehe Wellen spawnen weniger Gegner gleichzeitig (Alive-Cap 320 -> 224), damit die Uebersicht und die Bildrate bei dichten Wellen besser bleiben."),
				TEXT("Balance: Waffenschaden um rund 30 Prozent erhoeht, damit weniger Gegner bei gleicher Kampfdauer besiegt werden."),
				TEXT("Android: Versionscode 77; das Update von 1.1.59 ist auf Windows als Delta verfuegbar."),
			}
		},
		{
			TEXT("1.1.59"),
			{
				TEXT("Arenen: Bewegliche Wände und bewegliche Pflanztröge sind entfernt; Bonuszonen auf dem Boden sind logisch an den Rand platziert, damit die Übersicht klar bleibt und man sich auf die Gegner konzentrieren kann."),
				TEXT("Gegner: Optionaler Kontakt-Schatten unter regulären Gegnern (ws2enemyshadow=) verbessert die Lesbarkeit bei dichten Wellen; standardmäßig aus, keine Änderung des Standardlooks."),
				TEXT("Balance und Spielinhalte bleiben gegenüber 1.1.58 unverändert."),
				TEXT("Android: Versionscode 76; das Update von 1.1.58 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.58"),
			{
				TEXT("Mobiles HUD: Die Gegner-/Statistik-Karte rechts oben bleibt nach dem Schließen des Shops sichtbar; vorher blieb ihr Platz nach dem ersten Shop leer."),
				TEXT("Stabilität: Längerer Gerätetest auf dem Poco F7 Pro über drei Runden mit Boss-Wellen ohne Absturz und ohne FATAL im Logcat; durchgehend rund 60 fps und keine thermische Drosselung."),
				TEXT("Balance und Spielinhalte bleiben gegenüber 1.1.57 unverändert."),
				TEXT("Android: Versionscode 75; das Update von 1.1.57 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.57"),
			{
				TEXT("Mobiles HUD: Wellen-, Kopfgeld-, Elite- und Boss-Anzeigen stehen jetzt rechtsbündig direkt unter der Gegneranzeige; die Touch-Buttons A/B/L/R/X/Y und der Menü-Knopf sitzen weiter unten."),
				TEXT("Leistung: Die automatische Qualität senkt auf Android bei Bedarf die 3D-Auflösung (55/70/85/100 %), reagiert auch auf einzelne Ruckler, FXAA ersetzt TAA, und HUD sowie Gegnerstatus erzeugen weniger Speicherarbeit pro Frame."),
				TEXT("Stabilität: Der Absturz in der dritten Runde beim Boss-Pfeil ist behoben; die Silhouette nutzt jetzt die Bounding-Box statt des Vertex-Puffers. Balance und Spielinhalte bleiben gegenüber 1.1.56 unverändert."),
				TEXT("Android: Versionscode 74; das Update von 1.1.56 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.56"),
			{
				TEXT("Mobiles HUD: Wellenkarte, Vorschau, Kopfgeld, Elite-/Boss-Leiste, Warnungen und Callouts stehen jetzt rechtsbündig oben rechts direkt links neben der Gegneranzeige. Der Mittelbereich bleibt frei; Desktop bleibt unverändert."),
				TEXT("Touch-Steuerung: Die Aktionsbuttons (Y/L/X/B/R/A) und der Menü-Knopf sitzen unten rechts, mit Platz für die Beschriftungen. Das Steuerkreuz bleibt links über dem virtuellen Stick; Linkshänder-Layouts bleiben oben."),
				TEXT("Die Balance und alle Spielinhalte bleiben gegenüber 1.1.55 unverändert. Geprüft mit Editor-Build, Layout-/Touch-Automationstests und Sichtbelegen bei 100 % sowie 135 % Schrift und HUD 80 %."),
				TEXT("Android: Versionscode 73; das Update von 1.1.55 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.55"),
			{
				TEXT("Sechs Ausbaupunkte: Gefahrensprache (jede Angriffsart kündigt sich mit eigener Form, Klang und Randpfeil an), Boss-Signaturen für alle acht Bosse, fühlbare Fusionen und Waffenstufen, Koop-Signale, Arena-Atmosphäre, Rundenfortschritt und Flow-Spielgefühl."),
				TEXT("Mobil-Feinschliff: Die Rezeptzeile passt bei 135 % Schrift, Fertig liegt im Koop-Shop frei neben dem Chat, Kopfgeld, Elite-Leiste und Schadenszahlen überlagern sich nicht mehr und die Lobby zeigt Wörter statt Ersatzglyphen."),
				TEXT("Kleinere Android-APK: 31 Texturen auf 1024 Pixel und Musik in BINKA 40 senken den Download um rund 61 MB. Die Balance bleibt gegenüber 1.1.54 unverändert; die Kampagnen- und Boss-Nachweise decken alle 20 Wellen ab."),
				TEXT("Android: Versionscode 72; das Update von 1.1.54 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.54"),
			{
				TEXT("Update-Speicher: Vor dem Herunterladen prüft das Spiel den freien Speicherplatz und nennt bei zu wenig Platz die benötigte und die verfügbare Größe. Alte Teil-Dateien anderer Pakete werden vorher entfernt; ein eigenes unterbrochenes Paket bleibt für die Fortsetzung erhalten."),
				TEXT("Wellen-Vorschau auf Touch: Die Vorschaukarte ist 540 statt 520 Design-Pixel breit. Lange Überschriften, Ereignistexte und beide Auftrags-Knöpfe bleiben vollständig in der Karte sichtbar."),
				TEXT("Nachweise: Der Boss-Balance-Nachweis läuft reproduzierbar mit dem Runner und loggt die Blink-Landungsdistanz; Vorschaukarten-, Text- und Datenprüfungen sind erweitert. Die Balance bleibt gegenüber 1.1.53 unverändert."),
				TEXT("Android: Versionscode 71; das Update von 1.1.53 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.53"),
			{
				TEXT("Boss-Salven in Koop: Ein geschützter Spieler verbraucht den Salvenschuss nicht mehr, bevor ein ungeschützter Partner geprüft wurde; ohne weiteren Treffer wird der Schuss wie bisher verbraucht."),
				TEXT("0,22-s-Trefferfenster: Der Salven-Schutz läuft jetzt auf der Projektuhr, die nur mit den gegnerischen Projektilen voranschreitet und mit dem Spiel pausiert."),
				TEXT("Mehr Tests: Blink ohne sicheren Landepunkt (Position, 1,5 s Retry, Trace-Marker), echtes Ablaufen des Trefferfensters, gewöhnliche Schüsse im selben Frame und die Koop-Reihenfolge sind automatisiert abgesichert."),
				TEXT("Android: Versionscode 70; das Update von 1.1.52 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.52"),
			{
				TEXT("Boss-Balance Welle 5: Der Bergbahn-Koloss startet Phase 1 mit Rally statt Bulwark; damit sind die 20-Wellen-Kampagnen mit Bollwerk und Petra wieder gewinnbar."),
				TEXT("Faire Phasensprünge: Blink prüft bis zu zwölf Landepunkte, verlangt mindestens 75 % der Sprungweite (mindestens 120 Einheiten) Abstand zum Spieler und wartet 1,5 s, wenn kein sicherer Punkt frei ist."),
				TEXT("Faire Boss-Salven: Jeder Boss-Volley trifft denselben Spieler nur einmal pro 0,22 s; ein Ring aus vielen Strahlen addiert sich nicht mehr im selben Frame."),
				TEXT("Android: Versionscode 69; das Update von 1.1.51 ist auf Windows als Delta verfügbar."),
			}
		},
		{
			TEXT("1.1.51"),
			{
				TEXT("Update-Helfer: Das Delta-Update entpackt sein ZIP jetzt ohne Expand-Archive und läuft dadurch auch unter Windows PowerShell 5.1 mit .NET Framework 4.8 zuverlässig."),
				TEXT("Release-Technik: Der Upload wiederholt Zeitüberschreitungen sauber und liest für die Fehlerprüfung nur die Ausgabe des aktuellen Uploads."),
				TEXT("Keine Spieländerungen: Gameplay, Balance, HUD, Klang und Android-Update aus 1.1.50 bleiben unverändert."),
				TEXT("Android: Versionscode 68; das Update von 1.1.50 bleibt als Delta auf Windows verfügbar."),
			}
		},
		{
			TEXT("1.1.50"),
			{
				TEXT("Bresche und Splitter: Schaden bröckelt Gegner; brüchige Gegner nehmen 30 % mehr Schaden und werden kurz betäubt. Ein Ring am Gegner zeigt den Bresche-Druck, Ketten-Splitter treffen Nachbarn, neue Klänge und Haptik begleiten den Bruch."),
				TEXT("Build-Leiste lesbar: Synergie, Zustand, „Nächste Stufe“ und Bonus-Hinweise stehen in eigenen Zeilen; lange Hinweise und Waffenlisten wachsen mit und bleiben bei großer Schrift, LowVision und Touch vollständig sichtbar."),
				TEXT("Update auf Android: Neue Versionen werden erst nach Tipp auf „Herunterladen“ geladen; der Banner nennt Größe und WLAN-Empfehlung. Windows lädt weiter automatisch, und der Knopf im Brandmauer-Banner zeigt den passenden Zustand."),
				TEXT("Zielen und Bewegung: Auch im Stand dreht sich die Spielfigur zum Ziel, aktive und getragene Waffen folgen dem aktuellen Ziel statt dem letzten Schuss; Charakter- und Waffenbewegung wirken flüssiger."),
			}
		},
		{
			TEXT("1.1.49"),
			{
				TEXT("Flow und Zugabe: Schnelle Kills füllen drei Flow-Stufen; auf Stufe 3 kostet die nächste Heldenfähigkeit keine Abklingzeit. HUD-Leiste und Licht am Spieler zeigen den Stand."),
				TEXT("Perfektes Ausweichen: Ein perfekter Dodge gibt 20 % Abklingzeit zurück, zeigt einen Goldring und verlangsamt das Spiel kurz."),
				TEXT("Wellen-Vorschau und Aufträge: Vor jeder Welle zeigt das HUD Muster, Ereignis oder Boss; wählt „Ohne Treffer“ (+20 Material) oder „Kopfgeldjagd“ (+1 Gratis-Reroll)."),
				TEXT("Mehr Feedback: Markierte Kopfgeld-Elite mit Belohnung, Arena-Kills durch Gift und bewegte Wände, Synergie- und Buff-Leiste sowie ein Todes-Coach mit Ursache und Tipp."),
			}
		},
		{
			TEXT("1.1.48"),
			{
				TEXT("Release-Technik: Der Tag-Workflow baut und veröffentlicht mit Unreal Engine 5.9; alle Pakete landen zuerst als Draft und werden vor der Freigabe vollständig geprüft."),
				TEXT("Draft-Schutz: Fehlende Assets, falsche Größen oder Prüfsummen, beschädigte Sidecars oder eine ungültige APK-v2-Signatur verhindern die Veröffentlichung; das Release bleibt dann Draft."),
				TEXT("QR-Download: Der Android-QR-Code zeigt auf den stabilen APK-Alias; ein Test dekodiert die QR-Matrix aus dem Quellstand und prüft die Veröffentlichung."),
				TEXT("Unverändertes Spiel: Waffen, Figuren, Gegner, Arenen und Audio bleiben gegenüber 1.1.47 unverändert; alle Änderungen aus 1.1.47 bleiben enthalten."),
			}
		},
		{
			TEXT("1.1.47"),
			{
				TEXT("Audio komplett: Perfect-Evade hat jetzt einen hörbaren Sound, und nach Sieg oder Niederlage läuft im Ergebnisbildschirm eigene Musik statt Stille."),
				TEXT("Lautstärke: Die drei Regler speichern sofort und zeigen ihren Prozentwert auch als Beschriftung; der Musik-Regler spielt eine Vorschau mit Musiklautstärke, MUSIK AN/AUS bleibt getrennt."),
				TEXT("Barrierefreiheit: Eigener Hochkontrast-Schalter für Schaltflächen, Karten, Rahmen und Textkonturen; Schriftgröße, HUD-Größe und alle Lesbarkeitsoptionen werden beim Zurücksetzen vollständig erneuert."),
				TEXT("LAN-Beitritt: Gefundene Runden zeigen Arena-Namen, Host-Zähler und Suchstatus; leere Eingaben werden abgefangen, und Code sowie Adresse des eigenen LAN-Zugangs stehen direkt am Beitritt."),
			}
		},
		{
			TEXT("1.1.46"),
			{
				TEXT("Solo-Einstieg aufgeräumt: Der Einzelspieler-Bildschirm zeigt keine Koop- oder Netzwerktexte und keine Team-Boni mehr; Figur, Arena und Start sind schneller erreichbar."),
				TEXT("Arena-Auswahl: Alle per Profil-Level freigeschalteten Arenen lassen sich im Einstieg antippen und durchwechseln; die nächste Arena bleibt als Ziel sichtbar."),
				TEXT("Android-Hinweis: Die Erste-Schritte-Karte nennt auf Touch-Geräten Stick bzw. Steuerkreuz statt WASD."),
				TEXT("Erhalten aus 1.1.45: synchrone Spawn-Vorankündigungen, lesbarer Android-Shop, HUD-Größe, Einsteiger-Tipps und leichtere erste Wellen."),
			}
		},
		{
			TEXT("1.1.45"),
			{
				TEXT("Spawn-Vorankündigungen: Gegner erscheinen erst nach gut einer Sekunde sichtbarer Warnfläche auf dem Boden – synchron zu HUD und Ankunft."),
				TEXT("Shop auf Android: Die Händlerkarte nutzt jetzt den ganzen Bildschirm und bleibt mit kompakten Abständen lesbar."),
				TEXT("HUD-Größe (80–140 %) und Einsteiger-Tipps lassen sich in den Einstellungen anpassen; der Tipp-Kasten hat einen Knopf „Tipp ausblenden“."),
				TEXT("Leichtere erste Läufe: In den Wellen 1–4 kommen deutlich weniger Gegner; Waffenwerte bleiben unverändert."),
			}
		},
		{
			TEXT("1.1.44"),
			{
				TEXT("Neue Spielmodi: Endlosmodus und tägliche Herausforderung mit eigenem Bestwert; Boss-Telegramme kündigen Spezialangriffe an."),
				TEXT("Bossphasen nutzen datengetriebene Fähigkeiten wie Schildwall; Bosskarte und Schildring zeigen Fähigkeit, Schild-Prozent und Bruch."),
				TEXT("Internet-Koop per Einladungslink oder Code über Relay-Server, dazu ein Windows-Relay-Server mit Auto-Konfiguration und Status."),
				TEXT("Mehr Komfort: Meisterschaftsziele, Bedrohungsstufen, Spielstand-Backup und Gerätewechsel, Lobby-Kick, Shop-Hilfe und Touch-Optionen."),
			}
		},
		{
			TEXT("1.1.43"),
			{
				TEXT("Giftblick feuert einen kräftigen, länger sichtbaren Doppelstrahl aus beiden Augen."),
				TEXT("Statusanzeigen zeigen Gift, Brand, Langsam, Markierung und Betäubung direkt am Gegner."),
				TEXT("Untergründe sind dunkler, die Kamera ist 10 % näher an der Arena."),
				TEXT("Alle Punkte aus 1.1.42 bleiben enthalten, darunter David als neuer Charakter."),
			}
		},
		{
			TEXT("1.1.42"),
			{
				TEXT("Neuer Charakter David ersetzt Kiosk-Manni: Der Kumpel in der grauen College-Jacke kämpft mit denselben Werten und der Fähigkeit „Power-Paket“."),
				TEXT("David steht als 3D-Figur in der Arena und in der Heldendarstellung; seine Startwaffe bleibt die Dienstpistole."),
				TEXT("Die Fähigkeit wirkt weiter wie bisher: Material, Heilung und Angriffstempo für nahe Teammitglieder."),
				TEXT("Alle Punkte aus 1.1.41 bleiben enthalten, darunter der neue Titelbildschirm mit Gruppenbild."),
			}
		},
		{
			TEXT("1.1.41"),
			{
				TEXT("Neuer Titelbildschirm: Das Gruppenbild mit dem Wiesbadener Team steht im Mittelpunkt."),
				TEXT("Das Menü liegt jetzt kompakt am unteren Rand; Logo und Studio stehen oben links, die Figuren bleiben sichtbar."),
				TEXT("Der Android-Download-QR-Hinweis sitzt oben rechts in der Ecke und überdeckt keine Gesichter."),
				TEXT("Alle Punkte aus 1.1.40 bleiben enthalten, darunter das Durchlaufen durch Gegner."),
			}
		},
		{
			TEXT("1.1.40"),
			{
				TEXT("Gegner blockieren die Spielfigur nicht mehr: Du läufst wieder durch Gegner hindurch und bleibst nicht an ihnen hängen."),
				TEXT("Gegner werden dabei nicht verschoben; Arena-Wände, Gegner-Trennung und Kontaktschaden bleiben erhalten."),
				TEXT("Alle Punkte aus 1.1.39 bleiben enthalten, darunter der schließbare „Was ist neu“-Dialog."),
				TEXT("Fliegende Gegner und Bosse blockieren dich weiterhin nicht."),
			}
		},
		{
			TEXT("1.1.39"),
			{
				TEXT("Willkommensfenster „Was ist neu“: Der Schließen-Knopf bleibt auch auf kleinen Android-Bildschirmen sichtbar, die Hinweisliste scrollt."),
				TEXT("Das Fenster schließt sich beim Start nach 20 Sekunden von selbst, per Zurück-Taste oder durch Tippen außerhalb."),
				TEXT("Ein erneut über „Was ist neu“ geöffnetes Fenster bleibt offen, bis du es schließt."),
				TEXT("Alle Punkte aus 1.1.38 bleiben erhalten."),
			}
		},
		{
			TEXT("1.1.38"),
			{
				TEXT("Spawn-Vorwarnung: normale Wellen zeigen ihre Warnfläche als Wellen-Spawn, der Schlussblock bleibt dem Roster-Rest."),
				TEXT("HUD: Vorwarnung, Schlussblock und Boss-Leiste überlagern sich nicht mehr; lange Zahlen passen in den Rahmen."),
				TEXT("3rd-Person-Kamera weicht Wänden, Häusern und dem Arena-Rand aus und folgt dem Spieler ohne Clipping."),
				TEXT("Bosse: alle acht Bosse mit Textur und Animation, Glut- bzw. Ladephase sichtbar."),
			}
		},
		{
			TEXT("1.1.37"),
			{
				TEXT("Vorab-Spawnhinweise: Gegner kündigen sich auf dem Boden an, die Warnfläche füllt sich bis zum Spawn."),
				TEXT("HUD zeigt Gegnerzahl und Restzeit: „VORWARNUNG · 3 GEGNER · 0.4 s“."),
				TEXT("Bosse mit Texturen und Animationen: Atembewegung, Aufladen bei Angriffen und pulsierende Glut."),
				TEXT("3rd-Person-Kamera in den Optionen und „Nach Update suchen“ im Titelmenü."),
			}
		},
		{
			TEXT("1.1.27"),
			{
				TEXT("FPS-Anzeige mit Mittel über 2 Sekunden."),
				TEXT("Effektdichte: VOLL, REDUZIERT oder MINIMAL."),
				TEXT("Haptik auf Android: Schaden, Ausweichen, Fähigkeit, Stufenaufstieg."),
				TEXT("Automatische Prüfung für Mündung und Löschwasser."),
			}
		},
	};

	const WS2WhatsNew::FReleaseInfo ReleaseInfo1134 = {
		TEXT("1.1.34"),
		TEXT("17. Dezember 2026"),
		TEXT("Jasmin und Henry stehen im Mittelpunkt. Dazu kommt ein einheitliches, ruhiges UI-Design von der Titelseite bis zu den Mitwirkenden."),
		TEXT("Jasmin & Henry"),
		TEXT("Comic-Heldin · Argumente · Klasse Unterstützung · Stufe 4 (Anspruchsvoll)"),
		{
			TEXT("Jasmin löst Probleme mit Worten. Sie kämpft auf Distanz mit Guten Ratschlägen und wird von ihrem Hund Henry begleitet."),
			TEXT("Gute Ratschläge (Startwaffe): Sprechblasen durchschlagen mehrere Gegner und verlangsamen sie. Mit jeder Stufe steigen Schaden, Durchschlag und Flugtempo."),
			TEXT("Henry folgt Jasmin, sucht selbstständig Gegner in der Nähe und beißt alle 1,5 Sekunden zu: 6 Schaden, 25 % Verlangsamung und 0,12 s Betäubung. Henry kann nicht getroffen werden und wird nicht gesteuert."),
			TEXT("Werte: Schaden +8, Angriffstempo +6, Glück +4, maximale Lebenspunkte -5. Team-Bonus bei 2× Unterstützung: +8 % Angriffstempo und +6 % Schaden."),
		},
		{
			TEXT("Schimpftirade (Fähigkeit, 12 s Abklingzeit): Eine Standpauke trifft alle Gegner im Umkreis (Radius 330), verursacht Schaden, verlangsamt sie 2,6 s, betäubt sie 0,65 s und stößt sie weg. Nahe Teammitglieder erhalten 3 s lang +12 % Angriffstempo. Eine Comic-Sprechblase zeigt Sprüche wie „Nervt!“ oder „Halt die Klappe!“."),
			TEXT("Gute Ratschläge (Startwaffe): Die Sprechblasen schweben leicht, durchschlagen bis zu fünf Gegner und lassen sie 1,6 bis 2,2 s langsamer werden."),
			TEXT("Henry: Der Biss trifft alle Gegner im kleinen Umkreis um sein Ziel und bremst sie. Henry bleibt unverwundbar und kämpft selbstständig, während du dich auf Jasmin konzentrierst."),
		},
		{
			TEXT("Einheitliches UI-Design: neue, ruhige Texturen für Paneele, Karten und Schaltflächen – vom Titelbildschirm über Optionen, Lobby, Shop und Ergebnisanzeige bis zu den Mitwirkenden."),
			TEXT("Alles mittig: Menüs und Schaltflächen sind zentriert, Beschriftungen passen in ihre Rahmen. Buttonmapping, Gamepad-Layout und Karten überlaufen nicht mehr."),
			TEXT("Titelbildschirm neu: unten die Wiesbadener Skyline mit Marktkirche, Kurhaus und Neroberg, darüber ein weiter Himmel mit Wolken. „199X · Geburtstagsedition“ und „PRESS START“ sind entfernt; die untere Leiste zeigt nur die Versionsinfo."),
			TEXT("Gegner schieben: Spielerfiguren laufen nicht mehr durch Gegner. Sie werden an ihnen gebremst und gleiten an ihnen entlang; Gegner werden dabei nicht mehr verschoben oder durch die Arena gedreht."),
			TEXT("Buttonmapping mit Geräte-Auswahl für Tastatur, Gamepad und Touch, Gamepad-Layout und Touch-Vorschau; die Auswahl schließt mit Android-Zurück oder ESC."),
			TEXT("Außerdem aus 1.1.33 enthalten: dunkle Projektil-Konturen, größere Touch- und Shop-Bedienung, Heldenvorschau mit Henry und späterer Horden-Schub ab Welle 16."),
		},
	};

	constexpr TCHAR UpdateSection[] = TEXT("WS2.Update");
	constexpr TCHAR SeenVersionKey[] = TEXT("SeenVersion");
}

TArray<FString> WS2WhatsNew::LinesFor(const FString& Version)
{
	TArray<FString> Result;
	for (const FVersionNotes& Entry : Notes)
	{
		if (Version.Equals(Entry.Version, ESearchCase::IgnoreCase))
		{
			for (const TCHAR* Line : Entry.Lines)
			{
				Result.Add(Line);
			}
			break;
		}
	}
	return Result;
}

bool WS2WhatsNew::HasNotes(const FString& Version)
{
	return !LinesFor(Version).IsEmpty();
}

const WS2WhatsNew::FReleaseInfo* WS2WhatsNew::FindReleaseInfo(const FString& Version)
{
	if (Version.Equals(ReleaseInfo1134.Version, ESearchCase::IgnoreCase))
	{
		return &ReleaseInfo1134;
	}
	return nullptr;
}

FText WS2WhatsNew::Heading(const FString& Version)
{
	return FText::FromString(FString::Printf(TEXT("Was ist neu in %s"), *Version));
}

bool WS2WhatsNew::TitleButtonOpensDialog(const FString& Version)
{
	return HasNotes(Version);
}

bool WS2WhatsNew::ShouldShow(const FString& RunningVersion, const FString& SeenVersion)
{
	return !RunningVersion.IsEmpty() && HasNotes(RunningVersion)
		&& !SeenVersion.Equals(RunningVersion, ESearchCase::IgnoreCase);
}

FString WS2WhatsNew::SeenVersion()
{
	FString Value;
	if (GConfig)
	{
		GConfig->GetString(UpdateSection, SeenVersionKey, Value, GGameUserSettingsIni);
	}
	return Value;
}

void WS2WhatsNew::MarkSeen(const FString& Version)
{
	if (GConfig)
	{
		GConfig->SetString(UpdateSection, SeenVersionKey, *Version, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

bool WS2WhatsNew::ShouldAutoClose(bool bStartupDialog, double ElapsedSeconds)
{
	return bStartupDialog && ElapsedSeconds >= WelcomeAutoCloseSeconds;
}
