The two Arduino files are my original way of controlling the port expander chip 
using a bit bang I2C bus. They work but the hardware I2C method is much cleaner.

The Eagle board, schematic, and zipped Gerber files are the original board that
included a J4 pin connector to access the I2C bus that controls the port expander.
If this I2C bus is connected to a touchpad, it would impact the timing of the 
port expander.
This original board used GP4 to control the backlight FET. This control has
been moved to GP26 on the Rev A board so that a 36 pin FPC cable/keyboard
can also have backlight control.
