Pi_Pico_Port_Expander.pdf is the overall documentation for all files and KMK/QMK folders:
Pico with Port Expander Circuit Board files:
  Pico_40Pin_Keyboard.brd and .sch are the Eagle board and schematic files. The .zip is the Gerber files
Control of the port expander was originally with a bit bang i2c bus. 
Those usb and ble bit bang files have i2c_bb in the name.
You should use the files with hardware i2c bus control, designated with i2c_hw in the name. 
