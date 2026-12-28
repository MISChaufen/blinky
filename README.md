# blinky

Blinkenlights für [MISChaufen](https://mischaufen.de): Laufschrift und Pixelbilder
auf einer WS2812-LED-Wand, angesteuert von einem ESP32 über einen einzigen GPIO.

- Texte mit Umlauten, einfarbig oder als Regenbogen
- Bilder, als Zeichenraster direkt im Quelltext gemalt
- Funkelnde Sterne im Hintergrund, abschaltbar
- Bis zu 4000 LEDs, Signal aus der RMT-Hardware (kein Bitbanging)
- Einstellbare Helligkeit und geschätzte Stromgrenze
- Keine zusätzlichen Bibliotheken

## Hardware

- Klassischer ESP32, z. B. D1 Mini ESP32
- 6 WS2812-Module mit 22 × 22 LEDs (132 × 22 = 2904 LEDs), hintereinander verkettet
- Datenleitung an **GPIO 33**, mit 470 Ω in Reihe
- Externes 5-V-Netzteil mit passender Sicherung, 5 V und Masse an jedem Modul,
  gemeinsame Masse mit dem ESP32. Die Module nicht über ESP32 oder USB versorgen.
- Empfohlen: 5-V-Pegelwandler (z. B. 74AHCT125) in der Datenleitung

**Vor dem Einschalten `MAX_CURRENT_MA` in `config.h` an das Netzteil anpassen.**
Die Stromgrenze beruht auf einer Schätzung und ersetzt keine Sicherung.

## Bauen und flashen

Mit [arduino-cli](https://arduino.github.io/arduino-cli/) und dem ESP32-Core
von Espressif (getestet mit 3.3.5):

```bash
arduino-cli core install esp32:esp32
arduino-cli compile -u -b esp32:esp32:d1_mini32:UploadSpeed=460800 -p /dev/ttyUSB0 08_D1Mini_1GPIO
```

In der Arduino-IDE: Board **WEMOS D1 MINI ESP32** wählen.

## Anpassen

| Was | Wo |
|---|---|
| Texte, Bilder, Reihenfolge | `content.h` |
| Helligkeit, Stromgrenze, Pin, Anzahl und Verdrahtung der Module | `config.h` |
| Sterne: Anzahl (`0` = aus), Helligkeit, Abstand | `STARS`, `STAR_LEVEL`, `STAR_GAP` in `config.h` |

Im seriellen Monitor (115200 Baud) setzt `b 30` die Helligkeit bis zum Neustart,
`?` zeigt den Status.

## Bildrate

Eine einzelne Datenleitung begrenzt die Bildrate, nicht der ESP32:

| `FAST_SIGNAL` in `config.h` | 2904 LEDs | 4000 LEDs |
|---|---|---|
| `true` (Standard, für WS2812B-V5) | ca. 15 Bilder/s | ca. 11 Bilder/s |
| `false` (Zeiten aus dem alten Datenblatt) | ca. 11 Bilder/s | ca. 8 Bilder/s |

Bei Flackern oder falschen Farben `false` einstellen.

## Test am PC

```bash
cd 08_D1Mini_1GPIO
g++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined test/host_test.cpp -o /tmp/t && /tmp/t
```
