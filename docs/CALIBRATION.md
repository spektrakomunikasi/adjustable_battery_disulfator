# Calibration Procedure

## BatDisulfator Pro — Voltage, Current & Temperature Calibration

---

## Overview

After assembly, calibrate all sensors to ensure accurate measurements.  
Calibration is performed via the UART debug interface at 115200 baud.

Calibration factors are stored in flash (EEPROM emulation) and persist across power cycles.

---

## Equipment Required

- Digital multimeter (DMM) with ±0.1% accuracy or better
- Reference ammeter (clamp or inline, ±1% or better)
- Calibrated thermometer or thermocouple (optional)
- USB-UART adapter

---

## Step 1: Voltage Calibration

### Procedure

1. Connect UART terminal at 115200 baud
2. Power on unit (no battery connected initially)
3. Connect voltmeter to battery (+) and (−) terminals
4. Measure actual voltage with reference DMM
5. Send `STATUS` command via UART to read reported voltage
6. Calculate calibration factor:
   ```
   factor = V_actual / V_reported
   ```
7. Apply calibration:
   ```
   CAL_V <factor>
   ```

### Example

```
DMM reads:          12.48V
UART STATUS shows:  Vbat: 12.31V
Factor:             12.48 / 12.31 = 1.01381

Command:  CAL_V 1.014
Result:   Voltage cal factor set to 1.0140
```

### Verification

After applying, send `STATUS` again and verify reported voltage matches DMM within ±50mV.

---

## Step 2: Current Calibration

### Procedure

1. Connect a reference ammeter in series with the battery connection
2. Start a charging cycle: `START` (or press START button)
3. Wait for soft-start to complete (default 5 seconds)
4. Let current stabilize for 10 seconds
5. Read reference ammeter value and UART STATUS current
6. Calculate and apply factor:
   ```
   factor = I_actual / I_reported
   CAL_I <factor>
   ```

### Example

```
Reference ammeter:  14.80A
UART STATUS shows:  Ibat: 15.20A
Factor:             14.80 / 15.20 = 0.97368

Command:  CAL_I 0.974
Result:   Current cal factor set to 0.9740
```

### Zero Offset Calibration

The ACS712-30A has a zero-current offset of 2.5V (midpoint of 5V supply).  
If current reads non-zero when nothing is connected:

1. Disconnect battery completely
2. Send `STATUS` and note reported current (should be ~0A)
3. If not zero, the ACS712 zero offset may need adjustment
4. For accurate calibration, this requires firmware modification in `sensor.c`

---

## Step 3: Temperature Calibration

The NTC thermistor is calibrated by software using the Steinhart-Hart beta model.  
For most applications, no calibration is needed if a standard 10kΩ B3950 NTC is used.

### Verification

1. Let the unit sit powered on for 10 minutes without charging (thermal equilibrium)
2. Measure ambient temperature with a reference thermometer
3. Send `STATUS` and compare `Temp:` value
4. Acceptable: ±3°C from reference thermometer

If significant offset exists, modify `NTC_BETA_K` in `config.h` to tune the response.

---

## Step 4: Save Calibration

After calibration, save to flash:

1. Calibration factors are automatically stored when set via `CAL_V` / `CAL_I`
2. To verify storage, send `RESET` and then `STATUS` — factors should persist

> **Note:** Factory reset (`RESET` command or menu → Factory Reset) clears all calibration factors.  
> Re-calibrate after a factory reset.

---

## Calibration via Menu (Advanced)

Navigate to **Menu → Calibration** for a guided calibration screen.  
This shows: `Use UART to cal / See docs/CAL.md`

Full calibration is designed for UART to enable precise numeric entry.

---

## Calibration Data Record

Keep a record of your calibration values:

| Parameter | Default | Calibrated Value | Date |
|-----------|---------|-----------------|------|
| Voltage factor | 1.000 | | |
| Current factor | 1.000 | | |
| Current zero offset | 2.500V | | |

---

## Periodic Re-calibration

Re-calibrate every 6 months or after:
- Replacing ACS712 sensor
- Replacing voltage divider resistors
- Significant PCB rework
- Suspected sensor drift
