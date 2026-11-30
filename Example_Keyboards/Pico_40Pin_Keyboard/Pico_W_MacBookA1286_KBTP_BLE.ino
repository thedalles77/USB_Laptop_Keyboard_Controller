/*
    Copyright 2026 Frank Adams

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.

This code makes a MacBook Pro A1286 laptop keyboard and a laptop touchpad work as a
Bluetooth (BLE) keyboard and mouse using a Raspberry Pi Pico W (or Pico 2 W) and the
Earle Philhower Arduino Pico core. The keyboard connects through the Pico and an MCP23018
port expander (hardware I2C on GP2/GP3). Holding Fn turns F10, F11, F12 into Mute,
Volume Down, Volume Up. The touchpad is a PS/2 device on GP0 (data) and GP1 (clock),
read with a clock interrupt. The circuit board has 4.7K pull-ups on GP0 and GP1 and
connector J4 for the touchpad.
See Pico_W_Touchpad_BLE.ino for notes on finding the clock, data, power and ground
test points on a Synaptics touchpad and on running a 5 volt touchpad.
Arduino IDE settings: Board = Raspberry Pi Pico W (or Pico 2W)
                      Tools > IP/Bluetooth Stack = IPv4 + Bluetooth
*/
#include <Arduino.h>
#include <KeyboardBLE.h>
#include <MouseBLE.h>
#include <Wire.h>

// ==================== KEYBOARD ====================
// I2C Configuration (Pico I2C1 hardware)
#define I2C_SDA 2
#define I2C_SCL 3
#define MCP_ADDR 0x20

// Row and Column count
#define NUM_ROWS 16
#define NUM_COLS 9

// The Pico GPIO bits are denoted as 0, 1, 4 – 22, 26 – 28. GPIO 2 and 3 are used for I2C and 23 – 25 are for internal Pico use. 
// GPIO 0 and 1 are used by the touchpad in this code.
// The port expander first 8 bits are GPA pins and denoted as 100 - 107. The second 8 bits are GPB pins and denoted as 108 - 115.  

// Row pins stored in an array
const uint8_t row_pins[NUM_ROWS] = {
  101, 20, 112, 9, 102, 10, 103, 19, 111, 11, 110, 18, 105, 14, 107, 15
};
// Column pins stored in an array
const uint8_t col_pins[NUM_COLS] = {
  100, 7, 113, 8, 17, 109, 16, 106, 108
};
// key names stored in a two dimensional array. 
const uint8_t keymap[NUM_ROWS][NUM_COLS] = {
//  GPA0=100    7           GPB5=113    8             17              GPB1=109        16                GPA6=106          GPB0=108        
  { 'q',        '1',        'a',        'z',          KEY_F11,        KEY_BACKSPACE,  KEY_F12,          KEY_F1,           0 },              //GPA1=101
  { 'w',        '2',        's',        'x',          KEY_ESC,        KEY_TAB,        '`',              KEY_F2,           0 },              //20
  { 'e',        '3',        'd',        'c',          0,              0,              0,                KEY_F3,           0 },              //GPB4=112
  { 'y',        '6',        'h',        'n',          '/',            ' ',            '=',              KEY_F6,           0 },              //9
  { 'r',        '4',        'f',        'v',          0,              0,              ']',              KEY_F4,           0 },              //GPA2=102
  { 0,          0,          0,          0,            KEY_RETURN,     0,              0,                KEY_RIGHT_SHIFT,  0 },              //10
  { 0,          0,          0,          KEY_LEFT_GUI, '0',            0,              KEY_RIGHT_GUI,    0,                0 },              //GPA3=103
  { 't',        '5',        'g',        'b',          '-',            0,              '[',              KEY_F5,           0 },              //19
  { 0,          0,          0,          0,            KEY_F10,        KEY_RIGHT_ALT,  0,                0,                0 },              //GPB3=111
  { 0,          0,          0,          0,            'p',            KEY_CAPS_LOCK,  0,                0,                0 },              //11
  { 'u',        '7',        'j',        'm',          ';',            '\'',           0,                KEY_F7,           0 },              //GPB2=110
  { 'i',        '8',        'k',        ',',          0,              KEY_LEFT_ARROW, KEY_RIGHT_ARROW,  KEY_F8,           0 },              //18
  { 'o',        '9',        'l',        '.',          '\\',           KEY_DOWN_ARROW, KEY_UP_ARROW,     KEY_F9,           0 },              //GPA5=105
  { 0,          0,          0,          0,            0,              0,              0,                0,                KEY_LEFT_SHIFT }, //14
  { 0,          0,          0,          0,            0,              0,              0,                0,                KEY_LEFT_ALT },   //GPA7=107
  { 0,          0,          0,          0,            0,              0,              0,                0,                KEY_LEFT_CTRL }   //15
};
//
bool lastKeyState[NUM_ROWS][NUM_COLS] = {false}; // this creates a 2D array filled with zero's. It will be used to 
// keep track of when a key has been pressed so it only sends the key once and not constantly until released. 

