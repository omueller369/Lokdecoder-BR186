# Lokdecoder BR186

ESP32-WROOM-32 Lokdecoder für eine selbstgebaute BR186 im LGB-Maßstab.

## Versionsarchiv

Jede veröffentlichte Arduino-Sketch-Version liegt in einem eigenen Ordner unter [`firmware/`](firmware/). Eine Version wird nicht durch spätere Versionen überschrieben. Die Dateien dokumentieren den jeweiligen Entwicklungsstand; **Archivierung bedeutet weder erfolgreiche Kompilierung noch Hardwarefreigabe.**

| Version | Pfad | Inhalt | Teststand |
| --- | --- | --- | --- |
| V0.8 | `firmware/BR186_08_WLAN_Lichtdecoder/` | WLAN-Lichtdecoder, Lichtfunktionen und Einstellungen | Vom Anwender erfolgreich auf dem Steckbrett getestet (Ausgangsstand) |
| V0.8.1 | `firmware/BR186_081_WLAN_Netzwerk/` | WLAN-Profilverwaltung | Nicht separat als Hardwaretest bestätigt |
| V0.8.2 | `firmware/BR186_082_WLAN_Netzwerksuche/` | WLAN-Netzwerksuche | Vom Anwender als funktionsfähig beschrieben |
| V0.8.3 | `firmware/BR186_083_Pruefdienste/` | V1-Lichtdienst, vorbereitete Pantografenbedienung | Nicht separat als Hardwaretest bestätigt |
| V0.8.4 | *Quellsketch noch nicht im GitHub-Archiv* | Vier SA über zwei Servo-Wippen; Simulationslogik | Sketch liegt als lokales ZIP vor; Übertragung nach GitHub ausstehend; Servoanschlüsse nicht freigegeben |
| V0.8.5 | `firmware/BR186_085_Stromsystem/` | Stromsystemwahl, vier Einzel-SA, zwei Wippen und Richtungsautomatik | Entwicklungsstand, siehe [Bedienung und Prüfung](docs/V0.8.5_Bedienung.md) |

Die Prüfung der Archivstände und der GPIO-Belegung steht im [Entwicklungsbericht](docs/ENTWICKLUNGSBERICHT.md).

## Hardware

- ESP32 Dev Module (ESP32-WROOM-32), 4 MB Flash; Entwicklung mit Arduino IDE 2.3.11 und Espressif Boardpaket 4.0.0.
- Beleuchtung: GPIO 25/26 (weiß FS1/FS2), 18/19 (rot FS1/FS2), 13/14 (Führerraum FS1/FS2).
- Reserviert: GPIO 32/33 für Servo 1/2, GPIO 34 für zukünftigen DCC-Eingang.
- Die Servo-Wippen sollen jeweils **alternativ** SA1/SA2 bzw. SA3/SA4 anheben; die Mittelstellung senkt jeweils beide ab.
- **Nur USB-Testaufbau:** Gleisspannung, Motorleistung und Servo-Leistungsversorgung sind noch nicht angeschlossen bzw. elektrisch geprüft.

## Upload

1. Den `.ino`-Sketch in seinem gleichnamigen Ordner mit Arduino IDE öffnen.
2. Board **ESP32 Dev Module**, passenden seriellen Port und 115200 Baud für den Monitor auswählen.
3. **Erase All Flash Before Sketch Upload = Disabled**, um gespeicherte Einstellungen nicht absichtlich zu löschen.
4. Zunächst ohne Gleisanschluss testen. Für neuere Versionen zuerst kompilieren und Funktionsstand prüfen.

Frühere Testsketche V0.1–V0.7 und der vollständige Sketch V0.8.4 sind hier noch nicht archiviert: V0.1–V0.7 liegen aktuell nicht als Dateien vor; V0.8.4 liegt bislang nur als lokales ZIP vor. Neue Releases erhalten künftig eigene Verzeichnisse und eine dokumentierte Änderungshistorie.
