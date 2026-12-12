# DIY Digital Multimeter

A digital multimeter I am designing and building from scratch around an
Arduino Nano. It measures DC voltage, AC voltage, AC and DC current,
and resistance, with automatic range selection, continuity beep, and
diode detection.

**Status: work in progress.** The power supply and the four measurement
modes have been simulated separately in Proteus, combined into one
firmware, and connected to an OLED display that shows live readings,
all in simulation. The PCB and the hardware build are the next steps.
No hardware has been built yet.

## Measurement Modes

| Mode | Range | Method |
|------|-------|--------|
| DC voltage | ±76 V | Resistor network into an Arduino analog pin |
| Current (AC + DC) | up to 30 A | ACS712 30 A module, with automatic AC/DC and polarity detection |
| Resistance / continuity / diode | 0 to 5 MΩ | Switched reference resistors, with auto-range, auto continuity beep, and auto diode detection |
| AC voltage | 0 to 600 V RMS | ZMPT module with two 390 kΩ resistors |

## Hardware
- Arduino Nano (microcontroller)
- 3.7 V flat lithium battery with a TP4056 charging module
- AL253 5 V boost converter with a pi filter on the output
- ACS712 30 A current sensor module
- ZMPT module for AC voltage
- Buzzer (continuity beep)
- 1.3 inch OLED display (initial interfacing tested in simulation)

Note: the Proteus simulations use an Arduino Uno as a stand-in for the
Arduino Nano. Both use the same ATmega328P chip and pin numbering, so
the code carries over to the Nano.

## Power Supply
The 3.7 V lithium battery is charged through a TP4056 module and boosted
to 5 V by the AL253 converter. A pi filter cleans the 5 V output before
it goes to the Nano, the OLED, the ACS712, and the ZMPT module:
- C1: 100 µF (input side)
- L1: 100 µH inductor
- C2: 100 µF (output side)
- C3: 0.1 µF (output side, for high-frequency noise)

<!--<img width="727" height="365" alt="image" src="https://github.com/user-attachments/assets/3420489f-8d8e-4bf0-a175-fafe42dc0dde" />-->
<p align="center">
  <img width="70%" alt="Resistance Mode" src="https://github.com/user-attachments/assets/3420489f-8d8e-4bf0-a175-fafe42dc0dde" />
</p>

Note: for simulation purposes, an MT3608 boost converter module is used
in Proteus in place of the AL253. The MT3608 Proteus library files are
included in this repo.

## How Each Mode Works

### 1. DC Voltage (±76 V)
The red probe connects through a 160 kΩ resistor to analog pin A0. A
10 kΩ pull-up to 5 V and a 10 kΩ pull-down to ground hold A0 at about
2.5 V with no input, so both positive and negative voltages stay inside
the 0 to 5 V range of the Arduino's ADC. An optional 5.1 V Zener diode
at A0 protects the pin from overvoltage.

<!--<img width="1085" height="494" alt="image" src="https://github.com/user-attachments/assets/84f5a6ba-a448-4e9a-b3b9-68711863fcca" />-->
<p align="center">
  <img width="70%" alt="Resistance Mode" src="https://github.com/user-attachments/assets/84f5a6ba-a448-4e9a-b3b9-68711863fcca"  />
</p>

### 2. Resistance, Continuity and Diode Check (0 to 5 MΩ)
Three known resistors (1 kΩ, 10 kΩ, and 220 kΩ) are connected to digital
pins D2, D3, and D4. The program selects one of them, which forms a
voltage divider with the unknown resistor between the probes, and reads
the result on analog pin A1. This gives automatic range selection across
0 to 5 MΩ. The 1 kΩ range covers about 10 Ω to 5 kΩ.

- **Continuity:** detected automatically. When the resistance is below
  30 Ω, the buzzer beeps.
- **Diode detection:** also automatic. When a diode is detected, the
  forward voltage is shown in the ohmmeter mode.

<!--<img width="816" height="576" alt="image" src="https://github.com/user-attachments/assets/cbca3a00-c794-4549-b49f-6345bd2e3e99" />
<img width="797" height="577" alt="image" src="https://github.com/user-attachments/assets/5508f373-f9d8-46b0-9270-a92843121501" />
<img width="806" height="579" alt="image" src="https://github.com/user-attachments/assets/c84ae54e-ecf9-48c9-af00-4c7cf85d45d7" />-->

