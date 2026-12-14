# Waffenrichtung – offener Prüfstand

Dieser getrennte Arbeitsstand speichert die letzte tatsächliche Schussrichtung serverseitig je Waffenplatz und repliziert sie an Besitzer und Beobachter. Die Waffe kehrt nach dem Schuss nicht mehr auf die globale Bewegungs- bzw. Zielrichtung zurück. Ändert sich die belegte Waffen-ID, wird der zugehörige gespeicherte Wert gelöscht. Bei Reset und Wiederherstellung beginnt die Darstellung neu. Die Erfassung ist ausschließlich visuell; Zielwahl, Mündungspositionen und Schaden bleiben unberührt.

## Noch offene Richtungsänderung beim nächsten Schuss

Die Richtung eines neuen Schusses wird in `UWS2WeaponComponent::TickComponent` derzeit erst nach Ablauf der Abklingzeit ausgewählt, einschließlich Zielpriorität, Deckung und Vorhalten. `FireAt` nutzt sie sofort zur Ermittlung von Mündung, Effekten und gegebenenfalls Schaden. Wechseln zwei aufeinanderfolgende Ziele schlagartig um 180°, dreht sich die sichtbare Waffe im vorliegenden Stand beim nächsten Schuss weiterhin unmittelbar. Die Änderung verhindert das Zurückschnappen nach Schüssen, garantiert aber keine sanfte Drehung zwischen verschiedenen Zielen.

Eine nach dem Schuss begonnene Modellinterpolation würde während des Schusses nicht mehr zur simulierten Mündung und Schussbahn passen. Den Schuss aufzuschieben oder seine Richtung zu ändern würde die Kampfbalance verändern. Beides ist hier nicht eingebaut. Ein späterer Ansatz muss Zielwahl und Vorhalten vor Schussbereitschaft serverseitig vorausschauend verfolgen, bei Zielverlust die letzte Richtung halten und die Darstellung an Clients ausreichend früh synchronisieren. Bei einem sehr späten Zielwechsel ist ausdrücklich zu entscheiden, ob ein sichtbarer Rest-Sprung oder eine veränderte Feuerkadenz zulässig ist; ohne eine solche Entscheidung lassen sich beide Anforderungen nicht allgemein garantieren.

## Offene Prüfungen

- UE-5.9-Editor-Build und die ergänzten `WS2.Movement.BodyFacing`, `WS2.Combat.WeaponMotion.StarterSignatures` sowie `WS2.Combat.HeroAnimation.RunDuringAttack` im selben Worktree ausführen.
- Tatsächliche Shot-/VFX-Ausrichtung, Treffpunkt und Mündung vor/nach der Änderung für Wasserstrahl, Projektile und Strahlen visuell und anhand von Traces prüfen. Größen- und Abstandsänderung der Waffen ist in diesem Stand nicht enthalten, da der Ringtransform den Gameplay-Mündungsursprung ebenfalls beeinflusst.
- Host und Client, mehrere Schüsse zwischen Netzupdates, spätes Beitreten, gleiche Waffen-IDs in getrennten Slots und Ausrüstungswechsel auch bei getrennt eintreffender Replikation überprüfen. Die neuen Automationserwartungen belegen ohne ausgeführten Netztest keine vollständige Übertragung.
- Android-Lesbarkeit und Bandbreite der zusätzlichen Slot-Snapshots bei dichter Welle messen. Lokale statische Prüfung ist kein Framezeit- oder Gerätetest.
