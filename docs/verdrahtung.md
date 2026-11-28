# Verdrahtung

Der BK-G4AT hat eine **vierpolige Schnittstelle mit TTL-Pegel**. Ein M-Bus-Pegelwandler wird nicht benötigt. Am Zähler sind die Anschlüsse als **+3,3 V (oder 5 V), TX, RX und GND** beschriftet.

> Prüfe, ob der Anschluss an diese Schnittstelle bei deinem Messstellenbetreiber zulässig ist, und öffne keine plombierten Teile. Ein Bild mit einer Beispielverdrahtung gibt es unter https://github.com/BennoB666/BK-G4AT2MQTT

## Anschluss

TX und RX werden **gekreuzt**: Der Sender des einen Geräts geht an den Empfänger des anderen.

| Zähler | ESP | Aderfarbe im getesteten Aufbau |
|---|---|---|
| +3,3 V | 3,3 V | rot |
| GND | GND | schwarz |
| TX (sendet) | **RX**-Pin des ESP | orange |
| RX (empfängt) | **TX**-Pin des ESP | gelb |

Die Aderfarben gelten für das verwendete Kabel; maßgeblich ist die Beschriftung am Zähler.

**Versorgung:** Getestet wurde mit **3,3 V**. Die GPIOs eines ESP32 sind nicht 5-V-tolerant. Versorgst du den Zähler mit 5 V, miss vorher den Pegel auf der TX-Leitung des Zählers und lege ihn nicht ungeprüft an einen GPIO.

## Pins

Die Pins sind frei wählbar (der UART wird über die GPIO-Matrix geführt).

| Aufbau | ESP TX | ESP RX | Anmerkung |
|---|---|---|---|
| Olimex ESP32-PoE (UEXT-Stecker) – im Betrieb getestet | GPIO5 | GPIO14 | GPIO5 ist ein Strapping-Pin, GPIO14 liefert beim Booten ein PWM-Signal |
| Generischer ESP32 (Beispiel-YAML) | GPIO17 | GPIO16 | übliche Pins von UART2; nicht mit diesem Zähler getestet |

Bei Boards mit PSRAM (zum Beispiel WROVER) sind GPIO16/17 durch den PSRAM belegt.

## Pull-up

In der Beispiel-YAML ist am RX-Pin der interne Pull-up aktiviert (`pullup: true`). Im getesteten Aufbau lief der Zähler auch **ohne** externen Widerstand.

## Aufbau prüfen

1. **Versorgung:** Zwischen der +3,3-V- und der GND-Ader am Zähler müssen etwa 3,3 V anliegen.
2. **Ruhepegel:** Die TX-Ader des Zählers liegt im Ruhezustand nahe 3,3 V, wenn der Zähler versorgt ist und seinen Ausgang selbst treibt. Liegt sie dauerhaft bei etwa 0 V, ist die Versorgung oder die Masse nicht in Ordnung.
3. **Loopback-Test des ESP:** Zähler abklemmen und TX mit RX am ESP verbinden. Mit aktiviertem UART-Debug (`debug: direction: RX`) muss bei jedem Poll der gesendete Frame `10:5B:00:5B:16` im Log erscheinen. Dann sind Pins und UART in Ordnung, und der Fehler liegt auf der Leitung zum Zähler.
4. **TX/RX tauschen:** Kommt vom Zähler nichts an, vertausche testweise die beiden Datenadern bzw. die Pins in der YAML.

Wenn nach dem Neuverkabeln plötzlich alles funktioniert, war meist ein Kontaktproblem die Ursache. Nutze für den Dauerbetrieb Löt-, Crimp- oder Schraubverbindungen statt loser Steckkontakte und sichere die Adern gegen Zug.
