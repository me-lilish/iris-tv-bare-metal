// ESP32-S3 USB <-> UART bridge for the IRIS TV debug console.
//
// Arduino IDE / arduino-cli settings:
//   Board:              ESP32S3 Dev Module
//   USB CDC On Boot:    Enabled        (makes "Serial" the native USB port)
//   Upload Mode:        UART0 / Hardware CDC (default)
//
// Wiring (3.3 V only, never connect 3V3/5V to the TV):
//   TV TX  ->  GPIO18  (ESP32 receives)
//   TV RX  <-  GPIO17  (ESP32 sends)
//   TV GND --  GND
//
// On the PC, open the ESP32's COM port at any baud (USB CDC ignores it).
// The TV side baud is TV_BAUD below. If the boot log is garbage, try 38400 or 921600.
// Built-in baud switch: type  ~~~b38400  (or any rate) + Enter on the PC side.

#include <Arduino.h>

#define TV_RX_PIN 18
#define TV_TX_PIN 17
static uint32_t TV_BAUD = 115200;

static char cmd[24];
static uint8_t cmdLen = 0;

void setup() {
  Serial.begin(115200);
  Serial1.setRxBufferSize(16384);
  Serial1.begin(TV_BAUD, SERIAL_8N1, TV_RX_PIN, TV_TX_PIN);
}

// Watches PC->TV bytes for "~~~b<rate>\r" and switches TV baud; everything else is forwarded.
static void fromPc(uint8_t c) {
  if (cmdLen > 0 || c == '~') {
    if (cmdLen < sizeof(cmd) - 1) cmd[cmdLen++] = (char)c;
    cmd[cmdLen] = 0;
    if (cmdLen <= 3 && strncmp(cmd, "~~~", cmdLen) == 0) return;          // still matching prefix
    if (cmdLen > 3 && cmd[3] == 'b') {
      if (c == '\r' || c == '\n') {
        uint32_t b = strtoul(cmd + 4, nullptr, 10);
        if (b >= 1200) { TV_BAUD = b; Serial1.updateBaudRate(b); Serial.printf("\r\n[bridge] TV baud = %lu\r\n", (unsigned long)b); }
        cmdLen = 0;
      }
      return;
    }
    Serial1.write((const uint8_t*)cmd, cmdLen);                           // not a command: flush
    cmdLen = 0;
    return;
  }
  Serial1.write(c);
}

void loop() {
  uint8_t buf[512];
  int n = Serial1.available();
  if (n > 0) { n = Serial1.read(buf, n > (int)sizeof(buf) ? sizeof(buf) : n); Serial.write(buf, n); }
  while (Serial.available()) fromPc((uint8_t)Serial.read());
}