bool fn_pressed = false; // Tracks if the Fn key is currently held down
bool sentAsMedia[NUM_ROWS][NUM_COLS] = {false}; // F key was pressed with Fn, so its release is not sent as an F key

// --- HARDWARE I2C FUNCTIONS FOR THE MCP23018 PORT EXPANDER ---
// GP2 (SDA) and GP3 (SCL) are connected to the Pico's I2C1 hardware block, so
// the Wire1 object must be used. (Wire is I2C0, which can't use GP2/GP3 - the
// Pico stops with a fatal error if you try.)
// In master mode the Wire library polls the I2C hardware. It does not use
// interrupts or DMA, so it does not compete with the Bluetooth radio.

// MCP23018 registers (IOCON.BANK = 0, so each A register is followed by its B register)
#define MCP_IODIRA 0x00  // direction: 1 = input, 0 = output
#define MCP_GPPUA  0x0C  // pull-up resistors: 1 = on
#define MCP_GPIOA  0x12  // pin read
#define MCP_OLATA  0x14  // output latch

// function to load the low 8 bits of a 16 bit value into the location pointed to by the address register "reg"
// and then load the high 8 bits into the next higher register (via auto increment in the port expander).
bool mcp_write_16bit(uint8_t reg, uint16_t value) {
  Wire1.beginTransmission(MCP_ADDR);  // start sequence + port expander address with write bit
  Wire1.write(reg);                   // register address pointer
  Wire1.write(value & 0xFF);          // low 8 bits (GPA register)
  Wire1.write((value >> 8) & 0xFF);   // high 8 bits (GPB register, auto increment)
  return (Wire1.endTransmission() == 0); // stop sequence, 0 = all bytes were ACKed
}

// Function to read 16 bits from the port expander (GPIOA then GPIOB)
uint16_t mcp_read_pins() {
  Wire1.beginTransmission(MCP_ADDR);
  Wire1.write(MCP_GPIOA);                                  // point to the GPIOA register
  if (Wire1.endTransmission() != 0) return 0xFFFF;         // all 1's if NACK
  if (Wire1.requestFrom(MCP_ADDR, 2) != 2) return 0xFFFF;  // read GPIOA and GPIOB, all 1's if it failed
  uint8_t gpioa = Wire1.read();
  uint8_t gpiob = Wire1.read();
  return ((uint16_t)gpiob << 8) | gpioa; // shift the b-byte left by 8 and "or" it with the a-byte
}

// ==================== TOUCHPAD ====================
// Touchpad PS/2 pins
const int PS2_DATA_PIN  = 0;
const int PS2_CLOCK_PIN = 1;

// Each PS/2 byte is 11 bits: start(0), 8 data bits (LSB first), odd parity, stop(1).
// A touchpad movement packet is 3 bytes: status, X movement, Y movement.
// The interrupt routine below decodes complete packets and adds the movement to
// tpAccumX / tpAccumY. The loop sends the accumulated movement whenever the BLE link
// is free. BLE can only send one report per connection interval (often 15-30 msec)
// while the touchpad sends a packet every 10 msec or so, so this keeps every movement
// without the interrupt ever overrunning a buffer.
volatile uint16_t bitBuffer = 0;        // bits of the byte being received
volatile int bitCount = 0;              // number of bits received for this byte
volatile unsigned long lastBitTime = 0; // micros() of the last clock edge
volatile unsigned long lastByteTime = 0;// micros() of the last complete byte

