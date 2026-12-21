# Android-Update: geprüfte APK im Paketinstaller öffnen

Stand: 10. Dezember 2026, Worktree `ws2/android-installer-20261209` aus Tag `v1.1.12`.
Der Quellstand trägt jetzt `1.1.13` und Android `StoreVersion=30`.

## Verhalten

Nach einem vollständigen Download prüft das Spiel die SHA-256 des Pakets wie
bisher in `UWS2UpdateService::FinishDownload`. Erst danach bietet der Banner
`UPDATE INSTALLIEREN` an. Ein Tipp öffnet die APK direkt im
Android-Paketinstaller. Die Systembestätigung „Installieren / Abbrechen“ bleibt
beim Nutzer; das Spiel startet keine Installation im Hintergrund.

Der alte Rückweg „Dokument erstellen“ bleibt als Ausnahme: Er greift nur, wenn
kein Paketinstaller vorhanden ist oder die Einstellung „Unbekannte Apps“ nicht
erreichbar ist.

## Sicherheitskette

1. **SHA-256 und Größe**: `FWS2UpdateArchive::Commit` schreibt die Datei erst
   nach Digest-Vergleich nach `Updates/<Paketname>`; ein vorhandenes Paket wird
   vor der Wiederverwendung erneut geprüft.
2. **App-Identität**: `PackageManager.getPackageArchiveInfo` muss dieselbe
   `applicationId` (`de.wiesbadensurvivors.ws2`) liefern.
3. **Versionsfolge**: Der `versionCode` der APK muss größer sein als der
   installierte Code. Android lehnt gleiche oder niedrigere Codes selbst ab;
   das Spiel meldet es vorher verständlich.
4. **Signatur**: Der vollständige Signatursatz der APK muss mit dem der
   installierten App übereinstimmen. Der Vergleich nutzt alle Zertifikate, nicht
   nur das erste. Damit werden fremde APKs mit gleicher Paket-ID abgewiesen.
5. **Pfadzwang**: Die Datei muss kanonisch unter `getExternalFilesDir(null)/Updates`
   oder `getFilesDir()/Updates` liegen. Andere Pfade und Symlink-Ausbrüche werden
   abgelehnt; der Export-Dialog akzeptiert ebenfalls nur diesen Ordner.
6. **Content-URI**: `androidx.core.content.FileProvider` liefert eine
   `content://`-URI. Der Provider ist `exported="false"`, erlaubt nur
   `grantUriPermissions` und gibt ausschließlich `Updates/` frei.
7. **Temporäre Leserechte**: Der Installer-Intent trägt
   `FLAG_GRANT_READ_URI_PERMISSION`; zusätzlich wird die URI als `ClipData`
   gesetzt, damit der Grant auch bei Installern mit ClipData-Auswertung gilt.
   Es gibt keinen `file://`-Pfad und keine Speicherberechtigung.

Manifest-Ergänzungen kommen aus
`Source/WS2Gameplay/Android/WS2StudioSplash_UPL.xml`:

- `android.permission.REQUEST_INSTALL_PACKAGES`
- Provider `androidx.core.content.FileProvider` mit Authority
  `${applicationId}.ws2update`
- `res/xml/ws2_update_paths.xml` mit `external-files-path` und `files-path`
  jeweils für `Updates/`

## Berechtigung für unbekannte Apps

Auf Android 8+ gilt zusätzlich die Freigabe pro App. Fehlt sie, zeigt das Spiel
einen Hinweis und öffnet
`Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES` für die eigene Paket-ID. Nach der
Rückkehr prüft es `canRequestPackageInstalls()` erneut, prüft Paket-ID,
`versionCode` und Signatursatz der Datei nochmals und öffnet den Installer
automatisch, wenn die Freigabe erteilt wurde. Bleibt sie gesperrt, nennt der
Toast den nächsten Schritt; der Bannerknopf startet denselben Weg erneut.

## Fehler, Abbruch und Wiederaufnahme

- **Datei fehlt**: Java meldet Code 3 an C++; der Dienst verwirft den Pfad und
  lädt erneut.
