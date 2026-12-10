# Entwicklungsbericht BR186

Analysierter Ausgangsstand `7b8df5ce3e1d7942d63b95667a53b9c42a52e268` auf `main`. Geprüft wurden die vier archivierten Arduino-Sketches, ihre Git-Historie, die Projektvorgaben und die Dokumentation. V0.1–V0.7 liegen laut Archivbeschreibung ohne Quelldateien vor. Für V0.8.4 gibt es einen Verweis auf ein lokales ZIP. Der Sketch war im Repository und im bereitgestellten Arbeitsbereich nicht verfügbar. V0.8.5 basiert deshalb auf V0.8.3.

## Firmware und Befunde

| Stand | Funktionen im Quellcode | Versionsspezifische Befunde | Berichtete Hardwareerprobung vor dieser Prüfung |
| --- | --- | --- | --- |
| [V0.8](../firmware/BR186_08_WLAN_Lichtdecoder/) | WLAN-Access-Point, sechs Lichtkanäle, Fahrtrichtung und Fahrstufe als Web-Eingaben, NVS-Lichtkonfiguration | Das Licht reagiert auf die simulierte Fahrstufe. Es gibt keinen DCC-Eingangspfad zur Aktualisierung von Richtung oder Fahrstufe. | Anwender meldet erfolgreichen Steckbretttest des Ausgangsstands. Der genaue Umfang ist im README nicht aufgeführt. |
| [V0.8.1](../firmware/BR186_081_WLAN_Netzwerk/) | AP + Station, fünf priorisierte Profile, DHCP, mDNS | Die Profilvalidierung schließt offene Netze aus. Fehlende oder ungültige Werte für `enabled` werden als „aus“ gespeichert. | Kein separater Nachweis. |
| [V0.8.2](../firmware/BR186_082_WLAN_Netzwerksuche/) | Asynchrone WLAN-Suche und Auswahl, offene Netze möglich | Der Browser wartet etwa 30 s auf einen Scan, der Board-Core kann bis zu 60 s melden, dass der Scan läuft. Bis zum Ende pausiert die Profilverwaltung auf dem Gerät. Suchergebnisse werden ohne Obergrenze in einem JSON-String aufgebaut. | Laut Anwender funktionsfähig. Konkrete Hardwarefälle sind nicht dokumentiert. |
| [V0.8.3](../firmware/BR186_083_Pruefdienste/) | Sechsstufiger V1-Lichtdienst, zwei boolesche Pantografengruppen | Der V1-Dienst startet bei Fahrstufe 0, endet nach dem letzten Schritt oder bei Abbruch und berechnet die normalen Lichtausgänge neu. Bedienbefehle bleiben während des Tests möglich, sodass die Rückkehr auf den dann gültigen Bedienzustand erfolgt. Die Pantografengruppen können weder vier einzelne SA abbilden noch Servoimpulse ausgeben. | Kein separater Nachweis. |
| V0.8.4 | Laut Changelog Simulation von vier SA auf zwei Wippen | Quellcode und Kompilierbarkeit offen. | Keine bestätigte Servo-Hardwaresteuerung. |

### Befunde über mehrere Versionen

- **Lichtlogik V0.8–V0.8.3.** Die Freigaben für weißes Licht wirken nur mit F11. Die roten Freigaben greifen unabhängig von F11. F3 unterdrückt Rot, benötigt für beidseitiges Weiß aber zusätzlich F0. Diese codebasierten Bedienregeln sollten beim Abgleich mit der gewünschten Funktionstastenbelegung berücksichtigt werden.
- **Speichern V0.8–V0.8.3.** Lichtwerte werden nacheinander in einzelnen NVS-Schlüsseln geschrieben. Bei einem Schreibfehler können frühere Werte derselben Speicheraktion bereits übernommen sein. WLAN-Profile V0.8.1–V0.8.3 speichern pro Slot SSID und Passwort in einem gemeinsamen String.
- **Zugriff V0.8–V0.8.3.** Alle Altstände nutzen ein öffentlich im Sketch hinterlegtes Testpasswort für den AP. Ab V0.8.1 ist der HTTP-Dienst auch im verbundenen Netz erreichbar. Bedienbefehle haben keine separate Anmeldung und WLAN-Profile liegen unverschlüsselt im NVS. V0.8.5 erzeugt für den AP pro Start ein Passwort und schreibt es in den seriellen Monitor. Für HTTP-Bedienung und NVS-Profile gilt weiterhin das bisherige Vertrauensmodell.
- **Antriebsumfang.** DCC-Empfang, Motorendstufe, Sound, Sifa-Ansagen und Audio-Prüfdienste sind in den geprüften Ständen nicht implementiert. Die Fahrstufe ist ein Softwarewert aus der Weboberfläche.

