# RP2040 Laptop Keyboard Controller – 30 Pin, 0.8mm Pitch FPC

This folder contains the complete KiCad design and the JLCPCB fabrication/assembly files for a small
USB keyboard controller built around the Raspberry Pi RP2040 microcontroller. It is meant to replace a
Teensy or Pi Pico + port expander when converting an old laptop keyboard into a stand-alone USB keyboard.

The board plugs directly into a laptop keyboard's flat flex cable (FPC/FFC) using a **30 pin, 0.8mm pitch**
connector. This connector is **bottom contact**: the cable must be inserted with its exposed contacts
facing down toward the circuit board. Every one of the 30 FPC pins is wired to its own RP2040 GPIO, so any
keyboard matrix with up to 30 row/column lines can be scanned without a port expander. The board is powered and connected to the computer through a USB-C connector.

For keyboards with 28 or fewer pins, the cable can be shifted over in the connector to free up two GPIOs,
which are brought out to a header together with 3.3V, 5V and ground for adding a PS/2 touchpad.

All parts except the optional headers are surface mount and are placed by JLCPCB using their
**Economic PCBA** service.

| Bare board (JLCPCB render) | Assembled board (JLCPCB 3D assembly preview) |
|:---:|:---:|
| ![JLCPCB bare board](JLCPCB_Board.jpg) | ![JLCPCB assembled board](JLCPCB_Assembled%20board.jpg) |

---