volatile uint8_t tpPacket[3];           // packet being assembled
volatile int tpIndex = 0;               // next byte position in tpPacket

volatile int32_t tpAccumX = 0;          // movement not yet sent over BLE
volatile int32_t tpAccumY = 0;
volatile uint8_t tpButtons = 0;         // latest button bits: 0x01 left, 0x02 right, 0x04 middle
volatile uint8_t tpButtonsLatched = 0;  // buttons pressed since the loop last looked, so a quick
                                        // click is never missed while a BLE send is in progress

uint8_t sentButtons = 0;                // button bits last sent over BLE

const unsigned long PS2_PACKET_GAP_US = 4000;  // gap that means a new packet is starting

// Wait for the PS/2 clock to reach "level". Returns false after timeoutMs.
bool waitPS2Clock(int level, unsigned long start, unsigned long timeoutMs) {
  while (digitalRead(PS2_CLOCK_PIN) != level) {
    if (millis() - start > timeoutMs) return false;
  }
  return true;
}

// Standard PS/2 Open-Drain Writing Implementation (host to touchpad).
// Every wait has a timeout so a missing or unresponsive touchpad can't hang.
// Returns true if the touchpad clocked in the byte and sent its acknowledge bit.
bool writePS2Byte(uint8_t value) {
  const unsigned long TIMEOUT_MS = 30;
  unsigned long start = millis();
  bool ok = true;

  // Request to send: hold clock low at least 100 usec, then pull data low, then release clock
  pinMode(PS2_CLOCK_PIN, OUTPUT);
  digitalWrite(PS2_CLOCK_PIN, LOW);
  delayMicroseconds(200);

  pinMode(PS2_DATA_PIN, OUTPUT);
  digitalWrite(PS2_DATA_PIN, LOW);

  pinMode(PS2_CLOCK_PIN, INPUT_PULLUP);

  uint8_t parity = 1;

  // 8 data bits, LSB first. The touchpad reads each bit on the rising clock edge.
  for (int i = 0; i < 8 && ok; i++) {
    ok = waitPS2Clock(LOW, start, TIMEOUT_MS);
    uint8_t bit = (value >> i) & 0x01;
    if (bit == 0) {
      pinMode(PS2_DATA_PIN, OUTPUT);
      digitalWrite(PS2_DATA_PIN, LOW);
    } else {
      pinMode(PS2_DATA_PIN, INPUT_PULLUP);
    }
    parity ^= bit;
    ok = ok && waitPS2Clock(HIGH, start, TIMEOUT_MS);
  }

  // Parity bit
  ok = ok && waitPS2Clock(LOW, start, TIMEOUT_MS);
  if (parity == 0) {
    pinMode(PS2_DATA_PIN, OUTPUT);
    digitalWrite(PS2_DATA_PIN, LOW);
  } else {
    pinMode(PS2_DATA_PIN, INPUT_PULLUP);
  }
  ok = ok && waitPS2Clock(HIGH, start, TIMEOUT_MS);

  // Stop bit: release data
  ok = ok && waitPS2Clock(LOW, start, TIMEOUT_MS);
  pinMode(PS2_DATA_PIN, INPUT_PULLUP);
  ok = ok && waitPS2Clock(HIGH, start, TIMEOUT_MS);

  // Acknowledge: the touchpad pulls data low for one clock, then releases both lines
  if (ok) {
    while (digitalRead(PS2_DATA_PIN) == HIGH && (millis() - start < TIMEOUT_MS));
    while (digitalRead(PS2_CLOCK_PIN) == HIGH && (millis() - start < TIMEOUT_MS));
    ok = (digitalRead(PS2_DATA_PIN) == LOW);
    while ((digitalRead(PS2_DATA_PIN) == LOW || digitalRead(PS2_CLOCK_PIN) == LOW) && (millis() - start < TIMEOUT_MS));
  }

  // Always leave both lines released
  pinMode(PS2_DATA_PIN, INPUT_PULLUP);
  pinMode(PS2_CLOCK_PIN, INPUT_PULLUP);
  return ok;
}

