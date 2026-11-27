WIESBADEN SURVIVORS 2.0 - LAN / WLAN KOOP
=========================================

Dieses Verzeichnis ist die entpackte Runtime-Version. Starte
WiesbadenSurvivors2.exe direkt hier; du brauchst keinen Editor und keine
zusaetzliche Installation.

1. HOSTEN (ein PC im selben WLAN/LAN)

   - WiesbadenSurvivors2.exe starten.
   - Im Menue LAN HOSTEN waehlen.
   - Im Menue steht die erkannte Adresse, z. B. 192.168.1.100:7777.
   - Windows-Firewall beim ersten Start fuer private Netzwerke erlauben.
   - Ports: UDP und TCP 7777 fuer das Spiel, UDP 7779 fuer die LAN-Suche.
     Die LAN-Suche ist ein Broadcast; ohne die UDP-7779-Regel finden andere
     Geraete den Host nicht automatisch.

2. BEITRETEN (zweiter PC im selben WLAN/LAN)

   - WiesbadenSurvivors2.exe starten.
   - Im Menue LAN SUCHEN waehlen. Der Client sendet WS2_DISCOVER_V1 an
     UDP 7779 und uebernimmt die vom Host gemeldete Adresse.
   - Alternativ die Host-IP in das Adressfeld eintragen (192.168.1.100 oder
     192.168.1.100:7777) und VERBINDEN waehlen.
   - Beide Geraete muessen im selben Subnetz sein. VPNs oder ein als
     "Oeffentlich" markiertes Netzwerk koennen die Suche blockieren.

3. FIREWALL EINRICHTEN (Windows, einmal pro PC)

   PowerShell in diesem Ordner oeffnen:

     powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1

   Das Skript findet die echte Shipping-EXE unter
   Windows\WiesbadenSurvivors2\Binaries\Win64\ und legt eingehende Regeln
   fuer UDP/TCP 7777 und UDP 7779 an (nur lokales Subnetz). Es fragt nach
   Administratorrechten. Nur pruefen, ohne etwas zu aendern:

     powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1 -CheckOnly

   Manuell (falls das Skript nicht verwendet werden soll):

     netsh advfirewall firewall add rule name="WS2 LAN UDP 7777" dir=in action=allow protocol=udp localport=7777 profile=private remoteip=localsubnet
     netsh advfirewall firewall add rule name="WS2 LAN TCP 7777" dir=in action=allow protocol=tcp localport=7777 profile=private remoteip=localsubnet
     netsh advfirewall firewall add rule name="WS2 LAN UDP 7779 (discovery)" dir=in action=allow protocol=udp localport=7779 profile=private remoteip=localsubnet

4. SCHNELLSTART MIT RICHTIGER SCHNITTSTELLE

   Wenn die automatische Adresserkennung die falsche Netzwerkkarte waehlt
   (z. B. VPN, Hyper-V, zweite WLAN-Karte), die LAN-IP aus `ipconfig`
   verwenden:

     # Host: Menue mit der gewuenschten Schnittstelle starten
     powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Play.ps1 -Host -LanIp 192.168.1.100

     # Client: Suche ueber die gewuenschte Schnittstelle, automatisch beitreten
     powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Play.ps1 -Join 192.168.1.100 -LanIp 192.168.1.50

   Die gleichen Schalter direkt an das Spiel:

     WiesbadenSurvivors2.exe -multihome=192.168.1.100
     WiesbadenSurvivors2.exe -ws2lanip=192.168.1.50 -ws2discover=1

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
   - Firewallprofil "Privat" aktiv? Bei "Oeffentlich" die Regeln fuer dieses
     Profil ergaenzen oder das Netzwerk als privat markieren.
   - Als letzte Rueckfallebene die Host-IP direkt eintragen und VERBINDEN.
