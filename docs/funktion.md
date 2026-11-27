# Funktionsweise

## Ablauf pro Abfrage

Die Component arbeitet in der `loop()` des ESP als kleine Zustandsmaschine mit den Zuständen `IDLE` und `WAITING`.

1. **Poll auslösen.** Ist das `poll_interval` abgelaufen, leert die Component den UART-Empfangspuffer und sendet den 5-Byte-Frame `10 5B 00 5B 16` (REQ_UD2, Primäradresse 0).
2. **Antwort sammeln.** Bytes werden erst ab dem Startbyte `0x68` gespeichert; Reste eines früheren Telegramms werden verworfen. Das Telegramm ist vollständig, sobald `L + 6` Bytes vorliegen, wobei `L` das Längenfeld (Byte 1) ist.
3. **Timeout.** Kommt innerhalb von `response_timeout` nichts oder nur ein Teil an, wird das Ergebnis ausgewertet bzw. `Keine Antwort vom Zaehler (0 Bytes)` geloggt.
4. **Prüfen.** Die Component kontrolliert Startbytes, Längenfeld (zweimal identisch), Gesamtlänge, Stoppbyte `0x16` und die Prüfsumme. Fehlerhafte Telegramme werden verworfen und im Log gemeldet; die Sensoren behalten ihren letzten Wert.
5. **Auswerten.** Im Telegramm wird die Folge `0C 13` gesucht. `0C` ist ein 8-stelliger BCD-Wert, `13` bedeutet Volumen in 0,001 m³. Die folgenden vier Bytes sind der Zählerstand, niederwertigstes Byte zuerst.
6. **Veröffentlichen.** Zählerstand, Tages- und Jahresverbrauch sowie der Zeitstempel werden an die Sensoren geschickt.

Der Aufbau des Telegramms steht in [protokoll.md](protokoll.md).

## Tages- und Jahresverbrauch

Die Component speichert im Flash (NVS) vier Werte: Zählerstand zum Tagesstart, Zählerstand zum Jahresstart, den zuletzt gesehenen Tag und das zuletzt gesehene Jahr.

- **Tageswechsel:** Beim ersten gültigen Telegramm an einem neuen Kalendertag wird der aktuelle Zählerstand als Tagesstart gespeichert. Der Tagesverbrauch ist *Zählerstand − Tagesstart*. Er ist also der Verbrauch seit dem ersten Telegramm des Tages, nicht exakt seit 00:00 Uhr (Abweichung höchstens ein Poll-Intervall).
- **Jahreswechsel:** Beim ersten Telegramm am 1. Januar wird der Jahresstart gesetzt. Ist noch kein Jahresstart gespeichert, nutzt die Component den Wert aus `year_start_2026`.
- **Schreibzyklen:** Der Flash wird nur beim Tages- und Jahreswechsel beschrieben, also einmal pro Tag.

Voraussetzung ist eine **gültige Uhrzeit**. Ist sie nicht synchron, bleibt der Zeitstempel-Sensor bei `Zeit nicht synchron`, und der Tages-/Jahreswechsel wird auf das nächste Telegramm mit gültiger Zeit verschoben. War der ESP am gesamten 1. Januar aus, wird der Jahresstart dieses Jahres nicht automatisch gesetzt.

## Energie-Umrechnung

Die Umrechnung liegt bewusst **nicht in der Component**, sondern in der Beispiel-YAML, damit Brennwert und Zustandszahl zur Laufzeit in Home Assistant geändert werden können.

Gasabrechnungen rechnen so:

**kWh = m³ × Zustandszahl × Brennwert**

- Die **Zustandszahl** berücksichtigt Druck und Temperatur und ist für deine Abnahmestelle konstant (sie hängt unter anderem von der Höhenlage ab). Du findest sie auf der Gasrechnung.
- Der **Brennwert** (kWh/m³) legt der Netzbetreiber monatlich fest. Er schwankt nur leicht.

Der Sensor `Gas Energie` summiert nicht „Zählerstand × Faktor", sondern **bei jedem neuen Zählerstand den Zuwachs** seit dem vorherigen Wert multipliziert mit dem aktuell eingestellten Faktor:

```text
Energie += (Zählerstand_neu − Zählerstand_alt) × Zustandszahl × Brennwert
```

Vorteil: Ändert sich der Brennwert, ändert sich nicht rückwirkend die gesamte bisherige Energie. Jeder Zuwachs wird mit dem Brennwert gerechnet, der zu diesem Zeitpunkt galt. Das ergibt über das Jahr näherungsweise den mengengewichteten Mittelwert, wie ihn Abrechnungen verwenden.

Eigenschaften der Umsetzung:

- Der Startpunkt (`gas_last_vol`) und die Summe (`gas_energy_total`) liegen in `globals` mit `restore_value: true` und überleben Neustarts.
- Der erste empfangene Zählerstand dient nur als Startpunkt, `Gas Energie` beginnt bei 0.
- **Plausibilitätsgrenze:** Zuwächse ≥ 20 m³ auf einmal (zum Beispiel nach einem längeren Ausfall) werden nicht aufsummiert, damit ein fehlerhafter Wert die Summe nicht verfälscht. Passt dir die Grenze nicht, ändere `delta < 20.0` in der Lambda. Nach einem längeren Ausfall kannst du den fehlenden Verbrauch nachtragen, indem du die Grenze vor dem Wiederanlauf heraufsetzt.
- `Gas Energie` ist ein Summenzähler (`total_increasing`) und die Grundlage für Tages-, Jahres- und Heizperiodenwerte in Home Assistant ([auswertung.md](auswertung.md)).

## Grenzen

- Die Telegramm-Auswertung kennt nur das Volumenfeld `0C 13`. Andere Datensätze des Zählers werden nicht gelesen.
- Es wird immer die Primäradresse 0 abgefragt.
- Fehlerhafte Telegramme werden verworfen, nicht wiederholt; der nächste Versuch kommt nach dem nächsten Poll-Intervall.
