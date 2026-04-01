# Charging Profiles

## BatDisulfator Pro — Settings for Different Battery Types

---

## Overview

Select the profile that matches your battery type for optimal charging results.  
All parameters can be fine-tuned via the menu.

---

## Profile 1: Motorcycle / Small UPS (7Ah)

| Parameter | Value | Notes |
|-----------|-------|-------|
| **Mode** | CC | Normal charging |
| **Battery Capacity** | 7Ah | |
| **Charging Current** | 5A | 0.7C rate |
| **Target Voltage** | 14.4V | Standard absorption |
| **Float Voltage** | 13.8V | |
| **Pulse Frequency** | 5kHz | — |
| **Soft-Start** | 3s | Short, small battery |
| **Timeout** | 3hr | |

**Expected charging time:** 1.5–2 hours from 50% SOC

---

## Profile 2: Scooter / Lawn Mower (10Ah)

| Parameter | Value | Notes |
|-----------|-------|-------|
| **Mode** | CC | |
| **Battery Capacity** | 10Ah | |
| **Charging Current** | 5A | 0.5C rate |
| **Target Voltage** | 14.4V | |
| **Float Voltage** | 13.8V | |
| **Soft-Start** | 4s | |
| **Timeout** | 5hr | |

**Expected charging time:** 2.5–3 hours from 50% SOC

---

## Profile 3: Small Car / Backup Power (20Ah)

| Parameter | Value | Notes |
|-----------|-------|-------|
| **Mode** | CC | |
| **Battery Capacity** | 20Ah | |
| **Charging Current** | 8A | 0.4C rate |
| **Target Voltage** | 14.4V | |
| **Float Voltage** | 13.8V | |
| **Soft-Start** | 5s | |
| **Timeout** | 8hr | |

**Expected charging time:** 3–4 hours from 50% SOC

---

## Profile 4: Standard Automotive (60Ah)

*Default profile for most passenger cars*

| Parameter | Value | Notes |
|-----------|-------|-------|
| **Mode** | CC | |
| **Battery Capacity** | 60Ah | |
| **Charging Current** | 15A | 0.25C rate |
| **Target Voltage** | 14.4V | |
| **Float Voltage** | 13.8V | |
| **Pulse Frequency** | 5kHz | |
| **Soft-Start** | 5s | |
| **Timeout** | 24hr | |

**Expected charging time:** 5–6 hours from 50% SOC

---

## Profile 5: Heavy Vehicle / Truck (100Ah)

| Parameter | Value | Notes |
|-----------|-------|-------|
| **Mode** | CC | |
| **Battery Capacity** | 100Ah | |
| **Charging Current** | 25A | 0.25C rate |
| **Target Voltage** | 14.4V | |
| **Float Voltage** | 13.8V | |
| **Temp Threshold** | 50°C | Lower for high current |
| **Soft-Start** | 8s | Gradual ramp |
| **Timeout** | 8hr | |

**Expected charging time:** 5–6 hours from 50% SOC  
**Note:** Requires adequate ventilation and heatsink fan at 25A

---

## Profile 6: Sulfated Battery Recovery (Any Size)

Use for batteries that won't hold a charge, voltages drop quickly, or failed sulfate test.

| Parameter | Value | Notes |
|-----------|-------|-------|
| **Mode** | DISULFATION | Critical setting |
| **Battery Capacity** | Match battery | |
| **Charging Current** | 10A | Reduced (gentle) |
| **Target Voltage** | 14.8V | Higher for recovery |
| **Pulse Frequency** | 5kHz | Optimal crystal breaking |
| **Pulse Interval** | 3s | Frequent pulses |
| **Pulse Width** | 50% | 50% duty cycle |
| **Temp Threshold** | 50°C | Watch carefully |
| **Soft-Start** | 5s | |
| **Timeout** | 24hr | May need multiple sessions |

**Recovery Protocol:**
1. Run 2–4 complete disulfation cycles (each up to 24 hours)
2. After each cycle: let battery rest 2 hours
3. Test battery capacity with load tester after each cycle
4. If voltage >12.6V at rest after 1 hour, battery is recovering

---

## Profile 7: Float Maintenance (Long-Term Storage)

For batteries in storage, backup UPS, or solar systems.

| Parameter | Value | Notes |
|-----------|-------|-------|
| **Mode** | FLOAT | |
| **Charging Current** | 5A | |
| **Float Voltage** | 13.8V | Standard float |
| **Timeout** | 72hr | Long-term operation |

**Connect indefinitely** — float mode regulates automatically.

---

## Profile 8: Calcium (Ca/Ca) Battery (Modern automotive)

Modern maintenance-free batteries require slightly higher voltage.

| Parameter | Value | Notes |
|-----------|-------|-------|
| **Mode** | CC | |
| **Target Voltage** | 14.8V | Higher than standard |
| **Float Voltage** | 13.8V | |
| **Charging Current** | 15A (for 60Ah) | |

---

## AGM Battery Profile

Absorbed Glass Mat batteries require more careful charging.

| Parameter | Value | Notes |
|-----------|-------|-------|
| **Mode** | CC | |
| **Target Voltage** | 14.4V | No higher |
| **Float Voltage** | 13.6V | Slightly lower |
| **Charging Current** | 10A max (for 60Ah) | Lower than flooded |
| **Temp Threshold** | 45°C | More heat-sensitive |
| **Disulfation mode** | NOT RECOMMENDED | May damage AGM |

---

## Charging Rate Guide

| Battery Type | Recommended C-Rate | For 60Ah: |
|-------------|-------------------|-----------|
| Flooded lead-acid | 0.1C – 0.3C | 6A – 18A |
| AGM | 0.05C – 0.2C | 3A – 12A |
| Gel | 0.05C – 0.1C | 3A – 6A |
| Calcium (Ca/Ca) | 0.1C – 0.3C | 6A – 18A |

---

## Quick Reference: Voltage Settings

| Battery State | Voltage |
|--------------|---------|
| Fully charged (12V, 12.7V+ open circuit) | Ready |
| 75% charged (12.4V) | ~3 hours to full at 0.2C |
| 50% charged (12.0V) | ~5 hours to full at 0.2C |
| 25% charged (11.8V) | ~7 hours to full at 0.2C |
| Deeply discharged (<11.5V) | May need recovery mode |
| Dead/sulfated (<10V) | Use disulfation profile |