// Touchpad Hardware Interrupt Service Routine (ISR) - runs on each falling clock edge
void clkInterruptSR() {
  unsigned long now = micros();

  // A long gap means any partly received byte is stale (lost clock edge): start over
  if ((now - lastBitTime) > 3000) {
    bitCount = 0;
    bitBuffer = 0;
  }
  lastBitTime = now;

  bitBuffer |= ((uint16_t)digitalRead(PS2_DATA_PIN) << bitCount);
  bitCount++;
  if (bitCount < 11) return;

  // A complete 11-bit frame has arrived
  uint16_t frame = bitBuffer;
  bitCount = 0;
  bitBuffer = 0;

  // Check start bit = 0, stop bit = 1 and odd parity over the 8 data bits + parity bit.
  // A bad frame means a bit was lost or corrupted: drop the partial packet and resync.
  bool startBitOK = ((frame & 0x001) == 0);
  bool stopBitOK  = ((frame & 0x400) != 0);
  bool parityOK   = (__builtin_popcount((frame >> 1) & 0x1FF) & 1) == 1;
  if (!startBitOK || !stopBitOK || !parityOK) {
    tpIndex = 0;
    return;
  }
  uint8_t data = (frame >> 1) & 0xFF;

  // Bytes of one packet arrive back to back. A gap means a new packet is starting.
  if ((now - lastByteTime) > PS2_PACKET_GAP_US) tpIndex = 0;
  lastByteTime = now;

  // The first byte of every packet has bit 3 set. Skip bytes until one does (resync).
  if (tpIndex == 0 && (data & 0x08) == 0) return;

  tpPacket[tpIndex++] = data;
  if (tpIndex < 3) return;
  tpIndex = 0;

  // Complete packet: status, X, Y
  uint8_t status = tpPacket[0];
  tpButtonsLatched |= (status & 0x07) & ~tpButtons;  // remember new presses
  tpButtons = status & 0x07;
  if (status & 0xC0) return;  // X or Y overflow: movement is not valid, keep the buttons only

  int dx = tpPacket[1];
  int dy = tpPacket[2];
  if (status & 0x10) dx -= 256;  // 9-bit two's complement sign bits
  if (status & 0x20) dy -= 256;
  tpAccumX += dx;
  tpAccumY += dy;
}

// Reset the touchpad and turn on streaming. The interrupt must not be attached.
bool initTP() {
  bool ok = writePS2Byte(0xFF); // Reset (replies FA, then AA 00 when its self test is done)
  delay(600);
  ok = writePS2Byte(0xF4) && ok; // Enable Streaming
  delay(20);
  return ok;
}

// If the touchpad resets itself (power glitch, cable bump), it sends AA 00 and then
// stops streaming. With the packet logic above, those two bytes sit in tpPacket waiting
// for a third byte that never comes. Detect that and turn streaming back on.
void checkTPReset() {
  noInterrupts();
  bool resetSeen = (tpIndex == 2 && tpPacket[0] == 0xAA && tpPacket[1] == 0x00 &&
                    (micros() - lastByteTime) > 50000);
  interrupts();
  if (!resetSeen) return;

  detachInterrupt(digitalPinToInterrupt(PS2_CLOCK_PIN));
  writePS2Byte(0xF4);           // Enable Streaming
  noInterrupts();
  tpIndex = 0;
  bitCount = 0;
  bitBuffer = 0;
  interrupts();
  attachInterrupt(digitalPinToInterrupt(PS2_CLOCK_PIN), clkInterruptSR, FALLING);
}

// Send a button change over BLE (one report per change)
void updateMouseButton(uint8_t buttons, uint8_t mask, uint8_t bleButton) {
  if ((buttons & mask) == (sentButtons & mask)) return;
  if (buttons & mask) MouseBLE.press(bleButton); else MouseBLE.release(bleButton);
}

