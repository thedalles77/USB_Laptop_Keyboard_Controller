# RP2354 Laptop Keyboard Controller with 2x20 Header

> **Status: this board has been designed but not yet built or tested.**
> The design follows Raspberry Pi's RP2350 minimal design and passes ERC and DRC with no errors,
> but no boards have been assembled yet. This note will be removed once a board has been tested.

This folder contains the complete KiCad design and the JLCPCB fabrication/assembly files for a small
USB keyboard controller built around the Raspberry Pi **RP2354B** microcontroller. It is meant to replace a
Teensy or Pi Pico + port expander when converting an old laptop keyboard into a stand-alone USB keyboard.

Instead of a built-in FPC connector, this board has a **2 x 20 pin, 0.1 inch (2.54mm) header footprint**
(J5) wired to 40 GPIOs. The header is not installed by JLCPCB. The user solders on an inexpensive
**FPC adapter board** that matches their keyboard cable. This solves several problems with one board:

- **Any pitch:** 0.5mm, 0.8mm, 1.0mm, or anything else. You just need an adapter board with the right connector.
  Some laptop keyboards, such as the HP Envy x360 with its 40 pin 0.8mm cable, use connectors that are hard
  to find.
- **Any pin count** up to 40.
- **Keyboards with two cables**, which can use two adapter boards wired to different header pins.

The RP2354B has 48 GPIOs, so with all 40 header pins in use, eight more (GPIO0 - GPIO7) are brought out to a
separate header for a touchpad, LEDs, or other uses. The RP2354B also has 2MB of flash memory built into the
package, so there is no separate flash chip. The board is powered and connected to the computer through a
USB-C connector.

All parts except the headers are surface mount and are placed by JLCPCB using their
**Economic PCBA** service.

| Bare board (JLCPCB render) | Assembled board (JLCPCB 3D assembly preview) |
|:---:|:---:|
| ![JLCPCB bare board](JLCPCB_Board.jpg) | ![JLCPCB assembled board](JLCPCB_Assembled%20board.jpg) |

![JLCPCB assembled board, angled view](JLCPCB_Assembled%20board%202.jpg)

---

