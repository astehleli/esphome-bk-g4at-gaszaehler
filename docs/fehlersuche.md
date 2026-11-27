# Fehlersuche

Setze das Log-Level auf `DEBUG` (Standard). Zum Mitlesen der Rohdaten kannst du im UART-Block zusätzlich einschalten:

```yaml
uart:
  # ...
  debug:
    direction: RX
    dummy_receiver: false
```

## Log-Meldungen

| Meldung | Bedeutung und Ursache |
|---|---|
| `Poll gesendet`, danach `Keine Antwort vom Zaehler (0 Bytes)` | Der Zähler schweigt. Versorgung (3,3 V) am Zähler messen, GND prüfen, TX/RX vertauschen, Kontakte prüfen. Loopback-Test, siehe [verdrahtung.md](verdrahtung.md) |
| `Antwort empfangen: len=4`, `RX HEX: 00 00 00 00` (oder ähnlich kurz) | Die RX-Leitung hängt auf Low bzw. liefert Müll. Typisch bei fehlender Versorgung oder Masse des Zählers oder bei einem Wackelkontakt |
| `Kein gueltiger Long Frame` | Die ersten Bytes passen nicht zu `68 L L 68`. Störung oder falsche Baudrate/Parität |
| `Frame unvollstaendig oder Stoppbyte fehlt` | Das Telegramm kam nicht vollständig innerhalb des Timeouts. Den Wert für `response_timeout` erhöhen, Leitung prüfen |
| `Pruefsumme falsch` | Ein Byte wurde verfälscht. Einzelne Meldungen sind unkritisch (nächster Poll korrigiert), gehäuft deuten sie auf Leitungs- oder Kontaktprobleme hin |
| `Volumenfeld (0C 13 ....) nicht gefunden` | Das Telegramm ist gültig, enthält aber kein Volumenfeld in der erwarteten Form. Anderer Zählertyp? Poste die Zeile `RX HEX` in einem Issue |

## Weitere Fälle

**Sensoren bleiben `unbekannt`.** Es wurde noch kein gültiges Telegramm empfangen. Log prüfen (siehe oben).

**`Gas Letzte Aktualisierung` zeigt `Zeit nicht synchron`.** Die Zeitquelle ist noch nicht synchronisiert, meist nur in den ersten Sekunden nach dem Start. Tages- und Jahreswechsel warten auf die Uhrzeit.

**`Gas Energie` steht bei 0.** Der Wert wächst erst, wenn der Zählerstand nach dem ersten Telegramm steigt. Bei geringem oder keinem Gasverbrauch dauert das.

**Nach einem Ausfall fehlt Verbrauch in `Gas Energie`.** Zuwächse ab 20 m³ werden nicht aufsummiert (Plausibilitätsgrenze, siehe [funktion.md](funktion.md#energie-umrechnung)). Setze `delta < 20.0` in der Lambda vor dem Wiederanlauf herauf.

**Der Zählerstand bleibt auf einem Wert hängen, obwohl Gas verbraucht wird.** Prüfe, ob das Display am Zähler weiterläuft, und vergleiche die Zeilen `RX HEX` im Log (der Zugriffszähler im Telegramm muss bei jedem Poll hochzählen).

**Mehr als zwei UARTs.** Ein ESP32 hat drei Hardware-UARTs; der Logger belegt standardmäßig einen. Setze bei Bedarf `logger: baud_rate: 0`.

**Der ESP startet mit angeschlossenem Zähler nicht sauber.** Kann an Strapping-Pins oder an Pins mit Signal beim Booten liegen. Zähleradern zum Testen abziehen und andere Pins wählen.

## Fehler melden

Für ein Issue sind hilfreich:

- Zählertyp (Typenschild) und ESP-Board
- ESPHome-Version
- Die Log-Zeilen von `Poll gesendet` bis zur Fehlermeldung, inklusive `RX HEX`
- Eine kurze Beschreibung der Verdrahtung (ohne Zugangsdaten)