- **Ungültige APK / falsche App / alter Code / falsche Signatur**: Der Installer
  wird nicht geöffnet. Ein Toast nennt den Grund; der Zustand wird verworfen.
- **Kein Installer**: Rückfall auf den Speichern-Dialog.
- **Abbruch im Installer**: Die geprüfte Datei bleibt liegen; ein erneuter Tipp
  öffnet den Installer wieder. Vor jedem Öffnen prüft Java Paket-ID,
  `versionCode` und Signatursatz erneut; die SHA-256-Prüfung bleibt beim
  Download.
- **Einstellungen / Activity-Neustart**: Der ausstehende Pfad und die
  Einstellungsmarke liegen in `SharedPreferences`; `onSaveInstanceState`
  sichert sie zusätzlich. `onResume` setzt den In-Flight-Schutz zurück und
  versucht die Wiederaufnahme, wenn die Freigabe inzwischen erteilt wurde.

## Windows

Der Windows-Zweig ist im Ablauf unverändert: `FPlatformProcess::ExploreFolder`
öffnet den Downloadordner, Windows lädt weiter automatisch. Sobald das Paket
bereitliegt, heißt der Knopf `UPDATE ÖFFNEN` und der Text „Downloadordner
öffnen“; während des automatischen Downloads zeigt der Knopf `WIRD GELADEN …`,
bei Fehlern `ERNEUT VERSUCHEN`. Die Knopfaufschrift folgt auch im
Brandmauer-Banner dem Zustand aus `GetActionLabel()`, vor dem ersten Tipp auf
Android heißt sie `HERUNTERLADEN`.

## Release-Anforderungen

- `PackageName=de.wiesbadensurvivors.ws2` in
  `Config/Android/AndroidEngine.ini` bleibt unverändert.
- Derselbe Signaturschlüssel wie bei 1.1.12. Ein neuer Schlüssel würde jedes
  Update zu einer Neuinstallation machen.
- Der Quellstand steht auf `StoreVersion=30` (1.1.12 = 29) und
  `VersionDisplayName`/`ProjectVersion=1.1.13`; `Tools/package_android.py`
  prüft die Übereinstimmung.
- Die Veröffentlichung muss das Asset
  `WiesbadenSurvivors2-<Version>-Android-arm64.apk` mit
  `sha256:<Digest>` im GitHub-Release führen; der Feed-Parser akzeptiert nur
  diesen Namen und diese Download-Wurzel.

## Signaturzertifikat in den Release-Schranken gepinnt (19. Dezember 2026)

Alle veröffentlichten APKs seit 1.1.12 tragen dasselbe Zertifikat
`CN=Android Debug` mit SHA-256
`34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9`.
Android installiert ein Update nur über eine App mit demselben
Signaturschlüssel. Ein anderer Schlüssel würde die v2-Prüfung bestehen, aber
jedes In-App-Update und `adb install -r` brechen.

- `Tools/package_android.py` hält den erwarteten Digest in
  `RELEASE_SIGNER_SHA256` fest. `verify_apk` ruft
  `apksigner verify --verbose --print-certs` auf und verlangt genau ein
  Signaturzertifikat mit diesem Digest. Fehlt das Zertifikat, gibt es mehrere
  oder weicht der Digest ab, bricht die Prüfung ab. Der Digest steht als
  `signer_sha256` im `android-package.json`.
- Die Schranke gilt beim Paketbau (`package_android.py`), in
  `Tools/check_android_release.py`, in `Tools/package_lan_pair.py` und im
  Veröffentlichungspfad (`Tools/release_all.py` für Draft-Prüfung und
  `--verify-only`).
- Der Schlüssel liegt außerhalb des Repos in
  `%USERPROFILE%\.android\debug.keystore`. Diese Datei muss erhalten bleiben.
  Wird sie neu erzeugt oder auf einem anderen Rechner gebaut, schlägt die
  Schranke fehl, statt ein nicht installierbares Update zu veröffentlichen.
