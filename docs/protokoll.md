# Telegramm und Protokoll

Der Zähler spricht M-Bus-Telegramme über eine UART-Schnittstelle: **2400 Baud, 8 Datenbits, gerade Parität (E), 1 Stoppbit**.

## Anfrage

Die Component sendet eine kurze Anfrage (`REQ_UD2`) an die Primäradresse 0:

```text
10 5B 00 5B 16
│  │  │  │  └─ Stopp
│  │  │  └──── Prüfsumme (C + A)
│  │  └─────── Adresse A = 0
│  └────────── Steuerfeld C = 0x5B (REQ_UD2)
└───────────── Start (kurzer Frame)
```

Ein vorangestelltes `SND_NKE` (Linkreset) wird nicht gesendet.

## Antwort (Long Frame)

Beispiel aus einem echten Telegramm, Zählerstand 12079,511 m³ (27 Bytes):

```text
68 15 15 68 08 00 72 42 99 00 39 93 15 81 03 03 00 00 00 0C 13 11 95 07 12 9B 16
```

| Bytes | Wert | Bedeutung |
|---|---|---|
| `68` | | Start |
| `15 15` | 21 | Länge `L` (zweimal), Anzahl Bytes von `C` bis zum letzten Datenbyte |
| `68` | | Start |
| `08` | | C-Feld (RSP_UD, Antwort) |
| `00` | | Adresse 0 |
| `72` | | CI-Feld: Daten mit variabler Struktur, niederwertigstes Byte zuerst |
| `42 99 00 39` | 39009942 | Identnummer (BCD, rückwärts); entspricht der Seriennummer auf dem Typenschild |
| `93 15` | `ELS` | Herstellerkennung (Elster) |
| `81` | | Version |
| `03` | | Medium: Gas |
| `03` | | Zugriffszähler (zählt bei jedem Telegramm hoch) |
| `00` | | Status |
| `00 00` | | Signatur |
| `0C` | | DIF: 8-stellig BCD, aktueller Wert |
| `13` | | VIF: Volumen in 0,001 m³ |
| `11 95 07 12` | 12079511 | Zählerstand als BCD, niederwertigstes Byte zuerst → **12079,511 m³** |
| `9B` | | Prüfsumme |
| `16` | | Stopp |

**Prüfsumme:** Summe aller Bytes vom C-Feld bis zum letzten Datenbyte, modulo 256. Im Beispiel ergibt die Summe `0x9B`.

**Gesamtlänge:** `L + 6` Bytes: 4 Bytes vor dem C-Feld (`68 L L 68`) sowie Prüfsumme und Stopp.

## Falle: `0x16` kann im Zählerstand stecken

Das Stoppbyte `0x16` kann auch als Teil des BCD-Zählerstands auftreten, nämlich immer dann, wenn eines der vier Datenbytes das Ziffernpaar „16" enthält. Beispiel: Beim Stand 12165,849 m³ lauten die Bytes `49 58 16 12`.

Eine frühere Version der Component hielt das erste `0x16` für das Telegrammende, brach mitten im Zählerstand ab und meldete danach „Volumenfeld nicht gefunden". Der Rest des Telegramms landete im Puffer der nächsten Abfrage. Betroffen waren zum Beispiel alle Stände von 12160,000 bis 12169,999 m³ (und entsprechend 13160 bis 13169,999 usw.), dazu vereinzelt kurze Bereiche bei den niederwertigen Ziffernpaaren.

Die aktuelle Version erkennt das Ende über das Längenfeld (`L + 6`) und synchronisiert auf das Startbyte `0x68`. Wenn du eigenen Code für M-Bus-Telegramme schreibst: Verlasse dich nicht auf das Stoppbyte allein.
