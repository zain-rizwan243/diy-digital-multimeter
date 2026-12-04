# DIY Digital Multimeter

A digital multimeter I am designing and building from scratch around an
Arduino Nano. It measures DC voltage, AC voltage, AC and DC current,
and resistance, with automatic range selection, continuity beep, and
diode detection.

**Status: work in progress.** The four measurement modes have been
designed and simulated separately in Proteus. Combining them into one
firmware, the OLED display, the PCB, and the hardware build are
planned next steps. No hardware has been built yet.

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
- 1.3 inch OLED display (planned, no code or simulation yet)

## Power Supply
The 3.7 V lithium battery is charged through a TP4056 module and boosted
to 5 V by the AL253 converter. A pi filter cleans the 5 V output before
it goes to the Nano, the OLED, the ACS712, and the ZMPT module:
- C1: 100 µF (input side)
- L1: 100 µH inductor
- C2: 100 µF (output side)
- C3: 0.1 µF (output side, for high-frequency noise)

<img width="727" height="365" alt="image" src="https://github.com/user-attachments/assets/3420489f-8d8e-4bf0-a175-fafe42dc0dde" />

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

<img width="1085" height="494" alt="image" src="https://github.com/user-attachments/assets/84f5a6ba-a448-4e9a-b3b9-68711863fcca" />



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

<img width="816" height="576" alt="image" src="https://github.com/user-attachments/assets/cbca3a00-c794-4549-b49f-6345bd2e3e99" />
<img width="797" height="577" alt="image" src="https://github.com/user-attachments/assets/5508f373-f9d8-46b0-9270-a92843121501" />
<img width="806" height="579" alt="image" src="https://github.com/user-attachments/assets/c84ae54e-ecf9-48c9-af00-4c7cf85d45d7" />


### 3. Current (AC + DC)
An ACS712 30 A module measures both AC and DC current. The meter
detects automatically whether the current is AC or DC, and it also
detects the polarity (direction) of the current, so no manual mode
switching is needed.

<img width="959" height="443" alt="image" src="https://github.com/user-attachments/assets/92b6d735-0db6-41f0-a45e-9ccee169d0e0" />
<img width="954" height="469" alt="image" src="https://github.com/user-attachments/assets/83178c4f-8352-408e-bd56-0513b1db900b" />
<img width="930" height="472" alt="image" src="https://github.com/user-attachments/assets/28f95294-a280-4663-99a7-c8eed9480904" />


### 4. AC Voltage (0 to 600 V RMS)
A ZMPT module measures AC voltage. Two 390 kΩ, ½ W resistors in the
input path reduce the voltage to a level the module can handle.

<img width="1153" height="491" alt="image" src="https://github.com/user-attachments/assets/c5bdb28a-6126-4e29-8909-a7bd9221efbc" />
<img width="1141" height="470" alt="image" src="https://github.com/user-attachments/assets/cf00a9ae-43e1-4ce7-9c3a-db0ff2bcaf89" />


**Warning:** this mode involves high voltage. The design has only been
simulated, and any hardware build needs proper insulation and safety
precautions.

## Roadmap
- [x] Phase 1: Individual modes designed and simulated in Proteus
  - [x] Power Supply
  - [x] DC voltage
  - [x] Current (AC + DC)
  - [x] Resistance / continuity / diode
  - [x] AC voltage
  - [ ] OLED Interface Testing
- [ ] Phase 2: Combine the four modes into one firmware and simulation
- [ ] Phase 3: Add the OLED display (code and simulation)
- [ ] Phase 4: Design the PCB
- [ ] Phase 5: Build the hardware, test, and calibrate

## Tools
- Arduino IDE
- Proteus (simulation)

## Repository Contents
- `1-power-supply/` - Proteus simulation for power supply section
- `2-dc-voltage/` - code and Proteus simulation for DC voltage
- `3-current-ac-dc/` - code and Proteus simulation for current
- `4-resistance-diode/` - code and Proteus simulation for resistance, continuity, and diode
- `5-ac-voltage/` - code and Proteus simulation for AC voltage
- `6-oled-interfacing/` - code and Proteus simulation for OLED interfacing
- `proteus-library/` - MT3608 and ZMPT Proteus library files

## Author
Zain Rizwan - Electrical Engineer<br>
Personal project (in progress)