<p align="center">
  <img width="32%" alt="Resistance Mode" src="https://github.com/user-attachments/assets/cbca3a00-c794-4549-b49f-6345bd2e3e99" />
  <img width="31%" alt="Continuity Mode" src="https://github.com/user-attachments/assets/5508f373-f9d8-46b0-9270-a92843121501" />
  <img width="31.5%" alt="Diode Mode" src="https://github.com/user-attachments/assets/c84ae54e-ecf9-48c9-af00-4c7cf85d45d7" />
</p>


### 3. Current (AC + DC)
An ACS712 30 A module measures both AC and DC current. The meter
detects automatically whether the current is AC or DC, and it also
detects the polarity (direction) of the current, so no manual mode
switching is needed.

<!--<img width="959" height="443" alt="image" src="https://github.com/user-attachments/assets/92b6d735-0db6-41f0-a45e-9ccee169d0e0" />
<img width="954" height="469" alt="image" src="https://github.com/user-attachments/assets/83178c4f-8352-408e-bd56-0513b1db900b" />
<img width="930" height="472" alt="image" src="https://github.com/user-attachments/assets/28f95294-a280-4663-99a7-c8eed9480904" />-->

<p align="center">
  <img width="34%" alt="AC Current" src="https://github.com/user-attachments/assets/92b6d735-0db6-41f0-a45e-9ccee169d0e0"  />
  <img width="32%" alt="+ve DC Current" src="https://github.com/user-attachments/assets/83178c4f-8352-408e-bd56-0513b1db900b" />
  <img width="31%" alt="-ve DC Current" src="https://github.com/user-attachments/assets/28f95294-a280-4663-99a7-c8eed9480904" />
</p>

### 4. AC Voltage (0 to 600 V RMS)
A ZMPT module measures AC voltage. Two 390 kΩ, ½ W resistors in the
input path reduce the voltage to a level the module can handle.

<!--<img width="1153" height="491" alt="image" src="https://github.com/user-attachments/assets/c5bdb28a-6126-4e29-8909-a7bd9221efbc" />
<img width="1141" height="470" alt="image" src="https://github.com/user-attachments/assets/cf00a9ae-43e1-4ce7-9c3a-db0ff2bcaf89" />-->

<p align="center">
  <img width="48%" alt="AC Current" src="https://github.com/user-attachments/assets/c5bdb28a-6126-4e29-8909-a7bd9221efbc"   />
  <img width="49.5%" alt="+ve DC Current" alt="image" src="https://github.com/user-attachments/assets/cf00a9ae-43e1-4ce7-9c3a-db0ff2bcaf89"/>
</p>

**Warning:** this mode involves high voltage. The design has only been
simulated, and any hardware build needs proper insulation and safety
precautions.

## Combined Firmware
All four modes run in one Arduino sketch (`2-combined-firmware/`). A
push button on D6 (with an external pull-down resistor) cycles through
the modes, and readings are printed to the Serial Monitor at 9600 baud.

| Mode | Measurement | Pins |
|------|-------------|------|
| 1 | DC voltage (±76 V) | A0 |
| 2 | Resistance / continuity / diode | A1, D2, D3, D4, buzzer on D5 |
| 3 | AC and DC current (ACS712 30 A) | A2 |
| 4 | AC voltage (0 to 600 V RMS, ZMPT) | A3 |

The sketch uses `millis()` for the display refresh timing and the button
debounce, so the mode switch responds without long waits. The OLED is
not part of this sketch yet.

<p align="center">
<img width="746" height="528" alt="Combined Firmware" src="https://github.com/user-attachments/assets/58687832-60fc-47e0-b0f7-5011cdb54d04" />
</p>


## OLED Interfacing (Initial Test)
A 1.3 inch OLED is interfaced with the Arduino in simulation
(`6-oled-interfacing/`). A push button cycles through four screens,
one for each mode:
1. DC voltage
2. Auto-ranging resistance with continuity and diode test
3. Current sensing (AC + DC)
4. AC voltage

