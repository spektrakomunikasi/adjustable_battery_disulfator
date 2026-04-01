# Service Manual

## BatDisulfator Pro — Maintenance & Repair Guide

---

## Routine Maintenance Schedule

| Interval | Task |
|----------|------|
| Monthly | Visual inspection of wiring and connectors |
| Monthly | Clean heatsink fins of dust |
| Every 3 months | Check terminal tightness (torque to 2.5 N·m) |
| Every 6 months | Re-calibrate voltage and current sensors |
| Annually | Replace fuses if showing discoloration |
| Annually | Check capacitor for bulging or leakage |

---

## Preventive Maintenance

### Cleaning

1. Power off PSU and disconnect from mains
2. Wait 5 minutes for capacitors to discharge
3. Use dry compressed air (max 2 bar) to remove dust from:
   - Heatsink fins
   - PCB surface
   - Fan blades (if installed)
4. Wipe external surfaces with dry cloth
5. Do NOT use water or solvents

### Thermal Inspection

1. After a standard charging cycle, feel heatsink temperature (careful — may be hot)
2. MOSFET should not exceed ~70°C surface temperature at full load
3. If heatsink is excessively hot: clean fins, add fan, or reduce max current

### Connection Inspection

1. Inspect all screw terminals for corrosion or looseness
2. Check battery terminal connectors for corrosion (white/blue oxide = corrosion)
3. Clean corroded terminals with fine sandpaper or terminal brush
4. Apply dielectric grease after cleaning

---

## Component Replacement

### Replacing Fuses

1. Power off and unplug PSU
2. Locate F1 (20A, input) and F2 (30A, battery output) in fuse holders
3. Pull out fuse with fuse puller tool
4. Verify replacement is correct type (slow-blow, correct current rating)
5. Never replace with higher-rated fuse

### Replacing 60N60 MOSFET

**Signs of failure:**
- Charger outputs full voltage all the time (MOSFET stuck ON)
- No output at all (MOSFET stuck OFF)
- Excessive heat even at low current
- Visual burn marks

**Procedure:**
1. Power off, wait 5 minutes
2. Discharge gate capacitor: touch gate to source with 1kΩ resistor
3. Remove heatsink mounting screw
4. Desolder three leads (G, D, S) from PCB
5. Clean pads with solder wick
6. Apply thermal paste to new MOSFET
7. Solder new MOSFET (TO-247 package)
8. Remount to heatsink with insulating pad

### Replacing ACS712-30A

**Signs of failure:**
- Current always reads 0 or fixed value
- Erratic current readings that don't correlate with actual current

**Procedure:**
1. Power off
2. Desolder ACS712 (SOP-8 package)
3. Clean pads
4. Solder new ACS712-30A (verify part number — -05A, -20A, -30A all look identical!)
5. Re-calibrate current sensor after replacement

### Replacing STM32 Blue Pill

1. Desolder or remove from headers
2. Flash firmware to new Blue Pill before installing
3. Install new module
4. Restore settings via UART (`PARAMS` to verify)

### Replacing LCD Module

1. Disconnect 4-wire I2C cable
2. Mount new LCD 1602 + I2C backpack
3. Verify I2C address (0x27 default — if different, update `LCD_I2C_ADDRESS` in config.h)

---

## Firmware Update Procedure

1. Download latest firmware from repository
2. Connect ST-Link programmer to SWD header
3. Open STM32CubeProgrammer
4. Click "Connect"
5. Load .hex file: File → Open
6. Click "Download"
7. Verify: "File download complete"
8. Disconnect ST-Link
9. Power cycle device
10. Verify version in UART banner: `BatDisulfator Pro v<X.Y.Z>`

> **Note:** Firmware update does NOT erase stored settings unless major version change requires it.  
> If settings are erased, `DEFAULTS` command loads factory defaults.

---

## Diagnostic Procedure (No Output)

1. Open UART terminal (115200 baud)
2. Power on
3. Look for banner message
4. Send `STATUS` — verify sensor readings are reasonable
5. Send `START` — monitor UART for fault messages
6. If `FAULT_PSU_UNDERVOLTAGE`: measure PSU output with multimeter
7. If `FAULT_HARDWARE`: check IR2104 SD pin (should be HIGH to enable)
8. If no PWM on PA8: scope PA8 pin during charging
9. If PWM present but no current: check MOSFET, gate driver, inductor

---

## Fault Code Reference

| Code (hex) | Meaning | Likely Cause |
|-----------|---------|-------------|
| 0x0001 | OVERCURRENT | Short circuit, ACS712 failure, wiring issue |
| 0x0002 | OVERVOLTAGE | PSU too high, feedback issue |
| 0x0004 | OVERTEMPERATURE | Cooling failure, ambient too high |
| 0x0008 | REVERSE_POLARITY | Battery connected backwards |
| 0x0010 | LOW_VOLTAGE | Battery too discharged, not connected |
| 0x0020 | TIMEOUT | Charge time exceeded setting |
| 0x0040 | PSU_UNDERVOLTAGE | PSU voltage too low |
| 0x0080 | PSU_OVERVOLTAGE | PSU voltage too high |
| 0x0100 | WATCHDOG | Firmware hung (auto-recovered) |
| 0x0200 | HARDWARE | IR2104 fault signal |

---

## Spare Parts List

Recommended spares to keep on hand:

| Component | Qty | Purpose |
|-----------|-----|---------|
| 60N60 MOSFET | 2 | Main switching element |
| IR2104 | 2 | Gate driver |
| Fuse 20A slow-blow | 5 | Input protection |
| Fuse 30A slow-blow | 5 | Battery protection |
| ACS712-30A | 1 | Current sensor |
| UF4007 diode | 5 | Fast recovery diode |
| TVS SMBJ18A | 4 | Surge protection |
| 100nF ceramic caps | 10 | Decoupling |
