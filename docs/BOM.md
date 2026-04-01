# Bill of Materials (BOM)

## BatDisulfator Pro — Complete Component List

**Version:** 2.0.0 (Switching PSU Edition)  
**Last Updated:** 2026-04-01

---

## Main Control Board

| Ref | Component | Value/Part | Package | Qty | Notes |
|-----|-----------|------------|---------|-----|-------|
| U1 | MCU | STM32F103C8T6 | LQFP-48 or Blue Pill module | 1 | 72MHz, 64KB Flash |
| U2 | LCD Display | LCD 1602 + PCF8574 I2C backpack | Module | 1 | I2C addr 0x27 |
| U3 | Current sensor | ACS712ELCTR-30A | SOP-8 | 1 | 66mV/A, ±30A |
| U4 | Gate driver | IR2104 | DIP-8 or SO-8 | 1 | High/low side |
| U5 | PWM controller | TL494CN | DIP-16 | 1 | Oscillator + comparator |
| Q1 | Power MOSFET | 60N60 (IRFP60N60K) | TO-247 | 1 | 600V, 60A, heat-sinked |
| D1 | Fast recovery diode | UF4007 | DO-41 | 1 | 1A, 1000V, fast |
| D2 | Schottky diode | MBR20100 | TO-220 | 1 | 20A, 100V, anti-kickback |
| D3-D6 | Zener diodes | 15V, 1W | DO-41 | 4 | Gate voltage clamp |
| L1 | Inductor | 470µH, 10A | Toroidal | 1 | Low-EMI, toroidal core |
| R1 | Shunt resistor | 0.01Ω, 5W | TO-263 | 1 | Current sense |

---

## Power Supply Section

| Ref | Component | Value/Part | Qty | Notes |
|-----|-----------|------------|-----|-------|
| PSU1 | Switching PSU | Mean Well RSP-500-15 | 1 | 15V DC / 33A, adjustable to 50A |
| — | Alternative PSU | Mean Well SE-600-15 | 1 | Alternative: 600W, 40A |
| — | Alternative PSU | Generic 12-15V/50A SMPS | 1 | Any UL/CE-listed unit |
| F1 | Fuse, main input | 20A slow-blow 250V | 1 | Input protection |
| F2 | Fuse, battery | 30A slow-blow | 1 | Battery output protection |
| TVS1-2 | TVS diode | SMBJ18A | 2 | Surge suppression, 18V |
| C1 | Capacitor, electrolytic | 2200µF / 25V | 1 | Output smoothing |
| C2 | Capacitor, ceramic | 100nF / 50V | 4 | Decoupling |
| C3 | Snubber capacitor | 10nF / 1kV | 1 | MOSFET drain snubber |
| R_snub | Snubber resistor | 10Ω, 2W | 1 | MOSFET snubber |

---

## Sensing Circuits

| Ref | Component | Value/Part | Qty | Notes |
|-----|-----------|------------|-----|-------|
| R2 | Voltage divider, upper | 20kΩ, 1%, 0.25W | 1 | Battery voltage sense |
| R3 | Voltage divider, lower | 10kΩ, 1%, 0.25W | 1 | Battery voltage sense |
| R4 | Voltage divider, upper | 20kΩ, 1%, 0.25W | 1 | PSU voltage sense |
| R5 | Voltage divider, lower | 10kΩ, 1%, 0.25W | 1 | PSU voltage sense |
| NTC1 | NTC thermistor | 10kΩ @ 25°C, B=3950K | 1 | Temperature sensor |
| R6 | NTC series resistor | 10kΩ, 1% | 1 | NTC voltage divider |
| C4-C7 | Filter capacitors | 10nF, ceramic | 4 | ADC input filters |

---

## User Interface

