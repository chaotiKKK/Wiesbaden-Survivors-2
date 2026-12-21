# Android-Signaturschlüssel: Sicherung und Wiederherstellung

Stand: 20. Dezember 2026. Gilt für die 1.1.54-APK (Versionscode 71) und alle
veröffentlichten APKs seit 1.1.12.

## Zweck und Grenze

Diese Sicherung schützt vor dem Verlust der Android-Schlüsseldatei. Sie ändert
keinen Schlüssel und keine Signatur bestehender APKs. Der Zertifikat-Pin in
`Tools/package_android.py` bleibt unverändert:
`34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9`.

Android installiert ein Update nur über eine App mit derselben Signatur. Geht
die Schlüsseldatei verloren, lassen sich vorhandene Installationen nicht mehr
per Update oder `adb install -r` ersetzen. Eine neu erzeugte Schlüsseldatei ist
kein Ersatz. `Tools/package_android.py` lehnt ein anderes Zertifikat schon vor
dem langen Build ab.

## Verwendete Schlüsseldatei (1.1.54)

| Merkmal | Wert |
| --- | --- |
| Pfad | `%USERPROFILE%\.android\debug.keystore` (hier `C:\Users\HP\.android\debug.keystore`) |
| Typ | PKCS12, eine Datei außerhalb des Repos, 2.618 Bytes |
| Eintrag | Alias `androiddebugkey`, `PrivateKeyEntry`, RSA 2048 Bit |
| Zertifikat | `CN=Android Debug`; SHA-256 `34:EE:87:56:D4:50:46:18:43:8C:34:FD:F9:B5:C1:60:25:B5:AB:AF:76:3A:BD:50:05:A8:85:9F:9F:91:A1:C9` |

Die 1.1.54-APK trägt genau dieses Zertifikat. Geprüft mit `apksigner verify
--verbose --print-certs` (Signaturschema v2, ein Signer, Zertifikat-Digest
`34ee…a1c9`, öffentlicher Schlüssel RSA 2048 Bit, Public-Key-SHA-256
`0d8bf7e33ca4d37c8e4422682eba8711399cb1371363996db1c41267c8ef81d2`).

## Verschlüsselte Sicherung

Ablage außerhalb des Repos auf diesem PC:

`C:\Users\HP\WS2-Android-Keystore-Backup\`

| Datei | Inhalt |
| --- | --- |
| `WiesbadenSurvivors2-Android-debug-keystore-34eea1c9.enc` | Verschlüsselte Schlüsseldatei, 2.640 Bytes, SHA-256 `2F85CA32ACB27B5AF07D072858089B5FB04542BEEE48C26489AAD73A94F3EC3` |
| `WiesbadenSurvivors2-Android-debug-keystore-34eea1c9.enc.sha256` | Prüfsummendatei für `sha256sum -c` |
| `README.txt` | Kurzanleitung im Sicherungsordner, ohne Passphrase |

Verschlüsselung: OpenSSL 3.5.9 (Git Bash), AES-256-CBC, PBKDF2-HMAC-SHA256 mit
600.000 Runden, zufälliges 8-Byte-Salz (OpenSSL-Standard), PKCS#7-Padding. Die zufällige
Passphrase hat 32 Byte (43 Zeichen, URL-sicheres Base64). Sie wurde nicht in
die Sicherung, den Sicherungsordner, die Projektdateien oder das Repository
geschrieben. Sie steht nur im Abschlussbericht an den Nutzer.

Die `.enc.sha256`-Datei erkennt eine beschädigte oder vertauschte
Sicherungsdatei vor der Entschlüsselung. Sie ist kein Ersatz für die getrennte
Aufbewahrung von Sicherung und Passphrase.

**Noch beim Nutzer:** Die drei Dateien auf ein getrenntes Medium außerhalb
dieses PCs kopieren (zum Beispiel USB-Stick oder externe Festplatte). Die
Passphrase getrennt davon aufbewahren, nicht auf demselben Medium. Wer die
Passphrase verliert, kann die Sicherung nicht mehr öffnen. Wer die Sicherung
verliert, hat nur die Datei auf diesem PC.

## Sicherung erstellen (nur bei Bedarf)

Die vorhandene Sicherung muss nicht neu erstellt werden. Für eine neue
Sicherung mit demselben Verfahren in Git Bash (Passphrase interaktiv eingeben,
nicht in die Kommandozeile schreiben):

```bash
KEYSTORE="$HOME/.android/debug.keystore"
BACKUP_DIR="$HOME/WS2-Android-Keystore-Backup"
ENC="WiesbadenSurvivors2-Android-debug-keystore-34eea1c9.enc"
mkdir -p "$BACKUP_DIR"
read -rsp "Backup-Passphrase: " BACKUP_PASS; echo
export BACKUP_PASS
openssl enc -aes-256-cbc -pbkdf2 -iter 600000 -md sha256 -salt \
  -pass env:BACKUP_PASS -in "$KEYSTORE" -out "$BACKUP_DIR/$ENC"
