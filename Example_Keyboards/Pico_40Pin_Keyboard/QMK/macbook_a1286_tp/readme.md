# macbook_a1286_tp

MacBook Pro A1286 laptop keyboard plus a PS/2 laptop touchpad, driven by a Raspberry Pi
Pico with an MCP23018 I2C port expander (16 extra GPIOs), using the Pi_Pico_Port_Expander
board from https://github.com/thedalles77/USB_Laptop_Keyboard_Controller

This is the macbook_a1286 keyboard with QMK's PS/2 mouse support added for the touchpad.

* Keyboard Maintainer: [Frank Adams](https://github.com/thedalles77)
* Hardware Supported: Pi Pico 40-pin port expander board

Touchpad wiring (connector J4, 4.7K pull-ups R3/R4 on the board):

* Data  = GP0
* Clock = GP1
* Power = 3.3V (a 5 volt touchpad needs a level translator on clock and data)
* Ground

Build:

    qmk compile -kb macbook_a1286_tp -km default

## Bootloader

* Hold the Pico's BOOTSEL button while plugging in USB, or
* Double-tap the reset button wired to J1, or
* Hold the Q key (matrix position 0,0) while plugging in USB (bootmagic)
