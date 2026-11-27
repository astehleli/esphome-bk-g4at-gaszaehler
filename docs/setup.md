# Einrichtung

Diese Anleitung geht von einem ESPHome-Dashboard bzw. der ESPHome-CLI und einer laufenden Home-Assistant-Installation aus.

## 1. Component einbinden

**Variante A – lokal:** Kopiere den Ordner `components/bk_g4at_mbus/` in dein ESPHome-Konfigurationsverzeichnis, sodass die Struktur so aussieht:

```text
esphome/
├── gaszaehler.yaml
├── secrets.yaml
└── components/
    └── bk_g4at_mbus/
        ├── __init__.py
        ├── bk_g4at_mbus.h
        └── bk_g4at_mbus.cpp
```

```yaml
external_components:
  - source:
      type: local
      path: components
    components: [bk_g4at_mbus]
```

`path` ist relativ zur YAML-Datei. Liegen mehrere YAMLs im selben Ordner, nutzen alle denselben `components`-Ordner.

**Variante B – direkt aus GitHub:**

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/astehleli/esphome-bk-g4at-gaszaehler
      ref: main
    components: [bk_g4at_mbus]
```

## 2. Konfiguration

Nimm [`examples/gaszaehler.yaml`](../examples/gaszaehler.yaml) als Vorlage. Die wichtigsten Punkte:

**UART** (2400 Baud, 8 Datenbits, gerade Parität, 1 Stoppbit):

```yaml
uart:
  id: mbus_uart
  tx_pin: GPIO17
  rx_pin:
    number: GPIO16
    mode:
      input: true
      pullup: true
  baud_rate: 2400
  data_bits: 8
  parity: EVEN
  stop_bits: 1
```

Die Pins an deinen Aufbau anpassen, siehe [verdrahtung.md](verdrahtung.md).

**Zeitquelle** – wird für den Tages-/Jahreswechsel und den Zeitstempel gebraucht:

```yaml
time:
  - platform: sntp
    id: sntp_time
    timezone: Europe/Berlin
```

Mit Home Assistant als Zeitquelle (`platform: homeassistant`) geht es ebenso; `time_id` muss auf die jeweilige `id` zeigen.

**Component und Sensoren:** Die Sensoren sind `template`-Sensoren **ohne** `lambda`; die Component schreibt die Werte selbst hinein.

```yaml
bk_g4at_mbus:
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

### Jahresstart (`year_start_2026`)

Der Jahresverbrauch ist *Zählerstand − Zählerstand zum Jahresanfang*. Trage bei `year_start_2026` den Zählerstand (m³) zum 1. Januar ein, zum Beispiel aus der letzten Abrechnung oder Selbstablesung.

- Der Wert wird **nur einmal** übernommen, solange im ESP noch kein Jahresstart gespeichert ist. Spätere Änderungen in der YAML haben danach keine Wirkung.
- Am 1. Januar setzt die Component den Jahresstart automatisch auf den dann aktuellen Zählerstand, sofern der ESP an diesem Tag läuft und eine gültige Uhrzeit hat.
- Der Name der Option ist historisch (das Ausgangsprojekt startete 2026). Die Logik funktioniert auch für andere Jahre.

### Brennwert und Zustandszahl

Für die kWh-Umrechnung brauchst du zwei Werte von deiner Gasrechnung bzw. deinem Netzbetreiber. Sie werden in der Beispiel-YAML als einstellbare Zahlen (`number`) angelegt und lassen sich später in Home Assistant ändern, ohne neu zu flashen. Details: [funktion.md](funktion.md#energie-umrechnung) und [auswertung.md](auswertung.md).

## 3. Flashen und prüfen

Erster Flash per USB oder per Dashboard, danach OTA. Im Log (Level `DEBUG`) solltest du pro Abfrage sehen:

```text
[D][bk_g4at_mbus]: Poll gesendet
[D][bk_g4at_mbus]: Antwort empfangen: len=27
[D][bk_g4at_mbus]: RX HEX: 68 15 15 68 08 00 72 ...
```

Danach erscheinen die Entitäten im Gerät. `Gas Zaehlstand` sollte zum Zählerdisplay passen. Bei Problemen: [fehlersuche.md](fehlersuche.md).

## 4. In eine bestehende Konfiguration integrieren

Lege die Einträge in die bereits vorhandenen Abschnitte, ESPHome führt die Listen zusammen:

| Abschnitt | Was ergänzen |
|---|---|
| `uart:` | neuer Listeneintrag `mbus_uart` |
| `globals:` | `gas_last_vol`, `gas_energy_total` (neu anlegen, falls nicht vorhanden) |
| `number:` | `gas_brennwert`, `gas_zustandszahl` |
| `sensor:` | `gas_volume`, `gas_energy`, `gas_daily`, `gas_yearly` |
| `text_sensor:` | `last_update` |
| `external_components:` / `bk_g4at_mbus:` | Component und ihre Konfiguration |

`time_id` zeigt auf deine vorhandene Zeitquelle.

**Anzahl der UARTs:** Ein ESP32 hat drei Hardware-UARTs, und der Logger belegt standardmäßig einen davon. Hast du neben dem Gaszähler zwei weitere UART-Geräte, gib den Logger-UART frei:

```yaml
logger:
  baud_rate: 0   # keine serielle Log-Ausgabe, Logs weiter über API/OTA
```

Pins, die beim Booten eine Rolle spielen (Strapping-Pins), meidest du am besten. Wenn der ESP mit angeschlossenem Zähler nicht sauber startet, ziehe die Zähleradern zum Test ab.

## 5. Home Assistant

Lege das Package aus [`homeassistant/packages/gas_energie.yaml`](../homeassistant/packages/gas_energie.yaml) an und richte das Energie-Dashboard ein. Beides steht in [auswertung.md](auswertung.md).
