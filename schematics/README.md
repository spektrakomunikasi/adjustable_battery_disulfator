# Schematics

## BatDisulfator Pro — Circuit Diagrams (EasyEDA Description)

---

## Overview

This directory contains schematic descriptions compatible with EasyEDA.  
The circuits are organized into 10 functional blocks.

To recreate in EasyEDA:
1. Open [EasyEDA](https://easyeda.com) → New Project
2. Create each schematic as a separate sheet
3. Use the netlist descriptions below to draw each section

---

## Schematic 1: Main System Overview

```
┌────────────────────────────────────────────────────────────────────────┐
│                         MAIN SCHEMATIC                                 │
├────────────────────────────────────────────────────────────────────────┤
│                                                                        │
│  220V AC ──[SWITCH]──[EMI FILTER]──────────────────────────────────    │
│                                         │                              │
│                              ┌──────────▼──────────────────┐          │
│                              │  SWITCHING PSU              │          │
│                              │  Input: 85–264V AC          │          │
│                              │  Output: 15V DC / 50A       │          │
│                              │  (RSP-500-15 or equivalent) │          │
│                              └──────────┬──────────────────┘          │
│                                         │ 15V DC                      │
│                              ┌──────────▼──────────────────┐          │
│                              │  F1 (20A slow-blow fuse)    │          │
│                              └──────────┬──────────────────┘          │
│                                         │                              │
│    ┌────────────────────────────────────┼────────────────────────┐    │
│    │                                    │                        │    │
│    │  ┌──────────────────┐    ┌─────────▼───────────────────┐   │    │
│    │  │  STM32F103C8T6   │    │  POWER STAGE               │   │    │
│    │  │  (Control MCU)   │    │  TL494 + IR2104 + 60N60    │   │    │
│    │  │                  │    │                             │   │    │
│    │  │  PA8 ────────────────► TL494 PWM input             │   │    │
│    │  │  PA0 ◄────────────────── Battery voltage divider   │   │    │
│    │  │  PA1 ◄────────────────── ACS712 current sensor     │   │    │
│    │  │  PA2 ◄────────────────── NTC thermistor            │   │    │
│    │  │  PA3 ◄────────────────── PSU voltage divider       │   │    │
│    │  │                  │    └─────────┬───────────────────┘   │    │
│    │  │  PB6/PB7 ─────── I2C ─── LCD 1602                      │    │
│    │  │  PA9/PA10 ─────── UART ─── Debug interface             │    │
│    │  │  PA4-PA6 ─────── LEDs                                  │    │
│    │  │  PA0-PA3 ─────── Buttons                               │    │
│    │  └──────────────────┘    ┌─────────▼───────────────────┐   │    │
│    │                          │  OUTPUT: Battery             │   │    │
│    │                          │  F2 (30A slow-blow)         │   │    │
│    │                          │  TVS protection             │   │    │
│    └──────────────────────────┴─────────────────────────────┘   │    │
│                                                                        │
└────────────────────────────────────────────────────────────────────────┘
```

---

## Schematic 2: Power Supply Section

```
PSU OUTPUT CIRCUIT:

  PSU (+15V) ──[F1 20A]──────────────────────────── V_RAIL (+15V)
                            │
                     ┌──────▼──────┐
                     │ TVS SMBJ18A │  (15V clamp)
                     └──────┬──────┘
                            │
  PSU (GND) ──────────────────────────────────────── GND_RAIL

  V_RAIL ──── C1 (2200µF/25V) ──── GND_RAIL   (bulk filter)
  V_RAIL ──── C2 (100nF) ────────── GND_RAIL   (HF bypass)

  Note: Switching PSU already regulated — no additional LDO needed for 15V rail.
  STM32 3.3V is derived from Blue Pill onboard AMS1117-3.3 LDO.
```

---

## Schematic 3: MOSFET Power Stage (60N60)

```
  V_RAIL ──────────────────────────────── DRAIN (60N60)
                                          │
                                   ┌──────┘
                                   │
  IR2104 HO ──[Rg 10Ω]──────────── GATE (60N60)
                           │
                    ┌──────┴──────┐
                    │ Zener 15V   │  (gate clamp)
                    └──────┬──────┘
                           │
                          GND

  SOURCE (60N60) ──────────────────────── SWITCHING_NODE
                           │
                    ┌──────┴──────┐
                    │ Snubber     │
                    │ 10nF/1kV   │
                    │ + 10Ω/2W   │
                    └──────┬──────┘
                           │
                         DRAIN (back to V_RAIL)

  SWITCHING_NODE ──[L1 470µH]──[D1 UF4007 anode]──── D1_cathode
                                                          │
  D2 (MBR20100) anode ── SWITCHING_NODE              │ ←─┘
  D2 (MBR20100) cathode ── BATT_POS                ──┘

  BATT_POS ──[F2 30A]────────────────────── BATTERY (+)
  GND ───────────────────────────────────── BATTERY (−)
```

---

## Schematic 4: Gate Driver Circuit (IR2104 + TL494)

```
  TL494CN PIN CONNECTIONS:
    Pin 1  (+IN1)  ─── Feedback voltage (via divider from output)
    Pin 2  (-IN1)  ─── Reference from STM32 DAC or R-divider
    Pin 3  (+IN2)  ─── Floating (or connected to OCP comparator)
    Pin 4  (-IN2)  ─── Dead time capacitor to GND (CT pin)
    Pin 5  CT      ─── RC oscillator capacitor (470pF to GND)
    Pin 6  RT      ─── RC oscillator resistor (10kΩ to V_REF)
    Pin 7  GND     ─── Power ground
    Pin 8  C1      ─── Collector 1 (output transistor)
    Pin 9  E1      ─── Emitter 1 → IR2104 IN
    Pin 10 E2      ─── Emitter 2 → GND
    Pin 11 C2      ─── Collector 2 → V_RAIL
    Pin 12 Vcc     ─── 15V supply
    Pin 13 OUT CTL ─── GND (push-pull output mode)
    Pin 14 V_REF   ─── 5V reference output (internal)

  IR2104 PIN CONNECTIONS:
    Pin 1 Vb  ─── Bootstrap 15V (via 100nF bootstrap cap to Vs)
    Pin 2 HO  ─── High side gate output → Rg → MOSFET Gate
    Pin 3 Vs  ─── Source/switching node of MOSFET
    Pin 4 VDD ─── 15V supply
    Pin 5 LO  ─── Low side gate (not used in single-ended converter)
    Pin 6 COM ─── Power ground
    Pin 7 IN  ─── PWM input from TL494 or direct from STM32 PA8
    Pin 8 SD  ─── Shutdown (LOW = disable; HIGH = enable; tie to VDD for always-on)
```

---

## Schematic 5: TL494 Controller (Oscillator + Feedback)

```
  TL494 OSCILLATOR SECTION:
    RT = 10kΩ from pin 6 to V_REF (pin 14)
    CT = 470pF from pin 5 to GND
    → Oscillator frequency = 1.1 / (RT × CT) = ~234kHz
    → With dead time, effective switching ~20kHz

  TL494 FEEDBACK:
    PWM from STM32 PA8 → low-pass RC filter → TL494 Error Amp input
    Alternatively: Use STM32 PWM as TL494 CT/DT control for precise frequency
```

---

## Schematic 6: STM32F103C8T6 Connections

```
  POWER:
    VIN (USB or 5V) → AMS1117-3.3 → VCC 3.3V
    All GPIO pins: 3.3V logic
    
  SWD PROGRAMMING HEADER:
    VCC ─── Pin 1
    GND ─── Pin 2
    SWDIO (PA13) ─── Pin 3
    SWDCLK (PA14) ─── Pin 4
    
  ANALOG INPUTS:
    PA0 ─── Battery voltage ADC (20kΩ/10kΩ divider, ratio = 3)
    PA1 ─── Current: ACS712 VIOUT (0–3.3V range, 2.5V @ 0A)
    PA2 ─── Temperature: NTC divider mid-point
    PA3 ─── PSU voltage ADC (20kΩ/10kΩ divider, ratio = 3)
    
  DIGITAL OUTPUTS:
    PA4 ─── LED Green (330Ω series)
    PA5 ─── LED Blue (330Ω series)
    PA6 ─── LED Red (330Ω series)
    PA7 ─── Buzzer (optional)
    PA8 ─── PWM out (TIM1_CH1, 20kHz)
    PA9 ─── UART1 TX
    
  DIGITAL INPUTS:
    PA10 ─── UART1 RX
    BTN_pins ─── Buttons with pull-up (active LOW)
    
  I2C:
    PB6 ─── I2C1 SCL (4.7kΩ pull-up to 3.3V or 5V)
    PB7 ─── I2C1 SDA (4.7kΩ pull-up to 3.3V or 5V)
    
  BOOT JUMPERS:
    BOOT0 = 0 (GND): Normal operation mode
    BOOT0 = 1 (VCC): Serial/DFU bootloader mode (for programming via UART)
```

---

## Schematic 7: Sensing Circuits

```
  BATTERY VOLTAGE DIVIDER:
    BATT_POS ─── R2 (20kΩ, 1%) ─── PA0 ─── R3 (10kΩ, 1%) ─── GND
                                      │
                                   C4 (100nF) to GND

  PSU VOLTAGE DIVIDER:
    V_RAIL ─── R4 (20kΩ, 1%) ─── PA3 ─── R5 (10kΩ, 1%) ─── GND
                                     │
                                  C5 (100nF) to GND

  ACS712-30A CURRENT SENSOR:
    High-current path (6mm²):
      V_RAIL ── IP+ (pin 1,2) ──(current direction)── IP- (pin 3,4) ── POWER STAGE
    Signal:
      VCC (5V) ── VCC (pin 8) ── C6 (100nF) ── GND
      GND ──────── GND (pin 5)
      VIOUT (pin 7) ── 100Ω ── PA1 ── C7 (10nF) ── GND

  NTC THERMISTOR:
    3.3V ── R6 (10kΩ) ── PA2 ── NTC1 (10kΩ @ 25°C) ── GND
                            │
                         C8 (100nF) to GND
    Mount NTC on MOSFET heatsink or battery surface with thermal tape.
```

---

## Schematic 8: LCD & Button Interface

```
  LCD 1602 (I2C via PCF8574):
    STM32 PB6 (SCL) ── R11 (4.7kΩ) ── 5V
    STM32 PB7 (SDA) ── R12 (4.7kΩ) ── 5V
    PB6 ── PCF8574 SCL
    PB7 ── PCF8574 SDA
    5V ─── LCD VCC
    GND ── LCD GND
    LCD contrast via 10kΩ potentiometer on PCF8574 backpack

  BUTTONS (Active Low, Internal Pull-ups):
    STM32 PA_BTN0 ──── SW1 (START) ──── GND
    STM32 PA_BTN1 ──── SW2 (STOP)  ──── GND
    STM32 PA_BTN2 ──── SW3 (MODE)  ──── GND
    STM32 PA_BTN3 ──── SW4 (MENU)  ──── GND

  STATUS LEDs:
    STM32 PA4 ── R7 (330Ω) ── LED_GREEN (anode) ── GND (cathode)
    STM32 PA5 ── R8 (330Ω) ── LED_BLUE (anode)  ── GND (cathode)
    STM32 PA6 ── R9 (330Ω) ── LED_RED  (anode)  ── GND (cathode)
```

---

## Schematic 9: Protection Circuits

```
  INPUT PROTECTION:
    V_RAIL ──[F1 20A slow-blow]── V_RAIL_FUSED
    TVS1 (SMBJ18A) across V_RAIL_FUSED to GND (18V clamp)

  OUTPUT PROTECTION:
    BATT_POS ──[F2 30A slow-blow]── BATTERY_TERMINAL (+)
    TVS2 (SMBJ18A) across BATTERY_TERMINAL to GND (18V clamp)

  MOSFET GATE PROTECTION:
    Gate ── Zener D3 (15V, bidirectional) ── Source
    (Limits gate voltage to 15V, protects from spikes)

  SNUBBER CIRCUIT:
    MOSFET Drain ── C_snub (10nF/1kV) ── R_snub (10Ω/2W) ── MOSFET Source
    (Absorbs drain voltage spikes during switching)

  REVERSE POLARITY DETECTION:
    Battery connection via P-channel MOSFET or Schottky diode to
    reverse polarity detect pin on STM32 (PA10 or dedicated GPIO)
    Signal goes HIGH when correct polarity, LOW when reversed.
```

---

## Schematic 10: Grounding & Power Distribution

```
  STAR GROUND TOPOLOGY:
  
  All grounds converge at a single star point on the PCB:
  
  PSU (−) ─────────────────────────────────────────────── ★ STAR POINT
  Battery (−) ──────────────────────────────────────────── ★ STAR POINT
  MOSFET Source (return) ─── short thick trace ─────────── ★ STAR POINT
  MCU GND ──────────────── signal ground plane ──────────── ★ STAR POINT
  LCD GND ─────────────────────────────────────────────── ★ STAR POINT
  Sensor GND ──────────────────────────────────────────── ★ STAR POINT
  
  PCB LAYOUT NOTES:
  - High-current traces (MOSFET, Inductor, Battery): minimum 4mm width or use bus bars
  - Signal traces (MCU, sensors): standard 0.3mm width
  - Keep analog sensor traces away from switching node
  - Add copper pours on top/bottom layer for heat dissipation
  - Via stitching around heatsink mounting holes
```

---

## EasyEDA Export Notes

When exporting for PCB manufacturing:
- Design Rule Check (DRC) should pass with standard 0.15mm min trace
- Export Gerber files (layer set: copper, mask, silkscreen, drill)
- Check 3D view for component clearances (MOSFET TO-247 needs heatsink clearance)
- Minimum PCB size: 120mm × 80mm for control board
- Power stage can be separate board: 100mm × 60mm
