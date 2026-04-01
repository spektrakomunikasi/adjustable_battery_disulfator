# User Manual — BatDisulfator Pro

## Adjustable Battery Disulfator & Charger

**Firmware Version:** 2.0.0  
**Power Supply:** Switching PSU 12–15V / 50A  
**Battery Support:** 12V Lead-Acid, 7Ah–100Ah

---

## Table of Contents

1. [Safety Warnings](#safety-warnings)
2. [System Overview](#system-overview)
3. [Front Panel Controls](#front-panel-controls)
4. [LCD Display](#lcd-display)
5. [Initial Setup](#initial-setup)
6. [Starting a Charge Cycle](#starting-a-charge-cycle)
7. [Charging Modes](#charging-modes)
8. [Menu Navigation](#menu-navigation)
9. [Adjustable Parameters](#adjustable-parameters)
10. [Battery Capacity Selection](#battery-capacity-selection)
11. [Profile Save & Load](#profile-save--load)
12. [Status Indicators](#status-indicators)
13. [UART Debug Interface](#uart-debug-interface)
14. [Error Codes & Fault Recovery](#error-codes--fault-recovery)

---

## Safety Warnings

> ⚠️ **READ BEFORE USE** — See [SAFETY_WARNINGS.md](SAFETY_WARNINGS.md) for full safety information.

- Never connect to a frozen battery
- Ensure battery polarity before connecting
- Keep ventilation adequate — charging produces hydrogen gas
- Never leave unattended during first use
- Verify PSU output voltage (12–15V) before connecting MCU

---

## System Overview

The BatDisulfator Pro is an intelligent battery charger that:
- Recovers sulfated (dead) lead-acid batteries
- Charges batteries from 7Ah (motorcycle) to 100Ah (truck)
- Uses a switching PSU for input power (no heavy transformer required)
- Applies high-frequency pulses to break down lead sulfate crystals
- Monitors voltage, current, and temperature continuously

---

## Front Panel Controls

| Button | Normal Screen | Menu Screen |
|--------|--------------|-------------|
| **START** | Start charging | Navigate UP / Increase value |
| **STOP** | Stop charging | Navigate DOWN / Decrease value |
| **MODE** | Cycle charging mode | Confirm / Select / Enter |
| **MENU** | Enter menu | Back (short) / Go Home (long press) |

---

## LCD Display

### Home Screen (Charging Active)

```
Row 0: V 14.20V I 15.0A
Row 1: DISULF 01:23h  67%
```

- **V** = Battery voltage (2 decimal places)
- **I** = Charging current (1 decimal place)
- **Mode** = CC / DISULF / FLOAT
- **Time** = HH:MMh elapsed
- **%** = Estimated charge progress

### Fault Screen

```
Row 0: ** FAULT **
Row 1: OVER CURRENT
```

---

## Initial Setup

1. Connect switching PSU output (12–15V DC) to the power stage input
2. Connect battery to output terminals (observe polarity: RED=+, BLACK=−)
3. Power on the unit — LCD shows splash screen
4. System loads settings from flash (or factory defaults on first boot)
5. LCD shows home monitoring screen

---

## Starting a Charge Cycle

1. Verify battery is connected correctly
2. Select desired charging mode with **MODE** button
3. Press **START** to begin
4. System will:
   - Detect battery voltage (500ms check)
   - Verify PSU voltage is stable
   - Execute soft-start ramp
   - Enter active charging
5. Press **STOP** to abort at any time

---

## Charging Modes

### Mode 1: CC (Constant Current)

Best for: Daily charging, normal maintenance

- Maintains fixed charging current (adjustable 5–30A)
- Soft-start ramp to protect MOSFET and battery
- Transitions to CV when target voltage is reached
- Completes when current drops to <10% of target

### Mode 2: Disulfation (CC + Pulse)

Best for: Recovering dead/sulfated batteries

- Same as CC mode PLUS periodic high-frequency pulses
- Pulse frequency: 3–10kHz (adjustable)
- Pulse interval: every 2–10 seconds
- Pulse breaks down lead sulfate crystals
- Full restoration may take multiple sessions

### Mode 3: Float Equalization

Best for: Maintenance charging, battery balancing

- Constant voltage at float level (13.6–13.8V)
- Gentle low-frequency maintenance pulse every 10 seconds
- Can run indefinitely
- Ideal for stored batteries

---

## Menu Navigation

Press **MENU** to enter the main menu.

```
Main Menu:
  Charge Current      ← Adjust 5–30A
  Target Voltage      ← Adjust 14.0–14.8V
  Float Voltage       ← Adjust 13.6–13.8V
  Pulse Freq kHz      ← Adjust 3–10kHz
  Pulse Interval      ← Adjust 2–10s
  Pulse Width %       ← Adjust 20–80%
  Temp Threshold      ← Adjust 40–65°C
  Timeout (hr)        ← Adjust 1–72hr
  Soft-Start (s)      ← Adjust 2–10s
  Battery Cap.        ← 7/10/20/40/60/100Ah
  Charge Mode         ← CC / Disulfation / Float
  Save Profile        ← Save to slot 1–5
  Calibration         ← Voltage/Current calibration
  Factory Reset       ← Restore all defaults
  < Back              ← Return to home
```

**Navigation:**
- **START (UP)** — Move cursor up / increase value
- **STOP (DOWN)** — Move cursor down / decrease value
- **MODE (SEL)** — Enter/confirm selection
- **MENU (BACK)** — Return to previous menu

---

## Adjustable Parameters

| Parameter | MIN | MAX | STEP | Default |
|-----------|-----|-----|------|---------|
| Charging Current | 5A | 30A | 1A | 15A |
| Target Voltage | 14.0V | 14.8V | 0.1V | 14.4V |
| Float Voltage | 13.6V | 13.8V | 0.1V | 13.8V |
| Pulse Frequency | 3kHz | 10kHz | 1kHz | 5kHz |
| Pulse Interval | 2s | 10s | 1s | 3s |
| Pulse Width | 20% | 80% | 5% | 50% |
| Temp Threshold | 40°C | 65°C | 1°C | 55°C |
| Charging Timeout | 1hr | 72hr | 1hr | 24hr |
| Soft-Start | 2s | 10s | 1s | 5s |

Parameters are automatically saved to flash when you exit the menu.

---

## Battery Capacity Selection

Navigate to **Battery Cap.** in the menu to select your battery size:

| Preset | Use Case |
|--------|----------|
| **7Ah** | Motorcycle, small UPS |
| **10Ah** | Scooter, lawn mower |
| **20Ah** | Small car, backup |
| **40Ah** | Compact car |
| **60Ah** | Standard automotive |
| **100Ah** | Truck, marine, solar |

The capacity setting is used for:
- Progress bar estimation
- Ampere-hour tracking
- Suggested charging time estimate

---

## Profile Save & Load

Up to **5 profiles** can be stored in flash.

To save: Navigate to **Save Profile** → Select slot → Press **MODE**

Profiles store all adjustable parameters including capacity, mode, and calibration.

---

## Status Indicators

| LED | Color | Meaning |
|-----|-------|---------|
| ● | Green | Idle / Ready / Complete |
| ● | Blue | Actively charging |
| ● | Red | Fault condition |

**Buzzer (optional):** Sounds on fault and charge complete.

---

## UART Debug Interface

Connect at **115200 8N1** via USB-UART adapter to PA9 (TX) / PA10 (RX).

```
TEL,12345,14.20,15.0,42.3,14.85,DISULF,CHARGING,72,8.50,67
```

Fields: `TEL, tick_ms, Vbat_V, Ibat_A, Temp_C, Vpsu_V, mode, state, pwm%, Ah, progress%`

See [UART Debug Commands in README.md](../README.md#uart-debug-commands).

---

## Error Codes & Fault Recovery

| Fault Message | Cause | Recovery |
|--------------|-------|----------|
| OVER CURRENT | Current >35A | Check wiring, reduce current setting |
| OVER VOLTAGE | Battery V >15V | Check PSU output, verify battery |
| OVER TEMP! | Temperature too high | Allow cooling, check ventilation |
| REV POLARITY | Battery connected reversed | Reverse battery terminals |
| NO BATTERY | No battery connected | Connect battery |
| LOW VOLTAGE | Battery V <10V | Check battery condition |
| PSU LOW V | PSU output <11.5V | Check PSU, adjust output |
| TIMEOUT | Charging time exceeded | Increase timeout, check battery |

**To clear a fault:** Fix the underlying cause, then press **STOP** to reset.

---

*For technical details, see [TECHNICAL_SPEC.md](TECHNICAL_SPEC.md)*  
*For assembly instructions, see [ASSEMBLY_GUIDE.md](ASSEMBLY_GUIDE.md)*
