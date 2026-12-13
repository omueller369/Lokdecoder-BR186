# Neue Steuerungsanforderungen – DCC nur für Fahrbetrieb (Stand Dezember 2026)

**Status: verbindliche Anforderung, noch nicht in Firmware umgesetzt oder hardwaregetestet.**

## Grundprinzip
- LGB 55005 mit Handregler 55015/55016: **ausschließlich** DCC-Fahrstufen-/Geschwindigkeitsbefehle und Fahrtrichtung für die BR186.
- ESP32 empfängt per 6N137 die DCC-Fahrbefehle der konfigurierten Lokadresse; DCC-Funktionstasten F0–F11 werden **nicht** für die Zusatzfunktionen benötigt und sollen diese nicht schalten.
- Webapp: sämtliche Lichtfunktionen und Sounds ein-/ausschalten, V1-Lichtprüfdienst, Sifa- und Bremssoundtest.
- Webapp: SA1–SA4 einzeln steuern; Stromsystem Deutschland/Polen wählen und SA-Automatik aktivieren/deaktivieren.
- Aktuelle DCC-Fahrstufe und -Fahrtrichtung in Webapp nur anzeigen, nicht per Webapp als Fahrbefehl ausgeben.
- Für rangierbezogene Motorfahrstufenbegrenzung/Fahrdynamik zukünftig explizit getrennte Sicherheitsentscheidung; keine ungewollte Änderung der Fahrsteuerung durch Licht-/Soundbedienung.

## Richtungsabhängige Nebenfunktionen
- Die über DCC empfangene Fahrtrichtung bleibt für Spitzen-/Schlusslicht-Automatik verfügbar. Das Ein-/Ausschalten und die Modi erfolgen über Webapp.
- PCA9685 steuert zwei mechanische Servo-Wippen: Servo 1 wählt SA1 / neutral / SA2; Servo 2 wählt SA3 / neutral / SA4.
- Deutsche Stromabnehmer: SA1 + SA4 (15 kV AC). Polnische: SA2 + SA3 (3 kV DC). Keine Mischsystem-Kombination.
- Automatischer Wechsel bei Einzelbetrieb: SA1 ↔ SA4, SA2 ↔ SA3, nur nach Empfang einer geänderten Fahrtrichtung.
- Im Doppelbetrieb bleibt das zur Stromart gehörende Paar (SA1+SA4 oder SA2+SA3) beim Richtungswechsel oben.
- Wird die Richtung in Fahrt geändert, ist die SA-Umschaltung **bis Fahrstufe 0 aufzuschieben**. Erst den bisherigen SA senken, Neutralstellung abwarten, kurze Pause, dann den neuen SA heben. Sonderfall: DCC-Notstopp, Signalverlust und fehlerhafte Telegramme müssen in der Zustandslogik explizit behandelt werden.
- Im Handbetrieb keine automatische SA-Bewegung bei Richtungsänderung. Systemverriegelung bleibt aktiv.

## DCC-Failsafe und noch zu klärende Punkte
- Bei fehlenden/ungültigen DCC-Fahrbefehlen darf die Motorsteuerung nicht unkontrolliert weiterfahren; sichere Brems-/Abschaltstrategie vor Implementierung festlegen.
- Keine automatische SA-Fahrt bei unklarer Fahrtrichtung, Neustart oder unsicherem Servopositionszustand.
- Motorstrom und DCC-Zwischenkreisspannung beachten; BTS7960 am noch ungeschützten 23,6-V-DC-Zwischenkreis nicht freigegeben.
- Existierende WLAN-Lichtdecoder-Versionen bleiben im Archiv unverändert. Neue Version mit diesen Änderungen in eigenem Firmwareordner anlegen.

## Funktionen in Webapp
- Licht: richtungsabhängiges Weiß, Rot, Fernlicht, Rangierlicht, Führerraumbeleuchtung, individuelle Abschaltung, V1-Test.
- Sound: Fahrmotorgeräusch, Lüfter, Horn, Bremssoundtest und Sifa-Test, sobald Audio-Hardware implementiert ist.
- Pantografen: Einzel-SAs 1–4, zulässige Doppelpaare, alle senken, Stromsystemwahl und Automatikschalter.

**Dieses Dokument ersetzt die frühere Annahme, dass Zusatzfunktionen über DCC F-Tasten zu steuern seien.**