- Vor dem langen Android-Build prüft `package_android.py` den Debug-Keystore
  mit `keytool` gegen denselben Pin. Fehlt die Datei oder trägt sie ein anderes
  Zertifikat, steht der Grund in `blocking_prerequisites`. Der Lauf endet dann
  vor dem Build statt nach dem Kochen.
- Eine verschlüsselte Sicherung der Schlüsseldatei liegt außerhalb des Repos
  unter `C:\Users\HP\WS2-Android-Keystore-Backup\`. Erstellung,
  Wiederherstellung und Prüfprotokoll stehen in
  [Android-Keystore-Backup](Release/Android-Keystore-Backup.md). Die
  Passphrase ist nicht in der Sicherung oder im Repo gespeichert.
- Geprüft mit `python -m unittest Tools.test_android_update_install
  Tools.test_release_flow -v` und `python Tools/check_android_release.py
  --version 1.1.48` (bestehende 1.1.48-APK trägt denselben Digest).

## Tests

Statische Vertragsprüfung ohne UE-Build:

```text
python -m unittest Tools.test_android_update_install -v
```

`check_android_release.py` schaltet die Schranke standardmäßig ab 1.1.13 ein.
`--require-installer` erzwingt sie auch für ältere Versionen,
`--no-require-installer` überspringt sie. Ohne Flag bleibt 1.1.12 ohne
FileProvider prüfbar; der Lauf meldet `ANDROID_INSTALLER_GATE on|off`.

Geprüft werden Manifest-Berechtigung, privater Provider und Pfadfreigabe,
Content-URI mit temporärem Grant, Identitäts-/Versions-/Signaturprüfung,
Einstellungs-Rückweg, Abbruch-/Fehler-/Wiederaufnahmepfade, der C++-Einstieg
und das unveränderte Windows-Verhalten. Zusätzlich prüft der Test die neue
Release-Schranke in `Tools/package_android.py`: Ein gebautes APK ohne
`REQUEST_INSTALL_PACKAGES`, ohne die erwartete Provider-Authority, mit
`exported=true` oder ohne `FILE_PROVIDER_PATHS`-Metadaten wird abgelehnt.
Ergebnis im Worktree: 13 Tests bestanden.

Der Java-Compile-Test übersetzt den eingebetteten Block mit JDK 21 gegen die
Android-API (`platforms/android-*/android.jar`). Damit sind Syntax,
Methodensignaturen und die Lifecycle-Einfügungen geprüft; ein vollständiger
UE-Android-Build war nicht Teil dieses Schritts.

Bestehende Suite:

```text
python -m unittest Tools.test_release_flow -v
```

Ergebnis: 67 Tests bestanden (die Änderung an `package_android.py` ist
rückwärtskompatibel, weil `require_installer` standardmäßig aus ist).

## Gebautes APK (10. Dezember 2026)

Der ARM64-Shipping-Build aus diesem Worktree ist erfolgreich durchgelaufen
(`BUILD SUCCESSFUL`, Exit 0; erster Vollbau 19 min 31 s, erneuter inkrementeller
Build 1 min 23 s) und hat die strenge Packager-Schranke mit
`require_installer=True` bestanden:

- Pfad: `D:/WS2-Android-Installer-20261209/apk-proof-final/WiesbadenSurvivors2-Android-arm64.apk`
- Größe: 266.804.867 Bytes
- SHA-256: `e341d988f16355590f26b0b8505031c8f9aeb0bab0d7eca889085718e102f59c`
- Paket: `de.wiesbadensurvivors.ws2`, Version `1.1.12`, Code `29`, ABI `arm64-v8a`

Im gebauten Manifest (`aapt2 dump xmltree`):

- `uses-permission android:name="android.permission.REQUEST_INSTALL_PACKAGES"`
- `provider android:name="androidx.core.content.FileProvider"`
- `android:authorities="de.wiesbadensurvivors.ws2.ws2update"`
- `android:exported=false`, `android:grantUriPermissions=true`
- `meta-data android.support.FILE_PROVIDER_PATHS` verweist auf `@xml/ws2_update_paths`
- `res/xml/ws2_update_paths.xml` enthält nur `external-files-path` und
  `files-path` für `Updates/`
- `classes14.dex` enthält `WS2InstallUpdate`

Die Signatur ist unverändert: `CN=Android Debug`, Zertifikat-SHA-256
`34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9`, identisch
mit dem veröffentlichten 1.1.12-APK.

Dieses Paket ist ein **Manifest-Beleg**, kein neuer Release: Version und
`versionCode` sind noch 1.1.12/29, und es wurde **vor** der Signatursatz-,
Pfad- und Re-Check-Härtung gebaut. Es belegt daher nicht den aktuellen
Java-Code. Der Quellstand steht jetzt auf 1.1.13/30. Ein neues APK muss im
koordinierten Fenster gebaut werden; das alte Paket kann eine installierte
1.1.12 nicht ersetzen.

## Offener realer Upgrade-Test

Ein echter Lauf braucht ein neu gebautes, signiertes APK mit `StoreVersion=30`
und ein Gerät oder einen ARM64-Emulator. Am 9. Dezember 2026 war kein Gerät per
`adb` verbunden; das vorhandene AVD `ws2-qa-116` ist x86_64 und kann die
ARM64-APK nicht ausführen. Deshalb ist der Upgrade-Test **nicht** durchgeführt.

Ablauf, sobald ein Gerät verfügbar ist und der Hauptchat den Build freigibt:

```text
python Tools/package_android.py --out D:/WS2-Android-<Version> --architecture arm64 --configuration Shipping
adb install -r D:/WS2-Android-1.1.12/WiesbadenSurvivors2-1.1.12-Android-arm64.apk
adb shell am start -n de.wiesbadensurvivors.ws2/com.epicgames.unreal.GameActivity
# Im Spiel Update laden, UPDATE INSTALLIEREN tippen, Systemdialog bestätigen.
adb shell dumpsys package de.wiesbadensurvivors.ws2 | grep -E "versionCode|firstInstallTime|lastUpdateTime"
adb logcat -d -s WS2UpdateInstall
```

Erwartung: `firstInstallTime` bleibt gleich, `versionCode` steigt auf 30,
`lastUpdateTime` ändert sich, und `WS2UpdateInstall` meldet
`installer opened path=... authority=de.wiesbadensurvivors.ws2.ws2update`.
Vor dem Build die Speicher- und Mutex-Regeln aus `AGENTS.md` beachten; keinen
parallelen Release-Build starten.

## Manueller Download auf Android (19. Dezember 2026)

`UWS2UpdateService` startet auf Android den vollständigen APK-Download nicht
mehr automatisch, sobald der Update-Check eine neue Version findet. Stattdessen
zeigt der Banner:

- Text: `Version <x> ist verfügbar · <n> MB · Download über WLAN empfohlen.`
- Knopf: `HERUNTERLADEN`

Erst ein Tipp auf den Knopf setzt die Zustimmung für genau diese Release-Marke
und startet `StartDownload(true)`. Danach läuft der Download mit Fortschritt,
SHA-256-Prüfung, Range-Wiederaufnahme und automatischen Wiederholungen wie
bisher. Ein Wechsel auf eine neuere Release-Marke verwirft alten Fehler- und
Dateizustand und verlangt wieder einen Tipp. `AUSBLENDEN` lädt nichts.
Windows bleibt unverändert und lädt weiter automatisch (Delta, wenn passend).

Die Regeln stehen in `Source/WS2Gameplay/Private/WS2UpdateConsent.h`
(`CanAutoStart`, `IsApproved`, `SelectAction`, `PendingLabel`).
`WS2.Update.AndroidConsent` prüft sie im Editor; der Vertragstest in
`Tools/test_android_update_install.py` prüft die Android-Verdrahtung und den
WLAN-Hinweis. Die Logzeile lautet
`WS2 UPDATE download waiting reason=consent target=... size=...`.

Für einen Dev-Lauf auf dem Gerät kann `-ws2openat=<Sekunden>` den Knopfdruck
auslösen (`OpenUpdateRelease` ruft `HandleDownloadAction`). Ein echter Gerätetest
steht noch aus, weil kein Telefon verbunden ist.
