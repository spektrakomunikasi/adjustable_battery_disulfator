# Safety Warnings

## BatDisulfator Pro — Critical Safety Information

> ⚠️ **READ THIS ENTIRE DOCUMENT BEFORE ASSEMBLY OR USE**

---

## Electrical Hazards

### High Current Warning

- This device can deliver up to **30 amperes** of charging current
- At 30A, wiring can heat dangerously and cause fires if undersized
- **ALWAYS** use wire rated for at least the maximum current (6mm²/AWG10 for 30A)
- Loose connections at high current cause arcing, heat, and fire risk
- **Never** work on the device while PSU is powered

### Switching PSU (12–15V / 50A)

- The switching PSU input is connected to **220V AC mains**
- Do **NOT** open the PSU enclosure — no user-serviceable parts
- Ensure PSU has proper earth ground connection
- Use only UL/CE/TÜV certified PSU units
- Verify PSU output voltage (15V) with multimeter before first use

### MOSFET and Components

- The 60N60 MOSFET and heatsink can reach **>70°C** during heavy charging
- Allow adequate cooling time after intense use
- Do **NOT** touch heatsink during or shortly after operation
- Ensure thermal insulation between MOSFET and heatsink (use insulating washer + paste)

---

## Battery Hazards

### Lead-Acid Battery Risks

Lead-acid batteries present several serious hazards:

1. **Explosive hydrogen gas** — Charging produces hydrogen (H₂). Ensure adequate ventilation.
   - Do NOT charge in sealed, unventilated spaces
   - No open flames or sparks near charging batteries
   - Do NOT smoke near charging batteries

2. **Sulfuric acid** — Battery electrolyte is highly corrosive
   - Wear eye protection and chemical-resistant gloves
   - If acid contact occurs: flush with water immediately, seek medical attention
   - Keep baking soda (sodium bicarbonate) nearby to neutralize acid spills

3. **Short-circuit risk** — Lead-acid batteries can deliver thousands of amps
   - Never place metal tools across battery terminals
   - Wear insulated gloves when connecting battery terminals
   - Connect negative (−) terminal last; disconnect first

4. **Reverse polarity** — Connecting battery backwards can damage device
   - **ALWAYS** verify RED = battery positive (+), BLACK = battery negative (−)
   - The firmware has reverse polarity protection, but hardware damage may still occur before detection

### Frozen Batteries

- **Never charge a frozen battery** — the battery can explode
- Allow battery to thaw completely at room temperature before charging
- Check for cracked or bulging case (indicates damage)

### Deeply Discharged Batteries

- Batteries below 10V may have damaged cells
- The charger blocks charging below 10V for safety
- If battery is below 6V, it may be irreversibly damaged — do NOT attempt to charge

### Sulfated Battery Recovery

- Multiple disulfation sessions may be required for severely sulfated batteries
- Battery that has been sulfated for >1 year may not recover
- If battery becomes very hot (>55°C) during disulfation, stop immediately
- Monitor closely during first disulfation session

---

## Operational Safety

### During Charging

- Never leave the charger unattended during **first use** with a new battery
- Keep the charging area free from flammable materials
- Ensure the device has at least 20cm clearance on all sides for ventilation
- Check battery for heat every 30 minutes during initial use
- If you smell burning, stop immediately and investigate

### Temperature Limits

- Operating ambient temperature: 0°C to +50°C
- Do NOT use in direct sunlight or high-humidity environments
- The device has automatic over-temperature shutdown at the configured threshold (default 55°C)

### Children and Pets

- Keep children and pets away from the charging area
- This is an industrial tool, not a consumer appliance

---

## Emergency Procedures

### Fire

1. **Do NOT use water on electrical fire** — use CO₂ or dry chemical extinguisher
2. Disconnect PSU from mains (pull plug, do NOT touch metal parts)
3. Evacuate area if fire spreads
4. Call emergency services

### Acid Spill

1. Neutralize with baking soda solution
2. Rinse thoroughly with water
3. Dispose of contaminated material as hazardous waste

### Electric Shock

1. Do NOT touch a person receiving shock — disconnect power source first
2. Use non-conducting material to push them clear if needed
3. Call emergency services
4. Perform CPR if person is unresponsive (trained personnel only)

---

## Regulatory & Compliance

- This device is intended for professional use by technically competent persons
- Follow local electrical codes for installation
- The device is NOT a certified consumer appliance
- For industrial or commercial use, consult an electrical engineer
- Comply with local battery disposal regulations (lead-acid batteries are hazardous waste)

---

## Disclaimer

> The BatDisulfator Pro is an open-source DIY project. The builders and contributors provide no warranty or guarantee of safe operation. The builder assumes all responsibility for proper construction, operation, and safety compliance. Always follow applicable safety codes and regulations.
