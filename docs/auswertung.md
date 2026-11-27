# Auswertung in Home Assistant

Alle Entitäten des ESP landen automatisch im Recorder von Home Assistant, also auch in einer angebundenen Datenbank wie Postgres. Du musst nichts extra schreiben. Für Verbrauchswerte pro Tag, Jahr und Heizperiode legst du Verbrauchszähler an, die auf dem Summenzähler `Gas Energie` aufsetzen.

## Package einbinden

Voraussetzung in der `configuration.yaml`:

```yaml
homeassistant:
  packages: !include_dir_named packages
```

Kopiere [`homeassistant/packages/gas_energie.yaml`](../homeassistant/packages/gas_energie.yaml) in den Ordner `packages/` und passe die Entity-IDs an (`sensor.gaszaehler_gas_energie` und `sensor.gaszaehler_gas_zaehlstand`). Die genauen IDs stehen unter *Entwicklerwerkzeuge → Zustände*. Danach Konfigurationsprüfung und Neustart.

Das Package legt an:

| Entität | Inhalt |
|---|---|
| Gas Energie Tag | kWh seit Mitternacht |
| Gas Energie Jahr | kWh seit 1. Januar |
| Gas Energie Heizperiode | kWh seit dem 1. September |
| Gas Leistung | momentane Gasleistung in kW (Anstieg der Energie über 10 Minuten) |
| Gas Durchfluss | momentaner Volumenstrom in m³/h (Anstieg des Zählerstands über 10 Minuten) |

Die beiden Ableitungssensoren zeigen erst einen Wert, wenn sich der Zählerstand mindestens zweimal geändert hat.

Ein Zähler per YAML ohne `unique_id` lässt sich in der Oberfläche nicht bearbeiten. Das Package setzt deshalb eine `unique_id`, damit du Name, Bereich und Symbol dort anpassen kannst.

## Erste Periode kalibrieren

Ein neuer Verbrauchszähler startet bei 0 und kennt den Verbrauch davor nicht. Du kannst ihn einmalig auf einen Wert setzen (*Entwicklerwerkzeuge → Aktionen*, YAML-Modus):

```yaml
action: utility_meter.calibrate
target:
  entity_id: sensor.gas_energie_jahr
data:
  value: "10200"
```

Die Entity-ID ist ein Beispiel, nimm die deines Zählers. Kalibrieren geht nur bei den Verbrauchszählern, nicht beim ESP-Sensor `Gas Energie`.

Beispiele:

- **Jahr:** Wert = (Zählerstand heute − Zählerstand zum 1. Januar) × Zustandszahl × mittlerer Brennwert.
- **Heizperiode:** Wert = (Zählerstand heute − Zählerstand zum 1. September) × Zustandszahl × mittlerer Brennwert. Kennst du den Stand vom 1. September nicht, kannst du den Zähler einfach bei 0 starten lassen. Die erste Heizperiode ist dann unvollständig.
- **Ab Messbeginn:** Wert = aktueller Stand von `Gas Energie`. Dann zählt der Zähler genau ab dem Zeitpunkt, ab dem der ESP misst.

### Heizperiode September–August

`cycle: yearly` lässt sich nicht auf den 1. September verschieben. Ein Offset darf höchstens 28 Tage betragen. Deshalb nutzt das Package den cron-Ausdruck:

```yaml
cron: "0 0 1 9 *"   # 00:00 Uhr am 1. September, jedes Jahr
```

Nach dem Zurücksetzen speichert ein Attribut den Wert der abgelaufenen Periode (`last_period`). Der Verlauf liegt außerdem im Recorder.

## Brennwert pflegen

Der Brennwert wird monatlich vom Netzbetreiber festgelegt und steht meist auf dessen Website in einer Monatstabelle (bei Gasnetzbetreibern unter „Netz", „Gas" oder „Abrechnung"). Die Zustandszahl steht auf der Gasrechnung.

In Home Assistant änderst du `Gas Brennwert` und `Gas Zustandszahl` über das jeweilige Eingabefeld, zum Beispiel auf einem Dashboard. Der ESP merkt sich die Werte; ein Neustart oder Flashen ist nicht nötig. Der Startwert (`initial_value`) in der YAML gilt nur, solange im ESP noch nichts gespeichert ist.

Eine monatliche Handeingabe reicht in der Praxis: Der Brennwert schwankt nur im Bereich weniger Zehntelprozent.

## Energie-Dashboard

*Einstellungen → Dashboards → Energie → Gasverbrauch → Gaszähler hinzufügen*

- **Gasverbrauch:** `Gas Energie` (kWh) wählen.
- **Kosten:** „Einen festen Preis verwenden" und den **Arbeitspreis in €/kWh** eintragen (zum Beispiel `0,0933` für 9,33 Cent). Vorsicht: Das Feld erwartet Euro, nicht Cent.
- Den m³-Sensor `Gas Zaehlstand` nicht zusätzlich eintragen, sonst wird derselbe Verbrauch doppelt gezählt.

Das Dashboard rechnet mit stündlichen Statistiken. Der aktuelle Wert kann deshalb kurz hinter den Live-Sensoren zurückliegen. Grundpreis und Netzentgelte kennt das Dashboard nicht; die Kosten fallen dadurch niedriger aus als auf der Rechnung.

## Auswertung in Grafana (Postgres)

Für Home Assistants Recorder auf Postgres liegen die stündlichen Statistiken in der Tabelle `statistics`. Der Tagesverbrauch lässt sich aus der Differenz der Summe bilden. Die Abfrage ist ein Ansatz und **nicht gegen jedes Schema getestet**; die Entity-ID anpassen:

```sql
SELECT day AS time,
       sum_end - lag(sum_end) OVER (ORDER BY day) AS kwh
FROM (
  SELECT date_trunc('day', to_timestamp(s.start_ts) AT TIME ZONE 'Europe/Berlin') AS day,
         max(s.sum) AS sum_end
  FROM statistics s
  JOIN statistics_meta m ON m.id = s.metadata_id
  WHERE m.statistic_id = 'sensor.gaszaehler_gas_energie'
  GROUP BY 1
) d
ORDER BY 1;
```

Der erste Tag der Auswertung bleibt leer, weil der Vortag fehlt. Für Jahres- oder Heizperiodenwerte fasst du die Tageswerte zusammen oder nutzt direkt den Verlauf der Verbrauchszähler.
