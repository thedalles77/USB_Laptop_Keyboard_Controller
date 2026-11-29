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
USB keyboard and mouse. It uses a Raspberry Pi Pico with an MCP23018 port expander to
interface with the keyboards FPC cable. The i2c bus is implemented using the Pico's built
in hardware. Holding the Fn key turns F10, F11, F12 into Mute, Volume Down, Volume Up.
The touchpad is a PS/2 device on GP0 (data) and GP1 (clock), read with a clock interrupt.
The circuit board has 4.7K pull-ups on GP0 and GP1 and connector J4 for the touchpad.
The circuit board description is in step 2 of the Instructable titled 
"How to Make a USB & BLE Laptop Keyboard Controller" at this url:
https://www.instructables.com/How-to-Make-a-USB-Laptop-Keyboard-Controller
The code, circuit board files, and PDF description are at the GitHub site:
https://github.com/thedalles77/USB_Laptop_Keyboard_Controller/tree/master/Example_Keyboards/Pico_40Pin_Keyboard

See Pico_Touchpad.ino for notes on finding the clock, data, power and ground test points
on a Synaptics touchpad and on running a 5 volt touchpad.
Arduino IDE settings: Tools > USB Stack = Adafruit TinyUSB
*/

#include <Adafruit_TinyUSB.h>
#include <Wire.h>

// HID report IDs: normal keys, media (consumer control) keys, and the touchpad mouse
enum {
  RID_KEYBOARD = 1,
  RID_CONSUMER_CONTROL,
  RID_MOUSE
};

// HID report descriptor: keyboard + consumer control (mute, volume) + mouse
uint8_t const desc_hid_report[] = {
  TUD_HID_REPORT_DESC_KEYBOARD(HID_REPORT_ID(RID_KEYBOARD)),
  TUD_HID_REPORT_DESC_CONSUMER(HID_REPORT_ID(RID_CONSUMER_CONTROL)),
  TUD_HID_REPORT_DESC_MOUSE(HID_REPORT_ID(RID_MOUSE))
};

// Create the TinyUSB HID object instance
Adafruit_USBD_HID usb_hid;

// ==================== KEYBOARD ====================
// Low-Level I2C Configuration
#define I2C_SDA 2
#define I2C_SCL 3
#define MCP_ADDR 0x20

// Row and Column count
const int NUM_ROWS = 16;
const int NUM_COLS = 9;

// Pico GPIO: 0, 1, 4–22, 26–28. GPIO 2/3 are I2C, 23–25 are internal.
// GPIO 0/1 are used by the touchpad in this code.
// Port expander: GPA0–GPA7 => 100–107, GPB0–GPB7 => 108–115.
const int rowPins[NUM_ROWS] = {101, 20, 112,  9, 102, 10, 103, 19,
                               111, 11, 110, 18, 105, 14, 107, 15};
const int colPins[NUM_COLS] = {100,  7, 113,  8,  17, 109,  16, 106, 108};

// Base Keyboard Map. A zero indicates no key at that position.
const uint8_t keyMap[NUM_ROWS][NUM_COLS] = {
  { HID_KEY_Q, HID_KEY_1, HID_KEY_A, HID_KEY_Z,        HID_KEY_F11,        HID_KEY_BACKSPACE, HID_KEY_F12,          HID_KEY_F1,          0 },
  { HID_KEY_W, HID_KEY_2, HID_KEY_S, HID_KEY_X,        HID_KEY_ESCAPE,     HID_KEY_TAB,       HID_KEY_GRAVE,        HID_KEY_F2,          0 },
  { HID_KEY_E, HID_KEY_3, HID_KEY_D, HID_KEY_C,        0,                  0,                 0,                    HID_KEY_F3,          0 },
  { HID_KEY_Y, HID_KEY_6, HID_KEY_H, HID_KEY_N,        HID_KEY_SLASH,      HID_KEY_SPACE,     HID_KEY_EQUAL,        HID_KEY_F6,          0 },
  { HID_KEY_R, HID_KEY_4, HID_KEY_F, HID_KEY_V,        0,                  0,                 HID_KEY_BRACKET_RIGHT,HID_KEY_F4,          0 },
  { 0,         0,         0,         0,                HID_KEY_ENTER,      0,                 0,                    HID_KEY_SHIFT_RIGHT, 0 },
  { 0,         0,         0,         HID_KEY_GUI_LEFT, HID_KEY_0,          0,                 HID_KEY_GUI_RIGHT,    0,                   0 },
  { HID_KEY_T, HID_KEY_5, HID_KEY_G, HID_KEY_B,        HID_KEY_MINUS,      0,                 HID_KEY_BRACKET_LEFT, HID_KEY_F5,          0 },
  { 0,         0,         0,         0,                HID_KEY_F10,        HID_KEY_ALT_RIGHT, 0,                    0,                   0 },
  { 0,         0,         0,         0,                HID_KEY_P,          HID_KEY_CAPS_LOCK, 0,                    0,                   0 },
  { HID_KEY_U, HID_KEY_7, HID_KEY_J, HID_KEY_M,        HID_KEY_SEMICOLON,  HID_KEY_APOSTROPHE,0,                    HID_KEY_F7,          0 },
  { HID_KEY_I, HID_KEY_8, HID_KEY_K, HID_KEY_COMMA,    0,                  HID_KEY_ARROW_LEFT,HID_KEY_ARROW_RIGHT,  HID_KEY_F8,          0 },
  { HID_KEY_O, HID_KEY_9, HID_KEY_L, HID_KEY_PERIOD,   HID_KEY_BACKSLASH,  HID_KEY_ARROW_DOWN,HID_KEY_ARROW_UP,     HID_KEY_F9,          0 },
  { 0,         0,         0,         0,                0,                  0,                 0,                    0,                   HID_KEY_SHIFT_LEFT },
  { 0,         0,         0,         0,                0,                  0,                 0,                    0,                   HID_KEY_ALT_LEFT   },
  { 0,         0,         0,         0,                0,                  0,                 0,                    0,                   HID_KEY_CONTROL_LEFT}
};