## GPIO und ESP32-WROOM-32

| GPIO | Verwendung | Bewertung |
| --- | --- | --- |
| 25 / 26 | Weiß FS1 / FS2 | PWM-Ausgänge geeignet. Künftige Nutzung des eingebauten DAC würde mit diesen Lichtkanälen kollidieren. |
| 18 / 19 | Rot FS1 / FS2 | PWM-Ausgänge geeignet. Kollidieren mit SCK und MISO der üblichen VSPI-Belegung auf dem klassischen ESP32. |
| 13 / 14 | Führerraum FS1 / FS2 | PWM-Ausgänge geeignet. Konfliktpotenzial mit JTAG (MTCK auf GPIO13, MTMS auf GPIO14) und mit MOSI/SCK der üblichen HSPI-Belegung. |
| 32 / 33 | Servo-Wippe 1 / 2 | Ausgangsfähig, in V0.8.5 ausschließlich für Servo-PWM reserviert. Keine Doppelbelegung in den geprüften Sketches. |
| 34 | Künftiger DCC-Optokoppler-Eingang | Ausschließlich Eingang, ohne interne Pull-Widerstände. Empfangsschaltung und externer Pull-up auf ESP32-taugliches 3,3-V-Niveau sind separat zu prüfen. |
| 6–11 | Modul-Flash | Bei zusätzlichen Peripheriegeräten freihalten. |

Die sechs Licht-PWM-Kanäle sind mit 5 kHz / 8 Bit konfiguriert. Zwei weitere LEDC-Kanäle mit 50 Hz / 16 Bit ergeben acht von 16 Kanälen des klassischen ESP32. Der Arduino-ESP32-Core 4.0.0 ordnet gleiche Frequenz-/Auflösungspaare einem gemeinsamen Timer zu und benötigt für die Servogruppe einen weiteren Timer. Die Servo- und Lichtraten sind damit im geprüften Layout getrennt. Das ist eine Ressourcenprüfung anhand des Core-Quelltexts. Die Ausgangssignale wurden nicht gemessen. Vor einer SD-, Audio- oder Motorerweiterung muss die konkrete Pinbelegung einschließlich Boot-Strapping-GPIOs und LEDC-Ressourcen erneut geprüft werden.

Die Archive setzen die pinbasierte LEDC-API des Arduino-ESP32-Cores ab 3.x voraus. Version 2.x stellt `ledcAttach(pin, freq, resolution)` nicht bereit. Ziel dieser Prüfung ist `esp32:esp32:esp32` mit Core 4.0.0 und der Standardpartitionierung des 4-MB-Boards.

## Verifikation in dieser Arbeit

Arduino CLI 1.6.0 mit Arduino-ESP32 4.0.0, FQBN `esp32:esp32:esp32`. Der Build verwendet die Standard-App-Partition mit 1.310.720 Byte und meldet maximal 327.680 Byte für globale Variablen und lokalen Speicher.

| Stand | Build | App (Byte) | Globale Variablen (Byte) |
| --- | --- | ---: | ---: |
| V0.8 | Erfolgreich | 1.012.351 | 50.588 |
| V0.8.1 | Erfolgreich | 1.059.639 | 52.900 |
| V0.8.2 | Erfolgreich | 1.064.111 | 52.932 |
| V0.8.3 | Erfolgreich | 1.066.767 | 52.956 |
| V0.8.5 Standard | Erfolgreich | 1.074.271 | 52.996 |
| V0.8.5 Servo-Prüfbetrieb | Erfolgreich | 1.074.735 | 52.996 |

Simulation und Softwareprüfungen folgen in [V0.8.5 – Bedienung und Prüfung](V0.8.5_Bedienung.md). In diesem Arbeitslauf war kein ESP32 oder Servo-Prüfstand angeschlossen. Der Anwenderbericht zu V0.8 bleibt der einzige explizit dokumentierte Steckbrettnachweis.

## Technische Quellen

- [Espressif ESP32-WROOM-32-Datenblatt](https://www.espressif.com/sites/default/files/documentation/esp32-wroom-32_datasheet_en.pdf)
- [Espressif GPIO-Dokumentation für den klassischen ESP32](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/gpio.html)
- [Arduino-ESP32 4.0.0 LEDC-Implementierung](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-ledc.c)
- [Arduino-ESP32 4.0.0 WLAN-Scan-Implementierung](https://github.com/espressif/arduino-esp32/blob/4.0.0/libraries/WiFi/src/WiFiScan.cpp)