void setup() {
  // Start the I2C1 hardware on GP2/GP3 at 400KHz (4.7K pullups R1 & R2 on the board)
  Wire1.setSDA(I2C_SDA);
  Wire1.setSCL(I2C_SCL);
  Wire1.begin();
  Wire1.setClock(400000);
  // If a transfer ever fails, give up after 5 msec and reset the I2C block instead
  // of stalling the keyboard scan (the default wait is much longer).
  Wire1.setTimeout(5, true);

// make all Pico row and column GPIO's inputs with pullups
  for (int i = 0; i < NUM_ROWS; i++) {
    if (row_pins[i] < 30) pinMode(row_pins[i], INPUT_PULLUP);
  }

  for (int i = 0; i < NUM_COLS; i++) {
    if (col_pins[i] < 30) pinMode(col_pins[i], INPUT_PULLUP);
  }
// Set all 16 output latches (OLAT) to 0. They stay 0, so a port expander row is driven low just by
// making it an output, and released by making it an input again (one I2C write each).
  mcp_write_16bit(MCP_OLATA, 0x0000);
// Set all 16 pins (GPIOA & GPIOB) of the port expander as inputs by writing 0xFFFF to the IODIR register (0x00)
  mcp_write_16bit(MCP_IODIRA, 0xFFFF);
// Enable internal pull-up resistors on all 16 pins by writing 0xFFFF to the GPPU register (0x0C)
  mcp_write_16bit(MCP_GPPUA, 0xFFFF);
// Touchpad PS/2 lines: inputs with pull-ups until the touchpad is started
  pinMode(PS2_CLOCK_PIN, INPUT_PULLUP);
  pinMode(PS2_DATA_PIN, INPUT_PULLUP);

// Power Up the CYW43439 Radio Chip. One BLE device carries both the keyboard and the mouse.
  KeyboardBLE.begin("MacBook Pro HID", "Apple Wireless Mod");
  MouseBLE.begin(); // shares the BLE device started by KeyboardBLE
  delay(5000);

  // --- Wake Touchpad --- (each PS/2 write has a timeout, so this can't hang)
  initTP();

  // Attach the Touchpad clock interrupt
  attachInterrupt(digitalPinToInterrupt(PS2_CLOCK_PIN), clkInterruptSR, FALLING);
}

