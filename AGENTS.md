# Arbeitsanweisungen für Codex – Lokdecoder-BR186

## Ziel
ESP32-WROOM-32-Decoder für BR186-Eigenbau (LGB), mit DCC-Eingang, sechs Lichtkanälen, WLAN-Konfiguration, zukünftig zwei Servo-Wippen für vier Stromabnehmer, Motor- und Soundsteuerung. Kommunikation und Dokumentation bevorzugt auf Deutsch.

## Versionsdisziplin
- Bestehende Ordner unter `firmware/` sind unveränderliche Versionsarchive. Bestehende Quelltexte nicht stillschweigend ändern.
- Für jede neue Entwicklungsstufe separaten Sketch-Ordner anlegen, z. B. `firmware/BR186_085_Stromsystem/` mit passender `.ino`-Datei.
- Aktualisierung von `docs/CHANGELOG.md` und Test-/Kompilierstatus für jeden neuen Stand.
- Keine Funktion als getestet oder einsatzbereit bezeichnen, bevor der entsprechende Nachweis vorliegt.
- Für umfangreiche Änderungen Branch/Pull Request bevorzugen; keine Geheimnisse oder WLAN-Passwörter committen.

## Hardware / Pinbelegung
- Board: ESP32 Dev Module, ESP32-WROOM-32, 4 MB Flash; bestehende Tests mit Arduino IDE 2.3.11 und Espressif Boardpaket 4.0.0.
- PWM LED: GPIO25 weiß FS1, GPIO26 weiß FS2, GPIO18 rot FS1, GPIO19 rot FS2, GPIO13 Führerraum FS1, GPIO14 Führerraum FS2.
- Jedes LED-Grüppchen über BC547B Low-Side-Transistor geschaltet. PWM-Ansteuerung 5 kHz / 8 Bit. Weiße LED-Gruppe je drei; rote je zwei; Führerraum je eine.
- Reserviert: GPIO32 Servo-Wippe 1, GPIO33 Servo-Wippe 2; GPIO34 DCC-Optokoppler-Eingang (6N137).
- SD-Karte, Audio und Motor-Treiber sind noch nicht endgültig verdrahtet; insbesondere SPI-Pinkonflikte vor neuer Verdrahtung prüfen.
- Servos nicht aus einem GPIO oder ungeprüft aus dem USB-5V-Pin speisen; separate geeignete 5V-Versorgung, gemeinsame Masse und Strombudget prüfen. Gleichzeitige Impuls- und Anlaufströme berücksichtigen.
- Vor Anschluss an das LGB-DCC-Gleis Empfangsstufe, Überspannungsschutz, Spannungs- und Bauteilwerte explizit prüfen. Kein direkter elektrischer Gleisanschluss an ESP32-Pins.

## Bestehende Funktionsabsicht
- F0 fahrtrichtungsabhängiges weißes Spitzenlicht; F1 rotes Schlusslicht; F3 Rangierlicht an beiden Führerständen; F5 Führerraumbeleuchtung; F7 Fernlicht; F11 individuelle Lichtabschaltung. Weitere geplante Funktionen: F2 Horn, F4 Rangiergeschwindigkeit, F8 Fahrgeräusch, F9 Lüfter, F10 Anfahr-/Bremsverzögerung.
- V1-Dienst: sequenzieller Lichttest, nur im Stillstand, jederzeit abbrechbar, zuvor aktive Lichtzustände wiederherstellen.
- Audio-Prüfdienste geplant: Zwangsbremsungs-Luftauslass plus Ansage und Sifa-Ansagefolgen. Noch nicht hardwareseitig implementiert.
- WLAN-Profilverwaltung, gespeicherte Einstellungen und vorhandene Webfunktionen beim Erweitern nicht unbeabsichtigt zerstören.

## Pantografen – mechanische Festlegung
- Genau zwei Microservos mit Federstahldraht und Wippe.
- Servo 1: drei Zustände SA1 oben / beide unten / SA2 oben.
- Servo 2: drei Zustände SA3 oben / beide unten / SA4 oben.
- Je Servo sechs Kalibrierwerte insgesamt: drei End-/Neutralstellungen pro Servo, langsam einstellbare Bewegung; von einer Endlage zur anderen erst über Neutralstellung.
- Deutschland: SA1+SA4 sind für 15 kV AC / 16,7 Hz; Polen: SA2+SA3 für 3 kV DC.
- Einzelbetrieb bei Richtungswechsel: SA1↔SA4 bzw. SA2↔SA3. Doppelbetrieb des aktiven Systems SA1+SA4 bzw. SA2+SA3 bleibt unverändert.
- Mischkombinationen SA1+SA3 und SA2+SA4 softwareseitig verhindern. SA1+SA2 und SA3+SA4 sind mechanisch nicht gleichzeitig möglich.
- Standard: nur im Stillstand automatisch wechseln; zuerst absenken, Pause, Ziel heben. Stromsystemwechsel im Stillstand, erst alle absenken.
- DCC-Spannungsversorgung des Modells bleibt unabhängig von der simulierten 15-kV/3-kV-Auswahl.
- V0.8.5 ist bisher **nur spezifiziert**; Details siehe `docs/V0.8.5_Stromsystemkonzept.md`. Keine fertige Firmware behaupten.

## Software- und Sicherheitsqualität
- Verzögerungen nicht blockierend mit `millis()`-Zustandsautomaten realisieren, damit HTTP/DCC/WLAN responsiv bleiben.
- Servo-Impuls-Pinbelegung und Konflikte mit ESP32 PWM / LEDC prüfen.
- Alle Eingaben serverseitig validieren, Persistenz in `Preferences` über bestehende Schlüssel nicht unbeabsichtigt überschreiben.
- Bei Neustart tatsächliche Servo-Position als unbekannt behandeln und sicheren Initialisierungsablauf definieren; Servo-Wippen nicht unkontrolliert gegen Anschlag fahren.
- Erst kompilieren, dann Funktionstests dokumentieren. Ohne reale Hardware keine Hardwaretests behaupten.