## Contents
1. [Features](#features)
2. [Schematic](#schematic)
3. [Circuit Description](#circuit-description)
4. [2x20 Keyboard Header (J5)](#2x20-keyboard-header-j5)
5. [FPC Adapter Boards and the Pin Numbering Problem](#fpc-adapter-boards-and-the-pin-numbering-problem)
6. [Other Headers](#other-headers)
7. [PCB Layout](#pcb-layout)
8. [Bill of Materials](#bill-of-materials)
9. [Ordering from JLCPCB](#ordering-from-jlcpcb)
10. [Hand Soldered Parts](#hand-soldered-parts)
11. [Loading Firmware](#loading-firmware)
12. [Files in this Folder](#files-in-this-folder)
13. [Other Versions](#other-versions)

---

## Features
| Item | Description |
|---|---|
| Microcontroller | Raspberry Pi RP2354B, dual core Arm Cortex-M33 or Hazard3 RISC-V, 150 MHz, 520KB RAM, QFN-80 |
| Program memory | 2 MByte flash inside the RP2354B package (no external flash chip) |
| Clock | 12 MHz crystal (Abracon ABM8-272-T3) |
| USB | USB-C receptacle, USB 1.1 Full Speed (12 Mbps), 5.1k CC pull-downs, ESD protection |
| Power | XC6206 3.3 volt LDO regulator (200mA) powered from USB VBUS. 1.1 volt core supply from the RP2354B's internal switching regulator |
| Keyboard connection | J5: 2 x 20, 0.1 inch (2.54mm) through-hole header footprint, GPIO8 - GPIO47, for a user installed FPC adapter board |
| Buttons | BOOT (enter USB bootloader) and RESET |
| Headers (optional) | J1: GPIO0 - GPIO7 - J2: 5V, GND - J3: SWD debug (SWCLK, GND, SWDIO, RUN) - J4: 3.3V, GND |
| Touchpad support | Eight free GPIOs on J1 plus 3.3V and 5V power on J4 and J2, no matter how many keyboard pins are used |
| PCB | 2 layer, 1.0mm thick, lead free HASL, 55.1mm x 69.0mm, four 2.7mm (M2.5) mounting holes |
| Design tool | KiCad 10 |

---

## Schematic

![KiCad schematic](Schematic.jpg)

The full schematic is in [RP2354_2x20_Header.kicad_sch](RP2354_2x20_Header.kicad_sch).
The design was started from Raspberry Pi's *Hardware design with RP2350* minimal design example for the
80 pin RP2350B. The QSPI flash and the PSRAM option were removed (the RP2354B has its flash built in), the
GPIO header was replaced by the 2 x 20 keyboard header, and the USB-C, regulator, and button circuits from the
RP2040 boards in this repository were added. The circuit is identical to the
[RP2354 40 pin 0.5mm FPC board](../40PinFPC_0p5Pitch) except that the FPC connector is replaced by J5.

---

## Circuit Description

### USB-C Connector (USBC1)
USBC1 is a 16 pin USB 2.0 type C receptacle (TYPE-C-31-M-12). Only the USB 2.0 signals are used:
- **VBUS** (A4/B9 and B4/A9) supplies 5 volts to the board.
- **D+ / D-** from both sides of the connector (A6/B6 and A7/B7) are tied together so the cable works in
  either orientation.
- **CC1 and CC2** each have a 5.1k ohm pull-down resistor (**R4, R6**). This tells a USB-C host or a
  USB-C power supply that the board is a device (sink) and that it should turn on 5 volts. Without these
  resistors, a USB-C to USB-C cable will not power the board.
- **SBU1 and SBU2** are not used.
- The four shell tabs and the GND pins are connected to the ground plane.

### ESD Protection (D1)
**D1** (USBLC6-2SC6) is a low capacitance ESD protection array placed right next to the USB connector.
It clamps static discharges on D+, D- and VBUS before they can reach the RP2354B.

### USB Series Resistors (R7, R8)
**R7** and **R8** are 27 ohm resistors in series with the D+ and D- lines, located close to the RP2354B.
Raspberry Pi specifies 27 ohms to match the chip's USB driver impedance to the cable.

### 3.3 Volt Regulator (U4)
**U4** (XC6206P332MR) is a low dropout regulator that converts the 5 volt VBUS to 3.3 volts for the
whole board. It can supply 200mA, which is plenty for the RP2354B and a keyboard matrix.
- Input capacitors: **C23** (10uF) and **C5** (1uF)
- Output capacitors: **C25** (10uF) and **C24** (1uF)
- **C19** (10uF) is an extra bulk capacitor on the 3.3 volt supply next to the RP2354B.

### RP2354B Power and Decoupling (U1)
The RP2354B runs from 3.3 volts and makes its own 1.1 volt core supply:
- **3.3 volts** feeds the eight IOVDD pins, the ADC (ADC_AVDD), the USB transceiver and OTP memory
  (USB_OTP_VDD), the internal flash interface (QSPI_IOVDD), and the input of the core regulator (VREG_VIN).
- **1.1 volts** for the digital core (DVDD) is made by the RP2354B's internal **switching** regulator.
  This is different from the RP2040, which uses a simple linear regulator.

Decoupling capacitors are placed as close as possible to the power pins:
- **100nF** capacitors on each power pin: ten on 3.3 volts (C12 - C18, C20 - C22, one per IOVDD pin, one on
  ADC_AVDD, and one shared by USB_OTP_VDD and QSPI_IOVDD as in Raspberry Pi's design) and three on the
  1.1 volt DVDD pins (C8, C10, C11)
- **C19** (10uF) bulk capacitor on 3.3 volts

The large exposed pad under the chip (pin 81) is the RP2354B's ground connection.

### Core Voltage Switching Regulator (L1, C6, C7, R3, C9)
The internal switching regulator needs a few external parts, copied exactly from Raspberry Pi's design:
- **L1** (Abracon AOTA-B201610S3R3-101-T, 3.3uH) is the regulator's inductor, between VREG_LX and the
  1.1 volt supply. This inductor is **polarity marked**. Raspberry Pi specifies its orientation, and the
  dot on the part must line up with the dot on the silkscreen.
- **C6** (4.7uF) is the input capacitor on VREG_VIN. It handles the large switching currents.
- **C7** (4.7uF) is the output capacitor on the 1.1 volt supply.
- **R3** (33 ohm) and **C9** (4.7uF) form an RC filter that supplies clean 3.3 volts to the regulator's
  analog section (VREG_AVDD).

These parts and their copper are placed exactly as in Raspberry Pi's layout, because switching regulator
performance depends on short, tight connections.

### Internal Flash and the QSPI Pins
The RP2354B's 2MB flash is inside the package and is connected internally to the QSPI pins, so:
- **QSPI_SD0 - SD3 and QSPI_SCLK** are left unconnected (no-connect flags in the schematic).
- **QSPI_IOVDD** is still connected to 3.3 volts with its decoupling capacitor. It powers the interface
  to the internal flash.
- **QSPI_SS** is used for the Boot button (below).

### Boot Button (SW2) and R5
The RP2354B decides at power up or reset whether to run the program in flash or enter its built in
USB bootloader. It does this by looking at the flash chip select line (QSPI_SS):
- **SW2 (Boot)** connects QSPI_SS to ground through **R5** (1k ohm). Holding Boot while plugging in the
  USB cable, or while pressing Reset, starts the USB bootloader. The board then shows up on the computer
  as a USB drive named **RP2350**.
- R5 is placed right next to the QSPI_SS pin. This keeps the trace to the button from loading the internal
  flash's chip select line when the button is not pressed.
- No pull-up is needed on QSPI_SS. The RP2354B has one inside.

### Crystal Oscillator (X1)
**X1** is a 12 MHz crystal, the frequency the RP2354B's bootloader and the standard Pico SDK expect.
- **C3** and **C4** (15pF) are the crystal load capacitors.
- **R2** (1k ohm) in series with XOUT limits the drive level into the small 3.2 x 2.5mm crystal, as
  recommended by Raspberry Pi for this crystal.

### Reset Button (SW1)
**SW1 (Reset)** pulls the RP2354B's **RUN** pin to ground. The RUN pin has an internal pull-up, so no
external resistor is needed. RUN is also brought out to J3 so a debug probe can reset the chip.

### Mounting Holes
**H1 - H4** are 2.7mm non-plated holes for M2.5 screws, spaced 46.1mm x 46.9mm.

---

## 2x20 Keyboard Header (J5)

**J5** is a 2 x 20, 0.1 inch (2.54mm) pitch through-hole footprint (1.0mm holes) along the bottom edge
of the board. Each of the 40 pads is wired to its own RP2354B GPIO, GPIO8 through GPIO47. The
**silkscreen next to every pad shows its GPIO number**:

```
 Top row:     8  10  12  14  16  18  20  22  24  26  28  30  32  34  36  38  40  42  44  46
 Bottom row:  9  11  13  15  17  19  21  23  25  27  29  31  33  35  37  39  41  43  45  47
```

- The top row is the even GPIOs (8, 10, 12 ... 46) and the bottom row is the odd GPIOs (9, 11, 13 ... 47).
- Each vertical pair of pads is two consecutive GPIOs: 8/9, 10/11, and so on up to 46/47.
- GPIO40 - GPIO47 can also be used as analog inputs (ADC0 - ADC7).

J5's KiCad pin numbers are the standard ones for a 2 x 20 header. **Pin 1** (the square pad) is at the
bottom left and is **GPIO9**. Pin 2 is above it (GPIO8), pin 3 is GPIO11, pin 4 is GPIO10, and so on.
So J5 pin numbers do not simply equal GPIO number minus 7. This doesn't matter in practice, because
the firmware only uses GPIO numbers, and the GPIO numbers are printed on the board. See the next section.

GPIO0 - GPIO7 are **not** on J5. They are always free on header J1, no matter which keyboard is connected.

---

## FPC Adapter Boards and the Pin Numbering Problem

### Typical FPC Adapter Board
FPC to 0.1 inch adapter boards are sold very cheaply on AliExpress, Amazon, and eBay in many pitches and
pin counts. The one below is a 40 pin, 0.5mm pitch adapter. Its 2 x 20 header holes have the same 0.1 inch
spacing as J5, so it can be soldered directly onto this board using a strip of 2 x 20 header pins.

![Typical FPC adapter board](Typical%20FPC%20Adapter%20Board.jpg)

The best way to mount an adapter board is on top of the controller board, with its header holes lined up
with J5 and **its FPC connector hanging out past the bottom edge** of the controller board, as in the
picture above (header holes at the top, FPC connector at the bottom). That keeps the adapter clear of the
crystal and other parts, and the keyboard cable plugs straight in from below.

A 2 x 20 female socket can be soldered to J5 instead of pins, so an adapter board with male pins can be
unplugged and swapped for a different keyboard.

Smaller adapter boards (for example 30 or 32 pins) also fit. Line up the adapter's header holes with any
group of J5 pads, and record which GPIOs it lands on. For a keyboard with two cables, use two adapter boards
on different parts of J5, or wire a second adapter to J5 with short jumper wires.

### The Pin Numbering Problem
There is **no industry standard** for which end of an FPC connector is pin 1. Different connector
manufacturers, adapter board makers, and laptop makers number them from different ends:

- On the adapter board above, **pin 1 is on the right**. The FPC connector is labeled 10, 20, 30 counting
  from right to left, and the header holes are numbered 1 and 2 at the right end up to 39 and 40 at the left end.
- On all of my other controller boards in this repository, FPC **pin 1 is on the left**.
- Laptop keyboard cables and service manuals use either convention, and some don't mark pin 1 at all.

On top of that, J5's own KiCad pin numbers (pin 1 = GPIO9, pin 2 = GPIO8) don't follow the GPIO numbers
in order.

**None of this matters**, because the keyboard firmware only deals with **GPIO numbers**. The matrix
decoding program finds which GPIOs are connected to which keys, and the final firmware lists the row and
column GPIOs. Nothing in the software needs to know the FPC pin numbers or the J5 pin numbers.

### Example: the Adapter Board Above Mounted on J5
With the adapter on top of the controller board, header holes lined up with J5, and the FPC connector
hanging past the bottom edge as recommended:

- The adapter's **top row** (even pins 2, 4 ... 40) sits on J5's top row (GPIO 46, 44 ... 8).
- The adapter's **bottom row** (odd pins 1, 3 ... 39) sits on J5's bottom row (GPIO 47, 45 ... 9).

If the adapter's FPC pins are wired to the header holes with the same numbers, as the silkscreen
suggests, then:

**Adapter FPC pin *n* = GPIO (48 - *n*)**

| Adapter FPC pin | GPIO | Adapter FPC pin | GPIO |
|:---:|:---:|:---:|:---:|
| 1 | GPIO47 | 21 | GPIO27 |
| 2 | GPIO46 | 22 | GPIO26 |
| 3 | GPIO45 | 23 | GPIO25 |
| 10 | GPIO38 | 30 | GPIO18 |
| 11 | GPIO37 | 31 | GPIO17 |
| 20 | GPIO28 | 40 | GPIO8 |

Check this with a multimeter on your own adapter board before relying on it. A different adapter, or the same
adapter mounted another way, will give a different mapping. In every case, the GPIO numbers printed on the
controller board are what the firmware uses.

---

## Other Headers

| Ref | Pins | Use |
|---|---|---|
| **J1** | GPIO0 - GPIO7 (2 x 4) | Auxiliary I/O, always available. The silkscreen next to each pin shows its GPIO number: the left column is GPIO1, 3, 5, 7 and the right column is GPIO0, 2, 4, 6. Use it for a PS/2 touchpad clock and data, Caps Lock / Num Lock LEDs, a UART for serial debug messages, or anything else. |
| **J2** | 5V, GND | USB VBUS supply. Powers a 5 volt touchpad. |
| **J3** | SWCLK, GND, SWDIO, RUN | Serial Wire Debug header. Pins 1-3 (SWCLK at the square pad) are in the same order as the Raspberry Pi Pico debug pins, so a Raspberry Pi Debug Probe cable plugs straight on. Pin 4 (RUN) lets the probe reset the chip. |
| **J4** | 3.3V, GND | 3.3 volt supply for a touchpad or other circuits. |

All headers use standard 0.1 inch (2.54mm) through-hole pads and are **not installed by JLCPCB**.
Solder in header pins or wires only if you need them.

### Adding a PS/2 Touchpad
Many laptop touchpads use a PS/2 style interface: a **clock** line, a **data** line, power, and ground.
Both signal lines are open-drain, so either end can pull them low and pull-up resistors hold them high.
On this board the touchpad never competes with the keyboard for pins.

**3.3 volt touchpad**
| Touchpad | Controller board |
|---|---|
| Clock | J1 GPIO0 (or any J1 pin) |
| Data | J1 GPIO1 (or any J1 pin) |
| VCC | J4 3.3V |
| GND | J4 GND |

The RP2354B's internal pull-ups can be enabled in firmware. For long wires or noisy setups, add external
4.7k - 10k pull-ups from clock and data to 3.3V.

**5 volt touchpad**

Many older touchpads need 5 volts. Power the touchpad from **J2 (5V and GND)**. The RP2354B's GPIOs
are 5 volt tolerant only while the chip is powered, so the safest way to connect a 5 volt touchpad's clock
and data lines is through a small bidirectional level translator, such as a common BSS138 two-channel
level shifter module, or two BSS138 MOSFETs wired as follows for each line:
- Gate to 3.3V
- Source to the J1 GPIO pin, with a 4.7k pull-up to 3.3V
- Drain to the touchpad clock (or data), with a 4.7k pull-up to 5V

The translator's 3.3V side is powered from J4 and its 5V side from J2.

**Current limits:** the XC6206 regulator supplies at most 200mA for the whole board at 3.3 volts. The 5 volt
pin is USB VBUS, which a USB port normally limits to 500mA. A touchpad typically draws only a few mA to tens
of mA, so either supply has plenty of margin.

---

## PCB Layout

![KiCad layout](Layout.jpg)

The layout is in [RP2354_2x20_Header.kicad_pcb](RP2354_2x20_Header.kicad_pcb).

### Board Construction
- 2 copper layers, **1.0mm** thick FR-4
- 55.1mm x 69.0mm with four M2.5 mounting holes, inside JLCPCB's lowest price size (100mm x 100mm)
- USB-C connector on the top edge, overhanging the edge so the plug seats fully
- J5 (2 x 20 keyboard header) along the bottom edge, so an adapter board can hang off the edge
- Header J1 (GPIO0 - 7), the Boot button, and J2 (5V) on the upper left. J4 (3.3V) on the upper right.
  The Reset button and J3 (SWD) on the right side.

### Copper Pours
- **Bottom layer:** a solid ground plane under the whole board. All the GPIO traces are on the top layer so
  this plane stays unbroken, which gives every signal a clean return path.
- **Top layer:** a 3.3 volt pour fills the open areas and feeds the RP2354B's many 3.3V pins.
- **Top layer ground island under the crystal:** the crystal, its load capacitors, and R2 sit on a small
  ground pour so the 12 MHz oscillator is surrounded by ground.
- **Core regulator area:** the small VREG_LX, 1.1V, 3.3V and ground pours around L1, C6 and C7, the 1.1V
  pour inside the ring of pins under U1, and the keep-out areas around them are kept exactly as in
  Raspberry Pi's layout.
- 40 ground vias tie the top ground areas and component ground pads to the bottom plane, and nine more
  vias inside the RP2354B's exposed pad give the chip a solid ground connection.
- The 1.1 volt supply reaches the DVDD pins through 0.6mm traces on the bottom layer (9 vias), and a few
  signals that have to cross other traces (SWCLK, SWDIO, RUN, CC1, CC2) drop to the bottom layer for a
  short jump only.

### Trace Widths
| Nets | Width |
|---|---|
| Signals (all 48 GPIOs, crystal, SWD, RUN, CC) | 0.15mm |
| 3.3V | 0.15 - 0.4mm on top (necked down at the RP2354B pins), 0.8 - 1.0mm on the bottom |
| 1.1V | 0.6mm on the bottom, 0.15 - 0.2mm at the pins |
| 5V (VBUS to regulator) | 0.4mm |
| USB D+ / D- differential pair | 0.8mm wide with 0.15mm spacing |

The USB pair uses the same 0.8mm / 0.15mm geometry as Raspberry Pi's minimal design example, which
gives approximately 90 ohm differential impedance on a 1.0mm thick 2 layer board. At USB Full Speed
(12 Mbps) the impedance is not critical, but it costs nothing to match it.

The 0.15mm signal traces are needed to fan out the 0.4mm pitch QFN-80. They are well within JLCPCB's
standard 2 layer capability (0.1mm track and space).

### Placement Notes
- The decoupling capacitors surround the RP2354B as close to their pins as possible.
- The core regulator parts (L1, C6, C7, R3, C9) are at the upper right corner of the RP2354B next to the
  VREG pins, placed as in Raspberry Pi's layout.
- The crystal is directly below XIN/XOUT to keep those traces short with no vias.
- R7/R8 are at the RP2354B end of the USB pair, D1 is at the connector end.
- R5 (Boot) is right at the QSPI_SS pin.
- The GPIO traces fan out from three sides of the RP2354B down to J5.

### Design Rules
[RP2354_2x20_Header.kicad_dru](RP2354_2x20_Header.kicad_dru) contains custom KiCad design rules matched
to JLCPCB's standard 2 layer capabilities (minimum track/space, hole sizes, annular rings, hole-to-hole
and hole-to-track clearances, silkscreen sizes, and a special clearance rule for the fine pitch USB-C pads).
KiCad loads this file automatically because it has the same name as the project. The track-to-pad
clearance is 0.15mm so Raspberry Pi's fan-out around the 0.4mm pitch QFN passes.

- **DRC:** no errors and no unconnected pads ([DRC.rpt](DRC.rpt)). The remaining warnings are only about
  silkscreen: 0.8mm reference designators (smaller than the 1mm rule, but they fit between the 0402 parts),
  and silkscreen lines touching pads or the board edge, which JLCPCB trims off.
- **ERC:** no errors ([ERC.rpt](ERC.rpt)). The remaining warnings are "Unspecified" pin types on the
  symbols imported with easyeda2kicad, and library warnings for the Raspberry Pi symbols, which are stored
  inside the schematic.

---

## Bill of Materials

All parts below are placed by JLCPCB. The JLCPCB/LCSC part numbers are stored in each schematic symbol's
**LCSC Part** field, so the BOM is generated automatically.

| Designator | Qty | Part | Description | LCSC # | JLCPCB type |
|---|:---:|---|---|---|---|
| U1 | 1 | RP2354B | Raspberry Pi microcontroller with 2MB flash, QFN-80 | C39843328 | Extended |
| X1 | 1 | ABM8-272-T3 | 12 MHz crystal, 3.2 x 2.5mm | C20625731 | Extended |
| L1 | 1 | AOTA-B201610S3R3-101-T | 3.3uH inductor for the core regulator, 2.0 x 1.6mm | C42411119 | Extended |
| U4 | 1 | XC6206P332MR | 3.3V 200mA LDO regulator, SOT-23 | C5446 | Basic |
| D1 | 1 | USBLC6-2SC6 | USB ESD protection, SOT-23-6 | C7519 | Extended |
| USBC1 | 1 | TYPE-C-31-M-12 | USB-C receptacle (USB 2.0) | C165948 | Extended |
| SW1, SW2 | 2 | TS-1187A-B-A-B | 5.1 x 5.1mm SMD push button | C318884 | Basic |
| C3, C4 | 2 | 15pF | 0402 C0G capacitor | C1548 | Basic |
| C5, C24 | 2 | 1uF | 0402 capacitor | C52923 | Basic |
| C6, C7, C9 | 3 | 4.7uF | 0402 X5R capacitor | C23733 | Basic |
| C8, C10 - C18, C20 - C22 | 13 | 100nF | 0402 capacitor | C1525 | Basic |
| C19, C23, C25 | 3 | 10uF | 0603 capacitor | C19702 | Basic |
| R2, R5 | 2 | 1k ohm | 0402 resistor | C11702 | Basic |
| R3 | 1 | 33 ohm | 0402 resistor | C25105 | Basic |
| R4, R6 | 2 | 5.1k ohm | 0402 resistor | C25905 | Basic |
| R7, R8 | 2 | 27 ohm | 0402 resistor | C25100 | Extended |

Not placed by JLCPCB: J1 - J5 (headers) and H1 - H4 (mounting holes). These are marked DNP / excluded from
the BOM and position files in the schematic.

---

## Ordering from JLCPCB

The [production](production) folder has everything JLCPCB needs. It was created with the
**Fabrication Toolkit** plugin for KiCad (settings saved in
[fabrication-toolkit-options.json](fabrication-toolkit-options.json)).

| File | Upload as |
|---|---|
| `production/RP2354_Laptop_Keyboard_Controller_with_2x20_Header.zip` | Gerber and drill files (PCB order) |
| `production/bom.csv` | BOM file (assembly) |
| `production/positions.csv` | CPL / pick and place file (assembly) |

`designators.csv` and `netlist.ipc` are not needed by JLCPCB.

### PCB Options
- Layers: **2**
- PCB thickness: **1.0mm** (same price as 1.6mm). This must be selected on the order page. The USB pair
  geometry assumes a 1.0mm board.
- Surface finish: **lead free HASL**
- Everything else can be left at the default settings.

### Assembly Options
- Turn on **PCB Assembly**, PCBA type **Economic**, assembly side **Top**.
- Upload `bom.csv` and `positions.csv`.
- When JLCPCB asks which BOM column holds the part numbers, make sure the **LCSC Part #** column is mapped
  to **JLCPCB Part #**. If it is not, JLCPCB guesses parts from the Value and footprint names and picks
  the wrong ones (for example 01005 size capacitors, or the 60 pin RP2354A instead of the RP2354B).
- Check that every part matched the LCSC number in the table above and is in stock. U1 should be the
  **RP2354B (C39843328)**.
- Check the placement preview:
  - **L1:** the dot on the inductor must be at the same end as the dot on the silkscreen. The CPL file
    already includes the 180 degree correction this part needs.
  - **U1, X1 and D1:** the pin 1 marks must be at the silkscreen dots.
  - **U4:** the single lead (Vin) must be on the side with the single pad.
  - **USBC1:** the plug opening must face the top board edge.

### Cost
Five assembled boards with lead free HASL, Economic PCBA, and economy shipping should cost about the same
as the [40 pin FPC version](../40PinFPC_0p5Pitch), about **$60** in total (December 2026). The RP2354B,
crystal, inductor, USB-C connector, ESD protection, and 27 ohm resistors are JLCPCB "Extended" parts,
and each one adds a small loading fee. An FPC adapter board and header pins cost a few dollars more.

---

## Hand Soldered Parts
After the boards arrive, solder these as needed:
- **J5** - 2 x 20 pin 0.1 inch header pins (or a female socket) and an FPC adapter board for your keyboard
- **J1** - 2 x 4 pin 0.1 inch header for GPIO0 - GPIO7
- **J2** - 2 pin 0.1 inch header (5V, GND), for a 5V touchpad
- **J3** - 4 pin 0.1 inch header for SWD debugging
- **J4** - 2 pin 0.1 inch header (3.3V, GND), for a 3.3V touchpad or other circuits

---

## Loading Firmware
1. Hold down the **Boot** button and plug the board into a computer with a USB-C cable
   (or hold Boot and press **Reset** if the cable is already plugged in).
2. Release Boot. The board appears as a USB drive named **RP2350**.
3. Drag and drop a `.uf2` firmware file onto the drive. The board reboots and runs the new program.

A brand new board with blank flash always starts in the bootloader, so the Boot button is not needed the
first time.

Firmware notes:
- The firmware must be built for the **RP2350** (for example the Raspberry Pi Pico 2 target), not the
  RP2040. A `.uf2` file built for the RP2040 boards in this repository will not run on this board.
- The firmware uses **GPIO numbers** only. The keyboard's row and column GPIOs are found with a matrix
  decoding program, so FPC and J5 pin numbering never need to be worked out (see
  [The Pin Numbering Problem](#the-pin-numbering-problem)).
- The 2MB of internal flash is plenty for Arduino and QMK keyboard firmware. KMK on CircuitPython also
  fits, but leaves less room for other files.
- The matrix pins are ordinary GPIOs, so normal pin scanning works on all 40 J5 pins. If a firmware uses
  the RP2354B's **PIO** blocks, note that each PIO block can only reach 32 GPIOs at a time (GPIO0 - 31 or
  GPIO16 - 47).

The firmware for this board will be added to this repository.

---

## Files in this Folder
| File | Description |
|---|---|
| `README.md` | This file |
| `RP2354_2x20_Header.kicad_pro` | KiCad project file |
| `RP2354_2x20_Header.kicad_sch` | KiCad schematic |
| `RP2354_2x20_Header.kicad_pcb` | KiCad PCB layout |
| `RP2354_2x20_Header.kicad_dru` | Custom design rules for JLCPCB |
| `RP2354_2x20_Header.kicad_prl` | KiCad local display settings |
| `RPI_COMPILED.pretty/` | Footprints from Raspberry Pi's RP2350 minimal design (RP2354B, inductor, crystal, and the 0402/0805 passives) |
| `fp-lib-table` | Project footprint library table (points KiCad to `RPI_COMPILED.pretty`) |
| `fabrication-toolkit-options.json` | Fabrication Toolkit plugin settings |
| `production/` | Gerber zip, BOM, and CPL files for JLCPCB |
| `ERC.rpt` | KiCad electrical rules check report |
| `DRC.rpt` | KiCad design rules check report |
| `Schematic.jpg` | Picture of the schematic |
| `Layout.jpg` | Picture of the PCB layout |
| `JLCPCB_Board.jpg` | JLCPCB render of the bare board |
| `JLCPCB_Assembled board.jpg` | JLCPCB 3D preview of the assembled board |
| `JLCPCB_Assembled board 2.jpg` | JLCPCB 3D preview, angled view |
| `Typical FPC Adapter Board.jpg` | Example 40 pin 0.5mm FPC to 2 x 20 header adapter board |

### Libraries
- The Raspberry Pi symbols (RP2354B, the passives, the crystal, and the inductor) come from Raspberry Pi's
  RP2350 minimal design and are stored inside the schematic, so no extra symbol library is needed.
- Their footprints are in the [RPI_COMPILED.pretty](RPI_COMPILED.pretty) folder, and the included
  `fp-lib-table` tells KiCad where to find it.
- The other symbols and footprints that are not in KiCad's standard libraries were imported from
  LCSC/EasyEDA with [easyeda2kicad](https://github.com/uPesy/easyeda2kicad.py), for example:
  `easyeda2kicad --full --lcsc_id=C165948`

---

## Other Versions
- [RP2354 40PinFPC_0p5Pitch](../40PinFPC_0p5Pitch) - same circuit with a 40 pin 0.5mm FPC connector placed by JLCPCB

The RP2040 based boards in this repository use the same USB-C, regulator, and button circuits with
30 pin FPC connectors:
- [RP2040 30PinFPC_0p5Pitch](../../RP2040/30PinFPC_0p5Pitch) - 0.5mm pitch, top or bottom contact
- [RP2040 30PinFPC_0p8Pitch](../../RP2040/30PinFPC_0p8Pitch) - 0.8mm pitch, bottom contact
- [RP2040 30PinFPC_1p0Pitch](../../RP2040/30PinFPC_1p0Pitch) - 1.0mm pitch, top or bottom contact
- [RP2040 T420 ThinkPad](../../RP2040/RP2040_T420_Thinkpad) - ThinkPad T420/T61 keyboard with TrackPoint
