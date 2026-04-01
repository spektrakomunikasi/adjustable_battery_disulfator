# Technical Specification

## BatDisulfator Pro v2.0

---

## Electrical Specifications

### Input (Power Supply)

| Parameter | Min | Typical | Max | Unit |
|-----------|-----|---------|-----|------|
| Input Voltage | 12.0 | 15.0 | 15.5 | V DC |
| Input Current | — | 20 | 50 | A |
| Input Source | Switching PSU 12–15V/50A | — | — | — |
| PSU Efficiency | — | 85 | — | % |

### Output (Battery Charging)

| Parameter | Min | Typical | Max | Unit |
|-----------|-----|---------|-----|------|
| Output Voltage | 0 | 14.4 | 14.8 | V |
| Output Current | 5 | 15 | 30 | A |
| Float Voltage | 13.6 | 13.8 | 13.8 | V |
| Soft-Start Ramp | 2 | 5 | 10 | sec |
| PWM Frequency | — | 20 | — | kHz |

### Disulfation Pulse Parameters

| Parameter | Min | Max | Unit |
|-----------|-----|-----|------|
| Pulse Frequency | 3 | 10 | kHz |
| Pulse Duty Cycle | 20 | 80 | % |
| Pulse Interval | 2 | 10 | s |
| Pulse Duration | — | 100 | ms |

---

## Microcontroller

| Parameter | Value |
|-----------|-------|
| MCU | STM32F103C8T6 |
| Core | ARM Cortex-M3 |
| Clock Speed | 72 MHz |
| Flash Memory | 64 KB |
| RAM | 20 KB |
| ADC | 12-bit, up to 1MHz |
| Timers | TIM1 (advanced, 72MHz clock) |
| Communication | UART1 (115200 baud), I2C1 (100kHz) |
| Watchdog | IWDG (~2 second timeout) |

---

## ADC Specifications

| Channel | Signal | Conversion |
|---------|--------|------------|
| PA0 (CH0) | Battery voltage | 20kΩ/10kΩ divider → 3× multiplication |
| PA1 (CH1) | Charging current | ACS712 (66mV/A, 2.5V offset) |
| PA2 (CH2) | Temperature | NTC 10kΩ Steinhart-Hart equation |
| PA3 (CH3) | PSU voltage | 20kΩ/10kΩ divider → 3× multiplication |

**Filter:** 16-sample moving average + 8× oversampling

---

## Protection Specifications

| Protection | Threshold | Response Time |
|-----------|-----------|---------------|
| Over-Current (OCP) | 35A | <10 ms |
| Over-Voltage (OVP) | 15.0V | <10 ms |
| Over-Temperature (OTP) | User: 40–65°C | <100 ms |
| OTP Hysteresis | 5°C below threshold | — |
| Reverse Polarity | Hardware detection | Immediate |
| Low Battery Voltage | 10V | Pre-start check |
| PSU Under-Voltage | 11.5V | <10 ms |
| PSU Over-Voltage | 15.5V | <10 ms |
| Charging Timeout | 1–72 hours | Configurable |
| Watchdog | 2 seconds | Auto-reset |

---

## Power Components

### MOSFET (60N60 / IRFP60N60K)

| Parameter | Value |
|-----------|-------|
| Vdss | 600V |
| Id (continuous) | 60A |
| Id (pulsed) | 200A |
| Rds(on) | 80mΩ @ 10V Vgs |
| Package | TO-247 |
| Gate resistor | 10Ω |

### Gate Driver (IR2104)

| Parameter | Value |
|-----------|-------|
| Vcc range | 10–20V |
| Output peak current | 130/270 mA |
| Propagation delay | 680/150 ns |
| Operating frequency | Up to 50kHz |

### Inductor

| Parameter | Value |
|-----------|-------|
| Inductance | 470µH |
| Current rating | 10A |
| Core | Toroidal (ferrite or powdered iron) |
| Winding | Enameled copper, 14 AWG |
| Saturation current | >15A |

---

## Mechanical Specifications

| Parameter | Value |
|-----------|-------|
| Recommended enclosure | 150 × 100 × 80mm ABS/metal |
| Operating temperature | 0°C to +50°C ambient |
| Storage temperature | -20°C to +70°C |
| Relative humidity | <85% non-condensing |

---

## Software Specifications

| Feature | Details |
|---------|---------|
| RTOS | None (bare-metal cooperative scheduling) |
| Main loop period | 10ms (ADC, safety, charger) |
| Display update | Every 1000ms |
| UART telemetry | Every 100ms |
| Flash wear-leveling | 2-page bank swap |
| EEPROM lifetime | >100,000 write cycles |
| CRC | CRC32 hardware accelerator |
| Profiles | 5 user-configurable |

---

## Charging Algorithm Details

### CC Mode (Constant Current)

```
PI Controller:
  error = I_target - I_measured
  integral += error × Ki   (Ki = 0.01)
  duty = duty + Kp × error + integral   (Kp = 0.5)

Voltage limit:
  if V_measured >= V_target: reduce duty by 2%/cycle
  
Completion criteria:
  I_measured < 10% × I_target  AND  V >= V_target  for 5 seconds
```

### Disulfation Mode

Same as CC + periodic pulse injection:
```
Every pulseInterval seconds:
  Set PWM frequency = pulseFreq kHz
  Set duty = pulseWidth%
  Run for 100ms
  Restore normal 20kHz switching
```

### Float Mode

```
Proportional voltage control:
  error = V_float - V_measured
  duty += Kp × error   (Kp = 1.0)

Low-frequency maintenance pulse:
  Every 10 seconds: 50ms pulse @ 1kHz, 20% duty
```

---

## Accuracy

| Measurement | Accuracy | Resolution |
|-------------|---------|-----------|
| Battery voltage | ±50mV after calibration | 5mV |
| Charging current | ±200mA after calibration | 50mA |
| Temperature | ±2°C | 1°C |
| PSU voltage | ±100mV | 10mV |

---

## Operating Limits

| Battery Capacity | Max Charging Current | Estimated Full Charge Time |
|-----------------|---------------------|--------------------------|
| 7Ah | 5A (0.7C) | 1–2 hours |
| 10Ah | 5A (0.5C) | 2–3 hours |
| 20Ah | 8A (0.4C) | 3–4 hours |
| 40Ah | 15A (0.38C) | 3–4 hours |
| 60Ah | 15A (0.25C) | 5–6 hours |
| 100Ah | 25A (0.25C) | 5–6 hours |

> Recommended charging rate: 0.1C to 0.3C for normal charging.  
> Disulfation may require 2–5 sessions for heavily sulfated batteries.

---

## Switching PSU Advantages vs Transformer

| Aspect | Switching PSU (12-15V/50A) | Transformer (20A, 18VAC) |
|--------|--------------------------|--------------------------|
| Weight | ~2–3 kg | ~5–8 kg |
| Size | ~200×100×60mm | ~200×200×150mm |
| Efficiency | >85% | ~70% |
| Rectifier needed | NO (direct DC) | YES |
| Filter caps needed | Optional (small) | YES (large 4700µF) |
| Max current | 50A | 20A (12A practical) |
| Output regulation | <1% (regulated) | ~15% (unregulated) |
| Cost (approx) | Rp 450k–650k | Rp 600k–900k + rectifier |
| Universal input | YES (85–264V AC) | No (fixed 220V) |
