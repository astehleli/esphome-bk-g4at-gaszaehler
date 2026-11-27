# ESPHome: Honeywell/Elster BK-G4AT Gaszähler

[English summary](README.en.md)

ESPHome-Component, die den Zählerstand eines **Honeywell BK-G4AT** (Elster, „ENCODER") direkt über die UART-Schnittstelle des Zählers ausliest und in **Home Assistant** bereitstellt – ohne MQTT-Broker und ohne M-Bus-Pegelwandler.

Das Projekt ist aus [BennoB666/BK-G4AT2MQTT](https://github.com/BennoB666/BK-G4AT2MQTT) (ESP32-C3 + PlatformIO + MQTT) entstanden und für ESPHome neu umgesetzt.

## Was es kann

- Zählerstand in m³ (Auflösung 0,001 m³) per M-Bus-Telegramm abfragen
- Tages- und Jahresverbrauch in m³ (Start-Werte bleiben nach Neustart/OTA erhalten)
- Zeitstempel der letzten erfolgreichen Abfrage
- Telegramm-Prüfung (Längenfeld, Stoppbyte, Prüfsumme); fehlerhafte Telegramme werden verworfen
- Umrechnung in **kWh** über Zustandszahl und Brennwert (in der Beispiel-YAML, in Home Assistant einstellbar)
- Auswertung in Home Assistant: Energie pro Tag, Kalenderjahr und **Heizperiode September–August**, Gasleistung, Energie-Dashboard

## Getestet mit

| Komponente | Version / Typ |
|---|---|
| Zähler | Honeywell BK-G4AT (Elster), Baujahr 2019 |
| ESP | Olimex ESP32-PoE (klassischer ESP32), Framework `arduino` |
| ESPHome | 2026.9.1 (Betrieb); Konfigurationsschema und Code-Generierung zusätzlich mit 2026.11.1 geprüft |
| Home Assistant | 2026.11 |

**Nicht getestet:** andere Zählertypen, ESP32-C3/S2/S3, Framework `esp-idf`. Rückmeldungen sind willkommen.

## Schnellstart

1. Zähler anschließen → [docs/verdrahtung.md](docs/verdrahtung.md)
2. Ordner `components/bk_g4at_mbus/` neben deine ESPHome-YAML legen (oder per `git`-Quelle einbinden)
3. [`examples/gaszaehler.yaml`](examples/gaszaehler.yaml) als Vorlage nehmen, Pins, Brennwert und Zustandszahl anpassen
4. Flashen, Log prüfen: `Antwort empfangen: len=27`
5. In Home Assistant das Package [`homeassistant/packages/gas_energie.yaml`](homeassistant/packages/gas_energie.yaml) einbinden → [docs/auswertung.md](docs/auswertung.md)

Ausführlich: [docs/setup.md](docs/setup.md)

## Konfiguration der Component

```yaml
bk_g4at_mbus:
  id: mbus_reader
  uart_id: mbus_uart
  time_id: sntp_time
  volume_sensor: gas_volume
  daily_sensor: gas_daily
  yearly_sensor: gas_yearly
  last_update_text_sensor: last_update
  year_start_2026: 11121.000
  poll_interval: 60s
  response_timeout: 500ms
```

| Option | Pflicht | Standard | Beschreibung |
|---|---|---|---|
| `uart_id` | ja | – | UART-Bus zum Zähler (2400 Baud, 8E1) |
| `time_id` | ja | – | Zeitquelle (`sntp` oder `homeassistant`), nötig für Tages-/Jahreswechsel und Zeitstempel |
| `volume_sensor` | nein | – | Template-Sensor für den Zählerstand (m³) |
| `daily_sensor` | nein | – | Template-Sensor für den Tagesverbrauch (m³) |
| `yearly_sensor` | nein | – | Template-Sensor für den Jahresverbrauch (m³) |
| `last_update_text_sensor` | nein | – | Template-Text-Sensor für den Zeitstempel |
| `year_start_2026` | nein | `0.0` | Zählerstand (m³) zum Jahresanfang; wird **einmalig** übernommen, solange im ESP noch kein Jahresstart gespeichert ist (Name historisch) |
| `poll_interval` | nein | `60s` | Abfrageintervall |
| `response_timeout` | nein | `500ms` | Wartezeit auf die Antwort des Zählers |

Die Sensoren müssen als `platform: template` ohne eigene `lambda` angelegt werden (siehe Beispiel); die Component veröffentlicht die Werte selbst.

## Entitäten (Beispiel-YAML)

| Entität | Einheit | Bedeutung |
|---|---|---|
| Gas Zaehlstand | m³ | Zählerstand, `device_class: gas`, `total_increasing` |
| Gas Tagesverbrauch | m³ | Verbrauch seit dem ersten Telegramm des Tages |
| Gas Jahresverbrauch | m³ | Verbrauch seit Jahresanfang |
| Gas Letzte Aktualisierung | Text | Zeitstempel des letzten gültigen Telegramms |
| Gas Energie | kWh | aufsummierte Energie seit dem ersten Start, `total_increasing` |
| Gas Brennwert | kWh/m³ | einstellbar (Netzbetreiber) |
| Gas Zustandszahl | – | einstellbar (Gasrechnung) |

## Dokumentation

- [docs/setup.md](docs/setup.md) – Einrichtung Schritt für Schritt, auch in eine bestehende Konfiguration
- [docs/verdrahtung.md](docs/verdrahtung.md) – Anschluss und Pins
- [docs/funktion.md](docs/funktion.md) – Funktionsweise der Component und der Energie-Umrechnung
- [docs/protokoll.md](docs/protokoll.md) – Telegrammaufbau mit Beispiel, Hinweise zu einem Frame-Ende-Fehler
- [docs/auswertung.md](docs/auswertung.md) – Home Assistant: Zähler, Heizperiode, Energie-Dashboard, Grafana
- [docs/fehlersuche.md](docs/fehlersuche.md) – Log-Meldungen und typische Ursachen

## Hinweise und Einschränkungen

- **Nur zur Information.** Die Werte ersetzen weder die Ablesung am Zähler noch die Abrechnung des Versorgers.
- Prüfe, ob der Anschluss an die Schnittstelle deines Zählers bei deinem Messstellenbetreiber zulässig ist. Plomben und versiegelte Teile nicht öffnen.
- Tages- und Jahreswechsel funktionieren nur, wenn der ESP zu diesem Zeitpunkt läuft und eine gültige Uhrzeit hat.
- Die Prüfung nach fehlerhaften Telegrammen und die Plausibilitätsgrenze der Energie-Umrechnung sind bewusst einfach gehalten, siehe [docs/funktion.md](docs/funktion.md).

## Danksagung

- [BennoB666/BK-G4AT2MQTT](https://github.com/BennoB666/BK-G4AT2MQTT) – Ausgangsprojekt (Verdrahtung, Abfrage- und Auswertelogik)

## Lizenz

[GNU General Public License v3.0](LICENSE), wie das Ausgangsprojekt.
