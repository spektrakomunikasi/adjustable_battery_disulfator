# Wiring Diagram

## BatDisulfator Pro — Complete Connection Guide

---

## System Block Diagram

```
┌─────────────────────────────────────────────────────────────────────────┐
│                        220V AC MAINS INPUT                              │
└────────────────────────┬────────────────────────────────────────────────┘
                         │
              ┌──────────▼──────────────────┐
              │   SWITCHING PSU             │
              │   12V–15V DC / 50A          │
              │   (Mean Well RSP-500-15)    │
              │   Or equivalent SMPS unit   │
              └──────────┬──────────────────┘
                         │ 15V DC, up to 50A
                         │
              ┌──────────▼──────────────────┐
              │   FUSE F1 (20A slow-blow)   │
              └──────────┬──────────────────┘
                         │
          ┌──────────────┼────────────────────────────────────┐
          │              │                                    │
    ┌─────▼──────┐ ┌─────▼──────────────────────────────┐    │
    │ STM32 3.3V │ │       POWER STAGE                  │    │
    │ regulator  │ │  TL494 → IR2104 → 60N60 MOSFET     │    │
    │ (onboard)  │ │  → Inductor 470µH → Output         │    │
    └─────┬──────┘ └─────────────────┬──────────────────┘    │
          │                          │                        │
    ┌─────▼────────────────┐   ┌─────▼──────────────────┐    │
    │   STM32F103C8T6      │   │  Battery Output         │    │
    │   (Blue Pill)        │   │  + TVS protection       │    │
    │                      │   │  + Fuse F2 (30A)        │    │
    │   PA8 ────────────────────► TL494 CT pin (PWM in)  │    │
    │   PA9 (UART TX)      │   └──────────┬──────────────┘    │
    │   PA10 (UART RX)     │              │                    │
    │   PB6 (I2C SCL)      │      ┌───────▼────────┐          │
    │   PB7 (I2C SDA)      │      │   BATTERY      │          │
    │   PA0 (ADC Vbat)  ◄──┼──────┤   12V Lead-Acid│          │
    │   PA1 (ADC Ibat)  ◄──┼──────┤   ACS712 sense │          │
    │   PA2 (ADC Temp)  ◄──┼──────┤   NTC temp     │          │
    │   PA3 (ADC Vpsu)  ◄──┼──────┤   Voltage div  │          │
    └──────────────────────┘      └────────────────┘          │
                                                               │
                    GND (common) ─────────────────────────────┘
```

---

## Detailed Wiring — STM32F103C8T6 (Blue Pill)

### Power Connections

| Pin | Connection | Wire Size |
|-----|-----------|-----------|
| 5V (VCC) | From AMS1117 3.3V LDO or 5V USB | 0.5mm² |
| 3.3V | STM32 onboard 3.3V reg output | 0.5mm² |
| GND | System common ground | 1.0mm² |

### ADC Inputs (PA0–PA3)

```
15V PSU ─────────┬──── R1 (20kΩ) ─────┬──── R2 (10kΩ) ──── GND
                 │                    │
                 │             PA0 (Vbat ADC)
                 │
Battery + ───────┤ (same divider but measuring battery side)
```

**Battery Voltage Divider:**
```
Battery (+) ──── R2=20kΩ ──── PA0 ──── R3=10kΩ ──── GND
                                │
                             100nF to GND (filter)
```

**PSU Voltage Divider:**
```
PSU (+) ──── R4=20kΩ ──── PA3 ──── R5=10kΩ ──── GND
                              │
                           100nF to GND (filter)
```

**ACS712-30A Current Sensor (PA1):**
```
PSU (+) ────── IP+ (pin 1,2) ────── POWER STAGE input
PSU (−) ────── IP- (pin 3,4) ────── POWER STAGE output
                                     (current flows through)
VCC (5V) ─── VCC (pin 8)
GND ──────── GND (pin 5)
VIOUT (pin 7) ─── PA1 (ADC) ─── 100nF to GND
                                  2.5V = zero current
                                  66mV/A sensitivity
```

**NTC Thermistor (PA2):**
```
3.3V ──── R6 (10kΩ) ──── PA2 ──── NTC (10kΩ @ 25°C) ──── GND
                              │
                           100nF to GND (filter)

Mount NTC thermistor on MOSFET heat sink or battery surface
```

### PWM Output (PA8 → TL494)

```
STM32 PA8 ─── R (1kΩ) ─── TL494 pin 4 (Dead Time CT)
                      or
STM32 PA8 ─── R (1kΩ) ─── TL494 pin 3 (+IN1 comparator)
```