| Ref | Component | Value/Part | Qty | Notes |
|-----|-----------|------------|-----|-------|
| SW1 | Push button | 6mm tactile, SPST | 1 | START |
| SW2 | Push button | 6mm tactile, SPST | 1 | STOP |
| SW3 | Push button | 6mm tactile, SPST | 1 | MODE |
| SW4 | Push button | 6mm tactile, SPST | 1 | MENU |
| LED1 | LED green | 3mm or 5mm, green | 1 | Status OK |
| LED2 | LED blue | 3mm or 5mm, blue | 1 | Charging active |
| LED3 | LED red | 3mm or 5mm, red | 1 | Fault |
| R7-R9 | LED resistors | 330Ω, 0.25W | 3 | LED current limit |
| BZ1 | Buzzer (optional) | Active buzzer, 5V | 1 | Alarm (optional) |
| R10 | Button pull-ups | 10kΩ, 0.25W | 4 | Built-in STM32 pull-ups can be used |

---

## Connectors & Wiring

| Ref | Component | Spec | Qty | Notes |
|-----|-----------|------|-----|-------|
| J1 | PSU input connector | 4-pin screw terminal, 30A rated | 1 | 12–15V DC from PSU |
| J2 | Battery output connector | 4-pin screw terminal, 30A rated | 1 | Battery connection |
| J3 | UART debug connector | 4-pin 2.54mm header | 1 | GND/TX/RX/VCC |
| J4 | ST-Link programming | 4-pin SWD header | 1 | Programming port |
| W1 | Power wiring | 6mm² (AWG 10) silicone | 0.5m | High-current runs |
| W2 | Signal wiring | 0.5mm² (AWG 20) | 2m | Logic signals |

---

## Passive Components Summary

| Component | Value | Qty |
|-----------|-------|-----|
| Resistor 10Ω 2W | Snubber | 1 |
| Resistor 10kΩ 1% | NTC divider, pull-ups | 5 |
| Resistor 20kΩ 1% | Voltage dividers | 2 |
| Resistor 330Ω | LED limiters | 3 |
| Capacitor 100nF ceramic | Decoupling | 4 |
| Capacitor 10nF ceramic | ADC filter | 4 |
| Capacitor 10nF 1kV | Snubber | 1 |
| Capacitor 2200µF 25V | Output filter | 1 |

---

## Optional / Recommended Additions

| Component | Spec | Purpose |
|-----------|------|---------|
| Heat sink | 1°C/W or better | For 60N60 MOSFET |
| Thermal paste | Standard CPU paste | MOSFET to heatsink |
| Fan (optional) | 12V, 80mm | Forced cooling for >20A |
| EMI ferrite | Common-mode choke | PSU input EMI suppression |
| Enclosure | ABS or metal, 150×100×80mm | Protection |
| DIN rail mount | 35mm DIN rail | Industrial mounting |

---

## Estimated Cost (Indonesian Market)

| Category | Estimated Cost (IDR) |
|----------|---------------------|
| STM32F103 Blue Pill | Rp 35.000 |
| Switching PSU 12V/50A | Rp 450.000 – 650.000 |
| 60N60 MOSFET | Rp 25.000 |
| IR2104 gate driver | Rp 15.000 |
| TL494 PWM controller | Rp 8.000 |
| ACS712-30A | Rp 18.000 |
| LCD 1602 + I2C | Rp 22.000 |
| Inductor 470µH/10A | Rp 35.000 |
| Passives + connectors | Rp 50.000 |
| PCB manufacturing | Rp 80.000 |
| Enclosure | Rp 75.000 |
| **TOTAL** | **~Rp 820.000 – 1.000.000** |

> **Advantage over transformer approach:**  
> Switching PSU (Rp 450.000–650.000) vs Transformer 20A (Rp 600.000–900.000) + rectifier board (Rp 150.000)  
> Switching PSU is **lighter, more efficient, and competitive in cost**.

---

## Where to Buy (Indonesia)

- **Tokopedia / Shopee:** Most components available
- **Bukalapak:** STM32 Blue Pill, sensors
- **Robot Store (robotrobotan.com):** Modules, sensors
- **Toko Elektronik Glodok:** Passive components, MOSFET
- **Lazada:** PSU units, imported modules
