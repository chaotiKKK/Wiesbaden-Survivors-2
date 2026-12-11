# Waffenfusion – getrennter Arbeitsstand

**Nicht freigegeben:** Dieser Stand wurde nicht mit Unreal gebaut, nicht in einem Paket oder auf Windows/Android und nicht im LAN getestet. Die nachfolgenden Aussagen beschreiben die beabsichtigte Implementierung, keine bestätigte Spielabnahme.

## Bedienung und Grenzen

Im Titelmenü lässt sich Waffenfusion für einen neuen Solo-, LAN-Host- oder Brandmauer-Lauf ein- und ausschalten; die Voreinstellung ist aus und wird lokal gespeichert. Beim LAN legt ausschließlich der Host den Spielmodus fest, die Wartelobby zeigt ihn an. Ein geladener Spielstand stellt seinen gespeicherten Modus wieder her.

Im Wellen-Shop unter „Waffenplätze“ wählt man zuerst die **Basis**, dann eine **Zutat** und bestätigt. Die Reihenfolge ist bewusst relevant: Die Basis behält ihren Angriffstyp, ihre Feuerrate, ihr Modell und ihre Munitionsregeln. Slot 1 als primäre Starterwaffe kann nur Basis sein. Bei Erfolg wird die Zutat verbraucht; ihre Identität und Stufe bleiben im Rezept gespeichert. Eine Fusion ist nicht zerlegbar oder verkäuflich. Jede Originalwaffe kann nur einmal im persönlichen Inventar vorkommen. Bis zu **vier Originalwaffen** passen in eine Fusion, auch durch Fusion zweier bereits fusionierter Waffen. Diese Grenze ist vorläufig; höhere Grenzen erfordern Messungen zu Speichergröße, Performance und Balance.

Die Basis erhält pro hinzugefügter Waffe 10 % Schaden, höchstens 30 %, sowie begrenzte verfügbare Status-/Elementwerte. Feuerrate und Projektilzahl werden nicht hochmultipliziert. Nicht aufgeführte Kombinationen heißen **Experiment** und verwenden eine begrenzte Mischung vorhandener Waffeneigenschaften, kein individuell gestaltetes Spezialmodell. Die erste passende Elementzutat bestimmt bei nicht-elementarer Basis das Element; normale Trefferlogik bestimmt, welche Statuswerte tatsächlich wirken.

## Datengetriebene Spezialrezepte

`Content/Data/fusion_recipes.json` wird aus den mit dem Spiel gelieferten Daten geladen. Es gelten jeweils Basis **plus** Zutat(en):

- Dart + Flammer: **Glutpfeile**, Feuer/Brennen und bestehender Ember-Stil.
- Dart + Frost: **Frostpfeile**, Eis/Verlangsamung und Frost-Stil.
- Dart + Flammer + Frost: **Thermoschock-Darts**, Brennen und Verlangsamung; das spezifischere Rezept gewinnt auch beim Zusammenführen bereits fusionierter Komponenten.
- Löschwasser + Tesla: **Gewitterstrahl**, Wasserstrahl mit kurzem elektrischen Trefferimpuls.
- Schrotflinte + Frost: **Eisschrot**, verlangsamender Frostschrot.

Umgekehrte Reihenfolgen sind Experimente mit dem anderen Grundangriff. Es gibt keine neuen Meshes oder maßgeschneiderten Animationen für die Fusionswaffen. Der Gewitterstrahl verwendet das vorhandene Wasserstrahl-System; seine Trefferwirkung nutzt den vorhandenen elektrischen Effektstil. Datendatei fehlt oder enthält kein gültiges Rezept: Experimente bleiben möglich, Spezialnamen/-effekte entfallen.

## Transaktion und Speicher

Der Shop-RPC verwendet nur den Pawn des aufrufenden Controllers. Der Server prüft aktiven Mutator, persönlichen Shop und dessen Revision, Teilnehmerstatus, Lebensstatus und unterschiedliche gültige Slots. Erst nach vollständiger Prüfung des Inventars, aller Datenbank-IDs, Stufen und Heldensperren sowie des Viererlimits werden Basisdaten geändert und die Zutat geleert. Veraltete oder wiederholte Requests scheitern, da die Shoprevision nach Erfolg erhöht wird. Fusionierte Zutaten werden für Kaufangebote als bereits vorhanden behandelt.

Neue Fusionsläufe schreiben Checkpoint-Version 2 mit begrenzter Zutatenliste; Mutator-aus-Läufe schreiben weiterhin Version 1. Diese Version kann auch von diesem Stand gelesen werden. Fusionen mit ausgeschaltetem Modus, doppelten Zutaten oder ungültigen IDs/Stufen werden bei der Prüfung abgelehnt. Die LAN-Fortsetzung verwendet dasselbe validierte Snapshot-Format mit vorhandener 8-KiB-Grenze. Alte Builds erkennen Version 2 nicht als gültigen Spielstand, statt sie absichtlich ohne Zutaten wiederherzustellen. Ein tatsächlicher Downgrade oder Netzwerktransfer ist nicht geprüft.

## Prüfstand

- `python -B -m unittest Tools.test_weapon_fusion_data -v`: zwei Datenvertragstests bestanden.
- Ein separat unter `D:/WS2-Fusion-Core-Test` erstellter Standalone-C++-Adapter kompilierte die tatsächlichen `ValidateInventory`-, `TryFuse`- und `BuildTier`-Funktionskörper mit `g++` und führte Fälle zu deaktiviertem Modus, Replay, Zweitfusion, Grenzwert, Duplikaten, ungültigen Zutaten und Effektkappen aus (`WS2_FUSION_STANDALONE_CORE_OK`). Das ersetzt weder Unreal-Typenprüfung noch die neuen UE-Tests.
- `python -B -m unittest Tools.test_lan_tools Tools.test_android_update_install`: 97 Werkzeugtests bestanden; sie prüfen weder die neue Fusion im Spiel noch ein echtes Netzwerkgerät.
- `python Tools/check_cpp_balance.py`, ergänzende lokale Klammerprüfung für geänderte Dateien und `git diff --check`: bestanden; kein Compilerbeweis.
- `python Tools/check_lobby_ui.py` meldet zwei fehlende ältere Lobby-Beschriftungen (`GASTGEBER · BEREIT`, `MITSPIELER · WARTET AUF START`); beide sind auch im Ausgangscommit `63adbfb` nicht vorhanden. Der Check ist somit nicht grün und kein Nachweis für das neue Shoplayout.
- Neue UE-Automation `WS2.Mutator.WeaponFusion.Contract`, `WS2.Mutator.WeaponFusion.ActualStatus` sowie erweiterte Checkpoint-/LAN-Tests wurden geschrieben, **nicht ausgeführt**. Der Treffertest prüft Thermoschock gegen normales Feuer am echten Schadenspfad.

Vor Integration und Veröffentlichung: UE-5.9-Editor und Shipping-Build, Automation-Tests einschließlich atomarer Server-/Revisionstests, Save-v1/v2 und Downgrade, tatsächliche LAN-Host-/Gast-/Reconnect- und Hostverlust-Szenarien, Touch-/Controller-/kleine-Display-Abnahme des nun scrollbaren Shops, Kampfbalance und Effektdichte, Paketpaar mit gleichem Inhalt sowie Android-Geräteprüfung. Kein Release oder Tag aus diesem Zweig.
