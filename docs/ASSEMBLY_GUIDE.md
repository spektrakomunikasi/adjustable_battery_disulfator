# Assembly Guide

## BatDisulfator Pro — Step-by-Step Build Instructions

---

## Tools Required

- Soldering iron (30–60W, temperature-controlled)
- Solder (60/40 or lead-free, 0.8mm)
- Multimeter
- Wire strippers
- Crimping tool
- Heat gun (for heat-shrink tubing)
- ST-Link v2 programmer (for flashing firmware)
- USB-UART adapter (for debug/configuration)
- Screwdrivers (Phillips and flat)
- Drill (for enclosure mounting)

---

## Safety Before Assembly

> ⚠️ **Work on a grounded anti-static mat. The STM32 and ICs are ESD-sensitive.**  
> ⚠️ **Never connect PSU until all connections are verified with multimeter.**  
> ⚠️ **Ensure PSU is unplugged during assembly.**

---

## Phase 1: Control Board Assembly

### Step 1: Install Passive Components

1. Install all resistors (check values with multimeter before soldering):
   - R2, R4: 20kΩ (voltage dividers)
   - R3, R5: 10kΩ (voltage dividers)
   - R6: 10kΩ (NTC pull-up)
   - R7–R9: 330Ω (LED limiters)
   - Gate resistors: 10Ω each
2. Install ceramic capacitors (100nF, 10nF)
3. Install electrolytic capacitor (2200µF/25V — observe polarity!)

### Step 2: Install ICs

1. **TL494CN** (DIP-16) — Install in IC socket if available
2. **IR2104** — Install with correct orientation (pin 1 dot)
3. **ACS712-30A** — Install with correct orientation

### Step 3: Install STM32 Blue Pill

1. If using Blue Pill module, solder 2×20 pin headers
2. Verify BOOT0 jumper is set to 0 (normal mode, not bootloader)
3. Solder or socket to control board

### Step 4: Install LCD

1. Solder I2C backpack (PCF8574) to LCD 1602 if not pre-installed
2. Verify I2C address (default 0x27 — check A0/A1/A2 jumpers)
3. Connect 4-wire cable: VCC, GND, SDA, SCL

---

## Phase 2: Power Stage Assembly

> ⚠️ **High-current section. Use thick wire (6mm²) and proper connectors.**

### Step 5: Install MOSFET (60N60)

1. Apply thermal paste to MOSFET back face
2. Mount to heatsink using M3 screw and insulating pad + washer
3. Verify gate, drain, source orientation (TO-247: G-D-S from left)
4. Solder gate resistor (10Ω) between gate and gate driver output
5. **Verify no continuity between MOSFET body and heatsink** (should be insulated)

### Step 6: Install Inductor (470µH)

1. Place toroidal inductor on PCB or mount with cable tie
2. Connect one end to MOSFET source (switching node)
3. Connect other end through diode D2 (UF4007) to battery (+)
4. Install snubber: 10nF/1kV capacitor + 10Ω resistor across MOSFET drain-source

### Step 7: Install Protection Diodes

1. **UF4007 (D1):** Cathode to battery (+), anode to inductor output
2. **MBR20100 (D2):** Anti-kickback, parallel to inductor (cathode to + side)
3. **TVS diodes:** SMBJ18A across both PSU input terminals and battery terminals

### Step 8: Install Fuses

1. **F1 (20A, slow-blow):** In series with PSU (+) input line
2. **F2 (30A, slow-blow):** In series with battery (+) output line
3. Use fuse holders rated for the current

---

## Phase 3: Wiring

### Step 9: High-Current Wiring

> Use 6mm² (AWG 10) silicone-insulated wire for all >10A paths.

```
PSU (+15V) ──[F1 20A]──── Power stage (+) input
PSU (−)   ──────────────── Star ground point
Battery (+) ──[F2 30A]───── Inductor/diode output
Battery (−) ────────────── Star ground point
```

### Step 10: Signal Wiring

```
STM32 PA8 ──────────── TL494 control input
STM32 PA9 ──────────── UART TX (to USB-UART adapter)
STM32 PA10 ─────────── UART RX (from USB-UART adapter)
STM32 PB6 ──────────── LCD SCL
STM32 PB7 ──────────── LCD SDA
STM32 PA0 ──────────── Battery voltage divider midpoint
STM32 PA1 ──────────── ACS712 VIOUT
STM32 PA2 ──────────── NTC thermistor midpoint
STM32 PA3 ──────────── PSU voltage divider midpoint
```

### Step 11: Button Wiring

```
STM32 PA_BTN ──── Push button ──── GND
(one button per GPIO pin, internal pull-up enabled in firmware)
```

---

## Phase 4: Pre-Power-On Verification

### Step 12: Continuity Checks (Power OFF)

- [ ] No short between PSU (+) and PSU (−)
- [ ] No short between Battery (+) and Battery (−)
- [ ] No short between PSU (+) and Battery (+)
- [ ] Fuses installed in correct positions
- [ ] MOSFET thermal isolation verified (gate-body NOT connected to heatsink)
- [ ] All IC polarities correct

### Step 13: Verify Power Supply Voltage

1. Power on PSU **without connecting to the board**
2. Measure PSU output voltage: should be 15.0V ±0.5V
3. If not: adjust PSU output trimmer potentiometer to 15.0V
4. Power off PSU
5. Connect PSU to board F1 fuse input

---

## Phase 5: Firmware Installation

### Step 14: Flash Firmware

1. Connect ST-Link v2 to SWD header on Blue Pill (SWDIO, SWDCLK, GND, VCC)
2. Open STM32CubeIDE (or STM32CubeProgrammer)
3. Build project and flash .bin or .hex file
4. Verify: blue LED on Blue Pill should blink on startup

### Step 15: Initial Power On

1. Connect UART adapter to PA9/PA10, open terminal at 115200 baud
2. Power on PSU
3. Terminal should show:
   ```
   ========================================
     BatDisulfator Pro v2.0.0
     STM32F103C8T6 @ 72MHz
     PSU: Switching 12-15V / 50A
   ========================================
   ```
4. LCD should show splash screen then home monitoring screen
5. Type `STATUS` in terminal to verify sensor readings

---

## Phase 6: Calibration

See [CALIBRATION.md](CALIBRATION.md) for full calibration procedure.

### Quick Voltage Calibration

1. Connect a reference voltmeter to battery terminals
2. Measure actual voltage: e.g., 12.45V
3. Read UART terminal for reported voltage: e.g., 12.30V
4. Calculate factor: 12.45 / 12.30 = 1.012
5. Send `CAL_V 1.012` via UART

### Quick Current Calibration

1. Connect a reference ammeter in series with battery
2. Start a charging cycle at low current (5A)
3. Compare reference ammeter vs UART reported current
4. Calculate factor and send `CAL_I <factor>`

---

## Phase 7: First Charge Test

1. Connect a known-good battery
2. Select CC mode with 5A current (low for first test)
3. Press START
4. Verify:
   - Blue LED lights up
   - UART shows TEL data with correct voltage and current
   - LCD updates every second
5. Press STOP after 30 seconds
6. If all OK, full test at higher current

---

## Enclosure Mounting

1. Drill holes for:
   - LCD window (82mm × 40mm cutout)
   - 4 buttons (4× 7mm holes)
   - LEDs (3× 6mm holes)
   - UART connector (DB9 or 4-pin)
   - Battery terminals (2× 10mm holes)
   - PSU cable entry (10mm hole with grommet)
   - Heatsink vents (if not external)
2. Mount boards with standoffs (M3, 5mm)
3. Ground enclosure (metal) to system star ground
