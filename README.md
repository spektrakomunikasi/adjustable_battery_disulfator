# Adjustable Battery Disulfator Pro

## Industrial-Grade STM32F103C8T6 Battery Disulfator & Charger

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

---

## Overview

A professional, production-ready battery disulfator and charger system for 12V lead-acid batteries (7Ah–100Ah). Powered by an STM32F103C8T6 microcontroller, this system intelligently charges and restores sulfated batteries using three configurable charging modes, a real-time LCD display, and multiple protection layers.

### Power Supply

**Switching PSU (12V–15V / 50A)** — e.g., Mean Well RSP-500-15

> A switching PSU replaces the traditional transformer + rectifier approach and provides:
> - Direct DC output (no rectifier/filter board required)
> - Up to 50A capability (hardware limits output to 30A for safety)
> - Wide input voltage range (85–264V AC universal)
> - Built-in over-current and over-voltage protection
> - High efficiency (>85%), low heat, compact size
> - Cost-effective alternative to heavy 20A+ transformers

---

## Features

| Feature | Details |
|---------|---------|
| **MCU** | STM32F103C8T6 @ 72MHz |
| **Input PSU** | Switching 12–15V DC / 50A |
| **Charging Current** | 5–30A adjustable (1A steps) |
| **Battery Support** | 12V lead-acid, 7Ah–100Ah |
| **Display** | LCD 1602 (I2C backpack) |
| **User Input** | 4 push buttons (START/STOP/MODE/MENU) |
| **Debug** | UART1 @ 115200 baud |
| **Storage** | Flash EEPROM emulation (5 profiles) |
| **Protections** | OCP, OVP, OTP, Reverse, WDT |

---

## Charging Modes

### Mode 1: Constant Current (CC)
Normal charging with soft-start and PI current regulation. Transitions to CV at target voltage.

### Mode 2: Disulfation
CC charging combined with periodic high-frequency pulse injection (3–10kHz, via inductor spike). Designed to break down lead sulfate crystals.

### Mode 3: Float Equalization
Gentle constant-voltage float charge with low-frequency maintenance pulses every 10 seconds. Suitable for indefinite maintenance charging.

---

## Adjustable Parameters

| Parameter | Range | Step | Default |
|-----------|-------|------|---------|
| Charging Current | 5–30A | 1A | 15A |
| Target Voltage | 14.0–14.8V | 0.1V | 14.4V |
| Float Voltage | 13.6–13.8V | 0.1V | 13.8V |
| Pulse Frequency | 3–10kHz | 1kHz | 5kHz |
| Pulse Interval | 2–10s | 1s | 3s |
| Pulse Width | 20–80% | 5% | 50% |
| Temp Threshold | 40–65°C | 1°C | 55°C |
| Charging Timeout | 1–72hr | 1hr | 24hr |
| Soft-Start Time | 2–10s | 1s | 5s |

---

## Hardware

### Key Components

| Component | Part | Specification |
|-----------|------|---------------|
| **MCU** | STM32F103C8T6 | 72MHz, 64KB Flash, 20KB RAM |
| **PSU** | Switching PSU | 12–15V / 50A (Mean Well RSP-500-15 or equiv.) |
| **MOSFET** | 60N60 | 600V, 60A N-channel |
| **Gate Driver** | IR2104 | High/low side driver |
| **PWM Controller** | TL494 | Intelligent PWM |
| **Inductor** | Toroidal 470µH | 10A rated |
| **Diode** | UF4007 | Fast recovery |
| **Current Sensor** | ACS712-30A | ±2%, isolated |
| **Temp Sensor** | NTC 10kΩ | Thermal management |
| **Display** | LCD 1602 | I2C backpack (PCF8574) |
| **Fuse (input)** | 20A slow-blow | Hardware protection |
| **Fuse (battery)** | 30A slow-blow | Output protection |

### GPIO Pin Assignment (STM32F103C8T6)

| Pin | Function |
|-----|----------|
| PA0 | ADC: Battery voltage |
| PA1 | ADC: Current (ACS712) |
| PA2 | ADC: Temperature (NTC) |
| PA3 | ADC: PSU voltage monitor |
| PA4 | LED Green (Ready) |
| PA5 | LED Blue (Charging) |
| PA6 | LED Red (Fault) |
| PA7 | Buzzer |
| PA8 | PWM output → TL494 (TIM1_CH1) |
| PA9 | UART1 TX (debug) |
| PA10 | UART1 RX (debug) |
| PB6 | I2C1 SCL → LCD |
| PB7 | I2C1 SDA → LCD |
| PA0–PA3 | Buttons (START/STOP/MODE/MENU) |

