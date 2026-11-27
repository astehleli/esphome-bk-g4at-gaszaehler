# ESPHome: Honeywell/Elster BK-G4AT gas meter

[Deutsche Dokumentation](README.md)

An ESPHome external component that reads the counter of a **Honeywell BK-G4AT** (Elster "ENCODER") gas meter directly over the meter's UART interface and exposes it in **Home Assistant** – no MQTT broker and no M-Bus level shifter.

It is a rewrite for ESPHome of [BennoB666/BK-G4AT2MQTT](https://github.com/BennoB666/BK-G4AT2MQTT) (ESP32-C3, PlatformIO, MQTT).

## Features

- Meter reading in m³ (0.001 m³ resolution) via an M-Bus telegram
- Daily and yearly consumption in m³ (start values survive reboots and OTA updates)
- Frame validation (length field, stop byte, checksum)
- Conversion to kWh (condition number × calorific value, adjustable in Home Assistant)
- Home Assistant helpers: energy per day, calendar year and heating season (September–August), gas power, energy dashboard

## Tested with

Honeywell BK-G4AT (2019), Olimex ESP32-PoE (classic ESP32, `arduino` framework), ESPHome 2026.9.1 in operation (config schema and code generation also checked with 2026.11.1). Other meters, other ESP32 variants and the `esp-idf` framework are untested.

## Quick start

1. Wire the meter (4 wires: 3.3 V, GND, TX, RX; cross TX/RX) – see [docs/verdrahtung.md](docs/verdrahtung.md) (German)
2. Copy `components/bk_g4at_mbus/` next to your ESPHome YAML, or reference this repository as an `external_components` git source
3. Start from [`examples/gaszaehler.yaml`](examples/gaszaehler.yaml) (UART 2400 baud, 8E1) and adjust pins, calorific value and condition number
4. Flash and check the log for `Antwort empfangen: len=27`
5. Optionally add [`homeassistant/packages/gas_energie.yaml`](homeassistant/packages/gas_energie.yaml)

The documentation in `docs/` is in German.

## Disclaimer

For information only; the values do not replace the meter reading or your utility bill. Check that connecting to the meter interface is permitted by your metering operator and do not open sealed parts. Use at your own risk.

## License

GPL-3.0, like the original project – see [LICENSE](LICENSE).
