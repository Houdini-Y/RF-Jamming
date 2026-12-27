![Platform](https://img.shields.io/badge/platform-ESP32-blue)
![Framework](https://img.shields.io/badge/framework-Arduino-teal)
![License](https://img.shields.io/badge/license-MIT-green)
![Status](https://img.shields.io/badge/status-educational-orange)

> **Educational RF prototype**
> The project is meant for testing and learning about RF technologies and communication protocols.

---

## Overview

An ESP32-based dual-transceiver 2.4 GHz RF , open-source BLE and Bluetooth jammer using two **NRF24L01+** modules on independent SPI buses (**HSPI** and **VSPI**). The firmware places both radios in constant-carrier mode with proper PLL dwell timing across the 2.402–2.480 GHz band.

---

## Hardware Requirements

| Component                                |   Qty | Notes                                            |
| ---------------------------------------- | ----: | ------------------------------------------------ |
| ESP32 DevKit (ESP-32S 30-pin, CP2102)    |     1 | 3.3 V logic, onboard AMS1117 regulator           |
| NRF24L01+ / E01-2G4M27D                  |     2 | Standard PCB antenna (0 dBm) or PA+LNA (+20 dBm) |
| TP4056 charging module (with protection) |     1 | USB-C input, DW01/FS8205                         |
| 18650 Li-ion cell + battery holder       |     1 | 3.7 V nominal, 4.2 V max                         |
| MT3608 DC-DC boost module                |     1 | Input 2–24 V, output set to **5.00 V**           |
| Rocker / slide switch (latching SPST)    |     1 | Main ON/OFF                                      |
| 10 µF electrolytic capacitor             |     2 | One across each NRF24 VCC/GND                    |
| Female headers 2.54 mm                   | 1 set | ESP32 + radios                                   |
| Vero board 9×14.5 cm                     |     1 | Main prototype assembly                          |

---
## Pinout

![[Pasted image 20261227015507.png]]
### Left NRF24 — HSPI bus

| NRF24 | ESP32         |
| ----- | ------------- |
| VCC   | 3V3           |
| GND   | GND           |
| CE    | GPIO 16       |
| CSN   | GPIO 15       |
| SCK   | GPIO 14       |
| MOSI  | GPIO 13       |
| MISO  | GPIO 12       |
| IRQ   | not connected |

### Right NRF24 — VSPI bus

| NRF24 | ESP32         |
| ----- | ------------- |
| VCC   | 3V3           |
| GND   | GND           |
| CE    | GPIO 22       |
| CSN   | GPIO 21       |
| SCK   | GPIO 18       |
| MOSI  | GPIO 23       |
| MISO  | GPIO 19       |
| IRQ   | not connected |

##  Power Wiring

| From | To |
|---|---|
| 18650 `+` | TP4056 `B+` |
| 18650 `−` | TP4056 `B−` |
| TP4056 `OUT+` | Rocker switch pin 1 |
| Rocker switch pin 2 | MT3608 `IN+` |
| TP4056 `OUT−` | MT3608 `IN−` |
| MT3608 `OUT+` (5.00 V) | ESP32 `VIN` |
| MT3608 `OUT−` | ESP32 `GND` |
| ESP32 `3V3` | Both NRF24 `VCC` |
| ESP32 `GND` | Both NRF24 `GND` |

---
## License

This project is provided for **educational purposes only** and must not be used to interfere with communications networks.