<p align="center">
<img width="70%" alt="image" src="https://github.com/user-attachments/assets/75d0e7d6-3e1e-47a2-ab45-5e8f7cc8ce5d" />
</p>
<p align="center">
  <img width="23%" alt="DC voltage screen" src="https://github.com/user-attachments/assets/760fbb52-0d1a-4a71-9c49-93b1fa62d313" />
  <img width="23%" alt="Resistance screen" src="https://github.com/user-attachments/assets/7eba8a87-f30d-4330-aba8-eff4536a3078" />
  <img width="23%" alt="Current screen" src="https://github.com/user-attachments/assets/ab00bda4-9a26-4ffd-b20f-c0cafdc38c1e" />
  <img width="23%" alt="AC voltage screen" src="https://github.com/user-attachments/assets/cdc869ee-74eb-478e-a77b-bddd4ff878df" />
</p>

This is only the initial interfacing. The screens do not show live
measurements yet, because the four measurement codes still need to be
combined and connected to the display.

## Combined Firmware with OLED Display
The four measurement modes and the OLED display are combined into one
sketch (`3-combined-firmware-oled/`). 

The OLED shows the live reading
for the active mode, and the push button on D6 still cycles through
the four modes: DC voltage, resistance / continuity / diode, current
(AC + DC), and AC voltage.

**Simulation setup:** the ZMPT library could not be used together with
the OLED in the same Proteus simulation, so a sine voltage source with
a DC bias imitates the ZMPT output for the AC voltage mode.

<p align="center">
<img width="749" height="519" alt="image" src="https://github.com/user-attachments/assets/99014cde-68f4-4738-8bcd-9fdd61e89f66" />
</p>
<p align="center">
  <img width="23%" alt="DC voltage mode" src="https://github.com/user-attachments/assets/b5a4f616-e146-4321-b40b-1e9c795973a6" />
  <img width="23%" alt="Resistance mode" src="https://github.com/user-attachments/assets/bcffd402-4090-4fbc-9f01-b72a09a759d1" />
  <img width="23%" alt="Current mode" src="https://github.com/user-attachments/assets/9a564d1d-457e-45ff-8c41-f41a55f13eb5" />
  <img width="23%" alt="AC voltage mode" src="https://github.com/user-attachments/assets/b04d4010-a1a4-404d-8a5c-ccf7b4775878" />
</p>

## Simulation Notes
The third-party Proteus libraries for the MT3608 and the ZMPT module
conflict when used in the same simulation (only one initializes), and
the ZMPT library could not be used alongside the OLED either. So:
- The power supply (with the MT3608) is simulated separately in
  `1.1-power-supply/`.
- The combined firmware simulation (`2-combined-firmware/`) uses the
  ZMPT library, with the 5 V supply provided directly.
- The OLED simulation (`3-combined-firmware-oled/`) replaces the ZMPT
  with a sine voltage source and a DC bias that imitate its output.

  
## Roadmap
- [x] Phase 1: Individual modes designed and simulated in Proteus
  - [x] Power supply
  - [x] DC voltage
  - [x] Current (AC + DC)
  - [x] Resistance / continuity / diode
  - [x] AC voltage
  - [x] OLED interface testing
- [x] Phase 2: Combine the four modes into one firmware and simulation
- [x] Phase 3: Integrate OLED with the combined firmware (code and simulation)
- [ ] Phase 4: Design the PCB
- [ ] Phase 5: Build the hardware, test, and calibrate

## Tools
- Arduino IDE
- Proteus (simulation)

## Repository Contents
- `1.1-power-supply/` - Proteus simulation for power supply section
- `1.2-dc-voltage/` - code and Proteus simulation for DC voltage
- `1.3-current-ac-dc/` - code and Proteus simulation for current
- `1.4-resistance-diode/` - code and Proteus simulation for resistance, continuity, and diode
- `1.5-ac-voltage/` - code and Proteus simulation for AC voltage
- `1.6-oled-interfacing/` - code and Proteus simulation for OLED interfacing
- `2-combined-firmware/` - combined firmware and Proteus simulation
- `3-combined-firmware-oled/` - combined firmware with OLED screen and Proteus simulation
- `proteus-libraries/` - MT3608, ZMPT and OLED Proteus library files

## Author
Zain Rizwan - Electrical Engineer<br>
Personal project (in progress)