---

## Firmware Architecture

```
firmware/
└── Core/
    ├── Inc/
    │   ├── config.h      ← All tunable constants
    │   ├── main.h        ← Entry point & HAL includes
    │   ├── adc.h         ← ADC interface
    │   ├── pwm.h         ← PWM/TL494 control
    │   ├── sensor.h      ← Voltage/Current/Temp conversion
    │   ├── safety.h      ← Protection monitoring
    │   ├── charger.h     ← State machine interface
    │   ├── lcd.h         ← LCD 1602 driver
    │   ├── button.h      ← Button input handler
    │   ├── menu.h        ← Menu UI system
    │   ├── eeprom.h      ← Flash parameter storage
    │   └── uart.h        ← Debug UART interface
    └── Src/
        ├── main.c        ← Entry point, main loop
        ├── adc.c         ← DMA-driven 12-bit ADC
        ├── pwm.c         ← TIM1_CH1 @ 20kHz
        ├── sensor.c      ← ACS712 + NTC + divider
        ├── safety.c      ← OCP/OVP/OTP/WDT
        ├── charger.c     ← CC/Disulf/Float state machine
        ├── lcd.c         ← PCF8574 I2C LCD driver
        ├── button.c      ← Debounce + long-press
        ├── menu.c        ← 4-button menu navigation
        ├── eeprom.c      ← Flash wear-leveled storage
        └── uart.c        ← 115200 baud telemetry
```

---

## Protection Systems

| Protection | Threshold | Response |
|-----------|-----------|----------|
| Over-Current | >35A | <10ms shutdown |
| Over-Voltage | >15.0V | Immediate shutdown |
| Over-Temperature | User-set (40–65°C) | Shutdown + hysteresis |
| Reverse Polarity | Detected | Blocked start |
| Low Battery Voltage | <10V | Blocked start |
| PSU Under-Voltage | <11.5V | Shutdown |
| PSU Over-Voltage | >15.5V | Shutdown |
| Charging Timeout | 1–72 hours | Auto-stop |
| Watchdog Timer | ~2 second | Auto-reset |
| Soft-Start | 0→full over 2–10s | MOSFET protection |

---

## LCD Display Format

**Row 0:** `V 14.20V I 15.0A`  
**Row 1:** `DISULF 01:23h  67%`

---

## UART Debug Commands

Connect at **115200 8N1** to PA9/PA10.

| Command | Description |
|---------|-------------|
| `STATUS` | Print full status report |
| `PARAMS` | Print all parameters |
| `START` | Start charging |
| `STOP` | Stop charging |
| `DEFAULTS` | Load factory defaults |
| `RESET` | Full factory reset + reboot |
| `CAL_V <factor>` | Set voltage calibration factor |
| `CAL_I <factor>` | Set current calibration factor |

**Telemetry format (every 100ms):**
```
TEL,<tick>,<Vbat>,<Ibat>,<Temp>,<Vpsu>,<mode>,<state>,<pwm%>,<Ah>,<progress%>
```

---

## Documentation

| Document | File |
|----------|------|
| User Manual | [docs/USER_MANUAL.md](docs/USER_MANUAL.md) |
| Bill of Materials | [docs/BOM.md](docs/BOM.md) |
| Wiring Diagram | [docs/WIRING_DIAGRAM.md](docs/WIRING_DIAGRAM.md) |
| Assembly Guide | [docs/ASSEMBLY_GUIDE.md](docs/ASSEMBLY_GUIDE.md) |
| Technical Spec | [docs/TECHNICAL_SPEC.md](docs/TECHNICAL_SPEC.md) |
| Calibration Procedure | [docs/CALIBRATION.md](docs/CALIBRATION.md) |
| Troubleshooting Guide | [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md) |
| Safety Warnings | [docs/SAFETY_WARNINGS.md](docs/SAFETY_WARNINGS.md) |
| Charging Profiles | [docs/CHARGING_PROFILES.md](docs/CHARGING_PROFILES.md) |
| Service Manual | [docs/SERVICE_MANUAL.md](docs/SERVICE_MANUAL.md) |
| Schematics | [schematics/README.md](schematics/README.md) |

---

## Quick Start

1. Connect switching PSU (12–15V / 50A) to power stage input
2. Flash firmware to STM32F103C8T6 via ST-Link
3. Connect LCD 1602 to I2C1 (PB6/PB7)
4. Press **START** to begin charging
5. Press **MENU** to adjust parameters
6. Monitor via UART at 115200 baud

---

## License

MIT License — see [LICENSE](LICENSE)