// Fn key location in the matrix (row GP19, column GPB1). It has no keycode in keyMap.
const int FN_ROW = 7;    // GP19
const int FN_COL = 5;    // GPB1

// Media keys sent when Fn is held: matrix position of the F key and the consumer code to send
struct FnMediaKey {
  int row;
  int col;
  uint16_t consumerCode;
};
const FnMediaKey fnMediaKeys[] = {
  {8, 4, HID_USAGE_CONSUMER_MUTE},              // Fn + F10 (row GPB3, column GP17)
  {0, 4, HID_USAGE_CONSUMER_VOLUME_DECREMENT},  // Fn + F11 (row GPA1, column GP17)
  {0, 6, HID_USAGE_CONSUMER_VOLUME_INCREMENT}   // Fn + F12 (row GPA1, column GP16)
};
const int NUM_FN_MEDIA_KEYS = sizeof(fnMediaKeys) / sizeof(fnMediaKeys[0]);

// Current state of every key from the latest scan (true = pressed)
bool keyState[NUM_ROWS][NUM_COLS] = {false};

// Remember the last reports we transmitted so we can suppress duplicates
uint8_t lastModifier = 0;
uint8_t lastReport[6] = {0, 0, 0, 0, 0, 0};
uint16_t lastConsumer = 0;

// i2c write function
bool bb_write_mcp_16bit(uint8_t reg, uint16_t value) {
  Wire1.beginTransmission(MCP_ADDR);
  Wire1.write(reg);
  Wire1.write(value & 0xFF);         // Lower byte (GPA)
  Wire1.write((value >> 8) & 0xFF);  // Upper byte (GPB)
  return (Wire1.endTransmission() == 0);
}

// i2c read function
uint16_t bb_read_mcp_pins() {
  Wire1.beginTransmission(MCP_ADDR);
  Wire1.write(0x12); // GPIOA register address
  if (Wire1.endTransmission() != 0) return 0xFFFF;

  // Request 2 bytes sequentially (GPIOA then GPIOB)
  if (Wire1.requestFrom(MCP_ADDR, 2) != 2) return 0xFFFF;

  uint8_t gpioa = Wire1.read();
  uint8_t gpiob = Wire1.read();
  
  return ((uint16_t)gpiob << 8) | gpioa;
}

// Helpers -------------------------------------------------------------

// Drive a single row LOW (leaving all other rows floating with pullups)
static inline void driveRowLow(int r) {
  int pin = rowPins[r];
  if (pin <= 30) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  } else {
    uint8_t pinNum = pin - 100;                       // 0..15
    uint16_t mask  = (uint16_t)~(1u << pinNum);       // 0 = output/low on selected pin
    bb_write_mcp_16bit(0x00, mask);                   // IODIR: only this pin is output
    bb_write_mcp_16bit(0x14, mask);                   // OLAT : drive it LOW
  }
}

// Release a row back to a floating input with pull-up
static inline void releaseRow(int r) {
  int pin = rowPins[r];
  if (pin <= 30) {
    pinMode(pin, INPUT_PULLUP);
  } else {
    bb_write_mcp_16bit(0x00, 0xFFFF);                 // All expander pins = input
    bb_write_mcp_16bit(0x0C, 0xFFFF);                 // All expander pull-ups enabled
  }
}

