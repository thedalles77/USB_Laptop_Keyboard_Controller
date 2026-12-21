# RP2040 Laptop Keyboard Controller – Lenovo ThinkPad T420/X220 (also T60)

This folder contains the complete KiCad design and the JLCPCB fabrication/assembly files for a small
USB keyboard controller built around the Raspberry Pi RP2040 microcontroller. It turns a **Lenovo ThinkPad
T420 keyboard**, including its **TrackPoint** and its **Caps Lock, Mute, and Power LEDs**, into a
stand-alone USB keyboard and mouse.

The ThinkPad keyboard cable ends in a 40 pin plug, so instead of an FPC connector this board has pads for the
matching **JAE AA01B-S040VA1** 40 pin receptacle that the keyboard cable plugs into. JLCPCB does
not stock this connector, so it is **not placed by JLCPCB and must be soldered on by hand** (see
[Keyboard Connector](#keyboard-connector-j1)).

All 30 RP2040 GPIOs are used:
- **25 GPIOs** scan the keyboard matrix
- **2 GPIOs** talk to the TrackPoint over its PS/2 clock and data lines through a 3.3V to 5V level translator
- **3 GPIOs** drive the Caps Lock, Mute, and Power LEDs

The **ThinkPad T60 series keyboard** uses the same style of 40 pin connector and is expected to work with this board
as well (not yet tested). It has no LEDs, so the three LED GPIOs are simply left unused.

All parts except the keyboard connector and the optional headers are surface mount and are placed by
JLCPCB using their **Economic PCBA** service.

| Bare board (JLCPCB render) | Assembled board (JLCPCB 3D assembly preview) |
|:---:|:---:|
| ![JLCPCB bare board](JLCPCB_Board.jpg) | ![JLCPCB assembled board](JLCPCB_Assembled%20board.jpg) |

The 3D preview shows the J1 pads empty because the keyboard connector is soldered on by hand.

---

## Contents
1. [Features](#features)
2. [Schematic](#schematic)
3. [Circuit Description](#circuit-description)
4. [Keyboard Connector (J1)](#keyboard-connector-j1)
5. [TrackPoint Interface](#trackpoint-interface)
6. [Keyboard LEDs](#keyboard-leds)
7. [Headers](#headers)
8. [PCB Layout](#pcb-layout)
9. [Bill of Materials](#bill-of-materials)
10. [Ordering from JLCPCB](#ordering-from-jlcpcb)
11. [Hand Soldered Parts](#hand-soldered-parts)
12. [Loading Firmware](#loading-firmware)
13. [Files in this Folder](#files-in-this-folder)
14. [Other Versions](#other-versions)

---

## Features
| Item | Description |
|---|---|
| Microcontroller | Raspberry Pi RP2040, dual core Arm Cortex-M0+, 133 MHz |
| Program memory | Winbond W25Q128JV, 16 MByte (128 Mbit) QSPI flash |
| Clock | 12 MHz crystal (Abracon ABM8-272-T3) |
| USB | USB-C receptacle, USB 1.1 Full Speed (12 Mbps), 5.1k CC pull-downs, ESD protection |
| Power | XC6206 3.3 volt LDO regulator (200mA) and USB 5 volts for the TrackPoint |
| Keyboard connector | JAE AA01B-S040VA1, 40 pin, 0.5mm pitch receptacle (hand soldered) |
| Keyboards | Lenovo ThinkPad T420 (with LEDs), ThinkPad T61 (no LEDs) |
| Keyboard matrix | 25 GPIOs: GP2 - GP10 and GP14 - GP29 |
| TrackPoint | PS/2 data on GP0 and clock on GP1 through BSS138 level translators, automatic reset pulse at power up |
| LEDs | Caps Lock (GP11), Power (GP12), Mute (GP13) |
| Buttons | BOOT (enter USB bootloader) and RESET |
| Headers (optional) | J2: SWD debug (SWCLK, GND, SWDIO, RUN) - J3: keyboard power switch (P_SW, GND) |
| PCB | 2 layer, 1.0mm thick, lead free HASL, 36.7mm x 65.0mm, four 2.7mm (M2.5) mounting holes |
| Design tool | KiCad 10 |

---

## Schematic

![KiCad schematic](KiCad_Schematic.jpg)

The full schematic is in [RP2040_T420_Thinkpad.kicad_sch](RP2040_T420_Thinkpad.kicad_sch).
The design closely follows Raspberry Pi's *Hardware design with RP2040* minimal design example, with the
GPIO header replaced by the ThinkPad keyboard connector, a TrackPoint interface, and LED drivers.

---

## Circuit Description

### USB-C Connector (USBC1)
USBC1 is a 16 pin USB 2.0 type C receptacle (TYPE-C-31-M-12). Only the USB 2.0 signals are used:
- **VBUS** (A4/B9 and B4/A9) supplies 5 volts to the board.
- **D+ / D-** from both sides of the connector (A6/B6 and A7/B7) are tied together so the cable works in
  either orientation.
- **CC1 and CC2** each have a 5.1k ohm pull-down resistor (**R3, R4**). This tells a USB-C host or a
  USB-C power supply that the board is a device (sink) and that it should turn on 5 volts. Without these
  resistors, a USB-C to USB-C cable will not power the board.
- **SBU1 and SBU2** are not used.
- The four shell tabs and the GND pins are connected to the ground plane.

### ESD Protection (D1)
**D1** (USBLC6-2SC6) is a low capacitance ESD protection array placed right next to the USB connector.
It clamps static discharges on D+, D- and VBUS before they can reach the RP2040.

### USB Series Resistors (R1, R2)
**R1** and **R2** are 27 ohm resistors in series with the D+ and D- lines, located close to the RP2040.
They are required by the RP2040 to match its USB driver impedance to the cable.

### 3.3 Volt Regulator (U4)
**U4** (XC6206P332MR) is a low dropout regulator that converts the 5 volt VBUS to 3.3 volts for the
whole board. It can supply 200mA, which is plenty for the RP2040, the flash, the keyboard matrix, and the
keyboard LEDs.
- Input capacitors: **C3** (1uF) and **C18** (10uF)
- Output capacitors: **C7** (10uF) and **C4** (1uF)

> The regulator also supplies the keyboard's LEDs through keyboard connector pin 35. The TrackPoint runs from
> USB 5 volts, not from the regulator.

### RP2040 Power and Decoupling (U1)
The RP2040 needs two supply voltages:
- **3.3 volts** for the I/O (IOVDD), the USB transceiver (USB_VDD), the ADC (ADC_AVDD), and the input of
  the internal core regulator (VREG_VIN).
- **1.1 volts** for the digital core (DVDD). This is made by the RP2040's own internal regulator. The
  VREG_VOUT pin is connected to both DVDD pins on the board.

Decoupling capacitors are placed as close as possible to the power pins:
- **100nF** capacitors (C8 - C17) on each IOVDD/DVDD pin and the flash
- **C5** (1uF) on the 3.3 volt supply
- **C6** (1uF) on the 1.1 volt VREG_VOUT output as required by the RP2040 datasheet

The **TESTEN** pin is tied to ground (it is only used for factory test) and the large exposed pad
under the chip (pin 57) is the RP2040's main ground connection.

### Flash Memory (U3)
The RP2040 has no internal program memory, so the firmware lives in **U3**, a W25Q128JV 16MB QSPI
flash memory. It is wired directly to the RP2040's dedicated QSPI pins (QSPI_SS, QSPI_SCLK and
QSPI_SD0 - SD3). **C14** decouples the flash supply.

### Boot Button (SW2) and R5 / R6
The RP2040 decides at power up or reset whether to run the program in flash or enter its built in
USB bootloader. It does this by looking at the flash chip select line (QSPI_SS):
- **SW2 (Boot)** connects QSPI_SS to ground through **R5** (1k ohm). Holding Boot while plugging in the
  USB cable, or while pressing Reset, starts the USB bootloader. The board then shows up on the computer
  as a USB drive named **RPI-RP2**.
- **R6** (10k ohm pull-up to 3.3V) is **not installed**. The RP2040 has an internal pull-up on QSPI_SS so
  R6 is not needed. The pads are there in case a flash part ever needs a stronger pull-up.

### Crystal Oscillator (U2)
**U2** is a 12 MHz crystal, the frequency the RP2040's bootloader and the standard Pico SDK expect.
- **C1** and **C2** (15pF) are the crystal load capacitors.
- **R7** (1k ohm) in series with XOUT limits the drive level into the small 3.2 x 2.5mm crystal, as
  recommended by Raspberry Pi for this crystal.

### Reset Button (SW1)
**SW1 (Reset)** pulls the RP2040's **RUN** pin to ground. The RUN pin has an internal pull-up, so no
external resistor is needed. RUN is also brought out to J3 so a debug probe can reset the chip.

### Mounting Holes
**H1 - H4** are 2.7mm non-plated holes for M2.5 screws. Copper keep-out areas around each hole keep the
3.3V and ground pours away from the screw heads so a metal screw or standoff can not short the supplies.

---

## Keyboard Connector (J1)

**J1** is a **JAE AA01B-S040VA1**, the 40 pin, 0.5mm pitch receptacle that the ThinkPad T420 keyboard cable
plugs into (the T61 keyboard is expected to fit as well). It has two staggered rows of 20 contacts plus four metal mounting tabs
(pins 41 - 44), which are grounded.

### This connector is not placed by JLCPCB
JLCPCB does not stock the AA01B-S040VA1, so J1 is marked **Do Not Populate** and excluded from the BOM and
placement files. Only its pads are on the board, and it must be **soldered on by hand** after the boards
arrive.

The connector is available from many AliExpress sellers, for example
[this listing](https://www.aliexpress.us/item/3256808922713901.html) (search for *AA01B-S040VA1* if the listing has changed).
Order the **receptacle (S040VA1)**, not the plug (P040VA1). The plug is the half that is already on the
keyboard cable.

Soldering tips:
- The pads are only 0.28mm wide on a 0.5mm pitch, so use plenty of flux and a fine chisel tip, or hot air.
- Line the connector up using pin 1 (marked on the silkscreen) and tack two opposite mounting tabs first.
  Then solder the signal pins and check every pin for bridges with a magnifier.
- JLCPCB may apply solder paste to the J1 pads from the stencil even though the part is not placed. If so,
  the pads arrive pre-tinned, which makes hand soldering easier.

### Pinout
| J1 Pin | Connection | J1 Pin | Connection |
|:---:|---|:---:|---|
| 1 | GP2 | 2 | GP29 |
| 3 | GP3 | 4 | GP28 |
| 5 | GP4 | 6 | GP27 |
| 7 | GP5 | 8 | GP26 |
| 9 | GP6 | 10 | GP25 |
| 11 | GP7 | 12 | GP24 |
| 13 | GP8 | 14 | GP23 |
| 15 | GP9 | 16 | GP22 |
| 17 | GP10 | 18 | GP21 |
| 19 | PWR_SW (to J3) | 20 | GP20 |
| 21 | CAPS_LED (R13 to GP11) | 22 | GP19 |
| 23 | PWR_LED (R14 to GP12) | 24 | GP18 |
| 25 | not connected | 26 | GP17 |
| 27 | not connected | 28 | GP16 |
| 29 | not connected | 30 | GP15 |
| 31 | GND | 32 | GP14 |
| 33 | MUTE_LED (R15 to GP13) | 34 | GND |
| 35 | +3.3V (LED supply) | 36 | not connected |
| 37 | TP_DATA (Q1 to GP0) | 38 | +5V (TrackPoint power) |
| 39 | TP_CLK (Q2 to GP1) | 40 | TP_RESET (power-up reset circuit) |
| 41 - 44 | GND (mounting tabs) | | |

Notes:
- The 25 keyboard matrix lines go to GP2 - GP10 and GP14 - GP29. The firmware works out which of them
  are rows and which are columns, so they do not need to be in any particular order.
- Pins 25, 27, 29, and 36 are not used.

---

## TrackPoint Interface

The ThinkPad TrackPoint is a PS/2 mouse that runs from **5 volts**. It has a clock line, a data line, and an
active-high reset input. The RP2040's I/O pins are not 5 volt tolerant, so the clock and data lines go through
a bidirectional level translator.

### Level Translator (Q1, Q2)
**Q1** (data) and **Q2** (clock) are BSS138 N-channel MOSFETs wired as the standard open-drain level shifter:
- **Gate** to 3.3V
- **Source** to the RP2040 (GP0 for data, GP1 for clock), with a **4.7k** pull-up to 3.3V (**R10**, **R9**)
- **Drain** to the TrackPoint (TP_DATA, TP_CLK), with a **4.7k** pull-up to 5V (**R11**, **R8**)

When either side pulls a line low, the other side also goes low. When both sides let go, each side is pulled up
to its own supply voltage. The firmware must treat GP0 and GP1 as open-drain: drive them low or set them as
inputs, but never drive them high.

### Power and Reset (C19, R12, C20)
- The TrackPoint is powered from USB 5 volts on J1 pin 38. **C20** (1uF) decouples the supply at the
  connector.
- **C19** (2.2uF, from 5V) and **R12** (100k, to ground) create an active-high **reset pulse** at power up.
  When USB power is applied, C19 briefly pulls TP_RESET high, then R12 discharges it back low. The time
  constant is 100k x 2.2uF = 0.22 seconds, which is plenty to reset the TrackPoint. C19 is a 16 volt part so it
  keeps its full capacitance at 5 volts.

---

## Keyboard LEDs

The keyboard's Caps Lock, Mute, and Power LEDs are powered from the board's 3.3V supply on J1 pin 35. Each LED's
other end comes out on its own connector pin and is switched to ground by the RP2040 through a series resistor:

| LED | J1 Pin | Resistor | GPIO |
|---|:---:|:---:|:---:|
| Caps Lock | 21 | R13 (470 ohm) | GP11 |
| Power | 23 | R14 (470 ohm) | GP12 |
| Mute | 33 | R15 (470 ohm) | GP13 |

The LEDs are **active low**: the firmware drives the GPIO **low** to turn an LED on and **high** to turn it off.
If the LEDs are too dim, the 470 ohm resistors can be lowered (for example to 220 ohm). Keep the current under
about 10mA per pin.

A ThinkPad T61 keyboard has no LEDs on its cable, so GP11 - GP13 are not used with that keyboard.

---

## Headers

| Ref | Pins | Use |
|---|---|---|
| **J2** | SWCLK, GND, SWDIO, RUN | Serial Wire Debug header. Pins 1-3 are in the same order as the Raspberry Pi Pico debug pins, so a Raspberry Pi Debug Probe or picoprobe cable plugs straight on. Pin 4 (RUN) lets the probe reset the chip. |
| **J3** | P_SW, GND | The keyboard's **power switch**, from J1 pin 19. Install a 2 pin header here if you need to detect when the power button is pressed, for example to wire it to a GPIO on another board or to a computer's power switch input. |

Both headers use standard 0.1 inch (2.54mm) through-hole pads and are **not installed by JLCPCB**.
Solder in header pins or wires only if you need them.

---

## PCB Layout

![KiCad layout](KiCad_Layout.jpg)

The layout is in [RP2040_T420_Thinkpad.kicad_pcb](RP2040_T420_Thinkpad.kicad_pcb).

### Board Construction
- 2 copper layers, **1.0mm** thick FR-4
- 36.7mm x 65.0mm with four M2.5 mounting holes
- USB-C connector on the top edge (it overhangs the edge by 0.7mm so the plug seats fully)
- Keyboard connector J1 near the bottom of the board. The keyboard cable's plug presses down onto it from
  above.

### Copper Pours
- **Bottom layer:** a solid ground plane under the whole board. Almost all signal traces are on the top
  layer so this plane stays unbroken, which gives every signal a clean return path.
- **Top layer:** a 3.3 volt pour fills the open areas and feeds the RP2040's many 3.3V pins.
- **Top layer ground pour across the lower part of the board:** the crystal, its load capacitors, R7, the
  TrackPoint circuit, and the keyboard connector sit on a top layer ground area (it has priority over the
  3.3V pour), so the 12 MHz oscillator is surrounded by ground.
- 59 ground vias tie the top ground areas and component ground pads to the bottom plane. Nine of them
  are inside the RP2040's exposed pad to give the chip a solid ground connection.
- The few signals that have to cross other traces (1.1V, 3.3V, 5V, CC1/CC2, RUN, SWD, SWCLK, TP_CLK,
  TP_DATA, PWR_SW) drop to the bottom layer for a short jump only.

### Trace Widths
| Nets | Width |
|---|---|
| Signals (GPIO, QSPI, crystal, SWD, CC, TrackPoint) | 0.2mm |
| 3.3V and 1.1V branches | 0.4 - 0.5mm, necked down to 0.2mm at the RP2040 pins |
| 5V (VBUS to regulator and TrackPoint) | 0.4 - 0.5mm, 0.2mm at the keyboard connector pads |
| USB D+ / D- differential pair | 0.8mm wide with 0.15mm spacing |

The USB pair uses the same 0.8mm / 0.15mm geometry as Raspberry Pi's minimal design example, which
gives approximately 90 ohm differential impedance on a 1.0mm thick 2 layer board. At USB Full Speed
(12 Mbps) the impedance is not critical, but it costs nothing to match it.

### Placement Notes
- The decoupling capacitors surround the RP2040 as close to their pins as possible.
- The crystal is directly below XIN/XOUT (pins 20 and 21) to keep those traces short with no vias.
- The flash is next to the QSPI pins at the upper left corner of the RP2040.
- R1/R2 are at the RP2040 end of the USB pair, D1 is at the connector end.
- The level translator (Q1, Q2 and their pull-ups) sits on the left side next to GP0/GP1. The TrackPoint
  reset parts (C19, R12, C20) and the LED resistors (R13 - R15) are right beside the keyboard connector.

### Design Rules
[RP2040_T420_Thinkpad.kicad_dru](RP2040_T420_Thinkpad.kicad_dru) contains custom KiCad design rules matched
to JLCPCB's standard 2 layer capabilities (minimum track/space, hole sizes, annular rings, hole-to-hole
and hole-to-track clearances, silkscreen sizes, and a special clearance rule for the fine pitch USB-C pads).
KiCad loads this file automatically because it has the same name as the project. The design passes DRC
and ERC with no errors. The remaining DRC warnings are silkscreen pin 1 dots on pads, which JLCPCB trims
off, and the ERC warnings are harmless pin type notices from the imported EasyEDA symbols.

---

## Bill of Materials

All parts below are placed by JLCPCB. The JLCPCB/LCSC part numbers are stored in each schematic symbol's
**LCSC Part** field, so the BOM is generated automatically.

| Designator | Qty | Part | Description | LCSC # |
|---|:---:|---|---|---|
| U1 | 1 | RP2040 | Raspberry Pi microcontroller, QFN-56 | C2040 |
| U3 | 1 | W25Q128JVSIQTR | 16MB QSPI flash, SOIC-8 | C97521 |
| U2 | 1 | ABM8-272-T3 | 12 MHz crystal, 3.2 x 2.5mm | C20625731 |
| U4 | 1 | XC6206P332MR | 3.3V 200mA LDO regulator, SOT-23 | C5446 |
| D1 | 1 | USBLC6-2SC6 | USB ESD protection, SOT-23-6 | C7519 |
| Q1, Q2 | 2 | BSS138 | N-channel MOSFET level translator, SOT-23 | C427380 |
| USBC1 | 1 | TYPE-C-31-M-12 | USB-C receptacle (USB 2.0) | C165948 |
| SW1, SW2 | 2 | TS-1187A-B-A-B | 5.1 x 5.1mm SMD push button | C318884 |
| C1, C2 | 2 | 15pF | 0402 C0G capacitor | C1548 |
| C3, C4, C5, C6, C20 | 5 | 1uF | 0402 capacitor | C52923 |
| C7, C18 | 2 | 10uF | 0603 capacitor | C19702 |
| C19 | 1 | 2.2uF 16V | 0603 capacitor | C23630 |
| C8 - C17 | 10 | 100nF | 0402 capacitor | C1525 |
| R1, R2 | 2 | 27 ohm | 0402 resistor | C25100 |
| R3, R4 | 2 | 5.1k ohm | 0402 resistor | C25905 |
| R5, R7 | 2 | 1k ohm | 0402 resistor | C11702 |
| R8, R9, R10, R11 | 4 | 4.7k ohm | 0402 resistor | C25900 |
| R12 | 1 | 100k ohm | 0402 resistor | C25741 |
| R13, R14, R15 | 3 | 470 ohm | 0402 resistor | C25117 |

Not placed by JLCPCB: J1 (keyboard connector, see above), R6 (10k, not needed), J2 and J3 (optional
headers), H1 - H4 (mounting holes).

---

## Ordering from JLCPCB

The [production](production) folder has everything JLCPCB needs. It was created with the
**Fabrication Toolkit** plugin for KiCad (settings saved in
[fabrication-toolkit-options.json](fabrication-toolkit-options.json)).

| File | Upload as |
|---|---|
| `production/RP2040_T420_Thinkpad.zip` | Gerber and drill files (PCB order) |
| `production/bom.csv` | BOM file (assembly) |
| `production/positions.csv` | CPL / pick and place file (assembly) |

`designators.csv` and `netlist.ipc` are not needed by JLCPCB.

### PCB Options
- Layers: **2**
- PCB thickness: **1.0mm** (same price as 1.6mm)
- Surface finish: **lead free HASL** works fine with the 0.4mm pitch RP2040. ENIG gives flatter pads (nice for
  hand soldering the 0.5mm pitch keyboard connector) but costs about $25 more for 5 boards.
- Everything else can be left at the default settings.

### Assembly Options
- Turn on **PCB Assembly**, PCBA type **Economic**, assembly side **Top**.
- Upload `bom.csv` and `positions.csv`.
- Check that every part matched and is in stock. The RP2040, flash, crystal, BSS138s, USB-C connector, and
  switches are JLCPCB "Extended" parts, which adds a small loading fee for each one.
- Check the placement preview, especially pin 1 of U1, U3, U4, D1, Q1, Q2, and the crystal, and the
  orientation of USBC1.

### Cost
For reference, five assembled boards of the similar 30 pin 0.5mm pitch FPC version with lead free HASL,
Economic PCBA, and economy shipping cost **$60** in total (December 2026), about $12 per board.
Add the cost of the keyboard connectors from AliExpress.

---

## Hand Soldered Parts
After the boards arrive:
- **J1** - JAE AA01B-S040VA1 40 pin keyboard connector (**required**, see
  [Keyboard Connector](#keyboard-connector-j1))
- **J2** - 4 pin 0.1 inch header for SWD debugging (optional)
- **J3** - 2 pin 0.1 inch header for the keyboard power switch (optional)
- **R6** - 0603 10k ohm resistor (normally left off)

---

## Loading Firmware
1. Hold down the **Boot** button and plug the board into a computer with a USB-C cable
   (or hold Boot and press **Reset** if the cable is already plugged in).
2. Release Boot. The board appears as a USB drive named **RPI-RP2**.
3. Drag and drop a `.uf2` firmware file onto the drive. The board reboots and runs the new program.

A brand new board with blank flash always starts in the bootloader, so the Boot button is not needed the
first time. The firmware for this board will be added to this repository.

---

## Files in this Folder
| File | Description |
|---|---|
| `README.md` | This file |
| `RP2040_T420_Thinkpad.kicad_pro` | KiCad project file |
| `RP2040_T420_Thinkpad.kicad_sch` | KiCad schematic |
| `RP2040_T420_Thinkpad.kicad_pcb` | KiCad PCB layout |
| `RP2040_T420_Thinkpad.kicad_dru` | Custom design rules for JLCPCB |
| `fabrication-toolkit-options.json` | Fabrication Toolkit plugin settings |
| `production/` | Gerber zip, BOM, and CPL files for JLCPCB |
| `ERC.rpt`, `DRC.rpt` | KiCad electrical and design rule check reports |
| `KiCad_Schematic.jpg` | Picture of the schematic |
| `KiCad_Layout.jpg` | Picture of the PCB layout |
| `JLCPCB_Board.jpg` | JLCPCB render of the bare board |
| `JLCPCB_Assembled board.jpg` | JLCPCB 3D preview of the assembled board |

The schematic symbols and footprints that are not in KiCad's standard libraries were imported from
LCSC/EasyEDA with [easyeda2kicad](https://github.com/uPesy/easyeda2kicad.py), for example:
`easyeda2kicad --full --lcsc_id=C2040`

---

## Other Versions
The same RP2040 circuit is also available with a 30 pin FPC connector for other laptop keyboards:
- [30PinFPC_0p5Pitch](../30PinFPC_0p5Pitch) - 0.5mm pitch, top or bottom contact
- [30PinFPC_0p8Pitch](../30PinFPC_0p8Pitch) - 0.8mm pitch, bottom contact
- [30PinFPC_1p0Pitch](../30PinFPC_1p0Pitch) - 1.0mm pitch, top or bottom contact