unset BACKUP_PASS
( cd "$BACKUP_DIR" && sha256sum "$ENC" > "$ENC.sha256" )
```

## Wiederherstellung

Voraussetzungen: Git Bash mit OpenSSL 3.x und ein JDK mit `keytool`. Vor dem
Ersetzen alle Android-Builds beenden.

1. Sicherung und Prüfsumme auf den Ort der Kopie legen (Beispiel: derselbe
   Ordnername auf einem externen Medium). Die Prüfsumme muss stimmen.
2. In ein temporäres Verzeichnis entschlüsseln. Die Passphrase wird
   interaktiv abgefragt und nicht als Argument übergeben.
3. Zertifikat und privaten Schlüsseleintrag prüfen.
4. Erst nach bestandener Prüfung die vorhandene Schlüsseldatei sichern und
   durch die wiederhergestellte Datei ersetzen. Das temporäre Verzeichnis
   danach löschen.

```bash
BACKUP_DIR="/c/Users/HP/WS2-Android-Keystore-Backup"   # ggf. Pfad des externen Mediums
ENC="WiesbadenSurvivors2-Android-debug-keystore-34eea1c9.enc"
( cd "$BACKUP_DIR" && sha256sum -c "$ENC.sha256" )

RESTORE_DIR="$(mktemp -d)"
read -rsp "Backup-Passphrase: " BACKUP_PASS; echo
export BACKUP_PASS
openssl enc -d -aes-256-cbc -pbkdf2 -iter 600000 -md sha256 \
  -pass env:BACKUP_PASS -in "$BACKUP_DIR/$ENC" \
  -out "$RESTORE_DIR/debug.keystore"
unset BACKUP_PASS

# keytool fragt nach dem Keystore-Passwort; das Passwort wird hier nicht genannt.
keytool -J-Duser.language=en -list -v -keystore "$RESTORE_DIR/debug.keystore"
```

Erwartete Ausgabe von `keytool`:

- `Keystore type: PKCS12`
- `Alias name: androiddebugkey`
- `Entry type: PrivateKeyEntry`
- `SHA256: 34:EE:87:56:D4:50:46:18:43:8C:34:FD:F9:B5:C1:60:25:B5:AB:AF:76:3A:BD:50:05:A8:85:9F:9F:91:A1:C9`

Nur wenn diese Werte stimmen, die Datei einsetzen:

```bash
mkdir -p "$HOME/.android"
if [ -f "$HOME/.android/debug.keystore" ]; then
  cp "$HOME/.android/debug.keystore" "$HOME/.android/debug.keystore.before-restore"
fi
cp "$RESTORE_DIR/debug.keystore" "$HOME/.android/debug.keystore"
rm -r "$RESTORE_DIR"
```

Danach prüft `python Tools/package_android.py` die Schlüsseldatei vor dem
nächsten Android-Build erneut gegen den Pin. Die Datei muss unter
`%USERPROFILE%\.android\debug.keystore` liegen und darf nicht umbenannt werden.
Die entschlüsselte Datei nicht in Cloud-, Mail- oder Download-Ordnern liegen
lassen.

## Prüfprotokoll 20. Dezember 2026

- Quelle: `C:\Users\HP\.android\debug.keystore`, 2.618 Bytes. Die Datei wurde
  durch die Sicherung nicht verändert.
- Verschlüsselte Sicherung mit dem oben genannten Verfahren erstellt;
  Prüfsumme vor der Entschlüsselung mit `sha256sum -c` bestätigt.
- Entschlüsselung in ein temporäres Verzeichnis: wiederhergestellte Datei
  2.618 Bytes; `cmp` meldet Bytegleichheit, SHA-256 ist identisch mit der
  Quelle (der Klartext-Hash steht nicht in dieser Doku).
- `keytool -list -v` auf der wiederhergestellten Datei: PKCS12, Alias
  `androiddebugkey`, `PrivateKeyEntry`, Zertifikat `CN=Android Debug`,
  SHA-256 `34:EE:87:56:…:A1:C9`, RSA 2048 Bit.
- PKCS12-Probeimport der wiederhergestellten Datei in eine temporäre Datei:
  `1 entries successfully imported, 0 entries failed or cancelled`. Damit ist
  der private Schlüssel ladbar.
- `git status` enthält nur Doku-Änderungen; keine Schlüsseldatei, keine
  Sicherung, keine Passphrase.
- Temporäres Verzeichnis nach der Prüfung gelöscht.

## Sicherheitsregeln

- Diese Sicherung ist nur eine Verlustsicherung. Keinen neuen Schlüssel
  erzeugen und den Zertifikat-Pin nicht ändern.
- `.keystore`, `.p12`, `.enc` und Passphrasen nie in Git, Projektordner,
  Build-Logs, Screenshots oder Chat-Ausgaben außer dem einmaligen
  Abschlussbericht an den Nutzer legen.
- Die Passphrase nicht in derselben Datei wie die Sicherung speichern und
  nicht auf demselben externen Medium wie die Sicherung aufbewahren.