// Read one column bit (true == pressed / low)
static inline bool readCol(int c, uint16_t mcpSnapshot) {
  int pin = colPins[c];
  if (pin <= 30) {
    return (digitalRead(pin) == LOW);
  } else {
    uint8_t pinNum = pin - 100;
    return ((mcpSnapshot & (1u << pinNum)) == 0);
  }
}

// ==================== TOUCHPAD ====================
// Touchpad PS/2 pins
const int PS2_DATA_PIN  = 0;
const int PS2_CLOCK_PIN = 1;

// Each PS/2 byte is 11 bits: start(0), 8 data bits (LSB first), odd parity, stop(1).
// A touchpad movement packet is 3 bytes: status, X movement, Y movement.
// The interrupt routine below decodes complete packets and adds the movement to
// tpAccumX / tpAccumY. The loop sends the accumulated movement whenever USB is
// ready, so no movement is lost and the interrupt can never overrun a buffer.
volatile uint16_t bitBuffer = 0;        // bits of the byte being received
volatile int bitCount = 0;              // number of bits received for this byte
volatile unsigned long lastBitTime = 0; // micros() of the last clock edge
volatile unsigned long lastByteTime = 0;// micros() of the last complete byte

volatile uint8_t tpPacket[3];           // packet being assembled
volatile int tpIndex = 0;               // next byte position in tpPacket

volatile int32_t tpAccumX = 0;          // movement not yet sent over USB
volatile int32_t tpAccumY = 0;
volatile uint8_t tpButtons = 0;         // latest button bits: 0x01 left, 0x02 right, 0x04 middle
volatile uint8_t tpButtonsLatched = 0;  // buttons pressed since the loop last looked, so a quick
                                        // click is never missed between reports

uint8_t sentButtons = 0;                // button bits last sent over USB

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

// Wait (up to 20 msec) for USB to be ready for the next report
static bool waitUsbReady() {
  unsigned long start = millis();
  while (!usb_hid.ready()) {
    if (millis() - start > 20) return false;
    delay(1);
  }
  return true;
}

void setup() {
  // Start the USB HID device first. The Pico core starts USB before setup()
  // runs, so the HID interface must be added as early as possible.
  if (!TinyUSBDevice.isInitialized()) {
    TinyUSBDevice.begin(0);
  }
  usb_hid.setPollInterval(2);
  usb_hid.setReportDescriptor(desc_hid_report, sizeof(desc_hid_report));
  usb_hid.setStringDescriptor("MacBook A1286 Keyboard");
  usb_hid.begin();

  // If the PC already enumerated the Pico without the keyboard, reconnect so it sees it
  if (TinyUSBDevice.mounted()) {
    TinyUSBDevice.detach();
    delay(10);
    TinyUSBDevice.attach();
  }

  // Initialize hardware I2C1 on pins 2 and 3
  Wire1.setSDA(I2C_SDA);
  Wire1.setSCL(I2C_SCL);
  Wire1.begin();
  Wire1.setClock(400000); // Set i2c bus to 400kHz mode

  for (int i = 0; i < NUM_ROWS; i++)
    if (rowPins[i] < 30) pinMode(rowPins[i], INPUT_PULLUP);
  for (int i = 0; i < NUM_COLS; i++)
    if (colPins[i] < 30) pinMode(colPins[i], INPUT_PULLUP);

  bb_write_mcp_16bit(0x00, 0xFFFF); // IODIR : all expander pins = input
  bb_write_mcp_16bit(0x0C, 0xFFFF); // GPPU  : all expander pull-ups on

  // Touchpad PS/2 lines: inputs with pull-ups until the touchpad is started
  pinMode(PS2_CLOCK_PIN, INPUT_PULLUP);
  pinMode(PS2_DATA_PIN, INPUT_PULLUP);

  // Wait until the PC has finished connecting the keyboard and mouse
  while (!TinyUSBDevice.mounted()) delay(1);
  delay(2000);

  // --- Wake Touchpad --- (each PS/2 write has a timeout, so this can't hang)
  initTP();

  // Attach the Touchpad clock interrupt
  attachInterrupt(digitalPinToInterrupt(PS2_CLOCK_PIN), clkInterruptSR, FALLING);
}

