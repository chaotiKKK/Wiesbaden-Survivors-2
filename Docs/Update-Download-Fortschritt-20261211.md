# Update-Download: Fortschrittsanzeige

Während ein Update heruntergeladen oder ein bereits vorhandenes Paket geprüft wird, zeigt das Update-Banner im Haupt- und Brandmauer-Menü einen Balken mit Status. Bei bekannter Paketgröße erscheinen Prozent und übertragene/Gesamt-MiB; der Balken bleibt bis zur erfolgreichen Prüfung bei höchstens 99 %. Während der Prüfung oder falls kein Gesamtwert bekannt ist, erscheint ein laufender Balken ohne erfundenen Prozentwert. Fehler und anschließende Installations-/Öffnen-Aktion bleiben wie zuvor sichtbar.

Der Updater akzeptiert weiterhin ausschließlich Pakete mit bekannter positiver Größe, festgelegter URL und SHA-256; die indeterminierte Darstellung hebt diese Prüfung nicht auf. HTTP-Callbacks werden auf den Game-Thread festgelegt. Die lokale SHA-Prüfung eines vorhandenen Pakets meldet weiterhin keinen feineren Fortschritt.

Automationstest `WS2.Update.DownloadProgress`: unbekannte Größe, Anfang, Hälfte, Begrenzung auf 99 % und große Werte. Noch offen: UE-Kompilierung, Automation ausführen und echter Download auf Windows/Android einschließlich fehlerhaftem Transfer, Wiederaufnahme über vorhandenes Paket, Mod-Menü und Touch-/Controllerdarstellung. Ein ausgeblendetes Updatebanner bleibt gemäß bisheriger Funktion ausgeblendet.
