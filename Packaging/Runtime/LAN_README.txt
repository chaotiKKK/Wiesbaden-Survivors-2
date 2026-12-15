WIESBADEN SURVIVORS 2.0 - ONLINE / LAN / WLAN KOOP
===================================================

Dieses Verzeichnis ist die entpackte Runtime-Version. Starte
WiesbadenSurvivors2.exe direkt hier. Fuer spaetere Spielversionen denselben
Installationsordner verwenden, damit die Freigabe am EXE-Pfad greift.

1. HOSTEN (ein PC im selben WLAN/LAN)

   - WiesbadenSurvivors2.exe starten.
   - Im Menue LAN HOSTEN waehlen.
   - Im Menue steht die erkannte Adresse, z. B. 192.168.1.100:7777.
   - Die Firewall einmal vor dem ersten LAN-Start einrichten, siehe Punkt 3.
   - Ports: UDP und TCP 7777 fuer das Spiel, UDP 7779 fuer die LAN-Suche.
     Die LAN-Suche ist ein Broadcast; ohne die UDP-7779-Regel finden andere
     Geraete den Host nicht automatisch.

1B. ONLINE UEBER INTERNET (DIRECT-IP)

   - Der Host waehlt ONLINE-PARTIE EROEFFNEN.
   - Im Router UDP 7777 (und TCP 7777) an die LAN-IP des Host-PCs
     weiterleiten. UDP 7779 ist nur fuer die LAN-Suche noetig.
   - Der Host nennt seine oeffentliche IPv4-Adresse (z. B. aus dem
     Router-Status oder einer IP-Anzeige im Browser).
   - Der Gast traegt die oeffentliche IP in das Feld
     "Oeffentliche IP oder LAN-Suche" ein und waehlt VERBINDEN.
   - Beide brauchen dieselbe Spielversion. Es gibt kein Matchmaking.
   - Bei CGNAT oder DS-Lite ist keine eingehende Portfreigabe moeglich.
     Dann bleibt nur LAN oder ein VPN mit gemeinsamem Netz.

2. BEITRETEN (zweiter PC im selben WLAN/LAN)

   - WiesbadenSurvivors2.exe starten.
   - Im Menue LAN SUCHEN waehlen. Der Client sendet WS2_DISCOVER_V1 an
     UDP 7779 und uebernimmt die vom Host gemeldete Adresse.
   - Alternativ die Host-IP in das Adressfeld eintragen (192.168.1.100 oder
     192.168.1.100:7777) und VERBINDEN waehlen.
   - Beide Geraete muessen im selben Subnetz sein. VPNs oder ein als
     "Oeffentlich" markiertes Netzwerk koennen die Suche blockieren.

3. FIREWALL EINRICHTEN (einmal pro festem Spielpfad)

   PowerShell in diesem Ordner oeffnen:

     powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1

   Das Skript findet die echte Shipping-EXE unter
   Windows\WiesbadenSurvivors2\Binaries\Win64\ und legt eingehende Regeln
   fuer UDP/TCP 7777 und UDP 7779 an (nur lokales Subnetz). Es fragt nach
   Administratorrechten. Nur pruefen, ohne etwas zu aendern:

     powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1 -CheckOnly -LanIp 192.168.1.100

   Fuer ein bekanntes lokales Netz mit dem Windows-Profil Oeffentlich:

     powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1 -PublicLan -LanIp 192.168.1.100

   Die eigene LAN-IP fuer -LanIp einsetzen. Der Schalter -PublicLan
   beschraenkt die Freigabe auf diese Adresse, ihren Adapter, das lokale
   Subnetz und die drei Spielports. Mit -CheckOnly -PublicLan -LanIp
   lassen sich diese Regeln am aktiven Adapter pruefen. Fuer Solo ist
   die Einrichtung unnoetig. Die Suche startet ueber LAN SUCHEN.

4. SCHNELLSTART MIT RICHTIGER SCHNITTSTELLE

   Wenn die automatische Adresserkennung die falsche Netzwerkkarte waehlt
   (z. B. VPN, Hyper-V, zweite WLAN-Karte), die LAN-IP aus `ipconfig`
   verwenden:

     # Host: Menue mit der gewuenschten Schnittstelle starten
     powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Play.ps1 -Host -LanIp 192.168.1.100

     # Client: Dem angegebenen Host ueber die gewuenschte Schnittstelle direkt beitreten
     powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Play.ps1 -Join 192.168.1.100 -LanIp 192.168.1.50

   Die gleichen Schalter direkt an das Spiel:

     WiesbadenSurvivors2.exe -multihome=192.168.1.100
     WiesbadenSurvivors2.exe -multihome=192.168.1.50 -ws2lanip=192.168.1.50 -ws2join=192.168.1.100

   Fuer die automatische Host-Suche LAN SUCHEN im Menue waehlen oder
   WiesbadenSurvivors2.exe -ws2lanip=192.168.1.50 -ws2discover=1 starten.

   -multihome bindet den Host an diese Adresse. -ws2lanip bindet die
   LAN-Suche des Clients an diese Adresse. Ohne Angabe wird die erste
   routingfaehige IPv4-Adresse verwendet; 127.0.0.1 und 169.254.x werden
   nie als LAN-Adresse verwendet.

5. PRUEFEN

   Auf dem Host:

     netstat -ano -p UDP | findstr ":7777 :7779"

   Dort muessen die echte LAN-IP:7777 und LAN-IP:7779 stehen, nicht
   0.0.0.0 und nicht 127.0.0.1.

   Die ausfuehrliche maschinenlesbare Zwei-Prozess-Pruefung ist im
   Entwickler-Repository unter Tools\run_packaged_mp_proof.py. Sie startet
   zwei getrennte Instanzen aus diesem entpackten Ordner, prueft Host- und
   Client-Trace, die echte LAN-Adresse, die Ports 7777/7779, beide Spieler,
   Bewegung, Wellen, Level-Ups und den sauberen Exit.

6. WENN DIE SUCHE SCHEITERT

   - Beide PCs im selben WLAN/LAN und im selben IPv4-Subnetz?
   - Auf dem Host UDP 7777 und UDP 7779 erlaubt? LAN_Setup.ps1 -CheckOnly.
   - Host im Menue wirklich auf LAN HOSTEN? Erst dann laeuft der Beacon.
   - Client und Host nicht ueber VPN verbunden?
   - Firewallprofil "Privat" aktiv? In einem bekannten lokalen Netz mit
     Profil "Oeffentlich" die eingeschraenkte Regel aus Punkt 3 pruefen.
   - Als letzte Rueckfallebene die Host-IP direkt eintragen und VERBINDEN.
