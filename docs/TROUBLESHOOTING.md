# Troubleshooting Guide

## BatDisulfator Pro — Common Issues & Solutions

---

## Startup Issues

### LCD Shows Nothing

**Symptoms:** LCD backlight on but no text, or LCD completely dark.

**Causes & Solutions:**
1. **Wrong I2C address** — Default is 0x27. Check PCF8574 A0/A1/A2 jumpers.
   - Some modules use 0x3F. Edit `LCD_I2C_ADDRESS` in `config.h`.
2. **I2C not connected** — Verify PB6 (SCL) and PB7 (SDA) connections.
3. **Pull-up resistors missing** — Add 4.7kΩ from SDA/SCL to 5V.
4. **Contrast too low** — Adjust pot on PCF8574 backpack.
5. **Power issue** — Verify LCD VCC = 5V and GND connected.

### No UART Output

**Symptoms:** Serial terminal shows nothing at 115200 baud.

**Solutions:**
1. Verify PA9 = TX (blue pill), connect to RX of USB-UART adapter
2. Verify PA10 = RX (blue pill), connect to TX of USB-UART adapter
3. Check baud rate (115200, 8N1)
4. Verify UART adapter VCC compatibility (3.3V logic OK with Blue Pill)
5. Check firmware was flashed successfully (blue LED blinks at boot)

### Firmware Won't Flash

**Solutions:**
1. Set BOOT0 jumper HIGH, press reset, then flash, then set BOOT0 back to 0
2. Try `STM32CubeProgrammer` instead of ST-Link plugin in CubeIDE
3. Check SWD connections: SWDIO → PA13, SWDCLK → PA14, GND, 3.3V
4. Verify ST-Link driver is installed
5. Try erasing chip first: `STM32CubeProgrammer` → Full Chip Erase

---

## Charging Issues

### Charger Won't Start — "LOW VOLTAGE" Fault

**Cause:** Battery voltage below 10V threshold.

**Solutions:**
1. Verify battery is actually connected
2. Check fuse F2 (battery side, 30A)
3. Verify battery isn't completely dead (<10V may need a booster first)
4. If battery was recently used: let it rest for 10 minutes, then try again
5. If battery reads 0V: check for open circuit (broken cable or terminal)

### Charger Won't Start — "REV POLARITY" Fault

**Cause:** Battery connected with reversed polarity.

**Solutions:**
1. Power off immediately
2. Verify RED terminal = battery (+) positive
3. Verify BLACK terminal = battery (−) negative
4. Check terminal markings on both charger and battery

### Charger Stops — "OVER CURRENT" Fault

**Cause:** Current exceeded 35A limit.

**Solutions:**
1. Reduce charging current setting (Menu → Charge Current)
2. Verify ACS712 is correctly installed and wired
3. Check for partial short in battery connections
4. Verify gate resistors (10Ω) are installed on MOSFET gate
5. Calibrate current sensor (`CAL_I` command)

### Charger Stops — "OVER VOLTAGE" Fault

**Cause:** Battery voltage exceeded 15.0V.

**Solutions:**
1. Reduce target voltage setting (Menu → Target Voltage)
2. Check PSU output voltage (should be 15V, not higher)
3. Verify voltage divider resistors (R2=20kΩ, R3=10kΩ) are correct
4. Calibrate voltage reading (`CAL_V` command)

### Charger Stops — "OVER TEMP!" Fault

**Cause:** MOSFET temperature exceeded threshold.

**Solutions:**
1. Allow cooling for 15–20 minutes before retry
2. Improve ventilation around heatsink
3. Add forced-air fan for charging >20A continuously
4. Reduce charging current
5. Increase soft-start time (reduce thermal stress)
6. Verify thermal paste is applied between MOSFET and heatsink

### Charging Current Too Low

**Symptoms:** Set to 15A but only getting 8–10A.

**Solutions:**
1. PSU may not support requested current — verify PSU rating
2. Check F1 fuse (20A) — may be partially blown
3. Verify PWM signal reaches TL494 (probe PA8)
4. Check IR2104 connections and gate drive signal
5. Verify 15V supply to TL494 Vcc pin
6. Calibrate current sensor

### Battery Not Charging (Voltage Not Rising)

**Solutions:**
1. Verify PWM output on PA8 with oscilloscope (should be ~20kHz)
2. Check IR2104 output (should switch the MOSFET gate 0V to 12V)
3. Verify MOSFET is not damaged (test Rds with component tester)
4. Check inductor continuity (should be ~0Ω)
5. Verify diode D2 direction (cathode toward battery +)

---

## PSU Issues

### PSU LED Off / No Output

**Solutions:**
1. Verify AC mains connection and wall outlet
2. Check internal PSU fuse (some units have one)
3. Verify PSU output trimmer pot — may be turned down
4. Test PSU output with multimeter (disconnect from charger first)

### PSU Output Too Low (< 12V)

**Solutions:**
1. Adjust PSU output trimmer to 15.0V
2. PSU may be overloaded — check total current draw
3. Verify PSU input voltage (should be 220V AC)

---

## Display / Interface Issues

### Buttons Not Responding

**Solutions:**
1. Check button wiring — buttons should connect pin to GND
2. Verify internal pull-ups are enabled (set in GPIO_Init)
3. Check for stuck buttons (measure resistance: pressed=0Ω, released=∞)
4. Verify BTN_DEBOUNCE_MS is not too long (default 20ms)

### LCD Shows Garbled Characters

**Solutions:**
1. Check I2C signal quality with oscilloscope (clean transitions)
2. Reduce I2C speed from 400kHz to 100kHz in `lcd.c`
3. Verify I2C pull-up resistors (4.7kΩ to 5V)
4. Check for loose LCD connections

---

## Sensor Issues

### Voltage Reads Incorrectly

**Solutions:**
1. Calibrate: `CAL_V <factor>` via UART
2. Verify R2 (20kΩ) and R3 (10kΩ) values are correct
3. Check for cold solder joints on voltage divider
4. Verify ADC reference voltage (should be 3.3V)

### Current Always Reads Zero

**Solutions:**
1. Verify ACS712 VCC = 5V and GND connected
2. Verify current flows through ACS712 IP+/IP− pins
3. Check VIOUT pin connection to PA1
4. Verify ACS712 part number is -30A (not -05A or -20A)

### Temperature Reads 85°C or 0°C

**Solutions:**
1. Check NTC thermistor connection
2. Verify R6 (10kΩ series resistor) is installed
3. NTC may be damaged — measure resistance at room temp (~10kΩ at 25°C)
4. Check for open or short circuit in thermistor wiring

---

## Data & Settings Issues

### Settings Lost After Power Cycle

**Solutions:**
1. Settings are saved when exiting menu (dirty flag mechanism)
2. Ensure you exit menu properly (long press MENU or navigate to home)
3. Flash may be damaged — try `DEFAULTS` command then reconfigure
4. Check for firmware assertion/error in UART log at startup

### CRC Error in EEPROM

**Symptoms:** UART shows "Using factory defaults" on every boot.

**Solutions:**
1. Send `DEFAULTS` command to load known-good state
2. Reconfigure parameters via menu
3. Exit menu to force save
4. If persistent: `RESET` command to erase and reinitialize flash

---

## General Debug Tips

1. Always check UART terminal first for detailed error messages
2. Use `STATUS` command for full snapshot
3. Use `PARAMS` to verify all settings
4. Check TEL data stream for trend analysis
5. Monitor PSU voltage in TEL stream — instability causes faults