## Contents
1. [Features](#features)
2. [Schematic](#schematic)
3. [Circuit Description](#circuit-description)
4. [FPC Connector Pinout](#fpc-connector-pinout)
5. [Headers and Test Points](#headers-and-test-points)
6. [PCB Layout](#pcb-layout)
7. [Bill of Materials](#bill-of-materials)
8. [Ordering from JLCPCB](#ordering-from-jlcpcb)
9. [Hand Soldered Parts](#hand-soldered-parts)
10. [Loading Firmware](#loading-firmware)
11. [Files in this Folder](#files-in-this-folder)
12. [Other Versions](#other-versions)

---

## Features
| Item | Description |
|---|---|
| Microcontroller | Raspberry Pi RP2040, dual core Arm Cortex-M0+, 133 MHz |
| Program memory | Winbond W25Q128JV, 16 MByte (128 Mbit) QSPI flash |
| Clock | 12 MHz crystal (Abracon ABM8-272-T3) |
| USB | USB-C receptacle, USB 1.1 Full Speed (12 Mbps), 5.1k CC pull-downs, ESD protection |
| Power | XC6206 3.3 volt LDO regulator (200mA) powered from USB VBUS |
| Keyboard connector | JUSHUO AFC08-S30FCA-00, 30 pin, 0.8mm pitch, right angle, bottom contact, slide lock |
| I/O | GPIO0 - GPIO29 routed to FPC pins 1 - 30 |
| Buttons | BOOT (enter USB bootloader) and RESET |
| Headers (optional) | J1: GP0, GP1, 3.3V, GND (touchpad or auxiliary I/O) - J2: 5V - J3: SWD debug (SWCLK, GND, SWDIO, RUN) |
| Touchpad support | PS/2 clock/data on GP0/GP1 when the keyboard cable has 28 or fewer pins |
| PCB | 2 layer, 1.0mm thick, lead free HASL, 36.7mm x 56.4mm, four 2.7mm (M2.5) mounting holes |
| Design tool | KiCad 10 |

---

## Schematic

![KiCad schematic](KiCad_Schematic.jpg)

The full schematic is in [RP2040_30PinFPC0p8.kicad_sch](RP2040_30PinFPC0p8.kicad_sch).
The design closely follows Raspberry Pi's *Hardware design with RP2040* minimal design example, with the
GPIO header replaced by the 30 pin FPC connector.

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
whole board. It can supply 200mA, which is plenty for the RP2040, the flash, and a keyboard matrix.
- Input capacitors: **C3** (1uF) and **C18** (10uF)
- Output capacitors: **C7** (10uF) and **C4** (1uF)

> The 3.3 volt regulator should not be used to power anything large from the FPC connector.
> The FPC connector carries only GPIO signals and ground.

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

## FPC Connector Pinout

**J4** (JUSHUO AFC08-S30FCA-00) is a 30 pin, 0.8mm pitch, right angle connector with a slide lock.
To insert a cable, pull the slider on the front of the connector out, push the cable all
the way in, and press the slider back in to clamp it.
Pin 1 and pin 30 are marked on the silkscreen. The two metal mounting tabs (pins 31 and 32) are grounded.

### Bottom Contact Cable Orientation
This connector has contacts on the **bottom only**, so the keyboard cable has to go in with its exposed
(silver or gold) contacts **facing down toward the circuit board**. Bottom contact was chosen because it is
the type most often found on laptop keyboard cables.

Before mounting the board in an enclosure, route the keyboard cable to the connector and check that it
can reach with its contacts facing the PCB. Depending on how the cable has to fold or twist to get there,
keyboard pin 1 may land on FPC pin 30 instead of FPC pin 1. That is fine: just reverse the pin list in the
firmware.

If a keyboard uses a cable with contacts that must face up, JUSHUO makes a top contact version of this
connector (AFC08-S30ECC-00, JLCPCB C262337). The footprint used on this board came from that same
connector family (AFC08-S30ECA-00), so the top contact part should fit the same pads. Compare the two
datasheets before ordering, then change J4's **LCSC Part** field and regenerate the production files.

Each FPC pin is connected to the GPIO with the next lower number:

| FPC Pin | RP2040 GPIO | FPC Pin | RP2040 GPIO | FPC Pin | RP2040 GPIO |
|:---:|:---:|:---:|:---:|:---:|:---:|
| 1 | GPIO0 | 11 | GPIO10 | 21 | GPIO20 |
| 2 | GPIO1 | 12 | GPIO11 | 22 | GPIO21 |
| 3 | GPIO2 | 13 | GPIO12 | 23 | GPIO22 |
| 4 | GPIO3 | 14 | GPIO13 | 24 | GPIO23 |
| 5 | GPIO4 | 15 | GPIO14 | 25 | GPIO24 |
| 6 | GPIO5 | 16 | GPIO15 | 26 | GPIO25 |
| 7 | GPIO6 | 17 | GPIO16 | 27 | GPIO26 (ADC0) |
| 8 | GPIO7 | 18 | GPIO17 | 28 | GPIO27 (ADC1) |
| 9 | GPIO8 | 19 | GPIO18 | 29 | GPIO28 (ADC2) |
| 10 | GPIO9 | 20 | GPIO19 | 30 | GPIO29 (ADC3) |

Notes:
- If a keyboard cable ends up reversed (keyboard pin 1 lands on FPC pin 30), nothing needs to change on
  the board. Just reverse the pin list in the firmware (see
  [Bottom Contact Cable Orientation](#bottom-contact-cable-orientation)).
- If the keyboard has fewer than 30 signals, the unused GPIOs are simply left unconnected at the
  keyboard end of the cable.
- GPIO0 and GPIO1 are also brought out to J1 (see below). If the keyboard uses FPC pins 1 and 2, do not
  connect anything else to J1's GP0 and GP1 pins.

### Keyboards with 28 or Fewer Pins
A narrower keyboard cable does not need a different connector. A cable with 28 or fewer contacts can be
inserted into the 30 pin connector **pushed all the way to the right** (toward pin 30), so its contacts
land on FPC pins 3 - 30 and leave FPC pins 1 and 2 empty. The slide lock still clamps the cable firmly.

This frees **GPIO0 and GPIO1** for other uses through header J1, for example a PS/2 touchpad
(see [Adding a PS/2 Touchpad](#adding-a-ps2-touchpad)). In the firmware, the keyboard's pin 1 then maps
to GPIO2, pin 2 to GPIO3, and so on.

Take care to line the cable up so each contact sits squarely on one connector pin before closing the
lock, and check it with a magnifier. A cable shifted by half a pin will short adjacent lines.

---

## Headers and Test Points

| Ref | Pins | Use |
|---|---|---|
| **J1** | GP1, GP0, 3.3V, GND | Auxiliary I/O. Usable when the keyboard cable is shifted off FPC pins 1 and 2 (see [Keyboards with 28 or Fewer Pins](#keyboards-with-28-or-fewer-pins)). Its main purpose is a PS/2 clock/data bus to a touchpad, powered from the 3.3V pin. GP0/GP1 can also be used for a UART (serial debug messages) or Caps Lock / Num Lock LEDs. |
| **J2** | 5V | USB VBUS supply. Powers a 5 volt touchpad, together with a level translator for the clock and data lines. |
| **J3** | SWCLK, GND, SWDIO, RUN | Serial Wire Debug header. Pins 1-3 are in the same order as the Raspberry Pi Pico debug pins, so a Raspberry Pi Debug Probe or picoprobe cable plugs straight on. Pin 4 (RUN) lets the probe reset the chip. |

All three headers use standard 0.1 inch (2.54mm) through-hole pads and are **not installed by JLCPCB**.
Solder in header pins or wires only if you need them.

### Adding a PS/2 Touchpad
Many laptop touchpads use a PS/2 style interface: a **clock** line, a **data** line, power, and ground.
Both signal lines are open-drain, so either end can pull them low and pull-up resistors hold them high.
J1 and J2 provide everything needed to add one of these touchpads alongside the keyboard:

**3.3 volt touchpad**
| Touchpad | Controller board |
|---|---|
| Clock | J1 GP0 |
| Data | J1 GP1 |
| VCC | J1 3.3V |
| GND | J1 GND |

The RP2040's internal pull-ups can be enabled in firmware. For long wires or noisy setups, add external
4.7k - 10k pull-ups from clock and data to 3.3V.

**5 volt touchpad**

Many older touchpads need 5 volts. Power the touchpad from **J2 (5V)** and **J1 GND**, but **do not
connect its clock and data lines directly to GP0/GP1**. The RP2040's I/O pins are not 5 volt tolerant.
Use a small bidirectional level translator between them, such as a common BSS138 two-channel level
shifter module, or two BSS138 MOSFETs wired as follows for each line:
- Gate to 3.3V
- Source to GP0 (or GP1), with a 10k pull-up to 3.3V
- Drain to the touchpad clock (or data), with a 10k pull-up to 5V

The translator's 3.3V side is powered from J1 and its 5V side from J2.

**Current limits:** the XC6206 regulator supplies at most 200mA for the whole board at 3.3 volts. The 5 volt
pin is USB VBUS, which a USB port normally limits to 500mA. A touchpad typically draws only a few mA to tens
of mA, so either supply has plenty of margin.

---

## PCB Layout

![KiCad layout](KiCad_Layout.jpg)

The layout is in [RP2040_30PinFPC0p8.kicad_pcb](RP2040_30PinFPC0p8.kicad_pcb).

### Board Construction
- 2 copper layers, **1.0mm** thick FR-4
- 36.7mm x 56.4mm with four M2.5 mounting holes (2.1mm wider than the 0.5mm version to fit the wider
  connector). The lower two mounting holes are above the FPC connector to keep the board short.
- USB-C connector on the top edge (it overhangs the edge by 0.7mm so the plug seats fully)
- FPC connector on the bottom edge so the keyboard cable enters straight in

### Copper Pours
- **Bottom layer:** a solid ground plane under the whole board. Almost all signal traces are on the top
  layer so this plane stays unbroken, which gives every signal a clean return path.
- **Top layer:** a 3.3 volt pour fills the open areas and feeds the RP2040's many 3.3V pins.
- **Top layer ground pour across the lower part of the board:** the crystal, its load capacitors, R7, and
  the FPC connector's ground tabs sit on a top layer ground area (it has priority over the 3.3V pour), so
  the 12 MHz oscillator is surrounded by ground.
- 45 ground vias tie the top ground areas and component ground pads to the bottom plane. Nine of them
  are inside the RP2040's exposed pad to give the chip a solid ground connection.
- The few signals that have to cross other traces (1.1V, CC1/CC2, RUN, SWD, SWCLK, GP1) drop to the bottom
  layer for a short jump only.

### Trace Widths
| Nets | Width |
|---|---|
| Signals (GPIO, QSPI, crystal, SWD, CC) | 0.2mm |
| 3.3V and 1.1V branches | 0.4 - 0.5mm, necked down to 0.2mm at the RP2040 pins |
| 5V (VBUS to regulator) | 0.4 - 0.5mm |
| USB D+ / D- differential pair | 0.8mm wide with 0.15mm spacing |

The USB pair uses the same 0.8mm / 0.15mm geometry as Raspberry Pi's minimal design example, which
gives approximately 90 ohm differential impedance on a 1.0mm thick 2 layer board. At USB Full Speed
(12 Mbps) the impedance is not critical, but it costs nothing to match it.

### Placement Notes
- The decoupling capacitors surround the RP2040 as close to their pins as possible.
- The crystal is directly below XIN/XOUT (pins 20 and 21) to keep those traces short with no vias.
- The flash is next to the QSPI pins at the upper left corner of the RP2040.
- R1/R2 are at the RP2040 end of the USB pair, D1 is at the connector end.

### Design Rules
[RP2040_30PinFPC0p8.kicad_dru](RP2040_30PinFPC0p8.kicad_dru) contains custom KiCad design rules matched
to JLCPCB's standard 2 layer capabilities (minimum track/space, hole sizes, annular rings, hole-to-hole
and hole-to-track clearances, silkscreen sizes, and a special clearance rule for the fine pitch USB-C pads).
KiCad loads this file automatically because it has the same name as the project. The design passes DRC
with no errors. The remaining warnings are silkscreen pin 1 dots on pads, which JLCPCB trims off.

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
| USBC1 | 1 | TYPE-C-31-M-12 | USB-C receptacle (USB 2.0) | C165948 |
| J4 | 1 | AFC08-S30FCA-00 | 30 pin 0.8mm FPC connector, bottom contact, slide lock | C262699 |
| SW1, SW2 | 2 | TS-1187A-B-A-B | 5.1 x 5.1mm SMD push button | C318884 |
| C1, C2 | 2 | 15pF | 0402 C0G capacitor | C1548 |
| C3, C4, C5, C6 | 4 | 1uF | 0402 capacitor | C52923 |
| C7, C18 | 2 | 10uF | 0603 capacitor | C19702 |
| C8 - C17 | 10 | 100nF | 0402 capacitor | C1525 |
| R1, R2 | 2 | 27 ohm | 0402 resistor | C25100 |
| R3, R4 | 2 | 5.1k ohm | 0402 resistor | C25905 |
| R5, R7 | 2 | 1k ohm | 0402 resistor | C11702 |

Not placed by JLCPCB: R6 (10k, not needed), J1, J2, J3 (optional headers), H1 - H4 (mounting holes).

---

## Ordering from JLCPCB

The [production](production) folder has everything JLCPCB needs. It was created with the
**Fabrication Toolkit** plugin for KiCad (settings saved in
[fabrication-toolkit-options.json](fabrication-toolkit-options.json)).

| File | Upload as |
|---|---|
| `production/RP2040_30PinFPC0p8.zip` | Gerber and drill files (PCB order) |
| `production/bom.csv` | BOM file (assembly) |
| `production/positions.csv` | CPL / pick and place file (assembly) |

`designators.csv` and `netlist.ipc` are not needed by JLCPCB.

### PCB Options
- Layers: **2**
- PCB thickness: **1.0mm** (same price as 1.6mm)
- Surface finish: **lead free HASL** works fine with the 0.4mm pitch RP2040 and 0.8mm pitch FPC
  connector. ENIG gives flatter pads but costs about $25 more for 5 boards.
- Everything else can be left at the default settings.

### Assembly Options
- Turn on **PCB Assembly**, PCBA type **Economic**, assembly side **Top**.
- Upload `bom.csv` and `positions.csv`.
- Check that every part matched and is in stock. The RP2040, flash, crystal, FPC connector, USB-C
  connector, and switches are JLCPCB "Extended" parts, which adds a small loading fee for each one.
- Check the placement preview, especially pin 1 of U1, U3, U4, D1, and the crystal, and the
  orientation of J4 and USBC1.

### Cost
For reference, five assembled boards of the nearly identical 0.5mm pitch version with lead free HASL,
Economic PCBA, and economy shipping cost **$60** in total (December 2026), about $12 per board.

### Why this FPC Connector?
Several 30 pin 0.8mm connectors are in the JLCPCB library, but some of them can only be placed with
JLCPCB's more expensive **Standard PCBA** service, which also has a larger minimum board size and an extra
fee. The JUSHUO AFC08 series is listed for **Economic** assembly and has good stock, so the whole board can
still be built with Economic PCBA. When choosing a substitute part, check that its JLCPCB page lists
*PCBA Type: Economic and Standard*.

---

## Hand Soldered Parts
After the boards arrive, solder these only if you need them:
- **J1** - 4 pin 0.1 inch header (GP1, GP0, 3.3V, GND), for a 3.3V touchpad or other auxiliary use
- **J2** - 1 pin header or wire for the 5V test point, for a 5V touchpad
- **J3** - 4 pin 0.1 inch header for SWD debugging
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
| `RP2040_30PinFPC0p8.kicad_pro` | KiCad project file |
| `RP2040_30PinFPC0p8.kicad_sch` | KiCad schematic |
| `RP2040_30PinFPC0p8.kicad_pcb` | KiCad PCB layout |
| `RP2040_30PinFPC0p8.kicad_dru` | Custom design rules for JLCPCB |
| `fabrication-toolkit-options.json` | Fabrication Toolkit plugin settings |
| `production/` | Gerber zip, BOM, and CPL files for JLCPCB |
| `KiCad_Schematic.jpg` | Picture of the schematic |
| `KiCad_Layout.jpg` | Picture of the PCB layout |
| `JLCPCB_Board.jpg` | JLCPCB render of the bare board |
| `JLCPCB_Assembled board.jpg` | JLCPCB 3D preview of the assembled board |

The schematic symbols and footprints that are not in KiCad's standard libraries were imported from
LCSC/EasyEDA with [easyeda2kicad](https://github.com/uPesy/easyeda2kicad.py), for example:
`easyeda2kicad --full --lcsc_id=C2040`

---

## Other Versions
The same circuit is also available with other FPC connectors. Choose the folder that matches your
keyboard cable's pitch:
- [30PinFPC_0p5Pitch](../30PinFPC_0p5Pitch) - 0.5mm pitch, top or bottom contact
- [30PinFPC_1p0Pitch](../30PinFPC_1p0Pitch) - 1.0mm pitch, top or bottom contact