void loop() {
  yield(); //keep background core processes like BLE running so they don't timeout

  // ==================== PART 1: KEYBOARD ====================
  // Single Pass Matrix Scan drives each row low, one at a time and reads all the columns with pull ups 
  for (int r = 0; r < NUM_ROWS; r++) {
    if (row_pins[r] <=30) { // check if current row pin is the Pico or the Port Expander
      pinMode(row_pins[r], OUTPUT); // make the selected Pico row pin an output (it was an input)
      digitalWrite(row_pins[r], LOW); // drive the Pico row pin low
    } 
    else {
// make only the current row_pins[r] an output. Its output latch is already 0 so it is driven low.
      uint8_t pinNum = row_pins[r] - 100; // Translate 100-115 to bit index 0-15
      uint16_t ioDirMask = 0xFFFF & ~(1 << pinNum); // Set targeted pin to 0 (Output), others stay 1 (Input)
      mcp_write_16bit(MCP_IODIRA, ioDirMask); // Update directions
    }
    delayMicroseconds(20); // 10us sometimes causes multiple keys b/c slow rise time from 50K ohm pullups in RP2040

    uint16_t mcpInputSnapshot = mcp_read_pins(); //read all 16 bits of the port expander and save it for the loop below

    for (int c = 0; c < NUM_COLS; c++) { // read each column, looking for a low that indicates the key is pushed
      bool currentPressed = LOW;
      if (col_pins[c] <=30) {  // check if column pin is a Pico GPIO
        currentPressed = (digitalRead(col_pins[c]) == LOW); // read Pico GPIO pin
      }
      else { //pull out the one bit from the 16 that you just read from the port expander and check if it's low
        uint8_t pinNum = col_pins[c] - 100; // Translate 100-115 to bit index 0-15
        currentPressed = ((mcpInputSnapshot & (1 << pinNum)) == 0); // 0 is pressed     
      }     

      if (currentPressed != lastKeyState[r][c]) { // check if current key state is not the same as the last loop
        // --- INTERCEPT FN KEY (Row 7, Col 5) ---
        if (r == 7 && c == 5) {
          fn_pressed = currentPressed; // Set to true if pressed, false if released
          lastKeyState[r][c] = currentPressed;
          continue; // Skip standard keyboard processing for this key slot
        }
        // --- FN MEDIA KEYS: with Fn held, F10 = Mute, F11 = Volume Down, F12 = Volume Up ---
        uint16_t mediaKey = 0;
        if (r == 8 && c == 4) mediaKey = KEY_MUTE;              // F10 (Row 8, Col 4)
        if (r == 0 && c == 4) mediaKey = KEY_VOLUME_DECREMENT;  // F11 (Row 0, Col 4)
        if (r == 0 && c == 6) mediaKey = KEY_VOLUME_INCREMENT;  // F12 (Row 0, Col 6)
        if (mediaKey != 0) {
          if (currentPressed && fn_pressed) { // F key pressed while Fn is held: send the media key
            KeyboardBLE.consumerPress(mediaKey);
            delay(20); // Give the BLE radio stack time to safely transmit the state change
            KeyboardBLE.consumerRelease(); // Releases all active consumer/media key presses
            sentAsMedia[r][c] = true; // remember so the release is not sent as an F key
            lastKeyState[r][c] = currentPressed;
            continue; // Skip sending the standard F key
          }
          if (!currentPressed && sentAsMedia[r][c]) { // release of a key that was sent as a media key
            sentAsMedia[r][c] = false; // nothing to send, even if Fn was let go first
            lastKeyState[r][c] = currentPressed;
            continue;
          }
          // otherwise it is a normal F key press or release (pressed without Fn)
        }
        // --- STANDARD MATRIX KEY PROCESSING ---
        uint8_t standardKey = keymap[r][c]; // save the name of the newly pressed (or released) key from the matrix
        if (standardKey != 0) { // non zero key code in the array is selected
          if (currentPressed) { // high indicates the key was just pressed
            KeyboardBLE.press(standardKey); // send the key press
          } else { // key was just released
            KeyboardBLE.release(standardKey); // send the key release
          }
        }
        
        lastKeyState[r][c] = currentPressed; // save state of the key to the last key state array for next loop
      }
    }
    if (row_pins[r] <=30) { 
      pinMode(row_pins[r], INPUT_PULLUP); // return Pico row that was driven low to an input with pullup
    }
    else {
      mcp_write_16bit(MCP_IODIRA, 0xFFFF); // Set all 16 pins (GPIOA & GPIOB) of the port expander back to inputs
    } 
  }

  // ==================== PART 2: TOUCHPAD ====================
  // Take the movement collected by the interrupt since the last send
  noInterrupts();
  int32_t moveX = tpAccumX;
  int32_t moveY = tpAccumY;
  // Buttons held now, plus any pressed and already released since the last loop.
  // A latched click is sent as a press now and a release on the next loop.
  uint8_t buttons = tpButtons | tpButtonsLatched;
  tpButtonsLatched = 0;
  // A BLE mouse report holds -127 to +127. Send that much now and keep the rest for next time.
  if (moveX > 127) moveX = 127;
  if (moveX < -127) moveX = -127;
  if (moveY > 127) moveY = 127;
  if (moveY < -127) moveY = -127;
  tpAccumX -= moveX;
  tpAccumY -= moveY;
  interrupts();

  // Button changes (left and right)
  if (buttons != sentButtons) {
    updateMouseButton(buttons, 0x01, MOUSE_LEFT);
    updateMouseButton(buttons, 0x02, MOUSE_RIGHT);
    sentButtons = buttons;
  }

  // Send Move Report via Mouse profile (PS/2 Y is up-positive, the PC is down-positive)
  if (moveX != 0 || moveY != 0) {
    MouseBLE.move(moveX, -moveY, 0);
  }

  checkTPReset();

  delay(8); // overall 8 msec scan rate is slow enough to eliminate any chance of key bounce
}