// ---------------------------------------------------------------------
// Loop:
//   PART 1 - Keyboard: scans the full 16x9 matrix, applies the Fn media keys,
//            builds the keyboard and media reports, and sends whichever changed.
//   PART 2 - Touchpad: sends the buttons and the movement collected by the
//            interrupt since the last mouse report.
// ---------------------------------------------------------------------
void loop() {
  // ==================== PART 1: KEYBOARD ====================
  uint8_t  modifierByte      = 0;
  uint8_t  keycodeReport[6]  = {0, 0, 0, 0, 0, 0};
  int      keyCount          = 0;
  bool     rolloverExceeded  = false;
  uint16_t consumerCode      = 0;

  // 1) Full-matrix scan --------------------------------------------------
  for (int r = 0; r < NUM_ROWS; r++) {
    driveRowLow(r);
    delayMicroseconds(20);                            // settle

    // Read all 16 expander pins once for this row
    uint16_t mcpSnapshot = bb_read_mcp_pins();

    for (int c = 0; c < NUM_COLS; c++) {
      keyState[r][c] = readCol(c, mcpSnapshot);
    }

    releaseRow(r);
  }

  // 2) Fn layer ------------------------------------------------------------
  bool fnHeld = keyState[FN_ROW][FN_COL];
  bool usedByFn[NUM_ROWS][NUM_COLS] = {{false}};
  if (fnHeld) {
    for (int i = 0; i < NUM_FN_MEDIA_KEYS; i++) {
      const FnMediaKey &m = fnMediaKeys[i];
      if (keyState[m.row][m.col]) {
        usedByFn[m.row][m.col] = true;                // don't also send F10/F11/F12
        if (consumerCode == 0) consumerCode = m.consumerCode;
      }
    }
  }

  // 3) Build the keyboard report from all held keys ------------------------
  for (int r = 0; r < NUM_ROWS; r++) {
    for (int c = 0; c < NUM_COLS; c++) {
      if (!keyState[r][c] || usedByFn[r][c]) continue;
      uint8_t key = keyMap[r][c];
      if (key == 0) continue;                         // empty position (includes Fn)
      if (key >= HID_KEY_CONTROL_LEFT && key <= HID_KEY_GUI_RIGHT) {
        // Modifier: fold into the modifier byte
        modifierByte |= (uint8_t)(1u << (key - HID_KEY_CONTROL_LEFT));
      } else {
        // Normal key: append if we still have room (6KRO)
        if (keyCount < 6) {
          keycodeReport[keyCount++] = key;
        } else {
          rolloverExceeded = true;
        }
      }
    }
  }

  // Phantom / rollover handling: HID spec says fill all 6 slots with
  // ErrorRollOver (0x01) when more than 6 normal keys are held.
  if (rolloverExceeded) {
    for (int i = 0; i < 6; i++) keycodeReport[i] = 0x01;
  }

  // 4) Send reports that changed ---------------------------------------------
  // A report is only marked as sent if USB accepted it, so a change is never lost.
  bool reportDiffers = (modifierByte != lastModifier);
  for (int i = 0; i < 6 && !reportDiffers; i++) {
    if (keycodeReport[i] != lastReport[i]) reportDiffers = true;
  }
  if (reportDiffers && waitUsbReady()) {
    if (usb_hid.keyboardReport(RID_KEYBOARD, modifierByte, keycodeReport)) {
      lastModifier = modifierByte;
      for (int i = 0; i < 6; i++) lastReport[i] = keycodeReport[i];
    }
  }

  // Media key press (code) or release (0)
  if (consumerCode != lastConsumer && waitUsbReady()) {
    if (usb_hid.sendReport16(RID_CONSUMER_CONTROL, consumerCode)) {
      lastConsumer = consumerCode;
    }
  }

  // ==================== PART 2: TOUCHPAD ====================
  // Take the movement and buttons collected by the interrupt
  noInterrupts();
  int32_t moveX = tpAccumX;
  int32_t moveY = tpAccumY;
  uint8_t latched = tpButtonsLatched;
  // Buttons held now, plus any pressed and already released since the last report.
  // A latched click is sent as a press now and a release in the next report.
  uint8_t buttons = (tpButtons | latched) & 0x03;   // left and right buttons
  interrupts();

  // A USB mouse report holds -127 to +127. Send that much now and keep the rest for next time.
  if (moveX > 127) moveX = 127;
  if (moveX < -127) moveX = -127;
  if (moveY > 127) moveY = 127;
  if (moveY < -127) moveY = -127;

  // Send one report with the buttons and the movement (PS/2 Y is up-positive, the PC is down-positive).
  // Only remove what was sent once USB has accepted the report, so nothing is lost.
  if ((buttons != sentButtons || moveX != 0 || moveY != 0) && waitUsbReady()) {
    if (usb_hid.mouseReport(RID_MOUSE, buttons, (int8_t)moveX, (int8_t)(-moveY), 0, 0)) {
      noInterrupts();
      tpAccumX -= moveX;
      tpAccumY -= moveY;
      tpButtonsLatched &= ~latched;
      interrupts();
      sentButtons = buttons;
    }
  }

  checkTPReset();

  delay(8); // ~125 Hz scan rate - slow enough to eliminate key bounce
}
