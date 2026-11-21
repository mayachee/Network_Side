# ft_malcolm

[English](#english) · [Deutsch](#deutsch)

## English

ARP maps IPv4 addresses to MAC addresses on a local Ethernet network. A
device broadcasts an ARP request to learn the MAC address for an IPv4
address. The original assignment relies on ARP's lack of authentication
for these mappings. A forged reply can change the target's ARP cache.

### What happens during an ARP request?

Suppose a computer at `192.0.2.2` wants to send a packet to
`192.0.2.1` on the same Ethernet network. It already knows the IP
address. To send the Ethernet frame, it also needs the recipient's MAC
address. If the mapping is missing from its ARP cache, the computer
broadcasts a request that effectively asks “Who has `192.0.2.1`?”

Every device in the same broadcast domain can receive the request. The
device with the requested IP normally replies directly to the sender.
The sender can temporarily store the reported mapping in its ARP cache
and use it for subsequent Ethernet frames. When sending to an IP address
outside the local network, the computer uses the same process to learn
the next-hop router's MAC address.

### What does the original assignment demonstrate?

The assignment asks `ft_malcolm` to wait for the specified target to
broadcast a request for the source IP. It then calls for a single reply
claiming the supplied source mapping. The learning objective is to
understand how an incorrect cache entry can affect the delivery of
subsequent frames.

**ARP spoofing** means impersonating an address mapping. **ARP cache
poisoning** occurs when a device stores the false mapping. Forwarding
the redirected traffic can create a man-in-the-middle position.
Dropping it can interrupt the connection. HTTPS with successful
certificate validation protects message contents even when someone
controls the network path.

### Using the offline version

This C version is an offline exercise. It validates the four assignment
arguments and can check a saved ARP request. It opens only local files
and leaves the ARP cache untouched.

From the `ft_malcolm` directory, run these commands.

```sh
make
./ft_malcolm 192.0.2.1 02:00:00:00:00:01 192.0.2.2 02:00:00:00:00:02
```

The argument order is source IP, source MAC, target IP, and target MAC.
Use dotted decimal for IPv4 addresses and six colon-separated hexadecimal
pairs for MAC addresses. With four arguments, the program checks address
format only.

As an optional fifth argument, pass the path to a file containing the raw
bytes of one untagged Ethernet frame, such as `request.bin`. Export the
bytes of an individual packet from your capture tool. The program reports
whether the target IP and MAC match the sender and whether that sender
broadcast a request for the source IP. The source MAC is checked for
format only.

`.gitignore` keeps the generated executable and object files out of Git.

### Running the tests

Run `make test` with Python 3 installed. The tests check argument counts,
IPv4 and MAC formats, matching and nonmatching Ethernet frames, every
truncated frame length, and missing files. They use temporary local files
and require no network access or root privileges.

## Deutsch

ARP ordnet auf einem lokalen Ethernet-Netz IPv4-Adressen MAC-Adressen zu.
Ein Gerät sendet dazu eine Broadcast-Anfrage, um die MAC-Adresse zu einer
IPv4-Adresse zu erfahren. Die Originalaufgabe nutzt aus, dass ARP diese
Zuordnungen nicht authentifiziert. Eine gefälschte Antwort kann den ARP-Cache
des Ziels verändern.

### Was passiert bei einer ARP-Anfrage?

Angenommen, der Rechner mit der IPv4-Adresse `192.0.2.2` möchte ein Paket
an `192.0.2.1` im selben Ethernet-Netz senden. Die IP-Adresse kennt er
bereits. Für den Ethernet-Frame braucht er zusätzlich die MAC-Adresse
des Empfängers. Fehlt die Zuordnung im ARP-Cache, fragt der Rechner per
Broadcast sinngemäß „Wer hat `192.0.2.1`?“

Alle Geräte im selben Broadcast-Bereich können die Anfrage empfangen.
Das Gerät mit der angefragten IP-Adresse antwortet normalerweise direkt
an den Absender. Der Absender kann die gemeldete Zuordnung vorübergehend
im ARP-Cache speichern und für weitere Ethernet-Frames nutzen. Beim
Versand an eine IP-Adresse außerhalb des lokalen Netzes braucht der
Rechner auf dieselbe Weise die MAC-Adresse seines nächsten Routers.

### Was zeigt die Originalaufgabe?

Laut Aufgabenstellung wartet `ft_malcolm` auf die Broadcast-Anfrage
des angegebenen Ziels nach der Quell-IP. Die Aufgabe sieht danach eine
einzelne Antwort mit der angegebenen Quellzuordnung vor. Das Lernziel
ist zu verstehen, wie eine falsche Zuordnung im Cache die Zustellung
nachfolgender Frames beeinflussen kann.

**ARP-Spoofing** bezeichnet das Vortäuschen einer Zuordnung.
**ARP-Cache-Poisoning** bezeichnet die Übernahme der falschen Zuordnung
in den Cache. Werden die umgeleiteten Daten weitergeleitet, kann daraus
eine Man-in-the-Middle-Position entstehen. Werden sie verworfen, kann
die Verbindung ausfallen. HTTPS mit erfolgreicher Zertifikatsprüfung
schützt den Nachrichteninhalt auch dann, wenn jemand den Netzwerkpfad
kontrolliert.

### Die Offline-Version verwenden

Diese C-Version ist eine Offline-Übung. Sie prüft die vier Argumente der
Aufgabe und kann eine gespeicherte ARP-Anfrage abgleichen. Sie öffnet nur
lokale Dateien und lässt den ARP-Cache unverändert.

Wechsle in den Ordner `ft_malcolm` und führe diese Befehle aus.

```sh
make
./ft_malcolm 192.0.2.1 02:00:00:00:00:01 192.0.2.2 02:00:00:00:00:02
```

Die Reihenfolge ist Quell-IP, Quell-MAC, Ziel-IP, Ziel-MAC. IPv4-Adressen
werden in Punktnotation erwartet, MAC-Adressen als sechs durch Doppelpunkte
getrennte Hexadezimalpaare. Ohne weitere Argumente prüft das Programm nur
das Adressformat.

Optional kannst du als fünftes Argument den Pfad zu einer Datei mit den
Rohbytes eines einzelnen Ethernet-Frames ohne VLAN-Tag übergeben, etwa
`request.bin`. Exportiere dafür die Bytes eines einzelnen Pakets aus
deinem Analyseprogramm. Die Prüfung meldet, ob die Ziel-IP und Ziel-MAC
zum Absender passen und ob dieser per Broadcast nach der Quell-IP fragt.
Die Quell-MAC wird nur auf ihr Format geprüft.

`.gitignore` hält die erzeugte Programmdatei und Objektdateien aus Git heraus.

### Tests ausführen

Führe mit installiertem Python 3 den Befehl `make test` aus. Die Tests
prüfen die Anzahl der Argumente, IPv4- und MAC-Formate, passende und
abweichende Ethernet-Frames, jede Länge eines abgeschnittenen Frames
und fehlende Dateien. Sie verwenden temporäre lokale Dateien und
benötigen weder Netzwerkzugriff noch Root-Rechte.