### I2C LCD (PB6, PB7)

```
STM32 PB6 (SCL) ── R11 (4.7kΩ) ── 5V
STM32 PB7 (SDA) ── R12 (4.7kΩ) ── 5V
PB6 ──── LCD PCF8574 SCL
PB7 ──── LCD PCF8574 SDA
5V  ──── LCD VCC
GND ──── LCD GND
```

### Buttons (PA0–PA3 with alternate function)

> Note: In the actual design, buttons use separate dedicated GPIO pins.
> Check config.h for the actual pin assignments.

```
STM32 PA_START ──── BTN_START ──── GND  (internal pull-up enabled)
STM32 PA_STOP  ──── BTN_STOP  ──── GND
STM32 PA_MODE  ──── BTN_MODE  ──── GND
STM32 PA_MENU  ──── BTN_MENU  ──── GND
```

### Status LEDs

```
STM32 PA4 (GREEN LED) ── R7 (330Ω) ── LED_GREEN (anode) ── LED (cathode) ── GND
STM32 PA5 (BLUE LED)  ── R8 (330Ω) ── LED_BLUE  (anode) ── LED (cathode) ── GND
STM32 PA6 (RED LED)   ── R9 (330Ω) ── LED_RED   (anode) ── LED (cathode) ── GND
```

### UART Debug

```
STM32 PA9 (UART TX) ─── USB-UART adapter TX
STM32 PA10 (UART RX) ── USB-UART adapter RX
GND ────────────────── USB-UART adapter GND
```

---

## Power Stage Wiring

### TL494 Controller

```
PSU (+15V) ── Vcc (pin 12)
GND        ── GND (pin 7)
STM32 PA8  ── CT/DT control (pin 4 or via feedback pin 1/2)
Output pins 8,11 ── IR2104 IN (gate drive signal)
```

### IR2104 Gate Driver

```
Vcc (15V) ── Vb (bootstrap supply for high side)
GND       ── COM
IN  ←────── TL494 output
SD  ─────── STM32 fault output (PA9) or Vcc (always enable)
HO  ──────── 60N60 Gate (high side, via gate resistor 10Ω)
LO  ──────── 60N60 Gate (low side, via gate resistor 10Ω)
VS  ──────── Switching node (MOSFET drain–source junction)
```

### 60N60 MOSFET (TO-247)

```
Gate   ←──── IR2104 HO (via 10Ω gate resistor)
Drain  ──────PSU (+15V) input
Source ──────Inductor L1 (one end)
             Then: L1 other end ── Diode D2 (UF4007 anode)
                                         Diode D2 cathode ── Battery (+)
             Also: 10nF/1kV snubber from drain to source
```

### Protection Circuit

```
PSU (+)  ──── F1 (20A slow-blow) ──── Power stage input
Battery (+) ── F2 (30A slow-blow) ──── Battery positive terminal
TVS (SMBJ18A) across PSU output terminals
TVS (SMBJ18A) across Battery output terminals
```

---

## Grounding Strategy

```
Chassis GND ─── PSU GND ─── Power Stage GND ─── MCU GND
                              ▲                    ▲
                          (Star point)           Signal GND
                              │                    │
                              └────────────────────┘
```

> **Important:** Use a single-point (star) ground to prevent ground loops.  
> High-current return path (battery → MOSFET source → PSU −) must use thick wire (6mm²).  
> Signal ground (sensors, MCU) connects at the star point only.

---

## Wire Sizing Guide

| Connection | Current | Recommended Wire |
|-----------|---------|-----------------|
| PSU + to MOSFET drain | Up to 30A | 6mm² (AWG 10) |
| Battery + output | Up to 30A | 6mm² (AWG 10) |
| GND return | Up to 30A | 6mm² (AWG 10) |
| MCU VCC/GND | <1A | 0.5mm² (AWG 20) |
| Sensor wires | <10mA | 0.25mm² (AWG 24) |
| UART, I2C | <1mA | 0.25mm² (AWG 24) |

---

## Pre-Power-On Checklist

- [ ] PSU output voltage adjusted to 15.0V (use multimeter)
- [ ] All high-current connections tight and insulated
- [ ] No shorts between + and − on battery terminals
- [ ] MOSFET heatsink installed with thermal paste
- [ ] All fuses installed (20A input, 30A battery)
- [ ] Battery polarity verified before connection
- [ ] UART adapter connected and terminal open at 115200 baud
