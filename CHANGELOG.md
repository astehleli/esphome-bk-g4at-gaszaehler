# Changelog

## 1.0.0 – November 2026

Erste veröffentlichte Version.

- ESPHome-Component für den BK-G4AT (Abfrage, Telegramm-Auswertung, Tages-/Jahreswerte, Persistenz im Flash)
- Frame-Ende wird über das Längenfeld erkannt (`68 L L 68 … CS 16`, Gesamtlänge `L + 6`) statt über das erste `0x16`-Byte.
  **Behebt einen Fehler**, bei dem Zählerstände mit dem BCD-Byte `0x16` im Wert (z. B. 12160,000 bis 12169,999 m³) nicht mehr ausgelesen wurden
- Synchronisation auf das Startbyte `0x68`, Empfangspuffer wird vor jeder Abfrage geleert
- Prüfung von Rahmen, Stoppbyte und Prüfsumme; Warnungen im Log
- Warnung im Log, wenn der Zähler gar nicht antwortet
- Beispiel-YAML mit Energie-Umrechnung (Zustandszahl × Brennwert) und Home-Assistant-Package (Tag, Jahr, Heizperiode, Leistung, Durchfluss)
